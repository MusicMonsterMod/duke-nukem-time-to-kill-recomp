// D24W6: asks the system to hold the processor back while the game runs. The
// platform layer of POWER SAVER: each part ends with this program, also after
// a crash, needs no rights and changes no setting of the player's.
//
//   Linux    the desktop's power-saver profile, held through the service that
//            the desktop's own power menu uses (power-profiles-daemon, or
//            tuned in its place). The hold belongs to our connection.
//   Windows  EcoQoS for this process: the efficient clock and cores. Windows
//            11 also does it on mains power, Windows 10 only on battery.
//   others   nothing yet: PowerRequest::None.
#include "power_saver.h"
#include "psx_sdl.h"
#include <atomic>
#include <mutex>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace ttk {
static std::atomic<PowerRequest> request_state{PowerRequest::None};
static std::atomic<const char*> request_way{""};
PowerRequest power_request_state() {return request_state;}
const char* power_request_way() {return request_way;}

#if defined(_WIN32)
bool power_request_beyond_reach() {
    static const bool wine=GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"wine_get_version")!=nullptr;
    return wine;   // it accepts the call below and does nothing with it
}
static std::atomic<bool> saving{false},in_front{true};
static bool ask_windows() {
    // By name: the program is built for older Windows headers. Class 4 is ProcessPowerThrottling.
    struct {ULONG version,control,state;} s{1,0,0};
    constexpr ULONG execution_speed=1,ignore_timer_resolution=4;
    using Set=BOOL(WINAPI*)(HANDLE,int,void*,DWORD);
    static const auto set=reinterpret_cast<Set>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"SetProcessInformation")));
    if(!set) return false;
    // Saving: EcoQoS. In front: HighQoS and the timer resolution SDL asked for,
    // both for certain. Behind another window: nothing under control, Windows chooses.
    if(saving) s.control=s.state=execution_speed;
    else if(in_front) s.control=execution_speed;
    if(in_front) s.control|=ignore_timer_resolution;
    if(set(GetCurrentProcess(),4,&s,sizeof s)) return true;
    s.control&=~ignore_timer_resolution;   // Windows 10 does not know that one
    return set(GetCurrentProcess(),4,&s,sizeof s)!=0;
}
void power_window(bool front) {
    in_front=front;
    if(!power_request_beyond_reach()) ask_windows();
}
void power_request(bool on) {
    if(power_request_beyond_reach()) return;
    saving=on;
    const bool ok=ask_windows();
    request_way="Windows EcoQoS";
    request_state=on && ok ? PowerRequest::Held : PowerRequest::None;
}
#elif defined(__linux__)
void power_window(bool) {}
bool power_request_beyond_reach() {return false;}
namespace {
// libdbus-1, which SDL loads the same way: no new thing to install or to pack.
struct DBusError {const char *name,*message;unsigned bits;void* padding;};
struct Bus {
    int (*threads_init_default)();
    void* (*bus_get_private)(int,DBusError*);
    void (*set_exit_on_disconnect)(void*,unsigned);
    void* (*new_method_call)(const char*,const char*,const char*,const char*);
    unsigned (*append_args)(void*,int,...);
    void* (*send_and_block)(void*,void*,int,DBusError*);
    void (*message_unref)(void*);
    void (*close)(void*);
    void (*unref)(void*);
    void (*error_init)(DBusError*);
    void (*error_free)(DBusError*);
    bool ok=false;
    Bus() {
        auto* lib=SDL_LoadObject("libdbus-1.so.3");
        if(!lib) return;
        ok=true;
        auto get=[&](auto& f,const char* name) {
            f=reinterpret_cast<std::remove_reference_t<decltype(f)>>(SDL_LoadFunction(lib,name));
            if(!f) ok=false;
        };
        get(threads_init_default,"dbus_threads_init_default");get(bus_get_private,"dbus_bus_get_private");
        get(set_exit_on_disconnect,"dbus_connection_set_exit_on_disconnect");get(new_method_call,"dbus_message_new_method_call");
        get(append_args,"dbus_message_append_args");get(send_and_block,"dbus_connection_send_with_reply_and_block");
        get(message_unref,"dbus_message_unref");get(close,"dbus_connection_close");get(unref,"dbus_connection_unref");
        get(error_init,"dbus_error_init");get(error_free,"dbus_error_free");
    }
};
constexpr int system_bus=1, type_string='s', type_end=0;
std::mutex request_turn;              // one worker at a time talks to the service
std::atomic<bool> request_wanted{false};
void* request_connection=nullptr;     // under request_turn: the hold lives as long as it

void hold(Bus& bus) {
    // The service's name today, then its older one; tuned answers to both.
    static const char* const names[2][3]={
        {"org.freedesktop.UPower.PowerProfiles","/org/freedesktop/UPower/PowerProfiles","org.freedesktop.UPower.PowerProfiles"},
        {"net.hadess.PowerProfiles","/net/hadess/PowerProfiles","net.hadess.PowerProfiles"}};
    DBusError error;bus.error_init(&error);
    void* c=bus.bus_get_private(system_bus,&error);
    bus.error_free(&error);
    if(!c) return;
    bus.set_exit_on_disconnect(c,0);
    for(const auto& n:names) {
        void* call=bus.new_method_call(n[0],n[1],n[2],"HoldProfile");
        if(!call) break;
        const char *profile="power-saver",*reason="Time to Kill is running",*app="io.github.musicmonstermod.DukeTTKRecomp";
        void* reply=nullptr;
        if(bus.append_args(call,type_string,&profile,type_string,&reason,type_string,&app,type_end))
            reply=bus.send_and_block(c,call,3000,&error);
        bus.error_free(&error);bus.message_unref(call);
        if(reply) {bus.message_unref(reply);request_connection=c;request_way=n[0];return;}
    }
    bus.close(c);bus.unref(c);
}
int request_worker(void*) {
    std::lock_guard<std::mutex> turn(request_turn);
    static Bus bus;
    if(!bus.ok) {request_state=PowerRequest::None;return 0;}
    static const int threads=bus.threads_init_default();(void)threads;
    const bool on=request_wanted;
    if(on && !request_connection) hold(bus);
    if(!on && request_connection) {bus.close(request_connection);bus.unref(request_connection);request_connection=nullptr;}
    request_state=request_connection ? PowerRequest::Held : PowerRequest::None;
    return 0;
}
}
void power_request(bool on) {
    if(request_wanted.exchange(on)==on) return;
    if(on) request_state=PowerRequest::Asked;
    // The service writes to the hardware first: up to half a second, not on the game's thread.
    if(SDL_Thread* t=SDL_CreateThread(request_worker,"power-request",nullptr)) SDL_DetachThread(t);
    else {request_wanted=!on;request_state=PowerRequest::None;}
}
#else
bool power_request_beyond_reach() {return false;}
void power_request(bool) {}
void power_window(bool) {}
#endif
}
