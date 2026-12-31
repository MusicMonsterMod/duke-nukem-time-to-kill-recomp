// D18F: the recomp's own movies and cards (note 657).
//
// Owned SLUS-00583. Every movie goes through one resident player,
// 0x800aaea8(a0 = clip, a1 = skip enable), returning 0 played, 1 skipped,
// -1 error. Its eight wrappers (0x800aa9d8 + 0x50 n) load MOVIE.OVR, set the
// display, call it, then restore. The clip table 0x800c6764 holds {frames,
// sector} a clip, from the disc base 0x800d7178. The startup card (COPY.BS,
// file 2) is shown by 0x8001b3d4: it loads the file, decodes it through the
// still decoder 0x800aac58 and holds it 8 s (2 s before a button counts). The
// game over screen (mode 3) loads one of seven FAIL cards into 0x800d2690 and
// decodes it through the same 0x800aac58, from 0x80028374.
//
// Modernized (OpenGL presenter, identity checked), the recomp owns them:
//  * Movies: 0x800aaea8 runs natively. On entry it makes the original's
//    first calls (0x8006ac84 0x3fff, 0x8006ade8, 0x8001fab4: SPU and CD
//    volume, the display), pushes a marked frame (ra, magic, clip, time) and
//    then lets the game wait one field at a time (VSync 0x800aee6c with the
//    return address 0x800aaea8, so every field re-enters here). The host
//    reads the clip's sectors from the disc image, demultiplexes them
//    (movie_str), decodes the frames with its own MDEC decoder (movie_codec,
//    bit-exact with the original's output) and the XA audio (the runtime's
//    decoder), and shows each frame when its last sector would have arrived
//    (sector / 150 s, the original's double-speed clock). A skip key ends it
//    at once. On the way out it clears what the original's teardown clears
//    (0x800aae84) and returns the original's result.
//  * The startup card: 0x8001b3d4 runs natively for file 2: the original's
//    allocation and setup calls, then the card from the disc, held 8 s,
//    skippable at once, with fades; its two field counters advance a field.
//  * The game over cards: 0x800aac58 from 0x8002837c decodes the loaded card
//    on the host (from the game's own buffer) instead of the guest's MDEC
//    path, and the card is drawn by the presenter under our game over page.
// Replacements: <exe>/media/<NAME>.mpg (MPEG-1 video, MP2 audio) for a clip,
// <NAME>.png for a card (DNTTK_MEDIA_DIR overrides the folder); the disc's own
// otherwise. DNTTK_MOVIES=original keeps the game's own player.
//
// D76, STREAMER MODE: the disc's INTRO without its licensed song. Its XA
// sectors are never decoded; <streamer>/intro-song.mp2 plays instead (silence
// without it), and the picture ends at streamer_frames, in the black between
// the last scene and the card, and stays black until the song has ended. A
// media/INTRO.mpg is the player's own movie
// and plays as it is. Where our player cannot run (DNTTK_MOVIES=original, the
// Classic renderer), the INTRO is skipped: the game's own would play the song.
#include "psx_replay_local.h"
#include "movie_player.h"
#include "base_path.h"
#include "movie_codec.h"
#include "movie_str.h"
#include "mod_plugins.h"
#include "cpu_state.h"
#include "dirty_ram_interp.h"
#include "code_identity.h"
#include "cdrom.h"
#include "spu.h"
#include "psx_sdl.h"
#include "pc_input.h"
#include "ttk_movie_view.h"
#include "live_env.h"
#include "modern_controls.h"
#include "screen_flash.h"
#include <cstddef>
#include <strings.h>
#include <cstdio>
#include "../../third_party/pl_mpeg/pl_mpeg.h"
#define STBI_NO_STDIO   // the runtime builds stb_image without stdio (psx_window_icon.cpp)
#include "../../psxrecomp/runtime/third_party/stb_image.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <vector>

extern PSX_RL uint64_t psx_cycle_count;
#ifndef TTK_STREAMER_DIR
#define TTK_STREAMER_DIR ""
#endif

namespace ttk::media {
namespace {
constexpr uint32_t play_entry=0x800aaea8u, still_entry=0x8001b3d4u, bs_entry=0x800aac58u;
constexpr uint32_t vsync_fn=0x800aee6cu, clip_table=0x800c6764u, disc_base=0x800d7178u;
constexpr uint32_t card_ra=0x8002837cu, game_mode=0x800bcbb0u, card_buffer=0x800d2690u;
constexpr uint32_t frame_magic=0x44313846u;   // "F81D"
constexpr uint32_t sentinel=0x800000fcu;
constexpr double guest_hz=33868800.0;
constexpr int out_rate=44100, frames_per_sector=out_rate/str_sectors_per_second;   // 294
const char* const clip_names[8]={"LOGO","GTLOGO","INTRO","VICTRY","RTOPEN","CREDIT","KILT","3DRLOGO"};
struct DiscStill {const char* name;int lba;};
// /DATA (owned disc): the startup card, then the seven game over cards.
constexpr DiscStill disc_stills[]={{"COPY",23832},{"FAIL00",23877},{"FAIL01",23886},{"FAIL02",23895},
                                   {"FAIL03",23905},{"FAIL04",23913},{"FAIL05",23923},{"FAIL06",23933}};
constexpr int still_max_sectors=48;

struct Guard {uint32_t address,size;const char* digest;};
constexpr Guard guards[]={
    {0x800aaea8u,0x38cu,"b68f02f87059675ecb9829f242ae734861c8f07f0d22a08d7e1212faf9b91af7"},   // the movie player
    {0x8001b3d4u,0x154u,"c8b7485fae3958a727de886e74db90e09b126806ead955be03b0ebac01b142c3"},   // the startup card
    {0x80028318u,0x88u,"cbed9c4dd897ecb2ba7fc5ae267b547b0fc81bbb2c4fe053831e65435f14f1ea"},    // the game over card
    {0x800aac58u,0x30u,"aa3bcb90c446ddc23c395b3ac9d18687078b4290a9f8ddbf47ccbc01f7116532"},    // the still decoder entry
    {0x800aa9d8u,0x280u,"0338663059694d643460f2a2483f96232287ac7641b51c07a6c1ac84c5ed859e"},   // the eight wrappers
};
std::array<std::vector<uint32_t>,std::size(guards)> expected;
// Only a pass is kept: asked before the game is loaded it fails, and is asked
// again at the next movie.
bool authentic() {
    static bool ok=false,told=false;
    if(!ok) {
        ok=code_identity(guards,expected);
        for(auto& e:expected) if(!ok) e.clear();
        if(!ok && !told && psx_mod_read_word(play_entry)) {
            told=true;std::fprintf(stderr,"[TTK movies] executable identity mismatch: the game's own movie player kept\n");
        }
    }
    return ok;
}
bool movies_original() {
    static const bool v=[]{const char* t=std::getenv("DNTTK_MOVIES");return t && !std::strcmp(t,"original");}();
    return v;
}
std::atomic<bool> presenter_asked{false};
bool ready() {return !movies_original() && presenter_asked.load() && !psx_mod_replay_active() && authentic();}

std::string media_dir() {
    if(const char* d=std::getenv("DNTTK_MEDIA_DIR"); d && *d) {std::string s=d;if(s.back()!='/') s+='/';return s;}
    std::string s;
    if(auto base=ttk_base_path()) {
        s=std::string(base)+"media/";
#if !defined(PSX_SDL3)
        SDL_free((void*)base);
#endif
    }
    return s;
}
std::string media_file(const char* name,const char* ext) {
    const std::string dir=media_dir();
    if(dir.empty()) return {};
    const std::string path=dir+name+ext;
    if(FILE* f=std::fopen(path.c_str(),"rb")) {std::fclose(f);return path;}
    return {};
}

// ---- D76: streamer mode's song ----
// The disc's INTRO is black in its frames 2077-2088 (138.4-139.2 s), then the
// song's card appears. The last frame shown lies in that black, which then
// stays until our song has ended, however long it rings on.
constexpr int streamer_frames=2084;
std::string streamer_file(const char* name) {
    std::string dir;std::error_code ec;
    if(const char* e=std::getenv("DNTTK_STREAMER_DIR"); e && *e) dir=e;
    else if(*TTK_STREAMER_DIR && std::filesystem::is_directory(TTK_STREAMER_DIR,ec)) dir=TTK_STREAMER_DIR;
    else if(auto base=ttk_base_path()) {
        dir=std::string(base)+"streamer";
#if !defined(PSX_SDL3)
        SDL_free((void*)base);
#endif
    }
    return dir+"/"+name;
}
plm_audio_t* open_song() {
    const std::string path=streamer_file("intro-song.mp2");
    plm_buffer_t* b=plm_buffer_create_with_filename(path.c_str());
    if(!b) return nullptr;
    plm_audio_t* a=plm_audio_create_with_buffer(b,1);
    if(a && plm_audio_has_header(a) && plm_audio_get_samplerate(a)>0) return a;
    std::fprintf(stderr,"[TTK movies] %s is no MP2 sound: the INTRO is silent\n",path.c_str());
    if(a) plm_audio_destroy(a);
    return nullptr;
}

// ---- a call into the game, on a copy of its registers (the menu's way) ----
uint32_t guest_call(CPUState* source,uint32_t address,uint32_t a0=0,uint32_t a1=0) {
    CPUState cpu=*source;
    cpu.pc=0;cpu.gpr[29]=source->gpr[29]-0x100;cpu.gpr[31]=sentinel;
    cpu.gpr[4]=a0;cpu.gpr[5]=a1;
    psx_mod_host_call_begin();
    psx_dispatch_call(&cpu,address,sentinel);
    psx_mod_host_call_end();
    return cpu.gpr[2];
}

// ---- the picture the presenter draws ----
struct Shown {
    bool on=false;
    std::vector<uint32_t> px;   // BGRA
    int w=0,h=0;uint32_t gen=0;
    float rect[4]={0,0,1,1};
    float aspect=0;             // > 0: drawn in that shape, fitted to the window
    float bright=1.f;
    bool card=false;            // a game over card: up while the game is in mode 3
    uint32_t card_ms=0;         // when the card came up (its fade in)
};
std::mutex view_mutex;
Shown shown;                    // under view_mutex
std::vector<uint32_t> faded;uint32_t faded_gen=0,faded_src=~0u;float faded_bright=-1;
uint64_t view_asks=0,view_draws=0;

void fit_rect(int w,int h,float r[4]) {
    // Square pixels in the 4:3 area: letterboxed or pillarboxed.
    const float a=(float)w/(float)std::max(1,h),area=4.f/3.f;
    if(a>=area) {const float f=area/a;r[0]=0;r[2]=1;r[1]=(1-f)/2;r[3]=1-r[1];}
    else {const float f=a/area;r[1]=0;r[3]=1;r[0]=(1-f)/2;r[2]=1-r[0];}
}
// A disc frame as the PS1 displays it: the full width; 240 lines (480 for a
// frame over 368 wide), the picture centered in them.
void disc_rect(int w,int h,float r[4]) {
    const float lines=w>368 ? 480.f : 240.f, f=std::min(1.f,(float)h/lines);
    r[0]=0;r[2]=1;r[1]=(1-f)/2;r[3]=1-r[1];
}
// Each disc clip's shape. 0: the PS1's place in the 4:3 area. INTRO, VICTRY
// and KILT were rendered as wide cinema frames squeezed into 320 x 240: the
// PS1 shows the INTRO as an 8:3 band (320 across, 240 of 480 lines), and
// VICTRY's round headlight, seen head-on, measures 2.57:1 (note 657). A 4:3
// or 16:9 fill stretches them tall. CREDIT and the logos are 4:3 (CREDIT
// reviewed by the user). The console's movie NAME W:H changes one for the
// session.
constexpr float band=8.f/3.f;
//                                 LOGO GTLOGO INTRO VICTRY RTOPEN CREDIT KILT 3DRLOGO
std::atomic<float> clip_aspect[8]={0.f, 0.f,   band, band,  0.f,   0.f,   band,0.f};
// A replacement keeps its own shape, fitted to the window.
float own_aspect(int w,int h) {return h>0 ? (float)w/(float)h : 0.f;}
void publish(std::vector<uint32_t>&& px,int w,int h,const float r[4],bool card,float aspect=0) {
    screen_fade_movie_shown();   // our own picture fades itself in (any fade under it ends)
    std::lock_guard<std::mutex> l(view_mutex);
    shown.px=std::move(px);shown.w=w;shown.h=h;++shown.gen;
    std::copy(r,r+4,shown.rect);shown.aspect=aspect;shown.on=true;shown.card=card;
    if(card) shown.card_ms=SDL_GetTicks();
}
void set_bright(float b) {std::lock_guard<std::mutex> l(view_mutex);shown.bright=std::clamp(b,0.f,1.f);}
void view_off() {std::lock_guard<std::mutex> l(view_mutex);shown.on=false;shown.card=false;shown.px.clear();shown.w=shown.h=0;++shown.gen;}
std::vector<uint32_t> rgb_to_bgra(const std::vector<uint8_t>& rgb,int w,int h) {
    std::vector<uint32_t> px((size_t)w*h);
    for(size_t i=0;i<px.size();++i) px[i]=0xff000000u|(uint32_t)rgb[3*i]<<16|(uint32_t)rgb[3*i+1]<<8|rgb[3*i+2];
    return px;
}

// ---- the movie's sound ----
std::mutex audio_mutex;
struct Sound {
    bool on=false;
    std::vector<int16_t> pcm;   // stereo, from timeline frame base
    int64_t base=0;             // the timeline frame (44.1 kHz from the clip's start) of pcm[0]
    int64_t pos=0;              // the next frame to mix
    float gain=1.f;
    uint64_t start_cycles=0;
    uint64_t mixed=0;
} sound;                        // under audio_mutex
void sound_start(uint64_t start_cycles,int64_t pos) {
    std::lock_guard<std::mutex> l(audio_mutex);
    sound=Sound{};sound.on=true;sound.start_cycles=start_cycles;sound.pos=pos;sound.base=pos;
}
void sound_stop() {std::lock_guard<std::mutex> l(audio_mutex);sound.on=false;sound.pcm.clear();}
// Appends frames that start at timeline frame at (gaps are silence).
void sound_put(int64_t at,const int16_t* stereo,int frames) {
    std::lock_guard<std::mutex> l(audio_mutex);
    if(!sound.on) return;
    const int64_t end=sound.base+(int64_t)sound.pcm.size()/2;
    if(at>end) sound.pcm.resize(sound.pcm.size()+2*(size_t)(at-end),0);
    else if(at<end) {   // overlap: keep what is there
        const int64_t skip=std::min<int64_t>(end-at,frames);
        stereo+=2*skip;frames-=(int)skip;
    }
    if(frames>0) sound.pcm.insert(sound.pcm.end(),stereo,stereo+2*frames);
}
int64_t sound_end() {std::lock_guard<std::mutex> l(audio_mutex);return sound.base+(int64_t)sound.pcm.size()/2;}

// ---- one clip or card in play ----
enum class Kind {None,Movie,Still};
struct Play {
    Kind kind=Kind::None;
    int id=-1;const char* name="";
    bool skippable=true;
    uint64_t start_cycles=0;
    double t=0;
    // the disc's stream
    int lba0=0,rel=0,count=0,quiet=0,demuxed=0;
    StrDemux demux;
    std::deque<StrFrame> pending;
    uint32_t shown_number=0;double last_due=0;
    int xa_file=-1,xa_channel=-1,hist[4]={0,0,0,0};bool audio_started=false;
    // a replacement
    plm_t* plm=nullptr;bool plm_frame_ready=false;double plm_frame_time=0;std::vector<uint32_t> plm_px;int plm_w=0,plm_h=0;
    double plm_audio_time=0;int plm_rate=out_rate;
    // D76
    bool streamer=false;plm_audio_t* song=nullptr;double song_time=0;
    // the card
    double hold=8.0;uint32_t units=0;
    // ending
    double end_at=-1,fade_from=-1,fade_len=0.2;
    uint32_t presses0=0;
    bool skipped=false,done=false,replaced=false;
    uint32_t loads=0;
} play;
std::atomic<uint32_t> presses{0};
// The console's preview (movie NAME): played over everything at the title or
// a paused game, the game's sound muted and its menu keys held.
std::atomic<int> preview_request{-1};
std::atomic<bool> previewing{false};
std::atomic<uint32_t> request_ms{0};
constexpr uint32_t request_wait_ms=3000;   // a request the game never takes up is dropped
uint64_t previews=0,streamer_plays=0,streamer_skips=0;
std::atomic<bool> held_last{false};
uint64_t plays=0,skips=0,completes=0,stills=0,cards=0,replacements=0,resumes=0,declines=0,decoded=0,decode_errors=0;
std::string last_card;

void close_play() {
    if(play.plm) {plm_destroy(play.plm);play.plm=nullptr;}
    if(play.song) {plm_audio_destroy(play.song);play.song=nullptr;}
    play=Play{};
}

bool read_user(int lba,uint8_t* out2048) {
    uint8_t raw[raw_sector_bytes];
    if(!cdrom_host_raw_read(lba,raw)) return false;
    std::memcpy(out2048,raw+24,2048);
    return true;
}
// A disc still's bytes (it ends where the next file starts; the decoder stops
// at its own end).
std::vector<uint8_t> disc_still_bytes(int lba) {
    std::vector<uint8_t> out(still_max_sectors*2048);
    for(int i=0;i<still_max_sectors;++i) if(!read_user(lba+i,out.data()+2048*i)) {out.resize(2048*i);break;}
    return out;
}
bool decode_still(const std::vector<uint8_t>& bs,std::vector<uint32_t>& px,int& w,int& h) {
    w=512;h=240;
    std::vector<uint8_t> rgb((size_t)w*h*3);
    if(const char* err=bs_decode(bs.data(),bs.size(),w,h,rgb.data())) {
        ++decode_errors;std::fprintf(stderr,"[TTK movies] card decode: %s\n",err);return false;
    }
    px=rgb_to_bgra(rgb,w,h);
    return true;
}
bool load_png(const std::string& path,std::vector<uint32_t>& px,int& w,int& h) {
    std::vector<uint8_t> file;
    if(FILE* f=std::fopen(path.c_str(),"rb")) {
        uint8_t buf[65536];size_t got;
        while((got=std::fread(buf,1,sizeof buf,f))>0) file.insert(file.end(),buf,buf+got);
        std::fclose(f);
    }
    int n=0;
    unsigned char* d=file.empty() ? nullptr : stbi_load_from_memory(file.data(),(int)file.size(),&w,&h,&n,4);
    if(!d) {std::fprintf(stderr,"[TTK movies] unreadable picture %s\n",path.c_str());return false;}
    px.resize((size_t)w*h);
    for(size_t i=0;i<px.size();++i) px[i]=0xff000000u|(uint32_t)d[4*i]<<16|(uint32_t)d[4*i+1]<<8|d[4*i+2];
    stbi_image_free(d);
    return true;
}

// ---- movies ----
double now_t() {return (double)(psx_cycle_count-play.start_cycles)/guest_hz;}
void pump_disc(double until) {
    uint8_t raw[raw_sector_bytes];
    int16_t pcm[9408*2];
    while(play.rel<play.count*20+4000 && (double)play.rel/str_sectors_per_second<until && play.quiet<600) {
        const int rel=play.rel++;
        if(!cdrom_host_raw_read(play.lba0+rel,raw)) {play.quiet=600;break;}
        StrAudioInfo ai;
        const StrSector kind=str_classify(raw,&ai);
        if(kind==StrSector::Video) {
            play.quiet=0;
            StrFrame f;
            // Frames count up to the table's count; the next file on the disc
            // (LOGO is followed by LOGOB, its frames numbered from 1 again)
            // is not read: reading stops at the clip's last frame.
            if(play.demux.feed(raw,rel,f) && (int)f.number>play.demuxed && (int)f.number<=play.count) {
                play.demuxed=(int)f.number;
                play.pending.push_back(std::move(f));
                if(play.demuxed>=play.count) {play.quiet=600;break;}
            }
        } else if(kind==StrSector::Audio) {
            if(play.streamer) continue;   // D76: the licensed song is never decoded
            if(play.xa_file<0) {play.xa_file=ai.file;play.xa_channel=ai.channel;}
            if(ai.file!=play.xa_file || ai.channel!=play.xa_channel) continue;
            const int n=cdrom_host_xa_read(play.lba0+rel,ai.file,ai.channel,play.hist,pcm);
            if(n>0) {
                // The first sound sector plays when it is read; the rest follow on.
                const int64_t at=play.audio_started ? sound_end() : (int64_t)rel*frames_per_sector;
                play.audio_started=true;
                sound_put(at,pcm,n);
            }
        } else ++play.quiet;
    }
}
void show_disc_frame(StrFrame& f) {
    std::vector<uint8_t> rgb((size_t)f.width*f.height*3);
    if(const char* err=bs_decode(f.data.data(),f.data.size(),f.width,f.height,rgb.data())) {
        ++decode_errors;
        if(decode_errors<8) std::fprintf(stderr,"[TTK movies] %s frame %u: %s\n",play.name,f.number,err);
        return;
    }
    ++decoded;
    float r[4];disc_rect(f.width,f.height,r);
    publish(rgb_to_bgra(rgb,f.width,f.height),f.width,f.height,r,false,play.id>=0 && play.id<8 ? clip_aspect[play.id].load() : 0.f);
}
// MP2 sound (a replacement's, or streamer mode's song) into the timeline.
std::vector<int16_t> plm_pcm(const plm_samples_t* s,int rate) {
    std::vector<int16_t> out;
    const double step=(double)rate/out_rate;
    const int n=(int)((double)s->count/step);
    out.resize(2*(size_t)n);
    for(int i=0;i<n;++i) {
        const int k=std::min((int)(i*step),(int)s->count-1);
        for(int c=0;c<2;++c) out[2*i+c]=(int16_t)std::clamp((int)std::lround(s->interleaved[2*k+c]*32767.f),-32768,32767);
    }
    return out;
}
void put_samples(const plm_samples_t* s,int rate,double shift=0) {
    const std::vector<int16_t> out=plm_pcm(s,rate);
    sound_put((int64_t)std::llround((s->time+shift)*out_rate),out.data(),(int)out.size()/2);
}
// An MP2 decodes this much later than it was recorded (the filter banks of
// coder and decoder), so its samples go in that much earlier.
constexpr int mp2_delay=481;
void pump_song(double until) {
    while(play.song && play.song_time<until) {
        const plm_samples_t* s=plm_audio_decode(play.song);
        if(!s) {plm_audio_destroy(play.song);play.song=nullptr;break;}   // a shorter song: silence after it
        const int rate=plm_audio_get_samplerate(play.song);
        play.song_time=s->time+(double)((int)s->count-mp2_delay)/rate;
        put_samples(s,rate,-(double)mp2_delay/rate);
    }
}
void tick_disc_movie() {
    if(play.streamer) {
        pump_song(play.t+0.5);
        if(play.end_at>=0) return;   // black until the song has ended
    }
    pump_disc(play.t+0.5);
    // The newest frame that is due (a late field shows the latest, as the
    // original shows what it has decoded).
    StrFrame* due=nullptr;
    while(!play.pending.empty() && (double)(play.pending.front().last_sector+1)/str_sectors_per_second<=play.t) {
        if(due) play.pending.pop_front();
        due=&play.pending.front();
        if(play.pending.size()>1 && (double)(play.pending[1].last_sector+1)/str_sectors_per_second<=play.t) continue;
        break;
    }
    if(due) {
        play.shown_number=due->number;play.last_due=(double)(due->last_sector+1)/str_sectors_per_second;
        show_disc_frame(*due);
        play.pending.pop_front();
    }
    const bool stream_over=play.quiet>=600 || play.rel>=play.count*20+4000;
    if(play.end_at<0 && ((int)play.shown_number>=play.count || (stream_over && play.pending.empty())))
        play.end_at=std::max(play.t,play.last_due+1.0/15.0);
}
void tick_plm_movie() {
    // Sound ahead of the picture; then every frame that is due.
    while(play.plm && plm_get_num_audio_streams(play.plm)>0 && play.plm_audio_time<play.t+0.5) {
        plm_samples_t* s=plm_decode_audio(play.plm);
        if(!s) break;
        play.plm_audio_time=s->time+(double)s->count/play.plm_rate;
        put_samples(s,play.plm_rate);
    }
    bool showed=false;
    while(play.plm) {
        if(!play.plm_frame_ready) {
            plm_frame_t* f=plm_decode_video(play.plm);
            if(!f) break;
            play.plm_w=(int)f->width;play.plm_h=(int)f->height;
            play.plm_px.resize((size_t)play.plm_w*play.plm_h);
            plm_frame_to_bgra(f,(uint8_t*)play.plm_px.data(),play.plm_w*4);
            for(auto& p:play.plm_px) p|=0xff000000u;
            play.plm_frame_time=f->time;play.plm_frame_ready=true;
        }
        if(play.plm_frame_time>play.t) break;
        float r[4];fit_rect(play.plm_w,play.plm_h,r);
        publish(std::vector<uint32_t>(play.plm_px),play.plm_w,play.plm_h,r,false,own_aspect(play.plm_w,play.plm_h));
        ++decoded;showed=true;play.plm_frame_ready=false;
        play.last_due=play.plm_frame_time;
    }
    (void)showed;
    if(play.end_at<0 && play.plm && plm_has_ended(play.plm) && !play.plm_frame_ready)
        play.end_at=std::max(play.t,play.plm_audio_time);
}

bool start_movie(int id,double at) {
    close_play();
    play.kind=Kind::Movie;play.id=id;play.name=clip_names[id];
    play.count=(int)psx_mod_read_word(clip_table+8u*id);
    play.lba0=(int)(psx_mod_read_word(clip_table+8u*id+4)+psx_mod_read_word(disc_base));
    if(play.count<=0 || play.count>20000 || play.lba0<=0) {close_play();return false;}
    const std::string rep=media_file(play.name,".mpg");
    if(!rep.empty()) {
        play.plm=plm_create_with_filename(rep.c_str());
        if(play.plm && plm_get_width(play.plm)>0) {
            plm_set_loop(play.plm,0);
            play.plm_rate=std::max(1,plm_get_samplerate(play.plm));
            play.replaced=true;++replacements;
        } else {
            std::fprintf(stderr,"[TTK movies] unreadable movie %s: the disc's own\n",rep.c_str());
            if(play.plm) plm_destroy(play.plm);
            play.plm=nullptr;
        }
    }
    if(!play.replaced) {
        uint8_t raw[raw_sector_bytes];
        if(!cdrom_host_raw_read(play.lba0,raw)) {close_play();return false;}
        if(id==intro_clip && streamer_mode()) {   // D76
            play.streamer=true;play.count=std::min(play.count,streamer_frames);
            play.song=open_song();++streamer_plays;
            std::fprintf(stderr,"[TTK movies] INTRO in streamer mode: %s\n",play.song ? "our own song" : "silent (no intro-song.mp2)");
        }
    }
    play.start_cycles=psx_cycle_count-(uint64_t)(at*guest_hz);
    play.presses0=presses.load();
    play.loads=psx_mod_savestate_loads();
    sound_start(play.start_cycles,(int64_t)(at*out_rate));
    if(at>0) {
        // A savestate in the middle of a clip: catch up without drawing.
        if(play.replaced) {plm_seek(play.plm,at,0);play.plm_audio_time=at;}
        else {
            pump_disc(at);
            if(play.streamer) pump_song(at);   // sound_put keeps nothing from before at
            while(play.pending.size()>1) play.pending.pop_front();
        }
    }
    return true;
}
void begin_end(double len,bool skipped) {
    if(play.fade_from>=0) return;
    play.fade_from=play.t;play.fade_len=len;play.skipped=skipped;
}
void tick_movie() {
    play.t=now_t();
    if(play.replaced) tick_plm_movie(); else tick_disc_movie();
    if(play.skippable && presses.load()!=play.presses0) begin_end(0.12,true);
    if(play.end_at>=0 && play.t>=play.end_at && !play.song && play.t>=play.song_time) begin_end(0.2,false);
    float b=std::min(1.f,(float)(play.t/0.2));
    if(play.fade_from>=0) {
        b=std::min(b,1.f-(float)((play.t-play.fade_from)/play.fade_len));
        if(play.t>=play.fade_from+play.fade_len) play.done=true;
    }
    set_bright(b);
    {std::lock_guard<std::mutex> l(audio_mutex);sound.gain=std::clamp(b,0.f,1.f);}
}

// ---- the native entries ----
// A marked frame below the caller's: [0] ra, [4] magic, [8] what, [12] ms.
void push_frame(CPUState* cpu,uint32_t what) {
    cpu->gpr[29]-=16;
    const uint32_t sp=cpu->gpr[29];
    psx_mod_write_word(sp,cpu->gpr[31]);psx_mod_write_word(sp+4,frame_magic);
    psx_mod_write_word(sp+8,what);psx_mod_write_word(sp+12,0);
}
bool our_frame(CPUState* cpu,uint32_t entry) {return cpu->gpr[31]==entry && psx_mod_read_word(cpu->gpr[29]+4)==frame_magic;}
void wait_field(CPUState* cpu,uint32_t entry) {
    psx_mod_write_word(cpu->gpr[29]+12,(uint32_t)std::lround(play.t*1000.0));
    cpu->gpr[4]=0;cpu->gpr[31]=entry;cpu->pc=vsync_fn;
}
void leave(CPUState* cpu,uint32_t v0) {
    const uint32_t sp=cpu->gpr[29];
    const uint32_t ra=psx_mod_read_word(sp);
    psx_mod_write_word(sp+4,0);   // the mark, so a later call is never taken for ours
    cpu->gpr[29]=sp+16;cpu->gpr[2]=v0;cpu->gpr[31]=ra;cpu->pc=ra;
}

int play_native(CPUState* cpu,uint32_t) {
    if(!our_frame(cpu,play_entry)) {
        const uint32_t id=cpu->gpr[4];
        // D76: the game's own player would play the licensed song. The clip
        // is skipped instead, as the original returns after a skip key.
        if(id==(uint32_t)intro_clip && streamer_mode() && !ready() && !psx_mod_replay_active() && authentic()) {
            ++streamer_skips;std::fprintf(stderr,"[TTK movies] INTRO skipped: streamer mode without the recomp's own player\n");
            cpu->gpr[2]=1;cpu->pc=cpu->gpr[31];return 1;
        }
        if(id>7 || !ready()) {++declines;return 0;}
        if(previewing.exchange(false)) {sound_stop();view_off();close_play();}
        preview_request.store(-1);
        if(!start_movie((int)id,0)) {++declines;return 0;}
        play.skippable=cpu->gpr[5]!=0;
        // The original's first calls: SPU master volume, CD volume, the display.
        guest_call(cpu,0x8006ac84u,0x3fff);
        guest_call(cpu,0x8006ade8u);
        guest_call(cpu,0x8001fab4u);
        push_frame(cpu,id|(play.skippable?1u:0u)<<8);
        ++plays;
        std::fprintf(stderr,"[TTK movies] %s: %s, %d frames\n",play.name,play.replaced?"replacement":"the disc's",play.count);
    } else if(play.kind!=Kind::Movie || play.loads!=psx_mod_savestate_loads()) {
        // A savestate made in a clip: start it again where it was.
        const uint32_t what=psx_mod_read_word(cpu->gpr[29]+8),ms=psx_mod_read_word(cpu->gpr[29]+12);
        if(!start_movie((int)(what&0xff),ms/1000.0)) {leave(cpu,(uint32_t)-1);return 1;}
        play.skippable=(what>>8)&1;++resumes;
    }
    tick_movie();
    if(play.done) {
        // The original's teardown (0x800aae84) leaves these clear.
        for(uint32_t a:{0x800e1f80u,0x800e1f78u,0x800e1f74u,0x800e1f7cu}) psx_mod_write_word(a,0);
        const uint32_t result=play.skipped ? 1u : 0u;
        (play.skipped ? skips : completes)++;
        screen_fade_startup_black();   // black until the next clip or the loading screen
        sound_stop();view_off();close_play();
        leave(cpu,result);
        return 1;
    }
    wait_field(cpu,play_entry);
    return 1;
}

bool start_still(int index,double at) {
    close_play();
    play.kind=Kind::Still;play.id=index;play.name=disc_stills[index].name;
    std::vector<uint32_t> px;int w=0,h=0;
    const std::string rep=media_file(play.name,".png");
    if(!rep.empty() && load_png(rep,px,w,h)) {play.replaced=true;++replacements;}
    else if(!decode_still(disc_still_bytes(disc_stills[index].lba),px,w,h)) {close_play();return false;}
    float r[4];
    if(play.replaced) fit_rect(w,h,r); else {r[0]=0;r[1]=0;r[2]=1;r[3]=1;}
    publish(std::move(px),w,h,r,false,play.replaced ? own_aspect(w,h) : 0.f);
    set_bright(0);
    play.start_cycles=psx_cycle_count-(uint64_t)(at*guest_hz);
    play.presses0=presses.load();
    play.loads=psx_mod_savestate_loads();
    return true;
}
// The startup card's two counters, as the original's loop advances them.
constexpr uint32_t still_counter_a=0x800bcba4u, still_counter_b=0x800c0bd0u;
int still_native(CPUState* cpu,uint32_t) {
    if(!our_frame(cpu,still_entry)) {
        if(cpu->gpr[4]!=2 || !ready()) {++declines;return 0;}
        if(!start_still(0,0)) {++declines;return 0;}
        // The original's allocation and screen setup (its file load and the
        // guest decode are the host's now), then the display on.
        guest_call(cpu,0x8002b8bcu,0x10000);
        guest_call(cpu,0x800204a0u,0x1c);
        guest_call(cpu,0x800b0b70u,1);
        push_frame(cpu,2);
        ++stills;
    } else if(play.kind!=Kind::Still || play.loads!=psx_mod_savestate_loads()) {
        const uint32_t ms=psx_mod_read_word(cpu->gpr[29]+12);
        if(!start_still(0,ms/1000.0)) {guest_call(cpu,0x8002b9f4u,1);leave(cpu,0);return 1;}
        ++resumes;
    }
    play.t=now_t();
    psx_mod_write_word(still_counter_a,psx_mod_read_word(still_counter_a)+1);
    psx_mod_write_word(still_counter_b,psx_mod_read_word(still_counter_b)+1);
    if(presses.load()!=play.presses0) begin_end(0.3,true);
    if(play.t>=play.hold) begin_end(0.3,false);
    float b=std::min(1.f,(float)(play.t/0.3));
    if(play.fade_from>=0) {
        b=std::min(b,1.f-(float)((play.t-play.fade_from)/play.fade_len));
        if(play.t>=play.fade_from+play.fade_len) play.done=true;
    }
    set_bright(b);
    if(play.done) {
        (play.skipped ? skips : completes)++;
        screen_fade_startup_black();   // black until the loading screen fades up
        view_off();close_play();
        guest_call(cpu,0x8002b9f4u,1);
        leave(cpu,0);
        return 1;
    }
    wait_field(cpu,still_entry);
    return 1;
}

// The game over card: decoded here from the game's own buffer.
int bs_native(CPUState* cpu,uint32_t) {
    if(cpu->gpr[31]!=card_ra || !ready() || psx_mod_read_half(game_mode)!=3) return 0;
    const uint32_t buf=cpu->gpr[4];
    if(buf!=psx_mod_read_word(card_buffer)) return 0;
    std::vector<uint8_t> bs(0x10000);
    for(uint32_t i=0;i<bs.size();i+=4) {const uint32_t w=psx_mod_read_word(buf+i);std::memcpy(bs.data()+i,&w,4);}
    // Which card: its first sector against the disc's.
    int index=-1;
    uint8_t sector[2048];
    for(int i=1;i<(int)std::size(disc_stills) && index<0;++i)
        if(read_user(disc_stills[i].lba,sector) && !std::memcmp(sector,bs.data(),2048)) index=i;
    std::vector<uint32_t> px;int w=0,h=0;float r[4]={0,0,1,1};
    bool ok=false,replaced=false;
    if(index>0) {
        const std::string rep=media_file(disc_stills[index].name,".png");
        if(!rep.empty() && load_png(rep,px,w,h)) {ok=replaced=true;fit_rect(w,h,r);++replacements;}
    }
    if(!ok && !decode_still(bs,px,w,h)) return 0;
    last_card=index>0 ? disc_stills[index].name : "unknown";
    publish(std::move(px),w,h,r,true,replaced ? own_aspect(w,h) : 0.f);
    set_bright(1);
    ++cards;
    cpu->gpr[2]=0;cpu->pc=cpu->gpr[31];
    return 1;
}
}  // namespace

bool streamer_mode() {
    if(!input_modernized()) return false;
    const char* v=ttk_live_env("DNTTK_STREAMER_MODE");
    return v && !std::strcmp(v,"on");
}
std::vector<std::string> streamer_credit() {
    static const std::vector<std::string> lines=[]{
        std::vector<std::string> out;
        plm_audio_t* song=open_song();
        if(!song) return out;
        plm_audio_destroy(song);
        std::ifstream f(streamer_file("intro-song.txt"));
        for(std::string s;out.size()<2 && std::getline(f,s);) {
            while(!s.empty() && (s.back()=='\r' || s.back()==' ')) s.pop_back();
            for(char& c:s) c=(char)std::toupper((unsigned char)c);
            if(!s.empty() && s[0]!='#') out.push_back(s);
        }
        if(out.empty()) std::fprintf(stderr,"[TTK movies] intro-song.mp2 has no credit (intro-song.txt)\n");
        return out;
    }();
    return lines;
}
struct SongFile {
    plm_audio_t* audio=nullptr;std::vector<int16_t> pcm;size_t at=0;
    SongFile()=default;
    SongFile(const SongFile&)=delete;
    SongFile& operator=(const SongFile&)=delete;
    ~SongFile() {if(audio) plm_audio_destroy(audio);}
};
std::shared_ptr<SongFile> song_open() {
    plm_audio_t* a=open_song();
    if(!a) return nullptr;
    auto song=std::make_shared<SongFile>();
    song->audio=a;song->pcm.reserve(2*1152);
    return song;
}
int song_read(SongFile& s,int16_t* stereo,int frames) {
    int n=0;
    while(n<frames) {
        if(s.at>=s.pcm.size()) {
            const plm_samples_t* part=plm_audio_decode(s.audio);
            if(!part) break;
            s.pcm=plm_pcm(part,plm_audio_get_samplerate(s.audio));
            s.at=part->time<=0 ? std::min<size_t>(2*mp2_delay,s.pcm.size()) : 0;
            continue;
        }
        const int k=std::min(frames-n,(int)((s.pcm.size()-s.at)/2));
        std::copy_n(s.pcm.data()+s.at,2*(size_t)k,stereo+2*(size_t)n);
        s.at+=2*(size_t)k;n+=k;
    }
    return n;
}
double song_seconds() {
    // Layer II at one bit rate throughout, as the file's first header names it.
    static const int kbit[16]={0,32,48,56,64,80,96,112,128,160,192,224,256,320,384,0};
    std::ifstream f(streamer_file("intro-song.mp2"),std::ios::binary|std::ios::ate);
    const double size=f ? (double)f.tellg() : 0;
    unsigned char h[4]={};
    if(!f || !f.seekg(0) || !f.read((char*)h,4) || h[0]!=0xff || (h[1]&0xfe)!=0xfc || !kbit[h[2]>>4]) return 0;
    return size/(kbit[h[2]>>4]*125.0);
}
void movie_skip_press() {++presses;}
void movie_skip_held(bool held) {
    if(held && !held_last.load()) ++presses;
    held_last.store(held);
}
bool movie_active() {std::lock_guard<std::mutex> l(view_mutex);return shown.on;}
bool movie_card_up() {std::lock_guard<std::mutex> l(view_mutex);return shown.on && shown.card;}
void movie_audio_mix(int16_t* stereo,int frames) {
    std::lock_guard<std::mutex> l(audio_mutex);
    if(!stereo || frames<=0) return;
    if(!sound.on) {if(previewing.load()) std::fill(stereo,stereo+2*frames,(int16_t)0);return;}   // a picture's preview mutes the game
    // The clip's clock is the game's: resynchronize after a dropped burst.
    const int64_t want=(int64_t)((psx_cycle_count-sound.start_cycles)/768u)-frames;
    if(std::llabs(want-sound.pos)>4096) sound.pos=want;
    const int vol_raw=(int16_t)spu_read(0x1F801DB0u);   // the CD input volume the game set
    SpuGlobalState g;spu_get_global_state(&g);
    const int main_l=(g.main_vol_l&0x8000u) ? 0x7fff : (int16_t)(uint16_t)(g.main_vol_l<<1);
    float gain=sound.gain*(float)std::max(0,vol_raw)/32768.f*(float)std::max(0,main_l)/32768.f;
    if(previewing.load()) {std::fill(stereo,stereo+2*frames,(int16_t)0);gain=sound.gain;}   // the game muted under a preview
    const int64_t have=(int64_t)sound.pcm.size()/2;
    for(int i=0;i<frames;++i) {
        const int64_t k=sound.pos+i-sound.base;
        if(k<0 || k>=have) continue;
        for(int c=0;c<2;++c)
            stereo[2*i+c]=(int16_t)std::clamp((int)stereo[2*i+c]+(int)std::lround(sound.pcm[2*k+c]*gain),-32768,32767);
    }
    sound.pos+=frames;sound.mixed+=(uint64_t)frames;
    // Drop what has played.
    const int64_t gone=sound.pos-sound.base-4096;
    if(gone>out_rate) {sound.pcm.erase(sound.pcm.begin(),sound.pcm.begin()+2*std::min<int64_t>(gone,have));sound.base+=std::min<int64_t>(gone,have);}
}
void movie_audio_reset() {std::lock_guard<std::mutex> l(audio_mutex);sound.pos=-1000000;}
// ---- the console's preview ----
namespace {std::string shape_name(float a);}
constexpr uint32_t paused_flag=0x800be568u;
constexpr int picture_request=100;   // preview_request 100 + n: disc_stills[n]
uint64_t stale_closes=0;
std::pair<int,int> shown_size() {std::lock_guard<std::mutex> l(view_mutex);return {shown.w,shown.h};}
// A picture's preview: fades in, held until a key, fades out.
void tick_still_preview() {
    play.t=now_t();
    if(presses.load()!=play.presses0 && play.t>=0.3) begin_end(0.2,true);
    float b=std::min(1.f,(float)(play.t/0.3));
    if(play.fade_from>=0) {
        b=std::min(b,1.f-(float)((play.t-play.fade_from)/play.fade_len));
        if(play.t>=play.fade_from+play.fade_len) play.done=true;
    }
    set_bright(b);
}
void movie_preview_tick() {
    // The game composes a frame: it is not inside a movie or the startup card
    // (those wait on fields in our natives). A clip still held from before a
    // savestate load (a save loaded over the INTRO) is gone with it: its
    // picture would cover the game in black and hold the slot.
    static uint32_t seen_loads=0;
    const uint32_t loads=psx_mod_savestate_loads();
    if(loads!=seen_loads) {
        seen_loads=loads;
        screen_fade_startup_cancel();
        if(!previewing.load() && play.kind!=Kind::None && play.loads!=loads) {
            ++stale_closes;std::fprintf(stderr,"[TTK movies] %s left by a savestate load: closed\n",play.name);
            sound_stop();view_off();close_play();
        }
    }
    if(previewing.load()) {
        if(play.kind==Kind::None || play.loads!=psx_mod_savestate_loads()) {previewing.store(false);sound_stop();view_off();close_play();return;}
        if(play.kind==Kind::Still) tick_still_preview(); else tick_movie();
        if(play.done) {previewing.store(false);sound_stop();view_off();close_play();}
        return;
    }
    if(preview_request.load()<0) return;
    if(SDL_GetTicks()-request_ms.load()>request_wait_ms) {preview_request.store(-1);return;}
    if(play.kind!=Kind::None) return;   // waits for the game's clip to end
    const int id=preview_request.exchange(-1);
    if(!ready()) return;
    if(id>=picture_request) {   // a picture: held until a key ends it
        const int index=id-picture_request;
        if(index>=(int)std::size(disc_stills) || !start_still(index,0)) return;
        previewing.store(true);++previews;
        std::fprintf(stderr,"[TTK movies] preview %s: %s, %dx%d\n",play.name,play.replaced?"replacement":"the disc's",shown_size().first,shown_size().second);
        return;
    }
    if(id<0 || id>7) return;
    if(!start_movie(id,0)) return;
    play.skippable=true;previewing.store(true);++previews;
    std::fprintf(stderr,"[TTK movies] preview %s: %s, %d frames, shape %s\n",play.name,play.replaced?"replacement":"the disc's",play.count,
        shape_name(clip_aspect[id].load()).c_str());
}
bool movie_preview_on() {
    if(previewing.load()) return true;
    if(preview_request.load()<0) return false;
    if(SDL_GetTicks()-request_ms.load()>request_wait_ms) {preview_request.store(-1);return false;}
    return true;
}
namespace {
int clip_by_name(const char* s) {
    for(int i=0;i<8;++i) if(!strcasecmp(s,clip_names[i])) return i;
    return -1;
}
// A shape for the console: 4:3 (0, the PS1's place), 16:9, 8:3, 2.35 ...
std::string shape_name(float a) {
    if(a<=0) return "4:3";
    const struct {float v;const char* n;} named[]={{16.f/9.f,"16:9"},{8.f/3.f,"8:3"},{16.f/10.f,"16:10"},{4.f/3.f,"4:3"},{21.f/9.f,"21:9"}};
    for(auto& n:named) if(std::fabs(a-n.v)<0.002f) return n.n;
    char b[16];std::snprintf(b,sizeof b,"%.2f:1",a);return b;
}
// "W:H", "W:1" or a number; 0 for 4:3 (the PS1's place); -1 if unreadable.
float shape_parse(const char* s) {
    if(!std::strcmp(s,"4:3")) return 0.f;
    double w=0,h=1;char tail=0;
    if(std::sscanf(s,"%lf:%lf%c",&w,&h,&tail)==2 || std::sscanf(s,"%lf%c",&w,&tail)==1) {
        const double a=h>0 ? w/h : 0;
        if(a>=1.0 && a<=3.5) return (float)a;
    }
    return -1.f;
}
int picture_by_name(const char* s) {
    for(int i=0;i<(int)std::size(disc_stills);++i) if(!strcasecmp(s,disc_stills[i].name)) return i;
    return -1;
}
// The startup order first, then the ending, then the held-buttons clip.
constexpr int clip_order[8]={2,1,7,0,3,6,5,4};
const char* clip_note(int id) {
    switch(id) {
    case 2: return "startup";
    case 1: case 7: case 0: return "startup logo";
    case 3: return "ending";
    case 6: return "ending, hardest difficulty";
    case 5: return "ending credits";
    default: return "startup with four buttons held";
    }
}
}
namespace {
// pictures / picture NAME: the startup card and the game over cards.
bool picture_console_command(const char* line,void (*say)(const char*),bool& close) {
    char row[160];
    if(!std::strcmp(line,"pictures") || !std::strcmp(line,"picture")) {
        say("Pictures (picture NAME shows one):");
        for(int i=0;i<(int)std::size(disc_stills);++i) {
            const bool rep=!media_file(disc_stills[i].name,".png").empty();
            std::snprintf(row,sizeof row,"  %-8s %s%s",disc_stills[i].name,i ? "game over (quit to menu or death)" : "startup copyright screen",
                rep?" (your media file)":"");
            say(row);
        }
        return true;
    }
    char name[16]={0};
    if(std::sscanf(line+8,"%15s",name)<1) {say("Usage: picture NAME (pictures lists them)");return true;}
    const int index=picture_by_name(name);
    if(index<0) {std::snprintf(row,sizeof row,"Picture: no picture %.15s (pictures lists them)",name);say(row);return true;}
    const unsigned mode=psx_mod_read_half(game_mode);
    if(!(mode==0 || (mode==1 && psx_mod_read_half(paused_flag)))) {say("Picture: show one at the title or with the game paused (Escape)");return true;}
    if(movie_active() || preview_request.load()>=0) {say("Picture: a movie or picture is already showing");return true;}
    request_ms.store(SDL_GetTicks());
    preview_request.store(picture_request+index);
    std::snprintf(row,sizeof row,"Showing %s (Enter, Escape, Space or a click ends it)",disc_stills[index].name);
    say(row);
    close=true;
    return true;
}
}
bool movie_console_command(const char* line,void (*say)(const char*),bool& close) {
    const bool list=!std::strcmp(line,"movies");
    const bool picture=!std::strcmp(line,"pictures") || !std::strcmp(line,"picture") || !std::strncmp(line,"picture ",8);
    if(!picture && !list && std::strcmp(line,"movie") && std::strncmp(line,"movie ",6)) return false;
    if(movies_original() || !presenter_asked.load()) {say("Movies: the recomp's own player is off (Vanilla, DNTTK_MOVIES=original or the Classic renderer)");return true;}
    if(!authentic()) {say("Movies: unrecognized game code");return true;}
    if(picture) return picture_console_command(line,say,close);
    char row[160];
    if(list || !std::strcmp(line,"movie")) {
        say("Movies (movie NAME plays one; movie NAME 8:3, 2.35, 16:9 or 4:3 sets its shape for this session):");
        for(int id:clip_order) {
            int count=(int)psx_mod_read_word(clip_table+8u*id);
            const bool streamer=id==intro_clip && streamer_mode();
            if(streamer) count=std::min(count,streamer_frames);
            const bool rep=!media_file(clip_names[id],".mpg").empty();
            std::snprintf(row,sizeof row,"  %-8s %5.1f s  %-7s %s%s",clip_names[id],count/15.0,shape_name(clip_aspect[id].load()).c_str(),
                clip_note(id),rep?" (your media file)":streamer?" (streamer mode)":"");
            say(row);
        }
        return true;
    }
    char name[16]={0},shape[8]={0};
    if(std::sscanf(line+6,"%15s %7s",name,shape)<1) {say("Usage: movie NAME [shape: 8:3, 2.35, 16:9, 4:3] (movies lists them)");return true;}
    const int id=clip_by_name(name);
    if(id<0) {std::snprintf(row,sizeof row,"Movie: no clip %.15s (movies lists them)",name);say(row);return true;}
    if(shape[0]) {
        const float a=shape_parse(shape);
        if(a<0) {say("Movie: a shape like 8:3, 2.35, 2.39:1, 16:9 or 4:3 (1.0 to 3.5 wide)");return true;}
        clip_aspect[id].store(a);
    }
    const unsigned mode=psx_mod_read_half(game_mode);
    if(!(mode==0 || (mode==1 && psx_mod_read_half(paused_flag)))) {say("Movie: play one at the title or with the game paused (Escape)");return true;}
    if(movie_active() || preview_request.load()>=0) {say("Movie: a movie or picture is already showing");return true;}
    request_ms.store(SDL_GetTicks());
    preview_request.store(id);
    std::snprintf(row,sizeof row,"Playing %s at %s (Enter, Escape, Space or a click ends it)",clip_names[id],shape_name(clip_aspect[id].load()).c_str());
    say(row);
    close=true;
    return true;
}
std::string movie_json() {
    char b[768];
    bool on;int w,h;float br,asp;bool card;
    {std::lock_guard<std::mutex> l(view_mutex);on=shown.on;w=shown.w;h=shown.h;br=shown.bright;asp=shown.aspect;card=shown.card;}
    std::snprintf(b,sizeof b,"{\"on\":%d,\"kind\":\"%s\",\"name\":\"%s\",\"t\":%.3f,\"frame\":%u,\"w\":%d,\"h\":%d,\"bright\":%.2f,\"aspect\":%.3f,\"card\":%d,\"preview\":%d,\"previews\":%llu,\"stale_closes\":%llu,"
        "\"replaced\":%d,\"plays\":%llu,\"stills\":%llu,\"cards\":%llu,\"last_card\":\"%s\",\"skips\":%llu,\"completes\":%llu,"
        "\"resumes\":%llu,\"declines\":%llu,\"decoded\":%llu,\"errors\":%llu,\"replacements\":%llu,\"presses\":%u,\"asks\":%llu,\"draws\":%llu,\"mixed\":%llu,\"ready\":%d,"
        "\"streamer\":%d,\"song\":%d,\"streamer_plays\":%llu,\"streamer_skips\":%llu}",
        on,play.kind==Kind::Movie?"movie":play.kind==Kind::Still?"still":card?"card":"none",play.name,play.t,play.shown_number,w,h,br,asp,card,(int)previewing.load(),(unsigned long long)previews,(unsigned long long)stale_closes,
        play.replaced,(unsigned long long)plays,(unsigned long long)stills,(unsigned long long)cards,last_card.c_str(),
        (unsigned long long)skips,(unsigned long long)completes,(unsigned long long)resumes,(unsigned long long)declines,
        (unsigned long long)decoded,(unsigned long long)decode_errors,(unsigned long long)replacements,presses.load(),
        (unsigned long long)view_asks,(unsigned long long)view_draws,(unsigned long long)sound.mixed,
        !movies_original() && presenter_asked.load(),
        (int)play.streamer,(int)(play.song_time>0),(unsigned long long)streamer_plays,(unsigned long long)streamer_skips);
    return b;
}
void movie_player_activate() {
    if(movies_original()) {
        // The movie entry stays ours for streamer mode's INTRO alone (D76); it declines everything else.
        dirty_ram_register_native_function(play_entry,play_native);
        std::fprintf(stderr,"[TTK movies] DNTTK_MOVIES=original: the game's own player\n");return;
    }
    bool ok=dirty_ram_register_native_function(play_entry,play_native);
    ok=dirty_ram_register_native_function(still_entry,still_native) && ok;
    ok=dirty_ram_register_native_function(bs_entry,bs_native) && ok;
    if(!ok) {
        for(uint32_t a:{play_entry,still_entry,bs_entry}) dirty_ram_register_native_function(a,nullptr);
        std::fprintf(stderr,"[TTK movies] native entries refused: the game's own player\n");
        return;
    }
    input_set_skip_handlers(movie_skip_press,movie_skip_held);
    std::fprintf(stderr,"[TTK movies] the recomp's own movies and cards (media folder %s)\n",media_dir().c_str());
}
}  // namespace ttk::media

// The presenter's layer (render thread).
extern "C" int ttk_movie_view(TtkMovieView* v) {
    using namespace ttk::media;
    presenter_asked.store(true);
    std::lock_guard<std::mutex> l(view_mutex);
    ++view_asks;
    if(shown.on && shown.card && psx_mod_read_half(game_mode)!=3) {shown.on=false;shown.card=false;}   // the game over screen has gone
    if(!shown.on) return 0;
    if(shown.card) shown.bright=std::min(1.f,(float)(SDL_GetTicks()-shown.card_ms)/250.f);   // the card fades in
    v->cover=1;
    std::memcpy(&v->x0,shown.rect,sizeof shown.rect);
    v->aspect=shown.aspect;
    v->top=previewing.load() ? 1 : 0;
    if(shown.px.empty() || shown.w<=0) {v->px=nullptr;++view_draws;return 1;}
    if(shown.bright>=0.999f) {v->px=shown.px.data();v->gen=shown.gen*2u;}
    else {
        if(faded_src!=shown.gen || faded_bright!=shown.bright) {
            faded.resize(shown.px.size());
            const uint32_t m=(uint32_t)std::lround(shown.bright*256.f);
            for(size_t i=0;i<faded.size();++i) {
                const uint32_t p=shown.px[i];
                faded[i]=0xff000000u|((((p>>16)&0xff)*m>>8)<<16)|((((p>>8)&0xff)*m>>8)<<8)|((p&0xff)*m>>8);
            }
            faded_src=shown.gen;faded_bright=shown.bright;++faded_gen;
        }
        v->px=faded.data();v->gen=faded_gen*2u+1u;
    }
    v->w=shown.w;v->h=shown.h;
    ++view_draws;
    return 1;
}
extern "C" const char* ttk_media_json() {
    static std::string s;
    s=ttk::media::movie_json();
    return s.c_str();
}
