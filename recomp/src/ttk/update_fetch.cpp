#include "update_fetch.h"
#include <algorithm>
#include <chrono>
#include <cwchar>
#include "psx_sdl.h"
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#else
#include <csignal>
#include <pthread.h>
#endif

namespace ttk::update {
namespace {
bool starts(const std::string& s,const char* with) {return !s.compare(0,std::char_traits<char>::length(with),with);}
}

#if defined(_WIN32)
Fetch transfer(const std::string& address,uint64_t limit,int seconds,int quiet,const std::atomic<bool>& stop,bool plain,const Sink& sink,std::string& why,const char*) {
    const bool secure=starts(address,"https://");
    if(!secure && !(plain && starts(address,"http://"))) {why="not an https address";return Fetch::Refused;}
    struct Handle {HINTERNET h=nullptr;decltype(&WinHttpCloseHandle) close;~Handle() {if(h) close(h);}};
    const std::wstring wide(address.begin(),address.end());   // plain ASCII
    URL_COMPONENTS u{};u.dwStructSize=sizeof u;u.dwHostNameLength=u.dwUrlPathLength=u.dwExtraInfoLength=(DWORD)-1;
    if(!WinHttpCrackUrl(wide.c_str(),0,0,&u)) {why="the address";return Fetch::Refused;}
    const std::wstring host(u.lpszHostName,u.dwHostNameLength),path(std::wstring(u.lpszUrlPath,u.dwUrlPathLength)+std::wstring(u.lpszExtraInfo,u.dwExtraInfoLength));
    const auto began=std::chrono::steady_clock::now();
    auto over=[&]{return stop.load() || (seconds && std::chrono::steady_clock::now()-began>std::chrono::seconds(seconds));};
    uint64_t have=0;
    auto failed=[&](const char* where) {
        why=std::string(where)+", error "+std::to_string(GetLastError());
        return stop.load() ? Fetch::Stopped : Fetch::NoAnswer;
    };
    // 4: automatic proxy (Windows 8.1); an older Windows takes its own default.
    Handle session{WinHttpOpen(L"DNTTK",4,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0),WinHttpCloseHandle};
    if(!session.h) session.h=WinHttpOpen(L"DNTTK",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);
    if(!session.h) return failed("open");
    const int wait=quiet*1000;
    WinHttpSetTimeouts(session.h,wait,wait,wait,wait);
    DWORD response=(DWORD)wait;WinHttpSetOption(session.h,WINHTTP_OPTION_RECEIVE_RESPONSE_TIMEOUT,&response,sizeof response);
    Handle connection{WinHttpConnect(session.h,host.c_str(),u.nPort,0),WinHttpCloseHandle};
    if(!connection.h) return failed("connect");
    Handle request{WinHttpOpenRequest(connection.h,L"GET",path.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,
        (secure ? WINHTTP_FLAG_SECURE : 0)|WINHTTP_FLAG_REFRESH),WinHttpCloseHandle};
    if(!request.h) return failed("request");
    DWORD off=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;WinHttpSetOption(request.h,WINHTTP_OPTION_DISABLE_FEATURE,&off,sizeof off);
    DWORD redirect=WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;WinHttpSetOption(request.h,WINHTTP_OPTION_REDIRECT_POLICY,&redirect,sizeof redirect);
    DWORD hops=3;WinHttpSetOption(request.h,WINHTTP_OPTION_MAX_HTTP_AUTOMATIC_REDIRECTS,&hops,sizeof hops);
    if(over()) return failed("stopped");
    if(!WinHttpSendRequest(request.h,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)) return failed("send");
    if(!WinHttpReceiveResponse(request.h,nullptr)) return failed("answer");
    DWORD status=0,size=sizeof status;
    if(!WinHttpQueryHeaders(request.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&status,&size,WINHTTP_NO_HEADER_INDEX)) return failed("status");
    if(status!=200) {why="status "+std::to_string(status);return Fetch::Refused;}
    // WinHTTP calls a connection that broke in the middle a normal end: the length tells.
    wchar_t length[32]={};size=sizeof length;
    const uint64_t whole=WinHttpQueryHeaders(request.h,WINHTTP_QUERY_CONTENT_LENGTH,WINHTTP_HEADER_NAME_BY_INDEX,length,&size,WINHTTP_NO_HEADER_INDEX) ? std::wcstoull(length,nullptr,10) : 0;
    auto ended=[&] {if(have>=whole) return Fetch::Good;why="cut off after "+std::to_string(have)+" of "+std::to_string(whole)+" bytes";return Fetch::NoAnswer;};
    for(;;) {
        char part[65536];DWORD ready=0,got=0;
        if(over()) {why="too slow";return stop.load() ? Fetch::Stopped : Fetch::NoAnswer;}
        // What has come so far, never a wait for a full part: a slow server meets `over`.
        if(!WinHttpQueryDataAvailable(request.h,&ready)) return failed("read");
        if(!ready) return ended();
        if(!WinHttpReadData(request.h,part,std::min<DWORD>(ready,sizeof part),&got)) return failed("read");
        if(!got) return ended();
        have+=got;
        if(have>limit) {why="more than "+std::to_string(limit)+" bytes";return Fetch::TooBig;}
        if(!sink(part,got)) {why="writing failed";return Fetch::NotKept;}
    }
}
#else
namespace {
// The few constants of curl/curl.h this needs; libcurl keeps their values for good.
constexpr int curl_ok=0,curl_write_error=23;
constexpr int opt_writedata=10001,opt_url=10002,opt_useragent=10018,opt_cainfo=10065,opt_noprogress=43,opt_failonerror=45,opt_followlocation=52,
    opt_maxredirs=68,opt_nosignal=99,opt_timeout=13,opt_low_limit=19,opt_low_time=20,opt_connecttimeout=78,opt_protocols=181,opt_redir_protocols=182,
    opt_writefunction=20011,opt_xferinfofunction=20219,opt_xferinfodata=10057;
constexpr long proto_http=1,proto_https=2,global_default=3;
constexpr int info_response_code=0x200002;
struct Taking {const Sink* sink;uint64_t limit,have=0;bool big=false,lost=false;const std::atomic<bool>* stop;};
size_t take(char* data,size_t one,size_t count,void* to) {
    Taking& s=*static_cast<Taking*>(to);
    s.have+=one*count;
    if(s.have>s.limit) {s.big=true;return 0;}
    if(!(*s.sink)(data,one*count)) {s.lost=true;return 0;}
    return one*count;
}
int progress(void* to,int64_t,int64_t,int64_t,int64_t) {return static_cast<Taking*>(to)->stop->load() ? 1 : 0;}
}
Fetch transfer(const std::string& address,uint64_t limit,int seconds,int quiet,const std::atomic<bool>& stop,bool plain,const Sink& sink,std::string& why,const char* authority) {
    if(!starts(address,"https://") && !(plain && starts(address,"http://"))) {why="not an https address";return Fetch::Refused;}
#if defined(__APPLE__)
    static const char* const names[]={"/usr/lib/libcurl.4.dylib"};
#else
    static const char* const names[]={"libcurl.so.4","libcurl-gnutls.so.4"};
#endif
    static SDL_SharedObject* const library=[]{SDL_SharedObject* l=nullptr;for(const char* n:names) if(!l) l=SDL_LoadObject(n);return l;}();
    if(!library) {why="no libcurl on this computer";return Fetch::NoLibrary;}
    const auto init_all=reinterpret_cast<int(*)(long)>(SDL_LoadFunction(library,"curl_global_init"));
    const auto init=reinterpret_cast<void*(*)()>(SDL_LoadFunction(library,"curl_easy_init"));
    const auto set=reinterpret_cast<int(*)(void*,int,...)>(SDL_LoadFunction(library,"curl_easy_setopt"));
    const auto perform=reinterpret_cast<int(*)(void*)>(SDL_LoadFunction(library,"curl_easy_perform"));
    const auto info=reinterpret_cast<int(*)(void*,int,...)>(SDL_LoadFunction(library,"curl_easy_getinfo"));
    const auto text=reinterpret_cast<const char*(*)(int)>(SDL_LoadFunction(library,"curl_easy_strerror"));
    const auto done=reinterpret_cast<void(*)(void*)>(SDL_LoadFunction(library,"curl_easy_cleanup"));
    if(!init_all || !init || !set || !perform || !info || !text || !done) {why="libcurl is incomplete";return Fetch::NoLibrary;}
    static const int ready=init_all(global_default);
    if(ready!=curl_ok) {why="libcurl does not start";return Fetch::NoLibrary;}
    // A server that hangs up must not end the game.
    sigset_t pipe;sigemptyset(&pipe);sigaddset(&pipe,SIGPIPE);pthread_sigmask(SIG_BLOCK,&pipe,nullptr);
    void* const c=init();
    if(!c) {why="libcurl does not start";return Fetch::NoLibrary;}
    Taking taking{&sink,limit};taking.stop=&stop;
    const long protocols=plain ? proto_http|proto_https : proto_https;
    bool fine=set(c,opt_url,address.c_str())==curl_ok && set(c,opt_protocols,protocols)==curl_ok && set(c,opt_redir_protocols,protocols)==curl_ok;
    if(authority) fine=fine && set(c,opt_cainfo,authority)==curl_ok;
    set(c,opt_followlocation,1L);set(c,opt_maxredirs,3L);set(c,opt_nosignal,1L);set(c,opt_failonerror,1L);
    set(c,opt_timeout,(long)seconds);set(c,opt_connecttimeout,(long)quiet);set(c,opt_useragent,"DNTTK");
    set(c,opt_low_limit,1L);set(c,opt_low_time,(long)quiet);
    set(c,opt_writefunction,&take);set(c,opt_writedata,&taking);
    set(c,opt_xferinfofunction,&progress);set(c,opt_xferinfodata,&taking);set(c,opt_noprogress,0L);
    const int r=fine ? perform(c) : -1;
    long status=0;info(c,info_response_code,&status);
    done(c);
    if(r==curl_ok) {if(status==200) return Fetch::Good;why="status "+std::to_string(status);return Fetch::Refused;}
    if(stop.load()) {why="stopped";return Fetch::Stopped;}
    if(taking.lost) {why="writing failed";return Fetch::NotKept;}
    if(taking.big) {why="more than "+std::to_string(limit)+" bytes";return Fetch::TooBig;}
    if(status>=400) {why="status "+std::to_string(status);return Fetch::Refused;}
    why=fine ? text(r) : "libcurl is too old";
    return Fetch::NoAnswer;
}
#endif
Fetch fetch(const std::string& address,size_t limit,int seconds,const std::atomic<bool>& stop,bool plain,std::string& out,std::string& why,const char* authority) {
    out.clear();
    const Fetch r=transfer(address,limit,seconds,std::max(1,seconds/3),stop,plain,[&](const char* data,size_t size){out.append(data,size);return true;},why,authority);
    if(r!=Fetch::Good) out.clear();
    return r;
}
}
