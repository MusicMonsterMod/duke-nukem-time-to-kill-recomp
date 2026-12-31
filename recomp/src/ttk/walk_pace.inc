// D08AL: WALK (DNTTK_WALK=brisk|source; original or unset leaves every path
// here untouched). documentation/726-d08al-walks-and-jump-look.md.
//
// Modernized walks in every direction with the original's forward pair 72/74,
// moved by that clip's root motion and turned to where he goes. With GROUND
// SOURCE the pace is the drive's (source_move.inc) and only the clip is ours.
// With GROUND ORIGINAL the original still decides when he starts, stops and
// turns; the step of an update is the pace here instead of the clip's, even
// from update to update, in the same two fields (+0xfc/+0x100), so its probe,
// walls, steps, drops and objects are as they were: the probe looks a fixed 275
// units ahead and so stops him at the same edges.
//
// The track 72/74 is played so that it keeps up with the walk clip shown
// (walk_look.inc), which goes by distance: its footstep events, and the
// sounds with them, fall on the boots as they land.
static PSX_RL_OBJ struct {
    bool rated;                      // this update's track step is set
    int ticks,track;                 // the update's clock ticks, and the track's for them
    double phase;bool live;          // of the walk clip, 0 to 1, the left boot landing at 0; valid
    Vec2 carry;                      // the part of a unit not moved yet
    double pace,asked;               // this update's speed; the step given to the original
    int way;                         // WalkWay of the clip shown
    unsigned last;double last_tick;  // the lower animation of the update before, and its place
    uint64_t loads;
} walk_state;
PSX_RL_COPY(walk_state)
static PSX_RL unsigned walk_seeks,walk_steps;
PSX_RL_COPY(walk_seeks) PSX_RL_COPY(walk_steps)
static WalkGait walk_gait() {
    const char* v=ttk_live_env("DNTTK_WALK");
    if(!v || !input_modernized() || !independent_camera())return WalkGait::original;
    return !std::strcmp(v,"brisk")?WalkGait::brisk:!std::strcmp(v,"source")?WalkGait::source:WalkGait::original;
}
static double land_walk_speed() {   // units a second; the drive's walk too
    const WalkGait g=walk_gait();
    return g==WalkGait::brisk?walk_brisk_speed:g==WalkGait::source?walk_source_speed:source_walk_speed;
}
// D08AL4: swimming and the jetpack go at the land walk's pace, so WALK sets all three
// (velocity units, as modern_pace, whose walk is ORIGINAL's). A run is the same with every WALK.
static double travel_pace(bool run) {
    return run || walk_gait()==WalkGait::original?modern_pace(run):land_walk_speed()*1024/ground_ticks;
}
// The most a walk leaves an edge with, in the flight's units: the original's 2048, or the pace he had.
static double walk_off_speed() {return walk_gait()==WalkGait::original?2048:std::max(2048.0,land_walk_speed()*1024/ground_ticks);}
static unsigned walk_clip(WalkGait g,int way) {return (g==WalkGait::source?110u:100u)+way;}
static double walk_cycle(WalkGait g,int way) {
    const HostClip* c=anim_host_clip(walk_clip(g,way));
    return c && c->cycle>=100?c->cycle:walk_cycle_default(g);
}
// The phase counted from the left boot's landing, as the original's clips go.
static double walk_lands() {const HostClip* c=anim_host_clip(walk_clip(walk_gait(),walk_state.way));return c?c->lands:0;}
static double walk_step_phase() {return walk_wrap(walk_state.phase-walk_lands());}
// The lower channel's place in the pair 72/74 or 76/78, in ticks; -1 elsewhere.
static double walk_track_tick() {
    const unsigned a=psx_mod_read_half(player+0x60);
    if(a!=72 && a!=74 && a!=76 && a!=78)return -1;
    const uint32_t rec=psx_mod_read_word(0x800d8328+4*psx_mod_read_half(0x800c2d64+8*a)),first=rec&0xffff,count=rec>>16;
    const uint32_t now=psx_mod_read_half(player+0x66);
    if(now<first || now>=first+count || count!=(a<76?4u:3u))return -1;
    const int each=a<76?50:30,left=std::clamp<int>(psx_mod_read_half(player+0x62),0,each);
    return (a==74?walk_track_half:a==78?run_track_half:0)+each*(now-first)+each-left;
}
// Put the track where the clip is, without its events: after a run, whose
// boots do not stand where the walk's first frame has them.
static void walk_track_seek(double tick) {
    int at=std::clamp((int)std::lround(tick),0,walk_track-1);
    const unsigned a=at<walk_track_half?72:74;at%=walk_track_half;
    const uint32_t rec=psx_mod_read_word(0x800d8328+4*psx_mod_read_half(0x800c2d64+8*a)),first=rec&0xffff,count=rec>>16;
    if(count!=4)return;
    const uint32_t k=at/50,before=psx_mod_read_word(0x800d8328+4*psx_mod_read_half(0x800c2d64+8*(a==72?74:72)));
    psx_mod_write_half(player+0x60,a);
    psx_mod_write_half(player+0x64,uint16_t(k?first+k-1:(before&0xffff)+(before>>16)-1));
    psx_mod_write_half(player+0x66,uint16_t(first+k));psx_mod_write_half(player+0x62,uint16_t(50-at%50));
    ++walk_seeks;
}
// A walk of ours: the pair 72/74, or 76/78 while the step probe has it climb a step.
static bool walk_ours() {
    const unsigned a=psx_mod_read_half(player+0x60);
    return (a==72 || a==74 || ((a==76 || a==78) && step_dispatch && !input_running())) && psx_mod_read_byte(player+0x22c)==0 &&
        walk_gait()!=WalkGait::original && !input_snapshot(Context::Gameplay).held[original_aim];
}
static void walk_pace_begin() {   // first of the player update's helpers
    walk_state.rated=false;walk_state.asked=0;
    if(psx_mod_savestate_loads()!=walk_state.loads) {walk_state={};walk_state.loads=psx_mod_savestate_loads();}
}
// The lower track's runner 0x80059db0 from the player update, as source_clip_rate.
static bool walk_clip_rate(CPUState* cpu,uint32_t ra) {
    auto& w=walk_state;
    if(w.rated || ra!=0x8005a3d4 || cpu->gpr[4]!=player+0x60 || cpu->gpr[5]!=player || cpu->gpr[7]!=0 ||
       cpu->gpr[6]!=weapon_update_sp-0x30)return false;
    const unsigned a=psx_mod_read_half(player+0x60);
    const double tick=walk_track_tick();
    if(!walk_ours() || !movement_ready() || tick<0) {w.live=false;w.last=a;w.last_tick=tick;return false;}
    const int delta=(int16_t)psx_mod_read_half(cpu->gpr[6]);
    if(delta<=0 || delta>4096)return false;
    w.rated=true;w.ticks=source_ticks();
    const auto& f=input_snapshot(Context::Gameplay);
    const double push=(f.move_x || f.move_y)?std::min(1.0,(double)std::hypot(f.move_x,f.move_y)):had_movement?std::min(1.0,std::hypot(intent.x,intent.z)):0;
    w.pace=land_walk_speed()*source_rate()*push;
    if(!w.live) {
        // From a stand the track's own first frame; from a run where its boots are.
        w.live=true;w.carry={0,0};
        if(!w.way)w.way=walk_ahead;
        w.phase=walk_lands()+((w.last==76 || w.last==78) && w.last_tick>=0?walk_phase_of_run(w.last_tick):a<76?walk_phase_of_track(tick):walk_phase_of_run(tick));
        w.phase=walk_wrap(w.phase);
    }
    w.last=a;w.last_tick=tick;
    w.track=delta;
    if(a>=76)return true;             // up a step: the run's track, at its own rate
    const double speed=source_moving()?source_speed():w.pace;
    double at=tick;
    const double phase=walk_step_phase(),off=walk_near(walk_track_of_phase(phase)-at,walk_track);
    // The track waits where it is ahead, up to a step; farther off it is put right, without its events.
    if(off>walk_track/8 || off<-walk_track/5) {at=walk_track_of_phase(phase);walk_track_seek(at);}
    w.track=walk_track_step(at,walk_wrap(phase+speed*w.ticks/ground_ticks/walk_cycle(walk_gait(),w.way)));
    psx_mod_write_half(cpu->gpr[6],(uint16_t)w.track);
    return true;
}
// GROUND ORIGINAL: the length of the step a walk or run handler is to take, for
// the part of the update its track consumed (+0xba); below zero, the clip's own.
static double walk_paced_step() {
    const auto& w=walk_state;
    const unsigned dt=psx_mod_read_half(player+0xba);
    if(!w.rated || !walk_ours() || !dt || dt>(unsigned)w.track)return -1;
    return land_walk_speed()*source_rate()*w.ticks/ground_ticks*dt/w.track;
}
static Vec2 walk_paced_round(Vec2 d) {
    auto& w=walk_state;
    const double x=d.x+w.carry.x,z=d.z+w.carry.z;
    const Vec2 out{(double)std::lround(x),(double)std::lround(z)};
    w.carry={x-out.x,z-out.z};++walk_steps;
    return out;
}
