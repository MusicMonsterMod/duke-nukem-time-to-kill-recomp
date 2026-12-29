// D71B: Duke slides along walls as in Duke 3D (clipmove keeps the share of the
// move that runs along the wall).
//
// The original (CODE, note 644): the walk and run handlers ask the move probe
// 0x8007926c (mode 4) about a step along the heading. A wall (answer 3) leaves
// the wall's slide direction in +0x1b4/+0x1bc (unit 4096, the tangent part of
// the move) and the angle between the move and the wall's normal in +0x1c0
// (0x800671e8, 0 = head-on, 0x400 = along it).
//  - Walk 0x80053404: any wall is the obstacle action 0x80051cf0 (mantles,
//    ladders, pushables) and otherwise idle 63: Duke stops dead.
//  - Run 0x80053500: within 45 degrees of head-on the obstacle action and the
//    bump 94/95; otherwise the slide 0x8003ed40 at |v| x (4 x angle - 1024) /
//    4096 along the wall (25% at 45 degrees into it, 53% at 20, 75% at most),
//    judged again along the slide (mode 6); a refusal there is idle 63.
//
// Modernized (independent movement) asks the same probe once per update
// before the handler runs, along the requested direction, from the ground
// dispatcher. A plain wall (no object in contact, not a climbable ledge face,
// more than wall_slide_cone off head-on) whose slide direction is itself not
// a wall gives this update's slide: the handler's velocity becomes the
// tangent share of the request (v . t, Duke 3D's clipmove) and its own probe
// (mode 4, redirected by the 0x800780b4 hook) looks along the wall. The
// original still judges that step: floors, steps, drops, objects, the
// position add. Objects, ledges Duke can climb, head-on presses and corners
// keep the original answer (obstacle action, mantles, the bump, the stop).
// DNTTK_WALL_SLIDE=0 turns it off (lab A/B); DNTTK_WALL_SLIDE_TRACE=1 logs.
static PSX_RL unsigned wall_slide_plans,wall_slide_walls,wall_slide_corners,wall_slide_heads,
    wall_slide_objects,wall_slide_ledges,wall_slide_moves,wall_slide_probes,wall_slide_axis;
PSX_RL_COPY(wall_slide_plans) PSX_RL_COPY(wall_slide_walls) PSX_RL_COPY(wall_slide_corners)
PSX_RL_COPY(wall_slide_heads) PSX_RL_COPY(wall_slide_objects) PSX_RL_COPY(wall_slide_ledges)
PSX_RL_COPY(wall_slide_moves) PSX_RL_COPY(wall_slide_probes) PSX_RL_COPY(wall_slide_axis)
static PSX_RL bool wall_slide_live;          // this update's handler slides
PSX_RL_COPY(wall_slide_live)
static PSX_RL int wall_slide_ahead=-1;       // the original's answer to the last plan's probe (-1: not asked)
PSX_RL_COPY(wall_slide_ahead)
static PSX_RL_OBJ Vec2 wall_slide_dir{0,0};      // unit tangent
PSX_RL_COPY(wall_slide_dir)
static PSX_RL double wall_slide_share=1;     // the requested direction's share along it
PSX_RL_COPY(wall_slide_share)
// Head-on cone, in the game's angle units (4096 a turn): 0x100 is 22.5 degrees.
static int32_t wall_slide_cone() {
    static int32_t cone=[]{
        const char* v=std::getenv("DNTTK_WALL_SLIDE_CONE");
        return v?std::clamp((int32_t)std::lround(std::atof(v)*4096/360),0,0x3ff):0x100;
    }();
    return cone;
}
static bool wall_slide_enabled() {
    static int on=[]{const char* v=std::getenv("DNTTK_WALL_SLIDE");return v && !std::strcmp(v,"0")?0:1;}();
    return on;
}
static int wall_slide_trace() {
    static int on=[]{const char* v=std::getenv("DNTTK_WALL_SLIDE_TRACE");return v?std::max(1,std::atoi(v)):0;}();
    return on;
}
// The original move probe (mode 4) as the handler asks it: Duke's heading
// kept (the answer depends on it, not only on the probe vector: measured, a
// probe with the heading turned to the request missed walls the handler hit),
// the probe steered to `direction` by the 0x800780b4 hook as for the handler.
// The probe's player fields are put back afterwards; the slide fields are
// returned when the answer is a wall.
struct WallProbe {int32_t result=0,floor=0,angle=0;uint32_t object=0;Vec2 tangent{0,0};};
static PSX_RL bool wall_slide_steer;          // the nested probe's direction, for the 0x800780b4 hook
PSX_RL_COPY(wall_slide_steer)
static PSX_RL_OBJ Vec2 wall_slide_steer_dir{0,0};
PSX_RL_COPY(wall_slide_steer_dir)
static bool wall_slide_probe(CPUState* cpu,Vec2 direction,WallProbe& out) {
    if(guest_busy || cpu->gpr[29]<0x801f4000 || cpu->gpr[29]>0x801ffff0 ||
       g_precise_mode || g_ls_mode || g_psx_call_bail)return false;
    uint32_t saved[0x60/4];
    for(unsigned i=0;i<std::size(saved);++i)saved[i]=psx_mod_read_word(player+0x174+4*i);
    wall_slide_steer=true;wall_slide_steer_dir=direction;
    const bool ok=original_call(cpu,0x8007926c,4,&out.result);
    wall_slide_steer=false;
    out.floor=(int32_t)psx_mod_read_word(player+0x1c4);
    out.object=psx_mod_read_word(player+0x174);
    const double tx=(int32_t)psx_mod_read_word(player+0x1b4),tz=(int32_t)psx_mod_read_word(player+0x1bc);
    const double tl=std::hypot(tx,tz);
    out.tangent=tl>0?Vec2{tx/tl,tz/tl}:Vec2{0,0};
    out.angle=(int32_t)psx_mod_read_word(player+0x1c0);
    for(unsigned i=0;i<std::size(saved);++i)psx_mod_write_word(player+0x174+4*i,saved[i]);
    ++wall_slide_probes;
    return ok;
}
// Ground dispatcher (0x80048410 from 0x8004b634), before the idle, walk or run
// handler of this update. `direction` is the requested movement; `use_held`
// is E (interact) held.
static void wall_slide_plan(CPUState* cpu,Vec2 direction,bool use_held) {
    wall_slide_live=false;wall_slide_ahead=-1;
    if(!wall_slide_enabled())return;
    const unsigned animation=psx_mod_read_half(player+0x60);
    if(wall_slide_trace()>1)std::fprintf(stderr,"ttk-wall-state anim=%u mode=%u/%u flags=%08x water=%08x\n",animation,
        psx_mod_read_byte(player+0x22c),psx_mod_read_byte(player+0x22d),psx_mod_read_word(player+0x224),psx_mod_read_word(player+0x20c));
    if(!(animation==63 || (animation>=72 && animation<=79)))return;
    if(psx_mod_read_byte(player+0x22c) || psx_mod_read_byte(player+0x22d) ||
       (psx_mod_read_word(player+0x224)&0x202002c1) ||
       (psx_mod_read_word(player+0x20c) && !grounded_water_modern()))return;   // shallow water: as terrain_step_probe
    ++wall_slide_plans;
    WallProbe ahead;
    const bool probed=wall_slide_probe(cpu,direction,ahead);
    if(probed)wall_slide_ahead=ahead.result;
    if(wall_slide_trace()>1)std::fprintf(stderr,"ttk-wall-plan anim=%u pos=%d/%d dir=%.3f/%.3f ok=%d result=%d floor=%d object=%08x\n",animation,
        (int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+12),direction.x,direction.z,probed,ahead.result,ahead.floor,ahead.object);
    // 3: a wall; 1: under 880 of headroom, a wall for a standing Duke (note 617).
    if(!probed || (ahead.result!=3 && ahead.result!=1))return;
    ++wall_slide_walls;
    // The original gives no slide direction (headroom, or no floor under the
    // probe point and its normal ray missed: the slide fields are zeroed). Try the two
    // axis parts of the request instead, the larger first (the level's walls
    // run along the grid axes, note 617); the corner probe below picks one.
    const bool no_tangent=ahead.result==1 || (ahead.tangent.x==0 && ahead.tangent.z==0);
    const char* why=nullptr;
    // An object (crate, pushable, ladder, furniture): the original decides.
    if(ahead.object) {why="object";++wall_slide_objects;}
    // A floor Duke can climb (a step over 256 up to the highest grounded
    // mantle, 0x4e0) with E held: the obstacle action mantles it; keep that.
    // Without E the original only stops there (measured, LEVEL 2 rock ledge).
    else if(use_held && ahead.floor<-0x100 && ahead.floor>=-0x4e0) {why="ledge";++wall_slide_ledges;}
    double share=0;
    WallProbe along;
    if(!why && no_tangent) {
        // Head-on unless the axis part is over sin(cone) of the request.
        const double floor_share=std::sin(wall_slide_cone()*tau/4096);
        Vec2 axes[2]={{direction.x>=0?1.0:-1.0,0},{0,direction.z>=0?1.0:-1.0}};
        double parts[2]={std::fabs(direction.x),std::fabs(direction.z)};
        if(parts[1]>parts[0]) {std::swap(axes[0],axes[1]);std::swap(parts[0],parts[1]);}
        why="head-on";
        for(int k=0;k<2 && why;++k) {
            if(parts[k]<=floor_share)break;
            if(wall_slide_probe(cpu,axes[k],along) && along.result!=3 && along.result!=1) {ahead.tangent=axes[k];share=parts[k];why=nullptr;++wall_slide_axis;}
        }
        if(why)++wall_slide_heads;
    } else if(!why) {
        if(ahead.angle<=wall_slide_cone() || ahead.angle>=0x400) {why="head-on";++wall_slide_heads;}
        else {
            share=direction.x*ahead.tangent.x+direction.z*ahead.tangent.z;
            if(share<0.05)why="no tangent";
            else if(!wall_slide_probe(cpu,ahead.tangent,along) || along.result==3 || along.result==1) {why="corner";++wall_slide_corners;}
        }
    }
    if(wall_slide_trace())std::fprintf(stderr,"ttk-wall-slide anim=%u dir=%.3f/%.3f floor=%d object=%08x angle=%d tangent=%.3f/%.3f share=%.3f along=%d %s\n",
        animation,direction.x,direction.z,ahead.floor,ahead.object,ahead.angle,ahead.tangent.x,ahead.tangent.z,share,
        why?-1:along.result,why?why:"slide");
    if(why)return;
    wall_slide_dir=ahead.tangent;wall_slide_share=share;wall_slide_live=true;
}
static const char* wall_slide_debug_json() {
    static char out[360];
    std::snprintf(out,sizeof out,"{\"enabled\":%s,\"cone\":%d,\"plans\":%u,\"probes\":%u,\"walls\":%u,\"moves\":%u,\"objects\":%u,\"ledges\":%u,\"head_on\":%u,\"corners\":%u,\"axis_slides\":%u}",
        wall_slide_enabled()?"true":"false",wall_slide_cone(),wall_slide_plans,wall_slide_probes,wall_slide_walls,wall_slide_moves,
        wall_slide_objects,wall_slide_ledges,wall_slide_heads,wall_slide_corners,wall_slide_axis);
    return out;
}
