// D45: MINER 69ER's drill approach ambience (drill_ambience.h).
#include "psx_replay_local.h"
#include "drill_ambience.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <map>
extern "C" uint32_t psx_mod_savestate_loads();
extern "C" uint32_t psx_mod_read_word(uint32_t addr);
namespace ttk {bool input_modernized();bool replay_gameplay_context();}
namespace {
using namespace ttk;
constexpr double rate=44100,pi=3.14159265358979323846;
// The mixer page's graph: source -> lowpass (muffle) -> gain -> stereo panner
// -> master 0.8. A "now and then" hit plays at 0.7..1 of its layer's volume
// every every_s * (0.5..1.5) s, the first within min(every_s, 6) s.
constexpr double page_master=0.8;
struct Layer {int scene;uint32_t id;bool bed;float volume,pan,muffle,pitch,every;};
// The user's mix (2026-12-20), as the page copied it. Pitch in semitones.
const Layer mix[]={
    {drill_scene_landmark,0x17003,true,0.25f,0.3f,0.6f,0,0},
    {drill_scene_landmark,0x1700d,true,0.15f,0.3f,0.7f,0,0},
    {drill_scene_landmark,0x18001,false,0.25f,0.3f,0.6f,0,12},
    {drill_scene_corridor,0xd000,true,0.25f,0.2f,0.6f,0,0},
    {drill_scene_corridor,0x17003,true,0.4f,0.2f,0.4f,0,0},
    {drill_scene_corridor,0x1700d,true,0.35f,0,0.5f,0,0},
    {drill_scene_corridor,0x18001,false,0.4f,0.2f,0.4f,0,9},
    {drill_scene_corridor,0xd009,false,0.25f,-0.3f,0.5f,0,25},
    {drill_scene_corridor,0x7008,false,0.2f,0.2f,0.5f,0,40},
    {drill_scene_ledge,0xd000,true,0.55f,0,0.3f,0,0},
    {drill_scene_ledge,0xd006,true,0.3f,0,0.3f,0,0},
    {drill_scene_ledge,0x17003,true,0.4f,0,0.3f,0,0},
    {drill_scene_ledge,0x1700d,true,0.5f,0,0.3f,0,0},
    {drill_scene_ledge,0x18001,false,0.5f,0,0.25f,0,7},
    {drill_scene_ledge,0x7008,false,0.3f,0,0.3f,0,35},
    {drill_scene_pit,0xd000,true,0.9f,0,0,0,0},
    {drill_scene_pit,0xd006,true,0.76f,0,0,0,0},
    {drill_scene_pit,0x1700d,true,0.89f,0,0,0,0},
    {drill_scene_pit,0x17003,true,0.3f,0,0.1f,0,0},
    {drill_scene_pit,0x18001,false,0.61f,0,0,0,6},
    {drill_scene_pit,0x17006,true,0.71f,0,0,0,0},
    {drill_scene_pit,0x7008,false,0.4f,0,0.1f,0,30},
    {drill_scene_after,0xd000,true,0.3f,0,0.7f,0,0},
    {drill_scene_after,0x1700d,true,0.35f,0,0.6f,0,0},
    {drill_scene_after,0x17003,true,0.35f,0,0.5f,0,0},
    {drill_scene_after,0x18001,false,0.35f,0,0.6f,0,10},
};
constexpr int layers=sizeof mix/sizeof mix[0];
struct Sound {std::vector<float> pcm;size_t loop_start=0;bool loops=false;double step=1;};
std::map<uint32_t,Sound> sounds;
std::atomic<bool> ready{false};
// Web Audio's lowpass (RBJ, its Q of 1 dB) at 20000 * 0.03^muffle Hz.
struct Filter {
    bool on=false;double b0=1,b1=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0;
    void set(float muffle) {
        const double f=20000*std::pow(0.03,muffle);
        on=f<rate*0.45;if(!on) return;
        const double w=2*pi*f/rate,q=std::pow(10.0,1.0/20),al=std::sin(w)/(2*q),c=std::cos(w),a0=1+al;
        b0=(1-c)/2/a0;b1=(1-c)/a0;b2=b0;a1=-2*c/a0;a2=(1-al)/a0;
    }
    double run(double x) {if(!on) return x;const double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=y;return y;}
};
struct Hit {bool on=false;double pos=0;float gain=1;};
struct Voice {Filter f;const Sound* s=nullptr;double step=1,pos=0,next=-1;Hit hits[3];float left=0,right=0;};
Voice voices[layers];
std::atomic<float> target[drill_scenes];
float weight[drill_scenes]={};
std::atomic<float> level{0};
float gate=0;uint32_t loads=~0u;PSX_RL bool started=false;
PSX_RL_COPY(started)
uint32_t rng=0x2545f491u;
double rnd() {rng=rng*1664525u+1013904223u;return (rng>>8)/16777216.0;}
double tune() {
    static const double t=[]{const char* e=std::getenv("DNTTK_DRILL_AMBIENCE");return e?std::clamp(std::atof(e),0.0,400.0)/100:1.0;}();
    return t;
}
double sample(const Sound& s,double pos) {
    const size_t i=(size_t)pos,n=s.pcm.size();
    const double f=pos-(double)i;
    const float a=s.pcm[i%n],b=s.pcm[(i+1)%n];
    return a+(b-a)*f;
}
void start() {
    // Beds start at a random point of their loop; hits are scheduled when their scene is heard.
    for(int i=0;i<layers;++i) {
        Voice& v=voices[i];v=Voice{};
        const Layer& l=mix[i];
        v.f.set(l.muffle);
        const double x=(l.pan+1)/2*pi/2;v.left=(float)std::cos(x);v.right=(float)std::sin(x);
        auto it=sounds.find(l.id);
        if(it==sounds.end()) continue;
        v.s=&it->second;v.step=v.s->step*std::pow(2.0,l.pitch/12.0);
        if(l.bed) {const size_t from=v.s->loops?v.s->loop_start:0;v.pos=from+rnd()*(double)(v.s->pcm.size()-from);}
    }
    for(float& w:weight) w=0;
    started=true;
}
}
namespace ttk {
const std::vector<DrillAmbienceSource>& drill_ambience_sources() {
    static const std::vector<DrillAmbienceSource> s={{0xd000,2},{0xd006,2},{0xd009,2},{0x7008,2},{0x17003,9},{0x1700d,9},{0x17006,9},{0x18001,10}};
    return s;
}
std::vector<float> drill_ambience_decode(const uint8_t* blocks,size_t size,size_t& loop_start,bool& loops) {
    static const int f0[5]={0,60,115,98,122},f1[5]={0,0,-52,-55,-60};
    std::vector<float> out;loop_start=0;loops=false;
    int h1=0,h2=0;
    for(size_t b=0;b+16<=size;b+=16) {
        const uint8_t* k=blocks+b;
        const int shift=std::min(k[0]&15,12);int filter=(k[0]>>4)&15;if(filter>4) filter=0;
        if(k[1]&4) loop_start=out.size();
        for(int i=0;i<28;++i) {
            int s4=(k[2+i/2]>>(4*(i&1)))&15;if(s4&8) s4-=16;
            int s=((s4<<12)>>shift)+((h1*f0[filter]+h2*f1[filter]+32)>>6);
            s=std::clamp(s,-32768,32767);h2=h1;h1=s;out.push_back(s/32768.0f);
        }
        if(k[1]&1) {loops=(k[1]&2)!=0;break;}
    }
    if(!loops || loop_start>=out.size()) loop_start=0;
    return out;
}
void drill_ambience_sound(uint32_t id,std::vector<float> pcm,size_t loop_start,bool loops,double step) {
    if(pcm.size()<2) return;
    Sound& s=sounds[id];s.pcm=std::move(pcm);s.loop_start=std::min(loop_start,s.pcm.size()-1);s.loops=loops;s.step=step;
    bool all=true;for(const auto& src:drill_ambience_sources()) all&=sounds.count(src.id)!=0;
    started=false;
    ready.store(all,std::memory_order_release);
}
bool drill_ambience_ready() {return ready.load(std::memory_order_acquire);}
void drill_ambience_target(const float (&w)[drill_scenes]) {for(int s=0;s<drill_scenes;++s) target[s].store(std::clamp(w[s],0.0f,1.0f),std::memory_order_relaxed);}
float drill_ambience_level() {return level.load(std::memory_order_relaxed);}
void drill_ambience_reset() {started=false;gate=0;level.store(0);}
void drill_ambience_mix(int16_t* stereo,int frames) {
    if(!stereo || frames<=0 || !drill_ambience_ready()) return;
    if(!input_modernized()) {drill_ambience_reset();return;}
    if(loads!=psx_mod_savestate_loads()) {loads=psx_mod_savestate_loads();started=false;}
    if(!started) start();
    bool any=false;for(int s=0;s<drill_scenes;++s) any|=weight[s]>0 || target[s].load(std::memory_order_relaxed)>0;
    if(!any) {level.store(0);return;}
    // Pause and menus: a short fade out, the sounds held where they are.
    const bool play=replay_gameplay_context();
    if(!play && gate<=0) return;
    const double fx=std::clamp(int32_t(psx_mod_read_word(0x800c39e0)),0,0x3fff)/double(0x3fff);
    const double gain=page_master*fx*tune()*32767;
    float goal[drill_scenes];for(int s=0;s<drill_scenes;++s) goal[s]=target[s].load(std::memory_order_relaxed);
    constexpr float slew=(float)(1/(1.5*rate)),gate_step=(float)(1/(0.05*rate));
    for(int n=0;n<frames;++n) {
        for(int s=0;s<drill_scenes;++s) weight[s]+=std::clamp(goal[s]-weight[s],-slew,slew);
        gate=std::clamp(gate+(play?gate_step:-gate_step),0.0f,1.0f);
        if(gate<=0) break;
        double left=0,right=0;
        for(int i=0;i<layers;++i) {
            const Layer& l=mix[i];Voice& v=voices[i];
            const float w=weight[l.scene];
            if(!v.s) continue;
            const Sound& s=*v.s;const double step=v.step;
            double x=0;
            if(l.bed) {
                if(w<=0) continue;
                const size_t from=s.loops?s.loop_start:0,len=s.pcm.size()-from;
                x=sample(s,v.pos)*l.volume;
                v.pos+=step;while(v.pos>=(double)s.pcm.size()) v.pos-=(double)len;
            } else {
                if(w<=0) {v.next=-1;bool live=false;for(const Hit& h:v.hits) live|=h.on;if(!live) continue;}
                else if(v.next<0) v.next=rnd()*std::min(l.every,6.0f)*rate;
                if(w>0 && --v.next<=0) {
                    v.next=l.every*(0.5+rnd())*rate;
                    Hit* h=&v.hits[0];for(Hit& c:v.hits) if(!c.on) {h=&c;break;}
                    *h=Hit{true,0,(float)(0.7+0.3*rnd())};
                }
                for(Hit& h:v.hits) {
                    if(!h.on) continue;
                    x+=sample(s,h.pos)*h.gain*l.volume;
                    h.pos+=step;if(h.pos>=(double)s.pcm.size()-1) h.on=false;
                }
            }
            const double y=v.f.run(x)*w;
            left+=y*v.left;right+=y*v.right;
        }
        const double g=gain*gate;
        stereo[2*n]=int16_t(std::clamp(int(stereo[2*n])+(int)std::lround(left*g),-32768,32767));
        stereo[2*n+1]=int16_t(std::clamp(int(stereo[2*n+1])+(int)std::lround(right*g),-32768,32767));
    }
    float sum=0;for(float w:weight) sum+=w;
    level.store(std::min(1.0f,sum),std::memory_order_relaxed);
}
}
