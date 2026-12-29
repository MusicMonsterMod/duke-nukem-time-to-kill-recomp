#include "switch_back.h"
#include "frame_pacing.h"
#include "gpu_gl_renderer.h"
#include "modern_controls.h"
#include "power_saver.h"
#include <cstdio>
#include <cstring>

extern "C" int psx_audio_out_refill(double below_share);
extern "C" int psx_audio_out_stats(double* fill_ms,double* target_ms,uint64_t* underruns,uint64_t* overflow_drops,double* correction,int* legacy,int* host_rate);
extern "C" void gl_renderer_replay_rates(uint64_t* presents,uint64_t* distinct,uint64_t* flips);

namespace ttk {
namespace {
constexpr double sound_after=0.4;   // the pacer has made up for a stall by then (200 ms at most)
constexpr int watched=30;           // seconds of play told in the log after each return
constexpr int most_returns=20;      // a session

bool front=true,hidden=false,away=false;
double away_at=0,back_at=-1;
bool sound_due=false;
int told=watched,returns=0;
uint64_t fields=0;

// What a second was like, for the log of a player who sees hitches here.
struct Second {double at=-1;uint64_t fields=0,presents=0,pictures=0,gaps=0,waits=0,blanks=0,dry=0;};
Second last;
char line[320]="nothing measured yet";
Second sample(double now,double& swap_ms,unsigned& timer_us,double& sound_ms) {
    Second s;s.at=now;s.fields=fields;
    uint64_t hist[8]{},flips=0,overflow=0;
    gl_renderer_replay_diag(nullptr,nullptr,nullptr,nullptr,hist);
    for(int i=5;i<8;++i) s.gaps+=hist[i];   // 8 ms and more
    gl_renderer_replay_rates(&s.presents,&s.pictures,&flips);
    gl_renderer_swap_diag(&s.waits,&s.blanks,&swap_ms);
    timer_us=frame_pacer_timer_late_us();
    double target=0,correction=0;int legacy=0,rate=0;
    if(!psx_audio_out_stats(&sound_ms,&target,&s.dry,&overflow,&correction,&legacy,&rate)) sound_ms=0;
    return s;
}
}
void window_event(WindowEvent e,double now) {
    switch(e) {
    case WindowEvent::Front: front=true;hidden=false;break;
    case WindowEvent::NotFront: front=false;break;
    case WindowEvent::Hidden: hidden=true;break;
    case WindowEvent::Shown: hidden=false;break;
    case WindowEvent::None: return;
    }
    const bool gone=!front || hidden;
    if(gone==away) return;
    away=gone;
    power_window(!away);
    replay_window(!away);
    if(away) {
        away_at=now;sound_due=false;told=watched;
        if(returns<most_returns) std::fprintf(stderr,"[TTK window] %s; the second before: %s\n",hidden?"hidden":"not in front",line);
        return;
    }
    back_at=now;sound_due=true;
    gl_renderer_window_returned();
    frame_pacer_forget_timer();
    if(++returns<=most_returns) {
        told=0;last.at=-1;
        std::fprintf(stderr,"[TTK window] in front again after %.1f s\n",now-away_at);
    }
}
void window_update(double now) {
    ++fields;
    if(sound_due && now-back_at>=sound_after) {
        sound_due=false;
        // Half full or less does not come back by itself for 20 seconds and more.
        if(psx_audio_out_refill(0.6) && returns<=most_returns) std::fprintf(stderr,"[TTK window] the sound buffer was low: filled again\n");
    }
    if(last.at>=0 && now-last.at<1.0) return;
    double swap_ms=0,sound_ms=0;unsigned timer_us=0;
    const Second s=sample(now,swap_ms,timer_us,sound_ms),b=last;
    last=s;
    if(b.at<0) return;
    const double dt=s.at-b.at;
    std::snprintf(line,sizeof line,"game %.1f/s, presents %.0f/s (new pictures %.0f), %llu gaps of 8 ms or more, swaps that waited %llu (longest %.1f ms), blanks measured %llu, timer up to %.1f ms late, sound %.0f ms, ran dry %llu",
        (s.fields-b.fields)/dt,(s.presents-b.presents)/dt,(s.pictures-b.pictures)/dt,(unsigned long long)(s.gaps-b.gaps),(unsigned long long)(s.waits-b.waits),swap_ms,
        (unsigned long long)(s.blanks-b.blanks),timer_us/1000.0,sound_ms,(unsigned long long)(s.dry-b.dry));
    if(told<watched && !away) {++told;std::fprintf(stderr,"[TTK window] +%d s: %s\n",told,line);}
}
}
