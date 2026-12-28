// D74: the belfry bells toll when shot, and swing. Modernized only (Vanilla
// never runs it). Note 667.
//
// The bells: HOLY TERROR's belfry (level 8, room 59) hangs three bells in a
// row, and room 42 a fourth. Each is prop type 148, one 46-vertex model: the
// bell (body y -281..828, mouth 1200 across) under its wooden headstock (a
// beam along model x, y -638..-275, 2040 long), with its clapper a separate
// prop (type 486, 24 vertices, y -576..576) hanging 196 units below the
// bell's origin. They are found by their models, not by level or room, so
// the same bells anywhere ring the same way.
//
// A strike: every round's sweep (0x8006dd2c, a0 the round: +0x14 where it
// was, +0x04 where it is now, +2 its room, +0 its hit-test word, +0x30 its
// kind) whose segment passes near a bell is asked again through the game's
// own segment query (0x8006d980 under the aim identity, weapon_aim.cpp
// round_segment_query): the object it stops at is the bell or its clapper
// exactly when the round itself will hit it. A round whose line meets the
// wooden headstock before the bell's body knocks on wood: only the game's
// own impact.
// Strength by kind (the projectile type byte +0x30):
//   Desert Eagle 0 and shotgun 1: 0.9 (the shotgun's pellets of one blast
//   count once); buffalo rifle 6: 1.0; Gatling 7: 0.35 a round; knife 16:
//   0.7, axe 17: 0.9, crossbow 18: 0.6 (a heavier, lower ping); a rocket's
//   direct hit (RPG 8, incendiary 28): 1.0 and no ping.
// Everything else is silent: the energy weapon, the Laser Gatling, the
// freezer, flames and every blast (pipe bomb, grenade, Dynamite, a rocket's
// splash). The ring state and voices are bell_audio.cpp.
//
// The swing: each bell is a damped pendulum about its headstock's axle
// (period 2.2 s, settling in a few seconds), pushed by each strike along the
// round's travel; the clapper hangs from the crown and follows a beat behind
// (its own pendulum pulled toward the bell's angle). Only the drawn matrix
// changes (0x800292a0 entry inside the kind-1 object draw 0x80031d10, before
// the frame replay records it): the objects, their hit boxes and the round
// tests are untouched. The pose advances once a game frame (counter
// 0x800bcba4) and reaches the redraw workers in the render state.
// Developer: DNTTK_BELLS=0 off, DNTTK_BELL_SWING=0 no swing,
// DNTTK_BELL_TRACE=1 strikes, scans and draws (bell_audio.cpp has the rest),
// DNTTK_BELL_TRACE=2 also a line for every round sweep.
#include "psx_replay_local.h"
#include "belfry_bells.h"
#include "bell_audio.h"
#include "code_identity.h"
#include "modern_controls.h"
#include "pc_input.h"
#include "weapon_aim.h"
#include "mod_plugins.h"
#include "ttk_register.h"
#include "cpu_state.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" {extern PSX_RL int g_ls_mode,g_psx_call_bail;extern PSX_RL uint32_t g_dirty_ram_code_gen;}

namespace ttk {
namespace {
constexpr uint32_t player=0x800d7198u,camera=0x800d6eb0u,frame_counter=0x800bcba4u;
constexpr uint32_t pool=0x800da978u,pool_end=0x800dcd78u;
constexpr uint32_t sweep_round=0x8006efc0u,sweep_rocket=0x8007067cu,sweep_other=0x8006dec4u;
constexpr double pi=3.14159265358979;
// The bell model's axle (the headstock beam's middle) and the clapper's top.
constexpr double bell_pivot_y=-456,clapper_top_y=-576;
constexpr double reach=1500;   // a segment this close to a bell's middle is asked

struct Guard {uint32_t address,size;const char* digest;};
const Guard guards[]={
    {0x8006dd2c,0x8c,"3bc3a2a3a46d0db8b85231ccaad220f76a63c9f1777cb72e509b97979783e681"},   // the round sweep
    {0x80031d10,0x40,"7d4ba42c80395d03092200a190cf027c16d98ea03decd8ee5461767b361e4649"},   // the kind-1 object draw
};
PSX_RL_OBJ std::array<std::vector<uint32_t>,2> guard_words;

struct Bell {
    uint32_t obj=0,clapper=0;
    int room=0;
    double p[3]{},clap_p[3]{};
    double semitones=0;
    double axle[2]={1,0};
    double angle=0,vel=0,clap=0,clap_vel=0;
    uint32_t shotgun_at=0xffffffffu;
};
Bell bells[bell_max];
int nbells=0;
uint32_t scan_loads=~0u,scan_counter=0,step_counter=0;
bool scanned=false;
PSX_RL_OBJ BellView live_view{};
PSX_RL_COPY(live_view)
PSX_RL uint32_t drawing=0;           // the bell or clapper inside its draw
PSX_RL_COPY(drawing)
struct Hit {uint32_t round,counter;int bell;};
Hit recent[16]{};int recent_next=0;
unsigned scans=0,queries=0,hits=0,knocks=0,silent=0,refused=0,posed=0;

bool enabled() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_BELLS");return !(t && !std::strcmp(t,"0"));}();
    return on;
}
bool swing_enabled() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_BELL_SWING");return !(t && !std::strcmp(t,"0"));}();
    return on;
}
bool trace() {static const bool t=std::getenv("DNTTK_BELL_TRACE")!=nullptr;return t;}
bool identity_ok() {
    static PSX_RL IdentityMemo memo;
    const uint64_t frame=input_host_frame();
    if(!memo.valid(frame,g_dirty_ram_code_gen)) memo.set(frame,g_dirty_ram_code_gen,code_identity(guards,guard_words));
    return memo.ok;
}
bool ram(uint32_t a,uint32_t n) {return a>=0x80010000u && a+n<=0x80200000u && !(a&3);}
// The models: first and last vertices and the vertex count.
bool model_is(uint32_t o,unsigned count,uint32_t first,uint16_t first_z,uint32_t last,uint16_t last_z) {
    const uint32_t mesh=psx_mod_read_word(o+0x44);
    if(!ram(mesh,0x18) || psx_mod_read_byte(mesh+6)!=count) return false;
    const uint32_t vp=psx_mod_read_word(mesh+0x10);
    if(!ram(vp,8*count)) return false;
    return psx_mod_read_word(vp)==first && psx_mod_read_half(vp+4)==first_z &&
           psx_mod_read_word(vp+8*(count-1))==last && psx_mod_read_half(vp+8*(count-1)+4)==last_z;
}
bool bell_model(uint32_t o) {return model_is(o,46,0xfee70174u,0xff2bu,0x033c0005u,0xfc8du);}      // (372,-281,-213) .. (5,828,-883)
bool clapper_model(uint32_t o) {return model_is(o,24,0xfdc00034u,0x0003u,0x01ff0000u,0xff62u);}   // (52,-576,3) .. (0,511,-158)

void read_pos(uint32_t o,double* p) {for(int k=0;k<3;++k) p[k]=(int32_t)psx_mod_read_word(o+4+4*k);}

// The room lists (table *0x800da454, 88 bytes a room, heads +0x48 and +0x4c).
void scan() {
    ++scans;
    Bell found[bell_max];int n=0;
    std::vector<std::pair<uint32_t,int>> clappers;
    const uint32_t table=psx_mod_read_word(0x800da454u),rooms=psx_mod_read_word(0x800da47cu);
    if(rooms && rooms<=256 && ram(table,rooms*88)) {
        for(uint32_t r=0;r<rooms;++r) for(uint32_t head:{0x48u,0x4cu}) {
            uint32_t node=psx_mod_read_word(table+88*r+head);
            for(unsigned guard=0;node && guard<1024;++guard) {
                if(!ram(node,12)) break;
                const uint32_t o=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
                if(!ram(o,0x60)) continue;
                if(bell_model(o)) {
                    bool dup=false;for(int i=0;i<n;++i) dup|=found[i].obj==o;
                    if(!dup && n<bell_max) {found[n].obj=o;found[n].room=int(r);read_pos(o,found[n].p);++n;}
                } else if(clapper_model(o)) {
                    bool dup=false;for(auto& c:clappers) dup|=c.first==o;
                    if(!dup) clappers.push_back({o,int(r)});
                }
            }
        }
    }
    // Each clapper hangs under the bell straight above it.
    for(auto& c:clappers) {
        double cp[3];read_pos(c.first,cp);
        for(int i=0;i<n;++i) if(std::fabs(cp[0]-found[i].p[0])<64 && std::fabs(cp[2]-found[i].p[2])<64 && cp[1]>found[i].p[1] && cp[1]-found[i].p[1]<512) {
            found[i].clapper=c.first;std::copy(cp,cp+3,found[i].clap_p);
        }
    }
    // Pitch: the bells of one room, in order along their row (the axis they
    // spread on, from its low end), take C, D sharp and F (the toll's own
    // note): -5, -2 and 0 semitones; a bell alone keeps F.
    for(int i=0;i<n;++i) {
        int group[bell_max],g=0;
        for(int j=0;j<n;++j) if(found[j].room==found[i].room) group[g++]=j;
        if(g<2) {found[i].semitones=0;continue;}
        double lo[2]={1e18,1e18},hi[2]={-1e18,-1e18};
        for(int k=0;k<g;++k) for(int a=0;a<2;++a) {lo[a]=std::min(lo[a],found[group[k]].p[2*a]);hi[a]=std::max(hi[a],found[group[k]].p[2*a]);}
        const int axis=hi[0]-lo[0]>=hi[1]-lo[1]?0:2;
        int rank=0;for(int k=0;k<g;++k) rank+=found[group[k]].p[axis]<found[i].p[axis];
        static const double notes[]={-5,-2,0};
        found[i].semitones=notes[std::min(rank,2)];
    }
    // Keep each surviving bell's swing; a different set starts quiet.
    bool same=n==nbells;
    for(int i=0;same && i<n;++i) same=found[i].obj==bells[i].obj && found[i].clapper==bells[i].clapper;
    if(same) {for(int i=0;i<n;++i) {std::copy(found[i].p,found[i].p+3,bells[i].p);std::copy(found[i].clap_p,found[i].clap_p+3,bells[i].clap_p);bells[i].semitones=found[i].semitones;}}
    else {
        if(nbells) bell_audio_forget();
        for(int i=0;i<bell_max;++i) bells[i]=i<n?found[i]:Bell{};
        nbells=n;
        if(trace()) for(int i=0;i<n;++i) std::fprintf(stderr,"[bells] bell %d obj=%08x room=%d at %.0f,%.0f,%.0f clapper=%08x semitones=%.0f\n",
                                                      i,bells[i].obj,bells[i].room,bells[i].p[0],bells[i].p[1],bells[i].p[2],bells[i].clapper,bells[i].semitones);
    }
}

void publish() {
    BellView v{};
    for(int i=0;i<nbells && v.n+2<=16;++i) {
        const Bell& b=bells[i];
        if(!swing_enabled()) continue;
        if(std::fabs(b.angle)<1e-4 && std::fabs(b.clap)<1e-4) continue;
        BellView::Entry e{};e.obj=b.obj;e.angle=float(b.angle);e.axle[0]=float(b.axle[0]);e.axle[1]=float(b.axle[1]);e.pivot_y=float(bell_pivot_y);
        v.e[v.n++]=e;
        if(b.clapper) {
            // The hang point (the clapper's top) turns with the bell about its axle.
            const double a[3]={b.clap_p[0],b.clap_p[1]+clapper_top_y,b.clap_p[2]};
            const double P[3]={b.p[0],b.p[1]+bell_pivot_y,b.p[2]};
            const double c=std::cos(b.angle),s=std::sin(b.angle);
            // Rotation about the level axle u=(ux,0,uz): Rodrigues on d=a-P.
            const double ux=b.axle[0],uz=b.axle[1],d[3]={a[0]-P[0],a[1]-P[1],a[2]-P[2]};
            const double cr[3]={0*d[2]-uz*d[1],uz*d[0]-ux*d[2],ux*d[1]-0*d[0]};
            const double dot=ux*d[0]+uz*d[2];
            const double u[3]={ux,0,uz};
            BellView::Entry k{};k.obj=b.clapper;k.angle=float(b.clap);k.axle[0]=e.axle[0];k.axle[1]=e.axle[1];k.pivot_y=float(clapper_top_y);
            for(int j=0;j<3;++j) k.shift[j]=float(d[j]*c+cr[j]*s+u[j]*dot*(1-c)-d[j]);
            v.e[v.n++]=k;
        }
    }
    live_view=v;
}

// Once a game frame (Duke's update, live frames only).
void step(double dt) {
    // The bell: about 2.2 s a swing, settling over a few seconds; the clapper
    // a little quicker, pulled toward the bell's angle, so it trails a beat.
    const double w=2*pi/2.2,damp=0.9,wc=2*pi/1.4,dampc=1.6;
    for(int i=0;i<nbells;++i) {
        Bell& b=bells[i];
        b.vel+=(-w*w*b.angle-damp*b.vel)*dt;b.angle+=b.vel*dt;
        b.clap_vel+=(-wc*wc*(b.clap-b.angle)-dampc*b.clap_vel)*dt;b.clap+=b.clap_vel*dt;
        const double cap=10*pi/180;
        b.angle=std::clamp(b.angle,-cap,cap);b.clap=std::clamp(b.clap,-2*cap,2*cap);
        if(std::fabs(b.angle)<1e-5 && std::fabs(b.vel)<1e-5) b.angle=b.vel=0;
        if(std::fabs(b.clap)<1e-5 && std::fabs(b.clap_vel)<1e-5) b.clap=b.clap_vel=0;
    }
}

void update(CPUState* cpu,uint32_t) {
    if(cpu->gpr[4]!=player || psx_mod_replay_active() || g_ls_mode || g_psx_call_bail) return;
    if(!enabled() || !input_modernized()) {if(nbells) {nbells=0;bell_audio_forget();}live_view.n=0;scanned=false;return;}
    const uint32_t counter=psx_mod_read_word(frame_counter),loads=psx_mod_savestate_loads();
    if(!scanned || loads!=scan_loads || counter-scan_counter>=30) {
        if(loads!=scan_loads) {for(int i=0;i<bell_max;++i) {bells[i].angle=bells[i].vel=bells[i].clap=bells[i].clap_vel=0;}}
        scan();scanned=true;scan_loads=loads;scan_counter=counter;step_counter=counter;
    }
    // The ear: Duke; left and right: the view's (the camera matrix's first row).
    const double rx=(int16_t)psx_mod_read_half(camera+0),rz=(int16_t)psx_mod_read_half(camera+4);
    bell_listener((int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12),rx,rz);
    const uint32_t frames=std::min<uint32_t>(counter-step_counter,4);step_counter=counter;
    for(uint32_t f=0;f<frames;++f) for(int s=0;s<4;++s) step(1.0/120);
    publish();
}

// What the round's line meets first, in the bell's own frame (the game's
// test is the model's box, so its hit point is the box's face): the body (an
// octagonal bell, radius 426 at its shoulder y -281, 560 at -122, 694 at 640
// and 888 at the lip, 828) or the headstock (|x| 1020 along the axle, |z|
// 213, y -638..-275). Neither (a corner of the box): the body below the
// shoulder, the headstock above it.
bool headstock_first(const Bell& b,const double* from,const double* to) {
    double d[3]={to[0]-from[0],to[1]-from[1],to[2]-from[2]};
    const double len=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
    if(len<1) return false;
    for(double& x:d) x/=len;
    const double ax=b.axle[0],az=b.axle[1];
    // From 2500 units before the bell's middle to 2500 past, along the line.
    const double c[3]={b.p[0],b.p[1]+100,b.p[2]};
    const double along=(c[0]-from[0])*d[0]+(c[1]-from[1])*d[1]+(c[2]-from[2])*d[2];
    double best=1e18,best_y=0;
    for(double t=along-2500;t<=along+2500;t+=8) {
        const double q[3]={from[0]+d[0]*t-b.p[0],from[1]+d[1]*t-b.p[1],from[2]+d[2]*t-b.p[2]};
        const double lx=q[0]*ax+q[2]*az,lz=-q[0]*az+q[2]*ax,y=q[1];
        if(std::fabs(lx)<=1020 && std::fabs(lz)<=213 && y>=-638 && y<=-275) return true;
        if(y>=-281 && y<=828) {
            const double r=y<-122?426+(y+281)*(560-426)/159.0:y<640?560+(y+122)*(694-560)/762.0:694+(y-640)*(888-694)/188.0;
            const double radial=std::hypot(lx,lz);
            if(radial<=r) return false;
            if(radial-r<best) {best=radial-r;best_y=y;}
        } else {
            const double gap=y<-281?std::max(0.0,std::fabs(lz)-213)+std::max(0.0,-638-y):y-828;
            if(gap<best) {best=gap;best_y=y;}
        }
    }
    return best_y<-281;
}

double segment_distance(const double* a,const double* b,const double* c) {
    double d[3],e[3];for(int k=0;k<3;++k) {d[k]=b[k]-a[k];e[k]=c[k]-a[k];}
    const double dd=d[0]*d[0]+d[1]*d[1]+d[2]*d[2];
    const double t=dd>0?std::clamp((e[0]*d[0]+e[1]*d[1]+e[2]*d[2])/dd,0.0,1.0):0.0;
    double q=0;for(int k=0;k<3;++k) {const double x=e[k]-t*d[k];q+=x*x;}
    return std::sqrt(q);
}

void sweep(CPUState* cpu,uint32_t) {
    if(!nbells || psx_mod_replay_active() || g_ls_mode || g_psx_call_bail || !enabled() || !input_modernized()) return;
    const uint32_t r=cpu->gpr[4],ra=cpu->gpr[31];
    static const bool every=[]{const char* t=std::getenv("DNTTK_BELL_TRACE");return t && !std::strcmp(t,"2");}();
    if(every) std::fprintf(stderr,"[bells] sweep r=%08x ra=%08x kind=%u at %d,%d,%d\n",r,ra,psx_mod_read_byte(r+0x30),(int32_t)psx_mod_read_word(r+4),(int32_t)psx_mod_read_word(r+8),(int32_t)psx_mod_read_word(r+12));
    if(r<pool || r>=pool_end || (r-pool)%0x60u) return;
    if(ra!=sweep_round && ra!=sweep_rocket && ra!=sweep_other) return;
    const uint8_t kind=psx_mod_read_byte(r+0x30);
    double s=0;BellPing ping=bell_ping_light;
    switch(kind) {
    case 0: case 1: s=0.9;break;
    case 6: s=1.0;break;
    case 7: s=0.35;break;
    case 16: s=0.7;ping=bell_ping_heavy;break;
    case 17: s=0.9;ping=bell_ping_heavy;break;
    case 18: s=0.6;ping=bell_ping_heavy;break;
    case 8: case 28: s=1.0;ping=bell_ping_none;break;
    default: break;   // energy, laser, freezer, flames, thrown bombs: silent
    }
    double from[3],to[3];
    for(int k=0;k<3;++k) {from[k]=(int32_t)psx_mod_read_word(r+0x14+4*k);to[k]=(int32_t)psx_mod_read_word(r+4+4*k);}
    bool near=false;
    for(int i=0;i<nbells && !near;++i) {const double c[3]={bells[i].p[0],bells[i].p[1]+200,bells[i].p[2]};near=segment_distance(from,to,c)<reach;}
    if(!near) return;
    if(s==0) {
        static uint32_t last=0;
        if(r!=last) {++silent;last=r;if(trace()) std::fprintf(stderr,"[bells] silent kind=%u near a bell\n",kind);}
        return;
    }
    if(!identity_ok()) {++refused;return;}
    double hit[3];int got=0;uint32_t actor=0;
    ++queries;
    if(!round_segment_query(cpu,from,to,hit,got,cpu->gpr[5],psx_mod_read_half(r),(int16_t)psx_mod_read_half(r+2),&actor) || got!=2) return;
    int id=-1;bool clapper=false;
    for(int i=0;i<nbells;++i) {if(actor==bells[i].obj) id=i;else if(actor==bells[i].clapper) {id=i;clapper=true;}}
    if(id<0) return;
    Bell& b=bells[id];
    const uint32_t counter=psx_mod_read_word(frame_counter);
    for(const Hit& h:recent) if(h.round==r && h.bell==id && counter-h.counter<10) return;   // the same round again
    recent[recent_next]={r,counter,id};recent_next=(recent_next+1)%16;
    if(!clapper && headstock_first(b,from,to)) {
        ++knocks;
        if(trace()) std::fprintf(stderr,"[bells] knock bell=%d kind=%u (the headstock)\n",id,kind);
        return;
    }
    if(kind==1) {if(b.shotgun_at!=~0u && counter-b.shotgun_at<=1) return;b.shotgun_at=counter;}   // one blast, one strike
    ++hits;
    bell_strike(id,hit,s,ping,b.semitones);
    // The push: along the round's travel, across the axle (a rocket harder).
    double dir[2]={to[0]-from[0],to[2]-from[2]};const double h=std::hypot(dir[0],dir[1]);
    if(h>1 && swing_enabled()) {
        const double wx=-b.axle[1],wz=b.axle[0];   // u x down: where the body goes for +angle
        const double push=(dir[0]*wx+dir[1]*wz)/h;
        b.vel+=push*s*(kind==8 || kind==28?0.6:0.25)*(clapper?0.5:1.0);
        if(clapper) b.clap_vel+=push*s*0.6;
    }
    if(trace()) std::fprintf(stderr,"[bells] strike bell=%d%s kind=%u s=%.2f hit=%.0f,%.0f,%.0f rel_y=%.0f\n",id,clapper?" (clapper)":"",kind,s,hit[0],hit[1],hit[2],hit[1]-b.p[1]);
}

void draw_entry(CPUState* cpu,uint32_t) {
    drawing=0;
    if(!enabled()) return;
    const uint32_t o=cpu->gpr[5];
    const BellView& v=live_view;
    for(int i=0;i<v.n;++i) if(v.e[i].obj==o) {drawing=o;return;}
    // Live: a still bell too, to read its axle from its own matrix.
    if(!psx_mod_replay_active()) for(int i=0;i<nbells;++i) if(bells[i].obj==o) {drawing=o;return;}
}
}

BellView& bell_view() {return live_view;}

// The 0x800292a0 entry (a1 the matrix: rows, then the translation at +0x14).
void bell_pose(CPUState* cpu) {
    if(!drawing) return;
    const uint32_t o=drawing;drawing=0;   // the draw's first transform: the model's own
    if(!input_modernized() || !identity_ok()) return;
    const uint32_t m=cpu->gpr[5];
    if(!((m>=0x80010000u && m+0x20u<=0x80200000u) || (m&0x1fffffffu)>=0x1f800000u)) return;
    // Native: W0 (model axis r in the world = stored row r), t.
    double W0[3][3],t[3];
    for(int r=0;r<3;++r) for(int c=0;c<3;++c) W0[c][r]=(int16_t)psx_mod_read_half(m+2*(3*r+c))/4096.0;
    for(int k=0;k<3;++k) t[k]=(int32_t)psx_mod_read_word(m+0x14+4*k);
    // The axle: the model's x axis (the headstock beam) in the world, level.
    if(!psx_mod_replay_active()) for(int i=0;i<nbells;++i) if(bells[i].obj==o) {
        const double h=std::hypot(W0[0][0],W0[2][0]);
        if(h>0.5) {bells[i].axle[0]=W0[0][0]/h;bells[i].axle[1]=W0[2][0]/h;}
    }
    const BellView& v=live_view;
    const BellView::Entry* e=nullptr;
    for(int i=0;i<v.n;++i) if(v.e[i].obj==o) e=&v.e[i];
    static unsigned seen=0;
    if(trace() && !psx_mod_replay_active() && seen++<12)
        std::fprintf(stderr,"[bells] draw obj=%08x ra=%08x m=%08x t=%.0f,%.0f,%.0f axis0=%.3f,%.3f,%.3f yaw=%d\n",o,cpu->gpr[31],m,t[0],t[1],t[2],W0[0][0],W0[1][0],W0[2][0],(int16_t)psx_mod_read_half(o+0x1c));
    if(!e) return;
    // The rotation about the level axle u (Rodrigues).
    const double ux=e->axle[0],uz=e->axle[1],c=std::cos(e->angle),s=std::sin(e->angle);
    const double u[3]={ux,0,uz};
    double R[3][3];
    const double K[3][3]={{0,-u[2],u[1]},{u[2],0,-u[0]},{-u[1],u[0],0}};
    for(int i=0;i<3;++i) for(int j=0;j<3;++j) {
        double k2=0;for(int q=0;q<3;++q) k2+=K[i][q]*K[q][j];
        R[i][j]=(i==j)+s*K[i][j]+(1-c)*k2;
    }
    // The pivot in the matrix's frame: t + W0 (0, pivot_y, 0).
    double A[3];for(int k=0;k<3;++k) A[k]=t[k]+W0[k][1]*e->pivot_y;
    double W[3][3],tn[3];
    for(int i=0;i<3;++i) {
        for(int j=0;j<3;++j) {W[i][j]=0;for(int q=0;q<3;++q) W[i][j]+=R[i][q]*W0[q][j];}
        tn[i]=A[i]+e->shift[i];for(int q=0;q<3;++q) tn[i]+=R[i][q]*(t[q]-A[q]);
    }
    for(int r=0;r<3;++r) for(int col=0;col<3;++col)
        psx_mod_write_half(m+2*(3*r+col),(uint16_t)(int16_t)std::clamp(std::lround(W[col][r]*4096.0),-32768L,32767L));
    for(int k=0;k<3;++k) psx_mod_write_word(m+0x14+4*k,(uint32_t)(int32_t)std::lround(tn[k]));
    ++posed;
    static unsigned logs=0;
    if(trace() && !psx_mod_replay_active() && logs++<40)
        std::fprintf(stderr,"[bells] pose obj=%08x ra=%08x angle=%.2f deg t=%.0f,%.0f,%.0f axis0=%.2f,%.2f,%.2f\n",o,cpu->gpr[31],e->angle*180/pi,t[0],t[1],t[2],W0[0][0],W0[1][0],W0[2][0]);
}
}

TTK_REGISTER(register_ttk_belfry_bells, TTK_RANK_BELFRY_BELLS) {
    psx_mod_register_function_entry_plugin("ttk.belfry.bells",0x8005a210u,ttk::update);
    psx_mod_register_function_entry_plugin("ttk.belfry.bells",0x8006dd2cu,ttk::sweep);
    psx_mod_register_function_entry_plugin("ttk.belfry.bells",0x80031d10u,ttk::draw_entry);
}
