// D39B: Duke3D palfrom-style screen flashes (screen_flash.h, note 370).
// The record lives in mod memory; Polymorph's present tint draws it.
#include "screen_flash.h"
#include "near_clip.h"
#include "live_env.h"
#include "mod_plugins.h"
#include "psx_sdl.h"
#include "pc_input.h"
#include "level_select.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ttk {
namespace {
constexpr uint32_t colour_tag=0x39000000u, level_tag=0x5d390000u;
constexpr uint32_t frame_delta=0x800d21fc, game_mode=0x800bcbb0, paused=0x800be568, suspended=0x800d2540;
double now_ms() {return 1000.0*(double)SDL_GetPerformanceCounter()/(double)SDL_GetPerformanceFrequency();}
// Host time and frame delta of the last player update (live fade).
double tick_ms=0; uint32_t tick_delta=flash_tic; uint64_t updates=0, starts=0;
std::atomic<uint32_t> requested{0};
std::atomic<uint64_t> request_count{0};
uint32_t held=0;
struct Note {double t; float w; int16_t slot; bool drawn;};
Note notes[2048]; unsigned notes_n=0;
char damage_note[96]=""; uint64_t damage_notes=0;
char pickup_note[96]=""; uint64_t pickup_notes=0;
std::atomic<uint32_t> hurt_request{0};
}

FlashState screen_flash_read() {
    FlashState s;
    const uint32_t a=near_clip_flash_record();
    if(!a) return s;
    const uint32_t c=psx_mod_read_word(a), l=psx_mod_read_word(a+4);
    if((c&0xff000000u)!=colour_tag || (l&0xffff0000u)!=level_tag) return s;
    s.level=std::min<uint32_t>(l&0xffff,flash_level_max);
    s.seq=(uint8_t)((c>>18)&0x3f); s.r=(uint8_t)((c>>12)&0x3f); s.g=(uint8_t)((c>>6)&0x3f); s.b=(uint8_t)(c&0x3f);
    return s;
}
namespace {
void write(const FlashState& s) {
    const uint32_t a=near_clip_flash_record();
    if(!a) return;
    psx_mod_write_word(a,colour_tag|(uint32_t)(s.seq&0x3f)<<18|(uint32_t)(s.r&0x3f)<<12|(uint32_t)(s.g&0x3f)<<6|(s.b&0x3f));
    psx_mod_write_word(a+4,level_tag|std::min(s.level,flash_level_max));
}
}
void screen_flash(int intensity,int r,int g,int b) {
    FlashState s=screen_flash_read();
    s.seq=(uint8_t)((s.seq+1)&0x3f);
    s.level=(uint32_t)std::clamp(intensity,0,255)*flash_tic;
    s.r=(uint8_t)std::clamp(r,0,63); s.g=(uint8_t)std::clamp(g,0,63); s.b=(uint8_t)std::clamp(b,0,63);
    write(s);
    ++starts;
}
void screen_flash_request(int intensity,int r,int g,int b,bool hold) {
    ++request_count;
    requested.store(1u<<31|(hold?1u<<30:0u)|(uint32_t)std::clamp(intensity,0,255)<<18|(uint32_t)std::clamp(r,0,63)<<12|(uint32_t)std::clamp(g,0,63)<<6|(uint32_t)std::clamp(b,0,63));
}
// Before anything this update starts: a flash started now is drawn at its
// full intensity with this frame, then falls one step per tic.
void screen_flash_update() {
    FlashState s=screen_flash_read();
    if(s.level) {
        const int16_t delta=(int16_t)psx_mod_read_half(frame_delta);
        if(delta>0) {s.level=(uint32_t)delta<s.level?s.level-(uint32_t)delta:0; write(s); tick_delta=(uint32_t)delta;}
    }
    tick_ms=now_ms(); ++updates;
    uint32_t q=requested.exchange(0);
    if(q) held=q&(1u<<30)?q:0;
    else q=held;
    if(q)
        screen_flash((int)((q>>18)&0xff),(int)((q>>12)&0x3f),(int)((q>>6)&0x3f),(int)(q&0x3f));
}
uint64_t screen_flash_update_count() {return updates;}

// D36P teleport flash. Times are host milliseconds (now_ms); 0 = not set.
namespace {
std::atomic<double> tp_depart{0},tp_arrive{0},tp_exit{0},tp_stats{0};
std::atomic<uint64_t> tp_departs{0},tp_arrivals{0},tp_exits{0};
constexpr double tp_rise=60,tp_peak=0.88,tp_fall=260,tp_white=0.97,tp_white_rise=120,tp_fade=320,tp_timeout=1500;
constexpr float tp_r=215.f/255.f,tp_g=235.f/255.f,tp_b=1.f;
double tp_ramp(double t,double len) {return std::clamp(t/len,0.0,1.0);}
}
void teleport_flash_depart() {tp_exit.store(0);tp_stats.store(0);tp_arrive.store(0);tp_depart.store(now_ms());++tp_departs;}
void teleport_flash_arrive() {if(tp_depart.load()>0 && tp_exit.load()==0){tp_arrive.store(now_ms());++tp_arrivals;}}
void teleport_flash_exit() {
    const double t=now_ms();
    // A pad-less exit (a room, an object, a boss kill) has no departure beam.
    if(tp_depart.load()<=0 || t-tp_depart.load()>tp_timeout) tp_depart.store(t);
    tp_stats.store(0);tp_exit.store(t);++tp_exits;
}
bool teleport_flash_live(float rgbw[4]) {
    const double d=tp_depart.load();
    if(d<=0) return false;
    const double t=now_ms(),e=tp_exit.load(),a=tp_arrive.load();
    double w=0;
    if(e>0) {
        // Exit option 2: white until the statistics screen, then fade it up.
        if(psx_mod_read_half(game_mode)!=1) {
            double s=tp_stats.load();
            if(s<=0) {s=t;tp_stats.store(s);}
            w=tp_white*(1-tp_ramp(t-s,tp_fade));
            if(w<=0) {tp_depart.store(0);tp_exit.store(0);tp_stats.store(0);return false;}
        } else if(t-e>4000) {
            w=std::max(0.0,tp_white*(1-tp_ramp(t-e-4000,tp_fade)));   // safety: no statistics came
        } else w=std::max(tp_peak*tp_ramp(t-d,tp_rise),tp_peak+(tp_white-tp_peak)*tp_ramp(t-e,tp_white_rise));
    } else if(a>0) {
        const double k=1-tp_ramp(t-a,tp_fall);
        w=tp_peak*k*k;          // eases out: most of the white is gone in the first half
        if(w<=0) {tp_depart.store(0);tp_arrive.store(0);return false;}
    } else {
        w=tp_peak*tp_ramp(t-d,tp_rise);
        if(t-d>tp_timeout) {w=std::max(0.0,tp_peak*(1-tp_ramp(t-d-tp_timeout,tp_fall)));if(w<=0){tp_depart.store(0);return false;}}
    }
    if(w<=0) return false;
    rgbw[0]=tp_r;rgbw[1]=tp_g;rgbw[2]=tp_b;rgbw[3]=(float)w;
    return true;
}
const char* teleport_flash_json() {
    static char text[160];
    const char* phase=tp_depart.load()<=0?"idle":tp_exit.load()>0?(tp_stats.load()>0?"statistics":"exit"):tp_arrive.load()>0?"arrive":"depart";
    std::snprintf(text,sizeof text,"{\"phase\":\"%s\",\"departs\":%llu,\"arrivals\":%llu,\"exits\":%llu}",phase,
        (unsigned long long)tp_departs.load(),(unsigned long long)tp_arrivals.load(),(unsigned long long)tp_exits.load());
    return text;
}
FlashOption screen_flash_option() {return flash_option_parse(ttk_live_env("DNTTK_SCREEN_FLASHES"));}
bool screen_flash_classic() {return ttk_world_classic()!=0;}
bool screen_flash_steps() {
    static const bool v=[]{const char* t=std::getenv("DNTTK_FLASH_STEPS");return t && t[0]=='1';}();
    return v;
}
bool screen_flash_live(float rgbw[4]) {
    if(psx_mod_read_half(game_mode)!=1 || psx_mod_read_half(suspended)) return false;
    const FlashState s=screen_flash_read();
    if(!s.level) return false;
    const bool hold=psx_mod_read_half(paused)!=0;   // paused: frozen, still drawn (Duke3D)
    const double since=now_ms()-tick_ms;
    if(!hold && since>500.0) return false;           // no player update: a load or a scene
    double level=s.level;
    // Carry the fade on from the last update by at most one update's step
    // (exactly where the next update lands), so 60 Hz presents of a 30 Hz
    // game frame show two levels, not one.
    if(!hold && !screen_flash_steps()) level-=std::min(since*0.3,(double)tick_delta);
    return flash_rgbw(s,level,rgbw);
}
void screen_flash_damage_note(const char* note) {
    std::snprintf(damage_note,sizeof damage_note,"%s",note); ++damage_notes;
}
void screen_flash_pickup_note(const char* note) {
    std::snprintf(pickup_note,sizeof pickup_note,"%s",note); ++pickup_notes;
}
void screen_flash_test_hurt(int type,int amount) {
    hurt_request.store(1u<<31|(uint32_t)std::clamp(type,0,255)<<16|(uint32_t)std::clamp(amount,0,0xffff));
}
bool screen_flash_take_hurt(int& type,int& amount) {
    const uint32_t q=hurt_request.exchange(0);
    if(!q) return false;
    type=(int)((q>>16)&0xff); amount=(int)(q&0xffff);
    return true;
}
void screen_flash_note(int slot,const float rgbw[4],bool drawn) {
    notes[notes_n++%2048]={now_ms(),drawn?rgbw[3]:0.f,(int16_t)slot,drawn};
}
const char* screen_flash_json(uint64_t asked,uint64_t drawn,const float last[4]) {
    static char buffer[65536];
    const FlashState s=screen_flash_read();
    int n=std::snprintf(buffer,sizeof buffer,"{\"record\":\"0x%08x\",\"level\":%u,\"rgb\":[%u,%u,%u],\"seq\":%u,\"steps\":%s,\"option\":\"%s\",\"requests\":%llu,\"updates\":%llu,\"starts\":%llu,\"damage_hits\":%llu,\"damage\":\"%s\",\"pickups\":%llu,\"pickup\":\"%s\","
        "\"tint_asked\":%llu,\"tint_drawn\":%llu,\"tint_last\":[%.4f,%.4f,%.4f,%.5f],\"notes\":\"",
        near_clip_flash_record(),s.level,s.r,s.g,s.b,s.seq,screen_flash_steps()?"true":"false",flash_option_name(screen_flash_option()),(unsigned long long)request_count,(unsigned long long)updates,(unsigned long long)starts,(unsigned long long)damage_notes,damage_note,(unsigned long long)pickup_notes,pickup_note,
        (unsigned long long)asked,(unsigned long long)drawn,last[0],last[1],last[2],last[3]);
    // Per present, oldest first: "host ms/slot/weight".
    const unsigned first=notes_n>2048?notes_n-2048:0;
    for(unsigned i=first;i<notes_n && n<(int)sizeof buffer-48;++i) {
        const Note& e=notes[i%2048];
        n+=std::snprintf(buffer+n,sizeof buffer-n,"%.3f/%d/%.5f ",e.t,e.slot,e.w);
    }
    std::snprintf(buffer+n,sizeof buffer-n,"\"}");
    return buffer;
}
// D39C: "palfrom <intensity> [r] [g] [b]" (alias "flash") at the backtick
// console, palfrom's own arguments and rules. The console thread queues it;
// the next player update starts it. The console closes so the flash is seen.
bool flash_console_command(const char* line,void (*say)(const char*),bool& close) {
    const char* args=nullptr;
    for(const char* name:{"palfrom","flash"}) {
        const size_t n=std::strlen(name);
        if(!std::strncmp(line,name,n) && (!line[n] || line[n]==' ')) args=line+n;
    }
    if(!args) return false;
    close=false;
    int v[4];
    if(const char* refusal=flash_parse_palfrom(args,v)) {
        char reply[128];
        std::snprintf(reply,sizeof reply,"palfrom: %s. Usage: palfrom I [R G B] (I 0-255, R G B 0-63)",refusal);
        say(reply);
        return true;
    }
    if(!input_modernized()) {say("Screen flashes are Modernized only (Vanilla never flashes).");return true;}
    if(screen_flash_classic()) {say("Screen flashes need the Polymorph renderer (OPTIONS > DISPLAY > RENDERER).");return true;}
    if(psx_mod_read_half(game_mode)!=1) {say("Screen flashes show in play only: start or load a game first.");return true;}
    screen_flash_request(v[0],v[1],v[2],v[3]);
    char reply[128];
    const FlashOption o=screen_flash_option();
    std::snprintf(reply,sizeof reply,"palfrom %d %d %d %d%s",v[0],v[1],v[2],v[3],
        o==FlashOption::Off?" (not drawn: SCREEN FLASHES is OFF)":o==FlashOption::Reduced?" (SCREEN FLASHES REDUCED)":"");
    say(reply);
    close=true;
    return true;
}
}
