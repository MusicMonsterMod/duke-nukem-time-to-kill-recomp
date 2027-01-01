// D17P draw distance (Modernized "extended"; Vanilla and "original" are
// unchanged). Three original limits produce black bands at the far end of long
// views such as the subway in UI slot 8; Vanilla, and the original hardware,
// behave the same.
//
// 1. Far limits. Each frame the camera render (0x8002e48c) copies the level's
//    view limits into the render context 0x800d67a8: +0x6c fade start (level
//    header 0x800da450), +0x70 mesh far limit (fade start + 0x13d0), +0x74
//    room/prop/actor far limit (the alternate 0x800da34c during the portal walk
//    and in some rooms, otherwise +0x70) and +0x78 the mesh depth limit
//    (+0x74 / 4). Mesh vertices fade to the fog color over 0x1000 units past
//    the fade start, a face with a corner past +0x70 is drawn as a black quad
//    (0x80011cf4) and rooms, props and actors past +0x74 are not drawn. Far
//    away the fade is squeezed into a pixel or two, so the cut-off reads as a
//    hard black box. "extended" raises each limit to 0xffff, the GTE depth
//    range (D17AQ; D17P doubled it, which still cut long views such as the
//    level-6 moat short; the mesh path's own guards and the 2048-entry OT
//    clamp already accept it) and moves the fade start by the same amount as
//    the mesh limit, so the original fade still ends just short of the new
//    limit.
//    Only the render context is changed, between the render's writes and their
//    readers: the portal walk (0x8006276c), the room walk (0x80062b48) and the
//    props/actors pass (0x8002ffec) are entered right after them. Values are
//    derived from the level globals, never from the context, so applying twice
//    is harmless. The globals also drive gameplay distance checks
//    (0x800993d0, 0x800a5b84) and are untouched.
// 2. Portal rectangles (widen_portals below; Classic only, see D17AR4 below;
//    since D17BZ also at ORIGINAL, where the game's own walk draws).
// 3. Thin distant faces. A ceiling or floor cell a pixel tall can have
//    integer corners whose NCLIP determinant is zero or of the wrong sign, so
//    the mesh renderer (0x80011894/0x80011ab4) skips it. With exact projection
//    tracking (geometry or texture precision Corrected), the runtime's precise
//    culling gives NCLIP the exact sign instead (gte_nclip_culling_set). With
//    both precisions Original nothing is tracked and NCLIP stays native.
static constexpr uint32_t view_limits=0x800d67a8, level_fade=0x800da450, level_alternate=0x800da34c;
struct DistanceGuard {uint32_t address,size;const char* digest;};
static const DistanceGuard distance_guards[]={
    {0x8002e610,0xd0,"08bea76836167641001e18d7469f0a3fb15442e9e990c99e383317dce7297d16"},
    {0x80062b48,0x2c0,"2e0537eefa1b92abf3563535274f4fa675ffbce808f0c5644f0c77f099771d76"},
};
static PSX_RL_OBJ std::array<std::vector<uint32_t>,2> distance_words;
PSX_RL_COPY(distance_words)
static PSX_RL uint64_t distance_frames=0,distance_refusals=0,portal_widened=0;
PSX_RL_COPY(distance_frames) PSX_RL_COPY(distance_refusals) PSX_RL_COPY(portal_widened)
static PSX_RL uint64_t portal_widen_ns=0,portal_widen_frames=0;   // D17BZ: ORIGINAL's margin pass time and frames
PSX_RL_COPY(portal_widen_ns) PSX_RL_COPY(portal_widen_frames)
static PSX_RL int32_t distance_original=0,distance_extended=0;
PSX_RL_COPY(distance_original) PSX_RL_COPY(distance_extended)
#include "eye_room.inc"
// D17P1: the setting changes in game (OPTIONS > DISPLAY, live). Every reader
// goes through draw_distance_extended(), which returns a latch, so a whole
// camera render and the game logic between two renders see one value. The
// latch takes the confirmed value (ttk_live_env: the launch value until a
// change, and the redraw workers' own copy of it with each job, D53E) at the
// start of each camera render (the portal walk's entry, draw_distance_apply)
// and at the level's spawner setup (enemy_reach.inc reach_slots_setup), the
// two points no frame is half drawn. Nothing else holds the value: the view
// limits are copied from the level globals by every render, the host pass,
// the lighting (D41V), sleeping enemies and dormant enemies decide per frame,
// and the dormant class swap is always undone (reach_restore/reach_release).
// The enemy slot count (D17BF3) follows at the next level load.
static PSX_RL std::atomic<int> draw_distance_state{-1};
PSX_RL_COPY(draw_distance_state)
static PSX_RL uint64_t draw_distance_switches=0;
PSX_RL_COPY(draw_distance_switches)
static bool draw_distance_read() {
    const char* t=ttk_live_env("DNTTK_DRAW_DISTANCE");
    return t && !std::strcmp(t,"extended");
}
static bool draw_distance_extended() {
    int v=draw_distance_state.load(std::memory_order_relaxed);
    if(v<0) {v=draw_distance_read();draw_distance_state.store(v,std::memory_order_relaxed);}
    return v;
}
static void draw_distance_latch() {
    const int v=draw_distance_read(),was=draw_distance_state.exchange(v,std::memory_order_relaxed);
    if(was>=0 && was!=v) {
        ++draw_distance_switches;
        if(!psx_mod_replay_active()) std::fprintf(stderr,"[TTK draw distance] now %s\n",v?"extended":"original");
    }
}
// Developer: DNTTK_DRAW_DISTANCE_FAR=N replaces the maximum limit (4096..65535).
static int32_t draw_distance_override() {
    static const int32_t v=[]{const char* t=std::getenv("DNTTK_DRAW_DISTANCE_FAR");
        const long n=t?std::atol(t):0;return n>=4096 && n<=0xffff ? (int32_t)n : 0;}();
    return v;
}
static int32_t extend_limit(int32_t far) {
    const int32_t override=draw_distance_override();
    return override ? std::max(override,far) : std::max(far,0xffff);
}
// D17AR4: the portal rectangle rules (D17P margin, D17Y open upper edge) and
// the D17AQ open-sky list below are the Classic renderer's. Polymorph's host
// world pass (host_visibility.inc) selects rooms and pieces itself and these
// run only on frames it does not draw: Classic, or a frame it refuses. The
// over-the-walls geometry (open_sky_pieces/_in_view/_seen) is shared: the host
// pass uses it for its own selection.
// Portal rectangles. The portal walk (0x8006276c) lists each visible room
// with the screen rectangle of the opening it is seen through (0x800d68b0,
// 12-byte entries: x, y, w, h, room; count 0x800d68a8). The room walk
// (0x80062b48) clips that room's mesh against it: a face whose corners all lie
// beyond one edge is skipped (0x8001160c). The integer rectangles of distant
// openings fall a pixel or two short of the surfaces seen through them, so a
// whole strip of the next section's ceiling or floor is skipped and the cleared
// background shows as a thin black line across the corridor. Each rectangle
// grows by a small margin, within the view rectangle 0x800d2210; nearer walls
// around the opening are drawn later and still cover anything behind them.
// The props/actors pass (0x8002ffec) reads the same, wider list.
// Developer: DNTTK_PORTAL_MARGIN=0..8 native pixels (default 2).
static int32_t portal_margin() {
    static const int32_t v=[]{const char* t=std::getenv("DNTTK_PORTAL_MARGIN");
        const long n=t?std::atol(t):2;return n>=0 && n<=8 ? (int32_t)n : 2;}();
    return v;
}
// A full-height boundary into a taller sky room is an open upper edge.
// Its authored portal ends at the source room ceiling, but the independent
// camera can see the neighbor above that edge. Extend only that direct
// neighbor's top; downstream door/window apertures remain intact.
// upper_edge_open is the geometry (room records a -> b through portal p);
// the host portal walk applies it too (D17AR4).
static bool upper_edge_open(uint32_t a,uint32_t b,uint32_t p) {
    if(!(psx_mod_read_word(b+12)&8)) return false;
    const int32_t top=(int32_t)psx_mod_read_word(a+0x14);
    if((int32_t)psx_mod_read_word(b+0x14)>=top) return false;
    const int32_t origin=(int32_t)psx_mod_read_word(a+4);
    int32_t lo=INT32_MAX,hi=INT32_MIN;
    for(unsigned j=0;j<4;++j) {
        const int32_t y=origin+(int16_t)psx_mod_read_half(p+8*j+2);
        lo=std::min(lo,y);hi=std::max(hi,y);
    }
    return lo==top && hi>lo;
}
static bool open_upper_portal(uint32_t target) {
    static const bool enabled=[] {const char* e=std::getenv("DNTTK_OPEN_PORTAL_TOP");return !e || std::strcmp(e,"0");}();
    if(!enabled) return false;
    const uint32_t table=psx_mod_read_word(0x800da454),source=eye_room_for(camera,psx_mod_read_word(camera+0x90));
    if(source>=256 || target>=256 || source==target || table<0x80010000u || table>0x801fa800u || (table&3)) return false;
    const uint32_t a=table+source*88,b=table+target*88;
    const unsigned count=psx_mod_read_byte(a+0x30);
    const uint32_t portals=psx_mod_read_word(a+0x38);
    if(!count || count>32 || portals<0x80010000u || portals>0x80200000u-count*36 || (portals&3)) return false;
    for(unsigned i=0;i<count;++i) {
        const uint32_t p=portals+i*36;
        if((int16_t)psx_mod_read_half(p+14)==(int32_t)target && upper_edge_open(a,b,p)) return true;
    }
    return false;
}
static void widen_portals() {
    const int32_t m=portal_margin();
    const uint32_t count=psx_mod_read_word(0x800d68a8);
    if(!m || count>256) return;
    const int32_t rx=(int16_t)psx_mod_read_half(0x800d2210),ry=(int16_t)psx_mod_read_half(0x800d2212);
    const int32_t rx2=rx+(int16_t)psx_mod_read_half(0x800d2214),ry2=ry+(int16_t)psx_mod_read_half(0x800d2216);
    for(uint32_t i=0;i<count;++i) {
        const uint32_t e=0x800d68b0+12*i;
        const int32_t x=(int16_t)psx_mod_read_half(e),y=(int16_t)psx_mod_read_half(e+2);
        const int32_t w=(int16_t)psx_mod_read_half(e+4),h=(int16_t)psx_mod_read_half(e+6);
        if(w<=0 || h<=0) continue;
        const int32_t x0=std::max(rx,x-m),y0=open_upper_portal(psx_mod_read_word(e+8))?ry:std::max(ry,y-m),x1=std::min(rx2,x+w+m),y1=std::min(ry2,y+h+m);
        if(x1<=x0 || y1<=y0 || (x0==x && y0==y && x1==x+w && y1==y+h)) continue;
        psx_mod_write_half(e,(uint16_t)(int16_t)x0);psx_mod_write_half(e+2,(uint16_t)(int16_t)y0);
        psx_mod_write_half(e+4,(uint16_t)(int16_t)(x1-x0));psx_mod_write_half(e+6,(uint16_t)(int16_t)(y1-y0));
        ++portal_widened;
    }
}
// D17AQ open sky. Outdoor rooms (flags bit 3, the sky bit) have bounds that
// reach far above their walls, and the jetpack can fly up to them. From there
// Duke sees over the walls, but the portal walk only lists rooms seen through
// portals and clips them to each opening's rectangle, so neighboring yards
// are missing and portal-seen ones are cut mid-screen and drop out as the view
// turns (Vanilla behaves the same at that height). While the camera room is a
// sky room, a sky room Duke can see over the walls is drawn through the screen
// rectangle of its pieces that he can see (a listed one widened to it, any
// other one whose bounds are in front of the camera, on screen and inside the
// room far limit (+0x74) appended with it). The room walk's own piece test
// then skips the pieces outside it; with the whole view rectangle every piece
// of every added room was drawn, which slowed the game from 30 to about 24
// frames a second over the slot-10 moat. Host
// depth (D17AM) keeps them behind nearer walls. "Over the walls" uses the
// mesh pieces' bounds (room +0x32 count, +0x40 piece pointers, piece +4 int16
// min x/y/z and +0xc max, relative to the room's minimum corner; the room walk
// tests them with 0x800365e8): a sight line from the eye to the top of one of
// the room's pieces must leave the camera room above the highest camera-room
// piece standing where it crosses the room's edge, or where none stands. On
// the ground the walls fail that test and nothing changes, so the extra cost
// (the game's own walk draws the added rooms) is paid only when it shows.
// Only the room walk, the props/actors pass and the object pass 0x800374cc
// (which gets the original list back, below) read this list, all inside the camera render, so this changes
// drawing only; the portal walk's own room bitmap is untouched. The walk
// stops at 32 entries (0x8006286c), so the list never grows past 31.
// D17BC: Classic follows Polymorph's D17BB region rule (host_visibility.inc):
// only sky rooms in the camera room's own open-air region are widened or
// added, so the slot-10 moat no longer draws the courtyards' wall tops over
// the outer wall and Classic never draws more than Polymorph selects. The
// same switch serves both (DNTTK_OVER_WALLS=0|all, console "hostvis walls").
// Developer: DNTTK_OPEN_SKY=0 keeps the portal-walk list (Classic only).
// D17CL: a room with the sky bit but a ceiling over all of its floor is never
// offered over a wall in either list (roofed_room.h); it shows through its
// openings only (roofed_through_openings, host_visibility.inc). The
// answer is kept per room while the room's record and mesh stay the same.
// Developer: DNTTK_ROOFED_ROOMS=0 offers them again.
struct GuestMem {
    uint8_t u8(uint32_t a) const {return psx_mod_read_byte(a);}
    uint16_t u16(uint32_t a) const {return psx_mod_read_half(a);}
    uint32_t u32(uint32_t a) const {return psx_mod_read_word(a);}
};
static PSX_RL uint64_t roofed_skipped=0;
PSX_RL_COPY(roofed_skipped)
static bool roofed_room(uint32_t record,uint32_t room) {
    static const bool on=[]{const char* t=std::getenv("DNTTK_ROOFED_ROOMS");return !t || std::strcmp(t,"0");}();
    struct Known {uint32_t key[6];bool set,roofed;};
    static PSX_RL_OBJ Known known[256]={};
    if(!on || room>=256) return false;
    const uint32_t list=psx_mod_read_word(record+0x40),count=psx_mod_read_byte(record+0x32);
    if(!count || list<0x80010000u || list>0x801ffffcu || (list&3)) return false;
    const uint32_t mesh=psx_mod_read_word(list);
    if(mesh<0x80010000u || mesh>0x801fffe0u || (mesh&3)) return false;
    const uint32_t key[6]={psx_mod_read_word(0x800be570u),record,list,count,mesh,psx_mod_read_word(mesh+0x14)^psx_mod_read_word(mesh+0x18)};
    Known& k=known[room];
    if(!k.set || std::memcmp(k.key,key,sizeof key)) {std::memcpy(k.key,key,sizeof key);k.set=true;k.roofed=room_is_roofed(GuestMem{},record);}
    if(k.roofed) ++roofed_skipped;
    return k.roofed;
}
// D17CQ: a piece that could only be seen through the back of a wall is not
// offered over a wall either (wall_backs.h). `through` holds the walls of the
// open-air region's rooms, the camera room's own left out; they are read once
// and kept while the room's record and mesh stay the same.
// Developer: DNTTK_WALL_BACKS=0 offers them again.
static PSX_RL uint64_t wall_backs_hidden=0;
PSX_RL_COPY(wall_backs_hidden)
static bool wall_backs_enabled() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_WALL_BACKS");return !t || std::strcmp(t,"0");}();
    return on;
}
static const RoomWalls* room_walls(uint32_t record,uint32_t room) {
    struct Known {uint64_t key=0;RoomWalls walls;};
    static PSX_RL_OBJ std::vector<Known> known;
    if(room>=256) return nullptr;
    if(known.empty()) known.resize(256);
    uint64_t key=0xcbf29ce484222325ull;
    const auto mix=[&](uint32_t v) {key=(key^v)*0x100000001b3ull;};
    const uint32_t list=psx_mod_read_word(record+0x40),count=psx_mod_read_byte(record+0x32);
    if(!count || list<0x80010000u || list>0x80200000u-4*count || (list&3)) return nullptr;
    mix(psx_mod_read_word(0x800be570u));mix(record);mix(list);mix(count);
    for(uint32_t i=0;i<count;++i) {
        const uint32_t piece=psx_mod_read_word(list+4*i);
        if(piece<0x80010000u || piece>0x801fffe0u || (piece&3)) return nullptr;
        mix(piece);mix(psx_mod_read_word(piece+0x14));mix(psx_mod_read_word(piece+0x18));
    }
    Known& k=known[room];
    if(k.key!=key) {k.key=key;read_room_walls(GuestMem{},record,k.walls);}
    return k.walls.ok ? &k.walls : nullptr;
}
struct OpenSkyBacks {const RoomWalls* room=nullptr;std::vector<const RoomWalls*> through;};
static int host_vis_over_walls();
static void open_sky_backs(uint32_t table,uint32_t rooms,uint32_t source,const std::vector<bool>* region,OpenSkyBacks& out) {
    out.room=nullptr;out.through.clear();
    if(!wall_backs_enabled() || !region) return;
    for(uint32_t room=0;room<rooms;++room)
        if(room!=source && (*region)[room]) if(const RoomWalls* w=room_walls(table+room*88,room)) out.through.push_back(w);
}
static void host_vis_sky_region(uint32_t table,uint32_t rooms,uint32_t source,std::vector<bool>& region);
static PSX_RL uint64_t open_sky_frames=0,open_sky_opened=0,open_sky_added=0,open_sky_region_skipped=0;
PSX_RL_COPY(open_sky_frames) PSX_RL_COPY(open_sky_opened) PSX_RL_COPY(open_sky_added)
PSX_RL_COPY(open_sky_region_skipped)
static PSX_RL uint32_t open_sky_original=0,open_sky_count=0;
PSX_RL_COPY(open_sky_original) PSX_RL_COPY(open_sky_count)
static bool open_sky_enabled() {
    static const bool v=[]{const char* t=std::getenv("DNTTK_OPEN_SKY");return !t || std::strcmp(t,"0");}();
    return v;
}
// Conservative view test of one room's bounds: true unless all eight corners
// lie behind the camera or their projection misses the view rectangle.
static bool open_sky_in_view(uint32_t room_record,const int16_t m[9],const int32_t eye[3],int32_t h,
                             int32_t rx,int32_t ry,int32_t rx2,int32_t ry2,int32_t far) {
    int32_t lo[3],hi[3];
    for(int i=0;i<3;++i) {lo[i]=(int32_t)psx_mod_read_word(room_record+4*i);hi[i]=(int32_t)psx_mod_read_word(room_record+0x20+4*i);}
    if(lo[0]>hi[0] || lo[1]>hi[1] || lo[2]>hi[2]) return false;
    double nearest=0;
    for(int i=0;i<3;++i) {const double d=eye[i]<lo[i]?lo[i]-eye[i]:eye[i]>hi[i]?eye[i]-hi[i]:0;nearest+=d*d;}
    if(nearest>(double)far*far) return false;
    double x0=1e9,y0=1e9,x1=-1e9,y1=-1e9;bool front=false,behind=false;
    for(int c=0;c<8;++c) {
        const double d[3]={(double)((c&1)?hi[0]:lo[0])-eye[0],(double)((c&2)?hi[1]:lo[1])-eye[1],(double)((c&4)?hi[2]:lo[2])-eye[2]};
        double v[3];
        for(int r=0;r<3;++r) v[r]=(m[3*r]*d[0]+m[3*r+1]*d[1]+m[3*r+2]*d[2])/4096.0;
        if(v[2]<=16) {behind=true;continue;}
        front=true;
        const double sx=h*v[0]/v[2],sy=h*v[1]/v[2];
        x0=std::min(x0,sx);x1=std::max(x1,sx);y0=std::min(y0,sy);y1=std::max(y1,sy);
    }
    if(!front) return false;
    if(behind) return true; // straddles the camera plane: keep it
    return x1>=rx && x0<=rx2 && y1>=ry && y0<=ry2;
}
struct OpenSkyBox {int32_t lo[3],hi[3];};
static bool open_sky_pieces(uint32_t room_record,std::vector<OpenSkyBox>& out) {
    out.clear();
    const unsigned count=psx_mod_read_byte(room_record+0x32);
    const uint32_t list=psx_mod_read_word(room_record+0x40);
    if(!count) return true;
    if(count>255 || list<0x80010000u || list>0x80200000u-count*4 || (list&3)) return false;
    int32_t origin[3];
    for(int i=0;i<3;++i) origin[i]=(int32_t)psx_mod_read_word(room_record+4*i);
    for(unsigned i=0;i<count;++i) {
        const uint32_t piece=psx_mod_read_word(list+4*i);
        if(piece<0x80010000u || piece>0x801ffff0u || (piece&1)) return false;
        OpenSkyBox b;
        for(int k=0;k<3;++k) {
            b.lo[k]=origin[k]+(int16_t)psx_mod_read_half(piece+4+2*k);
            b.hi[k]=origin[k]+(int16_t)psx_mod_read_half(piece+12+2*k);
        }
        if(b.lo[0]>b.hi[0] || b.lo[1]>b.hi[1] || b.lo[2]>b.hi[2]) return false;
        out.push_back(b);
    }
    return true;
}
// One sight line from the eye (inside the camera room) to a target point.
static bool open_sky_clear(const int32_t eye[3],const double target[3],const int32_t lo[3],const int32_t hi[3],
                           const std::vector<OpenSkyBox>& walls) {
    double t=1.0;
    for(int k=0;k<3;k+=2) {
        const double d=target[k]-eye[k];
        if(d>0 && target[k]>hi[k]) t=std::min(t,(hi[k]-eye[k])/d);
        else if(d<0 && target[k]<lo[k]) t=std::min(t,(lo[k]-eye[k])/d);
    }
    if(t>=1.0) return true; // the target is above or inside the camera room's footprint
    const double p[3]={eye[0]+t*(target[0]-eye[0]),eye[1]+t*(target[1]-eye[1]),eye[2]+t*(target[2]-eye[2])};
    double top=1e18;
    for(const auto& w:walls)
        if(p[0]>=w.lo[0]-32 && p[0]<=w.hi[0]+32 && p[2]>=w.lo[2]-32 && p[2]<=w.hi[2]+32) top=std::min(top,(double)w.lo[1]);
    return p[1]<top+128; // Y grows downward: above the highest wall there
}
struct OpenSkyView {int16_t m[9];int32_t eye[3],h,rect[4];};
// Grow r (x0,y0,x1,y1) by the projection of one box; a box reaching behind
// the camera takes the whole view rectangle.
static void open_sky_project(const OpenSkyBox& b,const OpenSkyView& v,double r[4]) {
    for(int c=0;c<8;++c) {
        const double d[3]={(double)((c&1)?b.hi[0]:b.lo[0])-v.eye[0],(double)((c&2)?b.hi[1]:b.lo[1])-v.eye[1],(double)((c&4)?b.hi[2]:b.lo[2])-v.eye[2]};
        double q[3];
        for(int k=0;k<3;++k) q[k]=(v.m[3*k]*d[0]+v.m[3*k+1]*d[1]+v.m[3*k+2]*d[2])/4096.0;
        if(q[2]<=16) {for(int k=0;k<4;++k) r[k]=v.rect[k];return;}
        const double sx=v.h*q[0]/q[2],sy=v.h*q[1]/q[2];
        r[0]=std::min(r[0],sx);r[1]=std::min(r[1],sy);r[2]=std::max(r[2],sx);r[3]=std::max(r[3],sy);
    }
}
// The screen rectangle of the pieces seen over the walls, clamped to the view
// with an 8-pixel margin; false when none is seen or it misses the view.
static bool open_sky_seen(const OpenSkyView& v,const int32_t lo[3],const int32_t hi[3],const std::vector<OpenSkyBox>& walls,
                          const std::vector<OpenSkyBox>& pieces,const OpenSkyBacks& backs,int32_t out[4]) {
    double r[4]={1e9,1e9,-1e9,-1e9};
    const double eye[3]={(double)v.eye[0],(double)v.eye[1],(double)v.eye[2]};
    for(size_t i=0;i<pieces.size();++i) {
        const OpenSkyBox& b=pieces[i];
        const double y=b.lo[1];
        const double points[5][3]={{(b.lo[0]+b.hi[0])/2.0,y,(b.lo[2]+b.hi[2])/2.0},{(double)b.lo[0],y,(double)b.lo[2]},
            {(double)b.hi[0],y,(double)b.lo[2]},{(double)b.lo[0],y,(double)b.hi[2]},{(double)b.hi[0],y,(double)b.hi[2]}};
        for(const auto& q:points) if(open_sky_clear(v.eye,q,lo,hi,walls)) {
            if(backs.room && piece_behind_walls(*backs.room,(unsigned)i,eye,backs.through)) ++wall_backs_hidden;   // D17CQ
            else open_sky_project(b,v,r);
            break;
        }
    }
    if(r[0]>r[2]) return false;
    out[0]=(int32_t)std::max<double>(v.rect[0],std::floor(r[0])-8);out[1]=(int32_t)std::max<double>(v.rect[1],std::floor(r[1])-8);
    out[2]=(int32_t)std::min<double>(v.rect[2],std::ceil(r[2])+8);out[3]=(int32_t)std::min<double>(v.rect[3],std::ceil(r[3])+8);
    return out[2]>out[0] && out[3]>out[1];
}
static void roofed_through_openings(const OpenSkyView& view,uint32_t table,uint32_t rooms,uint32_t source,const std::vector<bool>& roofed,
                                    std::vector<std::array<int32_t,4>>& rect,std::vector<uint32_t>& order);
static void open_sky_write(uint32_t e,const int32_t r[4]) {
    psx_mod_write_half(e,(uint16_t)(int16_t)r[0]);psx_mod_write_half(e+2,(uint16_t)(int16_t)r[1]);
    psx_mod_write_half(e+4,(uint16_t)(int16_t)(r[2]-r[0]));psx_mod_write_half(e+6,(uint16_t)(int16_t)(r[3]-r[1]));
}
static void open_sky_rooms() {
    const int over_walls=host_vis_over_walls();
    if(!open_sky_enabled() || !over_walls) return;
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c),source=eye_room_for(camera,psx_mod_read_word(camera+0x90));
    if(!rooms || rooms>128 || source>=rooms || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) return;
    if(!(psx_mod_read_word(table+source*88+12)&8)) return;
    uint32_t count=psx_mod_read_word(0x800d68a8);
    if(count>31) return;
    const uint16_t rx=psx_mod_read_half(0x800d2210),ry=psx_mod_read_half(0x800d2212);
    const uint16_t rw=psx_mod_read_half(0x800d2214),rh=psx_mod_read_half(0x800d2216);
    if((int16_t)rw<=0 || (int16_t)rh<=0) return;
    OpenSkyView v;int32_t lo[3],hi[3],r[4];
    for(int i=0;i<9;++i) v.m[i]=(int16_t)psx_mod_read_half(camera+0x20+2*i);
    for(int i=0;i<3;++i) v.eye[i]=(int32_t)psx_mod_read_word(camera+0x14+4*i);
    const int32_t projection=(int16_t)psx_mod_read_half(camera+0x42);
    v.h=projection>=64 && projection<=1024 ? projection : 92;
    v.rect[0]=(int16_t)rx;v.rect[1]=(int16_t)ry;v.rect[2]=(int16_t)rx+(int16_t)rw;v.rect[3]=(int16_t)ry+(int16_t)rh;
    const uint32_t home=table+source*88;
    for(int i=0;i<3;++i) {lo[i]=(int32_t)psx_mod_read_word(home+4*i);hi[i]=(int32_t)psx_mod_read_word(home+0x20+4*i);}
    static PSX_RL_OBJ std::vector<OpenSkyBox> walls,pieces;   // D24M: a redraw runs beside the live walk (Classic)
    if(!open_sky_pieces(home,walls)) return;
    static PSX_RL_OBJ std::vector<bool> region;
    if(over_walls==1) host_vis_sky_region(table,rooms,source,region);
    static PSX_RL_OBJ OpenSkyBacks backs;open_sky_backs(table,rooms,source,over_walls==1?&region:nullptr,backs);
    const auto outside=[&](uint32_t room) {
        if(over_walls!=1 || region[room]) return false;
        ++open_sky_region_skipped;return true;
    };
    bool listed[128]={};
    static PSX_RL_OBJ std::vector<bool> roofed;roofed.assign(rooms,false);bool any_roofed=false;   // D17CL
    const auto under_roof=[&](uint32_t room) {
        if(!roofed_room(table+room*88,room)) return false;
        roofed[room]=true;any_roofed=true;return true;
    };
    for(uint32_t i=0;i<count;++i) {
        const uint32_t e=0x800d68b0+12*i,room=psx_mod_read_word(e+8);
        if(room>=rooms) continue;
        listed[room]=true;
        if(room==source || !(psx_mod_read_word(table+room*88+12)&8) || outside(room)) continue;
        backs.room=backs.through.empty()?nullptr:room_walls(table+room*88,room);
        if(!open_sky_pieces(table+room*88,pieces) || !open_sky_seen(v,lo,hi,walls,pieces,backs,r)) continue;
        if(under_roof(room)) continue;
        const int32_t x=(int16_t)psx_mod_read_half(e),y=(int16_t)psx_mod_read_half(e+2);
        const int32_t w=(int16_t)psx_mod_read_half(e+4),hh=(int16_t)psx_mod_read_half(e+6);
        if(w>0 && hh>0) {r[0]=std::min(r[0],x);r[1]=std::min(r[1],y);r[2]=std::max(r[2],x+w);r[3]=std::max(r[3],y+hh);}
        if(r[0]==x && r[1]==y && r[2]==x+w && r[3]==y+hh) continue;
        open_sky_write(e,r);
        ++open_sky_opened;
    }
    const int32_t far=(int32_t)psx_mod_read_word(view_limits+0x74);
    for(uint32_t room=0;room<rooms && count<31;++room) {
        const uint32_t a=table+room*88;
        if(listed[room] || !(psx_mod_read_word(a+12)&8) || outside(room)) continue;
        if(!open_sky_in_view(a,v.m,v.eye,v.h,v.rect[0]-16,v.rect[1]-16,v.rect[2]+16,v.rect[3]+16,far)) continue;
        backs.room=backs.through.empty()?nullptr:room_walls(a,room);
        if(!open_sky_pieces(a,pieces) || pieces.empty() || !open_sky_seen(v,lo,hi,walls,pieces,backs,r)) continue;
        if(under_roof(room)) continue;
        const uint32_t e=0x800d68b0+12*count;
        open_sky_write(e,r);
        psx_mod_write_word(e+8,room);++count;++open_sky_added;
    }
    if(any_roofed) {
        std::vector<std::array<int32_t,4>> rect(rooms);std::vector<uint32_t> order;
        for(uint32_t i=0;i<count;++i) {
            const uint32_t e=0x800d68b0+12*i,room=psx_mod_read_word(e+8);
            if(room>=rooms) continue;
            const int32_t x=(int16_t)psx_mod_read_half(e),y=(int16_t)psx_mod_read_half(e+2);
            rect[room]={x,y,x+(int16_t)psx_mod_read_half(e+4),y+(int16_t)psx_mod_read_half(e+6)};order.push_back(room);
        }
        const size_t before=order.size();
        roofed_through_openings(v,table,rooms,source,roofed,rect,order);
        for(size_t i=before;i<order.size() && count<31;++i) {
            const uint32_t e=0x800d68b0+12*count;
            open_sky_write(e,rect[order[i]].data());
            psx_mod_write_word(e+8,order[i]);++count;++open_sky_added;
        }
    }
    open_sky_original=psx_mod_read_word(0x800d68a8);open_sky_count=count;
    psx_mod_write_word(0x800d68a8,count);
    ++open_sky_frames;
}
// The object pass 0x800374cc (ra 0x8002e6e4, after the room walk and the
// props/actors pass) runs each listed room's object handlers. For the added
// rooms it drew nothing visible over the slot-10 moat but cost 2 game frames
// a second, so it gets the portal walk's own list back.
// Developer: DNTTK_OPEN_SKY_OBJECTS=1 keeps the added rooms for it.
#include "host_visibility.inc"
static void open_sky_object_pass(CPUState* cpu) {
    const uint32_t ra=cpu->gpr[31];
    if(host_vis_object_pass(cpu,ra)) {open_sky_count=0;return;}
    static const bool keep=[]{const char* t=std::getenv("DNTTK_OPEN_SKY_OBJECTS");return t && !std::strcmp(t,"1");}();
    if(keep || ra!=0x8002e6e4u || !open_sky_count || psx_mod_read_word(0x800d68a8)!=open_sky_count) return;
    psx_mod_write_word(0x800d68a8,open_sky_original);open_sky_count=0;
}
static void draw_distance_apply(CPUState* cpu,uint32_t address,uint32_t ra) {
    const bool rooms=address==0x8006276c && ra==0x8002e650;
    const bool walk=address==0x80062b48 && ra==0x8002e688;
    const bool scene=address==0x8002ffec && ra==0x8002e6dc;
    if(rooms) draw_distance_latch(); // D17P1: one value per render
    if(scene) host_vis_scene();
    if(rooms) eye_room_portal_walk(cpu); // D17BL, both draw distances
    if(walk) host_view_camera(cpu); // D17BT1, both draw distances
    if(walk && !draw_distance_extended()) host_vis_lights_only(cpu); // D41V: lighting at ORIGINAL
    // D17BZ: the portal margin at ORIGINAL too (Modernized). The game's own
    // walk draws the world there, and the integer rectangles of distant
    // openings fell a pixel or two short of the ceiling seen through them:
    // the skipped strip showed the sky as a line across the ceiling that
    // flickered while walking (the user's UI slot 5 save, TIME TO KILL's
    // subway; 142 of 180 frames walking, 4 with the margin, EXTENDED 3). Only
    // rectangles grow; the view limits, the rooms listed and so the original
    // range stay the game's. DNTTK_PORTAL_MARGIN=0 (developer) turns it off.
    if(walk && !draw_distance_extended() && input_modernized()) {
        const auto t0=std::chrono::steady_clock::now();
        widen_portals();
        portal_widen_ns+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count();
        ++portal_widen_frames;
    }
    if((!rooms && !walk && !scene) || !draw_distance_extended()) return;
    if(!code_identity(distance_guards,distance_words)) {++distance_refusals;return;}
    // Developer: DNTTK_PRECISE_CULLING=0 keeps native NCLIP decisions.
    static const bool culling=[]{const char* t=std::getenv("DNTTK_PRECISE_CULLING");
        return !t || std::strcmp(t,"0");}();
    gte_nclip_culling_set(culling);   // D24M: each thread's own, so not inside the once-only read
    const int32_t fade=(int32_t)psx_mod_read_word(level_fade);
    const int32_t alternate=(int32_t)psx_mod_read_word(level_alternate);
    const int32_t mesh=fade+0x13d0;
    const int32_t far=(int32_t)psx_mod_read_word(view_limits+0x74);
    // Level 28's own alternate limit (69511) is already past 0xffff; it is
    // kept as the game sets it (extend_limit never lowers a limit).
    if(fade<=0 || mesh>=0xffff || alternate<=0 || alternate>0xfffff) {++distance_refusals;return;}
    int32_t limit;
    if(far==mesh || far==extend_limit(mesh)) limit=extend_limit(mesh);
    else if(far==alternate || far==extend_limit(alternate)) limit=extend_limit(alternate);
    else {++distance_refusals;return;}
    const int32_t mesh_limit=extend_limit(mesh);
    psx_mod_write_word(view_limits+0x6c,(uint32_t)(fade+(mesh_limit-mesh)));
    psx_mod_write_word(view_limits+0x70,(uint32_t)mesh_limit);
    psx_mod_write_word(view_limits+0x74,(uint32_t)limit);
    psx_mod_write_word(view_limits+0x78,(uint32_t)(limit>>2));
    if(far!=limit) distance_original=far;
    distance_extended=limit;
    // D17AR2/D17AR4: the host world pass supersedes the portal widening and
    // open sky; they remain for Classic and for a frame the host refuses.
    if(walk && !host_vis_walk(cpu)) {widen_portals();open_sky_rooms();}
    if(scene) ++distance_frames;
}
static const char* enemy_reach_debug_json();
static const char* draw_distance_debug_json() {
    static char buffer[4096];
    uint64_t checks=0,flips=0;gte_nclip_culling_stats(&checks,&flips);
    std::snprintf(buffer,sizeof buffer,"{\"mode\":\"%s\",\"switches\":%llu,\"frames\":%llu,\"refusals\":%llu,\"original\":%d,\"extended\":%d,"
        "\"portals_widened\":%llu,\"original_margin\":{\"frames\":%llu,\"ns\":%llu},\"nclip_checks\":%llu,\"nclip_flips\":%llu,"
        "\"open_sky\":{\"frames\":%llu,\"opened\":%llu,\"added\":%llu,\"region_skipped\":%llu,\"roofed_skipped\":%llu,\"wall_backs\":%llu},\"host_visibility\":%s,\"enemies\":%s,\"eye_room\":%s}",
        draw_distance_extended()?"extended":"original",(unsigned long long)draw_distance_switches,(unsigned long long)distance_frames,(unsigned long long)distance_refusals,
        distance_original,distance_extended,(unsigned long long)portal_widened,(unsigned long long)portal_widen_frames,(unsigned long long)portal_widen_ns,(unsigned long long)checks,(unsigned long long)flips,
        (unsigned long long)open_sky_frames,(unsigned long long)open_sky_opened,(unsigned long long)open_sky_added,(unsigned long long)open_sky_region_skipped,(unsigned long long)roofed_skipped,(unsigned long long)wall_backs_hidden,host_visibility_debug_json(),enemy_reach_debug_json(),eye_room_debug_json());
    return buffer;
}
