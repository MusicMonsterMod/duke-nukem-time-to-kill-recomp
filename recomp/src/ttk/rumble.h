#pragma once
// D09C: controller rumble (Modernized). Design, research and sources:
// documentation/694-d09c-controller-rumble.md.
//
// The mixer is the only thing that drives a pad's motors in Modernized. Game
// events (rumble.inc) start effects or keep a bed alive; once a frame the
// runtime asks for one pair of motor levels per pad. Vanilla never uses this:
// it relays the original's own motor bytes.
//
// Pure host code with the time passed in, so tests can run it (rumble_native.cpp).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace ttk {
enum class Rumble : uint8_t {
    pistol, crossbow, shotgun, rifle, gatling, laser_gatling, freezer, rocket, ignite,
    kick_hit, kick_wall, land_soft, land_firm, land_hard, bump, grab, roll,
    hurt, hurt_blast, gas, freeze, thaw, death,
    explosion, stomp, crash, teleport_out, teleport_in, slip,
    item, weapon_item, power_up, heartbeat, jet_start, preview, count
};
// low: the slow heavy motor. high: the fast light one. 0..1, straight lines
// between keys; the first key is the start (a motor adds its own rise, so
// every hit starts at its peak).
struct RumbleKey {float ms,low,high;};
// Weapon effects give way for a moment to a hit on Duke; tail effects outlive
// play (death, the level's end, the menu's sample).
enum : uint8_t {rumble_weapon=1,rumble_hurt=2,rumble_tail=4,rumble_auto=8,rumble_quiet=16};
struct RumbleSpec {const char* name;uint8_t flags;float cooldown;RumbleKey keys[9];};
inline const RumbleSpec& rumble_spec(Rumble r) {
    static constexpr RumbleSpec specs[]={
        // Own weapons: each has its own balance of the two motors.
        {"pistol",rumble_weapon,0,{{0,.30f,.70f},{40,.30f,.70f},{90,.05f,.15f},{110,0,0}}},
        {"crossbow",rumble_weapon,0,{{0,.15f,.50f},{40,.15f,.50f},{80,.25f,.12f},{140,0,0}}},
        {"shotgun",rumble_weapon,0,{{0,.90f,.80f},{60,.90f,.80f},{110,.60f,.20f},{230,0,0}}},
        {"rifle",rumble_weapon,0,{{0,1,.60f},{80,1,.60f},{140,.70f,.15f},{340,0,0}}},
        {"gatling",rumble_weapon|rumble_auto,0,{{0,.35f,.50f},{45,.35f,.50f},{90,.12f,.15f},{120,0,0}}},
        {"laser gatling",rumble_weapon|rumble_auto,0,{{0,.12f,.62f},{45,.12f,.62f},{85,.05f,.20f},{115,0,0}}},
        {"freezer",rumble_weapon|rumble_auto,0,{{0,.10f,.42f},{50,.10f,.42f},{100,.05f,.15f},{130,0,0}}},
        {"rocket",rumble_weapon,0,{{0,.65f,.60f},{90,.75f,.50f},{160,.45f,.25f},{380,0,0}}},
        {"ignite",rumble_weapon,200,{{0,.35f,.35f},{60,.35f,.35f},{200,.12f,.20f},{230,0,0}}},
        // Body: contact only, never a miss.
        {"kick hit",0,0,{{0,.80f,.45f},{55,.80f,.45f},{90,.35f,.10f},{150,0,0}}},
        {"kick wall",0,0,{{0,.45f,.65f},{45,.45f,.65f},{100,0,0}}},
        {"land soft",0,0,{{0,.22f,.10f},{45,.22f,.10f},{80,0,0}}},
        {"land firm",0,0,{{0,.50f,.25f},{60,.50f,.25f},{140,0,0}}},
        {"land hard",0,0,{{0,.90f,.55f},{80,.90f,.55f},{160,.40f,.10f},{280,0,0}}},
        {"bump",0,450,{{0,.12f,.32f},{45,.12f,.32f},{75,0,0}}},
        {"grab",0,250,{{0,.20f,.30f},{45,.20f,.30f},{80,0,0}}},
        {"roll",0,300,{{0,.30f,.15f},{50,.30f,.15f},{80,0,0},{190,0,0},{191,.22f,.10f},{240,.22f,.10f},{270,0,0}}},
        // Duke is hit (rumble.inc sets the size of each hit).
        {"hurt",rumble_hurt,0,{{0,.75f,.85f},{70,.75f,.85f},{120,.40f,.30f},{210,0,0}}},
        {"hurt blast",rumble_hurt,0,{{0,1,1},{120,1,.80f},{250,.60f,.20f},{520,0,0}}},
        {"gas",rumble_hurt,450,{{0,0,.30f},{60,0,.30f},{100,0,0}}},
        {"freeze",rumble_hurt,0,{{0,.50f,.90f},{80,.50f,.90f},{110,0,.15f},{150,0,.60f},{190,0,.12f},{240,0,.45f},{290,0,.10f},{340,0,.30f},{400,0,0}}},
        {"thaw",0,0,{{0,.40f,.70f},{50,.40f,.70f},{120,0,0}}},
        {"death",rumble_hurt|rumble_tail,0,{{0,1,.90f},{160,1,.70f},{260,.25f,.10f},{420,.20f,0},{421,.55f,.10f},{520,.55f,.10f},{1200,0,0}}},
        // The world.
        {"explosion",0,0,{{0,1,.90f},{90,1,.70f},{170,.75f,.15f},{600,0,0}}},
        {"stomp",0,0,{{0,1,.60f},{120,1,.45f},{220,.55f,.10f},{460,0,0}}},
        {"crash",0,0,{{0,1,1},{250,1,.70f},{700,.70f,.30f},{1600,0,0}}},
        // Build up, then stop: the silence after is part of it.
        {"teleport out",0,0,{{0,.05f,.20f},{150,.25f,.75f},{170,0,0}}},
        {"teleport in",0,0,{{0,.55f,.50f},{60,.55f,.50f},{160,0,0}}},
        {"slip",rumble_tail,0,{{0,.10f,.10f},{480,.85f,.55f},{520,1,.90f},{600,1,.90f},{601,0,0}}},
        // Small rewards.
        {"item",rumble_quiet,120,{{0,0,.30f},{50,0,.30f},{70,0,0}}},
        {"weapon item",rumble_quiet,120,{{0,.15f,.45f},{45,.15f,.45f},{60,0,0},{115,0,0},{116,.25f,.50f},{165,.25f,.50f},{185,0,0}}},
        {"power-up",rumble_quiet,120,{{0,0,.25f},{60,0,.25f},{61,0,0},{120,0,0},{121,.15f,.40f},{180,.15f,.40f},{181,0,0},{240,.35f,.65f},{420,0,0}}},
        {"heartbeat",rumble_quiet,0,{{0,.34f,0},{60,.34f,0},{90,0,0},{190,0,0},{191,.24f,0},{250,.24f,0},{280,0,0}}},
        {"jetpack start",0,300,{{0,.50f,.45f},{80,.50f,.45f},{200,.20f,.20f},{230,0,0}}},
        {"preview",rumble_tail,0,{{0,.90f,.70f},{120,.90f,.70f},{240,.35f,.20f},{340,0,0}}},
    };
    static_assert(sizeof specs/sizeof *specs==(size_t)Rumble::count,"one spec per effect");
    return specs[(size_t)r];
}
inline unsigned rumble_keys(const RumbleSpec& s) {
    unsigned n=1;
    while(n<9 && s.keys[n].ms>0) ++n;
    return n;
}
inline float rumble_length(Rumble r) {const RumbleSpec& s=rumble_spec(r);return s.keys[rumble_keys(s)-1].ms;}
struct RumbleLevel {float low=0,high=0;};
inline RumbleLevel rumble_envelope(Rumble r,float ms) {
    const RumbleSpec& s=rumble_spec(r);const unsigned n=rumble_keys(s);
    if(ms<0 || ms>=s.keys[n-1].ms) return {};
    unsigned k=0;
    while(k+2<n && ms>=s.keys[k+1].ms) ++k;
    const RumbleKey &a=s.keys[k],&b=s.keys[k+1];
    const float t=(ms-a.ms)/(b.ms-a.ms);
    return {a.low+(b.low-a.low)*t,a.high+(b.high-a.high)*t};
}
// A held hum: jetpack, flame, beam, earthquake. Kept alive by a call every
// game update; it stops by itself when the calls stop.
enum class RumbleBed : uint8_t {jet_hover,jet_move,jet_climb,flame,beam,quake,tremor,count};
struct RumbleBedSpec {const char* name;float low,high,wobble_hz,depth;bool rough;};
inline const RumbleBedSpec& rumble_bed_spec(RumbleBed b) {
    static constexpr RumbleBedSpec specs[]={
        {"jetpack hover",.07f,.14f,7,.20f,false},
        {"jetpack move",.12f,.20f,7,.20f,false},
        {"jetpack climb",.22f,.26f,7,.20f,false},
        {"flame",.16f,.26f,9,.35f,false},
        {"beam",.10f,.38f,12,.25f,false},
        {"quake",.55f,.18f,6,.45f,true},     // surges, never a flat buzz
        {"tremor",.45f,.12f,3,.65f,true},
    };
    static_assert(sizeof specs/sizeof *specs==(size_t)RumbleBed::count,"one spec per bed");
    return specs[(size_t)b];
}
// Smooth noise 0..1 from the time alone.
inline float rumble_noise(double t) {
    const double f=std::floor(t);
    auto h=[](double i) {uint32_t x=(uint32_t)(int64_t)i*0x9e3779b9u;x^=x>>15;x*=0x85ebca6bu;x^=x>>13;return (x&0xffff)/65535.0;};
    const double u=t-f,s=u*u*(3-2*u);
    return (float)(h(f)+(h(f+1)-h(f))*s);
}
class RumbleMixer {
public:
    static constexpr unsigned seats=2,voices=12;
    static constexpr float bed_life=140;         // game updates come every 33-50 ms
    static constexpr float merge_ms=50;          // the same effect again this soon is one event
    static constexpr float hurt_window=180,hurt_duck=.40f;
    static constexpr float bed_duck=.70f;        // how far a full event pushes a bed down
    static constexpr float bed_rest=.45f,bed_settle=2000;   // a steady bed sinks to this share
    static constexpr float auto_sag=.30f;        // long automatic fire
    // Motors do not turn at the lowest levels, so anything meant to be felt
    // starts above them; a low strength setting stays a light rumble, not none.
    static constexpr float motor_floor=.08f,cutoff=.02f;

    // gain 0..1 scales strength, stretch the length, delay the start (ms).
    void play(unsigned seat,Rumble r,double now,float gain=1,float stretch=1,float delay=0) {
        if(seat>=seats || gain<=0) return;
        Seat& s=seat_[seat];const RumbleSpec& spec=rumble_spec(r);
        if(spec.flags&rumble_auto) gain*=automatic(s,now);
        if(!(spec.flags&rumble_quiet)) s.loud=now;
        Voice* at=nullptr;
        for(Voice& v:s.v) if(v.on && v.r==r) {
            const double age=now-v.start;
            if(age<merge_ms) {v.gain=std::max(v.gain,gain);v.stretch=std::max(v.stretch,stretch);return;}
            if(age<spec.cooldown) return;
            // A weaker repeat never cuts a stronger one short (distant blasts).
            if(level(v,now).low>gain*spec.keys[0].low && !(spec.flags&rumble_auto)) continue;
            at=&v;break;
        }
        if(!at) for(Voice& v:s.v) if(!v.on) {at=&v;break;}
        if(!at) {   // full: the oldest goes
            at=&s.v[0];
            for(Voice& v:s.v) if(v.start<at->start) at=&v;
        }
        *at={true,r,now+delay,std::min(gain,1.0f),std::max(stretch,.1f)};
        s.last[(size_t)r]=now;++plays[(size_t)r];
    }
    void bed(unsigned seat,RumbleBed b,double now,float gain=1) {
        if(seat>=seats) return;
        Bed& h=seat_[seat].b[(size_t)b];
        if(now>=h.until) h.since=now;
        h.until=now+bed_life;h.gain=gain;
    }
    // Everything stops (pause, menu, load, another device); tails may finish.
    void stop(unsigned seat,bool tails=false) {
        if(seat>=seats) return;
        for(Voice& v:seat_[seat].v) if(v.on && !(tails && (rumble_spec(v.r).flags&rumble_tail))) v.on=false;
        for(Bed& b:seat_[seat].b) b.until=0;
    }
    double quiet_ms(unsigned seat,double now) const {return seat<seats ? now-seat_[seat].loud : 0;}
    // The two motor levels now, before the strength setting.
    RumbleLevel mix(unsigned seat,double now) {
        if(seat>=seats) return {};
        Seat& s=seat_[seat];
        bool hurt=false;
        for(Voice& v:s.v) {
            if(!v.on) continue;
            if(now-v.start>=rumble_length(v.r)*v.stretch) {v.on=false;continue;}
            if((rumble_spec(v.r).flags&rumble_hurt) && now>=v.start && now-v.start<hurt_window) hurt=true;
        }
        // The strongest event wins on each motor: a sum would sit at full
        // power in any firefight and leave nothing for the big moments.
        RumbleLevel e;
        for(const Voice& v:s.v) {
            if(!v.on) continue;
            RumbleLevel l=level(v,now);
            if(hurt && (rumble_spec(v.r).flags&rumble_weapon)) {l.low*=hurt_duck;l.high*=hurt_duck;}
            e.low=std::max(e.low,l.low);e.high=std::max(e.high,l.high);
        }
        RumbleLevel h;
        for(size_t i=0;i<(size_t)RumbleBed::count;++i) {
            const Bed& b=s.b[i];
            if(now>=b.until) continue;
            const RumbleBedSpec& p=rumble_bed_spec((RumbleBed)i);
            const double t=now/1000*p.wobble_hz;
            const float w=p.rough ? rumble_noise(t) : (float)(.5+.5*std::sin(t*6.283185307));
            const float age=(float)(now-b.since),settled=bed_rest+(1-bed_rest)*std::exp(-std::max(0.0f,age-500)/bed_settle);
            const float k=b.gain*settled*(1-p.depth*w);
            h.low=std::max(h.low,p.low*k);h.high=std::max(h.high,p.high*k);
        }
        const float push=1-bed_duck*std::min(1.0f,std::max(e.low,e.high)/.5f);
        return {std::max(e.low,h.low*push),std::max(e.high,h.high*push)};
    }
    static uint16_t motor(float level,float strength) {
        level=std::clamp(level*strength,0.0f,1.0f);
        if(strength<=0 || level<cutoff*strength) return 0;
        return (uint16_t)std::lround(65535*(motor_floor+(1-motor_floor)*level));
    }
    uint64_t plays[(size_t)Rumble::count]{};
private:
    struct Voice {bool on=false;Rumble r{};double start=0;float gain=1,stretch=1;};
    struct Bed {double since=0,until=0;float gain=1;};
    struct Seat {Voice v[voices];Bed b[(size_t)RumbleBed::count];double loud=-1e9,auto_from=0,auto_last=-1e9;double last[(size_t)Rumble::count]{};};
    Seat seat_[seats];
    static RumbleLevel level(const Voice& v,double now) {
        RumbleLevel l=rumble_envelope(v.r,(float)((now-v.start)/v.stretch));
        l.low*=v.gain;l.high*=v.gain;return l;
    }
    // Held automatic fire: full for half a second, then easing by 30% so a long
    // burst does not numb the hand; a pause brings it back.
    static float automatic(Seat& s,double now) {
        if(now-s.auto_last>400) s.auto_from=now;
        s.auto_last=now;
        return 1-auto_sag*(float)std::clamp((now-s.auto_from-500)/1000,0.0,1.0);
    }
};
// How a hit feels from what it took (health and armor, 10000 is full).
struct RumbleHit {float gain,stretch;};
inline RumbleHit rumble_hit_size(int lost) {
    const float share=std::clamp(lost/2500.0f,0.0f,1.0f);   // a quarter of Duke's health is a full hit
    const float k=std::sqrt(share);
    return {.45f+.55f*k,1+.4f*k};
}
// A blast's strength at a distance: full up to near, nothing from far.
inline float rumble_falloff(double distance,double near_by=1000,double far_away=8000) {
    return (float)std::clamp((far_away-distance)/(far_away-near_by),0.0,1.0);
}
// Runtime (rumble.cpp).
void rumble_play(Rumble r,unsigned seat=0,float gain=1,float stretch=1,float delay=0);
void rumble_bed(RumbleBed b,unsigned seat=0,float gain=1);
double rumble_quiet_ms(unsigned seat=0);
void rumble_stop();
// The VIBRATION row's sample at a strength not yet confirmed (0..100).
void rumble_preview(int percent);
int rumble_strength();   // 0..100, DNTTK_VIBRATION
// Asked once a frame per pad by the runtime. False: Vanilla, relay the game's own.
bool rumble_output(unsigned seat,uint16_t& low,uint16_t& high);
// What the pad's owner is doing (rumble.inc, emulation thread): 0 no play, 1 play.
bool rumble_context(unsigned seat);
bool rumble_console_command(const char* line,void (*say)(const char*),bool& close);
const char* rumble_json();
}
