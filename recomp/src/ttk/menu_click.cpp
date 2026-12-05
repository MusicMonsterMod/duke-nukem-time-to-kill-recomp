// D19AJ: the menu move sound as host voices (see menu_click.h).
#include "menu_click.h"
#include "night_vision_audio.h"
#include "spu.h"
#include "spu_gauss.h"
#include <algorithm>
#include <cstring>
#include <random>

namespace ttk {
namespace {
constexpr int max_voices=8;   // EDuke32's MAXSOUNDINSTANCES
constexpr uint32_t spu_ram_size=0x80000;
enum Phase : uint8_t {Attack, Decay, Sustain, Release};
struct Voice {
    bool active=false;
    uint32_t cur=0;         // next block, SPU RAM bytes
    uint8_t flags=0;        // flag byte of the decoded block
    int16_t samples[28]={}, previous[3]={}, hist1=0, hist2=0;
    int sample_idx=28;
    uint32_t phase=0, pitch=0;
    uint16_t env=0; uint32_t divider=0; Phase adsr=Attack;
    int16_t vol=0;          // effective volume (register << 1)
    uint64_t age=0;
};
MenuClickVoice learned;
bool known=false;
Voice voices[max_voices];
uint64_t serial=0, started=0, stolen=0, learns=0, misses=0;
std::minstd_rand rng{0x19a7};

int16_t clamp16(int32_t v) {return (int16_t)std::clamp(v,-32768,32767);}
uint8_t ram(uint32_t a) {uint8_t b=0;spu_ram_peek(a&(spu_ram_size-1),&b,1);return b;}

// The framework SPU's decode_block (spu.c), for one host voice.
void decode_block(Voice& v) {
    static const int f0[5]={0,60,115,98,122}, f1[5]={0,0,-52,-55,-60};
    uint8_t block[16];
    uint32_t addr=v.cur&(spu_ram_size-1);
    if(addr+16>spu_ram_size) addr=0;
    spu_ram_peek(addr,block,16);
    int shift=block[0]&15, filter=(block[0]>>4)&15;
    if(filter>4) filter=0;
    if(shift>12) shift=12;
    v.previous[0]=v.samples[25];v.previous[1]=v.samples[26];v.previous[2]=v.samples[27];
    int out=0;
    for(int b=0;b<14;++b) for(int n=0;n<2;++n) {
        int s4=n==0 ? (block[2+b]&15) : (block[2+b]>>4);
        if(s4&8) s4-=16;
        int32_t s=(s4<<12)>>shift;
        s+=(v.hist1*f0[filter]+v.hist2*f1[filter]+32)>>6;
        s=clamp16(s);
        v.hist2=v.hist1;v.hist1=(int16_t)s;v.samples[out++]=(int16_t)s;
    }
    v.flags=block[1];v.sample_idx=0;v.cur=(addr+16)&(spu_ram_size-1);
}
// calc_vc_delta and adsr_run (spu.c, Beetle's envelope), for one host voice.
void vc_delta(uint8_t zs,uint8_t speed,int log_mode,int dec_mode,int inv,int16_t current,int& inc,int& divinco) {
    inc=7-(speed&3);
    if(inv) inc=~inc;
    divinco=32768;
    if(speed<0x2C) inc=(int)((unsigned)inc<<((0x2F-speed)>>2));
    if(speed>=0x30) divinco>>=(speed-0x2C)>>2;
    if(log_mode) {
        if(dec_mode) inc=(current*inc)>>15;
        else if((current&0x7FFF)>=0x6000) {
            if(speed<0x28) inc>>=2;
            else if(speed>=0x2C) divinco>>=2;
            else {inc>>=1;divinco>>=1;}
        }
    }
    if(divinco==0 && speed<zs) divinco=1;
}
void adsr_run(Voice& v) {
    const uint32_t raw=learned.adsr_lo|((uint32_t)learned.adsr_hi<<16);
    const int sl=raw&15, dr=(raw>>4)&15, ar=(raw>>8)&0x7F, attack_exp=(raw>>15)&1;
    const int rr=(raw>>16)&0x1F, release_exp=(raw>>21)&1, sr=(raw>>22)&0x7F, sustain_dec=(raw>>30)&1, sustain_exp=(raw>>31)&1;
    const int sustain_lvl=(sl+1)<<11;
    if(v.adsr==Attack && v.env==0x7FFF) v.adsr=Decay;
    int inc=0,divinco=0;int16_t reset=0;
    switch(v.adsr) {
    case Attack: vc_delta(0x7F,(uint8_t)ar,attack_exp,0,0,(int16_t)v.env,inc,divinco);reset=0x7FFF;break;
    case Decay: vc_delta(0x1F<<2,(uint8_t)(dr<<2),1,1,1,(int16_t)v.env,inc,divinco);break;
    case Sustain: vc_delta(0x7F,(uint8_t)sr,sustain_exp,sustain_dec,sustain_dec,(int16_t)v.env,inc,divinco);reset=sustain_dec ? 0 : 0x7FFF;break;
    case Release: vc_delta(0x1F<<2,(uint8_t)(rr<<2),release_exp,1,1,(int16_t)v.env,inc,divinco);break;
    }
    v.divider+=(uint32_t)divinco;
    if(v.divider&0x8000u) {
        const uint16_t prev=v.env;
        v.divider=0;v.env=(uint16_t)((int)v.env+inc);
        if(v.adsr==Attack) {if(((prev^v.env)&v.env)&0x8000u) v.env=(uint16_t)reset;}
        else if(v.env&0x8000u) v.env=(uint16_t)reset;
        if(v.adsr==Decay && v.env<(uint16_t)sustain_lvl) v.adsr=Sustain;
    }
}
// voice_next_sample (spu.c): a one-shot sample ends at its END block (the
// hardware zeroes the envelope there), which is where these voices stop.
int16_t next_sample(Voice& v) {
    if(v.sample_idx>=28) {
        if(v.flags&1) {v.active=false;return 0;}
        decode_block(v);
    }
    const int16_t raw=spu_gaussian_interpolate(v.previous,v.samples,v.sample_idx,v.phase);
    const int16_t shaped=clamp16(((int32_t)raw*(int32_t)v.env)>>15);
    adsr_run(v);
    v.phase+=v.pitch;
    while(v.phase>=0x1000u) {v.phase-=0x1000u;if(++v.sample_idx>=28) break;}
    return shaped;
}
int16_t main_volume(uint16_t raw) {return (raw&0x8000u) ? 0x7FFF : (int16_t)(uint16_t)(raw<<1);}
bool sample_intact() {
    uint8_t now[sizeof learned.signature];
    spu_ram_peek(learned.addr,now,sizeof now);
    return !std::memcmp(now,learned.signature,sizeof now);
}

void mix(int16_t* stereo,int frames) {
    bool any=false;
    for(const Voice& v:voices) any=any || v.active;
    if(!any || !stereo || frames<=0) return;
    SpuGlobalState g;spu_get_global_state(&g);
    const int32_t main_l=main_volume(g.main_vol_l), main_r=main_volume(g.main_vol_r);
    for(int f=0;f<frames;++f) {
        int32_t sum=0;
        for(Voice& v:voices) if(v.active) sum+=((int32_t)next_sample(v)*v.vol)>>15;
        sum=clamp16(sum);
        stereo[2*f]=clamp16(stereo[2*f]+((sum*main_l)>>15));
        stereo[2*f+1]=clamp16(stereo[2*f+1]+((sum*main_r)>>15));
    }
}
void reset() {for(Voice& v:voices) v.active=false;}
const bool registered=(ttk_audio_set_extra_mix(mix,reset),true);
}

void menu_click_learned(const MenuClickVoice& v) {learned=v;known=true;++learns;}
bool menu_click_known() {return known;}
void menu_click_forget() {known=false;}
bool menu_click_play(uint16_t volume) {
    (void)registered;
    if(!known) return false;
    if(!sample_intact()) {known=false;++misses;return false;}
    // EDuke32's S_GetSlot: a free instance, else the one furthest along.
    Voice* slot=nullptr;
    for(Voice& v:voices) if(!v.active) {slot=&v;break;}
    if(!slot) {
        slot=&voices[0];
        for(Voice& v:voices) if(v.age<slot->age) slot=&v;
        ++stolen;
    }
    Voice& v=*slot;
    v=Voice{};
    v.active=true;v.cur=learned.addr&~15u;v.age=++serial;
    const int span=learned.pitch_max-learned.pitch_min;
    v.pitch=(learned.pitch_min+(span>0 ? (int)(rng()%(unsigned)(span+1)) : 0))&0x3FFF;
    v.vol=(int16_t)(uint16_t)(volume<<1);
    ++started;
    return true;
}
void menu_click_stats(uint64_t out[4]) {out[0]=started;out[1]=stolen;out[2]=learns;out[3]=misses;}
}
