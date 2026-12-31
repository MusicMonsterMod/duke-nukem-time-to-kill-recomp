#include "update_install.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <thread>
#include "focus_handover.h"
#include "psx_sha256.h"
#include "update_channel.h"
#include "update_fetch.h"
#include "update_save.h"
#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

namespace ttk::update {
namespace {
namespace fs=std::filesystem;
constexpr int quiet_seconds=20;             // nothing came: the connection is lost
constexpr uint64_t spare=30u<<20;           // bytes left over beside what is needed
std::mutex mutex;
std::string problem;
std::atomic<Install> state{Install::Idle};
std::atomic<uint64_t> have{0};
uint64_t all=0;
std::atomic<bool> stop{false},running{false};

std::string said(const char* name) {const char* s=std::getenv(name);return s ? s : "";}
bool ours(const std::string& address) {return !address.compare(0,8,"https://") || (channel_test && !address.compare(0,17,"http://127.0.0.1:"));}
// Onto the disk, not only into the system's memory.
bool flush(std::FILE* f) {
#if defined(_WIN32)
    return !std::fflush(f) && !_commit(_fileno(f));
#else
    return !std::fflush(f) && !fsync(fileno(f));
#endif
}
std::FILE* open(const fs::path& p,const char* mode) {
#if defined(_WIN32)
    const std::string m=mode;return _wfopen(p.c_str(),std::wstring(m.begin(),m.end()).c_str());
#else
    return std::fopen(p.c_str(),mode);
#endif
}
void end(Install with,const std::string& text) {
    {std::lock_guard<std::mutex> lock(mutex);problem=text;}
    if(!text.empty()) std::fprintf(stderr,"[TTK update] not installed: %s\n",text.c_str());
    state=with;
}
std::string hex(const uint8_t* d) {
    std::string s;char two[3];
    for(int i=0;i<32;++i) {std::snprintf(two,3,"%02x",d[i]);s+=two;}
    return s;
}
// The file as it lies on the disk, not as it came.
bool right(const fs::path& p,const Download& d,bool interruptible=true) {
    std::FILE* f=open(p,"rb");
    if(!f) return false;
    psx_sha256_ctx c;psx_sha256_init(&c);
    static char part[1<<16];uint64_t size=0;size_t n;
    while((n=std::fread(part,1,sizeof part,f))>0 && !(interruptible && stop.load())) {psx_sha256_update(&c,(const uint8_t*)part,n);size+=n;}
    std::fclose(f);
    uint8_t digest[32];psx_sha256_final(&c,digest);
    return size==d.size && hex(digest)==d.sha256;
}
bool may_write(const fs::path& folder) {
    const fs::path probe=folder/".duke-update-test";
    std::FILE* f=open(probe,"wb");
    if(!f) return false;
    std::fclose(f);
    std::error_code ec;fs::remove(probe,ec);return !ec;
}
// The last word to the launcher, whole or not there.
bool tell(const fs::path& file,const News& n,const Download& d) {
    const fs::path note=file.parent_path()/(file.filename().string()+".install");auto part=note;part+=".part";
    std::FILE* f=open(part,"wb");
    if(!f) return false;
    std::fprintf(f,"version %s\nkind %s\nsize %llu\nunpacked %llu\nsha256 %s\n",n.version.c_str(),d.kind.c_str(),(unsigned long long)d.size,(unsigned long long)d.unpacked,d.sha256.c_str());
    const bool good=flush(f);
    std::error_code ec;
    if(std::fclose(f) || !good) {fs::remove(part,ec);return false;}
    fs::rename(part,note,ec);return !ec;
}
void work(News n,Download d) {
    const fs::path file=said("DNTTK_UPDATE_FILE"),place=said("DNTTK_UPDATE_PLACE");auto part=file;part+=".part";
    std::error_code ec;
    auto finish=[&](Install with,const std::string& text) {std::error_code e;if(with!=Install::Ready) fs::remove(part,e);end(with,text);running=false;};
    fs::create_directories(file.parent_path(),ec);
    if(!may_write(place) || !may_write(file.parent_path())) return finish(Install::Failed,"THE FOLDER OF THE GAME CANNOT BE CHANGED");
    // Kept from a try before: a new version that was closed too early.
    state=Install::Checking;
    if(!right(file,d)) {
        fs::remove(file,ec);
        const auto room=fs::space(file.parent_path(),ec);
        const auto room2=ec ? room : fs::space(place,ec);
        const uint64_t need=d.size+spare,need2=(d.kind=="appimage" ? d.size : d.size+d.unpacked)+spare;
        if(!ec && (room.available<need || room2.available<need2))
            return finish(Install::Failed,"NOT ENOUGH ROOM ON THE DRIVE. IT NEEDS "+std::to_string(std::max(need,need2)/1000000+1)+" MB");
        std::FILE* f=open(part,"wb");
        if(!f) return finish(Install::Failed,"THE FOLDER OF THE GAME CANNOT BE CHANGED");
        have=0;state=Install::Loading;
        std::string why;
        const Fetch r=transfer(d.address,d.size,0,quiet_seconds,stop,channel_test,[&](const char* data,size_t size){
            if(std::fwrite(data,1,size,f)!=size) return false;
            have+=size;return true;},why);
        const bool kept=flush(f);
        const bool closed=!std::fclose(f);
        if(r==Fetch::Stopped || stop.load()) return finish(Install::Canceled,"");
        if(r!=Fetch::Good) std::fprintf(stderr,"[TTK update] the download: %s\n",why.c_str());
        if(r==Fetch::NotKept || (r==Fetch::Good && !(kept && closed))) return finish(Install::Failed,"THE DOWNLOAD COULD NOT BE SAVED. IS THE DRIVE FULL?");
        if(r==Fetch::NoLibrary || r==Fetch::NoAnswer) return finish(Install::Failed,"THE CONNECTION WAS LOST");
        if(r==Fetch::Refused) return finish(Install::Failed,"THE DOWNLOAD IS NOT THERE RIGHT NOW");
        state=Install::Checking;
        if(r==Fetch::TooBig || !right(part,d)) return finish(stop.load() ? Install::Canceled : Install::Failed,stop.load() ? "" : "THE DOWNLOAD WAS DAMAGED AND IS DELETED");
        fs::rename(part,file,ec);
        if(ec) return finish(Install::Failed,"THE DOWNLOAD COULD NOT BE SAVED");
    }
    // Then as a browser saves it, looked at by the antivirus program; it may take the file away.
    std::string why;
    const bool accepted=save_download(file,d.address,why);
    if(!accepted || !right(file,d,false)) {
        std::fprintf(stderr,"[TTK update] saving the download: %s\n",accepted ? "the file is gone or changed" : why.c_str());
        fs::remove(file,ec);
        return finish(Install::Failed,"WINDOWS OR YOUR ANTIVIRUS DID NOT ACCEPT THE FILE");
    }
    if(stop.load()) return finish(Install::Canceled,"");
    if(!tell(file,n,d)) return finish(Install::Failed,"THE DOWNLOAD COULD NOT BE SAVED. IS THE DRIVE FULL?");
    finish(Install::Ready,"");
}
struct Worker {
    std::thread thread;
    ~Worker() {
        stop=true;
        for(int i=0;i<300 && running.load();++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        if(thread.joinable()) {if(running.load()) thread.detach(); else thread.join();}
    }
} worker;
}
bool can_install(const News& n) {
    const std::string kind=said("DNTTK_UPDATE_KIND");
    if(!(kind=="windows" ? channel_install_windows : channel_install)) return false;
    const Download* d=kind.empty() ? nullptr : n.file(kind);
    return d && ours(d->address) && !said("DNTTK_UPDATE_FILE").empty() && !said("DNTTK_UPDATE_PLACE").empty();
}
bool long_setup(const News& n) {
    const Download* d=n.file(said("DNTTK_UPDATE_KIND"));
    return d && !said("DNTTK_UPDATE_CODE").empty() && d->code!=said("DNTTK_UPDATE_CODE");
}
void install(const News& n) {
    if(running.load() || !can_install(n)) return;
    if(worker.thread.joinable()) worker.thread.join();
    const Download d=*n.file(said("DNTTK_UPDATE_KIND"));
    {std::lock_guard<std::mutex> lock(mutex);problem.clear();all=d.size;}
    std::fprintf(stderr,"[TTK update] installing %s\n",n.version.c_str());
    have=0;stop=false;running=true;state=Install::Checking;
    try {worker.thread=std::thread(work,n,d);} catch(...) {running=false;end(Install::Failed,"THE DOWNLOAD COULD NOT START");}
}
void install_cancel() {stop=true;}
void install_forget() {if(!running.load()) state=Install::Idle;}
Install installing() {return state.load();}
std::string install_problem() {std::lock_guard<std::mutex> lock(mutex);return problem;}
void install_progress(uint64_t& h,uint64_t& a) {std::lock_guard<std::mutex> lock(mutex);h=have.load();a=all;}
bool handed_over() {
    // Windows lets only the program in front give the keyboard to another one. So the
    // launcher opens its page while the game is still there, and the game waits for it.
    static const std::string file=said("DNTTK_UPDATE_PAGE");
    static const auto began=std::chrono::steady_clock::now();
    static unsigned long page=0;
    if(file.empty() || std::chrono::steady_clock::now()-began>std::chrono::seconds(20)) return true;
    if(!page) {
        std::FILE* f=open(fs::path(file),"rb");
        if(!f) return false;
        const int got=std::fscanf(f,"%lu",&page);
        std::fclose(f);
        if(got!=1) page=0;
        if(!page) return false;
    }
    return focus_handover(page);
}
void prove() {
    static bool done=false;
    if(done) return;
    done=true;
    const std::string file=said("DNTTK_UPDATE_PROOF");
    if(file.empty()) return;
    std::FILE* f=open(fs::path(file),"wb");
    if(!f) return;
    std::fprintf(f,"%s\n",said("DNTTK_GAME_VERSION").c_str());
    flush(f);std::fclose(f);
    std::fprintf(stderr,"[TTK update] this version works: the title is there\n");
}
}
