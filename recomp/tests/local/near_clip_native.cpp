#include "psx_replay_local.h"
#include "limb_presentation.h"
#include "bio_mask_mesh.h"
#include <cstdlib>
#include <string_view>
static unsigned precision_timeline_invalidations;
extern "C" void pgxp_invalidate_all(void) {++precision_timeline_invalidations;}
namespace ttk {uint32_t costume_copy=0,costume_copy_end=0;}   // D18E challenge eras (challenge_era.cpp)
extern "C" {int g_pgxp_mesh_active=0;}
// D11B near-clip math: GTE-exact projection, safety classification and DPCS.
#include "near_clip.h"
#include "security_monitor.h"
extern "C" int pgxp_mesh_geometry(void) {const char* s=std::getenv("DNTTK_GEOMETRY_PRECISION");return s && std::string_view(s)=="corrected";}
extern "C" int pgxp_mesh_textures(void) {const char* s=std::getenv("DNTTK_TEXTURE_PRECISION");return s && std::string_view(s)=="corrected";}
extern "C" void pgxp_mesh_register_boundary(void) {}
#include <cstdint>
#include <set>
// D17N fixture: addresses whose packet words carry an exact projection.
static std::set<uint32_t> precise_words;
extern "C" int pgxp_mesh_vertex(uint32_t addr,uint32_t,int32_t* x,int32_t* y,uint16_t* z) {
    *x=*y=0;*z=1;return precise_words.count(addr)!=0;
}
#include "sky_render.h"
#include "cpu_state.h"
#include "mod_plugins.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>
static uint8_t ram[0x200000];
static PSXModFunctionEntryCallback near_hook;
static bool live_eye=false,modern=true,live_third=false,live_orbit=false,duke=false,interaction=false,test_viewmodel=false;
static ttk::LimbOwner test_owner=ttk::LimbOwner::DisplayHand;
static int test_part=0x0f;
static double body_coverage=1;
static float observed_coverage=1;
static unsigned host_vertices;
struct HostCorner {uint32_t word;int32_t x,y;float z,u,v,depth;};
static std::vector<HostCorner> host_corners;
extern "C" {PSX_RL uint8_t* g_psx_ram=ram;PSX_RL uint32_t g_dirty_ram_code_gen=1;}
extern "C" uint32_t psx_mod_alloc_guest_memory(uint32_t size,uint32_t){static uint32_t next=0x801d0000;const auto result=next;next+=size;assert(next<=0x80200000);return result;}
// D17R1 host packet arena (GPU DMA aperture).
static uint32_t dma_next=0x80f00000,dma_allocations;
extern "C" uint32_t psx_mod_alloc_gpu_dma_memory(uint32_t n,uint32_t align){dma_next=(dma_next+align-1)&~(align-1);const auto p=dma_next;dma_next+=n;assert(dma_next<=0x81000000);++dma_allocations;return p;}
// D17AX: no second aperture here (the region keeps its D17AR2 size).
extern "C" uint32_t psx_mod_alloc_gpu_dma_extra_memory(uint32_t,uint32_t){return 0;}
static int32_t test_margin=85;
extern "C" int32_t psx_mod_widescreen_x_margin(void){return test_margin;}
// GPU DMA aperture (0x80f00000, mod_memory.h), apart from main RAM as in the runtime.
static uint8_t aperture[0x100000];
static uint8_t& byte_at(uint32_t a){return (a&0xffffff)>=0xf00000?aperture[a&0xfffff]:ram[a&0x1fffff];}
extern "C" uint8_t psx_mod_read_byte(uint32_t a){return byte_at(a);}
extern "C" uint16_t psx_mod_read_half(uint32_t a){return psx_mod_read_byte(a)|(psx_mod_read_byte(a+1)<<8);}
extern "C" uint32_t psx_mod_read_word(uint32_t a){return psx_mod_read_half(a)|(uint32_t(psx_mod_read_half(a+2))<<16);}
extern "C" void psx_mod_write_byte(uint32_t a,uint8_t v){byte_at(a)=v;}
extern "C" void psx_mod_write_word(uint32_t a,uint32_t v){for(int i=0;i<4;++i)byte_at(a+i)=v>>(8*i);}
extern "C" void psx_mod_write_half(uint32_t a,uint16_t v){for(int i=0;i<2;++i)byte_at(a+i)=v>>(8*i);}
extern "C" int psx_mod_register_function_entry_plugin(const char*,uint32_t,PSXModFunctionEntryCallback cb){near_hook=cb;return 1;}
extern "C" int psx_mod_gpu_host_vertex(uint32_t,uint32_t,int32_t,int32_t,float,float,float){return 1;}
extern "C" int psx_mod_gpu_host_vertex_depth(uint32_t,uint32_t w,int32_t x,int32_t y,float z,float u,float v,float d){++host_vertices;host_corners.push_back({w,x,y,z,u,v,d});return 1;}
extern "C" int psx_mod_gpu_host_vertex_coverage(uint32_t a,uint32_t w,int32_t x,int32_t y,float z,float u,float v,float d,float coverage){observed_coverage=coverage;return psx_mod_gpu_host_vertex_depth(a,w,x,y,z,u,v,d);}
int observed_test_only=0;
int observed_depth_only=0;
extern "C" int psx_mod_gpu_host_vertex_depth_only(uint32_t a,uint32_t w,int32_t x,int32_t y,float z,float u,float v,float d,float coverage){++observed_depth_only;return psx_mod_gpu_host_vertex_coverage(a,w,x,y,z,u,v,d,coverage);}
extern "C" int psx_mod_gpu_host_vertex_test_only(uint32_t a,uint32_t w,int32_t x,int32_t y,float z,float u,float v,float d,float coverage){++observed_test_only;return psx_mod_gpu_host_vertex_coverage(a,w,x,y,z,u,v,d,coverage);}
static int observed_foreign=0;
extern "C" int psx_mod_gpu_host_vertex_foreign(uint32_t a,uint32_t w,int32_t x,int32_t y,float z,float u,float v,float d,float coverage){++observed_foreign;return psx_mod_gpu_host_vertex_coverage(a,w,x,y,z,u,v,d,coverage);}
// D08A44: the explicit mode call (night-vision creatures).
static bool test_glow=false;
static int observed_remap=0,observed_mode_other=0;
// D08A46: key card faces carry PSX_MOD_HOST_CLUT_BANK (16) and the bank
// palette in their packet (the corner after the vertex word holds CLUT/UV).
static int observed_clut_bank=0;
static std::set<uint32_t> observed_bank_cluts;
extern "C" int psx_mod_gpu_host_vertex_mode(uint32_t a,uint32_t w,int32_t x,int32_t y,float z,float u,float v,float d,float coverage,uint32_t mode){
    if(mode&8u) ++observed_remap;
    if(mode&16u) {++observed_clut_bank;observed_bank_cluts.insert(psx_mod_read_word(a+4)>>16);}
    if(mode&~24u) ++observed_mode_other;
    return psx_mod_gpu_host_vertex_coverage(a,w,x,y,z,u,v,d,coverage);
}
namespace ttk {bool night_vision_glow_object(){return test_glow;}}
namespace ttk {bool wheel_list_owns(uint32_t){return false;}}   // D66A (hidden_level_look.cpp)
namespace ttk {bool street_lamp_list_owns(uint32_t){return false;}}   // D17CG (hidden_level_look.cpp)
static bool test_keycard=false;
namespace ttk {
struct KeycardRecolour {uint16_t clut=0,page=0,bank_clut=0;uint8_t rect[4]={0,0,0,0};};
bool keycard_frame(bool,KeycardRecolour& out) {
    out={};if(!test_keycard) return false;
    out.clut=0x1234;out.page=0;out.rect[2]=255;out.rect[3]=255;out.bank_clut=0x7810;return true;
}
}
static bool test_jewel=false,test_holder=false;
namespace ttk {
struct JewelRecolour {uint16_t clut[4]={0,0,0,0},bank_clut[3][4]={};int8_t colour=-1;bool holder=false;int8_t vertex_colour[256];};
bool jewel_frame(uint32_t,bool,JewelRecolour& out) {
    out={};if(!test_jewel && !test_holder) return false;
    const uint16_t c[4]={0x1234,0x4321,0x1111,0x2222};
    for(int k=0;k<4;++k) {out.clut[k]=c[k];for(int col=0;col<3;++col) out.bank_clut[col][k]=(uint16_t)(0x7850+16*col+k);}
    if(test_jewel) {out.colour=0;return true;}
    // Holder: vertices 0-2 a blue socket, 3-5 a red one.
    out.holder=true;for(int v=0;v<256;++v) out.vertex_colour[v]=v<3?0:v<6?2:-1;
    return true;
}
}

extern "C" int psx_mod_replay_active(void){return 0;}
static uint32_t test_loads=0;
extern "C" uint32_t psx_mod_savestate_loads(void){return test_loads;}
namespace ttk {bool frame_trace_on(){return false;} void frame_trace_account(uint32_t,long){}}
// Runtime words API with PSX_RW_LEAN off (memory.c): writes go word by word,
// reads report "no fast path" so callers read each word themselves.
extern "C" {PSX_RL int g_psx_rw_lean_suspend=0;}
extern "C" int psx_mod_write_words(uint32_t a,const uint32_t* w,uint32_t n){for(uint32_t i=0;i<n;++i)psx_mod_write_word(a+4*i,w[i]);return 0;}
extern "C" int psx_mod_read_words(uint32_t,uint32_t*,uint32_t){return 0;}
namespace ttk {bool live_frame_redraw_only(){return false;}}
static bool lower_body=false;
static bool shown_room=false;
namespace ttk {bool host_visibility_room_shown(uint32_t){return shown_room;}}
// D41A dynamic lighting: world positions of lit corners (recorded for checks).
static uint64_t world_vertices=0;
extern "C" int psx_mod_gpu_host_vertex_world(uint32_t,uint32_t,float,float,float){++world_vertices;return 1;}
extern "C" int psx_mod_gpu_host_vertex_world_normal(uint32_t,uint32_t,float,float,float,float,float,float){++world_vertices;return 1;}
extern "C" int psx_mod_gpu_host_vertex_world_surface(uint32_t,uint32_t,float,float,float,uint32_t){++world_vertices;return 1;}   // D41M
extern "C" int psx_mod_gpu_host_vertex_world_normal_surface(uint32_t,uint32_t,float,float,float,float,float,float,uint32_t){return 1;}   // D41P
// The cowboy hat mesh test (D08A / modern_controls.cpp) never matches here.
namespace ttk {bool cowboy_hat_mesh(uint32_t){return false;} void cowboy_hat_mesh_begin(CPUState*){}}
namespace ttk {void first_person_mesh_begin(CPUState*){} void third_person_mesh_begin(CPUState*){} bool input_modernized(){return modern;} bool first_person_view_live(){return live_eye;} bool third_person_camera_live(){return modern && live_third;} bool third_person_orbit_live(){return modern && live_orbit;} double third_person_body_coverage(){return body_coverage;} bool third_person_body_lightable(){return false;} double first_person_legs_coverage(){return 1.0;} bool widescreen_near_clip_live(){return false;} bool third_person_duke_drawing(){return duke;} bool first_person_duke_drawing(){return duke;} bool first_person_actor_drawing(){return duke;} LimbPresentation first_person_limb_presentation(){return test_viewmodel?limb_presentation(test_owner,test_part):lower_body?limb_presentation(LimbOwner::Body,5,true):interaction?limb_presentation(LimbOwner::Interaction,0x0f):LimbPresentation{};} bool first_person_interaction_drawing(){return interaction;} bool first_person_weapon_drawing(){return false;} uint64_t input_host_frame(){return 0;}}
static int16_t sx(uint32_t p){return (int16_t)p;} static int16_t sy(uint32_t p){return (int16_t)(p>>16);}
// A whole-hook observation oracle: compare this digest across separate runs
// with the diagnostic gate disabled/enabled. Covers all fixture RAM and CPU
// changes, not just the count or locations of traced triangles.
static uint64_t packet_digest=14695981039346656037ull;
static void observed_hook(CPUState* cpu,uint32_t address) {
    // A new/empty OT must not discard metadata for a queued packet buffer.
    // Individual writes and actual state restores own precision invalidation.
    const unsigned invalidations=precision_timeline_invalidations;
    near_hook(cpu,address);
    assert(precision_timeline_invalidations==invalidations);
    auto hash=[](const void* p,size_t n) {
        const auto* b=static_cast<const uint8_t*>(p);
        for(size_t i=0;i<n;++i) {packet_digest^=b[i];packet_digest*=1099511628211ull;}
    };
    hash(ram,sizeof ram);hash(aperture,sizeof aperture);hash(cpu->gpr,sizeof cpu->gpr);
    hash(cpu->gte_ctrl,sizeof cpu->gte_ctrl);hash(&host_vertices,sizeof host_vertices);
}
// Optional owned-EXE integration: exercise the registered, identity-guarded
// hook and inspect emitted ordering-table packets, not a duplicate sort helper.
static void packet_contracts(const char* executable) {
    g_pgxp_mesh_active=1;
    std::ifstream file(executable,std::ios::binary);
    const std::vector<unsigned char> exe((std::istreambuf_iterator<char>(file)),{});
    assert(exe.size()>0x800 && std::memcmp(exe.data(),"PS-X EXE",8)==0);
    uint32_t base=0;std::memcpy(&base,exe.data()+0x18,4);
    assert((base&0x1fffff)+exe.size()-0x800<=sizeof ram);
    std::memcpy(ram+(base&0x1fffff),exe.data()+0x800,exe.size()-0x800);
    // D17O: only the three resident sky matrix calls escape world-object
    // interpolation. Check the real code bytes and invalidation after restore.
    ttk::SkyRenderIdentity sky;
    assert(sky.valid(0,g_dirty_ram_code_gen,ram));
    for(uint32_t ra:{0x80038c68u,0x80038d7cu,0x80038e18u}) {
        assert(ttk::sky_transform_call(0x800d6eb0u,ra));
        assert(!ttk::sky_transform_call(0x800d7010u,ra));
        assert(!ttk::sky_transform_call(0x800d6eb0u,ra+4));
    }
    assert(!ttk::sky_transform_call(0x800d6eb0u,0x8003886cu));
    assert(!ttk::sky_transform_call(0x800d6eb0u,0x80038f5cu));
    const uint32_t sky_call=psx_mod_read_word(0x80038d74);
    psx_mod_write_word(0x80038d74,sky_call^1);++g_dirty_ram_code_gen;
    assert(!sky.valid(0,g_dirty_ram_code_gen,ram));
    psx_mod_write_word(0x80038d74,sky_call);++g_dirty_ram_code_gen;
    assert(sky.valid(0,g_dirty_ram_code_gen,ram));
    psx_mod_write_word(0x80038d74,sky_call^1);
    assert(!sky.valid(1,g_dirty_ram_code_gen,ram)); // already-dirty code, next frame
    psx_mod_write_word(0x80038d74,sky_call);++g_dirty_ram_code_gen;
    constexpr uint32_t mesh=0x80140000,verts=mesh+0x80,list=mesh+0x100;
    constexpr uint32_t ctx=0x800d67a8,ot=0x800d27a0,bm=0x800d26a0;
    auto word=[](uint32_t a,uint32_t v){psx_mod_write_word(a,v);};
    auto reset=[&] {
        std::memset(ram+(ot&0x1fffff),0,2048*8);
        std::memset(ram+(bm&0x1fffff),0,0x100);
        std::memset(ram+(ctx&0x1fffff),0,0x80);
        std::memset(ram+(mesh&0x1fffff),0,0x200);
        word(ctx,0x80160000);word(ctx+4,0x80160000);word(ctx+8,0x80180000);
        word(ctx+0x78,0xffff);word(ctx+0x54,0x808080);word(ctx+0x58,0x80150000);
        word(0x80150000,0);word(0x80150004,0x0010001f);word(0x80150008,0x1f1f1f00);
        ++g_dirty_ram_code_gen;host_vertices=0;host_corners.clear();
        CPUState cpu{};cpu.gpr[4]=mesh;cpu.gpr[5]=ot;cpu.gpr[6]=ctx;cpu.gpr[7]=bm;
        cpu.gte_ctrl[0]=4096;cpu.gte_ctrl[2]=4096;cpu.gte_ctrl[4]=4096;
        cpu.gte_ctrl[26]=256;cpu.gte_ctrl[29]=341;cpu.gte_ctrl[30]=256;
        return cpu;
    };
    // D17Y: an absent animation bank must not become framebuffer texturing.
    // Exercise the native third-person path (no near takeover), preserving a
    // valid descriptor even when its texture words happen to be all zero.
    {
        constexpr uint32_t anim=0x80151000,valid=0x80152000,missing=0x800c5784;
        auto setup=[&] {
            auto c=reset();word(mesh+0x10,verts);word(mesh+0x14,list);
            word(ctx+0x60,anim);word(anim+8,missing);word(anim+24,valid);
            word(missing,0);word(missing+4,0);word(missing+8,0);
            word(valid,0);word(valid+4,0);word(valid+8,0);
            word(list,0x0002002c);
            for(unsigned i=0;i<2;++i) {
                word(list+4+i*16,0x03020100);word(list+8+i*16,i<<16);
                word(list+12+i*16,0x4000001f);word(list+16+i*16,0x1f1f1f00);
            }
            word(list+36,0xff);return c;
        };
        auto c=setup();observed_hook(&c,0x80010000);
        assert(c.gpr[4]!=mesh && host_vertices==0);
        const uint32_t filtered=psx_mod_read_word(c.gpr[4]+0x14);
        assert(psx_mod_read_word(filtered)==0x0001002c);
        assert(psx_mod_read_word(filtered+8)==0x00010000);
        assert(psx_mod_read_word(filtered+20)==0xff);
        assert(psx_mod_read_word(list)==0x0002002c); // source stays intact
        c=setup();modern=false;observed_hook(&c,0x80010000);assert(c.gpr[4]==mesh);modern=true;
        c=setup();word(missing+4,1);observed_hook(&c,0x80010000);assert(c.gpr[4]==mesh);
        c=setup();word(anim+8,valid);observed_hook(&c,0x80010000);assert(c.gpr[4]==mesh);
        c=setup();word(list+36,0x00010099);observed_hook(&c,0x80010000);assert(c.gpr[4]==mesh);
        c=setup();c.gpr[6]+=4;observed_hook(&c,0x80010000);assert(c.gpr[4]==mesh);
        std::puts("D17Y missing animation: filtered copy, valid zero descriptor, Vanilla and malformed-list guards PASS");
    }
    live_eye=true;
    // D17AM unified geometry, the Modernized default since D17AM3. The
    // contracts after this block describe the earlier near-boundary rules
    // (downgraded meshes, the sky); run them with DNTTK_UNIFIED_GEOMETRY=0.
    if(!(std::getenv("DNTTK_UNIFIED_GEOMETRY") && std::string_view(std::getenv("DNTTK_UNIFIED_GEOMETRY"))=="0")) {
        auto head=[&](unsigned slot){return psx_mod_read_word(ot+slot*8);};
        // Close any scene-depth mesh left pending by the contracts above.
        {CPUState close{};observed_hook(&close,0x8001fba0);}
        // A distant world quad is drawn here as one GT4 in its native slot
        // (farthest corner SZ 4096 >> 5); Vanilla keeps the original path.
        // kind 0/1: Modernized/Vanilla. 2: every corner beyond ctx+0x70, a
        // black untextured silhouette. 3: clip-rectangle culling (flag 0x80)
        // with the quad wholly right of the rectangle: not drawn.
        for(int kind=0;kind<4;++kind) {
            const bool modernized=kind!=1;modern=modernized;
            auto c=reset();c.gpr[31]=0x80037344;
            word(ctx+0x70,kind==2?4000:0xffff);
            if(kind==3) {word(ctx+0x50,0x80);word(ctx+0x18,uint32_t(uint16_t(-200))|uint32_t(uint16_t(-100))<<16);word(ctx+0x1c,uint32_t(uint16_t(-120))|120u<<16);}
            word(mesh+0x14,4);word(mesh+0x18,0x50);
            const uint32_t packed[4]={0x0004013f,0x00040101,0x0004053f,0x00040501};
            for(int i=0;i<4;++i) {word(mesh+0x1c+8*i,packed[i]);word(mesh+0x20+8*i,0x34808080);}
            word(mesh+0x50,0x00010061);word(mesh+0x54,0x03020100);
            word(mesh+0x58,0x02000000);word(mesh+0x5c,0xff);
            observed_hook(&c,0x80011020);
            if(!modernized) {assert(c.gpr[4]==mesh && host_vertices==0);continue;}
            // D17AQ: every face is taken, so the original gets a null mesh and
            // skips its vertex pass.
            if(kind==3) {assert(c.gpr[4]==0 && host_vertices==0);for(unsigned i=0;i<2048;++i) assert(!head(i));continue;}
            assert(c.gpr[4]==0 && host_vertices==4);
            for(unsigned i=0;i<2048;++i) assert((head(i)!=0)==(i==128));
            const uint32_t prim=head(128);
            if(kind==2) {
                assert((psx_mod_read_word(prim)>>24)==8 && psx_mod_read_word(prim+4)==0x38000000u);
                for(unsigned k=1;k<4;++k) assert(psx_mod_read_word(prim+4+8*k)==0);
                continue;
            }
            assert((psx_mod_read_word(prim)>>24)==12 && (psx_mod_read_word(prim+4)>>24)==0x3c);
            for(const auto& v:host_corners) assert(v.depth>0);
        }
        modern=true;
        // A world panel defined twice on the same corners (the other side's
        // winding, both drawn): the earlier record, which the original paints
        // last, stays in front under the depth test; the other is pushed back.
        {
            auto c=reset();c.gpr[31]=0x80037344;word(ctx+0x70,0xffff);
            word(mesh+0x14,4);word(mesh+0x18,0x50);
            const uint32_t packed[4]={0x0004013f,0x00040101,0x0004053f,0x00040501};
            for(int i=0;i<4;++i) {word(mesh+0x1c+8*i,packed[i]);word(mesh+0x20+8*i,0x34808080);}
            word(mesh+0x50,0x00020061);word(mesh+0x54,0x03020100);word(mesh+0x58,0x02000000);
            word(mesh+0x5c,0x02030001);word(mesh+0x60,0x02000000);word(mesh+0x64,0xff);
            observed_hook(&c,0x80011020);
            assert(host_corners.size()==8);
            for(int i=0;i<4;++i) assert(host_corners[4+i].depth>host_corners[i].depth*1.0001f || host_corners[i].depth>host_corners[4+i].depth*1.0001f);
            float first=0,second=0;for(int i=0;i<4;++i){first+=host_corners[i].depth;second+=host_corners[4+i].depth;}
            // Emitted in rank order: the unranked (earlier) record first.
            assert(first<second);
        }
        // Prop faces keep their own native AVSZ3 slots (no shared key or
        // object bias); a translucent face carries no depth.
        // s2 is the drawn object (its type at +0x2c, not a pickup); distinct
        // objects let the primitive trace (test_primitive_trace.py) tell
        // instances of the same mesh apart.
        auto prop_object=[&](CPUState& c,uint32_t object) {
            c.gpr[18]=object;word(0x800d2660,0x80190000);word(object+0x2c,3);word(0x80190000+28*3,0);
        };
        // D17BX: a static prop's own translucent face tests the scene's depth
        // without writing it. D53I: the security TV (a host copy drawn from the
        // second bank) keeps painter order for its glow ring, and every TV face,
        // the ring too, samples the second bank.
        for(int tv=0;tv<2;++tv) for(bool semi:{false,true}) {
            ttk::security_tv_copy=tv?mesh:0;ttk::security_tv_copy_end=tv?mesh+0x200:0;
            const int test_only0=observed_test_only,foreign0=observed_foreign,other0=observed_mode_other;
            auto c=reset();c.gpr[31]=0x80032288;prop_object(c,semi?0x80180060u:0x80180000u);
            psx_mod_write_byte(mesh+6,6);word(mesh+0x10,verts);word(mesh+0x14,list);
            for(int face=0;face<2;++face) {
                const uint32_t v=verts+face*24;
                word(v,(uint16_t)-100|uint32_t(uint16_t(-100))<<16);word(v+4,5000+face*200);
                word(v+8,100|uint32_t(uint16_t(-100))<<16);word(v+12,5000+face*200);
                word(v+16,100u<<16);word(v+20,5000+face*200);
                const uint32_t record=list+4+face*16;
                word(record,face?0x00050403:0x00020100);word(record+4,0);
                word(record+8,(semi && face?0x22000000:0x02000000)|0x1f);word(record+12,0x1f00);
            }
            word(list,0x00020024);word(list+36,0xff);
            observed_hook(&c,0x80010000);assert(host_vertices==6);
            // D53: the TV's ring takes the slot just nearer than its nearest opaque face.
            const unsigned far_slot=semi && tv?155:162;
            for(unsigned i=0;i<2048;++i) assert((head(i)!=0)==(i==156 || i==far_slot));
            for(unsigned i=0;i<6;++i) assert(semi && i>=3 && tv ? host_corners[i].depth<0 : host_corners[i].depth>0);
            assert(observed_test_only-test_only0==(semi && !tv?3:0));
            assert(observed_foreign-foreign0==(tv?6:0) && observed_mode_other==other0);
        }
        ttk::security_tv_copy=ttk::security_tv_copy_end=0;
        std::puts("PASS: D17BX prop translucent faces test depth; D53I the TV's ring keeps painter order and the second bank");
        // D08A44: the same faces drawn for a glowing creature: every host
        // vertex goes through the mode call with the remap bit and the depth
        // mode it had (opaque faces: test and write, no bank); others never.
        for(bool glow:{true,false}) {
            const int remap0=observed_remap,other0=observed_mode_other;
            auto c=reset();c.gpr[31]=0x80032288;prop_object(c,0x80180000u);
            psx_mod_write_byte(mesh+6,6);word(mesh+0x10,verts);word(mesh+0x14,list);
            for(int face=0;face<2;++face) {
                const uint32_t v=verts+face*24;
                word(v,(uint16_t)-100|uint32_t(uint16_t(-100))<<16);word(v+4,5000+face*200);
                word(v+8,100|uint32_t(uint16_t(-100))<<16);word(v+12,5000+face*200);
                word(v+16,100u<<16);word(v+20,5000+face*200);
                const uint32_t record=list+4+face*16;
                word(record,face?0x00050403:0x00020100);word(record+4,0);
                word(record+8,0x02000000|0x1f);word(record+12,0x1f00);
            }
            word(list,0x00020024);word(list+36,0xff);
            test_glow=glow;observed_hook(&c,0x80010000);test_glow=false;
            assert(host_vertices==6 && observed_mode_other==other0);
            assert(observed_remap-remap0==(glow?6:0));
        }
        std::puts("PASS: D08A44 night-vision creatures carry the remap mode with their depth mode, other objects never");
        // D08A46: the same faces as a red key card. Faces sampling the card's
        // CLUT and page take the bank palette with the clut-bank bit; a face
        // with another CLUT, or any face when the object is not a card, never.
        for(int pass=0;pass<3;++pass) {
            const int bank0=observed_clut_bank,other0=observed_mode_other;observed_bank_cluts.clear();
            auto c=reset();c.gpr[31]=0x80032288;prop_object(c,0x80180000u);
            psx_mod_write_byte(mesh+6,6);word(mesh+0x10,verts);word(mesh+0x14,list);
            for(int face=0;face<2;++face) {
                const uint32_t v=verts+face*24;
                word(v,(uint16_t)-100|uint32_t(uint16_t(-100))<<16);word(v+4,5000+face*200);
                word(v+8,100|uint32_t(uint16_t(-100))<<16);word(v+12,5000+face*200);
                word(v+16,100u<<16);word(v+20,5000+face*200);
                const uint32_t record=list+4+face*16;
                word(record,face?0x00050403:0x00020100);
                word(record+4,(pass==1 && face?0x4321u:0x1234u)<<16);
                word(record+8,0x02000000|0x1f);word(record+12,0x1f00);
            }
            word(list,0x00020024);word(list+36,0xff);
            test_keycard=pass<2;observed_hook(&c,0x80010000);test_keycard=false;
            assert(host_vertices==6 && observed_mode_other==other0);
            assert(observed_clut_bank-bank0==(pass==0?6:pass==1?3:0));
            assert(pass==2 ? observed_bank_cluts.empty() : observed_bank_cluts.count(0x7810)==1 && !observed_bank_cluts.count(0x1234));
        }
        std::puts("PASS: D08A46 red and yellow key card faces read their palette from the second bank, other faces never");
        // D08A45: a jewel model's faces each take their own palette's bank
        // replacement (two palettes here); a face with a CLUT outside the
        // model's set, or any face when the mesh is not a jewel's, never.
        for(int pass=0;pass<3;++pass) {
            const int bank0=observed_clut_bank,other0=observed_mode_other;observed_bank_cluts.clear();
            auto c=reset();c.gpr[31]=0x80032288;prop_object(c,0x80180000u);
            psx_mod_write_byte(mesh+6,6);word(mesh+0x10,verts);word(mesh+0x14,list);
            for(int face=0;face<2;++face) {
                const uint32_t v=verts+face*24;
                word(v,(uint16_t)-100|uint32_t(uint16_t(-100))<<16);word(v+4,5000+face*200);
                word(v+8,100|uint32_t(uint16_t(-100))<<16);word(v+12,5000+face*200);
                word(v+16,100u<<16);word(v+20,5000+face*200);
                const uint32_t record=list+4+face*16;
                word(record,face?0x00050403:0x00020100);
                word(record+4,(face?(pass==1?0x5555u:0x4321u):0x1234u)<<16);
                word(record+8,0x02000000|0x1f);word(record+12,0x1f00);
            }
            word(list,0x00020024);word(list+36,0xff);
            test_jewel=pass<2;observed_hook(&c,0x80010000);test_jewel=false;
            assert(host_vertices==6 && observed_mode_other==other0);
            assert(observed_clut_bank-bank0==(pass==0?6:pass==1?3:0));
            if(pass==0) assert(observed_bank_cluts.count(0x7850)==1 && observed_bank_cluts.count(0x7851)==1 && !observed_bank_cluts.count(0x1234));
            if(pass==1) assert(observed_bank_cluts.count(0x7850)==1 && !observed_bank_cluts.count(0x7851));
            if(pass==2) assert(observed_bank_cluts.empty());
        }
        std::puts("PASS: D08A45 jewel faces read their own palette's blue, green or red ramp from the second bank, other faces never");
        // D08A45 holder (the wheel with jewels set in): each socket's faces take
        // that socket's color; the same CLUT gives blue on one socket, red on
        // the other.
        {
            const int bank0=observed_clut_bank;observed_bank_cluts.clear();
            auto c=reset();c.gpr[31]=0x80032288;prop_object(c,0x80180000u);
            psx_mod_write_byte(mesh+6,6);word(mesh+0x10,verts);word(mesh+0x14,list);
            for(int face=0;face<2;++face) {
                const uint32_t v=verts+face*24;
                word(v,(uint16_t)-100|uint32_t(uint16_t(-100))<<16);word(v+4,5000+face*200);
                word(v+8,100|uint32_t(uint16_t(-100))<<16);word(v+12,5000+face*200);
                word(v+16,100u<<16);word(v+20,5000+face*200);
                const uint32_t record=list+4+face*16;
                word(record,face?0x00050403:0x00020100);
                word(record+4,0x1234u<<16);
                word(record+8,0x02000000|0x1f);word(record+12,0x1f00);
            }
            word(list,0x00020024);word(list+36,0xff);
            test_holder=true;observed_hook(&c,0x80010000);test_holder=false;
            assert(observed_clut_bank-bank0==6);
            assert(observed_bank_cluts.count(0x7850)==1 && observed_bank_cluts.count(0x7870)==1 && !observed_bank_cluts.count(0x7860));
        }
        std::puts("PASS: D08A45 a jewel holder's sockets each take their own jewel's color");
        // D17AP: a warped prop quad is drawn as its two native halves
        // (0-1-2, 2-1-3), each with its own plane depth, as D17X requires;
        // as one packet its snapped corners took raw vertex depth.
        {
            auto c=reset();c.gpr[31]=0x80032288;prop_object(c,0x801800c0u);
            psx_mod_write_byte(mesh+6,4);word(mesh+0x10,verts);word(mesh+0x14,list);
            const int xyz[4][3]={{-100,-100,5000},{100,-100,5000},{-100,100,5000},{100,100,5050}};
            for(int i=0;i<4;++i) {
                word(verts+i*8,uint16_t(xyz[i][0])|uint32_t(uint16_t(xyz[i][1]))<<16);
                word(verts+i*8+4,xyz[i][2]);
            }
            word(list,0x0001002c);word(list+4,0x03020100);
            word(list+8,0);word(list+12,0x0200001f);
            word(list+16,0x1f1f1f00);word(list+20,0xff);
            observed_hook(&c,0x80010000);assert(host_corners.size()==6);
            const int halves[6]={0,1,2,2,1,3};
            for(int i=0;i<6;++i) {
                const auto& v=host_corners[i];const int k=halves[i];
                assert(v.z==xyz[k][2] && v.u==(k%2?31:0) && v.v==(k>=2?31:0) && v.depth>0);
            }
            for(unsigned i=0;i<2048;++i) if(head(i)) assert((psx_mod_read_word(head(i)+4)>>24)==0x24+0x10);
        }
        // D20H: a state saved part way through a frame resumes it. Its OT
        // links into packets restored in the mirrored region; this process's
        // cursor (region and offset) is unrelated. The rest of the loaded
        // frame must go to the next region from its start, never over them.
        {
            auto quad=[&] {
                auto c=reset();c.gpr[31]=0x80037344;word(ctx+0x70,0xffff);
                word(mesh+0x14,4);word(mesh+0x18,0x50);
                const uint32_t packed[4]={0x0004013f,0x00040101,0x0004053f,0x00040501};
                for(int i=0;i<4;++i) {word(mesh+0x1c+8*i,packed[i]);word(mesh+0x20+8*i,0x34808080);}
                word(mesh+0x50,0x00010061);word(mesh+0x54,0x03020100);word(mesh+0x58,0x02000000);word(mesh+0x5c,0xff);
                return c;
            };
            // D17AR2: two regions in the unchanged 512 KB arena; the mirror after
            // it holds the region plus 4 (0-3 are the D17R1 four-region layout).
            constexpr uint32_t arena=0x80f00000,regions=2,region=0x80000/regions,mirror=arena+0x80000,tag=4;
            auto c=quad();
            CPUState b{};b.gpr[31]=0x800268f4;b.gpr[4]=mesh;b.gpr[5]=ot;b.gpr[6]=ctx;b.gpr[7]=bm;
            observed_hook(&b,0x80026164);
            observed_hook(&c,0x80011020);
            const uint32_t saved=head(128),r=psx_mod_read_word(mirror)-tag;
            assert(saved>=arena+r*region && saved<arena+(r+1)*region);
            uint32_t copy[13];for(int i=0;i<13;++i) copy[i]=psx_mod_read_word(saved+4*i);
            // The process carries on elsewhere in the same region...
            auto state=ttk::near_clip_frame_state();state.host_bytes=0;state.host_region=r;ttk::near_clip_load_frame_state(state);
            // ...and a state saved mid-frame in region r is loaded.
            ++test_loads;
            auto d=quad();word(ot+128*8,saved);word(ot+128*8+4,saved);word(bm+16,0x00800000);
            observed_hook(&d,0x80011020);
            const uint32_t next=head(128),want=(r+1)%regions;
            assert(next!=saved && next>=arena+want*region && next<arena+(want+1)*region);
            assert(next==arena+want*region && psx_mod_read_word(mirror)==want+tag);
            for(int i=1;i<13;++i) assert(psx_mod_read_word(saved+4*i)==copy[i]);
        }
        // D17AN: with unified geometry every water tile, even a safe distant
        // one the original draws itself, is taken and depth-tested at its
        // surface 32 units deep, so scenery above the water (the slot-12
        // bridge deck) is never painted over by a tile sorted nearer.
        {
            constexpr uint32_t wpkt=0x80165000,wrgn=0x80165080,wstk=0x80165100,wrw0=0x80165200,wrw1=0x80165220;
            auto half=[](uint32_t a,uint16_t v){psx_mod_write_byte(a,v&0xff);psx_mod_write_byte(a+1,v>>8);};
            word(wpkt,9u<<24);word(wpkt+4,0x2e808080u);
            for(int i=0;i<4;++i) word(wpkt+12+i*8,0x40404040u);
            half(wpkt+14,0x0100u);half(wpkt+22,0x0019u);
            word(0x800c3cd8u,0);half(wrgn,0);half(wrgn+2,100);half(wrgn+8,0);
            word(wstk+0x90,wrgn-8);word(wstk+0x60,0);half(wstk+0x58,3100u);
            ttk::NearGte g{};for(int i=0;i<3;++i) g.r[i][i]=4096;g.h=256;
            const ttk::NearProjected u[4]={ttk::near_project(g,0,100,2076),ttk::near_project(g,1024,100,2076),
                ttk::near_project(g,0,100,3100),ttk::near_project(g,1024,100,3100)};
            const uint32_t rec[4]={wrw0,wrw0+16,wrw1,wrw1+16};
            for(int i=0;i<4;++i) {assert(u[i].safe);word(rec[i],u[i].sxy);word(rec[i]+4,u[i].sz);}
            auto wc=reset();
            wc.gpr[31]=0x8002fbb4u;wc.gpr[5]=wpkt;wc.gpr[21]=wrgn;
            wc.gpr[29]=wstk;wc.gpr[17]=wrw0;wc.gpr[18]=wrw1;wc.gpr[20]=0;wc.gpr[4]=500;
            const int test_only_before=observed_test_only;
            host_corners.clear();observed_hook(&wc,0x8002bc18);
            assert(!host_corners.empty() && (psx_mod_read_word(wpkt)>>24)==0);
            // D17AT3: tiles test depth but never write it.
            assert(observed_test_only-test_only_before==(int)host_corners.size());
            // Plane y=100: depth along each ray scales by (100+32)/100.
            for(const auto& v:host_corners) assert(v.depth>0 && v.depth>v.z*1.2f &&
                (!pgxp_mesh_geometry() || std::abs(v.depth-v.z*1.32f)<v.z*0.01f));
            word(wpkt,9u<<24);modern=false;host_corners.clear();observed_hook(&wc,0x8002bc18);
            assert(host_corners.empty() && (psx_mod_read_word(wpkt)>>24)==9);modern=true;
            std::puts("D17AN unified water: safe tiles depth-tested at the surface 32 units deep, Vanilla untouched PASS");
        }
        // D17AT2: a small model (0x8002e02c, blood pools): its vertices are
        // re-projected and must match the game's records, near flags are
        // cleared so near faces are built, and each face reaching the OT
        // link is drawn by the host from its vertices while its native
        // packet keeps a zero-length link. A face linked under another
        // transform, or outside Modernized, is left to the game.
        {
            constexpr uint32_t mdl=0x80166000,mv=0x80166100,rec=0x80166200,pk=0x80166300;
            auto half=[](uint32_t a,uint16_t v){psx_mod_write_byte(a,v&0xff);psx_mod_write_byte(a+1,v>>8);};
            ttk::NearGte g{};for(int i=0;i<3;++i) g.r[i][i]=4096;g.tr[2]=2000;g.h=256;
            const int16_t vx[4]={-100,100,-100,100},vz[4]={-100,-100,100,100};
            half(mdl+2,4);word(mdl+0xc,mv);
            uint32_t sxy[4];
            for(int i=0;i<4;++i) {
                half(mv+8*i,(uint16_t)vx[i]);half(mv+8*i+2,100);half(mv+8*i+4,(uint16_t)vz[i]);
                const ttk::NearProjected q=ttk::near_project(g,vx[i],100,vz[i]);sxy[i]=q.sxy;
                word(rec+8*i,q.sxy);half(rec+8*i+4,(uint16_t)(q.sz>>2));half(rec+8*i+6,i?0:0x11);
            }
            auto packet=[&] {
                word(pk,9u<<24);word(pk+4,0x2c808080u);
                for(int i=0;i<4;++i) {word(pk+8+8*i,sxy[i]);word(pk+12+8*i,(i==0?0x7ac0u:i==1?0x1cu:0u)<<16|0x2020u);}
            };
            auto mc=reset();mc.gte_ctrl[7]=2000;mc.gpr[31]=0x8002e06cu;mc.gpr[4]=mdl;mc.gpr[5]=rec;
            observed_hook(&mc,0x8002d848);
            assert(psx_mod_read_half(rec+6)==0); // near flag cleared (0x10), screen flag too
            packet();mc.gpr[31]=0x8002d114u;mc.gpr[4]=600<<3;mc.gpr[5]=pk;
            const int depth_only_before=observed_depth_only,test_only_model=observed_test_only;
            host_corners.clear();observed_hook(&mc,0x8002bd48);
            assert(!host_corners.empty() && (psx_mod_read_word(pk)>>24)==0);
            for(const auto& v:host_corners) assert(v.depth>0);
            // D17AT5/AT12: a flat model is a decal: a depth-only pass and a
            // test-only color pass (in the one decal slot).
            const int depth_corners=observed_depth_only-depth_only_before,colour_corners=observed_test_only-test_only_model;
            assert(depth_corners>0 && depth_corners==colour_corners && (int)host_corners.size()==2*depth_corners);
            // Another transform (the sprite queue): not this model.
            packet();mc.gte_ctrl[7]=2100;host_corners.clear();observed_hook(&mc,0x8002bd48);
            assert(host_corners.empty() && (psx_mod_read_word(pk)>>24)==9);
            // Vanilla: the model is never taken.
            mc.gte_ctrl[7]=2000;half(rec+6,0x10);modern=false;mc.gpr[31]=0x8002e06cu;mc.gpr[4]=mdl;mc.gpr[5]=rec;
            observed_hook(&mc,0x8002d848);assert(psx_mod_read_half(rec+6)==0x10);
            packet();mc.gpr[31]=0x8002d114u;mc.gpr[4]=600<<3;mc.gpr[5]=pk;host_corners.clear();observed_hook(&mc,0x8002bd48);
            assert(host_corners.empty() && (psx_mod_read_word(pk)>>24)==9);modern=true;
            // D17AT6: a room Polymorph shows passes the object's room test
            // (0x800a2690) for that object only; the bit is gone once its
            // faces start, and never set for a room the host did not show
            // or outside Modernized.
            {
                constexpr uint32_t obj=0x80166400,bits=0x800e1f10;
                for(int i=0;i<4;++i) word(bits+4*i,0);
                psx_mod_write_byte(obj+0x38,37);
                auto oc=reset();oc.gpr[5]=obj;
                shown_room=true;observed_hook(&oc,0x800a2690);
                assert(psx_mod_read_word(bits+4)==(1u<<5));
                auto mb=reset();mb.gte_ctrl[7]=2000;mb.gpr[31]=0x8002e06cu;mb.gpr[4]=mdl;mb.gpr[5]=rec;
                observed_hook(&mb,0x8002d848);assert(psx_mod_read_word(bits+4)==0);
                shown_room=false;observed_hook(&oc,0x800a2690);assert(psx_mod_read_word(bits+4)==0);
                shown_room=true;modern=false;observed_hook(&oc,0x800a2690);assert(psx_mod_read_word(bits+4)==0);
                modern=true;
                word(bits+4,1u<<5);observed_hook(&oc,0x800a2690);observed_hook(&mb,0x8002d848);
                assert(psx_mod_read_word(bits+4)==(1u<<5)); // a bit the game set stays
                shown_room=false;
            }
            std::puts("D17AT2/AT5 small models: re-projected, near faces kept, flat faces drawn as decals (depth pass, test-only color, one slot), other transforms and Vanilla untouched; D17AT6 host-shown rooms pass the object room test for that object only PASS");
        }
        // D36O: a one-sided held-weapon quad is culled by its first half (0 1 2)
        // alone, as the original's NCLIP. A quad folded along its diagonal (the
        // Energy Weapon's housing side) turned that half away a few degrees from
        // ready while its other half (1 3 2) still faced the eye, and the side
        // vanished. Modernized draws the front half; a whole back face stays
        // culled, a planar front face is unchanged, Vanilla keeps the original.
        {
            live_eye=true;test_viewmodel=true;test_owner=ttk::LimbOwner::DisplayHand;
            auto quad=[&](const int (*q)[2]) {
                auto c=reset();c.gte_ctrl[26]=256;c.gpr[31]=0x80034dd0;c.gpr[18]=0x80180000+100*0x60;
                word(0x800d2660,0x80190000);word(c.gpr[18]+0x2c,3);word(0x80190000+28*3,0);
                psx_mod_write_byte(mesh+6,4);word(mesh+0x10,verts);word(mesh+0x14,list);
                for(int i=0;i<4;++i) {word(verts+8*i,uint16_t(q[i][0])|uint32_t(uint16_t(q[i][1]))<<16);word(verts+8*i+4,900);}
                word(list,0x0001002c);word(list+4,0x03020100);word(list+8,0x00000000);
                word(list+12,0x0000001f);word(list+16,0x1f1f1f00);word(list+20,0xff);
                host_vertices=0;host_corners.clear();observed_hook(&c,0x80010000);
                return host_vertices;
            };
            // GPU corner order 0 1 3 2: 0 top left, 1 top right, 2 bottom left, 3 bottom right.
            static const int flat[4][2]={{-100,-100},{100,-100},{-100,100},{100,100}};
            static const int back[4][2]={{100,-100},{-100,-100},{100,100},{-100,100}};
            static const int fold[4][2]={{80,60},{100,-100},{-100,100},{100,100}};
            const unsigned front_corners=quad(flat),back_corners=quad(back),folded_corners=quad(fold);
            assert(front_corners>=4 && back_corners==0);
            assert(folded_corners>=3 && folded_corners<front_corners);
            // The held weapon is depth-tested among its own faces in a thin depth
        // slice just beyond 16 (z 900: 16.09), in front of the room; the kick
        // leg stays painter-only (drawn first, behind) and so does Vanilla.
        quad(flat);for(const auto& c:host_corners) assert(c.depth>16.0f && c.depth<16.2f && std::abs(c.depth-(16.0f+c.z*1e-4f))<1e-3f);
        test_owner=ttk::LimbOwner::Kick;quad(flat);for(const auto& c:host_corners) assert(c.depth<0);test_owner=ttk::LimbOwner::DisplayHand;
        modern=false;assert(quad(fold)==0 && quad(flat)==front_corners);for(const auto& c:host_corners) assert(c.depth<0);modern=true;
            test_viewmodel=false;ttk::near_clip_load_frame_state({0,0,0,0});
            std::puts("PASS: D36O held-weapon folded quad draws its front half and the weapon is depth-tested in its own slice (Modernized); back faces culled, flat faces, kick leg and Vanilla painter-only");
        }
        {
            // D10J: in the orbit view the fade stays only for a prop that hides Duke.
            const bool was_eye=live_eye,was_third=live_third;live_eye=live_third=false;live_orbit=true;
            auto c=reset();c.gpr[31]=0x80032010;
            const uint32_t view=0x80150000,man=0x80150200,prop=0x80150400;
            c.gpr[18]=prop;c.gpr[22]=view;
            auto place=[](uint32_t a,int x,int y,int z){psx_mod_write_word(a,(uint32_t)x);psx_mod_write_word(a+4,(uint32_t)y);psx_mod_write_word(a+8,(uint32_t)z);};
            place(view+0x14,0,-1500,-3200);psx_mod_write_word(view+0xa4,man);place(man+4,0,-505,0);
            for(uint32_t i=0;i<0x60;i+=4) psx_mod_write_word(prop+i,0);
            psx_mod_write_half(prop+0x22,4096);
            auto half=[&](int x,int y,int z){const int v[3]={x,y,z};for(int k=0;k<3;++k){psx_mod_write_half(prop+0x4c+2*k,(uint16_t)-v[k]);psx_mod_write_half(prop+0x54+2*k,(uint16_t)v[k]);}};
            auto fades=[&]{c.gpr[4]=0x80140000;observed_hook(&c,0x8002ee50);return c.gpr[4]==0x80140000;};
            half(1024,0,1024);place(prop+4,0,0,-1100);assert(!fades());      // the hatch before his feet
            half(1024,800,64);place(prop+4,0,-800,-1500);assert(fades());    // a door between
            place(prop+4,1500,-800,-1500);assert(!fades());                  // a door beside
            modern=false;assert(fades());modern=true;                        // Vanilla: the game's own test
            c.gpr[31]=0x80032014;assert(fades());c.gpr[31]=0x80032010;       // another caller
            psx_mod_write_word(view+0xa4,0);assert(fades());                 // unknown view: the game's own test
            live_orbit=false;live_eye=was_eye;live_third=was_third;
            std::puts("PASS: D10J orbit view fades only a prop that hides Duke");
        }
        std::puts("D20H mid-frame load: the rest of a loaded frame goes to the next region, restored packets intact PASS");
        std::puts("D17AM2 unified geometry: one GT4 per unclipped quad, native slots, far silhouettes, clip-rectangle cull, painter-only translucency, Vanilla guard PASS");
        return;
    }
    auto cpu=reset();cpu.gpr[31]=0x80037344;
    word(mesh+0x14,3);word(mesh+0x18,0x40);
    // Source depths 1024,2048,4096. All clipped/subdivided children must
    // retain the original world slot 128, behind a native decal at slot 80.
    word(mesh+0x1c,0x0001003f);word(mesh+0x20,0x34808080);
    word(mesh+0x24,0x00020001);word(mesh+0x28,0x34808080);
    word(mesh+0x2c,0x00040100);word(mesh+0x30,0x34808080);
    word(mesh+0x40,0x00010060);word(mesh+0x44,0x00020100);
    word(mesh+0x48,0x02000000);word(mesh+0x4c,0xff);
    observed_hook(&cpu,0x80011020);
    assert(cpu.gpr[4]!=mesh && host_vertices>3);
    assert(psx_mod_read_word(ot+128*8)!=0);
    // D17R1: host packets live in their own arena; the game's ring cursor
    // and its packets are untouched.
    assert(psx_mod_read_word(ot+128*8)>=0x80f00000u && psx_mod_read_word(ot+128*8)<0x80f80000u);
    assert(psx_mod_read_word(ctx)==0x80160000);
    for(unsigned i=0;i<2048;++i)if(i!=128)assert(psx_mod_read_word(ot+i*8)==0);
    // D17X: both native halves of a warped world quad retain the original
    // four-corner maximum depth, even when one half has only near vertices.
    {
        auto c=reset();c.gpr[31]=0x80037344;
        word(mesh+0x14,4);word(mesh+0x18,0x50);
        const uint32_t packed[4]={0x0001ff3f,0x0001ff01,0x0001013f,0x00020101};
        for(int i=0;i<4;++i) {word(mesh+0x1c+8*i,packed[i]);word(mesh+0x20+8*i,0x34808080);}
        word(mesh+0x50,0x00010061);word(mesh+0x54,0x03020100);
        word(mesh+0x58,0x02000000);word(mesh+0x5c,0xff);
        observed_hook(&c,0x80011020);assert(host_vertices>=6);
        for(unsigned i=0;i<2048;++i) assert((psx_mod_read_word(ot+i*8)!=0)==(i==64));
    }
    // D17AE/D17AK scene depth: a native-kept world quad's own packet, written
    // to the game's ring by the original renderer, gets each corner's view
    // depth at the drawing-chain close. Translucent packets and Vanilla keep
    // painter order; the packet and ordering table are not modified.
    for(bool modernized:{true,false}) {
        modern=modernized;
        auto c=reset();c.gpr[31]=0x80037344;
        word(mesh+0x14,4);word(mesh+0x18,0x50);
        const uint32_t packed[4]={0x0004013f,0x00040101,0x00043f3f,0x00043f01};
        for(int i=0;i<4;++i) {word(mesh+0x1c+8*i,packed[i]);word(mesh+0x20+8*i,0x34808080);}
        word(mesh+0x50,0x00010061);word(mesh+0x54,0x03020100);
        word(mesh+0x58,0x02000000);word(mesh+0x5c,0xff);
        observed_hook(&c,0x80011020);
        assert(c.gpr[4]==mesh && host_vertices==0);
        ttk::NearGte g{};for(int i=0;i<3;++i) g.r[i][i]=4096;g.h=256;
        uint32_t xy[4];
        for(int i=0;i<4;++i) {
            const auto p=ttk::near_project(g,(int16_t)((packed[i]&0xff)<<10),(int16_t)((packed[i]&0xff00)>>1),(int16_t)(((packed[i]>>16)&0xff)<<10));
            assert(p.safe && p.sz==4096);xy[i]=p.sxy;
        }
        constexpr uint32_t ring=0x80160000;
        for(uint32_t at:{ring,ring+0x34}) {
            word(at,0x0c000000);word(at+4,(at==ring?0x3c:0x3e)<<24|0x808080);
            for(int i=0;i<4;++i) {if(i) word(at+4+12*i,0x808080);word(at+8+12*i,xy[i]);word(at+12+12*i,0);}
        }
        word(ctx,ring+0x68);
        CPUState close{};observed_hook(&close,0x8001fba0);
        if(!modernized) {assert(host_vertices==0);continue;}
        assert(host_vertices==4);
        for(int i=0;i<4;++i) assert(host_corners[i].word==xy[i] && host_corners[i].depth==4096.0f && host_corners[i].u<0);
        for(unsigned i=0;i<2048;++i) assert(psx_mod_read_word(ot+i*8)==0);
        // A second close without new packets adds nothing.
        observed_hook(&close,0x8001fba0);assert(host_vertices==4);
    }
    modern=true;
    std::puts("D17AE scene depth: native world packet corners carry view depth; translucent and Vanilla keep painter order PASS");
    // D17Z: a flat wall with skewed UVs must retain the native texture
    // interpolation across the 1-2 diagonal, including subdivision vertices.
    // The alternative diagonal moves V by 4.5 texels at this quad's center.
    // The far corner crosses the angular guard band (x/z 3.0: 768 pixels at
    // H 256) only when shifted; D17AE replaced the 480-pixel band.
    if(pgxp_mesh_textures()) for(int shift:{0,2560}) {
        auto c=reset();c.gpr[31]=0x80037344;c.gte_ctrl[5]=shift;
        word(mesh+0x14,4);word(mesh+0x18,0x50);
        c.gte_ctrl[6]=uint32_t(-128);
        const uint32_t packed[4]={0x0001003f,0x00010001,0x0001023f,0x00010201};
        for(int i=0;i<4;++i) {word(mesh+0x1c+8*i,packed[i]);word(mesh+0x20+8*i,0x34808080);}
        word(mesh+0x50,0x00010061);word(mesh+0x54,0x03020100);
        word(mesh+0x58,0x02000000);word(mesh+0x5c,0xff);
        word(0x80150000,0x407f);word(0x80150004,0x00104040);
        word(0x80150008,0x6e40777e);
        observed_hook(&c,0x80011020);assert(host_vertices>=6);
        bool clipped=false;
        for(const auto& v:host_corners) {
            clipped|=v.x==768*65536;
            // Before translation: x=-1024..1024, y=-128..128, z=1024.
            const double x=(v.x/65536.0-shift/4.0+256.0)/512.0;
            const double y=(v.y/65536.0+32.0)/64.0;
            const double u=x+y<=1 ? 127-63*x-y : 126-62*x;
            const double t=x+y<=1 ? 64+55*y : 73-9*x+46*y;
            assert(std::abs(v.u-u)<0.01 && std::abs(v.v-t)<0.01);
            assert(std::abs(v.depth-1024)<0.01);
        }
        assert(clipped==(shift!=0));
        for(unsigned i=0;i<2048;++i) assert((psx_mod_read_word(ot+i*8)!=0)==(i==32));
        // The Modernized-only hook cannot alter Vanilla's mesh or packets.
        c=reset();modern=false;observed_hook(&c,0x80011020);
        assert(c.gpr[4]==mesh && host_vertices==0);modern=true;
        std::puts("D17Z planar world UV interpolation and source ordering PASS");
    }
    // Wide world faces beyond the near boundary stay on the original path.
    cpu=reset();cpu.gpr[31]=0x80062db8;
    word(mesh+0x14,3);word(mesh+0x18,0x40);
    word(mesh+0x1c,0x00040038);word(mesh+0x20,0x34808080);
    word(mesh+0x24,0x00040008);word(mesh+0x28,0x34808080);
    word(mesh+0x2c,0x00040100);word(mesh+0x30,0x34808080);
    word(mesh+0x40,0x00010060);word(mesh+0x44,0x00020100);
    word(mesh+0x48,0x02000000);word(mesh+0x4c,0xff);
    observed_hook(&cpu,0x80011020);
    assert(cpu.gpr[4]==mesh && host_vertices==0);
    auto object_case=[&](uint32_t ra,int extent,bool expect_taken,bool occupied_ot=false,uint32_t pickup_flags=0,int z=5000,bool semi=false,int projection=256) {
        auto c=reset();c.gte_ctrl[26]=projection;c.gpr[31]=ra;c.gpr[18]=0x80180000+extent*0x60;
        word(0x800d2660,0x80190000);word(c.gpr[18]+0x2c,3);word(0x80190000+28*3,pickup_flags);
        psx_mod_write_byte(mesh+6,3);word(mesh+0x10,verts);word(mesh+0x14,list);
        word(verts,(uint16_t)-extent|uint32_t(uint16_t(-extent))<<16);word(verts+4,z);
        word(verts+8,extent|uint32_t(uint16_t(-extent))<<16);word(verts+12,z);
        word(verts+16,uint32_t(extent)<<16);word(verts+20,z);
        word(list,0x00010024);word(list+4,0x00020100);word(list+8,0);
        word(list+12,semi?0x2200001f:0x0200001f);word(list+16,0x1f00);word(list+20,0xff);
        if(occupied_ot) {
            // A sprite before the first mesh leaves the OT nonempty. Starting
            // from a loaded scene must still get a fresh, bounded clip budget.
            word(bm,1);
            ttk::near_clip_load_frame_state({0,0xffffffffu,0});
            CPUState boundary{};
            observed_hook(&boundary,0x80026164);
            assert(ttk::near_clip_frame_state().host_bytes==0xffffffffu); // wrong caller
            boundary.gpr[31]=0x800268f4;
            observed_hook(&boundary,0x80026164);
            const auto fresh=ttk::near_clip_frame_state();
            assert(fresh.first_cursor==psx_mod_read_word(ctx) && fresh.host_bytes==0);
        }
        const auto gte_before=c;
        observed_hook(&c,0x80010000);
        assert(std::memcmp(c.gte_ctrl,gte_before.gte_ctrl,sizeof c.gte_ctrl)==0);
        assert((c.gpr[4]!=mesh)==expect_taken);
        assert((host_vertices>0)==expect_taken);
        if(occupied_ot) {
            const auto frame=ttk::near_clip_frame_state();
            assert(frame.host_bytes>0);
            // Worker state restoration must retain usage; another mesh in
            // the same populated OT must not refresh an exhausted budget.
            ttk::near_clip_load_frame_state({frame.first_cursor,0xffffffffu,frame.held_frame});
            const auto count=host_vertices;c.gpr[4]=mesh;
            observed_hook(&c,0x80010000);
            assert(c.gpr[4]==mesh && host_vertices==count);
            ttk::near_clip_load_frame_state(frame);
            assert(ttk::near_clip_frame_state().host_bytes==frame.host_bytes);
        }
    };
    // D08A53: in the viewmodel layer the kick leg is drawn first, behind the
    // weapon and hands, although it is nearer the eye (farthest-first alone
    // drew the boot over the guns and hands).
    {
        live_eye=true;test_viewmodel=true;
        ttk::near_clip_load_frame_state({0,0,0,0});
        test_owner=ttk::LimbOwner::DisplayHand;object_case(0x80034dd0,100,true,false,0,900);
        const auto hand=ttk::near_clip_frame_state();
        const uint32_t base=0x80f00000+hand.host_region*128*1024,hand_end=hand.host_bytes;
        test_owner=ttk::LimbOwner::Kick;object_case(0x80034dd0,100,true,false,0,200);
        const auto both=ttk::near_clip_frame_state();
        assert(both.host_region==hand.host_region && both.host_bytes>hand_end);
        // Native HUD in slot 0 (a frame with an empty OT is discarded).
        word(ot+8,0);word(ot+12,0);
        word(bm,0x80000000u);word(ot,0x801f0000);word(ot+4,0x801f0000);word(0x801f0000,0x03000000u);
        ttk::near_clip_viewmodel_flush();
        uint32_t node=psx_mod_read_word(ot+8);
        unsigned kicks=0,hands=0;bool hand_seen=false;
        while(node) {
            assert(kicks+hands<10000);
            const uint32_t off=(node&0xffffff)-(base&0xffffff);
            const bool kick=off>=hand_end;
            if(kick) {assert(!hand_seen);++kicks;} else {hand_seen=true;++hands;}
            node=psx_mod_read_word(node)&0xffffff;
            if(node)node|=0x80000000u;
        }
        assert(kicks>0 && hands>0);
        test_owner=ttk::LimbOwner::DisplayHand;test_viewmodel=false;ttk::near_clip_load_frame_state({0,0,0,0});
        std::puts("PASS: D08A53 viewmodel layer draws the kick leg before the weapon and hands");
    }
    // D17AH: sky layers retain native painter composition while keeping
    // perspective UV/depth metadata. Adjacent callers and changed sky code
    // must remain ordinary depth-tested geometry; Vanilla never takes over.
    {
        live_eye=true;
        const char* old_painter=std::getenv("DNTTK_SKY_PAINTER");
        const std::string saved_painter=old_painter?old_painter:"";
        setenv("DNTTK_SKY_PAINTER","1",1);
        for(int hp:{256,160,92}) for(uint32_t ra:{0x80038c94u,0x80038cf0u,0x80038da8u,0x80038e44u}) {
            for(bool semi:{false,true}) {
                object_case(ra,100,true,false,0,500,semi,hp);
                assert(psx_mod_read_word(ot+8)==0); // not the deferred weapon layer
                const auto painter=host_corners;
                for(const auto& v:painter) assert(v.z>0 && v.depth<0);
                setenv("DNTTK_SKY_PAINTER","0",1);
                object_case(ra,100,true,false,0,500,semi,hp);
                assert(host_corners.size()==painter.size());
                for(size_t j=0;j<painter.size();++j) {
                    const auto& a=painter[j];const auto& b=host_corners[j];
                    assert(a.word==b.word && a.x==b.x && a.y==b.y);
                    assert(a.z==b.z && a.u==b.u && a.v==b.v && b.depth>0);
                }
                setenv("DNTTK_SKY_PAINTER","1",1);
            }
            object_case(ra+4,100,true,false,0,500,false,hp);
            for(const auto& v:host_corners) assert(v.depth>0);
        }
        const uint32_t original=psx_mod_read_word(0x80038d74);
        psx_mod_write_word(0x80038d74,original^1);++g_dirty_ram_code_gen;
        object_case(0x80038c94,100,true,false,0,500);
        for(const auto& v:host_corners) assert(v.depth>0);
        psx_mod_write_word(0x80038d74,original);++g_dirty_ram_code_gen;
        modern=false;live_eye=false;object_case(0x80038c94,100,false,false,0,500);modern=true;live_eye=true;
        if(old_painter)setenv("DNTTK_SKY_PAINTER",saved_painter.c_str(),1);else unsetenv("DNTTK_SKY_PAINTER");
        std::puts("PASS: D17AH sky painter depth, unchanged geometry/UVs, caller/identity/Vanilla guards");
    }
    // D14B: exercise real emitted mesh packets, including UV/depth metadata.
    // Display owners, Q and door legs are independent of world H; world/contact
    // owners still respond to it. No shared GTE register is changed by projection.
    {
        live_eye=true;test_viewmodel=true;
        for(auto owner:{ttk::LimbOwner::DisplayHand,ttk::LimbOwner::DisplayArm,
                       ttk::LimbOwner::Interaction,ttk::LimbOwner::Body,ttk::LimbOwner::Kick,ttk::LimbOwner::Legs,
                       ttk::LimbOwner::FlightArm}) {
            test_owner=owner;
            for(int part:{1,2,3,4,5,6,7,8,21}) for(int margin:{0,85,192}) {
                test_part=part;test_margin=margin;
                const bool fixed=owner==ttk::LimbOwner::DisplayHand || owner==ttk::LimbOwner::DisplayArm ||
                    owner==ttk::LimbOwner::Kick || owner==ttk::LimbOwner::Legs || owner==ttk::LimbOwner::FlightArm;
                object_case(0x80034dd0,100,true,false,0,500);
                const auto baseline=host_corners;assert(!baseline.empty());
                for(int h:{160,177,191,209,256,277}) {
                    object_case(0x80034dd0,100,true,false,0,500,false,h);
                    assert(host_corners.size()==baseline.size());
                    bool moved=false;
                    for(unsigned i=0;i<baseline.size();++i) {
                        const auto& a=baseline[i];const auto& b=host_corners[i];
                        assert(a.z==b.z && a.u==b.u && a.v==b.v && a.depth==b.depth);
                        moved|=a.x!=b.x || a.y!=b.y;
                        if(fixed) assert(a.word==b.word && a.x==b.x && a.y==b.y);
                    }
                    if(!fixed) assert(moved==(h!=256));
                }
            }
        }
        test_part=0x0f;test_owner=ttk::LimbOwner::DisplayHand;test_viewmodel=false;test_margin=85;
        ttk::near_clip_load_frame_state({0,0,0,0});
        std::puts("PASS: D14B/D36J4/D14H fixed display/Q/door/flight-arm projection, world/contact exclusion, UV/depth and GTE preservation at three aspects");
    }
    // D17AB: a mirror can leave the native OT empty while each arm/weapon
    // mesh queues host packets. More than four meshes must not wrap the arena
    // and overwrite the first mesh before the draw-boundary flush.
    {
        live_eye=true;test_viewmodel=true;
        ttk::near_clip_load_frame_state({0,0,0,0});
        unsigned region=0,used=0;
        std::vector<uint8_t> retained;
        uint32_t retained_base=0;
        for(unsigned i=0;i<6;++i) {
            object_case(0x80034dd0,100+i,true,false,0,500);
            const auto state=ttk::near_clip_frame_state();
            if(!i) {
                region=state.host_region;
                retained_base=0x80f00000+region*128*1024;
                for(unsigned j=0;j<state.host_bytes;++j) retained.push_back(psx_mod_read_byte(retained_base+j));
            }
            assert(state.host_region==region && state.host_bytes>used);
            for(unsigned j=0;j<retained.size();++j) assert(psx_mod_read_byte(retained_base+j)==retained[j]);
            assert(psx_mod_read_word(bm)==0 && psx_mod_read_word(ot+8)==0);
            used=state.host_bytes;
        }
        // Native HUD arrives before the deferred weapon flush.
        word(bm,0x80000000u);word(ot,0x801f0000);word(ot+4,0x801f0000);
        word(0x801f0000,0x03000000u);
        ttk::near_clip_viewmodel_flush();
        assert(psx_mod_read_word(ot)==0x801f0000 && psx_mod_read_word(ot+8));
        unsigned packets=0;uint32_t node=psx_mod_read_word(ot+8);
        while(node) {
            assert(++packets<10000);
            assert((node&0xffffff)>=((retained_base)&0xffffff));
            assert((node&0xffffff)<((retained_base+used)&0xffffff));
            assert((psx_mod_read_word(node)>>24)==9);
            node=psx_mod_read_word(node)&0xffffff;
            if(node)node|=0x80000000u;
        }
        assert(packets>=6);
        test_viewmodel=false;ttk::near_clip_load_frame_state({0,0,0,0});
        std::puts("PASS: D17AB pending viewmodel packets survive empty OT across six meshes");
    }
    // D10B: body coverage travels with real emitted packets; a fully opaque
    // body remains native. Doors use only the authenticated occluder caller.
    live_eye=false;live_third=true;duke=true;body_coverage=0.375;
    object_case(0x80034dd0,100,true);
    assert(observed_coverage==0.375f);
    body_coverage=1;object_case(0x80034dd0,100,false);
    modern=false;body_coverage=0.375;object_case(0x80034dd0,100,false);modern=true;
    duke=false;body_coverage=1;
    {
        auto c=reset();c.gpr[4]=0x80140000;c.gpr[31]=0x80032010;
        observed_hook(&c,0x8002ee50);assert(c.gpr[4]!=0x80140000);
        c.gpr[4]=0x80140000;c.gpr[31]=0x80032014;
        observed_hook(&c,0x8002ee50);assert(c.gpr[4]==0x80140000);
        c.gpr[31]=0x80032010;modern=false;
        observed_hook(&c,0x8002ee50);assert(c.gpr[4]==0x80140000);modern=true;
    }
    live_third=false;
    {
        auto c=reset();c.gpr[4]=0x80140000;c.gpr[31]=0x80032010;
        observed_hook(&c,0x8002ee50);
        assert(c.gpr[4]==0x80140000); // D10B1: native third-person prop overlap test
        live_eye=true;
        observed_hook(&c,0x8002ee50);
        assert(c.gpr[4]!=0x80140000); // Earlier first-person fix remains active
        live_eye=false;
    }
    std::puts("PASS: D10B1 native third-person occluder input preserved; first-person suppression retained");
    std::puts("PASS: D10B body packet coverage, native opaque body, solid-door caller and Vanilla gates");
    // D35D: native interaction hands use ordinary near clipping/depth, not
    // the weapon overlay. Other first-person body joints remain native.
    duke=true;
    object_case(0x80034dd0,100,false,false,0,100);
    interaction=true;object_case(0x80034dd0,100,true,false,0,100);
    // D36I: admitted contact arms retain world depth/OT ordering. They must
    // never acquire the weapon layer's negative depth or deferred slot 1.
    assert(psx_mod_read_word(ot+8)==0);
    for(const auto& v:host_corners) assert(v.depth>0 && v.z>=16);
    interaction=false;
    lower_body=true;object_case(0x80034dd0,100,true,false,0,100);
    assert(psx_mod_read_word(ot+8)==0);
    for(const auto& v:host_corners) assert(v.depth>0 && v.z>=16);
    lower_body=false;duke=false;
    // D17AM3: compact props, pickups, ladders and box tops no longer get
    // special distant depth (scene depth covers what this path leaves native).
    object_case(0x80032288,100,false); // compact static prop beyond the boundary
    object_case(0x80032288,100,true,true,0,2000); // first mesh need not see an empty OT
    object_case(0x80032288,100,true,false,0,2000); // static prop inside the boundary
    object_case(0x80033778,100,false); // dancer's articulated mesh
    object_case(0x800351f4,100,false); // actor joint
    object_case(0x80032288,400,false); // distant large scenery stays original
    object_case(0x80032288,160,false,false,0x20000000); // walk-over pickup
    object_case(0x80032288,400,false,false,0x200); // ladder
    // D17AC: the retail phone back sits inside its mounting wall. Its
    // allowance changes depth only, never packet XY, UV, perspective or OT.
    // Foreign shapes/callers, other panels, transparency, back-side viewing,
    // actors and Vanilla must not acquire the larger contact allowance.
    {
        const int xyz[10][3]={{-105,0,-136},{105,0,-136},{-105,0,136},{105,0,136},
            {-105,-395,-136},{105,-395,-136},{-105,-395,136},{105,-395,136},
            {105,-321,-136},{105,-321,136}};
        std::vector<HostCorner> reference;
        unsigned reference_slot=0;
        for(int kind=0;kind<9;++kind) {
            auto c=reset();c.gpr[31]=kind==2?0x800351f4:0x80032288;
            c.gte_ctrl[0]=0;c.gte_ctrl[1]=kind==5?uint16_t(-4096):4096;
            c.gte_ctrl[3]=kind==5?4096:uint16_t(-4096);c.gte_ctrl[4]=0;
            c.gte_ctrl[7]=1500;
            psx_mod_write_byte(mesh+6,10);word(mesh+0x10,verts);word(mesh+0x14,list);
            for(int i=0;i<10;++i) {
                word(verts+i*8,uint16_t(xyz[i][0]+(kind==1 && i==8))|uint32_t(uint16_t(xyz[i][1]))<<16);
                word(verts+i*8+4,uint16_t(xyz[i][2]));
            }
            word(list,0x0001002c);word(list+4,kind==3?0x09080705:0x06020400);
            word(list+8,0);word(list+12,(kind==4?0x22000000:0x02000000)|31);
            word(list+16,0x1f1f1f00);word(list+20,0xff);
            if(kind==6) word(ctx+0x48,0x02000000);
            if(kind==7) {duke=true;interaction=true;}
            if(kind==8) {modern=false;live_eye=false;}
            observed_hook(&c,0x80010000);
            duke=false;interaction=false;modern=true;live_eye=true;
            if(kind==8) {assert(host_corners.empty());continue;}
            assert(host_corners.size()==6);
            const char* phone_env=std::getenv("DNTTK_PHONE_BACK_DEPTH");
            const bool enabled=!(phone_env && std::string_view(phone_env)=="0");
            for(const auto& v:host_corners) {
                const float offset=kind==0 && enabled?16.0f:kind==7?0.0f:2.0f;
                assert(std::abs(v.depth-(v.z-offset))<0.02f);
                if(kind==0 && enabled) {
                    assert(v.depth<1595); // rear panel survives mounting wall
                    assert(v.depth>1580); // nearer occluder still wins
                }
            }
            unsigned slot=0;for(unsigned i=0;i<2048;++i) if(psx_mod_read_word(ot+i*8)) slot=i;
            if(kind==0) {reference=host_corners;reference_slot=slot;}
            if(kind==1) {
                assert(slot==reference_slot);
                for(unsigned i=0;i<6;++i) {
                    const auto& a=reference[i];const auto& b=host_corners[i];
                    assert(a.word==b.word && a.x==b.x && a.y==b.y && a.z==b.z && a.u==b.u && a.v==b.v);
                }
            }
        }
        std::puts("D17AC phone panel: bounded depth, unchanged raster/UV/order and exclusion guards PASS");
        // D17AL: beyond the host takeover the phone's own native packets get
        // scene depth. They must carry the same contact allowance as its host
        // pieces (16 for the rear panel, 2 for other faces), so it cannot
        // vanish into its wall at a distance and pop in at the handover.
        // Modified shapes keep 2; Vanilla keeps painter order.
        const bool phone_enabled=!(std::getenv("DNTTK_PHONE_BACK_DEPTH") && std::string_view(std::getenv("DNTTK_PHONE_BACK_DEPTH"))=="0");
        for(int kind=0;kind<3;++kind) {
            modern=kind!=2;
            auto c=reset();c.gpr[31]=0x80032288;
            c.gte_ctrl[0]=0;c.gte_ctrl[1]=4096;c.gte_ctrl[3]=uint16_t(-4096);c.gte_ctrl[4]=0;
            c.gte_ctrl[7]=4000;c.gte_ctrl[26]=1024;
            psx_mod_write_byte(mesh+6,10);word(mesh+0x10,verts);word(mesh+0x14,list);
            for(int i=0;i<10;++i) {
                word(verts+i*8,uint16_t(xyz[i][0]+(kind==1 && i==8))|uint32_t(uint16_t(xyz[i][1]))<<16);
                word(verts+i*8+4,uint16_t(xyz[i][2]));
            }
            word(list,0x0002002c);word(list+4,0x06020400);word(list+8,0);word(list+12,0x02000000|31);
            word(list+16,0x07030501);word(list+20,0);word(list+24,0x02000000|31);word(list+28,0xff);
            observed_hook(&c,0x80010000);
            assert(c.gpr[4]==mesh && host_vertices==0); // distant: native packets
            ttk::NearGte g{};g.r[0][2]=4096;g.r[1][1]=4096;g.r[2][0]=-4096;g.tr[2]=4000;g.h=1024;
            constexpr uint32_t ring=0x80160000;
            const int faces[2][4]={{0,4,2,6},{1,5,3,7}};
            float z[2][4];
            for(int f=0;f<2;++f) {
                const uint32_t at=ring+40*f;
                word(at,0x09000000);word(at+4,0x2c808080);
                for(int k=0;k<4;++k) {
                    const int i=faces[f][k];
                    const auto p=ttk::near_project(g,(int16_t)(xyz[i][0]+(kind==1 && i==8)),(int16_t)xyz[i][1],(int16_t)xyz[i][2]);
                    assert(p.safe && p.sz>=3072);
                    word(at+8+8*k,p.sxy);word(at+12+8*k,0);z[f][k]=(float)p.view[2];
                }
            }
            word(ctx,ring+80);
            CPUState close{};observed_hook(&close,0x8001fba0);
            if(kind==2) {assert(host_vertices==0);continue;}
            assert(host_vertices==8);
            for(int f=0;f<2;++f) for(int k=0;k<4;++k) {
                const auto& v=host_corners[4*f+k];
                const float offset=f==0 && kind==0 && phone_enabled?16.0f:2.0f;
                assert(v.word==psx_mod_read_word(ring+40*f+8+8*k));
                assert(std::abs(v.depth-(z[f][k]-offset))<0.02f);
            }
            for(unsigned i=0;i<2048;++i) assert(psx_mod_read_word(ot+i*8)==0);
        }
        modern=true;
        std::puts("D17AL scene-depth prop contact: native phone back 16, other prop faces 2, shape/Vanilla guards PASS");
    }
    // D17X: a warped quad meeting a floor must retain the PS1 1-2
    // (inside the prop near boundary; D17AM3 retired distant compact depth)
    // diagonal and a valid plane for each half, including per-corner UVs.
    {
        auto c=reset();c.gpr[31]=0x80032288;
        psx_mod_write_byte(mesh+6,4);word(mesh+0x10,verts);word(mesh+0x14,list);
        const int xyz[4][3]={{-100,-100,2500},{100,-100,2500},
                             {-100,100,2500},{100,100,2550}};
        for(int i=0;i<4;++i) {
            word(verts+i*8,uint16_t(xyz[i][0])|uint32_t(uint16_t(xyz[i][1]))<<16);
            word(verts+i*8+4,xyz[i][2]);
        }
        word(list,0x0001002c);word(list+4,0x03020100);
        word(list+8,0);word(list+12,0x0200001f);
        word(list+16,0x1f1f1f00);word(list+20,0xff);
        observed_hook(&c,0x80010000);assert(host_corners.size()==6);
        const char* split=std::getenv("DNTTK_WARPED_QUADS");
        const bool native=!(split && std::string_view(split)=="0");
        const int order[2][6]={{0,1,3,0,3,2},{0,1,2,2,1,3}};
        for(int i=0;i<6;++i) {
            const int source=order[native][i];const auto& v=host_corners[i];
            assert(v.z==xyz[source][2]);
            assert(v.u==(source%2?31:0) && v.v==(source>=2?31:0));
            if(native && i<3) assert(std::abs(v.depth-2498.0f)<0.01f);
        }
    }
    // D17W: a textured face and a flat face on the same corners (the level 3
    // minecart). The original paints the earlier record last, so that one
    // must win the host depth test: the other is pushed behind its plane.
    for(bool textured_first:{true,false}) {
        auto c=reset();c.gpr[31]=0x80032288;
        psx_mod_write_byte(mesh+6,3);word(mesh+0x10,verts);word(mesh+0x14,list);
        word(verts,(uint16_t)-100|uint32_t(uint16_t(-100))<<16);word(verts+4,2500);
        word(verts+8,100|uint32_t(uint16_t(-100))<<16);word(verts+12,2500);
        word(verts+16,100u<<16);word(verts+20,2500);word(verts+24,0x00405060);
        uint32_t at=list;
        for(int face=0;face<2;++face) {
            // One group per face: FT3 (16-byte record) or F3 (8 bytes, palette 0).
            const bool tex=(face==0)==textured_first;
            word(at,tex?0x00010024:0x00010020);word(at+4,0x00020100);word(at+8,0);
            if(tex) {word(at+12,0x02000000|0x1f);word(at+16,0x1f00);}
            at+=tex?20:12;
        }
        word(at,0xff);
        observed_hook(&c,0x80010000);
        assert(host_corners.size()==6);
        // Corners 0-2 belong to the first record, 3-5 to the second.
        for(int i=0;i<3;++i) {
            assert(host_corners[i].x==host_corners[3+i].x && host_corners[i].y==host_corners[3+i].y);
            assert(host_corners[i].depth<host_corners[3+i].depth);
            assert(host_corners[3+i].depth<host_corners[i].depth*1.001f);
        }
        // Flat pieces are never depth-tested: both faces share one slot and
        // the face the original paints under (the later record) goes in last, so the
        // OT draws it first.
        unsigned slots=0;uint32_t head=0;
        for(unsigned i=0;i<2048;++i) if(const uint32_t h=psx_mod_read_word(ot+i*8)) {++slots;head=h;}
        assert(slots==1);
        assert((psx_mod_read_word(head+4)>>24)==(textured_first?0x30u:0x34u));
    }
    live_eye=false;object_case(0x80032288,100,false); // Vanilla/original view
    live_eye=true;
    // Changed caller instruction must invalidate permission, even with the
    // expected return address and a previously authenticated code image.
    object_case(0x80032288,100,true,false,0,2000);
    word(0x80032280,psx_mod_read_word(0x80032280)^1);++g_dirty_ram_code_gen;
    object_case(0x80032288,100,false,false,0,2000);
    // D17AF: water tile near clip - takeover with painter depth, grid mismatch
    // and safe pass-through. Requires game code for identity(); guard rejections
    // are in water_clip_contracts(). Restore the code region XOR'd by the
    // preceding identity-failure test so identity() and water_render_identity()
    // pass for the water hook.
    word(0x80032280,psx_mod_read_word(0x80032280)^1);++g_dirty_ram_code_gen;
    {
        setenv("DNTTK_WATER_CLIP","1",1);
        constexpr uint32_t wpkt=0x80165000,wrgn=0x80165080,wstk=0x80165100;
        constexpr uint32_t wrw0=0x80165200,wrw1=0x80165220;
        auto half=[](uint32_t a,uint16_t v){psx_mod_write_byte(a,v&0xff);psx_mod_write_byte(a+1,v>>8);};
        // FT4 opaque packet: size byte=9 (10 words), command 0x2c.
        word(wpkt,9u<<24);word(wpkt+4,0x2c808080u);
        for(int i=0;i<4;++i)word(wpkt+12+i*8,0x40404040u); // UV words
        half(wpkt+14,0x0100u);half(wpkt+22,0x0019u); // CLUT, tpage
        // Region X/Y base and stack link; zero the water Y-offset field in RAM.
        word(0x800c3cd8u,0);
        half(wrgn,0);half(wrgn+2,100);          // X_base=0, Y_base=100
        word(wstk+0x90,wrgn-8);half(wstk+0x58,1200u); // near z=176, far z=1200
        // Compute expected SXY/SZ for four corners via near_project with H=256.
        // Corner (x, y, z): 0=(0,100,176) 1=(1024,100,176) 2=(0,100,1200) 3=(1024,100,1200).
        // Corner 1 saturates on X (unsafe); corner 3 is safe.
        ttk::NearGte g{};for(int i=0;i<3;++i)g.r[i][i]=4096;g.h=256;
        auto v0=ttk::near_project(g,0,100,176),v1=ttk::near_project(g,1024,100,176);
        auto v2=ttk::near_project(g,0,100,1200),v3=ttk::near_project(g,1024,100,1200);
        assert(!v1.safe && v2.safe && v3.safe); // confirm saturation
        word(wrw0+ 0,v0.sxy);word(wrw0+ 4,v0.sz); // records[0]: row0
        word(wrw0+16,v1.sxy);word(wrw0+20,v1.sz); // records[1]: row0+16
        word(wrw1+ 0,v2.sxy);word(wrw1+ 4,v2.sz); // records[2]: row1
        word(wrw1+16,v3.sxy);word(wrw1+20,v3.sz); // records[3]: row1+16
        auto wc=reset();
        wc.gpr[31]=0x8002fbb4u;wc.gpr[5]=wpkt;wc.gpr[21]=wrgn;
        wc.gpr[29]=wstk;wc.gpr[17]=wrw0;wc.gpr[18]=wrw1;wc.gpr[20]=0;wc.gpr[4]=500;
        observed_hook(&wc,0x8002bc18);
        assert(!host_corners.empty()); // takeover: corner 1 unsafe
        for(const auto& v:host_corners) assert(v.depth<0); // painter depth
        assert((psx_mod_read_word(wpkt)>>24)==0); // native packet link zeroed
        // Grid mismatch: corrupt one record SXY -> grid_reject, no host corners.
        word(wpkt,9u<<24); // restore packet header for repeated call
        word(wrw0,v0.sxy^1);
        host_corners.clear();observed_hook(&wc,0x8002bc18);
        assert(host_corners.empty());
        word(wrw0,v0.sxy); // restore
        // Safe pass-through: far tile at z=3100 (near 2076), small screen span.
        half(wstk+0x58,3100u);
        auto u0=ttk::near_project(g,0,100,2076),u1=ttk::near_project(g,1024,100,2076);
        auto u2=ttk::near_project(g,0,100,3100),u3=ttk::near_project(g,1024,100,3100);
        assert(u0.safe && u1.safe && u2.safe && u3.safe);
        word(wrw0+ 0,u0.sxy);word(wrw0+ 4,u0.sz);
        word(wrw0+16,u1.sxy);word(wrw0+20,u1.sz);
        word(wrw1+ 0,u2.sxy);word(wrw1+ 4,u2.sz);
        word(wrw1+16,u3.sxy);word(wrw1+20,u3.sz);
        word(wpkt,9u<<24);
        host_corners.clear();observed_hook(&wc,0x8002bc18);
        assert(host_corners.empty()); // safe, not oversized -> pass-through
        // D17AM4: the original flags a grid vertex 0x10 when its SZ is under
        // H/2 and skips any tile with such a corner. After each vertex is
        // stored (0x800b4d2c from 0x8002f508/5b0/65c) the stored near flags
        // of the current row, and the whole previous row (sp+0x60), are
        // cleared; other flags stay. Rows hold (x1-x0)/1024+1 vertices.
        {
            constexpr uint32_t cur=0x80165400,prev=0x80165300;
            half(wrgn+8,4096);word(wstk+0x60,prev); // five vertices per row
            auto rows=[&] {
                for(unsigned i=0;i<6;++i) {
                    word(prev+16*i+8,i==2?0x20u:0x13u);
                    word(cur+16*i+8,i==1?0x01u:0x1cu);
                }
            };
            auto flags_hook=[&](uint32_t ra,unsigned triple) {
                auto h=reset();h.gpr[31]=ra;h.gpr[29]=wstk;h.gpr[21]=wrgn;h.gpr[30]=cur;h.gpr[18]=cur+16*triple;
                observed_hook(&h,0x800b4d2c);
            };
            rows();flags_hook(0x8002f5b0,3); // vertex 4 being flagged: 0..3 stored
            for(unsigned i=0;i<6;++i) {
                assert(psx_mod_read_word(prev+16*i+8)==(i==2?0x20u:i<5?0u:0x13u));
                assert(psx_mod_read_word(cur+16*i+8)==(i==1?0x01u:i<4?0u:0x1cu));
            }
            rows();flags_hook(0x8002f50c,3); // another caller
            assert(psx_mod_read_word(prev+8)==0x13u && psx_mod_read_word(cur+8)==0x1cu);
            rows();modern=false;flags_hook(0x8002f5b0,3);modern=true;
            assert(psx_mod_read_word(prev+8)==0x13u && psx_mod_read_word(cur+8)==0x1cu);
            half(wrgn+8,0);word(wstk+0x60,0);
        }
        // A tile the original would skip (near corners behind the eye, SZ 0)
        // is clipped here with depth at its surface pushed 32 units back,
        // not painter order from its far too near slot; on a grid mismatch
        // its saturated native packet is dropped, never drawn.
        {
            half(wstk+0x58,600u); // far z=600, near z=-424 (behind the eye)
            const ttk::NearProjected q[4]={ttk::near_project(g,0,100,-424),ttk::near_project(g,1024,100,-424),
                ttk::near_project(g,0,100,600),ttk::near_project(g,1024,100,600)};
            assert(q[0].sz==0 && q[1].sz==0 && q[2].safe);
            const uint32_t rec[4]={wrw0,wrw0+16,wrw1,wrw1+16};
            for(int i=0;i<4;++i) {word(rec[i],q[i].sxy);word(rec[i]+4,q[i].sz);}
            word(wpkt,9u<<24);host_corners.clear();observed_hook(&wc,0x8002bc18);
            assert(!host_corners.empty() && (psx_mod_read_word(wpkt)>>24)==0);
            // Plane y=100 (100 units below the eye): depth scales by 132/100
            // (exactly with Corrected geometry; snapped corners move it a little).
            for(const auto& v:host_corners) assert(v.depth>0 && v.depth>v.z*1.2f &&
                (!pgxp_mesh_geometry() || std::abs(v.depth-v.z*1.32f)<v.z*0.01f));
            word(wpkt,9u<<24);word(rec[3],q[3].sxy^1);host_corners.clear();observed_hook(&wc,0x8002bc18);
            assert(host_corners.empty() && (psx_mod_read_word(wpkt)>>24)==0);
            word(wpkt,9u<<24);modern=false;host_corners.clear();observed_hook(&wc,0x8002bc18);
            assert(host_corners.empty() && (psx_mod_read_word(wpkt)>>24)==9);modern=true;
        }
        unsetenv("DNTTK_WATER_CLIP");
        std::puts("D17AF/D17AM4 water_clip: painter depth takeover, grid mismatch, safe pass-through, near-flag clearing, skipped tiles depth-tested or dropped PASS");
    }
    live_eye=false;
    std::printf("packet_digest=%016llx\n",(unsigned long long)packet_digest);
    std::puts("ttk-near-test owned packet contracts PASS");
}
// D17N: with Corrected textures, a world polygon whose corners all have exact
// projections is drawn whole instead of going to the screen-space subdivision.
// Bit 21 is cleared on one corner for that polygon only, then restored.
static void whole_polygon_contracts() {
    constexpr uint32_t ctx=0x800d67a8,buffer=0x80170000,record=0x80171000;
    constexpr uint32_t near_bit=1u<<21;
    const char* keep=std::getenv("DNTTK_WORLD_SUBDIVISION");
    const bool corrected=pgxp_mesh_textures() && !(keep && std::string_view(keep)=="1");
    auto setup=[&](bool quad,int16_t width) {
        CPUState c{};c.gpr[6]=ctx;c.gpr[14]=buffer;c.gpr[16]=record;
        c.gpr[31]=quad?0x80011ab4:0x80011894;
        psx_mod_write_word(record,quad?0x07050301:0x00050301);
        precise_words.clear();
        for(uint32_t i:{1u,3u,5u,7u}) {
            const int16_t x=(i==7?width:int16_t(i*10)),y=int16_t(i*5);
            psx_mod_write_word(buffer+8*i,uint16_t(x)|uint32_t(uint16_t(y))<<16);
            psx_mod_write_word(buffer+8*i+4,near_bit|0x1800);
            precise_words.insert(buffer+8*i);
        }
        return c;
    };
    auto flags=[&](uint32_t i){return psx_mod_read_word(buffer+8*i+4);};
    // Quad: cleared on the first corner only while its fetch runs.
    auto c=setup(true,70);near_hook(&c,0x8001160c);
    assert(flags(1)==(corrected?0x1800u:(near_bit|0x1800)));
    for(uint32_t i:{3u,5u,7u}) assert(flags(i)==(near_bit|0x1800));
    // The next fetch restores it before deciding for its own polygon.
    c.gpr[31]=0;near_hook(&c,0x8001160c);assert(flags(1)==(near_bit|0x1800));
    // Triangle with the same rules.
    c=setup(false,70);near_hook(&c,0x800114ec);
    assert(flags(1)==(corrected?0x1800u:(near_bit|0x1800)));
    // A new mesh rewrites the buffer: a pending restore must not land on it.
    psx_mod_write_word(buffer+12,0x1234);CPUState entry{};near_hook(&entry,0x80011020);
    near_hook(&c,0x800114ec);assert(flags(1)==0x1234);
    // Original subdivision is kept when any rule fails.
    auto kept=[&](bool quad,int16_t width,auto change) {
        auto k=setup(quad,width);change(k);
        near_hook(&k,quad?0x8001160c:0x800114ec);
        assert(flags(1)==(near_bit|0x1800));
        k.gpr[31]=0;near_hook(&k,0x8001160c);
    };
    kept(true,70,[&](CPUState&){psx_mod_write_word(buffer+8*5+4,0x1800);}); // already whole
    kept(true,70,[&](CPUState&){precise_words.erase(buffer+8*7);}); // no exact projection
    kept(true,1100,[](CPUState&){}); // beyond the GPU primitive width
    kept(true,70,[](CPUState& k){k.gpr[31]=0x80011894;}); // wrong caller
    kept(false,70,[](CPUState& k){k.gpr[6]=0x800d6800;}); // foreign context
    // Altered renderer code must refuse the bypass.
    const uint32_t code=psx_mod_read_word(0x80011acc);
    psx_mod_write_word(0x80011acc,code^1);++g_dirty_ram_code_gen;
    kept(true,70,[](CPUState&){});
    psx_mod_write_word(0x80011acc,code);++g_dirty_ram_code_gen;
    std::puts("ttk-near-test whole-polygon contracts PASS");
}
static void biomask_packet_contracts() {
    // Animation overrides and the mask must coexist in the same 1 MiB aperture.
    assert(psx_mod_alloc_gpu_dma_memory(320*1024,16));
    constexpr uint32_t ot=0x800d27a0,bitmap=0x800d26a0,weapon=0x801f0000,hud=0x801f0100;
    std::vector<uint32_t> colors;
    auto draw=[&](double bob,uint32_t light=0x808080){
        colors.clear();
        ttk::near_clip_load_frame_state({0,0,0,0});host_corners.clear();
        psx_mod_write_word(bitmap,0xc0000000u);
        psx_mod_write_word(ot,hud);psx_mod_write_word(ot+4,hud);psx_mod_write_word(hud,0x03000000);
        psx_mod_write_word(ot+8,weapon);psx_mod_write_word(ot+12,weapon);psx_mod_write_word(weapon,0x03000000);
        ttk::near_clip_biomask(bob,light);
        assert(psx_mod_read_word(ot)==hud && psx_mod_read_word(hud)==0x03000000);
        assert(psx_mod_read_word(ot+8)==weapon);
        uint32_t node=psx_mod_read_word(weapon)&0xffffff;unsigned n=0;
        while(node){
            assert(++n<=2400);const uint32_t p=node|0x80000000u;
            assert((psx_mod_read_word(p)>>24)==9);
            assert((psx_mod_read_word(p+4)>>24)==0x34);
            colors.push_back(psx_mod_read_word(p+4)&0xffffff);
            assert((psx_mod_read_word(p+12)>>16)==0x7fff);
            assert((psx_mod_read_word(p+24)>>16)==0x7e00);
            node=psx_mod_read_word(p)&0xffffff;
        }
        // Art revisions can simplify geometry; reject an empty/mostly lost mesh
        // without imposing the previous ribbed asset's polygon count.
        constexpr auto source_triangles=sizeof(ttk::bio_mask_mesh)/sizeof(ttk::bio_mask_mesh[0]);
        assert(n>=source_triangles/4 && n<=source_triangles && host_corners.size()==n*3);
        for(const auto& c:host_corners){assert(c.z>0 && c.depth<0);assert(c.u>=0 && c.u<=255 && c.v>=0 && c.v<=127);}
        return host_corners.front().y;
    };
    const auto allocations_before_draw=dma_allocations;
    const auto resting=draw(0),moving=draw(20);
    assert(dma_allocations==allocations_before_draw); // No late mask reservation after load.
    assert(std::abs((moving-resting)/65536.0-3.0)<.001);
    assert(draw(0)==resting);
    const auto neutral=colors;
    for(uint32_t light:{0u,0x404040u,0x2080ffu,0xffffffu}) {
        assert(draw(0,light)==resting);
        for(size_t i=0;i<colors.size();++i)for(int k=0;k<3;++k)
            assert(((colors[i]>>(8*k))&255)==std::min(255u,(((neutral[i]>>(8*k))&255)*((light>>(8*k))&255))>>7));
    }
    draw(0);assert(colors==neutral); // No tint survives the next draw/load.
    std::puts("PASS: Bio Mask native-light modulation, dark/neutral/tinted/bright, preserves geometry");
    std::puts("PASS: Bio Mask real mesh packets follow weapons, preserve HUD, carry external atlas and precise bob");
}
static void water_clip_contracts() {
    // D17AF: guard rejections verified without the game executable.
    constexpr uint32_t wpkt=0x80170000,wrgn=0x80170080,wstk=0x80170100;
    constexpr uint32_t wrw0=0x80170200,wrw1=0x80170220;
    psx_mod_write_word(wpkt,9u<<24);psx_mod_write_word(wpkt+4,0x2c808080u);
    for(int i=0;i<4;++i)psx_mod_write_word(wpkt+12+i*8,0x40404040u);
    psx_mod_write_byte(wpkt+14,0x00);psx_mod_write_byte(wpkt+15,0x01); // CLUT
    psx_mod_write_byte(wpkt+22,0x19);psx_mod_write_byte(wpkt+23,0x00); // tpage
    psx_mod_write_byte(wrgn,0);psx_mod_write_byte(wrgn+1,0);
    psx_mod_write_byte(wrgn+2,100);psx_mod_write_byte(wrgn+3,0);
    psx_mod_write_word(wstk+0x90,wrgn-8);
    psx_mod_write_byte(wstk+0x58,0xb0);psx_mod_write_byte(wstk+0x59,0x04); // z=1200
    CPUState c{};
    c.gte_ctrl[0]=c.gte_ctrl[2]=c.gte_ctrl[4]=4096;
    c.gte_ctrl[26]=256;c.gte_ctrl[29]=341;c.gte_ctrl[30]=256;
    c.gpr[5]=wpkt;c.gpr[21]=wrgn;c.gpr[29]=wstk;
    c.gpr[17]=wrw0;c.gpr[18]=wrw1;c.gpr[20]=0;c.gpr[4]=0;
    // Wrong RA: water_clip checks gpr[31]==0x8002fbb4u before water_seen.
    c.gpr[31]=0x8002fbb0u;host_corners.clear();
    observed_hook(&c,0x8002bc18);assert(host_corners.empty());
    c.gpr[31]=0x8002fbb4u;
    // DNTTK_WATER_CLIP=0 (explicitly disabled) -> guard reject.
    const char* old_wc=std::getenv("DNTTK_WATER_CLIP");
    const std::string saved_wc=old_wc?old_wc:"";
    setenv("DNTTK_WATER_CLIP","0",1);
    host_corners.clear();observed_hook(&c,0x8002bc18);assert(host_corners.empty());
    setenv("DNTTK_WATER_CLIP","1",1);
    // !modern -> guard reject.
    modern=false;host_corners.clear();observed_hook(&c,0x8002bc18);
    assert(host_corners.empty());modern=true;
    // !live_eye (widescreen_near_clip_live is always false in test) -> reject.
    live_eye=false;host_corners.clear();observed_hook(&c,0x8002bc18);
    assert(host_corners.empty());live_eye=true;
    if(old_wc)setenv("DNTTK_WATER_CLIP",saved_wc.c_str(),1);else unsetenv("DNTTK_WATER_CLIP");
    std::puts("PASS: D17AF water_clip RA mismatch, DNTTK_WATER_CLIP=0, !modern, !live_eye guards reject");
}
static void frozen_packet_contracts() {
    constexpr uint32_t ot=0x800d27a0,bitmap=0x800d26a0,weapon=0x801f0000,hud=0x801f0100;
    const auto allocations=dma_allocations;
    for(int margin:{0,85,256,427})for(unsigned page:{0x19u,0x39u,0x59u,0x79u,0x19fu}) {
        test_margin=margin;ttk::near_clip_load_frame_state({0,0,0,0});
        for(unsigned i=0;i<2048*8;i+=4)psx_mod_write_word(ot+i,0);
        psx_mod_write_word(bitmap,0xc0000000u);
        psx_mod_write_word(ot,hud);psx_mod_write_word(ot+4,hud);psx_mod_write_word(hud,0x03000000);
        psx_mod_write_word(ot+8,weapon);psx_mod_write_word(ot+12,weapon);
        psx_mod_write_word(weapon,0x09000000);psx_mod_write_word(weapon+4,0x34808080);
        psx_mod_write_word(weapon+24,page<<16);psx_mod_write_word(weapon+12,0);
        ttk::near_clip_frozen_tint();
        const auto p=psx_mod_read_word(ot+12);
        assert(p!=weapon && psx_mod_read_word(p)==(24u<<24));
        assert(psx_mod_read_word(p+20)==((page&~0x60u)<<16));
        assert(psx_mod_read_word(p+88)==(page<<16));
        assert(psx_mod_read_word(p+32)==0x2a400808u && psx_mod_read_word(p+52)==0x2a400808u);
        assert(int16_t(psx_mod_read_word(p+36))==-256-margin);
        assert(int16_t(psx_mod_read_word(p+60))==256+margin);
        assert(psx_mod_read_word(ot)==hud && psx_mod_read_word(hud)==0x03000000);
        assert((psx_mod_read_word(weapon)&0xffffff)==(p&0xffffff));
    }
    test_margin=85;assert(dma_allocations==allocations);
    std::puts("PASS: D35J5 tint packet page restoration, all blend modes, widescreen and HUD ordering");
}
int main(int argc,char** argv) {
    // A load-first session must own its world and mask packet arenas before
    // savestate restore can import any unclaimed allocation tail. Animation
    // gets the remaining 320 KiB below, without a duplicate mask allocation.
    assert(dma_allocations==2);
    assert(dma_next==0x80f00000u+(512u+188u)*1024u+16u);
    ttk::NearGte g{};
    for(int i=0;i<3;++i) g.r[i][i]=4096;
    g.h=256;g.fc[0]=16*200;g.fc[1]=0;g.fc[2]=16*50;
    // Ordinary vertex: q = 256/1000 in 16.16, SX = floor(100*q) = 25, SY = 12.
    auto a=ttk::near_project(g,100,50,1000);
    assert(a.safe && a.sz==1000 && sx(a.sxy)==25 && sy(a.sxy)==12);
    // Divide saturation (2*SZ <= H) and a vertex behind the eye are unsafe.
    assert(!ttk::near_project(g,10,10,128).safe);
    assert(!ttk::near_project(g,10,10,-500).safe);
    assert(ttk::near_project(g,10,10,-500).sz==0);
    assert(ttk::near_project(g,10,10,129).safe);
    // Far off to the side: exact GTE value saturates at -0x400/0x3ff, so unsafe.
    auto side=ttk::near_project(g,6000,0,1000);
    assert(!side.safe && sx(side.sxy)==0x3ff);
    // Translation and view position.
    g.tr[2]=2000;auto t=ttk::near_project(g,0,0,0);
    assert(t.safe && t.sz==2000 && t.view[2]==2000);
    // DPCS: IR0 0 keeps the color, 4096 reaches the far color (FC/16), code byte kept.
    assert(ttk::near_dpcs(g,0x34102030u,0)==0x34102030u);
    const uint32_t f=ttk::near_dpcs(g,0x34102030u,4096);
    assert((f&0xff)==200 && ((f>>8)&0xff)==0 && ((f>>16)&0xff)==50 && (f>>24)==0x34);
    // A floor and a shelf one unit apart must keep their depth order even
    // when each mesh snaps different corners to integer screen pixels.
    // Plane y+z=2000, then a parallel surface nearer the eye by one unit.
    const double pa[3]={-500,500,1500},pb[3]={500,500,1500},pc[3]={0,1000,1000};
    const double qa[3]={-500,499,1500},qb[3]={500,499,1500},qc[3]={0,999,1000};
    const auto floor=ttk::near_depth_plane(pa,pb,pc),shelf=ttk::near_depth_plane(qa,qb,qc);
    g.ofx=0;g.ofy=0;
    for(int y=80;y<256;++y) {
        const double expected=2000.0/(1+y/256.0);
        const double z=ttk::near_raster_depth(floor,g,0,y,1500);
        const double front=ttk::near_raster_depth(shelf,g,0,y,1500);
        assert(std::abs(z-expected)<1e-9 && front<z);
    }
    // Reciprocal depth is affine in raster space: different subdivisions
    // produce the same interior value, even after independently snapped edges.
    const double ys[3]={85,86,255};
    double q=0;
    for(int i=0;i<3;++i) q+=(1.0/3)/ttk::near_raster_depth(floor,g,0,ys[i],1500);
    const double center=ttk::near_raster_depth(floor,g,0,(85+86+255)/3.0,1500);
    assert(std::abs(1/q-center)<1e-9);
    // Degenerate, near-plane and horizon cases cannot create invalid depth.
    const auto degenerate=ttk::near_depth_plane(pa,pa,pc);
    assert(ttk::near_raster_depth(degenerate,g,0,100,1500)==1500);
    assert(ttk::near_raster_depth(floor,g,0,-256,1500)==1500);
    assert(ttk::near_raster_depth(floor,g,0,-255.99,1500)==1500);
    // Translation of the projection center leaves the same physical ray.
    g.ofx=123*65536;g.ofy=42*65536;
    assert(std::abs(ttk::near_raster_depth(floor,g,123,142,1500)-2000.0/(1+100/256.0))<1e-9);
    const bool unified_run=std::getenv("DNTTK_UNIFIED_GEOMETRY") && std::string_view(std::getenv("DNTTK_UNIFIED_GEOMETRY"))=="1";
    if(argc==2) {packet_contracts(argv[1]);if(!unified_run) whole_polygon_contracts();}
    biomask_packet_contracts();
    frozen_packet_contracts();
    water_clip_contracts();
    std::puts("ttk-near-test PASS");
}
