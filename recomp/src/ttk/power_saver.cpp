// D24W6: play well on a power supply too small for the computer. Such a laptop
// brakes its processor to a few hundred MHz whenever processor and graphics
// card peak together (note 703); held back a little all the time, it never has
// to. The game cannot see the supply, but it can see the brake: it times a
// fixed piece of arithmetic. It says once that POWER SAVER may help and never
// turns it on by itself: a slow clock has other reasons too, and a computer
// without the brake only loses by it.
#include "power_saver.h"
#include "frame_pacing.h"
#include "host_osd.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ttk {
unsigned processor_mhz() {
    using clock=std::chrono::steady_clock;
    static volatile uint32_t seed=2463534242u;
    double best=1e9;
    // Another program can take the processor in the middle: a slow reading is
    // taken again, a brake (tens of ms) outlasts that.
    for(int tries=0;tries<3;++tries) {
        uint32_t x=seed;
        const auto from=clock::now();
        for(int i=0;i<3000;++i) {x^=x<<13;x^=x>>17;x^=x<<5;}   // six steps, each waiting for the one before: six cycles
        const double us=std::chrono::duration<double,std::micro>(clock::now()-from).count();
        seed=x;
        if(us>0) best=std::min(best,us);
        if(best<18000.0/braked_mhz) break;
    }
    return best>=1e9 ? 0 : (unsigned)(18000.0/best);
}

static unsigned braked_slow_seconds;
static bool braked_told;
void power_saver_set(bool on) {
    power_request(on);
    frame_pacer_set_saving(on);   // D24W4: Windows' waits: sleep to the end, or on time
    if(on && power_request_beyond_reach())
        host_osd_push_centered("PROTON AND WINE CANNOT PASS THIS ON. SWITCH YOUR DESKTOP TO ITS OWN POWER SAVER MODE.",8000);
}
void power_saver_start() {
    const char* v=std::getenv("DNTTK_POWER_SAVER");
    if(v && !std::strcmp(v,"on")) {power_request(true);frame_pacer_set_saving(1);}
}
void power_saver_second(bool slow,bool braked) {
    static PowerRequest logged=PowerRequest::None;
    const PowerRequest now=power_request_state();
    if(now!=logged && now!=PowerRequest::Asked) {
        logged=now;
        std::fprintf(stderr,"[TTK power] power saver %s%s%s\n",now==PowerRequest::Held?"held (":"let go",now==PowerRequest::Held?power_request_way():"",now==PowerRequest::Held?")":"");
    }
    if(!slow || !braked || braked_told || now!=PowerRequest::None) return;
    if(++braked_slow_seconds<3) return;   // one may be a chance
    braked_told=true;
    host_osd_push_centered(power_request_beyond_reach() ?
        "THE COMPUTER KEEPS BRAKING ITS PROCESSOR, OFTEN BECAUSE OF A SMALL CHARGER. THE POWER SAVER MODE OF YOUR DESKTOP CAN HELP." :
        "THE COMPUTER KEEPS BRAKING ITS PROCESSOR, OFTEN BECAUSE OF A SMALL CHARGER. POWER SAVER IN OPTIONS, ADVANCED CAN HELP.",10000);
    std::fprintf(stderr,"[TTK power] third slow second with the processor braked: told the player about POWER SAVER\n");
}
}
