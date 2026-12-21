#include "night_vision_audio.h"
#include "piano_audio.h"
#include "drill_ambience.h"
#include "bell_audio.h"
#include "bell_toll_pcm.h"
#include "piano_pcm.h"
#include <vector>
#include "night_vision_pcm.h"
#include "bio_mask_pcm.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstring>
static bool modern=true,gameplay=true;
static const char* mode=nullptr;
static const char* mask_mode=nullptr;
static uint32_t loads=0,volume=0x3fff;
static int32_t listener[3]={};
namespace ttk {
bool input_modernized() {return modern;}
bool replay_gameplay_context() {return gameplay;}
// D18F: no movie plays in this test; its sound adds nothing to the mix.
namespace media {void movie_audio_mix(int16_t*,int) {} void movie_audio_reset() {}}
}
extern "C" const char* ttk_live_env(const char* name) {return std::strcmp(name,"DNTTK_AUTO_BIO_MASK")==0?mask_mode:mode;}
extern "C" uint32_t psx_mod_savestate_loads() {return loads;}
extern "C" uint32_t psx_mod_read_word(uint32_t addr) {if(addr>=0x800d719c && addr<=0x800d71a4)return listener[(addr-0x800d719c)/4];assert(addr==0x800c39e0);return volume;}
int main() {
    constexpr unsigned n=sizeof(night_vision_pcm)/sizeof(int16_t);
    constexpr unsigned b=sizeof(bio_mask_pcm)/sizeof(int16_t);
    std::array<int16_t,2*(std::max(n,b)+32)> out{};
    auto clear=[&]{out.fill(0);};
    auto silent=[&]{return std::all_of(out.begin(),out.end(),[](int x){return x==0;});};
    ttk_audio_mix(out.data(),n);assert(silent());
    ttk::night_vision_sound();ttk_audio_mix(out.data(),n+32);
    for(unsigned i=0;i<n;++i)assert(out[2*i]==night_vision_pcm[i] && out[2*i+1]==night_vision_pcm[i]);
    for(unsigned i=2*n;i<out.size();++i)assert(!out[i]);
    clear();ttk_audio_mix(out.data(),n);assert(silent()); // one shot
    volume=8191;ttk::night_vision_sound();ttk_audio_mix(out.data(),n);
    for(unsigned i=0;i<n;++i)assert(out[2*i]==int(night_vision_pcm[i])*8191/0x3fff);
    clear();volume=0;ttk::night_vision_sound();ttk_audio_mix(out.data(),n);assert(silent());
    volume=0x3fff;ttk_audio_mix(out.data(),n);assert(silent()); // no deferred unmute
    for(int why=0;why<5;++why) {
        clear();ttk::night_vision_sound();
        if(why==0)++loads;
        if(why==1)gameplay=false;
        if(why==2)modern=false;
        if(why==3)mode="original";
        if(why==4)ttk_audio_reset();
        ttk_audio_mix(out.data(),n);assert(silent());
        gameplay=modern=true;mode=nullptr;ttk_audio_mix(out.data(),n);assert(silent());
    }
    // Restart, not a growing queue; chunk boundaries preserve exact samples.
    ttk::night_vision_sound();ttk_audio_mix(out.data(),19);
    ttk::night_vision_sound();clear();
    ttk_audio_mix(out.data(),37);ttk_audio_mix(out.data()+74,n-37);
    for(unsigned i=0;i<n;++i)assert(out[2*i]==night_vision_pcm[i]);
    // Saturating mix never wraps and does not alter the opposite channel's sign.
    for(unsigned i=0;i<out.size();i+=2){out[i]=32760;out[i+1]=-32760;}
    ttk::night_vision_sound();ttk_audio_mix(out.data(),n);
    for(unsigned i=0;i<n;++i) {
        assert(out[2*i]==std::clamp(32760+int(night_vision_pcm[i]),-32768,32767));
        assert(out[2*i+1]==std::clamp(-32760+int(night_vision_pcm[i]),-32768,32767));
    }
    // D08A24: the Bio Mask uses the same volume, reset and bounded voice
    // contract, with its own feature gate and exact licensed PCM.
    clear();ttk::bio_mask_sound();ttk_audio_mix(out.data(),b+32);
    for(unsigned i=0;i<b;++i)assert(out[2*i]==bio_mask_pcm[i] && out[2*i+1]==bio_mask_pcm[i]);
    for(unsigned i=2*b;i<out.size();++i)assert(!out[i]);
    clear();ttk_audio_mix(out.data(),b);assert(silent());
    volume=8191;ttk::bio_mask_sound();ttk_audio_mix(out.data(),b);
    for(unsigned i=0;i<b;++i)assert(out[2*i]==int(bio_mask_pcm[i])*8191/0x3fff);
    clear();volume=0;ttk::bio_mask_sound();ttk_audio_mix(out.data(),b);assert(silent());
    volume=0x3fff;ttk_audio_mix(out.data(),b);assert(silent());
    for(int why=0;why<5;++why) {
        clear();ttk::bio_mask_sound();
        if(why==0)++loads;
        if(why==1)gameplay=false;
        if(why==2)modern=false;
        if(why==3)mask_mode="off";
        if(why==4)ttk_audio_reset();
        ttk_audio_mix(out.data(),b);assert(silent());
        gameplay=modern=true;mask_mode=nullptr;ttk_audio_mix(out.data(),b);assert(silent());
    }
    ttk::bio_mask_sound();ttk_audio_mix(out.data(),19);ttk::bio_mask_sound();clear();
    ttk_audio_mix(out.data(),37);ttk_audio_mix(out.data()+74,b-37);
    for(unsigned i=0;i<b;++i)assert(out[2*i]==bio_mask_pcm[i]);
    // Changing face equipment replaces the old cue, never layers a queue.
    ttk::night_vision_sound();ttk::bio_mask_sound();clear();ttk_audio_mix(out.data(),b);
    for(unsigned i=0;i<b;++i)assert(out[2*i]==bio_mask_pcm[i]);
    ttk::bio_mask_sound();ttk::night_vision_sound();clear();ttk_audio_mix(out.data(),b);
    for(unsigned i=0;i<b;++i)assert(out[2*i]==(i<n?night_vision_pcm[i]:0));
    // D38: full-length piano with chunked playback and a separate gadget
    // voice. Retriggers cannot restart, layer, or queue the performance.
    constexpr unsigned pn=sizeof(piano_pcm)/sizeof(int16_t);
    std::vector<int16_t> song(2*(pn+32));
    auto silence=[&]{return std::all_of(song.begin(),song.end(),[](int x){return x==0;});};
    ttk_audio_reset();ttk::piano_sound(0,0,0);ttk_audio_mix(song.data(),100);
    ttk::piano_sound(0,0,0);ttk_audio_mix(song.data()+200,pn-100+32);
    for(unsigned i=0;i<pn+32;++i)assert(song[2*i]==(i<pn?piano_pcm[i]:0) && song[2*i]==song[2*i+1]);
    std::fill(song.begin(),song.end(),0);ttk_audio_mix(song.data(),pn);assert(silence());
    ttk::piano_sound(0,0,0);ttk::night_vision_sound();ttk_audio_mix(song.data(),pn);
    for(unsigned i=0;i<pn;++i)assert(song[2*i]==std::clamp(int(piano_pcm[i])+(i<n?night_vision_pcm[i]:0),-32768,32767));
    ttk_audio_reset();std::fill(song.begin(),song.end(),0);
    volume=8191;ttk::piano_sound(0,0,0);ttk_audio_mix(song.data(),pn);
    for(unsigned i=0;i<pn;++i)assert(song[2*i]==int(piano_pcm[i])*8191/0x3fff);
    std::fill(song.begin(),song.end(),0);volume=0;ttk::piano_sound(0,0,0);ttk_audio_mix(song.data(),pn);assert(silence());
    volume=0x3fff;ttk_audio_mix(song.data(),pn);assert(silence());
    for(int why=0;why<5;++why) {
        ttk::piano_sound(0,0,0);
        if(why==0)++loads;
        if(why==1)gameplay=false;
        if(why==2)modern=false;
        if(why==3)ttk_audio_reset();
        if(why==4)ttk::piano_audio_reset();
        ttk_audio_mix(song.data(),pn);assert(silence());
        gameplay=modern=true;ttk_audio_mix(song.data(),pn);assert(silence());
    }
    // Disabled profiles/contexts cannot queue a delayed performance.
    modern=false;ttk::piano_sound(0,0,0);modern=true;ttk_audio_mix(song.data(),pn);assert(silence());
    gameplay=false;ttk::piano_sound(0,0,0);gameplay=true;ttk_audio_mix(song.data(),pn);assert(silence());
    ttk::piano_sound(0,0,0);ttk::piano_audio_mix(nullptr,1);ttk::piano_audio_mix(song.data(),0);
    ttk_audio_mix(song.data(),pn);
    for(unsigned i=0;i<pn;++i)assert(song[2*i]==piano_pcm[i]);
    // Fixed source, three-dimensional smooth falloff, and silent playback
    // advancing outside the radius. A repeat cannot move the source to Duke.
    for(int axis=0;axis<3;++axis) for(int distance:{0,768,2432,4096,8192}) {
        ttk_audio_reset();std::fill(song.begin(),song.end(),0);
        listener[axis]=distance;ttk::piano_sound(0,0,0);ttk_audio_mix(song.data(),pn);
        const double expected=distance<=768?1:distance==2432?.5:0;
        for(unsigned i=0;i<pn;++i)assert(song[2*i]==int(int(piano_pcm[i])*expected));
        listener[axis]=0;
    }
    ttk_audio_reset();std::fill(song.begin(),song.end(),0);
    listener[0]=5000;ttk::piano_sound(0,0,0);ttk_audio_mix(song.data(),2000);assert(silence());
    ttk::piano_sound(5000,0,0);ttk_audio_mix(song.data(),2000);assert(silence());
    listener[0]=0;ttk_audio_mix(song.data(),1000); // fade back in, no restart
    std::fill(song.begin(),song.end(),0);ttk_audio_mix(song.data(),1000);
    for(unsigned i=0;i<1000;++i)assert(song[2*i]==piano_pcm[5000+i]);
    listener[0]=5000;ttk_audio_mix(song.data(),1000); // fade out
    std::fill(song.begin(),song.end(),0);ttk_audio_mix(song.data(),1000);assert(silence());
    // D45: the drill approach ambience: ADPCM decode (loop body), silent with
    // no scene heard, heard in a scene, crossfaded in (not a step), silent in
    // Vanilla, with the effects muted and after the pause fade, restarted by a load.
    {
        uint8_t blocks[48]={};blocks[1]=4;blocks[16+1]=0;blocks[32+1]=3;
        for(int b=0;b<3;++b) {blocks[16*b]=0x00;for(int i=2;i<16;++i) blocks[16*b+i]=(uint8_t)(b==1?0x77:0x11);}
        size_t loop_start=9;bool loops=false;
        const std::vector<float> pcm=ttk::drill_ambience_decode(blocks,sizeof blocks,loop_start,loops);
        assert(pcm.size()==84 && loops && loop_start==0 && pcm[0]>0 && pcm[30]>pcm[0]);
        std::vector<float> tone(4410);for(size_t i=0;i<tone.size();++i) tone[i]=(float)std::sin(i*0.25)*0.5f;
        for(const auto& src:ttk::drill_ambience_sources()) {assert(!ttk::drill_ambience_ready());ttk::drill_ambience_sound(src.id,tone,0,true,1.0);}
        assert(ttk::drill_ambience_ready());
        std::vector<int16_t> d(2*4410,0);
        auto quiet=[&]{return std::all_of(d.begin(),d.end(),[](int x){return x==0;});};
        auto peak=[&](size_t from,size_t to){int p=0;for(size_t i=2*from;i<2*to;++i)p=std::max(p,std::abs((int)d[i]));return p;};
        auto run=[&](int frames){std::fill(d.begin(),d.end(),0);ttk_audio_mix(d.data(),frames);};
        float none[ttk::drill_scenes]={},pit[ttk::drill_scenes]={};pit[ttk::drill_scene_pit]=1;
        ttk_audio_reset();modern=true;gameplay=true;volume=0x3fff;
        ttk::drill_ambience_target(none);run(4410);assert(quiet());
        ttk::drill_ambience_target(pit);run(4410);assert(!quiet() && peak(0,200)<peak(4000,4410));   // a 1.5 s fade in
        for(int i=0;i<20;++i) run(4410);assert(peak(0,4410)>3000 && ttk::drill_ambience_level()>0.99f);
        volume=0;run(4410);assert(quiet());volume=0x3fff;
        gameplay=false;run(4410);assert(peak(4000,4410)==0);run(4410);assert(quiet());gameplay=true;
        run(4410);assert(!quiet());
        ++loads;run(4410);assert(ttk::drill_ambience_level()<0.2f);
        modern=false;run(4410);assert(quiet());modern=true;
        ttk::drill_ambience_target(none);for(int i=0;i<20;++i) run(4410);assert(quiet() && ttk::drill_ambience_level()==0);
        ttk_audio_reset();
    }
    {
        // D74: the belfry bells' ring state and voices.
        std::vector<int16_t> d(2*44100,0);
        auto run=[&](int frames){std::fill(d.begin(),d.end(),0);ttk_audio_mix(d.data(),frames);};
        auto quiet=[&](int frames){for(int i=0;i<2*frames;++i) if(d[i]) return false;return true;};
        auto voices=[](int& t,int& p){ttk::bell_voices(t,p);};
        const double at[3]={0,0,0};int t=0,p=0;
        ttk_audio_reset();modern=true;gameplay=true;volume=0x3fff;
        ttk::bell_listener(0,0,0,1,0);
        // A strike at full strength right at the ear: the toll's own PCM (level 0.85), plus a ping.
        ttk::bell_strike(0,at,1.0,ttk::bell_ping_none,0);
        voices(t,p);assert(t==1 && p==0);
        run(64);
        for(int i=1;i<64;++i) {const int want=int(std::lround(bell_toll_pcm[i]*0.85));assert(std::abs(d[2*i]-want)<=1 && d[2*i]==d[2*i+1]);}
        // The restrike gate: a second strike 0.1 s later swells the ring, no second toll.
        run(4410);ttk::bell_strike(0,at,0.9,ttk::bell_ping_light,0);
        voices(t,p);assert(t==1 && p==1);
        // After 0.7 s a strike tolls again; a third toll chokes the oldest within 0.3 s.
        run(31000);ttk::bell_strike(0,at,0.9,ttk::bell_ping_light,0);voices(t,p);assert(t==2);
        run(31000);ttk::bell_strike(0,at,0.9,ttk::bell_ping_light,0);voices(t,p);assert(t==3);
        run(13300);voices(t,p);assert(t==2);
        // A Gatling burst (12 rounds in 1.2 s): two tolls at most, four pings at most.
        ttk_audio_reset();
        int most_pings=0;
        for(int i=0;i<12;++i) {ttk::bell_strike(1,at,0.35,ttk::bell_ping_light,-5);voices(t,p);most_pings=std::max(most_pings,p);assert(t<=2);run(4410);}
        assert(most_pings<=4 && most_pings>=1);
        // The energy decays: 1.5 s time constant.
        ttk_audio_reset();ttk::bell_strike(2,at,1.0,ttk::bell_ping_none,0);run(44100);run(22050);
        assert(std::fabs(ttk::bell_energy(2)-std::exp(-1.0))<0.02);
        // Pitch: C (-5 semitones) runs the toll slower (rate 2^(-5/12)).
        ttk_audio_reset();ttk::bell_strike(3,at,1.0,ttk::bell_ping_none,-5);run(1000);
        {const double pos=999*std::pow(2.0,-5/12.0);const int a=int(pos);const double f=pos-a;
         const int want=int(std::lround((bell_toll_pcm[a]*(1-f)+bell_toll_pcm[a+1]*f)*0.85));assert(std::abs(d[2*999]-want)<=1);}
        // Distance and pan: 3072 away on the right is half level, louder on the right.
        ttk_audio_reset();const double right_at[3]={3072,0,0};
        ttk::bell_strike(0,right_at,1.0,ttk::bell_ping_none,0);run(2000);
        {int l=0,r=0;for(int i=0;i<2000;++i) {l=std::max(l,std::abs((int)d[2*i]));r=std::max(r,std::abs((int)d[2*i+1]));}assert(r>l && l>0);}
        // The effects slider mutes it; Vanilla never strikes; a pause holds every voice.
        ttk_audio_reset();volume=0;ttk::bell_strike(0,at,1.0,ttk::bell_ping_light,0);run(4410);assert(quiet(4410));volume=0x3fff;
        ttk_audio_reset();modern=false;ttk::bell_strike(0,at,1.0,ttk::bell_ping_light,0);voices(t,p);assert(t==0 && p==0);modern=true;
        ttk_audio_reset();ttk::bell_strike(0,at,1.0,ttk::bell_ping_none,0);run(4410);
        gameplay=false;run(4410);run(4410);assert(quiet(4410));voices(t,p);assert(t==1);
        gameplay=true;run(4410);assert(!quiet(4410));
        // A load fades every voice out over 150 ms.
        ++loads;run(8000);voices(t,p);assert(t==0 && p==0);
        // Vanilla mid-ring: faded out too.
        ttk::bell_strike(0,at,1.0,ttk::bell_ping_light,0);run(100);modern=false;run(8000);voices(t,p);assert(t==0 && p==0);modern=true;
        ttk_audio_reset();
    }
    std::puts("PASS: D74 bells: exact toll PCM, restrike gate, two-toll choke, Gatling caps, energy decay, pitch, distance/pan, effects mute, Vanilla, pause hold, load fade");
    std::puts("PASS: D45 drill ambience: decode, scenes crossfade, Modernized only, effects mute, pause fade, load restart");
    std::puts("PASS: D38 fixed-source XYZ proximity, full/half/zero range, smooth transitions, silent cursor progression and no source relocation");
    std::puts("PASS: D38 full piano PCM, chunk boundaries, repeat suppression, gadget coexistence, effects gain/mute, pause/load/world/reset/Vanilla cancellation");
    std::puts("PASS: Bio Mask exact PCM, volume/mute, pause/load/Off/Vanilla, restart and face-cue replacement");
    std::puts("PASS: selected PCM, one shot, live effects volume/mute, load/pause/reset/Original/Vanilla, restart and saturation");
}
