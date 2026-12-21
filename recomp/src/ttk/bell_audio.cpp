// D74: the belfry bells' voices. Note 667.
//
// Ring state, one per bell (the design chosen in the D74 study):
//   energy E decays with a 1.5 s time constant;
//   a strike adds its strength s when the restrike gate is open (no toll
//   sounding, or 0.7 s since the last toll), and a toll starts at gain
//   min(1, E); with the gate shut it adds s/4 and no new toll;
//   two tolls a bell at most: a third chokes the oldest over 0.3 s;
//   each strike also pings (a short synthesized metal hit) unless it is a
//   rocket, gain (0.35 s + 0.1) x 0.75, four pings a bell at most.
// So a Gatling burst swells one ringing bell with a patter of pings instead
// of restarting the toll a dozen times a second, and two pistol shots a
// second apart ring as two strokes.
//
// The toll is the tidied "Creepy Bell Fx" (recomp/assets/audio/bell-toll.wav,
// note in its README), resampled for each bell's pitch (rate 2^(n/12)).
// Positional: full level within 1536 units, then 1/d, fading to nothing
// between 12000 and 18000; panned by the view's right axis (never past 60%,
// a bell this size is wide). The SOUND effects slider scales it, a pause
// holds every voice (20 ms slew), a load, a level change or Vanilla fades
// them out over 150 ms.
// Developer: DNTTK_BELL_GAIN=<factor> scales the toll and pings (default 1),
// DNTTK_BELL_TRACE=1 a line per strike.
#include "bell_audio.h"
#include "bell_toll_pcm.h"
#include "pc_input.h"
#include "modern_controls.h"
#include "mod_plugins.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
constexpr unsigned toll_frames=sizeof(bell_toll_pcm)/sizeof(bell_toll_pcm[0]);
constexpr double rate=44100,two_pi=6.283185307179586;
constexpr double energy_tau=1.5,restrike_gate=0.7,choke_seconds=0.3,forget_seconds=0.15;
constexpr int tolls_per_bell=2,pings_per_bell=4,voice_max=16,partial_max=5;
constexpr double toll_level=0.85,ping_level=0.55;

struct Voice {
    bool live=false,ping=false;
    int bell=0;
    double pos=0,step=1,gain=1;        // toll: cursor and rate
    double fade=1,fade_step=0;         // choke or forget
    uint64_t start=0;
    // ping: decaying partials (rotating phasors) and a click
    int np=0;double re[partial_max]{},im[partial_max]{},cr[partial_max]{},ci[partial_max]{};
    double click=0,click_decay=0;uint32_t noise=1;double age=0;
};
struct Ring {double energy=0,energy_at=0,last_toll=-1e9;double p[3]{};};

Voice voices[voice_max];
Ring rings[ttk::bell_max];
uint64_t clock_frames=0;      // gameplay time mixed
uint32_t loads=0;bool loads_known=false;
double run=1;                 // the pause slew
double listener[3]{},right[2]={1,0};
uint32_t rng=0x2545f491u;
unsigned strikes=0,tolls_started=0,tolls_choked=0,pings_started=0,pings_refused=0,gated=0;

double now() {return double(clock_frames)/rate;}
double level() {
    static const double g=[]{const char* t=std::getenv("DNTTK_BELL_GAIN");const double v=t?std::atof(t):1.0;return v>=0 && v<8?v:1.0;}();
    return g;
}
bool trace() {static const bool t=std::getenv("DNTTK_BELL_TRACE")!=nullptr;return t;}
double random01() {rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return (rng&0xffffff)/16777216.0;}
void spatial(const double* p,double& left,double& rightg) {
    const double dx=p[0]-listener[0],dy=p[1]-listener[1],dz=p[2]-listener[2];
    const double d=std::sqrt(dx*dx+dy*dy+dz*dz);
    double g=d<1536?1.0:1536/d;
    const double t=std::clamp((d-12000)/6000,0.0,1.0);
    g*=1-t*t*(3-2*t);
    const double h=std::hypot(dx,dz);
    const double pan=h>1?std::clamp((dx*right[0]+dz*right[1])/h,-1.0,1.0)*0.6:0.0;
    left=g*std::min(1.0,1-pan);rightg=g*std::min(1.0,1+pan);
}
Voice* free_voice(bool for_toll) {
    for(Voice& v:voices) if(!v.live) return &v;
    // Full: a toll takes the oldest ping, else nothing (a ping never steals).
    if(!for_toll) return nullptr;
    Voice* oldest=nullptr;
    for(Voice& v:voices) if(v.ping && (!oldest || v.start<oldest->start)) oldest=&v;
    return oldest;
}
void start_ping(int id,double gain,ttk::BellPing kind) {
    Voice* v=free_voice(false);
    if(!v) {++pings_refused;return;}
    *v=Voice{};v->live=true;v->ping=true;v->bell=id;v->start=clock_frames;v->gain=gain;
    // Light rounds: a bright tick; blades: a lower, longer clang.
    static const double light_f[]={1410,1856,2630,3420,4310},light_tau[]={0.09,0.07,0.05,0.035,0.025};
    static const double heavy_f[]={700,1028,1410,1856},heavy_tau[]={0.16,0.12,0.08,0.05};
    static const double amp[]={1,0.7,0.5,0.35,0.25};
    const bool heavy=kind==ttk::bell_ping_heavy;
    const double* f=heavy?heavy_f:light_f;const double* tau=heavy?heavy_tau:light_tau;
    v->np=heavy?4:5;
    const double detune=1+(random01()*2-1)*0.04;
    for(int k=0;k<v->np;++k) {
        const double w=two_pi*f[k]*detune/rate,decay=std::exp(-1/(tau[k]*rate));
        v->cr[k]=std::cos(w)*decay;v->ci[k]=std::sin(w)*decay;
        v->re[k]=0;v->im[k]=amp[k]*0.32;   // sin phase: starts at zero
    }
    v->click=0.35;v->click_decay=std::exp(-1/(0.0015*rate));v->noise=rng|1;
    ++pings_started;
}
void clear_all() {for(Voice& v:voices) v.live=false;for(Ring& r:rings) r=Ring{};}
}

namespace ttk {
const int16_t* bell_pcm_data(unsigned& frames) {frames=toll_frames;return bell_toll_pcm;}
void bell_listener(double x,double y,double z,double rx,double rz) {
    listener[0]=x;listener[1]=y;listener[2]=z;
    const double h=std::hypot(rx,rz);
    if(h>1e-6) {right[0]=rx/h;right[1]=rz/h;}
}
double bell_energy(int id) {
    if(id<0 || id>=bell_max) return 0;
    const Ring& r=rings[id];
    return r.energy*std::exp(-(now()-r.energy_at)/energy_tau);
}
void bell_strike(int id,const double p[3],double s,BellPing ping,double semitones) {
    if(id<0 || id>=bell_max || !(s>0)) return;
    if(!input_modernized() || !replay_gameplay_context()) return;
    const uint32_t generation=psx_mod_savestate_loads();
    if(!loads_known || generation!=loads) {clear_all();loads=generation;loads_known=true;}
    ++strikes;
    Ring& r=rings[id];
    for(int k=0;k<3;++k) r.p[k]=p[k];
    const double t=now();
    r.energy=bell_energy(id);r.energy_at=t;
    int sounding=0;Voice* oldest=nullptr;
    for(Voice& v:voices) if(v.live && !v.ping && v.bell==id && v.fade_step==0) {
        ++sounding;
        if(!oldest || v.start<oldest->start) oldest=&v;
    }
    const bool open=!sounding || t-r.last_toll>=restrike_gate;
    if(open) {
        r.energy+=s;r.last_toll=t;
        if(sounding>=tolls_per_bell && oldest) {oldest->fade_step=1/(choke_seconds*rate);++tolls_choked;}
        if(Voice* v=free_voice(true)) {
            *v=Voice{};v->live=true;v->bell=id;v->start=clock_frames;
            v->step=std::pow(2.0,semitones/12);v->gain=std::min(1.0,r.energy);
            ++tolls_started;
        }
    } else {
        r.energy+=0.25*s;++gated;
    }
    if(ping!=bell_ping_none) {
        int pings=0;
        for(const Voice& v:voices) pings+=v.live && v.ping && v.bell==id;
        if(pings<pings_per_bell) start_ping(id,(0.35*s+0.1)*0.75,ping);
        else ++pings_refused;
    }
    if(trace()) {
        double gl,gr;spatial(r.p,gl,gr);
        std::fprintf(stderr,"[bell] listener %.0f,%.0f,%.0f right %.2f,%.2f\n",listener[0],listener[1],listener[2],right[0],right[1]);
        std::fprintf(stderr,"[bell] strike bell=%d s=%.2f ping=%d semis=%.0f t=%.3f energy=%.2f left=%.2f right=%.2f %s\n",
                     id,s,int(ping),semitones,t,r.energy,gl,gr,open?"toll":"gated");
    }
}
void bell_audio_forget() {
    for(Voice& v:voices) if(v.live) {
        const double step=1/(forget_seconds*rate);
        if(v.fade_step<step) v.fade_step=step;
    }
}
void bell_audio_reset() {clear_all();run=1;}
void bell_voices(int& tolls,int& pings) {
    tolls=pings=0;
    for(const Voice& v:voices) if(v.live) (v.ping?pings:tolls)++;
}
void bell_audio_mix(int16_t* stereo,int frames) {
    if(!stereo || frames<=0) return;
    bool any=false;
    for(const Voice& v:voices) any|=v.live;
    if(!any) {run=1;return;}
    if(!input_modernized() || (loads_known && psx_mod_savestate_loads()!=loads)) bell_audio_forget();
    const bool playing=replay_gameplay_context();
    if(!playing && run<=0) return;   // paused: every voice holds
    const double gain=std::clamp(int32_t(psx_mod_read_word(0x800c39e0)),0,0x3fff)/double(0x3fff)*level();
    double pan[voice_max][2];
    for(int i=0;i<voice_max;++i) if(voices[i].live) spatial(rings[voices[i].bell].p,pan[i][0],pan[i][1]);
    int i=0;
    for(;i<frames;++i) {
        run+=std::clamp((playing?1.0:0.0)-run,-1.0/882,1.0/882);
        if(!playing && run<=0) break;
        double l=0,r=0;
        for(int k=0;k<voice_max;++k) {
            Voice& v=voices[k];
            if(!v.live) continue;
            double x;
            if(v.ping) {
                double sum=0;
                for(int p=0;p<v.np;++p) {
                    const double re=v.re[p]*v.cr[p]-v.im[p]*v.ci[p],im=v.re[p]*v.ci[p]+v.im[p]*v.cr[p];
                    v.re[p]=re;v.im[p]=im;sum+=im;
                }
                v.noise^=v.noise<<13;v.noise^=v.noise>>17;v.noise^=v.noise<<5;
                sum+=v.click*((v.noise&0xffff)/32768.0-1);v.click*=v.click_decay;
                x=sum*v.gain*ping_level;
                if((v.age+=1)>rate*0.6) v.live=false;
            } else {
                const unsigned at=unsigned(v.pos);
                if(at+1>=toll_frames) {v.live=false;continue;}
                const double f=v.pos-at;
                x=(bell_toll_pcm[at]*(1-f)+bell_toll_pcm[at+1]*f)/32768.0*v.gain*toll_level;
                v.pos+=v.step;
            }
            if(v.fade_step>0) {v.fade-=v.fade_step;if(v.fade<=0) {v.live=false;continue;}x*=v.fade;}
            l+=x*pan[k][0];r+=x*pan[k][1];
        }
        const double g=gain*run*32768;
        stereo[2*i]=int16_t(std::clamp(int(stereo[2*i])+int(std::lround(l*g)),-32768,32767));
        stereo[2*i+1]=int16_t(std::clamp(int(stereo[2*i+1])+int(std::lround(r*g)),-32768,32767));
    }
    if(playing) clock_frames+=unsigned(i);
}
const char* bell_audio_json() {
    static char out[384];int t,p;bell_voices(t,p);
    std::snprintf(out,sizeof out,"{\"strikes\":%u,\"tolls\":%u,\"choked\":%u,\"gated\":%u,\"pings\":%u,\"pings_refused\":%u,\"voices_toll\":%d,\"voices_ping\":%d,\"energy\":[%.2f,%.2f,%.2f,%.2f]}",
                  strikes,tolls_started,tolls_choked,gated,pings_started,pings_refused,t,p,bell_energy(0),bell_energy(1),bell_energy(2),bell_energy(3));
    return out;
}
}
