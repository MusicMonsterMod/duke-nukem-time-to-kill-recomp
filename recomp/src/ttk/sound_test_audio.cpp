// D19AI1: SOUND TEST's host voice (see sound_test_audio.h).
#include "sound_test_audio.h"
#include "movie_player.h"
#include "cdrom.h"
#include "spu.h"
#include "spu_gauss.h"
#include "psx_sdl.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

extern "C" uint32_t psx_mod_read_word(uint32_t address);
extern "C" int host_volume_get(void);

namespace ttk::sound_test {
namespace {
constexpr uint32_t snd_effects=0x800c39e0, snd_music=0x800c39e4, snd_speech=0x800c39e8, snd_mode=0x800c39ec;
constexpr int movie_cd_volume=0x2ccc;   // 0x8006ade8: the movie player's CD input volume
// Decoded ahead of the output: a load behind the menu (turbo, an audio
// resync, a stall of the emulation thread) leaves this much to play.
constexpr int lead_frames=44100*8, chunk_frames=44100/4;
enum class Kind {None, Xa, Pcm, Adpcm, Song};
struct Voice {
    Kind kind=Kind::None;
    // XA
    int first=0,end=0,file=0,channel=0,sector=0,history[4]={};bool loop=false;Bus bus=Bus::Music;
    int16_t pcm[9408*2]={};int count=0,cursor=0,misses=0;
    // PCM cue
    const int16_t* mono=nullptr;unsigned frames=0,at=0;
    // ADPCM
    std::vector<uint8_t> blocks;uint32_t block=0,loop_block=0;
    int16_t samples[28]={},previous[3]={},hist1=0,hist2=0;int sample_idx=28;uint8_t flags=0;
    uint32_t phase=0,pitch=0;int volume=0;
    std::shared_ptr<ttk::media::SongFile> song;
} voice;
uint64_t pushed=0,started=0,sectors=0;
bool last_kind_effects=false;   // the source plays at SOUND EFFECTS (cues, other banks)
#if defined(PSX_SDL3)
SDL_AudioStream* out=nullptr;   // our own logical device: SDL mixes it with the game's in real time
#endif

int16_t clamp16(int32_t v) {return (int16_t)std::clamp(v,-32768,32767);}

// The next decoded sector of the XA source (false: the source ended).
bool next_sector(Voice& v) {
    // Channels are interleaved every eight sectors (music, Duke's lines) or
    // one sound sector in eight (the movies); a bounded search per call.
    for(int tries=0;tries<64;++tries) {
        if(v.sector>=v.end) {
            if(!v.loop) return false;
            v.sector=v.first;std::fill(std::begin(v.history),std::end(v.history),0);
        }
        const int n=cdrom_host_xa_read(v.sector++,v.file,v.channel,v.history,v.pcm);
        if(n<0) return false;
        if(n>0) {v.count=n;v.cursor=0;++sectors;return true;}
    }
    return ++v.misses<8;   // a long run of other sectors: try again next call
}
// The framework SPU's decode_block (spu.c) over the sample's own bytes.
void decode_block(Voice& v) {
    static const int f0[5]={0,60,115,98,122}, f1[5]={0,0,-52,-55,-60};
    const uint8_t* b=v.blocks.data()+16*v.block;
    int shift=b[0]&15, filter=(b[0]>>4)&15;
    if(filter>4) filter=0;
    if(shift>12) shift=12;
    if(b[1]&4) v.loop_block=v.block;
    v.previous[0]=v.samples[25];v.previous[1]=v.samples[26];v.previous[2]=v.samples[27];
    int o=0;
    for(int i=0;i<14;++i) for(int n=0;n<2;++n) {
        int s4=n==0 ? (b[2+i]&15) : (b[2+i]>>4);
        if(s4&8) s4-=16;
        int32_t s=(s4<<12)>>shift;
        s+=(v.hist1*f0[filter]+v.hist2*f1[filter]+32)>>6;
        s=clamp16(s);
        v.hist2=v.hist1;v.hist1=(int16_t)s;v.samples[o++]=(int16_t)s;
    }
    v.flags=b[1];v.sample_idx=0;++v.block;
}
// voice_next_sample (spu.c): at an end block a repeat flag goes back to the
// loop block, otherwise the voice ends (the hardware zeroes the envelope).
bool adpcm_sample(Voice& v,int16_t& s) {
    if(v.sample_idx>=28) {
        if(v.block>0 && (v.flags&1)) {
            if(!(v.flags&2)) return false;
            v.block=v.loop_block;
        }
        if(v.block>=v.blocks.size()/16) return false;
        decode_block(v);
    }
    s=spu_gaussian_interpolate(v.previous,v.samples,v.sample_idx,v.phase);
    v.phase+=v.pitch;
    while(v.phase>=0x1000u) {v.phase-=0x1000u;if(++v.sample_idx>=28) break;}
    return true;
}
// Up to n stereo frames of the source at unit gain (the slider is the
// stream's gain); fewer when it ends (the voice then ends).
int produce(int16_t* stereo,int n) {
    Voice& v=voice;
    int i=0;
    switch(v.kind) {
    case Kind::Xa: {
        const bool mono=psx_mod_read_word(snd_mode)==1;   // as the second music bus folds
        for(;i<n;++i) {
            if(v.cursor>=v.count && !next_sector(v)) {if(v.misses>=8 || v.sector>=v.end) v.kind=Kind::None;break;}
            int l=v.pcm[2*v.cursor],r=v.pcm[2*v.cursor+1];++v.cursor;
            if(mono) l=r=(l+r)/2;
            stereo[2*i]=(int16_t)l;stereo[2*i+1]=(int16_t)r;
        }
        break;
    }
    case Kind::Pcm:
        for(;i<n && v.at<v.frames;++i) stereo[2*i]=stereo[2*i+1]=v.mono[v.at++];
        if(v.at>=v.frames) v.kind=Kind::None;
        break;
    case Kind::Adpcm:
        for(;i<n;++i) {
            int16_t s;
            if(!adpcm_sample(v,s)) {v.kind=Kind::None;break;}
            // The entry's volume (of 16383; the voice register's << 1 >> 15).
            stereo[2*i]=stereo[2*i+1]=clamp16(((int32_t)s*v.volume)>>14);
        }
        break;
    case Kind::Song:
        i=ttk::media::song_read(*v.song,stereo,n);
        if(i<n) {v.kind=Kind::None;v.song.reset();}
        break;
    case Kind::None: break;
    }
    return i;
}
// The level the game sets for the source, live: the CD input volume (1.15)
// of the MUSIC / SPEECH slider or the movie player, else SOUND EFFECTS (of
// 16383, as the cues and sound_volume take it); then MASTER VOLUME.
float gain() {
    float g;
    switch(voice.bus) {
    case Bus::Music: g=std::clamp(int32_t(psx_mod_read_word(snd_music)),0,16383)/32768.f;break;
    case Bus::Speech: g=std::clamp(int32_t(psx_mod_read_word(snd_speech)),0,16383)/32768.f;break;
    default: g=movie_cd_volume/32768.f;break;
    }
    if(last_kind_effects) g=std::clamp(int32_t(psx_mod_read_word(snd_effects)),0,0x3fff)/16383.f;
    return g*std::clamp(host_volume_get(),0,100)/100.f;
}
}  // namespace

void pump() {
#if defined(PSX_SDL3)
    if(!out) return;
    SDL_SetAudioStreamGain(out,gain());
    static int16_t buf[chunk_frames*2];
    for(int k=0;k<64 && voice.kind!=Kind::None;++k) {
        const int queued=SDL_GetAudioStreamQueued(out)/4;
        if(queued<0 || queued>=lead_frames) break;
        const int n=produce(buf,chunk_frames);
        if(n>0 && SDL_PutAudioStreamData(out,buf,n*4)) pushed+=(uint64_t)n;
    }
#endif
}
namespace {
bool begin(Kind kind,bool effects) {
#if defined(PSX_SDL3)
    if(!out) {
        SDL_AudioSpec spec{};spec.freq=44100;spec.format=SDL_AUDIO_S16;spec.channels=2;
        out=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
        if(!out) {std::fprintf(stderr,"[TTK sound test] no audio stream: %s\n",SDL_GetError());return false;}
        SDL_ResumeAudioStreamDevice(out);
    }
    SDL_ClearAudioStream(out);
    voice.kind=kind;last_kind_effects=effects;++started;
    pump();
    return true;
#else
    (void)kind;(void)effects;return false;
#endif
}
}  // namespace

bool play_xa(int first,int end,int file,int channel,bool loop,Bus bus) {
    if(first<=0 || end<=first) return false;
    voice=Voice{};
    voice.first=voice.sector=first;voice.end=end;voice.file=file;voice.channel=channel;voice.loop=loop;voice.bus=bus;
    if(!next_sector(voice)) {voice.kind=Kind::None;return false;}
    return begin(Kind::Xa,false);
}
bool play_pcm(const int16_t* mono,unsigned frames) {
    if(!mono || !frames) return false;
    voice=Voice{};
    voice.mono=mono;voice.frames=frames;
    return begin(Kind::Pcm,true);
}
bool play_song() {
    voice=Voice{};
    voice.song=ttk::media::song_open();voice.bus=Bus::Movie;
    return voice.song && begin(Kind::Song,false);
}
static int last_pitch=0;   // D19AI2 diagnostics (voice_pitch)
bool play_adpcm(std::vector<uint8_t> blocks,int pitch,int volume) {
    if(blocks.size()<16 || pitch<=0) return false;
    voice=Voice{};
    blocks.resize(blocks.size()/16*16);
    voice.blocks=std::move(blocks);
    voice.pitch=(uint32_t)std::clamp(pitch,1,0x3fff);last_pitch=(int)voice.pitch;
    voice.volume=std::clamp(volume,0,0x3fff);
    return begin(Kind::Adpcm,true);
}
void stop() {
    voice.kind=Kind::None;voice.song.reset();
#if defined(PSX_SDL3)
    if(out) SDL_ClearAudioStream(out);
#endif
}
bool active() {
#if defined(PSX_SDL3)
    return voice.kind!=Kind::None || (out && SDL_GetAudioStreamQueued(out)>0);
#else
    return false;
#endif
}
void close() {
    stop();
#if defined(PSX_SDL3)
    if(out) {SDL_DestroyAudioStream(out);out=nullptr;}
#endif
}
int voice_pitch() {return active() ? last_pitch : 0;}
void stats(uint64_t o[4]) {
    o[0]=pushed;o[1]=started;o[2]=sectors;
#if defined(PSX_SDL3)
    o[3]=out ? (uint64_t)std::max(0,SDL_GetAudioStreamQueued(out)/4) : 0;
#else
    o[3]=0;
#endif
}
uint64_t sample_hash(const uint8_t* data,size_t size) {
    uint64_t h=1469598103934665603ull;
    for(size_t i=0;i<size;++i) {h^=data[i];h*=1099511628211ull;}
    return h;
}
namespace {
// ISO 9660 over the mounted disc (Mode 2 Form 1 user data at +24).
bool user_sector(int lba,uint8_t* out) {
    uint8_t raw[2352];
    if(!cdrom_host_raw_read(lba,raw)) return false;
    std::memcpy(out,raw+(raw[15]==2 ? 24 : 16),2048);
    return true;
}
uint32_t le32(const uint8_t* p) {return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24;}
uint16_t le16(const uint8_t* p) {return (uint16_t)(p[0]|p[1]<<8);}
// A directory's entry by name: its extent and size (false: absent).
bool find_entry(uint32_t dir,uint32_t size,const char* name,uint32_t& lba,uint32_t& bytes) {
    const size_t n=std::strlen(name);
    uint8_t sec[2048];
    for(uint32_t off=0;off<size;off+=2048) {
        if(!user_sector((int)(dir+off/2048),sec)) return false;
        for(uint32_t i=0;i<2048;) {
            const uint8_t len=sec[i];
            if(!len || i+len>2048) break;
            if(sec[i+32]==n && !std::memcmp(sec+i+33,name,n)) {lba=le32(sec+i+2);bytes=le32(sec+i+10);return true;}
            i+=len;
        }
    }
    return false;
}
bool read_file(const char* const* path,int parts,std::vector<uint8_t>& out) {
    uint8_t pvd[2048];
    if(!user_sector(16,pvd) || pvd[0]!=1 || std::memcmp(pvd+1,"CD001",5)) return false;
    uint32_t lba=le32(pvd+156+2),size=le32(pvd+156+10);
    for(int i=0;i<parts;++i) if(!find_entry(lba,size,path[i],lba,size)) return false;
    if(size>4u<<20) return false;
    out.resize(size);
    uint8_t sec[2048];
    for(uint32_t off=0;off<size;off+=2048) {
        if(!user_sector((int)(lba+off/2048),sec)) return false;
        std::memcpy(out.data()+off,sec,std::min<uint32_t>(2048,size-off));
    }
    return true;
}
// One SND.DAT (tools/local/build_ttk_sound.py's Bank): 29 groups of (count,
// offset) at +0xc, 16-byte entries from +0xf4; the VH after the table (its
// sample count at +0x16, its last 0x200 bytes 256 sizes / 8), then the VB.
void parse_bank(int level,const std::vector<uint8_t>& d,std::vector<BankSound>& out) {
    constexpr uint32_t groups=29,entries=12+8*groups;
    if(d.size()<entries) return;
    const uint32_t table=le32(&d[0]),vh_size=le32(&d[4]),vb_size=le32(&d[8]);
    if(table<entries || table>0x2000 || (uint64_t)table+vh_size+vb_size>d.size() || vh_size<0x220) return;
    const uint8_t* vh=&d[table];
    if(std::memcmp(vh,"pBAV",4)) return;
    const int used=le16(vh+0x16);
    std::vector<uint32_t> start(257,0),size(257,0);
    uint32_t at=0;
    for(int v=1;v<=used && v<256;++v) {size[v]=8u*le16(vh+vh_size-0x200+2*v);start[v]=at;at+=size[v];}
    if(at>vb_size) return;
    const uint8_t* vb=vh+vh_size;
    const uint32_t base=le32(&d[16])-entries;   // group 0's offset is the first entry's
    for(uint32_t g=0;g<groups;++g) {
        const uint32_t count=le32(&d[12+8*g]),ptr=le32(&d[16+8*g]);
        if(count>0x7ff || ptr<base || (uint64_t)(ptr-base)+16*count>table) continue;
        for(uint32_t i=0;i<count;++i) {
            const uint8_t* e=&d[ptr-base+16*i];
            if(e[4]&0x80) continue;
            const int v=e[0]*16+e[1]+1;
            if(v<1 || v>used || v>=256 || size[v]<16) continue;
            const uint8_t* sample=vb+start[v];
            const uint64_t h=sample_hash(sample,size[v]);
            // D19AI2: one sound per sample and note (a level that plays the
            // sample at another note has a sound of its own); the levels that
            // have it are gathered on the first.
            bool known=false;
            for(BankSound& o:out) if(o.hash==h && o.note==e[2]) {o.levels|=1u<<level;known=true;break;}
            if(known) continue;
            BankSound b;b.levels=1u<<level;
            b.level=level;b.id=g<<12|i;b.note=e[2];b.volume=(int16_t)le16(e+6);
            b.positional=e[12]!=1;b.range=e[13]|e[14]<<8;b.hash=h;
            b.blocks.assign(sample,sample+size[v]);
            for(uint32_t k=0;k+16<=size[v];k+=16) if(sample[k+1]&1) {b.loop=(sample[k+1]&2)!=0;break;}
            out.push_back(std::move(b));
        }
    }
}
}  // namespace
const std::vector<BankSound>& disc_bank_sounds() {
    static std::vector<BankSound> sounds;
    static bool read=false;
    if(read) return sounds;
    read=true;
    std::vector<uint8_t> file;
    for(int level=0;level<32;++level) {
        char d[8],db[8];
        std::snprintf(d,sizeof d,"D%d",level/10);std::snprintf(db,sizeof db,"DB%02d",level);
        const char* const path[]={d,db,"SND.DAT;1"};
        if(read_file(path,3,file)) parse_bank(level,file,sounds);
    }
    return sounds;
}
}  // namespace ttk::sound_test
