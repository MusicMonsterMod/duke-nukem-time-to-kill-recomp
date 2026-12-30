#include "update_check.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <thread>
#include "psx_sdl.h"
#include "update_channel.h"
#include "update_fetch.h"

namespace ttk::update {
namespace {
constexpr int patience=12;   // seconds for the whole fetch
std::mutex mutex;
Memory memory;
News found;                  // the last good file; have_found: it names a newer version
bool have_found=false,loaded=false,asked_now=false,words_now=false,began=false;
Look last=Look::Never;
unsigned asked_count=0;
std::atomic<bool> stop{false},running{false};

int64_t now() {return (int64_t)std::time(nullptr);}
// The launcher (tools/local/player.py) names the version and the folder for
// updates.txt and the last good file. A launch without them never looks.
const std::string& mine() {static const std::string v=[]{const char* s=std::getenv("DNTTK_GAME_VERSION");return std::string(s ? s : "");}();return v;}
std::filesystem::path folder() {
    static const std::filesystem::path p=[]{const char* s=std::getenv("DNTTK_UPDATE_DIR");return std::filesystem::path(s ? s : "");}();
    return p;
}
std::string read(const char* name) {
    std::ifstream f(folder()/name,std::ios::binary);
    std::string s;char part[4096];
    while(f && s.size()<=file_limit) {f.read(part,sizeof part);s.append(part,(size_t)f.gcount());}
    return s;
}
// Whole or not at all: beside the file first, then in its place.
void write(const char* name,const std::string& text) {
    std::error_code ec;
    const auto to=folder()/name;auto part=to;part+=".part";
    std::filesystem::create_directories(folder(),ec);
    {std::ofstream f(part,std::ios::binary|std::ios::trunc);f<<text;f.flush();if(!f) {f.close();std::filesystem::remove(part,ec);return;}}
    std::filesystem::rename(part,to,ec);
    if(ec) std::filesystem::remove(part,ec);
}
void keep() {write("updates.txt",write_memory(memory));}
// What a file says about this game. Under the mutex.
bool take(const std::string& file,const char* from) {
    News n;
    const Verdict v=read_file(file,channel_keys,std::size(channel_keys),n);
    if(v!=Verdict::Good) {std::fprintf(stderr,"[TTK update] %s ignored: %s\n",from,verdict_text(v));return false;}
    Version a,b;parse_version(mine(),a);parse_version(n.version,b);
    found=n;have_found=offers(a,b);
    std::fprintf(stderr,"[TTK update] %s names %s, this is %s: %s\n",from,n.version.c_str(),mine().c_str(),have_found ? "newer" : compare(b,a)<0 ? "ignored, older" : "nothing newer");
    return true;
}
void load() {
    if(loaded) return;
    loaded=true;
    memory=read_memory(read("updates.txt"));
    const std::string file=read("update-news.txt");
    if(!file.empty()) take(file,"the kept update file");
}
struct Worker {
    std::thread thread;
    // The game ends: the fetch hears it within a second.
    ~Worker() {
        stop=true;
        for(int i=0;i<150 && running.load();++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        if(thread.joinable()) {if(running.load()) thread.detach(); else thread.join();}
    }
} worker;
void ask() {
    std::string file,why;
    const Fetch r=fetch(channel_address,file_limit,patience,stop,channel_test,file,why);
    if(r!=Fetch::Stopped) {
        std::lock_guard<std::mutex> lock(mutex);
        if(r!=Fetch::Good) {std::fprintf(stderr,"[TTK update] no answer: %s\n",why.c_str());last=Look::NoAnswer;}
        else if(!take(file,"the update file")) last=Look::NoAnswer;
        else {write("update-news.txt",file);last=have_found ? Look::Newer : Look::Newest;}
    }
    running=false;
}
void begin() {
    if(running.load() || stop.load()) return;
    if(worker.thread.joinable()) worker.thread.join();
    memory.looked=now();keep();   // before the fetch: once a day also when it fails
    last=Look::Looking;++asked_count;running=true;
    try {worker.thread=std::thread(ask);} catch(...) {running=false;last=Look::NoAnswer;}
}
}
bool configured() {
    static const bool v=[]{
        const std::string a=channel_address;
        return (page_ok(a) || (channel_test && !a.compare(0,17,"http://127.0.0.1:"))) && (key_ok(channel_keys[0]) || key_ok(channel_keys[1]));
    }();
    return v;
}
bool available() {
    // A Flatpak has its shop for this, and no network in its closed room.
    static const bool v=[]{Version a;std::error_code ec;
        return configured() && parse_version(mine(),a) && !folder().empty() && !std::filesystem::exists("/.flatpak-info",ec);}();
    return v;
}
bool looking_on() {std::lock_guard<std::mutex> lock(mutex);if(!available()) return false;load();return memory.look;}
void set_looking(bool on) {std::lock_guard<std::mutex> lock(mutex);if(!available()) return;load();memory.look=on;keep();}
void title() {
    if(!available()) return;
    std::lock_guard<std::mutex> lock(mutex);
    if(began) return;
    began=true;load();
    if(!memory.look) return;
    // The very first start only says that the check exists (first_words); it
    // can be turned off before the first connection is ever made.
    if(!memory.told) {words_now=true;return;}
    if(day_over(memory.looked,now())) begin();
}
void look_now() {if(!available()) return;std::lock_guard<std::mutex> lock(mutex);load();begin();}
Look look() {std::lock_guard<std::mutex> lock(mutex);return last;}
bool newest_seen(News& out) {std::lock_guard<std::mutex> lock(mutex);if(!have_found) return false;out=found;return true;}
bool newer(News& out) {
    if(!available()) return false;
    std::lock_guard<std::mutex> lock(mutex);
    if(!have_found || !memory.look || skipped(memory,found.version)) return false;
    out=found;return true;
}
bool ask_due() {
    News n;
    if(!newer(n)) return false;
    std::lock_guard<std::mutex> lock(mutex);
    return !asked_now && day_over(memory.later,now());
}
void asked() {std::lock_guard<std::mutex> lock(mutex);asked_now=true;}
void later() {std::lock_guard<std::mutex> lock(mutex);asked_now=true;memory.later=now();keep();}
void skip() {std::lock_guard<std::mutex> lock(mutex);asked_now=true;memory.skip=found.version;keep();}
bool open_page() {
    std::string page;
    {std::lock_guard<std::mutex> lock(mutex);if(!have_found) return false;page=found.page;}
    later();
#if defined(PSX_SDL3)
    const bool ok=SDL_OpenURL(page.c_str());
#else
    const bool ok=SDL_OpenURL(page.c_str())==0;
#endif
    std::fprintf(stderr,"[TTK update] the download page %s\n",ok ? "was opened" : "could not be opened");
    return ok;
}
bool first_words() {
    std::lock_guard<std::mutex> lock(mutex);
    if(words_now && !memory.told) {memory.told=true;keep();}   // it is on the screen now
    return words_now;
}
unsigned looks() {std::lock_guard<std::mutex> lock(mutex);return asked_count;}
}
