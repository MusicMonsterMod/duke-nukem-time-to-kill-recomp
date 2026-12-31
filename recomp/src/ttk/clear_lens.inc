// D10F1 clear lens (Modernized independent camera, third person only).
//
// The native solve (0x8003aa48) clears a 512 x 240 window at the anchor, but
// 0x80039c7c puts the lens camera[+0x42]/2 (193) behind that window, and the
// 768 minimum pushes a compressed anchor back out along Duke's heading,
// through what it hit (documentation/379-d10f-close-surface-camera.md).
// After that solve, at the follow easing (0x8002a038 from 0x8003ade4, the
// view-space delta at sp+0x18), this takes the camera along the orbit's own
// axis instead:
// - the lens is traced from the pivot with the original segment query
//   (0x8006d980) to its preferred point and a small ring around it; the
//   nearest world hit, less a margin, shortens the whole boom toward the
//   pivot (the shoulder shrinks with it). An actor the native draw will fade
//   from that lens (its root nearer than 1024 in depth, 0x80034e18: crates,
//   breakables) is passed over, so that fade still handles it; a large one
//   (the apartment wardrobe, root far from its doors) stops the lens;
// - a closed solid panel (D10J, prop_box.h: a door, a hatch, a shutter) stops
//   the lens like a wall. The query skips some of them (type flag 0x10) and
//   reports others as actors, which were passed over and then faded away;
//   bars, grates, glass and crates still let it through;
// - inward changes are immediate; outward ones hold briefly, then ease in
//   host time, so a doorway clearing cannot pop the camera across a room;
// - the follow (D10I) turns with the view, so a mouse turn never swings Duke;
//   only his own movement leaves the camera behind: sideways and ahead at the
//   state's native rates (0x800c0d4c), vertically with a soft limit, so he
//   cannot fall out of the picture. The lens it leaves is traced again and
//   pulled in front of any world hit;
// - hanging from monkey bars (D08J4), the grates are objects the query does
//   not report: the lens stays below the hanging grate's plane, closer than
//   the floor if it must, so looking down shows the floor and not the grill.
// The result goes to the easing as one view-space delta at rate 1. Native
// fades, room/height queries, the saved distance and shoulder, yaw/pitch and
// aim are unchanged. Developer A/B: DNTTK_CLEAR_LENS=0 keeps the native solve,
// DNTTK_CAMERA_FOLLOW=original the native easing, rotation smoothing and body.
struct ClearLens {
    bool valid=false,live=false;
    uint64_t solved=0;                // camera update (cameras) last solved
    double lens=0,goal=0,reach=0,ms=0,hold_ms=0;
    int32_t view[3]{};
    // The last probe's inputs and result: an unchanged camera reuses it for
    // one update (each original query costs about 0.2 ms here; a door that
    // closes is seen one update later).
    int32_t key[8]{};double clear=1;unsigned reused=0;
    // Actors this update found to stop the lens: later rays skip the back trace.
    uint32_t blockers[4]{};unsigned blocker_count=0;
    unsigned updates=0,probes=0,hits=0,actors=0,pulls=0,holds=0,declines=0,reuses=0;
    uint64_t ns=0,peak_ns=0;          // solve time (diagnostics)
    // D10I follow: Duke's lead over the camera. side/ahead in the view's yaw
    // frame; drop is the unlimited vertical lead (y grows downward).
    bool following=false;uint64_t field=0;
    double from[3]{},side=0,ahead=0,drop=0,shown_drop=0;
    double raise_full=0;int32_t roof_key[4]{};double roof=0;bool roof_known=false;
};
static PSX_RL_OBJ ClearLens clear_lens;
PSX_RL_COPY(clear_lens)
static bool clear_lens_enabled() {
    static const bool enabled=[] {const char* t=std::getenv("DNTTK_CLEAR_LENS");return !t || std::strcmp(t,"0");}();
    return enabled;
}
// Developer tuning (lens distances in world units, times in milliseconds).
static double clear_lens_param(const char* name,double fallback,double lo,double hi) {
    const char* t=std::getenv(name);char* end=nullptr;const double v=t?std::strtod(t,&end):fallback;
    return t && end && !*end && std::isfinite(v) && v>=lo && v<=hi ? v : fallback;
}
static double clear_lens_hold() {static const double v=clear_lens_param("DNTTK_CAMERA_RETURN_HOLD",100,0,2000);return v;}
static double clear_lens_return() {static const double v=clear_lens_param("DNTTK_CAMERA_RETURN",350,0,4000);return v;}
static constexpr double clear_lens_ring=48, clear_lens_margin=48;
// Native actor fade depth (0x400) less a band for the root joint's offset.
static constexpr double clear_lens_fade_depth=896;
// Monkey bars: the lens keeps this far below the grate origin (D08J4 grates
// sit about 240 above the pivot), and never nearer the pivot than the minimum.
static constexpr double clear_lens_grate_gap=96, clear_lens_minimum=96;
// D10J: the wall wins. The lens used to stay 450 from the pivot, so a wall
// nearer than that behind Duke left it outside the room, looking in through
// the wall. It now comes in as far as the wall asks, and Duke fades. Never at
// or past the hit: closer than the margin allows, it takes half the way.
// Developer DNTTK_CAMERA_FLOOR=450 restores the old distance.
static double clear_lens_floor() {static const double v=clear_lens_param("DNTTK_CAMERA_FLOOR",clear_lens_minimum,clear_lens_minimum,1600);return v;}
static double clear_lens_stand(double hit,double floor) {
    return std::max(hit-clear_lens_margin,floor>clear_lens_minimum ? floor : std::min(floor,hit/2));
}
// D08J3A: attached to a climb (ladder, pole, chain, climbing wall), a ledge
// hang or shimmy, or the monkey bars, the climbed surface is within a body
// width of the pivot. Viewed from that side, a lens held at the ground floor
// (then 450) sat behind it: the frame showed only the surface, Duke hidden. There
// the floor is the minimum (since D10J on the ground too), so the lens stays in front of the surface and the
// native fade covers Duke when it comes close.
static bool clear_lens_attached() {
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    return climb_state_early() || ceiling_hang_state() || ((mode==6 || mode==7) && mantle_state_early());
}
static double clear_lens_attached_floor() {static const double v=clear_lens_param("DNTTK_CLIMB_CAMERA_FLOOR",clear_lens_minimum,clear_lens_minimum,1600);return v;}
// The height just under the grate he hangs from (y grows downward).
static bool clear_lens_grate(double& plane) {
    const uint32_t grate=psx_mod_read_word(player+0x17c);
    if(grate<0x80010000u || grate>0x801ffff0u) return false;
    plane=(int32_t)psx_mod_read_word(grate+8)+clear_lens_grate_gap;return true;
}
// Fraction of from->to that stays below the hanging grate; 1 off the bars.
static double clear_lens_under(const double* from,const double* to) {
    if(!ceiling_hang_state()) return 1;
    double plane;
    if(!clear_lens_grate(plane)) return 1;
    if(to[1]>=plane || from[1]<=plane) return 1;
    return (from[1]-plane)/(from[1]-to[1]);
}
// Fraction of from->to clear for a lens at to; -1 when the query is
// unavailable. An actor stops the query; one the native draw fades from to
// is passed over (the query restarts just past it, at most three times).
static bool clear_lens_trace_on() {static const bool on=std::getenv("DNTTK_CLEAR_LENS_TRACE")!=nullptr;return on;}
// D10J: the closed solid panels near this update's boom.
struct ClearLensPanel {uint32_t object;PropBox box;};
static PSX_RL_OBJ std::vector<ClearLensPanel> clear_lens_panels;
PSX_RL_COPY(clear_lens_panels)
static PSX_RL unsigned clear_lens_panel_stops=0;
PSX_RL_COPY(clear_lens_panel_stops)
static bool clear_lens_panels_on() {static const bool on=[] {const char* t=std::getenv("DNTTK_SOLID_PANELS");return !t || std::strcmp(t,"0");}();return on;}
static bool clear_lens_panel_solid(uint32_t object,const PropBox& box) {
    const int thin=panel_axis(box);
    if(thin<0) return false;
    // Judged once a model, from the level's VRAM snapshot; until there is one
    // (a moment after a load) nothing extra stops the lens.
    static std::unordered_map<uint32_t,double> shares;static const std::vector<uint16_t>* from=nullptr;
    const auto vram=near_clip_vram(psx_mod_read_word(0x800be570));
    if(!vram || vram->size()<1024u*512u) return false;
    if(vram.get()!=from) {shares.clear();from=vram.get();}
    const uint32_t mesh=psx_mod_read_word(object+0x44);
    auto it=shares.find(mesh);
    if(it==shares.end()) {
        it=shares.emplace(mesh,panel_solid_share(object,thin,vram->data())).first;
        if(clear_lens_trace_on()) std::fprintf(stderr,"[clear lens] panel type %u mesh %08x solid %.2f\n",psx_mod_read_half(object+0x2c),mesh,it->second);
    }
    return it->second>=panel_solid_least;
}
static void clear_lens_panels_gather(const double* pivot,double reach) {
    clear_lens_panels.clear();
    if(!clear_lens_panels_on()) return;
    for(const PropRef& p:prop_snapshot_take().standing) {
        double far=0;for(int k=0;k<3;++k) far=std::max(far,std::abs(p.p[k]-pivot[k]));
        if(far>reach+6000) continue;
        PropBox box;
        if(!prop_box(p.o,box)) continue;
        double gap=0,size=0;
        for(int k=0;k<3;++k) {gap+=(box.center[k]-pivot[k])*(box.center[k]-pivot[k]);size+=box.half[k]*box.half[k];}
        if(std::sqrt(gap)>reach+std::sqrt(size)+clear_lens_ring) continue;
        if(prop_box_enter(box,pivot,pivot)<=1) continue;   // Duke stands in it: it cannot hold the lens
        if(clear_lens_panel_solid(p.o,box)) clear_lens_panels.push_back({p.o,box});
    }
}
static double clear_lens_panel_fraction(const double* from,const double* to) {
    double t=1;
    for(const auto& p:clear_lens_panels) {const double at=prop_box_enter(p.box,from,to);if(at<t) t=at;}
    return t;
}
static double clear_lens_query(CPUState* cpu,const double* from,const double* to);
static double clear_lens_fraction(CPUState* cpu,const double* from,const double* to) {
    const double panel=clear_lens_panel_fraction(from,to);
    if(panel<1) ++clear_lens_panel_stops;
    const double t=clear_lens_query(cpu,from,to);
    return t<0 ? t : std::min(t,panel);
}
static double clear_lens_query(CPUState* cpu,const double* from,const double* to) {
    const double length=std::sqrt((to[0]-from[0])*(to[0]-from[0])+(to[1]-from[1])*(to[1]-from[1])+(to[2]-from[2])*(to[2]-from[2]));
    if(length<1) return 1;
    double start[3]={from[0],from[1],from[2]};
    uint32_t ignore=0;
    for(int pass=0;pass<4;++pass) {
        double hit[3];int kind=0;uint32_t actor=0;
        if(!camera_segment_query(cpu,start,to,hit,kind,ignore,&actor)) return -1;
        ++clear_lens.probes;
        if(kind==0) return 1;
        double along=0;
        for(int i=0;i<3;++i) along+=(hit[i]-from[i])*(to[i]-from[i])/length;
        if(kind==1) {++clear_lens.hits;return std::clamp(along/length,0.0,1.0);}
        double depth=clear_lens_fade_depth;
        if(actor) {depth=0;for(int i=0;i<3;++i) depth+=((int32_t)psx_mod_read_word(actor+4+4*i)-to[i])*(from[i]-to[i])/length;}
        if(clear_lens_trace_on())
            std::fprintf(stderr,"[clear lens] actor %08x type %u at %.0f/%.0f depth %.0f\n",actor,actor?psx_mod_read_half(actor+0x2c):0,along,length,depth);
        // The lens must also be outside it: traced back from the lens, the
        // same actor's far side comes first, a margin away (a lens inside a
        // large model such as the wardrobe draws its inside, black).
        bool outside=false;
        const bool known=std::find(clear_lens.blockers,clear_lens.blockers+clear_lens.blocker_count,actor)!=clear_lens.blockers+clear_lens.blocker_count;
        if(depth<clear_lens_fade_depth && !known) {
            double back[3];int back_kind=0;uint32_t back_actor=0;
            if(!camera_segment_query(cpu,to,from,back,back_kind,0,&back_actor)) return -1;
            ++clear_lens.probes;
            double gap=0;for(int i=0;i<3;++i) gap+=(back[i]-to[i])*(back[i]-to[i]);
            outside=back_kind==2 && back_actor==actor && std::sqrt(gap)>=clear_lens_margin;
            if(clear_lens_trace_on())
                std::fprintf(stderr,"[clear lens]   back kind %d actor %08x gap %.0f\n",back_kind,back_actor,std::sqrt(gap));
        }
        if(!outside) {
            if(actor && !known && clear_lens.blocker_count<4) clear_lens.blockers[clear_lens.blocker_count++]=actor;
            ++clear_lens.hits;return std::clamp(along/length,0.0,1.0);
        }
        ++clear_lens.actors;
        if(along+16>=length) return 1;
        ignore=actor;
        for(int i=0;i<3;++i) start[i]=from[i]+(to[i]-from[i])*(along+16)/length;
    }
    return 1;
}
// Native easing 0x8002a038(delta, rate).
static int32_t clear_lens_ease(int32_t delta,int32_t rate) {
    if(rate<=0) return delta;
    if(std::abs(delta)<rate) return delta;
    if(delta==rate) return 1;
    return int32_t((int64_t(delta)*4096/rate)>>12);
}
// D10I vertical follow: the time constant in the air, and the most Duke may
// lead the camera, as shares of the lens distance (down; up is three times it).
static double camera_air_tau() {static const double v=clear_lens_param("DNTTK_CAMERA_AIR_MS",116,1,1000);return v;}
static double camera_drop_limit() {static const double v=clear_lens_param("DNTTK_CAMERA_DROP",4,1,50)/100;return v;}
static double camera_soft_lead(double raw,double down,double up) {
    return raw>0 ? down*(1-std::exp(-raw/down)) : -up*(1-std::exp(raw/up));
}
// D10I: the look point's height over the native one (camera_raise, pivot()).
// The above view only: the classic and shoulder views keep theirs.
// Swimming has its own share (D09E): upright on the surface his head is nearer
// the native look point than on land, lying forward underwater it is lower. A
// low ceiling limits it. Duke's head top is 94 above the native look point;
// the gap from there up to the crosshair follows the lens distance (chosen at
// 3196), so it keeps its size in the picture: a wall behind the camera must
// not leave Duke below it.
static double camera_raise_goal() {
    static const double raise=clear_lens_param("DNTTK_CAMERA_RAISE",200,0,400);
    if(!camera_follow_modern() || input_snapshot(Context::Gameplay).shoulder) return 0;
    // D10L: on a ladder, pole, chain, climbing wall, a ledge or the bars too.
    if(clear_lens_attached()) {
        static const double climb=clear_lens_param("DNTTK_CAMERA_RAISE_CLIMB",1.2,0,3),hang=clear_lens_param("DNTTK_CAMERA_RAISE_HANG",1.2,0,3),bars=clear_lens_param("DNTTK_CAMERA_RAISE_BARS",1,0,3);
        return raise*(climb_state_early()?climb:ceiling_hang_state()?bars:hang);
    }
    if(native_swim_pose_early()) return raise*(psx_mod_read_byte(player+0x22c)==5 ? 0.7 : 1.25);
    return raise;
}
// base: the pivot without the raise. step: how far a ceiling pushed it down
// at once (the vertical follow smooths that). False: the query is unavailable.
static bool camera_raise_update(CPUState* cpu,const double* base,bool cut,double ms,double& step) {
    static constexpr double headroom=56; // over the raised pivot: the probe ring and a little
    constexpr double head=94,chosen=3196;
    const double goal=camera_raise_goal(),ease=1-std::exp(-ms/150);
    double& full=clear_lens.raise_full;
    full=cut || std::abs(goal-full)<0.5 ? goal : full+(goal-full)*ease;
    const double lens=clear_lens.valid ? clear_lens.lens : radius+193;
    double want=full<=head ? full : head+(full-head)*std::clamp(lens/chosen,0.1,2.0);
    // The grate is an object the roof probe below does not count: stay under it, or the lens would go over it.
    // Looking down the lens needs that room itself: the raise is gone 15 degrees down.
    if(double plane;ceiling_hang_state() && clear_lens_grate(plane)) want=std::min(want,std::max(0.0,base[1]-plane))*std::clamp(1-pitch*12/std::acos(-1.0),0.0,1.0);
    step=0;
    if(want<=0) {camera_raise=0;return true;}
    const int32_t key[4]={(int32_t)base[0],(int32_t)base[1],(int32_t)base[2],(int32_t)want};
    if(!clear_lens.roof_known || !std::equal(key,key+4,clear_lens.roof_key)) {
        const double top[3]={base[0],base[1]-want-headroom,base[2]};
        double hit[3];int kind=0;uint32_t actor=0;
        if(!camera_segment_query(cpu,base,top,hit,kind,0,&actor)) return false;
        ++clear_lens.probes;
        clear_lens.roof=kind==1 ? std::max(0.0,base[1]-hit[1]-headroom) : want;
        std::copy(key,key+4,clear_lens.roof_key);clear_lens.roof_known=true;
    }
    const double before=std::min(camera_raise,want);
    if(clear_lens.roof<before) {if(!cut) step=before-clear_lens.roof;camera_raise=clear_lens.roof;return true;}
    const double limit=std::min(want,clear_lens.roof);
    camera_raise=cut || limit-before<0.5 ? limit : before+(limit-before)*ease;
    return true;
}
// D08AH9: the flow mantle rises a whole ledge in 0.4 s, so a ceiling's or
// wall's edge behind Duke would cut the lens in at once. Its path is known: at
// its start the boom is traced along it, and where it will be blocked the lens
// comes in smoothly until then. Only ever nearer than the traced distance.
static bool mantle_flow_ahead(double q,double* step,double& now,double& seconds);   // mantle_flow.inc
static PSX_RL_OBJ struct {bool on=false;double from=0,to=0,first=0,last=0,by=1;} clear_lens_early;
PSX_RL_COPY(clear_lens_early)
static double clear_lens_flow_limit(CPUState* cpu,const double* target,const double* lens,double reach,double floor) {
    auto& e=clear_lens_early;
    double step[3],now=0,seconds=0;
    if(!clear_lens.valid || !mantle_flow_ahead(1,step,now,seconds)) {e.on=false;return reach;}
    if(!e.on || now<e.last) {
        e.on=true;e.from=e.to=clear_lens.lens;e.first=now;e.by=1;
        bool blocked=false;double before=now,end[3]={target[0],target[1],target[2]};
        for(double q:{0.25,0.35,0.45,0.55,0.7,0.85,1.0,1.4}) {
            if(q<=now)continue;
            mantle_flow_ahead(q,step,now,seconds);
            double from[3],to[3];
            for(int i=0;i<3;++i) {from[i]=target[i]+step[i];to[i]=lens[i]+step[i];}
            if(q<=1) std::copy(from,from+3,end);
            else {
                // On at his pace after the move, but only as far as he can go: with a
                // wall behind the ledge that place was inside it, and the lens came in
                // to his back on every such climb (D08AH13).
                const double ahead=clear_lens_fraction(cpu,end,from);
                if(ahead<1) break;
            }
            const double t=clear_lens_fraction(cpu,from,to);
            if(t<0)break;
            const double stand=t<1?clear_lens_stand(t*reach,floor):reach;
            if(stand<e.from-100) {if(!blocked)e.by=before;blocked=true;}
            before=q;e.to=std::min(e.to,stand);
        }
    }
    e.last=now;
    const double u=std::clamp((now-e.first)/std::max(0.3,e.by-e.first),0.0,1.0);
    return e.from+(e.to-e.from)*u*u*(3-2*u);
}
// Once per camera update, at its first easing call. sp: the 0x8003ade4 frame.
static PSX_RL int clear_lens_hang_rate; PSX_RL_COPY(clear_lens_hang_rate)
static bool clear_lens_solve(CPUState* cpu,uint32_t sp) {
    clear_lens.blocker_count=0;
    double target[3];
    if(!pivot(target)) return false;
    const bool modern=camera_follow_modern();
    const uint64_t field=input_snapshot(Context::Gameplay).sequence;
    const double follow_ms=clear_lens.valid ? 1000.0/60*std::clamp<double>((double)(field-clear_lens.field),1,15) : 0;
    clear_lens.field=field;
    double native_y=target[1],roof_step=0;
    if(modern) {
        target[1]+=camera_raise;
        if(!camera_raise_update(cpu,target,!clear_lens.valid,follow_ms,roof_step)) return false;
        native_y=target[1];target[1]-=camera_raise;
    }
    const double half=(int16_t)psx_mod_read_half(camera+0x42)/2.0;
    if(half<16 || half>1024) return false;
    // View rows as the easing uses them (orbit_constraint wrote them).
    double row[3][3];
    for(int r=0;r<3;++r)for(int k=0;k<3;++k) row[r][k]=(int16_t)psx_mod_read_half(camera+6*r+2*k)/4096.0;
    const double* forward=row[2];
    double current[3];
    for(int i=0;i<3;++i) current[i]=(int32_t)psx_mod_read_word(sp+0x28+4*i);
    // Preferred lens: the D10 boom and shoulder behind the pivot.
    double lens[3];
    for(int i=0;i<3;++i) lens[i]=target[i]-forward[i]*(radius+half)+row[0][i]*shoulder_offset;
    double reach=0;
    for(int i=0;i<3;++i) reach+=(lens[i]-target[i])*(lens[i]-target[i]);
    reach=std::sqrt(reach);
    if(reach<1) return false;
    // The lens and a ring beside it (both sides, and the vertical side away
    // from the pivot: a ceiling looking down, the floor looking up).
    const int32_t key[8]={(int32_t)target[0],(int32_t)target[1],(int32_t)target[2],
        (int32_t)psx_mod_read_half(camera+12),(int32_t)psx_mod_read_half(camera+14),(int32_t)psx_mod_read_half(camera+16),
        (int32_t)std::lround(radius),(int32_t)std::lround(shoulder_offset)};
    double clear=1;
    if(clear_lens.valid && std::equal(key,key+8,clear_lens.key) && clear_lens.reused<1) {
        clear=clear_lens.clear;++clear_lens.reused;++clear_lens.reuses;
    } else {
        clear_lens_panels_gather(target,reach);
        const double up=lens[1]<target[1]?-1:1; // row[1] points down the view
        const double ring[4][2]={{0,0},{1,0},{-1,0},{0,up}};
        for(const auto& o:ring) {
            double point[3];
            for(int i=0;i<3;++i) point[i]=lens[i]+(row[0][i]*o[0]+row[1][i]*o[1])*clear_lens_ring;
            const double t=clear_lens_fraction(cpu,target,point);
            if(t<0) return false;
            clear=std::min(clear,t);
        }
        std::copy(key,key+8,clear_lens.key);clear_lens.clear=clear;clear_lens.reused=0;
    }
    const double floor=std::min(clear_lens_attached()?clear_lens_attached_floor():clear_lens_floor(),reach);
    double goal=clear<1?std::min(reach,clear_lens_stand(clear*reach,floor)):reach;
    const double under=clear_lens_under(target,lens);
    if(under<1) goal=std::min(goal,std::max(clear_lens_minimum,under*reach));
    if(modern) {const double early=clear_lens_flow_limit(cpu,target,lens,reach,floor);if(early<goal && early<clear_lens.lens)goal=early;}
    const double now=input_clock_ms();
    const double dt=clear_lens.valid?std::clamp(now-clear_lens.ms,0.0,250.0):0;
    clear_lens.ms=now;
    // The preferred distance itself may change (Alt-wheel, menu): follow it
    // while unobstructed, as the native camera does.
    if(!clear_lens.valid || goal<=clear_lens.lens) {
        if(clear_lens.valid && goal<clear_lens.lens-1) {clear_lens.hold_ms=now+clear_lens_hold();++clear_lens.holds;}
        clear_lens.lens=goal;
    } else if(now>=clear_lens.hold_ms) {
        const double tau=clear_lens_return()/3;
        clear_lens.lens+=tau>0?(goal-clear_lens.lens)*(1-std::exp(-dt/tau)):goal-clear_lens.lens;
        if(goal-clear_lens.lens<1) clear_lens.lens=goal;
    }
    if(clear_lens.lens>=reach-1 && goal>=reach-1) clear_lens.lens=reach; // unobstructed: the native boom
    const bool seeded=clear_lens.valid && clear_lens.following;
    clear_lens.valid=true;clear_lens.goal=goal;clear_lens.reach=reach;
    // Anchor whose lens lies on the pivot->preferred-lens ray at that distance.
    const double scale=clear_lens.lens/reach;
    double anchor[3];
    for(int i=0;i<3;++i) anchor[i]=target[i]+(lens[i]-target[i])*scale+forward[i]*half;
    // Native follow lag, per view axis, from this state's rates.
    const uint32_t rates=0x800c0d4c+8*(cpu->gpr[19]&0xff);
    double eased[3],delta[3]={};
    if(modern) {
        const double sy=std::sin(inspection_yaw()),cy=std::cos(inspection_yaw());
        const double down=camera_drop_limit()*reach,up=3*down;
        double lead[3];   // how far Duke got ahead of the camera, world
        // His own movement only: the raise has its own easing.
        const double at[3]={target[0],native_y,target[2]};
        if(seeded) for(int i=0;i<3;++i) lead[i]=at[i]-clear_lens.from[i];
        else {   // after first person, a load or a cut: from where the camera is
            for(int i=0;i<3;++i) lead[i]=anchor[i]-current[i];
            clear_lens.side=clear_lens.ahead=clear_lens.drop=0;
        }
        bool cut=false;for(double v:lead) cut|=std::abs(v)>1500;
        if(cut) {clear_lens.side=clear_lens.ahead=clear_lens.drop=0;for(double& v:lead) v=0;} // a teleport
        auto rate=[&](int axis) {return std::max<int>(1,(int16_t)psx_mod_read_half(rates+2*axis));};
        auto follow=[](double v,int r) {v-=v/r;return std::abs(v)<1 ? 0 : v;};
        // D08AJ5: a pull-up's own rate is four times the hang's. The way he is
        // ahead from a shimmy goes on easing at the hang's, or the lens lurched.
        const int lens_state=cpu->gpr[19]&0xff;
        if(lens_state==6 || lens_state==7)clear_lens_hang_rate=rate(0);
        else if((lens_state!=8 && lens_state!=9) || std::abs(clear_lens.side)<8)clear_lens_hang_rate=0;
        clear_lens.side=follow(clear_lens.side+lead[0]*cy-lead[2]*sy,std::max(clear_lens_hang_rate,rate(0)));
        clear_lens.ahead=follow(clear_lens.ahead+lead[0]*sy+lead[2]*cy,rate(2));
        lead[1]+=roof_step;
        const unsigned state=cpu->gpr[19]&0xff;
        const int vertical=rate(1);
        // On the ground the native rate, in time (30 updates a second).
        const double tau=state==9 || state==10 ? camera_air_tau() : vertical>1 ? -1000.0/30/std::log(1-1.0/vertical) : 0;
        clear_lens.drop=tau>0 ? std::clamp((clear_lens.drop+lead[1])*std::exp(-std::max(follow_ms,1000.0/60)/tau),-2*up,2*down) : 0;
        if(std::abs(clear_lens.drop)<0.5) clear_lens.drop=0;
        clear_lens.shown_drop=camera_soft_lead(clear_lens.drop,down,up);
        const double behind[3]={clear_lens.side*cy+clear_lens.ahead*sy,clear_lens.shown_drop,clear_lens.ahead*cy-clear_lens.side*sy};
        for(int i=0;i<3;++i) {delta[i]=anchor[i]-behind[i]-current[i];clear_lens.from[i]=at[i];}
        clear_lens.following=true;
    } else {
        for(int r=0;r<3;++r) {
            double v=0;for(int k=0;k<3;++k) v+=row[r][k]*(anchor[k]-current[k]);
            eased[r]=clear_lens_ease((int32_t)std::lround(v),(int16_t)psx_mod_read_half(rates+2*r));
        }
        for(int k=0;k<3;++k) for(int r=0;r<3;++r) delta[k]+=row[r][k]*eased[r];
    }
    // The lens the lag leaves must be clear as well. Within the probed ring
    // and no farther out than the cleared lens, it already is.
    double placed[3],length=0,off=0;
    for(int i=0;i<3;++i) {
        placed[i]=current[i]+delta[i]-forward[i]*half;length+=(placed[i]-target[i])*(placed[i]-target[i]);
        const double aimed=target[i]+(lens[i]-target[i])*scale;
        off+=(placed[i]-aimed)*(placed[i]-aimed);
    }
    length=std::sqrt(length);
    const bool covered=std::sqrt(off)<clear_lens_ring/2 && length<=clear_lens.lens+1;
    const double placed_under=clear_lens_under(target,placed);
    if((length>floor && !covered) || placed_under<1) {
        double t=length>floor && !covered?clear_lens_fraction(cpu,target,placed):1;
        if(t<0) return false;
        if(t<1) t=clear_lens_stand(t*length,floor)/length;
        if(placed_under<1) t=std::min(t,std::max(clear_lens_minimum,placed_under*length)/length);
        if(t<1) {
            const double keep=t;
            if(keep<1) {
                for(int i=0;i<3;++i) delta[i]=target[i]+(placed[i]-target[i])*keep+forward[i]*half-current[i];
                clear_lens.lens=std::min(clear_lens.lens,keep*length);clear_lens.hold_ms=now+clear_lens_hold();
                ++clear_lens.pulls;
            }
        }
    }
    for(int r=0;r<3;++r) {
        double v=0;for(int k=0;k<3;++k) v+=row[r][k]*delta[k];
        clear_lens.view[r]=(int32_t)std::lround(v);
        psx_mod_write_word(sp+0x18+4*r,(uint32_t)clear_lens.view[r]);
    }
    ++clear_lens.updates;
    return true;
}
// 0x8002a038 entry from 0x8003ade4's three easing calls; the caller has
// checked the third-person orbit lease.
static void clear_lens_follow(CPUState* cpu,uint32_t ra,uint32_t sp) {
    const int axis=ra==0x8003af40?0:ra==0x8003af60?1:ra==0x8003af80?2:-1;
    if(axis<0 || sp!=orbit_sp-0xb8 || constraint_update!=cameras) return;
    if(clear_lens.solved!=cameras) {
        // A gap (first person, a lost lease, a load) starts from the preferred boom.
        if(clear_lens.solved+1!=cameras) clear_lens.valid=clear_lens.following=clear_lens.roof_known=false;
        clear_lens.solved=cameras;
        const auto t0=std::chrono::steady_clock::now();
        clear_lens.live=clear_lens_solve(cpu,sp);
        const uint64_t ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count();
        clear_lens.ns+=ns;clear_lens.peak_ns=std::max(clear_lens.peak_ns,ns);
        if(!clear_lens.live) {++clear_lens.declines;clear_lens.valid=clear_lens.following=false;}
    }
    if(!clear_lens.live) return;
    cpu->gpr[4]=(uint32_t)clear_lens.view[axis];cpu->gpr[5]=1;
}
// D10I: this update's boom turned with the view, so its rotation must be the
// view's own (0x80028f2c otherwise eases 0.66 of the way each update).
static bool clear_lens_rigid() {
    return camera_follow_modern() && clear_lens.live && clear_lens.solved==cameras && fp_blend==0;
}
// D10J: the pictures drawn between camera updates. Each turns the boom to the
// newest look (frame_replay.cpp apply_late), up to a few tens of degrees past
// the view the lens above was cleared for, at that view's length: turning
// beside a wall swung the drawn lens into it until the next update. The drawn
// lens is therefore held clear as well, by the same rule and ring. The query
// is guest code and cannot run at a present, so the host reads the level's
// collision (guest_collision.h); the closed panels are the last update's.
// It does not depend on the solve above: an update whose query gave no answer
// is held clear here too. Inward at once, outward after the same hold and easing.
// Developer DNTTK_DRAWN_LENS=0 leaves the drawn lens as it swung.
struct DrawnLens {bool held=false;double limit=0,ms=0,hold_ms=0;unsigned checks=0,pulls=0,solid=0;double most=0;uint64_t ns=0;};
static PSX_RL_OBJ DrawnLens drawn_lens;
PSX_RL_COPY(drawn_lens)
static double drawn_lens_clear(const double* pv,const double* to) {
    double t=clear_lens_panel_fraction(pv,to);
    const uint32_t at=psx_mod_read_word(0x800da348u);
    if(at<0x80010000u || at>0x801ff000u) return t;
    GuestCol mem;mem.col=at;
    const colview::Collision<GuestCol> col(mem,at);
    double met=1;
    if(!col.sane()) return t;
    const int hit=col.ray(pv,to,met);
    if(hit==2) {++drawn_lens.solid;return t;} // the pivot is not in open space: no answer
    return hit ? std::min(t,met) : t;
}
bool drawn_lens_hold(const double* pv,double* eye,const double* right,const double* down,double at_ms) {
    static const bool on=[] {const char* t=std::getenv("DNTTK_DRAWN_LENS");return !t || std::strcmp(t,"0");}();
    if(!on || !clear_lens_enabled() || tight_camera_enabled() || !third_person_orbit_live()) {drawn_lens.held=false;return false;}
    const auto t0=std::chrono::steady_clock::now();
    double length=0,away[3];
    for(int i=0;i<3;++i) {away[i]=eye[i]-pv[i];length+=away[i]*away[i];}
    length=std::sqrt(length);
    if(length<=1) return false;
    for(double& v:away) v/=length;
    const double far=length+clear_lens_margin,ring=clear_lens_ring*std::min(1.0,far/std::max(1.0,radius+193));
    const double side=away[1]<0?-1:1;
    const double offsets[4][2]={{0,0},{1,0},{-1,0},{0,side}};
    double clear=1;
    for(const auto& o:offsets) {
        double to[3];
        for(int i=0;i<3;++i) to[i]=pv[i]+away[i]*far+(right[i]*o[0]+down[i]*o[1])*ring;
        clear=std::min(clear,drawn_lens_clear(pv,to));
    }
    double want=length;
    if(clear<1) want=std::min(length,clear_lens_stand(clear*far,clear_lens_minimum));
    const double under=clear_lens_under(pv,eye);
    if(under<1) want=std::min(want,std::max(clear_lens_minimum,under*length));
    ++drawn_lens.checks;
    const double dt=at_ms-drawn_lens.ms;
    if(dt<0 || dt>250) drawn_lens.held=false;
    drawn_lens.ms=at_ms;
    if(want<length-1 && (!drawn_lens.held || want<=drawn_lens.limit)) {
        drawn_lens.held=true;drawn_lens.limit=want;drawn_lens.hold_ms=at_ms+clear_lens_hold();
    } else if(drawn_lens.held && at_ms>=drawn_lens.hold_ms) {
        const double tau=clear_lens_return()/3;
        drawn_lens.limit+=tau>0 ? (want-drawn_lens.limit)*(1-std::exp(-dt/tau)) : want-drawn_lens.limit;
        if(drawn_lens.limit>=length-1) drawn_lens.held=false;
    }
    const double shown=drawn_lens.held ? std::min(want,drawn_lens.limit) : want;
    drawn_lens.ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count();
    if(shown>=length-1) return false;
    ++drawn_lens.pulls;drawn_lens.most=std::max(drawn_lens.most,length-shown);
    for(int i=0;i<3;++i) eye[i]=pv[i]+away[i]*shown;
    return true;
}
static const char* clear_lens_debug_json() {
    static char text[820];
    std::snprintf(text,sizeof text,"{\"enabled\":%s,\"live\":%s,\"lens\":%.1f,\"goal\":%.1f,\"reach\":%.1f,\"floor\":%.0f,\"attached\":%s,\"updates\":%u,\"probes\":%u,\"hits\":%u,\"actors\":%u,\"pulls\":%u,\"holds\":%u,\"declines\":%u,\"reuses\":%u,\"panels\":%zu,\"panel_stops\":%u,\"us\":%llu,\"peak_us\":%llu,\"follow\":%s,\"raise\":%.1f,\"side\":%.1f,\"ahead\":%.1f,\"drop\":%.1f,\"drawn\":{\"checks\":%u,\"pulls\":%u,\"solid\":%u,\"most\":%.0f,\"us\":%llu}}",
        clear_lens_enabled()?"true":"false",clear_lens.live?"true":"false",clear_lens.lens,clear_lens.goal,clear_lens.reach,clear_lens_floor(),clear_lens_attached()?"true":"false",
        clear_lens.updates,clear_lens.probes,clear_lens.hits,clear_lens.actors,clear_lens.pulls,clear_lens.holds,clear_lens.declines,clear_lens.reuses,clear_lens_panels.size(),clear_lens_panel_stops,
        (unsigned long long)(clear_lens.ns/1000),(unsigned long long)(clear_lens.peak_ns/1000),
        clear_lens.following?"true":"false",camera_raise,clear_lens.side,clear_lens.ahead,clear_lens.shown_drop,
        drawn_lens.checks,drawn_lens.pulls,drawn_lens.solid,drawn_lens.most,(unsigned long long)(drawn_lens.ns/1000));
    return text;
}
