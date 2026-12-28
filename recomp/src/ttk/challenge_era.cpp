// D18E: the challenge stages' music and Duke's costume, each stage's era (Modernized).
//
// How a level picks its music (owned executable): the level start
// 0x800257c8 reads the level index 0x800be570 through a 30-entry jump table
// (0x800134e0) and either selects a track with 0x8003be7c (no sound: it only
// writes the track 0x800c26b4, its start 0x800d7194, the saved position
// 0x800d7184, the end 0x800d7180 and the XA channel 0x800d718c from the
// five-record table 0x800c26b8), or, for the multiplayer levels 15-20, plays
// a random one at once with 0x8003bee0. The campaign selects its era's track
// (0 Los Angeles, 1 Old West, 2 medieval, 3 Rome) and its music starts when
// the level's opening voice line ends: the CD player resumes the saved
// position after speech. The challenge stages 21-26 all select track 0 and
// have no opening line, so they stay silent until Duke first speaks (then
// the Los Angeles track plays). E3C1 (25) is the exception: it opens with a
// line, so its music starts at once.
//
// Modernized: while a stage is in play and its music has never started (the
// drive idle, the saved position still the track's start), the stage's era
// track is selected (the writes of 0x8003be7c) and the CD player is marked as
// playing it with no position confirmed (state 2, 0x800c26fc clear). The
// game's own per-frame update 0x8003b9d0 (main loop 0x8001b6cc) then asks the
// drive where it is (GetlocP) and, finding the head outside the track (on the
// level data), restarts the track with 0x8003bee0, exactly as it does when a
// track runs past its end. So the music starts in the game's normal flow: no
// CD call is made from a hook (a host-dispatched 0x8003bee0 can wait on
// VSync forever). If a voice line plays first, only the selection is made and
// the resume after the line plays the era track. The mapping is the user's
// (2026-12-14). Vanilla, two players, a replayed composition or changed code:
// nothing changes. DNTTK_CHALLENGE_MUSIC=0 (developer) keeps the original.
//
// The costume. Every stage group (DB21-DB26) loads the modern Duke as
// hierarchy 1; the eras' campaign groups dress him for the era. Modernized,
// Polymorph: E1C2 (22) wears the cowboy (group 1), E2C1 and E2C2 (23, 24) the
// knight (group 6), E3C2 (26) the Roman (group 10). build-local/
// ttk-costume.pack (build_ttk_costume.py, from the owned disc) holds each
// era Duke's 19 meshes, faces rewritten onto their texels and palettes in the
// second texture bank (the stage's own VRAM has no room for them). The meshes
// are copied into mod memory for the level (and again after a loaded state,
// which restores mod memory), each keeping the id of the stage mesh it stands
// for, and every joint record of Duke's hierarchies (the pristine one, table
// [0x800ddb14]+4, and the player's, player+0x40) whose mesh is the stage's
// own for that ROT joint takes the era's copy; a joint the game points
// elsewhere (the held weapon, part 21) is left alone. near_clip.cpp draws
// the copies host side from the bank (never the native routine), lit as Duke
// is; first person shows the era's arms. Classic, Vanilla or
// DNTTK_CHALLENGE_COSTUME=0 (developer): the stage's Duke (records already
// dressed are given back their meshes). This also clears E3C2's arm marking:
// group 26's VRAM has 64 other words inside the modern Duke's arm texels
// (x 832-847, y 160-223). DNTTK_COSTUME_TRACE logs the swaps.
#include "psx_replay_local.h"
#include "cpu_state.h"
#include "base_path.h"
#include "ttk_register.h"
#include "mod_plugins.h"
#include "pc_input.h"
#include "code_identity.h"
#include "challenge_era.h"
#include "mod_memory.h"
#include "live_env.h"
#if defined(PSX_SDL3)
#include <SDL3/SDL.h>
#else
#include <SDL.h>
#endif
#include <fstream>
#include <mutex>
#include <string>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" PSX_RL uint8_t *g_psx_ram;
extern "C" PSX_RL int g_psx_call_bail, g_precise_mode, g_ls_mode;

namespace {
struct Guard {uint32_t address,size;const char* digest;};
const Guard guards[]={
    {0x8003be7cu,0x64u,"a21f74f6a223b32672ed68e1efaeaacc136b3fed5a72198f1a43b466762e48e1"},   // select track
    {0x8003bee0u,0x120u,"395f6b4251a48a344a4848cd6ebf62c45443d6f2e1b47d79292d828e39b3442c"},  // play track
    {0x80025848u,0x84u,"752416af7b5e59dab135fd2c88974c88ab5914e934ce3ac72be8143e0672563a"},   // the level's music choice
    {0x800134e0u,0x78u,"375dfe3a29a4f7ffe7761985b31bd8cd629e159c2e3bad80116805251968e82f"},   // its jump table
    {0x800c26b8u,0x3cu,"df04652e4840395573797ca9ddb4c4eba5b3475e12b52a1d62af0af82355686d"},   // the five track records
    {0x8003b9d0u,0x480u,"d0dbc333202e95a827bdbef48cf436ec4d82d0842c9b308886dbecd9bf1b57bb"},  // the per-frame update
};
PSX_RL_OBJ std::array<std::vector<uint32_t>,6> expected;
PSX_RL_COPY(expected)

constexpr uint32_t mode=0x800bcbb0u,phase=0x800ce1b0u,level_index=0x800be570u,players=0x800c27bcu;
constexpr uint32_t end_code=0x800be55eu,menu=0x800be56au,paused_a=0x800be568u,paused_b=0x800d2540u;
constexpr uint8_t playing=1;
constexpr uint32_t drive_state=0x800c26a8u,track=0x800c26b4u,records=0x800c26b8u,disc_base=0x800d7178u;
constexpr uint32_t music_start=0x800d7194u,music_saved=0x800d7184u,music_end=0x800d7180u,music_channel=0x800d718cu;
constexpr uint32_t confirmed=0x800c26fcu,voice_pause=0x800c26aeu;   // the update's speech hold
// Stages 21-26 (E1C1 E1C2 E2C1 E2C2 E3C1 E3C2): Los Angeles, Old West,
// medieval, medieval, Los Angeles, Rome.
constexpr int era_track[6]={0,1,2,2,0,3};

bool off() {static const bool v=[]{const char* e=std::getenv("DNTTK_CHALLENGE_MUSIC");return e && !std::strcmp(e,"0");}();return v;}
bool trace() {static const bool v=std::getenv("DNTTK_MUSIC_TRACE")!=nullptr;return v;}

// 0x8003be7c's writes, for a selection made while a voice line plays.
void select_track(int t) {
    const uint32_t rec=records+12u*uint32_t(t),base=psx_mod_read_word(disc_base);
    psx_mod_write_half(track,uint16_t(t));
    const uint32_t start=psx_mod_read_word(rec+4)+base;
    psx_mod_write_word(music_start,start);
    psx_mod_write_word(music_saved,start);
    psx_mod_write_word(music_end,psx_mod_read_word(rec+8)+base);
    psx_mod_write_word(music_channel,psx_mod_read_word(rec));
}

PSX_RL unsigned started=0,selected=0;
PSX_RL_COPY(started) PSX_RL_COPY(selected)

// The costume (see the header comment): the era Duke's meshes, from
// build-local/ttk-costume.pack (build_ttk_costume.py, from the owned disc).
struct Era {uint32_t group;std::vector<std::pair<uint32_t,std::vector<uint8_t>>> meshes;};   // ROT joint id, mesh
struct Rect {uint16_t x,y,w,h;std::vector<uint16_t> words;};
struct CostumePack {bool ok=false;std::vector<Era> eras;std::vector<Rect> rects;} costume;
std::once_flag costume_once;
uint32_t rd32(const std::vector<uint8_t>& b,size_t o) {return b[o]|b[o+1]<<8|b[o+2]<<16|uint32_t(b[o+3])<<24;}
uint32_t record_size(uint32_t type) {return type==0x24 || type==0x2c ? 16 : type==0x20 || type==0x28 ? 8 : 0;}
bool mesh_valid(const std::vector<uint8_t>& m) {
    if(m.size()<0x18) return false;
    const uint32_t n=(uint32_t)m.size();
    for(uint32_t at=rd32(m,0x14);;) {
        if(at+4>n) return false;
        const uint32_t header=rd32(m,at),type=header&0xffff,k=header>>16;at+=4;
        if(type==0xff) return rd32(m,0x10)<n && rd32(m,8)<n;
        const uint32_t size=record_size(type);
        if(!size || !k || at+k*size>n) return false;
        at+=k*size;
    }
}
void load_costume() {
    std::string path;
    if(const char* p=std::getenv("DNTTK_COSTUME_PACK")) path=p;
    else if(auto base=ttk_base_path()) {
        path=std::string(base)+"ttk-costume.pack";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    } else return;
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()<16 || file.tellg()>4*1024*1024) return;
    std::vector<uint8_t> b(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(b.data()),b.size())) return;
    if(std::memcmp(b.data(),"TTKCOS1\0",8) || rd32(b,8)!=1 || rd32(b,12)!=3) return;
    size_t o=16;
    for(int e=0;e<3;++e) {
        if(o+8>b.size()) return;
        Era era{rd32(b,o),{}};const uint32_t n=rd32(b,o+4);o+=8;
        if(n!=19) return;
        for(uint32_t i=0;i<n;++i) {
            if(o+8>b.size()) return;
            const uint32_t rot=rd32(b,o),size=rd32(b,o+4);o+=8;
            if(rot>=32 || size>0x4000 || o+size>b.size()) return;
            std::vector<uint8_t> m(b.begin()+o,b.begin()+o+size);o+=size;
            if(!mesh_valid(m)) return;
            era.meshes.push_back({rot,std::move(m)});
        }
        costume.eras.push_back(std::move(era));
    }
    if(o+4>b.size()) return;
    const uint32_t rects=rd32(b,o);o+=4;
    for(uint32_t i=0;i<rects;++i) {
        if(o+8>b.size()) return;
        Rect r{uint16_t(b[o]|b[o+1]<<8),uint16_t(b[o+2]|b[o+3]<<8),uint16_t(b[o+4]|b[o+5]<<8),uint16_t(b[o+6]|b[o+7]<<8),{}};o+=8;
        // Only the bank's free areas (see the header).
        const bool texels=r.x+r.w<=192 && r.y>=256 && r.y+r.h<=512,palettes=r.x>=256 && r.x+r.w<=448 && r.y>=160 && r.y+r.h<=256;
        if(!r.w || !r.h || (!texels && !palettes) || o+size_t(r.w)*r.h*2>b.size()) return;
        r.words.resize(size_t(r.w)*r.h);
        for(auto& w:r.words) {w=uint16_t(b[o]|b[o+1]<<8);o+=2;}
        costume.rects.push_back(std::move(r));
    }
    costume.ok=true;
}
bool costume_ok() {std::call_once(costume_once,load_costume);return costume.ok;}
bool costume_off() {static const bool v=[]{const char* e=std::getenv("DNTTK_CHALLENGE_COSTUME");return e && !std::strcmp(e,"0");}();return v;}
// Stages 22 (cowboy, group 1), 23 and 24 (medieval, group 6), 26 (Roman, group 10).
int costume_era(uint32_t level) {
    const uint32_t group=level==22?1:level==23 || level==24?6:level==26?10:0;
    for(size_t e=0;e<costume.eras.size();++e) if(group && costume.eras[e].group==group) return int(e);
    return -1;
}
constexpr uint32_t player=0x800d7198u,hierarchies=0x800ddb14u;
PSX_RL uint32_t era_at[3][19];          // each era's mesh copies
PSX_RL_COPY(era_at)
PSX_RL uint32_t stage_mesh[32];         // the stage's own Duke mesh per ROT joint (0: unknown)
PSX_RL_COPY(stage_mesh)
PSX_RL uint32_t written_level=~0u,written_loads=~0u; PSX_RL_COPY(written_level) PSX_RL_COPY(written_loads)
PSX_RL int written_era=-1;
PSX_RL_COPY(written_era)
PSX_RL unsigned swaps=0;
PSX_RL_COPY(swaps)
PSX_RL uint32_t worn_level=~0u,worn_group=0;   // read by the automap
PSX_RL_COPY(worn_level) PSX_RL_COPY(worn_group)
bool ram_mesh(uint32_t a) {return a>=0x80010000u && a<=0x801fff00u && !(a&3);}
bool desc_ok(uint32_t d) {return d>=0x80010000u && d<=0x801fff00u-0x44-0x28*19 && !(d&3) && psx_mod_read_byte(d)==19;}
// A Duke hierarchy's joints: each record's mesh, the stage's or the era's.
unsigned point(uint32_t desc,int era,bool dress) {
    unsigned changed=0;
    for(unsigned r=0;r<19;++r) {
        const uint32_t rec=desc+0x44+0x28*r,rot=psx_mod_read_byte(rec+1),mesh=psx_mod_read_word(rec+0x24);
        if(rot>=32) continue;
        unsigned k=0;while(k<19 && costume.eras[era].meshes[k].first!=rot) ++k;
        if(k==19) continue;
        if(dress && stage_mesh[rot] && mesh==stage_mesh[rot]) {psx_mod_write_word(rec+0x24,era_at[era][k]);++changed;}
        else if(!dress && stage_mesh[rot] && ttk::costume_owns(mesh)) {psx_mod_write_word(rec+0x24,stage_mesh[rot]);++changed;}
    }
    return changed;
}
void costume_tick() {
    if(psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail || !costume_ok()) return;
    const uint32_t lv=psx_mod_read_word(level_index),table=psx_mod_read_word(hierarchies);
    const uint32_t pristine=table>=0x80010000u && table<=0x801fff00u && !(table&3)?psx_mod_read_word(table+4):0u;
    const uint32_t live=psx_mod_read_word(player+0x40);
    if(!desc_ok(pristine)) return;
    const int era=costume_era(lv);
    const bool dress=era>=0 && !costume_off() && ttk::input_modernized() && !ttk_world_classic();
    if(!ttk::costume_copy) {
        if(!dress) return;
        uint32_t bytes=0;
        for(int e=0;e<3;++e) for(int k=0;k<19;++k) {era_at[e][k]=bytes;bytes+=(uint32_t(costume.eras[e].meshes[k].second.size())+15)&~15u;}
        ttk::costume_copy=psx_mod_alloc_guest_memory(bytes,16);
        if(!ttk::costume_copy) return;
        ttk::costume_copy_end=ttk::costume_copy+bytes;
        for(auto& e:era_at) for(auto& m:e) m+=ttk::costume_copy;
    }
    const uint32_t loads=psx_mod_savestate_loads();
    if(lv!=written_level || loads!=written_loads) {
        // A new level (or a loaded state): the stage's own meshes, from the
        // pristine hierarchy unless it is already dressed.
        std::fill(std::begin(stage_mesh),std::end(stage_mesh),0u);
        for(unsigned r=0;r<19;++r) {
            const uint32_t rec=pristine+0x44+0x28*r,rot=psx_mod_read_byte(rec+1),mesh=psx_mod_read_word(rec+0x24);
            if(rot>=32) continue;
            if(ram_mesh(mesh)) stage_mesh[rot]=mesh;
            else if(ttk::costume_owns(mesh)) {   // a state saved dressed: the copy's id names the stage's mesh
                const uint32_t models=psx_mod_read_word(0x800ddb18u),id=psx_mod_read_half(mesh);
                const uint32_t own=id<2048 && models>=0x80010000u && models<=0x801fff00u-0x2000 ? psx_mod_read_word(models+4*id) : 0u;
                if(ram_mesh(own)) stage_mesh[rot]=own;
            }
        }
        written_level=lv;written_loads=loads;written_era=-1;
    }
    if(dress && written_era!=era) {
        // Rewritten for every level and loaded state: a savestate restores mod
        // memory to its own image. Each copy keeps the id of the stage's mesh
        // it stands for (the loader's +0); +0xc cleared, offsets relocated.
        for(int k=0;k<19;++k) {
            const auto& [rot,m]=costume.eras[era].meshes[k];const uint32_t at=era_at[era][k];
            for(size_t o=0;o+4<=m.size();o+=4) psx_mod_write_word(at+uint32_t(o),rd32(m,o));
            for(size_t o=m.size()&~size_t(3);o<m.size();++o) psx_mod_write_byte(at+uint32_t(o),m[o]);
            psx_mod_write_half(at,stage_mesh[rot]?psx_mod_read_half(stage_mesh[rot]):0);
            psx_mod_write_word(at+0xc,0);
            for(uint32_t f:{0x8u,0x10u,0x14u}) psx_mod_write_word(at+f,at+rd32(m,f));
        }
        written_era=era;
    }
    const int on=dress?era:written_era;
    if(on<0) return;
    unsigned changed=point(pristine,on,dress);
    if(live!=pristine && desc_ok(live)) changed+=point(live,on,dress);
    static const bool costume_trace=std::getenv("DNTTK_COSTUME_TRACE")!=nullptr;
    if(changed && costume_trace) std::fprintf(stderr,"[TTK costume] D18E level %u: %u joints %s (era group %u)\n",lv,changed,dress?"dressed":"restored",costume.eras[on].group);
    swaps+=changed;
    worn_level=lv;worn_group=dress?costume.eras[on].group:0;
}

void composition(CPUState*,uint32_t) {
    costume_tick();
    if(off() || !ttk::input_modernized() || psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail) return;
    const uint32_t lv=psx_mod_read_word(level_index);
    if(lv<21 || lv>26 || psx_mod_read_half(mode)!=1 || psx_mod_read_half(phase)!=2 || psx_mod_read_word(players)!=1) return;
    if(psx_mod_read_byte(end_code)!=playing || psx_mod_read_half(menu) || psx_mod_read_half(paused_a) || psx_mod_read_half(paused_b)) return;
    // Never started since the level selected its track: still at the start.
    if(psx_mod_read_word(music_saved)!=psx_mod_read_word(music_start)) return;
    if(!ttk::code_identity(guards,expected,psx_mod_read_word,g_psx_ram)) return;
    const int want=era_track[lv-21];
    const int state=int16_t(psx_mod_read_half(drive_state));
    if(state==0 && !psx_mod_read_half(voice_pause)) {
        select_track(want);
        psx_mod_write_half(confirmed,0);
        psx_mod_write_half(drive_state,2);
        ++started;
        if(trace()) std::fprintf(stderr,"[TTK music] D18E stage %u: track %d handed to the update (%u)\n",lv,want,started);
    } else if((state==5 || state==6 || state==7) && int16_t(psx_mod_read_half(track))!=want) {
        select_track(want);
        ++selected;
        if(trace()) std::fprintf(stderr,"[TTK music] D18E stage %u selects track %d under speech (%u)\n",lv,want,selected);
    }
}
}

namespace ttk {
uint32_t costume_copy=0,costume_copy_end=0;
// D22K1: a state saved dressed holds 37 or more pointers into the saving
// session's copy. This session's copy may lie elsewhere (its blocks were
// allocated in another order), or not exist yet: the joints then named
// another block, and the game's draw routine ran wild over it (DISPATCH FATAL),
// or drew the era's meshes with the stage's textures. Every such joint takes
// the stage's own mesh back, which the saved copy's id names; then Duke is
// dressed again from this session's copy.
void costume_after_load() {
    const uint32_t table=psx_mod_read_word(hierarchies),models=psx_mod_read_word(0x800ddb18u);
    if(!ram_mesh(table) || !ram_mesh(models) || models>0x801fff00u-0x2000) return;
    const uint32_t pristine=psx_mod_read_word(table+4),live=psx_mod_read_word(player+0x40);
    unsigned back=0;
    for(uint32_t desc:{pristine,live==pristine?0u:live}) {
        if(!desc_ok(desc)) continue;
        for(unsigned r=0;r<19;++r) {
            const uint32_t at=desc+0x44+0x28*r+0x24,mesh=psx_mod_read_word(at);
            uint8_t id[2];
            if(ram_mesh(mesh) || !psx_mod_memory_saved_guest_bytes(mesh,id,2)) continue;
            const uint32_t n=id[0]|id[1]<<8,own=n<2048?psx_mod_read_word(models+4*n):0u;
            if(ram_mesh(own)) {psx_mod_write_word(at,own);++back;}
        }
    }
    if(!back) return;
    std::fprintf(stderr,"[TTK costume] %u joints of the loaded state given back the stage's meshes (D22K1)\n",back);
    costume_tick();
}
uint32_t costume_worn() {return worn_level==psx_mod_read_word(level_index)?worn_group:0;}
void costume_paint_bank(uint16_t* bank) {
    if(!costume_ok() || costume_off()) return;
    for(const Rect& r:costume.rects) for(uint32_t j=0;j<r.h;++j)
        std::memcpy(&bank[size_t(r.y+j)*1024+r.x],&r.words[size_t(j)*r.w],size_t(r.w)*2);
}
}

TTK_REGISTER(register_ttk_challenge_era, TTK_RANK_CHALLENGE_ERA) {
    psx_mod_register_function_entry_plugin("ttk.challenge.era",0x80026164u,composition);
}
