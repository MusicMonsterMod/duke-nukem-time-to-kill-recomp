// D17U2: the loading screen's radiation logo as a mesh of our own.
//
// The original draws the logo inside the loading image (0x80025554: a GTE
// model, model 0x800bdeb4, through the model renderer 0x80010000, turned by
// the angle 0x800beaf8 plus 5 a field), so it turns only when the guest draws:
// 10 images a second between demo scenes, 30 in level loads, and it stops
// whenever the guest stops drawing for a CD read (measured 58-333 ms stalls,
// two to four a load). In Modernized with the OpenGL presenter the game's
// model draw is left out (a native entry for 0x80010000 that returns at once
// when called from the logo routine, return 0x80025654) and the presenter
// draws our own closed mesh (loading_logo_mesh.h, built by
// recomp/assets/models/loading_logo/build_logo.py) on every present that shows
// a loading picture, turned by host time at the original's speed (5 angle
// units of 4096 a field at 59.94 fields a second) with the original's camera
// (distance 3072, screen distance 386 over 240 lines). Vanilla, Classic and
// DNTTK_LOADING_LOGO=original (developer) keep the game's logo.
#include "loading_logo.h"
#include "loading_logo_mesh.h"
#include "ttk_loading_logo.h"
#include "cpu_state.h"
#include "dirty_ram_interp.h"
#include "gpu.h"
#include "mod_plugins.h"
#include "pc_input.h"
#include "live_env.h"
#include "screen_flash.h"
#include "psx_sdl.h"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>
#include <vector>

namespace ttk {
namespace {
constexpr uint32_t model_draw=0x80010000u, logo_return=0x80025654u;
constexpr double turn_per_second=5.0*59.94/4096.0;   // the original: 5 units of 4096 a field
std::atomic<uint64_t> asked_at{0};                    // performance counter of the presenter's last ask
std::atomic<bool> live_loading{false};                // the last live flip showed a loading image
bool drawn_since_flip=false;                          // emulation thread
std::atomic<uint64_t> draws{0}, skips{0}, declined{0};
struct TraceEntry {double t; float angle;};
TraceEntry trace_ring[256]; std::atomic<uint32_t> trace_n{0};
std::mutex json_mutex;

bool original_wanted() {
    static const bool v=[]{const char* t=std::getenv("DNTTK_LOADING_LOGO");return t && !std::strcmp(t,"original");}();
    return v;
}
bool hidden_wanted() {   // developer: the game's logo left out, ours not drawn (the bare picture)
    static const bool v=[]{const char* t=std::getenv("DNTTK_LOADING_LOGO");return t && !std::strcmp(t,"hidden");}();
    return v;
}
bool profile_on() {return !original_wanted() && input_modernized() && !ttk_world_classic();}

// The game's model draw, left out when called from the logo routine while the
// presenter draws ours (live images and replay redraws alike).
// Live calls only: the redraw workers are other processes (their host state
// is stale); a loading redraw leaves the routine out by its job's flag.
int model_draw_entry(CPUState* cpu,uint32_t) {
    if(cpu->gpr[31]!=logo_return || psx_mod_replay_active()) return 0;
    if(!loading_logo_host()) {declined.fetch_add(1,std::memory_order_relaxed);return 0;}
    skips.fetch_add(1,std::memory_order_relaxed);
    // The widescreen classifier (gte_game_mode) keeps a screen wide while the
    // GTE projects; the logo was the loading screen's only projection, so the
    // screen went 4:3 within 45 fields without it. Note the projection.
    psx_ws_note_gte_project(3);
    cpu->pc=cpu->gpr[31];
    return 1;
}

// Vertices with their face normals, built once.
const std::vector<float>& vertices() {
    static const std::vector<float> v=[]{
        std::vector<float> out;
        out.reserve(std::size(loading_logo_mesh)*3*TTK_LOADING_LOGO_FLOATS);
        for(const auto& t:loading_logo_mesh) {
            const auto& a=t.v[0];const auto& b=t.v[1];const auto& c=t.v[2];
            const float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
            float n[3]={uy*vz-uz*vy,uz*vx-ux*vz,ux*vy-uy*vx};
            const float l=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
            for(float& k:n) k=l>0 ? k/l : 0;
            const auto& r=loading_logo_regions[t.region];
            for(const auto& q:t.v) {
                const float w[TTK_LOADING_LOGO_FLOATS]={q.x,q.y,q.z,n[0],n[1],n[2],q.u,q.v,
                    (float)r[0],(float)r[1],(float)(r[0]+r[2]),(float)(r[1]+r[3])};
                out.insert(out.end(),w,w+TTK_LOADING_LOGO_FLOATS);
            }
        }
        return out;
    }();
    return v;
}
}  // namespace

bool loading_logo_host() {
    if(!profile_on()) return false;
    const uint64_t a=asked_at.load(std::memory_order_relaxed);
    return a && SDL_GetPerformanceCounter()-a<SDL_GetPerformanceFrequency()/4;   // asked within 250 ms
}
void loading_logo_activate() {
    if(!dirty_ram_register_native_function(model_draw,model_draw_entry))
        std::fprintf(stderr,"ttk: loading logo: the model draw entry was refused (the game draws its own logo)\n");
}
void loading_logo_image_drawn() {drawn_since_flip=true;}
bool loading_logo_flip() {const bool d=drawn_since_flip;live_loading.store(d,std::memory_order_relaxed);drawn_since_flip=false;return d;}
bool loading_logo_shows(int slot) {return slot>=1 ? replay_slot_loading(slot) : slot!=-3 && live_loading.load(std::memory_order_relaxed);}

const char* loading_logo_json() {
    std::lock_guard<std::mutex> lock(json_mutex);
    static char b[8192];
    const uint64_t f=SDL_GetPerformanceFrequency(),a=asked_at.load();
    int n=std::snprintf(b,sizeof b,"{\"host\":%s,\"profile\":%s,\"asked_ms\":%.1f,\"live_loading\":%s,\"draws\":%llu,\"skips\":%llu,\"declined\":%llu,\"triangles\":%zu,\"trace\":\"",
        loading_logo_host()?"true":"false",profile_on()?"true":"false",a ? (double)(SDL_GetPerformanceCounter()-a)*1000.0/(double)f : -1.0,
        live_loading.load()?"true":"false",(unsigned long long)draws.load(),(unsigned long long)skips.load(),(unsigned long long)declined.load(),std::size(loading_logo_mesh));
    const uint32_t end=trace_n.load(),first=end>128 ? end-128 : 0;
    for(uint32_t i=first;i<end && n<(int)sizeof b-48;++i) {
        const TraceEntry& e=trace_ring[i%256];
        n+=std::snprintf(b+n,sizeof b-n,"%s%.6f/%.3f",i>first?" ":"",e.t,e.angle);
    }
    std::snprintf(b+n,sizeof b-n,"\"}");
    return b;
}
}  // namespace ttk

extern "C" int ttk_loading_logo_view(int slot,TtkLoadingLogoView* v) {
    using namespace ttk;
    const uint64_t now=SDL_GetPerformanceCounter();
    asked_at.store(now ? now : 1,std::memory_order_relaxed);
    if(!profile_on() || slot==-3 || hidden_wanted()) return 0;
    // D19AM: over a held picture (the title's, screen_fade_under) only when
    // the held picture was a loading image's (the presenter keeps it without
    // the logo); otherwise when the present shows a loading image.
    bool kept_loading=false;
    if(screen_fade_showing_kept(kept_loading) ? !kept_loading : !loading_logo_shows(slot)) return 0;
    const double t=(double)now/(double)SDL_GetPerformanceFrequency();
    const double turns=std::fmod(t*turn_per_second,1.0);
    const double ang=turns*2.0*M_PI;
    const float c=(float)std::cos(ang),s=(float)std::sin(ang);
    // The original's direction: the right edge comes toward the viewer as the face turns away.
    const float rot[9]={c,0,-s, 0,1,0, s,0,c};
    std::memcpy(v->rot,rot,sizeof rot);
    v->distance=3072.0f;
    v->focal=386.0f/240.0f;
    v->cx=0.5f; v->cy=0.515f;
    const float l[3]={-0.45f,0.55f,0.70f},ll=std::sqrt(l[0]*l[0]+l[1]*l[1]+l[2]*l[2]);
    for(int k=0;k<3;++k) v->light[k]=l[k]/ll;
    v->ambient=0.30f; v->diffuse=0.95f;
    const auto& verts=vertices();
    v->verts=verts.data(); v->nverts=(int)(verts.size()/TTK_LOADING_LOGO_FLOATS); v->mesh_gen=1;
    v->atlas=loading_logo_atlas; v->atlas_w=loading_logo_atlas_w; v->atlas_h=loading_logo_atlas_h;
    const uint32_t i=trace_n.load(std::memory_order_relaxed);
    trace_ring[i%256]={t,(float)(turns*4096.0)};
    trace_n.store(i+1,std::memory_order_relaxed);
    draws.fetch_add(1,std::memory_order_relaxed);
    return 1;
}
