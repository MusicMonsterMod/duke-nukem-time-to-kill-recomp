// D39B: Duke3D palfrom-style screen flashes (screen_flash.h, note 370).
// The record lives in mod memory; Polymorph's present tint draws it.
#include "psx_replay_local.h"
#include "screen_flash.h"
#include "near_clip.h"
#include "live_env.h"
#include "mod_plugins.h"
#include "psx_sdl.h"
#include "pc_input.h"
#include "level_select.h"
#include "loading_logo.h"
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
double tick_ms=0; uint32_t tick_delta=flash_tic; PSX_RL uint64_t updates=0, starts=0;
PSX_RL_COPY(updates) PSX_RL_COPY(starts)
std::atomic<uint32_t> requested{0};
std::atomic<uint64_t> request_count{0};
uint32_t held=0;
struct Note {double t; float w; int16_t slot; bool drawn;};
Note notes[2048]; unsigned notes_n=0;
PSX_RL char damage_note[96]=""; PSX_RL uint64_t damage_notes=0;
PSX_RL_COPY(damage_notes)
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
std::atomic<double> tp_depart{0},tp_arrive{0};
std::atomic<uint64_t> tp_departs{0},tp_arrivals{0};
constexpr double tp_rise=60,tp_peak=0.88,tp_fall=260,tp_timeout=1500;
constexpr float tp_r=215.f/255.f,tp_g=235.f/255.f,tp_b=1.f;
double tp_ramp(double t,double len) {return std::clamp(t/len,0.0,1.0);}
}
void teleport_flash_depart() {tp_arrive.store(0);tp_depart.store(now_ms());++tp_departs;}
void teleport_flash_arrive() {if(tp_depart.load()>0){tp_arrive.store(now_ms());++tp_arrivals;}}
// D36Q: every level end plays the time slip: the picture shears into bands
// tinted time-travel blue and collapses to black, then the statistics fade
// up. The kind of end is read from what the game does, never a per-level
// table: a teleporter exit (a pad's beam-out, a portal) starts Duke's
// departure beam just before the exit state reaches 7 and no arrival
// follows; it flares blue-white first and the slip breaks the flash apart.
// Anything else (a trigger area, an object, a boss kill off a pad) is an
// area exit and slips at once. A level built later ends the right way for
// how it ends (note 622).
namespace {
std::atomic<double> le_exit{0},le_flare{0},le_slip{0},le_stats{0},le_stats_from{1};
std::atomic<int> le_vista{0};std::atomic<double> le_vista_t{0};
constexpr double le_vista_dim=0;   // D20L: the tint covers the menu layer too: no dim, as Quake
std::atomic<int> le_kind{0};
std::atomic<uint64_t> le_teleports{0},le_areas{0};
constexpr double le_flare_ms=120,le_slip_ms=600,le_in_ms=300,le_timeout=4000;
constexpr int le_bands=18;
constexpr float le_blue[3]={63.f/255.f,180.f/255.f,1.f};
double le_ease(double x) {x=std::clamp(x,0.0,1.0);return x*x*(3-2*x);}
const float* le_noise() {
    static float n[32];static bool done=false;
    if(!done) {uint64_t v=777;for(float& f:n){v=v*16807%2147483647;f=(float)v/2147483647.f;}done=true;}
    return n;
}
// Layers over the picture, in order: c, then the next over it (premultiplied).
struct Over {float p[3]={0,0,0},w=0;
    void add(const float* c,double a) {if(a<=0)return;a=std::min(a,1.0);for(int i=0;i<3;++i)p[i]=(float)(p[i]*(1-a)+c[i]*a);w=(float)(1-(1-w)*(1-a));}
    bool out(float rgbw[4]) const {if(w<=0)return false;for(int i=0;i<3;++i)rgbw[i]=p[i]/w;rgbw[3]=w;return true;}};
// Slip progress 0..1 (k), or -1 before it starts.
double le_k(double t) {const double s=le_slip.load();return t<s ? -1 : le_ease((t-s)/le_slip_ms);}
}
namespace {std::atomic<double> le_depart{0};}
LevelEndKind level_end_classify() {
    const double t=now_ms(),d=tp_depart.load();
    const bool tp=d>0 && tp_arrive.load()<=0 && t-d<=tp_timeout;
    le_depart.store(tp?d:0);
    return tp?LevelEndKind::Teleport:LevelEndKind::Area;
}
void level_end_start(LevelEndKind kind) {
    const double t=now_ms(),d=le_depart.load();
    // A teleporter's flare leads the slip only while it is still up (a slip
    // held back for Duke's line starts from the live view).
    const bool flare=kind==LevelEndKind::Teleport && d>0 && t-d<=le_flare_ms+180;
    tp_depart.store(0);tp_arrive.store(0);
    le_stats.store(0);le_stats_from.store(1);
    le_kind.store(kind==LevelEndKind::Teleport?1:0);le_flare.store(flare?d:0);
    le_slip.store(flare?std::max(t,d+le_flare_ms):t);le_exit.store(t);
    ++(kind==LevelEndKind::Teleport?le_teleports:le_areas);
}
LevelEndKind teleport_flash_exit() {
    const LevelEndKind k=level_end_classify();
    level_end_start(k);
    return k;
}
void level_end_vista(int phase) {
    le_vista_t.store(now_ms());le_vista.store(phase);
    if(phase==0) {le_stats.store(0);le_stats_from.store(1);}   // a following statistics page fades up from black
}
bool level_end_vista_on() {return le_vista.load()!=0;}
bool level_end_live(float rgbw[4]) {
    static const float vista_black[3]={0,0,0};
    if(const int v=le_vista.load()) {
        Over o;
        const double w=v==2 ? le_ease((now_ms()-le_vista_t.load())/screen_fade_out_ms) : le_vista_dim+(1-le_vista_dim)*(1-le_ease((now_ms()-le_vista_t.load())/le_in_ms));
        o.add(vista_black,w);
        return o.out(rgbw);
    }
    const double e=le_exit.load();
    if(e<=0) return false;
    const double t=now_ms();
    static const float black[3]={0,0,0},white[3]={tp_r,tp_g,tp_b};
    Over o;
    if(psx_mod_read_half(game_mode)!=1) {
        // The statistics screen: fade it up out of the black.
        double s=le_stats.load();
        if(s<=0) {s=t;le_stats.store(s);const double k=le_k(t);le_stats_from.store(k<0?0.0:k*k);}
        const double w=le_stats_from.load()*(1-le_ease((t-s)/le_in_ms));
        if(w<=0) {le_exit.store(0);le_stats.store(0);return false;}
        o.add(black,w);
        return o.out(rgbw);
    }
    if(t-e>le_timeout) {   // safety: no statistics came
        const double w=1-le_ease((t-e-le_timeout)/le_in_ms);
        if(w<=0) {le_exit.store(0);return false;}
        o.add(black,w);return o.out(rgbw);
    }
    const double k=le_k(t),f=le_flare.load();
    // The teleporter's flare (follows SCREEN FLASHES): up on departure, then
    // broken apart by the slip.
    if(f>0) {
        float fw[4]={white[0],white[1],white[2],(float)(tp_peak*tp_ramp(t-f,tp_rise)*(k<0?1:(1-k)*(1-k)))};
        if(flash_option_rgbw(screen_flash_option(),fw)) o.add(white,fw[3]);
    }
    if(k>=0) {o.add(le_blue,0.35*k);o.add(black,k*k);}
    return o.out(rgbw);
}
int level_end_shear(float off[32]) {
    if(le_exit.load()<=0 || psx_mod_read_half(game_mode)!=1) return 0;
    const double k=le_k(now_ms());
    if(k<=0 || k>=1) return 0;   // before the slip, or already black
    const float* n=le_noise();
    for(int i=0;i<le_bands;++i) off[i]=(float)((i%2?1:-1)*k*(0.25+n[i]*0.6));
    return le_bands;
}
// D17U1: fades through black into and out of the loading screens (note 654).
// Times are host milliseconds. A cut starts a fade-out: the present before it
// was kept (screen_fade_hold, while a cut can come), so that picture holds and
// fades to black; the screen under it switches unseen. Black holds until the
// next screen's first image (a loading image, or a composition in another game
// mode), then that screen fades up. A cut during a fade-in fades out from the
// weight it had reached.
namespace {
std::atomic<double> sf_cut{0},sf_in{0},sf_from{0},sf_loading{0};
std::atomic<int> sf_held{-1},sf_image{0},sf_mode{0},sf_other{1};
// D19AM: a fade of the title's picture under its menu (the menu layer and the
// red title stay; psx_mod_set_present_under), and a live one (the picture
// keeps moving as it darkens: our own vista changes) rather than held.
std::atomic<bool> sf_under{false},sf_live{false};
std::atomic<uint64_t> sf_under_fades{0};
std::atomic<uint64_t> sf_cuts{0},sf_held_cuts{0},sf_ins{0},sf_timeouts{0};
// D18F: the black after the startup movies waits for the loading screen
// itself (the title's own frames before it are not shown), for longer.
std::atomic<bool> sf_loading_only{false};
std::atomic<double> sf_black_limit{1500},sf_image_ms{0};
// Its first frames come in the fallback layout before the wide one: the
// fade-up starts once the loading screen has shown this long.
constexpr double sf_startup_settle_ms=250;
std::atomic<uint64_t> sf_startup_blacks{0};
const char* sf_why="none";
constexpr double sf_black_max=1500,sf_loading_gap=500,sf_startup_black_max=6000;
// Present thread only.
bool sf_kept=false;unsigned sf_mode_prev=0xffffu;
uint64_t sf_keeps=0;
bool sf_on() {return input_modernized() && !screen_flash_classic();}
bool sf_trace() {static const bool v=[]{const char* t=std::getenv("DNTTK_FADE_TRACE");return t && t[0]=='1';}();return v;}
// The fade's weight at t (starts the fade-in when it is due).
double sf_weight(double t) {
    const double c=sf_cut.load();
    if(c<=0) return 0;
    const double out_end=c+screen_fade_out_ms;
    double in=sf_in.load();
    if(in<=0 && t>=out_end) {
        const bool late=t>=out_end+sf_black_limit.load();
        bool image=sf_image.load()!=0;
        if(image && sf_loading_only.load()) {
            double i0=sf_image_ms.load();
            if(i0<=0) {i0=t;sf_image_ms.store(t);}
            image=t>=i0+sf_startup_settle_ms;
        }
        if(image || late) {in=t;sf_in.store(t);++sf_ins;if(late)++sf_timeouts;
            sf_loading_only.store(false);
            if(sf_trace()) std::fprintf(stderr,"[TTK fade] in at %.1f (%s)\n",t,late?"timeout":"image");}
    }
    if(in>0) {
        const double w=1-le_ease((t-in)/screen_fade_in_ms);
        if(w<=0) {sf_cut.store(0);sf_in.store(0);return 0;}
        return w;
    }
    if(t<out_end) {const double f=sf_from.load();return f+(1-f)*le_ease((t-c)/screen_fade_out_ms);}
    return 1;
}
// In a fade-out or its black (not the fade-in).
bool sf_dark() {return sf_cut.load()>0 && sf_in.load()<=0;}
// D19AM: the title's pages are up (Modernized, game mode 0, from PRESS
// START on): its fades go under the menu.
bool sf_title_under() {
    static const bool off=[]{const char* t=std::getenv("DNTTK_FADE_UNDER");return t && t[0]=='0';}();   // developer A/B
    return !off && psx_mod_read_half(game_mode)==0 && psx_mod_read_half(0x800d24e4)>=4;
}
void sf_start(const char* why,bool image,unsigned mode,bool live=false) {
    const double t=now_ms();
    if(sf_dark()) {if(image)sf_image.store(1);return;}
    {const bool under=mode==0 && sf_title_under();sf_under.store(under);sf_live.store(live && under);if(under)++sf_under_fades;}
    sf_loading_only.store(false);sf_black_limit.store(sf_black_max);
    sf_from.store(sf_weight(t));sf_held.store(-1);sf_image.store(image?1:0);sf_mode.store((int)mode);
    sf_in.store(0);sf_cut.store(t);sf_why=why;++sf_cuts;
    if(sf_trace()) std::fprintf(stderr,"[TTK fade] cut %s at %.1f (mode %u, from %.2f)\n",why,t,mode,sf_from.load());
}
}
void screen_fade_loading_image() {
    if(!sf_on()) return;
    const double t=now_ms(),last=sf_loading.load();
    sf_loading.store(t);
    // A new loading screen: another screen was composed since the last
    // loading image (a stop in the drawing during a load is not a cut).
    const bool other=sf_other.exchange(0)!=0;
    if(t-last>sf_loading_gap && other) sf_start("loading",true,psx_mod_read_half(game_mode));
    else if(sf_dark()) sf_image.store(1);
}
void screen_fade_composition(unsigned mode) {
    if(!sf_on()) return;
    const double t=now_ms();
    sf_other.store(1);
    // Out of a loading screen into the title's screens (the intro's demo):
    // a level after a loading screen keeps its cut.
    if(mode==0 && t-sf_loading.load()<sf_loading_gap*0.5 && !sf_dark()) {sf_loading.store(0);sf_start("out",true,mode);return;}
    if(sf_dark() && (int)mode!=sf_mode.load() && !sf_loading_only.load()) sf_image.store(1);
}
void screen_fade_startup_black() {
    if(!sf_on()) return;
    const double t=now_ms();
    // Already black (the movies faded out): hold it, nothing kept, until the
    // loading screen's first image fades up.
    sf_under.store(false);sf_live.store(false);
    sf_loading_only.store(true);sf_black_limit.store(sf_startup_black_max);
    sf_from.store(1);sf_held.store(0);sf_image.store(0);sf_mode.store((int)psx_mod_read_half(game_mode));
    sf_other.store(1);sf_loading.store(0);sf_image_ms.store(0);
    sf_in.store(0);sf_cut.store(t-screen_fade_out_ms);sf_why="startup";++sf_cuts;++sf_startup_blacks;
    if(sf_trace()) std::fprintf(stderr,"[TTK fade] startup black at %.1f\n",t);
}
void screen_fade_cut(const char* why) {
    if(sf_on()) sf_start(why,false,psx_mod_read_half(game_mode));
}
void screen_fade_cut_live(const char* why) {
    if(sf_on()) sf_start(why,false,psx_mod_read_half(game_mode),true);
}
void screen_fade_startup_cancel() {
    if(!sf_loading_only.load() || !sf_dark()) return;
    sf_loading_only.store(false);sf_cut.store(0);sf_in.store(0);
    if(sf_trace()) std::fprintf(stderr,"[TTK fade] startup black canceled: a movie\n");
}
// D22L: our movie or card is up: any fade still dark or fading up ends. The
// level end's CONTINUE cut held black until its 1.5 s timeout, then faded over
// VICTRY's first second in the game's 4:3 picture, so the 8:3 movie's sides
// showed past a black box. The picture fades itself in (D18F).
void screen_fade_movie_shown() {
    if(sf_cut.load()<=0) return;
    if(sf_trace()) std::fprintf(stderr,"[TTK fade] %s fade ended: a movie\n",sf_dark()?"dark":"rising");
    sf_loading_only.store(false);sf_cut.store(0);sf_in.store(0);
}
void screen_fade_ready() {
    if(sf_on() && sf_dark() && !sf_loading_only.load()) sf_image.store(1);
}
int screen_fade_phase() {
    const double c=sf_cut.load();
    if(c<=0) return 0;
    if(sf_in.load()>0) return 3;
    return now_ms()<c+screen_fade_out_ms ? 1 : 2;
}
int screen_fade_hold(int slot) {
    if(!sf_on()) {sf_kept=false;return 0;}
    const double t=now_ms();
    const unsigned mode=psx_mod_read_half(game_mode);
    const bool blank=slot==-3;
    // A cut the presents show: the game mode switching between the title and
    // play (NEW GAME, a load from the title) after a kept picture. The game's
    // own black frames come before its loading screen there.
    if(sf_kept && !sf_dark() && mode!=sf_mode_prev && mode<=1 && sf_mode_prev<=1)
        sf_start(mode==1?"mode play":"mode title",false,sf_mode_prev);
    sf_mode_prev=mode;
    sf_weight(t);
    if(sf_cut.load()>0 && sf_under.load()) {sf_kept=false;return 0;}   // D19AM: drawn under the menu (screen_fade_under)
    if(sf_dark()) {
        if(t>=sf_cut.load()+screen_fade_out_ms) {sf_kept=false;return 0;}   // black: nothing to show
        int h=sf_held.load();
        if(h<0) {
            h=sf_kept?1:0;sf_held.store(h);
            if(h) ++sf_held_cuts;
            else {sf_from.store(1);sf_cut.store(t-screen_fade_out_ms);sf_kept=false;return 0;}   // nothing kept (play): black at once, as the original's cut
        }
        return h?2:0;
    }
    // Keep each picture while a cut can come: the title's screens, a menu
    // over a paused game, a loading screen, the level-end page. Never in play.
    const bool armed=!blank && mode<=2 && (mode!=1 || psx_mod_read_half(paused) || t-sf_loading.load()<sf_loading_gap || level_end_vista_on());
    sf_kept=armed;
    if(armed) ++sf_keeps;
    return armed?1:0;
}
bool screen_fade_live(float rgbw[4]) {
    if(!sf_on() || sf_under.load()) return false;
    const double w=sf_weight(now_ms());
    if(w<=0) return false;
    rgbw[0]=rgbw[1]=rgbw[2]=0;rgbw[3]=(float)std::min(w,1.0);
    return true;
}
namespace {
std::atomic<bool> sf_title_hold{false},sf_title_loading{false};
std::atomic<uint64_t> sf_blank_presents{0};
std::atomic<uint64_t> sf_title_holds{0},sf_title_held_presents{0};
bool sf_kept_loading=false,sf_showing=false;   // present thread
int sf_under_bits(int slot,float rgbw[4]) {
    const double t=now_ms();
    const double w=sf_weight(t);
    if(sf_cut.load()<=0 || !sf_under.load()) {
        // No fade of ours: keep the title's picture as it is drawn so far, for a cut.
        return slot!=-3 && sf_title_under() ? 1 : 0;
    }
    int bits=0;
    // The fade-out of a cut the screen has already made (a loading screen,
    // the demo or vista after it) shows the picture kept before it.
    if(!sf_live.load() && sf_in.load()<=0 && t<sf_cut.load()+screen_fade_out_ms) bits|=2;
    if(w>0) {rgbw[0]=rgbw[1]=rgbw[2]=0;rgbw[3]=(float)std::min(w,1.0);bits|=4;}
    return bits;
}
}
int sf_dim(int bits,float rgbw[4]);int screen_fade_under(int slot,float rgbw[4]) {   // sf_dim: D19AQ, at the end
    sf_showing=false;
    if(!sf_on()) return sf_dim(0,rgbw);
    int bits=sf_under_bits(slot,rgbw);
    // D19AM: a title load's blank flip shows the picture kept before it.
    // So does a present with the game's display off (slot -3) during one.
    const bool blank=slot==-3 && sf_title_loading.load(std::memory_order_relaxed);
    if(blank) ++sf_blank_presents;
    if((sf_title_hold.load(std::memory_order_relaxed) || blank) && sf_title_under()) {bits=(bits&~1)|2;++sf_title_held_presents;}
    if(bits&1) sf_kept_loading=loading_logo_shows(slot);
    sf_showing=(bits&2)!=0;
    return sf_dim(bits,rgbw);
}
bool screen_fade_showing_kept(bool& kept_loading) {kept_loading=sf_kept_loading;return sf_showing;}
void screen_fade_title_hold(bool on,bool loading) {
    sf_title_loading.store(loading,std::memory_order_relaxed);
    if(on && !sf_title_hold.load()) ++sf_title_holds;
    sf_title_hold.store(on,std::memory_order_relaxed);
}
const char* screen_fade_json() {
    static char text[360];
    const char* phase=sf_cut.load()<=0?"idle":sf_in.load()>0?"in":now_ms()<sf_cut.load()+screen_fade_out_ms?"out":"black";
    std::snprintf(text,sizeof text,"{\"phase\":\"%s\",\"last\":\"%s\",\"cuts\":%llu,\"held\":%llu,\"fade_ins\":%llu,\"timeouts\":%llu,\"keeps\":%llu,\"title_holds\":%llu,\"title_held_presents\":%llu,\"blank_presents\":%llu,\"startup_blacks\":%llu}",
        phase,sf_why,(unsigned long long)sf_cuts.load(),(unsigned long long)sf_held_cuts.load(),(unsigned long long)sf_ins.load(),
        (unsigned long long)sf_timeouts.load(),(unsigned long long)sf_keeps,(unsigned long long)sf_title_holds.load(),(unsigned long long)sf_title_held_presents.load(),(unsigned long long)sf_blank_presents.load(),(unsigned long long)sf_startup_blacks.load());
    return text;
}
bool teleport_flash_live(float rgbw[4]) {
    if(le_vista.load()) return false;   // D20L
    const double d=tp_depart.load();
    if(d<=0) return false;
    const double t=now_ms(),a=tp_arrive.load();   // exits: level_end_live (D36Q)
    double w=0;
    if(a>0) {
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
    static char text[200];
    const char* phase=le_exit.load()>0?(le_stats.load()>0?"slip-statistics":le_kind.load()?"slip-teleport":"slip-area"):tp_depart.load()<=0?"idle":tp_arrive.load()>0?"arrive":"depart";
    std::snprintf(text,sizeof text,"{\"phase\":\"%s\",\"departs\":%llu,\"arrivals\":%llu,\"slip_teleports\":%llu,\"slip_areas\":%llu}",phase,
        (unsigned long long)tp_departs.load(),(unsigned long long)tp_arrivals.load(),
        (unsigned long long)le_teleports.load(),(unsigned long long)le_areas.load());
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
    if(le_vista.load()) return false;   // D20L: no hit or pickup flash over the vista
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
// D19AQ: the title's view darkened under its credits page: black at 0.6 over
// the picture (the menu, its title and the names stay), 0.4 s in and out on the
// host clock, turned back from wherever it is. It joins the title's own fades.
namespace {
constexpr double dim_ms=400,dim_black=0.6;
std::mutex dim_mutex;bool dim_on=false;double dim_from=0,dim_at=0;
double dim_level(double t) {
    const double k=std::clamp((t-dim_at)/dim_ms,0.0,1.0);
    return dim_on ? std::min(1.0,dim_from+k) : std::max(0.0,dim_from-k);
}
}
void screen_dim(bool on) {
    std::lock_guard<std::mutex> lock(dim_mutex);
    if(on==dim_on) return;
    const double t=now_ms();
    dim_from=dim_level(t);dim_at=t;dim_on=on;
}
double screen_dim_level() {std::lock_guard<std::mutex> lock(dim_mutex);return dim_level(now_ms());}
int sf_dim(int bits,float rgbw[4]) {
    const double d=screen_dim_level();
    if(d<=0 || !input_modernized() || !sf_title_under()) return bits;
    const double w=bits&4 ? rgbw[3] : 0;
    rgbw[0]=rgbw[1]=rgbw[2]=0;rgbw[3]=(float)(1-(1-w)*(1-dim_black*d*d*(3-2*d)));
    return bits|4;
}
}

