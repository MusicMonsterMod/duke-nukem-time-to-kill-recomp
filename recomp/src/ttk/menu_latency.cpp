// D19B: input-to-screen timing for our menu pages (game_menu.cpp), on the
// title and in gameplay alike. Diagnostics only; nothing here changes what the
// menus do.
//
// A menu input is timed in four places:
//   press  - the key-down / wheel event reaching pc_input (event receipt), or
//            the pad poll that saw a controller press, or, for a held-key
//            repeat step, the time the repeat schedule wanted that step;
//   read   - the menu acting on it (game_menu_input, at a guest pad read);
//   drawn  - the first page drawn with the change (draw_page);
//   shown  - the first present that shows an image with that page.
// Each visible change bumps a revision. The frame replay records the revision
// drawn into each captured image and reports the first present showing it.
// render_replay -> plugin.frontend.latency lists the last 32 changes.
#include "menu_latency.h"
#include <atomic>
#include <cstdio>
#include <mutex>
#include "psx_sdl.h"
#include "mod_plugins.h"

namespace {
struct Change {uint32_t rev=0; int kind=0; double press=0, read=-1, drawn=-1, shown=-1; uint64_t flips=0;};
constexpr int ring=32;
Change changes[ring]; uint32_t rev=0, drawn_rev=0;
std::mutex lock;
std::atomic<double> pending_press{0.0};   // oldest press not yet acted on
uint64_t presses=0, steps=0;
double now_ms() {return 1000.0*(double)SDL_GetPerformanceCounter()/(double)SDL_GetPerformanceFrequency();}
Change* find(uint32_t r) {
    if(!r || r>rev || rev-r>=ring) return nullptr;
    Change& c=changes[r%ring];
    return c.rev==r ? &c : nullptr;
}
}

extern "C" double ttk_menu_now_ms() {return now_ms();}

extern "C" void ttk_menu_press(double ms) {
    double expected=0.0;
    pending_press.compare_exchange_strong(expected,ms>0 ? ms : now_ms());
    std::lock_guard<std::mutex> g(lock);++presses;
}

extern "C" void ttk_menu_change(int kind,double scheduled_ms) {
    const double now=now_ms();
    double press=kind==menu_change_repeat ? scheduled_ms : pending_press.exchange(0.0);
    if(press<=0 || now-press>3000.0) press=now;
    std::lock_guard<std::mutex> g(lock);
    Change& c=changes[++rev%ring];
    c=Change{}; c.rev=rev; c.kind=kind; c.press=press; c.read=now;
    ++steps;
}

extern "C" void ttk_menu_forget_press() {pending_press.store(0.0);}

extern "C" void ttk_menu_drawn() {
    std::lock_guard<std::mutex> g(lock);
    if(drawn_rev==rev) return;
    const double now=now_ms();
    const uint64_t flips=psx_mod_present_flips();
    for(uint32_t r=drawn_rev+1;r<=rev;++r) if(Change* c=find(r)) if(c->drawn<0) {c->drawn=now;c->flips=flips;}
    drawn_rev=rev;
}

extern "C" uint32_t ttk_menu_drawn_rev() {std::lock_guard<std::mutex> g(lock);return drawn_rev;}

extern "C" void ttk_menu_shown(uint32_t shown_rev,double ms) {
    std::lock_guard<std::mutex> g(lock);
    for(uint32_t r=shown_rev;r>0 && rev-r<ring;--r) {
        Change* c=find(r);
        if(!c || c->shown>=0) break;
        if(c->drawn>=0) c->shown=ms;
    }
}

// A present of the guest's own image (no replay redraw, e.g. the paused
// game): an image drawn before flip c is on screen from flip c + 2 (it is
// drawn after that tick's flip and shown at the next one).
extern "C" void ttk_menu_present(uint64_t flips,double ms) {
    std::lock_guard<std::mutex> g(lock);
    const uint32_t first=rev>ring ? rev-ring+1 : 1;
    for(uint32_t r=first;r<=rev;++r) if(Change* c=find(r))
        if(c->drawn>=0 && c->shown<0 && flips>=c->flips+2) c->shown=ms;
}

extern "C" const char* ttk_menu_latency_json() {
    static char buf[6144];
    std::lock_guard<std::mutex> g(lock);
    int n=std::snprintf(buf,sizeof buf,"{\"rev\":%u,\"drawn_rev\":%u,\"presses\":%llu,\"steps\":%llu,\"changes\":[",rev,drawn_rev,
        (unsigned long long)presses,(unsigned long long)steps);
    const uint32_t first=rev>ring ? rev-ring+1 : 1;
    for(uint32_t r=first;r<=rev && n<(int)sizeof buf-160;++r) {
        const Change* c=find(r);
        if(!c) continue;
        auto rel=[&](double t) {return t<0 ? -1.0 : t-c->press;};
        n+=std::snprintf(buf+n,sizeof buf-n,"%s{\"rev\":%u,\"kind\":%d,\"at\":%.1f,\"read\":%.1f,\"drawn\":%.1f,\"shown\":%.1f}",
            r>first?",":"",c->rev,c->kind,c->press,rel(c->read),rel(c->drawn),rel(c->shown));
    }
    std::snprintf(buf+n,sizeof buf-n,"]}");
    return buf;
}
