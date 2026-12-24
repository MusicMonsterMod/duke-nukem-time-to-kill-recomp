// D09C: the one rumble mixer, its settings and its console command. The game's
// events are in rumble.inc; documentation/694-d09c-controller-rumble.md.
#include "rumble.h"
#include "pc_input.h"
#include "live_env.h"
#include "mod_plugins.h"
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
namespace ttk {
static std::mutex lock;
static RumbleMixer mixer;
static double sample_until;          // a menu sample or a console audition plays anywhere
static float sample_strength=-1;     // the menu row's unconfirmed value
static int audition_bed=-1;
static uint16_t sent[RumbleMixer::seats][2];
static uint64_t frames,active_frames;
static bool trace() {static const bool on=std::getenv("DNTTK_RUMBLE_TRACE")!=nullptr;return on;}
static bool two_players() {return psx_mod_read_word(0x800c27bc)==2;}

int rumble_strength() {
    const char* v=ttk_live_env("DNTTK_VIBRATION");char* end=nullptr;
    const double d=v?std::strtod(v,&end):100;
    return v && (end==v || !(d>=0 && d<=100)) ? 100 : (int)std::lround(d);
}
void rumble_play(Rumble r,unsigned seat,float gain,float stretch,float delay) {
    if(!input_modernized()) return;
    const std::lock_guard<std::mutex> g(lock);
    mixer.play(seat,r,input_clock_ms(),gain,stretch,delay);
    if(trace()) std::fprintf(stderr,"[TTK rumble] %.1f seat %u %s gain %.2f stretch %.2f\n",input_clock_ms(),seat,rumble_spec(r).name,gain,stretch);
}
void rumble_bed(RumbleBed b,unsigned seat,float gain) {
    if(!input_modernized()) return;
    const std::lock_guard<std::mutex> g(lock);
    mixer.bed(seat,b,input_clock_ms(),gain);
}
double rumble_quiet_ms(unsigned seat) {const std::lock_guard<std::mutex> g(lock);return mixer.quiet_ms(seat,input_clock_ms());}
void rumble_stop() {const std::lock_guard<std::mutex> g(lock);for(unsigned s=0;s<RumbleMixer::seats;++s) mixer.stop(s);}
void rumble_preview(int percent) {
    if(!input_modernized() || input_prompt_device()==PromptDevice::Keyboard) return;
    const std::lock_guard<std::mutex> g(lock);
    const double now=input_clock_ms();
    mixer.stop(0);sample_strength=percent/100.0f;sample_until=now+rumble_length(Rumble::preview);
    mixer.play(0,Rumble::preview,now);
}
bool rumble_output(unsigned seat,uint16_t& low,uint16_t& high) {
    low=high=0;
    if(!input_modernized()) return false;
    if(seat>=RumbleMixer::seats) return true;
    const bool playing=rumble_context(seat);   // before the lock: it may start effects
    const std::lock_guard<std::mutex> g(lock);
    const double now=input_clock_ms();
    const bool sample=seat==0 && now<sample_until;
    if(!sample) {
        if(seat==0) {sample_strength=-1;audition_bed=-1;}
        // One player: only while the pad is the device in use, so a pad lying
        // on the desk stays quiet. Two players: each pad is its player's own.
        if(!two_players() && (seat!=0 || input_prompt_device()==PromptDevice::Keyboard)) mixer.stop(seat);
        else if(!playing) mixer.stop(seat,true);
    } else if(audition_bed>=0) mixer.bed(0,(RumbleBed)audition_bed,now);
    const float strength=sample && sample_strength>=0 ? sample_strength : rumble_strength()/100.0f;
    const RumbleLevel l=mixer.mix(seat,now);
    low=RumbleMixer::motor(l.low,strength);high=RumbleMixer::motor(l.high,strength);
    ++frames;if(low || high) ++active_frames;
    if(trace() && (low!=sent[seat][0] || high!=sent[seat][1]))
        std::fprintf(stderr,"[TTK rumble] %.1f seat %u out %u %u\n",now,seat,low,high);
    sent[seat][0]=low;sent[seat][1]=high;
    return true;
}
// Backtick console: "rumble" lists the effects, "rumble <name>" plays one.
bool rumble_console_command(const char* line,void (*say)(const char*),bool& close) {
    close=false;
    if(std::strncmp(line,"rumble",6) || (line[6] && line[6]!=' ')) return false;
    if(!input_modernized()) {say("Rumble: Modernized profile only (Vanilla plays the game's own)");return true;}
    const char* arg=line+6;while(*arg==' ') ++arg;
    size_t n=std::strlen(arg);while(n && arg[n-1]==' ') --n;
    auto is=[&](const char* name) {return std::strlen(name)==n && !std::strncmp(arg,name,n);};
    float length=0;Rumble r{};int bed=-1;
    for(size_t i=0;i<(size_t)Rumble::count && n;++i) if(is(rumble_spec((Rumble)i).name)) {r=(Rumble)i;length=rumble_length(r);}
    for(size_t i=0;i<(size_t)RumbleBed::count && n;++i) if(is(rumble_bed_spec((RumbleBed)i).name)) {bed=(int)i;length=2500;}
    if(!length) {
        std::string names="Rumble: rumble <name>. ";
        for(size_t i=0;i<(size_t)Rumble::count;++i) {names+=rumble_spec((Rumble)i).name;names+=", ";}
        for(size_t i=0;i<(size_t)RumbleBed::count;++i) {names+=rumble_bed_spec((RumbleBed)i).name;names+=i+1<(size_t)RumbleBed::count?", ":"";}
        say(names.c_str());return true;
    }
    if(!rumble_strength()) {say("Rumble: VIBRATION is OFF in OPTIONS > CONTROLS");return true;}
    {
        const std::lock_guard<std::mutex> g(lock);
        const double now=input_clock_ms();
        mixer.stop(0);audition_bed=bed;sample_strength=-1;sample_until=now+length;
        if(bed<0) mixer.play(0,r,now);
    }
    char reply[96];std::snprintf(reply,sizeof reply,"Rumble: %s, %.0f ms",bed<0?rumble_spec(r).name:rumble_bed_spec((RumbleBed)bed).name,length);
    say(reply);return true;
}
const char* rumble_json() {
    static char b[1536];
    const std::lock_guard<std::mutex> g(lock);
    int at=std::snprintf(b,sizeof b,"{\"strength\":%d,\"low\":%u,\"high\":%u,\"frames\":%llu,\"active\":%llu,\"plays\":{",
        rumble_strength(),sent[0][0],sent[0][1],(unsigned long long)frames,(unsigned long long)active_frames);
    bool first=true;
    for(size_t i=0;i<(size_t)Rumble::count;++i) if(mixer.plays[i]) {
        at+=std::snprintf(b+at,sizeof b-at,"%s\"%s\":%llu",first?"":",",rumble_spec((Rumble)i).name,(unsigned long long)mixer.plays[i]);first=false;
    }
    std::snprintf(b+at,sizeof b-at,"}}");
    return b;
}
}
