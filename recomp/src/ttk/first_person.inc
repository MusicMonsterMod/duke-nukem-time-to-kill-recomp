// D11 first-person prototype (Modernized, independent camera only).
//
// The eye follows Duke's current neck joint. The normal-camera update, its
// four-ray obstruction solve, room and height queries all still run; only the
// requested anchor changes, as for the D06 orbit. Original details it relies on:
// - 0x80039c7c places the camera at anchor - forward*camera[+0x42]/2 (the
//   projection distance, 386 = 160/tan(22.5 deg) from the 45 degree angle at
//   camera[+0x40]), so the anchor is set that far ahead of the eye.
// - 0x8003aa48 pushes any camera closer than the word at 0x800c3c48 (768)
//   back out to that distance. Only that routine reads the word. It is relaxed
//   at that call while the eye view is blending in and restored before the
//   same camera update ends, so no save state or later frame sees it.
// - 0x8003ade4 then eases the camera toward the solved anchor per view axis:
//   0x8002a038(delta, rate) returns delta/rate, with rates from the state
//   table at 0x800c0d4c (2/5/4 on the ground). A trailing eye would put the
//   view behind Duke's neck while running, so the eye view scales those rates
//   toward 1 (no lag) as it blends in. Only the three calls from that update.
// - The world renderer flags vertices nearer than GTE H/2 (0x8002f1e0), and
//   a wall Duke faces at the original H (386) drops out to black. The render
//   loads GTE H from camera[+0x42] each frame via 0x800b4d9c (from 0x8002e4c8);
//   the eye view passes its selected FOV projection there and
//   never writes camera[+0x42]. Walls met at a steep angle can still lose the
//   polygons that reach beside or behind the eye: the renderer rejects them
//   rather than clipping, and moving the eye does not avoid it.
// - 0x800348d8 draws an actor joint by joint and skips a joint whose record
//   flag byte has bit 0 set. The head joint is flagged only between Duke's
//   draw entry and the object-list step that follows it.
// Unsupported states without the orbit lease return to the third-person orbit.
static constexpr uint32_t min_boom_word=0x800c3c48, min_boom_original=768;
// Eye above the neck pivot, in game units. It stays over the neck (not ahead
// of it) to keep the most room between the eye and a wall Duke touches.
static constexpr double eye_height=96;
// D14A developer control. The event-pump thread may change this while the
// emulation thread runs. Replay consumes the projection captured with its frame,
// never a worker's fork-time environment or a later live setting.
static std::atomic<int> fp_fov_override{0};
static PSX_RL_OBJ int override_eye_projection=fp_fov_projection(fp_fov_default);
PSX_RL_COPY(override_eye_projection)
static int launch_eye_projection() {
    static const int value=[]{
        const char* text=std::getenv("DNTTK_FP_FOV");
        double degrees=fp_fov_default;
        if(text) {fp_fov_parse(text,degrees);return fp_fov_projection(degrees);}
        // Preserve the older raw-H diagnostic only when no degree control was
        // supplied. This historical interval is not the supported slider range.
        text=std::getenv("DNTTK_FP_PROJECTION");
        char* end=nullptr;const long v=text?std::strtol(text,&end,10):0;
        return text && end!=text && end && !*end && v>=160 && v<=386 ? int(v) : fp_fov_projection(fp_fov_default);
    }();
    return value;
}
static int eye_projection() {
    if(render_override)return override_eye_projection;
    const int value=fp_fov_override.load();
    return value?value:launch_eye_projection();
}
bool first_person_set_fov(double degrees) {
    if(!fp_fov_valid(degrees))return false;
    fp_fov_override.store(fp_fov_projection(degrees));return true;
}
double first_person_fov_setting() {
    const int value=fp_fov_override.load();
    return fp_fov_degrees(value?value:launch_eye_projection());
}
bool fov_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strcmp(line,"fov") && std::strncmp(line,"fov ",4))return false;
    close=false;
    if(!input_modernized()) {say("First-person FOV: Modernized profile only");return true;}
    if(line[3]) {
        const char* value=line+4;double degrees=fp_fov_default;
        if(std::strcmp(value,"default") && !fp_fov_parse(value,degrees)) {
            say("Usage: fov [60..120|default] (horizontal degrees at 4:3; session only)");return true;
        }
        first_person_set_fov(degrees);close=true;
    }
    char text[160];std::snprintf(text,sizeof text,
        "First-person FOV %.2f degrees (4:3 horizontal; session only). Default 90; range 60-120.",first_person_fov_setting());
    say(text);return true;
}
static const char* first_person_fov_debug_json() {
    static char text[256];const int h=eye_projection();
    const int margin=std::max(0,psx_mod_widescreen_x_margin());
    std::snprintf(text,sizeof text,"{\"horizontal_43\":%.6f,\"vertical\":%.6f,\"horizontal_wide\":%.6f,\"target_h\":%d,\"margin\":%d}",
        fp_fov_degrees(h),fp_fov_degrees(h,120),fp_fov_degrees(h,(256.0+margin)/1.6),h,margin);
    return text;
}
static PSX_RL double eye_offset[3];
PSX_RL_COPY(eye_offset)
static PSX_RL bool eye_offset_valid;
PSX_RL_COPY(eye_offset_valid)
static PSX_RL_OBJ ActionPerspective fp_policy;
PSX_RL_COPY(fp_policy)
static PSX_RL bool min_boom_written;
PSX_RL_COPY(min_boom_written)
static PSX_RL uint32_t head_flag, backpack_flag;
PSX_RL_COPY(head_flag) PSX_RL_COPY(backpack_flag)
static PSX_RL uint64_t fp_updates, fp_fallbacks, head_hides, projections;
PSX_RL_COPY(fp_updates) PSX_RL_COPY(fp_fallbacks) PSX_RL_COPY(head_hides) PSX_RL_COPY(projections)
static PSX_RL int last_projection;
PSX_RL_COPY(last_projection)

static int head_joint() {
    const uint32_t desc=duke_model();
    const int joint=desc ? duke_part_joint(desc,part_neck) : -1;
    // Record byte 2 is the hierarchy level; the neck is a level-3 child of the spine.
    return joint>=0 && psx_mod_read_byte(desc+0x44+0x28*joint+2)==3 ? joint : -1;
}
static uint32_t head_record() {
    const int joint=head_joint();
    return joint>=0 ? psx_mod_read_word(player+0x40)+0x44+0x28*joint : 0;
}
static bool neck_origin(double* xyz) {
    const uint32_t mats=psx_mod_read_word(player+0x3c);
    const int joint=head_joint();
    if(joint<0 || mats<0x80010000 || mats>0x801fff00) return false;
    for(int i=0;i<3;++i) xyz[i]=(int32_t)psx_mod_read_word(mats+0x20*joint+0x14+4*i);
    return true;
}
// Restores the executable's constant, so a value that was ever captured
// relaxed (a save state or debug read mid-update) cannot become the original.
static void min_boom_restore() {
    const uint32_t value=psx_mod_read_word(min_boom_word);
    if(!min_boom_written && value>=min_boom_original) return;
    if(value<=min_boom_original) psx_mod_write_word(min_boom_word,min_boom_original);
    min_boom_written=false;
}
static void head_restore() {
    for(uint32_t* flag:{&head_flag,&backpack_flag}) {
        if(*flag) psx_mod_write_byte(*flag,psx_mod_read_byte(*flag)&~1u);
        *flag=0;
    }
}
// 0x800b4d9c(H) entry from the render's per-frame load of camera[+0x42].
// D17AY: the blend steps per game tick while the view enters or leaves the
// eye; a redraw uses the in-between blend (render_state_blend_mask).
static PSX_RL double override_projection_blend=0;
PSX_RL_COPY(override_projection_blend)
static void first_person_projection(CPUState* cpu,uint32_t ra) {
    const int original=(int16_t)psx_mod_read_half(camera+0x42);
    const double blend=render_override && replay_redraw_active() ? override_projection_blend : fp_blend;
    if(ra!=0x8002e4d0 || blend<=0 || !orbit_valid || (int32_t)cpu->gpr[4]!=original ||
       original<128 || original>1024) return;
    last_projection=(int)std::lround(original+(eye_projection()-original)*blend);
    present_trace_value("projection",last_projection);
    cpu->gpr[4]=(uint32_t)last_projection;
    ++projections;
}
// D19AM: the title's vistas through the player's own lens (the eye view's
// FOV), not the frontend's narrow third-person one (camera[+0x42], 45
// degrees): the shots are framed at the FOV a player sees the levels with.
static void title_vista_projection(CPUState* cpu,uint32_t ra) {
    if(ra!=0x8002e4d0 || psx_mod_read_half(0x800bcbb0)!=0 || !title_vista_live()) return;
    const int original=(int16_t)cpu->gpr[4];
    if(original<128 || original>1024) return;
    cpu->gpr[4]=(uint32_t)eye_projection();
}
static void first_person_release(PerspectiveReason reason) {
    if(fp_blend>0) ++fp_fallbacks;
    fp_blend=0;eye_offset_valid=false;
    PerspectiveFacts facts{};facts.selected=input_snapshot(Context::Gameplay).first_person;
    facts.denial=reason;fp_policy=resolve_perspective(facts);
    min_boom_restore();head_restore();
}
// Presentation only: never use the action lease here (pause/focus retain the
// selected view). The normal-camera owner/identity has already been checked.
// D11E1: a native swim state keeps its swimming eye through a lapse of the
// water plane (native_swim_pose_early).
static bool first_person_swimming() {
    return (in_water_early() && !shallow_land_water_early()) || native_swim_pose_early();
}
// D35E: ladder-exclusive exits can already be attached to the landing.
// Shared grab/transfer clips require the actual plain-ladder owner; a pole,
// chain or ledge with the same clip must retain its own perspective policy.
static bool first_person_ladder() {
    const unsigned a=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c), prev=psx_mod_read_byte(player+0x22d);
    if(mode==9 && prev==3 && a==108 && fp_policy.action==PerspectiveAction::Ladder)return true;
    if(mode==8 && (prev==3 || prev==8) && (a==185 || a==190))return true;
    if(!plain_ladder(object_type_flags(psx_mod_read_word(player+0x17c))))return false;
    if(mode==8 && prev==0 && a==185)return true; // ground mount before mode history catches up
    return climb_state_early() && (a==147 || a==148 || a==156 ||
        (a>=185 && a<=190) || a==207 || a==210 || a==211);
}
// D35F: pole-class ownership, not scenery names, distinguishes shared catches.
static bool first_person_pole() {
    const unsigned a=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c),prev=psx_mod_read_byte(player+0x22d);
    if(mode==9 && prev==3 && a==108 && fp_policy.action==PerspectiveAction::Pole)return true;
    if(mode==8 && (prev==3 || prev==8) && (a==191 || a==196))return true;
    if(!pole_object(object_type_flags(psx_mod_read_word(player+0x17c))))return false;
    return climb_state_early() && (a==147 || a==148 || a==154 || (a>=191 && a<=196));
}
// D35I: wall-owned catches/transfers and the exclusive mount/exit clips.
static bool first_person_wall() {
    const unsigned a=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c),prev=psx_mod_read_byte(player+0x22d);
    if(mode==9 && prev==3 && a==108 && fp_policy.action==PerspectiveAction::Wall)return true;
    if(mode==8 && (prev==3 || prev==8) && (a==197 || a==206))return true;
    if((object_type_flags(psx_mod_read_word(player+0x17c))&0x700u)!=0x100u)return false;
    if(mode==8 && prev==0 && a==197)return true;
    // D36S: a catch at a wall's corner plays the ladder family's clips (210
    // transfer, 207 bottom hang, 208/209 and 211 moves from it; note 227) on
    // the wall; without them the eye fell back to the orbit (RESISTANCE IS
    // FEUDAL room 16).
    return climb_state_early() && (a==147 || a==148 || a==155 || (a>=197 && a<=211));
}
// D35H: the D35G eye already covers overhead hangs. Split their setting
// by the attached object's climbable flags; crates and bare ledges stay Mantle.
// This predicate authorizes presentation only, never movement or attachment.
static bool first_person_overhead() {
    const unsigned a=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c),prev=psx_mod_read_byte(player+0x22d);
    const bool overhead=(object_type_flags(psx_mod_read_word(player+0x17c))&object_climbable)==0x80u;
    if(mode==9 && prev==7 && a==108)
        return overhead || fp_policy.action==PerspectiveAction::Overhead;
    return overhead && ((mode==7 && a>=149 && a<=151) || (mode==6 && (a==147 || a==148)));
}
// D35G: ledge ownership is distinct from the attached ladder/pole set.
// Water exit owns its early 8/4 or 8/5 tick before swim flags clear.
static bool first_person_mantle() {
    const unsigned a=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c),prev=psx_mod_read_byte(player+0x22d);
    // Native takeoff installs the clip before its dispatcher sets mode 8.
    if(mode==0 && (prev==0 || prev==9) && a>=134 && a<=142)return true;
    if(mode==8 && a>=134 && a<=142)
        return prev==0 || prev==4 || prev==5 || prev==6 || prev==7 || prev==8 || prev==9;
    if(mode==6 && ((a>=147 && a<=153) || a==140))   // 140: the pull-up out of the catch's own update (D08AH13)
        return prev==0 || prev==6 || prev==7 || prev==8 || prev==9;
    if(mode==7 && a>=149 && a<=153)return prev==6 || prev==7 || prev==9;
    return mode==9 && a==108 && (prev==6 || prev==7 || prev==8);
}
// Once per verified normal-camera update, after orbit_begin.
static void first_person_update(const InputFrame& f,unsigned ticks,bool acquiring=false) {
    const unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    const unsigned animation=psx_mod_read_half(player+0x60);
    PerspectiveFacts facts{};
    facts.selected=f.first_person;facts.active=f.active;
    facts.death=death_eye_state();
    facts.use=use_interaction_eye();
    facts.mirror=mirror_interaction_eye();
    // Water exit takes ownership before the lingering water flag clears.
    facts.water_exit=mode==8 && (previous==4 || previous==5) && animation>=134 && animation<=142;
    facts.mantle=first_person_mantle();facts.overhead=first_person_overhead();
    facts.wall=first_person_wall();facts.ladder=first_person_ladder();facts.pole=first_person_pole();
    facts.push=push_state_early();facts.traversal=traversal_camera_early();
    facts.committed=committed_move_early();facts.fall=unowned_fall_early();
    facts.swim=first_person_swimming();facts.jet=mode==10 && jetpack_anim(animation);
    fp_policy=resolve_perspective(facts);
    // D19V: Use and Mirror follow the global view through the default policy.
    // Only the resolved swimming owner gets this preference. Lingering water
    // flags must not apply it to a mantle, fall or another owning action.
    if(fp_policy.action==PerspectiveAction::Swimming)
        fp_policy=resolve_perspective(facts,swimming_view());
    if(fp_policy.action==PerspectiveAction::Jetpack)
        fp_policy=resolve_perspective(facts,jetpack_view());
    if(fp_policy.action==PerspectiveAction::Push)
        fp_policy=resolve_perspective(facts,push_view());
    if(fp_policy.action==PerspectiveAction::Ladder)
        fp_policy=resolve_perspective(facts,ladder_view());
    if(fp_policy.action==PerspectiveAction::Pole)
        fp_policy=resolve_perspective(facts,pole_view());
    if(fp_policy.action==PerspectiveAction::Mantle || fp_policy.action==PerspectiveAction::WaterExit)
        fp_policy=resolve_perspective(facts,mantle_view());
    if(fp_policy.action==PerspectiveAction::Wall)
        fp_policy=resolve_perspective(facts,wall_view());
    if(fp_policy.action==PerspectiveAction::Overhead)
        fp_policy=resolve_perspective(facts,overhead_view());
    const bool wanted=fp_policy.effective;
    // A newly authenticated world starts in the selected view. Never blend
    // from an unrelated old save/camera or flash a third-person load frame.
    if(acquiring)fp_blend=wanted?1.0:0.0;
    if(!wanted && fp_blend==0) {eye_offset_valid=false;return;}
    if(ticks) {
        const double blend=1-std::pow(0.7,ticks);
        fp_blend+=((wanted?1.0:0.0)-fp_blend)*blend;
        if(std::abs(fp_blend-(wanted?1.0:0.0))<0.01) fp_blend=wanted?1:0;
    }
    if(fp_blend==0) {eye_offset_valid=false;min_boom_restore();}
}
// D17C: a stable eye, and view bob as its own deliberate camera motion.
// Duke's idle and walk animations move his root (player+8) up and down (idle
// about 18 units, walking about 55) and sway the neck a few units; the eye rode
// on both, and the game's camera code turns the view toward the anchor from
// that eye (0x8002a524), so the whole room seemed to breathe while standing
// still. The eye is now placed on the original camera's pivot (player+0x7bc):
// x/z equal the root, y stays level through idle and gait and follows real
// height changes (steps, crouching, jumping, falling) at once. The head offset
// on top is smoothed over about half a second (large changes, such as a crouch
// moving the head, follow quickly). View bob is then added on purpose (D17V).
// DNTTK_VIEW_BOB: off, subtle, on (default), strong, or a scale (0..3).
// D19: parsed again when the OPTIONS screens change it.
static double view_bob_scale() {
    static PSX_RL const char* parsed=nullptr; static PSX_RL double v=1.0; static PSX_RL bool have=false;   // D24M: the text is each thread's own
    const char* t=ttk_live_env("DNTTK_VIEW_BOB");
    if(have && t==parsed) return v;
    have=true; parsed=t;
    if(!t || !*t || !std::strcmp(t,"on")) v=1.0;
    else if(!std::strcmp(t,"off") || !std::strcmp(t,"0")) v=0.0;
    else if(!std::strcmp(t,"subtle")) v=0.5;
    else if(!std::strcmp(t,"strong")) v=2.0;
    else {char* end=nullptr; const double d=std::strtod(t,&end); v=end && !*end && d>=0 && d<=3 ? d : 1.0;}
    return v;
}
// D17V: Duke 3D's view bob (EDuke32 P_ProcessInput): while Duke moves on the
// ground its phase advances a fixed 52/2048 of a turn per 30 Hz tic, and the
// eye sinks by |sin(phase)| times a depth proportional to speed, so walking
// and running share one tempo (about 1.5 dips a second) and running only
// dips deeper; no sideways sway. The D17C bob advanced its phase by distance,
// so running (5 times walking speed) dipped about 9 times a second, close to
// TTK's 30 Hz game frames, and per-frame root steps made it jitter.
// Time here is the host vblank sequence. Speed is the velocity of a glide
// that follows Duke's root: the root surges with the stride (running 57..155
// units per game frame, about 10 Hz), while Duke 3D's camera moves at an even
// speed. The glide carries a low-passed velocity, is pulled back toward the
// root, and is bounded to bob_lead ahead of it along the motion (so the eye
// never pushes far toward a wall Duke runs at) and bob_lag behind or beside
// it; when Duke stops it zeroes its velocity and settles back onto the root.
// Depth: bob_depth at walking speed (bob_walk_speed per vblank), growing as
// speed^0.43 to twice that at running speed (about 50), easing out in the air.
// View bob off keeps the plain D17C eye (no glide, no bob).
static constexpr double bob_depth=16, bob_walk_speed=10, bob_rate=26.0/2048*2*3.14159265358979;
static constexpr double bob_lead=16, bob_lag=64;
static PSX_RL double eye_rel[3], bob_phase, bob_amount, bob_last[3], bob_dip, bob_glide[2], bob_velocity[2];
PSX_RL_COPY(eye_rel) PSX_RL_COPY(bob_phase) PSX_RL_COPY(bob_amount) PSX_RL_COPY(bob_last) PSX_RL_COPY(bob_dip)
PSX_RL_COPY(bob_glide) PSX_RL_COPY(bob_velocity)
static PSX_RL uint64_t bob_frame;
PSX_RL_COPY(bob_frame)
static PSX_RL unsigned bob_still;
PSX_RL_COPY(bob_still)
// D11E: a swimming head pitches through the whole stroke (over 400 units of
// vertical pose change). Keep the eye on the body, with the floating neck's
// measured height (about 198) plus the existing 96-unit eye offset. Surface
// mode uses the water plane so the idle stroke cannot bob across it.
static constexpr double swim_eye_above_root=294;
// D11F: flight has the same measured upright neck height (about 198).
// Anchor above the root so native flight lean cannot move the eye sideways.
static constexpr double jet_eye_above_root=294;
static PSX_RL bool eye_was_root_anchored;
PSX_RL_COPY(eye_was_root_anchored)
static bool first_person_seen() {return fp_policy.effective;}
static PSX_RL double eye_reference_offset;
PSX_RL_COPY(eye_reference_offset)

static PSX_RL bool eye_rel_valid, bob_last_valid;
PSX_RL_COPY(eye_rel_valid) PSX_RL_COPY(bob_last_valid)
PSX_RL uint64_t bob_updates;
PSX_RL_COPY(bob_updates)
static constexpr double hang_setback=128;
static bool hang_eye_owner();
static bool hang_eye_setback() {
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c);
    return fp_policy.action==PerspectiveAction::Mantle && hang_eye_owner() && (mode==6 || mode==7) && a>=147 && a<=153;
}
static bool mantle_flow_eye_root();   // mantle_flow.inc (D08AH6, D08AH9)
// D24W3 (eye_clear.h): what the last camera update's eye was moved by to stay
// in open space. DNTTK_EYE_CLEAR=0 (developer) leaves the eye.
static PSX_RL double eye_held[3];
PSX_RL_COPY(eye_held)
static EyeSpace open_space_eye(const double* body,double* eye) {
    static const bool on=[]{const char* t=std::getenv("DNTTK_EYE_CLEAR");return !t || std::strcmp(t,"0");}();
    const uint32_t at=psx_mod_read_word(0x800da348u);
    if(!on || at<0x80010000u || at>0x801ff000u) return EyeSpace::solid;
    GuestCol mem;mem.col=at;
    return eye_clear(colview::Collision<GuestCol>(mem,at),body,eye);
}
// The camera update's eye, from Duke's root. A catch under a lintel can take
// the root itself through its edge for an update or two: then from the last
// eye that was in open space, for a quarter of a second at most (a scripted
// move through the level is not held back).
static PSX_RL double eye_open_last[3];
PSX_RL_COPY(eye_open_last)
static PSX_RL uint64_t eye_open_frame;
PSX_RL_COPY(eye_open_frame)
static bool body_eye_hold(const double* root,double* eye) {
    const uint64_t frame=input_host_frame();
    EyeSpace space=open_space_eye(root,eye);
    if(space!=EyeSpace::solid) eye_open_frame=frame;
    else {
        if(!eye_open_frame || frame<eye_open_frame || frame-eye_open_frame>15 ||
           std::hypot(eye[0]-eye_open_last[0],eye[1]-eye_open_last[1],eye[2]-eye_open_last[2])>600) return false;
        const double last[3]={eye_open_last[0],eye_open_last[1],eye_open_last[2]};
        space=open_space_eye(last,eye);
    }
    if(space!=EyeSpace::solid) std::copy(eye,eye+3,eye_open_last);
    return space==EyeSpace::held;
}
bool drawn_eye_hold(const double* from,double* eye) {
    if(fp_blend<1 || !fp_policy.effective || fp_policy.action==PerspectiveAction::Death) return false;
    if(std::hypot(eye[0]-from[0],eye[1]-from[1],eye[2]-from[2])>1024) return false;
    EyeSpace space=open_space_eye(from,eye);
    if(space==EyeSpace::solid) {
        // The game frame's own eye is in a wall: the original camera had it for
        // one update (the camera's owner changed as he let go of a ledge). From
        // Duke's root then.
        double root[3];
        for(int k=0;k<3;++k) root[k]=(int32_t)psx_mod_read_word(player+4+4*k);
        if(std::hypot(eye[0]-root[0],eye[1]-root[1],eye[2]-root[2])>600) return false;
        space=open_space_eye(root,eye);
    }
    if(space!=EyeSpace::held) return false;
    ++eye_drawn_holds;
    return true;
}
// Requested anchor for the eye view; false when the neck joint is unavailable.
static bool first_person_anchor(const double* forward,double* anchor) {
    double neck[3];
    if(!neck_origin(neck)) return false;
    double root[3],pivot_y=0;
    for(int i=0;i<3;++i) root[i]=(int32_t)psx_mod_read_word(player+4+4*i);
    const bool pivoted=psx_mod_read_word(camera+0x50)==player+0x7bc;
    pivot_y=pivoted ? (int32_t)psx_mod_read_word(player+0x7c0) : root[1];
    const bool mantling=(fp_policy.action==PerspectiveAction::Mantle || fp_policy.action==PerspectiveAction::Overhead || fp_policy.action==PerspectiveAction::WaterExit) && fp_policy.effective;
    const bool swimming=first_person_swimming() && !mantling;
    const bool jetting=jetpack_flying_early();
    const bool pushing=fp_policy.action==PerspectiveAction::Push && fp_policy.effective;
    const bool using_object=(fp_policy.action==PerspectiveAction::Use || fp_policy.action==PerspectiveAction::Mirror) && fp_policy.effective;
    const bool fidget=idle_fidget_eye();
    const bool climbing=(fp_policy.action==PerspectiveAction::Wall || fp_policy.action==PerspectiveAction::Ladder || fp_policy.action==PerspectiveAction::Pole) && fp_policy.effective;
    // D42: the death eye rides the neck as the body falls, to the floor.
    const bool dying=fp_policy.action==PerspectiveAction::Death && fp_policy.effective;
    const bool root_anchored=swimming || jetting || pushing || climbing || mantling || using_object || fidget || dying;
    // D08K15: the native pivot leaves Duke's root for a few updates around a
    // drop from a still stance: at the fall's first update (108 before mode 9)
    // it sat about 280 above the root, lifting the eye about 200 for that
    // update; on a crouch landing it is already on the floor while the root
    // eases down. Measure the eye's height from the root then (the dead band
    // and its easing are unchanged), so the eye travels with the body and
    // ends where an ordinary crouch puts it.
    const unsigned anchor_animation=psx_mod_read_half(player+0x60);
    const bool fall_start=anchor_animation==108 && psx_mod_read_byte(player+0x22c)==0 && psx_mod_read_byte(player+0x22d)==0;
    const bool root_height=root_anchored || fall_start || crouch_landing_eye_root() || mantle_flow_eye_root();
    if(root_height) pivot_y=root[1];
    // Rebase the previous offset when switching between root and land pivot;
    // real body travel stays immediate, only the posture difference is eased.
    if(eye_rel_valid && eye_offset_valid && root_height!=eye_was_root_anchored)
        eye_rel[1]+=eye_reference_offset-(pivot_y-root[1]);
    eye_reference_offset=pivot_y-root[1];eye_was_root_anchored=root_height;
    // Eye relative to its references: x/z to the root, y to the pivot.
    // Game Y grows downward.
    double target[3]={neck[0]-root[0],neck[1]-eye_height-pivot_y,neck[2]-root[2]};
    if(swimming) {
        target[0]=target[2]=0;
        // D11E1: without a water plane (a lapse) the surface eye keeps the body offset.
        target[1]=psx_mod_read_byte(player+0x22c)==4 && water_present_early() ?
            (int32_t)psx_mod_read_word(player+0x834)-eye_height-root[1] : -swim_eye_above_root;
    }
    if(jetting) {
        target[0]=target[2]=0;
        target[1]=-jet_eye_above_root;
    }
    // D35D: the grab leans the animated neck toward the object. Keep the
    // eye over the body at standing height; hands retain their native pose.
    // D35E uses the same stable upright offset: the native ladder root is
    // 200 units off its panel, so looking around cannot put the eye through it.
    // D35G: follow native root travel over the lip, without the animated
    // neck lean or a stale swimming plane pulling the eye into the ledge.
    // Idle gestures and committed use animations may lean or turn the neck
    // sharply. Keep a comfortable upright eye while native arms/events run.
    if(pushing || climbing || mantling || using_object || fidget) {target[0]=target[2]=0;target[1]=-294;}
    // D36H9: a ledge hang presses the root against the wall. The accepted
    // D35G framing (both hands on the lip) came from the native solver
    // pushing the eye back off the wall, which alternated while looking
    // down. Place it there directly, 128 units behind the root along Duke's
    // heading; the solver no longer moves it (first_person_unsolved_eye).
    if(hang_eye_setback()) {
        const double yaw=psx_mod_read_half(player+0x1c)*tau/4096;
        target[0]=-hang_setback*std::sin(yaw);target[2]=-hang_setback*std::cos(yaw);
    }
    if(dying) {target[0]=target[2]=0;target[1]=-death_eye_height();} // over the body (D42)
    // D15: the slow centering drift was still feeding idle neck animation into
    // the camera after locomotion stopped. Hold within the existing dead band
    // while stationary; actual travel, posture changes beyond the band and
    // pivot height changes keep their existing response. No extra camera state.
    const bool hold_centre=pgxp_mesh_geometry() && bob_last_valid &&
        root[0]==bob_last[0] && root[2]==bob_last[2];
    for(int i=0;i<3;++i) {
        // Dead band: idle breathing and gait stay inside it and are held
        // (a very slow drift keeps the moving eye centered); beyond it the eye follows
        // the excess promptly.
        const double d=target[i]-eye_rel[i],band=i==1?64.0:24.0;
        const double step=std::abs(d)>band ? (d-std::copysign(band,d))*0.5 : (hold_centre?0.0:d*0.004);
        // Swim/flight offsets converge completely, including surface clearance;
        // the land dead band would retain the previous posture indefinitely.
        const double anchored_step=d*0.5;
        eye_rel[i]=eye_rel_valid && eye_offset_valid && !dying ? eye_rel[i]+(root_anchored?anchored_step:step) : target[i];
        eye_offset[i]=eye_rel[i];
    }
    const bool was_valid=eye_offset_valid;
    eye_rel_valid=eye_offset_valid=true;
    // Deliberate view bob and glide (D17V).
    const double scale=root_anchored?0.0:view_bob_scale();
    const uint64_t frame=input_host_frame();
    const bool advanced=frame>bob_frame;
    if(scale>0 && bob_last_valid && was_valid && advanced) {
        const double frames=(double)std::min<uint64_t>(frame-bob_frame,8);
        const double d[2]={root[0]-bob_last[0],root[2]-bob_last[2]};
        const double dist=std::hypot(d[0],d[1]);
        if(dist>=400) {bob_glide[0]=bob_glide[1]=bob_velocity[0]=bob_velocity[1]=0;}   // a teleport is not a step
        else {
            // One still update can be a stride's pause; two are a stop.
            bob_still=dist==0 ? bob_still+1 : 0;
            if(bob_still>=2) bob_velocity[0]=bob_velocity[1]=0;
            else if(dist>0)
                for(int i=0;i<2;++i) bob_velocity[i]+=(d[i]/frames-bob_velocity[i])*(1-std::pow(0.9,frames));
            // Glide offset from the root: advance by the velocity, less the
            // root's own step, then pull back toward the root.
            const double pull=std::pow(0.85,frames);
            if(source_moving()) {
                // D08AK3: the ground speed is even already. The eye stays on
                // the body, so it starts and stops with it.
                for(int i=0;i<2;++i) {bob_velocity[i]=d[i]/frames;bob_glide[i]*=pull*pull;}
            } else
            for(int i=0;i<2;++i) bob_glide[i]=(bob_glide[i]+bob_velocity[i]*frames-d[i])*pull;
            const double v=std::hypot(bob_velocity[0],bob_velocity[1]);
            if(v>1e-6) {
                const double u[2]={bob_velocity[0]/v,bob_velocity[1]/v};
                const double along=std::clamp(bob_glide[0]*u[0]+bob_glide[1]*u[1],-bob_lag,bob_lead);
                const double side=std::clamp(-bob_glide[0]*u[1]+bob_glide[1]*u[0],-bob_lag,bob_lag);
                bob_glide[0]=along*u[0]-side*u[1];bob_glide[1]=along*u[1]+side*u[0];
            } else if(const double m=std::hypot(bob_glide[0],bob_glide[1]); m>bob_lag)
                for(double& g:bob_glide) g*=bob_lag/m;
        }
        // Ground locomotion only (mode 0); jumps and falls ease the dip out.
        const double v=std::hypot(bob_velocity[0],bob_velocity[1]);
        const bool ground=psx_mod_read_byte(player+0x22c)==0;
        const double target=ground && v>0.5 ?
            std::min(2.0,std::pow(v/bob_walk_speed,0.43))*std::min(1.0,v/3) : 0;
        bob_amount+=(target-bob_amount)*(1-std::pow(0.87,frames));
        if(bob_amount<0.005 && target==0) bob_amount=0;
        // Like Duke 3D, the phase holds while standing, so the next walk
        // starts from the same point at zero depth.
        if(target>0 || bob_amount>0)
            bob_phase=std::fmod(bob_phase+bob_rate*frames,3.14159265358979);
    } else if(scale<=0 || !bob_last_valid || !was_valid) {
        bob_amount=bob_glide[0]=bob_glide[1]=bob_velocity[0]=bob_velocity[1]=0;bob_still=0;
    }
    if(advanced || !bob_last_valid) {
        for(int i=0;i<3;++i) bob_last[i]=root[i];
        bob_frame=frame;
    }
    bob_last_valid=true;
    bob_dip=scale>0 ? bob_depth*bob_amount*scale*std::sin(bob_phase) : 0;   // game Y grows downward
    if(std::getenv("DNTTK_BOB_LOG"))
        std::fprintf(stderr,"[TTK bob] frame %llu root %.0f %.0f %.0f speed %.2f amount %.3f phase %.3f dip %.2f glide %.1f %.1f\n",
            (unsigned long long)frame,root[0],root[1],root[2],std::hypot(bob_velocity[0],bob_velocity[1]),bob_amount,bob_phase,bob_dip,bob_glide[0],bob_glide[1]);
    ++bob_updates;
    const double half=std::max(0,(int)(int16_t)psx_mod_read_half(camera+0x42))/2.0;
    double eye[3]={root[0]+eye_rel[0]+bob_glide[0],pivot_y+eye_rel[1]+bob_dip,root[2]+eye_rel[2]+bob_glide[1]};
    // D35F: the native root circles 225 units from the attachment axis.
    // Keep the eye over that root, independent of animated neck sway or look.
    // Wider pole boxes may need extra radial clearance; presentation only.
    if(fp_policy.action==PerspectiveAction::Pole && fp_policy.effective &&
       psx_mod_read_byte(player+0x22c)==3) {
        const uint32_t object=psx_mod_read_word(player+0x17c);
        PoleAxis axis;int16_t box[8];
        if(pole_object(object_type_flags(object)) && pole_axis(object,axis) && ladder_box(object,box)) {
            const double dx=eye[0]-axis.x,dz=eye[2]-axis.z,r=std::hypot(dx,dz);
            const double clearance=std::hypot((box[4]-box[0])/2.0,(box[6]-box[2])/2.0)+32;
            if(r>1 && r<clearance) {
                eye[0]=axis.x+dx*clearance/r;eye[2]=axis.z+dz*clearance/r;
            }
        }
    }
    // D24W3: in open space whatever Duke's body does (eye_clear.h). The death
    // eye rides to the floor on its own.
    if(!dying) {
        double open[3];
        for(int i=0;i<3;++i) open[i]=eye[i]+(was_valid ? eye_clear_left(eye_held[i]) : 0);
        if(body_eye_hold(root,open)) {++eye_holds;eye_hold_most=std::max(eye_hold_most,std::hypot(open[0]-eye[0],open[1]-eye[1],open[2]-eye[2]));}
        for(int i=0;i<3;++i) {eye_held[i]=open[i]-eye[i];eye[i]=open[i];}
    } else eye_held[0]=eye_held[1]=eye_held[2]=0;
    if(std::getenv("DNTTK_EYE_TRACE"))
        std::fprintf(stderr,"[TTK eye] frame %llu anim %u mode %u action %d root %.0f %.0f %.0f eye %.0f %.0f %.0f rel %.0f %.0f %.0f neck %.0f %.0f %.0f held %.0f %.0f %.0f anchored %d drawn %d %d %d pitch %.3f\n",(unsigned long long)frame,anchor_animation,
            (unsigned)psx_mod_read_byte(player+0x22c),(int)fp_policy.action,root[0],root[1],root[2],eye[0],eye[1],eye[2],eye_rel[0],eye_rel[1],eye_rel[2],neck[0],neck[1],neck[2],eye_held[0],eye_held[1],eye_held[2],root_anchored,
            (int32_t)psx_mod_read_word(camera+0x64),(int32_t)psx_mod_read_word(camera+0x68),(int32_t)psx_mod_read_word(camera+0x6c),std::asin(std::clamp(forward[1],-1.0,1.0))*180/3.14159265358979);
    for(int i=0;i<3;++i) anchor[i]=eye[i]+forward[i]*half;
    ++fp_updates;
    return true;
}
// 0x8003aa48 entry: relax the original minimum boom while the eye blends in.
// Restored at the camera update's next hooks (0x8002a038, 0x8002a7fc).
static void first_person_constraint() {
    if(fp_blend<=0) {min_boom_restore();return;}
    // Anything above the original is not ours to change.
    if(psx_mod_read_word(min_boom_word)>min_boom_original) return;
    psx_mod_write_word(min_boom_word,(uint32_t)std::lround(min_boom_original*(1-fp_blend)));
    min_boom_written=true;
}
// D36H9: the ledge (Mantle) eye sits over Duke's root, inside his own hull,
// or at the hang setback over open air. The native solver casts four rays
// from his pivot to the requested point (the eye plus the native forward
// distance), which looking down from a hang lies in the lip: the nearest hit
// (0x8003a5e0) alternated between two positions about 84 units apart from
// tick to tick, and the eye and the camera-attached arms jumped with it.
// Once the eye is fully blended in, the easing (0x8002a038, view-space
// deltas from 0x800b444c) takes the requested delta instead, rotated by the
// same camera rows. Blends, third person, overhead bars (eye above a
// ceiling hang) and the other owners keep the native solve.
static bool hang_eye_owner() {
    // Developer A/B only: DNTTK_FP_HANG_EYE=native keeps the native solve.
    static const bool native=[]{const char* t=std::getenv("DNTTK_FP_HANG_EYE");return t && !std::strcmp(t,"native");}();
    return !native && fp_blend>=1 && fp_policy.effective && fp_policy.action==PerspectiveAction::Mantle;
}
// D14G1: the surface swim eye (mode 4) sits over Duke's root at the water
// plane. Looking steeply down beside a wall, the native rays to the eye plus
// its forward distance met the wall and pulled the eye about 180 units down
// and back toward the pivot, behind Duke's own hips (player UI slot 9). It
// takes the requested eye as the hang does. Underwater keeps the native solve.
// Developer A/B only: DNTTK_FP_SWIM_EYE=native.
static bool swim_eye_owner() {
    static const bool native=[]{const char* t=std::getenv("DNTTK_FP_SWIM_EYE");return t && !std::strcmp(t,"native");}();
    return !native && fp_blend>=1 && fp_policy.effective && fp_policy.action==PerspectiveAction::Swimming &&
        psx_mod_read_byte(player+0x22c)==4;
}
static bool unsolved_eye_owner() {return hang_eye_owner() || swim_eye_owner();}
static void first_person_unsolved_eye(CPUState* cpu,uint32_t ra,uint32_t sp) {
    if(!hang_eye_request || !orbit_valid || sp!=orbit_sp-0xb8 || !unsolved_eye_owner())return;
    const int axis=ra==0x8003af40?0:ra==0x8003af60?1:ra==0x8003af80?2:-1;
    if(axis<0)return;
    double view=0;
    for(int k=0;k<3;++k)view+=int16_t(psx_mod_read_half(camera+6*axis+2*k))/4096.0*hang_eye_delta[k];
    cpu->gpr[4]=uint32_t(int32_t(std::lround(view)));
    if(axis==2)hang_eye_request=false;
}
// D24W3: the native solve looks along the view, not at the eye itself, and
// can take an eye that was in open space out of it. The point the camera is
// about to be put at, `half` behind the solved anchor, is held as the
// requested one was; the correction goes into the same three view deltas.
static PSX_RL double eye_shift[3];
PSX_RL_COPY(eye_shift)
static void first_person_solved_eye(CPUState* cpu,uint32_t ra,uint32_t sp) {
    const int axis=ra==0x8003af40?0:ra==0x8003af60?1:ra==0x8003af80?2:-1;
    if(axis<0 || !orbit_valid || sp!=orbit_sp-0xb8 || fp_blend<1 || !fp_policy.effective || fp_policy.action==PerspectiveAction::Death) return;
    double row[3][3];
    for(int r=0;r<3;++r) for(int k=0;k<3;++k) row[r][k]=int16_t(psx_mod_read_half(camera+6*r+2*k))/4096.0;
    if(axis==0) {
        const double half=std::max(0,(int)(int16_t)psx_mod_read_half(camera+0x42))/2.0;
        double root[3],eye[3],open[3];
        for(int k=0;k<3;++k) {
            double delta=hang_eye_request ? hang_eye_delta[k] : 0;
            if(!hang_eye_request) for(int r=0;r<3;++r) delta+=row[r][k]*(int32_t)psx_mod_read_word(sp+0x18+4*r);
            root[k]=(int32_t)psx_mod_read_word(player+4+4*k);
            open[k]=eye[k]=(int32_t)psx_mod_read_word(sp+0x28+4*k)+delta-row[2][k]*half;
        }
        const bool held=body_eye_hold(root,open);
        if(held) ++eye_solved_holds;
        for(int k=0;k<3;++k) eye_shift[k]=held ? open[k]-eye[k] : 0;
    }
    const double view=row[axis][0]*eye_shift[0]+row[axis][1]*eye_shift[1]+row[axis][2]*eye_shift[2];
    cpu->gpr[4]+=(uint32_t)(int32_t)std::lround(view);
}
// 0x8002a038 entry from the normal camera's follow easing (0x8003ade4 frame).
static PSX_RL uint64_t fp_follows;
PSX_RL_COPY(fp_follows)
static void first_person_follow(CPUState* cpu,uint32_t ra,uint32_t sp) {
    if(fp_blend<=0 || !orbit_valid || (ra!=0x8003af40 && ra!=0x8003af60 && ra!=0x8003af80) ||
       sp!=orbit_sp-0xb8) return;
    const int32_t rate=(int32_t)cpu->gpr[5];
    if(rate<=1 || rate>64) return;
    cpu->gpr[5]=(uint32_t)std::max<int32_t>(1,(int32_t)std::lround(rate*(1-fp_blend)));
    ++fp_follows;
}
// 0x800348d8 entry for Duke (duke) under the normal camera (eye), and the list
// step after it.
// D11C: a save state captured between Duke's draw entry and that list step
// keeps bit 0 set, and after a load nothing owns it. The original never sets
// bit 0 on a joint record (its only joint flag writes set bit 4, 0x8009d974 and
// 0x800a33c8; no overlay writes the flag byte), so an unowned bit here is a
// stale hide of ours and is cleared, in either view.
static PSX_RL uint64_t head_reclaims;
PSX_RL_COPY(head_reclaims)
static void first_person_draw(bool duke,bool eye) {
    head_restore();
    if(!duke) return;
    // Any joint: builds before D11D hid joint 9, which in the cowboy model is
    // not the head, so a save state from them can carry a stale bit there.
    if(const uint32_t desc=duke_model())
        for(unsigned j=0;j<duke_joints;++j) {
            const uint32_t r=desc+0x44+0x28*j;
            if(psx_mod_read_byte(r)&1) {psx_mod_write_byte(r,psx_mod_read_byte(r)&~1u);++head_reclaims;}
        }
    const uint32_t record=head_record();
    if(!record) return;
    if(!eye || fp_blend<0.5 || !orbit_valid) return;
    psx_mod_write_byte(record,psx_mod_read_byte(record)|1);
    head_flag=record;++head_hides;
    // D36K: the pitched swim body carries the back-mounted pack through the
    // eye. Hide only its semantic joint in this primary swimming draw. The
    // native pose, attachment and third-person/reflection draws stay intact.
    if(fp_policy.effective && fp_policy.action==PerspectiveAction::Swimming)
        if(const uint32_t desc=duke_model()) {
            const int joint=duke_part_joint(desc,part_backpack);
            if(joint>=0) {
                backpack_flag=desc+0x44+0x28*joint;
                psx_mod_write_byte(backpack_flag,psx_mod_read_byte(backpack_flag)|1);
            }
        }
}

// D12 first-person weapon: Duke's own right hand joint and the original
// weapon mesh, drawn in front of the eye. 0x800348d8 draws each joint after
// 0x800292a0(camera, joint matrix) loads the GTE transform (camera+0x20 times
// the joint matrix) and returns the joint depth; a joint nearer than GTE H is
// skipped with everything attached to it. In the eye view the hand (model
// record byte +0x33, joint 7) is within about 100 of the eye, so neither it
// nor the weapon was drawn. After the hand's own mesh the same loop draws, for
// that joint only:
// - 0x80033e40(hand matrix, weapon mesh, player+0x238, player+0x856) when
//   player+0x3b8 is 2 (weapon), the mesh from the slot table 0x800c4590;
// - 0x800341e4(hand matrix, slot, camera, muzzle offset) when player word 0
//   has bit 3: the muzzle flash, placed from the hand matrix;
// - 0x80033f5c(hand matrix, slot, camera) when player+0x3b8 is 1 (held item).
// Each of those calls, and the hand's 0x800292a0 call, gets a private copy of
// the live hand matrix instead: its animation (draw, recoil, reload) in a
// level view frame, pushed forward past the near cull, with the view pitch
// applied. Duke's joint matrices are never written.
static constexpr uint32_t hand_record_byte=0x33;
static PSX_RL uint32_t weapon_matrix;
PSX_RL_COPY(weapon_matrix)
// D49: the drawn barrel tip in the view frame, from this composition's Duke draw.
static PSX_RL bool fp_muzzle_ok;
PSX_RL_COPY(fp_muzzle_ok)
static PSX_RL double fp_muzzle_view[3];
PSX_RL_COPY(fp_muzzle_view)
// Duke's draw, from its entry (0x800348d8, ra 0x8003769c) to the list step
// after it (0x8001ca4c, ra 0x800376b4). duke_drawing is not usable here: the
// draw's own callees reach 0x8001ca4c before the joint loop.
static PSX_RL bool weapon_duke_draw, weapon_live;
PSX_RL_COPY(weapon_duke_draw) PSX_RL_COPY(weapon_live)
static PSX_RL bool display_hand_done;
PSX_RL_COPY(display_hand_done)
// From the hand joint's transform to the next joint's: the hand mesh and its
// attached draws, which the near-clip object path draws on top (D12).
static PSX_RL_OBJ LimbPresentation limb_draw;
PSX_RL_COPY(limb_draw)
// Native actor-loop brightness (s2) is reused after the transform hook by
// 0x8003505c, including per-joint tint paths. Restore only at the next joint
// in this same actor stack frame, never in an attached mesh's register frame.
struct JointLightSave { bool active=false; uint32_t sp=0,brightness=0; };
static PSX_RL_OBJ JointLightSave joint_light_save;
PSX_RL_COPY(joint_light_save)
static PSX_RL uint64_t weapon_hands, weapon_draws, weapon_flashes, weapon_items;
PSX_RL_COPY(weapon_hands) PSX_RL_COPY(weapon_draws) PSX_RL_COPY(weapon_flashes) PSX_RL_COPY(weapon_items)
// Placement in the level view frame (x right, y down, z ahead). The pistol's
// firing pose puts the hand at about (84, 120, 257) from the eye; that pose is
// drawn at the anchor, and the animation's motion about it is scaled by the
// motion factor, so the drawn-weapon rest pose (hand at the shoulder, gun
// raised) and recoil stay visible without filling the view.
// Developer tuning only (not saved): DNTTK_FP_WEAPON=x,y,z anchor and
// DNTTK_FP_WEAPON_MOTION=0..1.
static constexpr double weapon_reference[3]={84,120,257};
// Per-weapon display offsets (presentation only), view units as above. Slot 7
// holds its grip far right and low. Slot 8 (key 5) is the twin cannon
// launcher: framed like Duke 3D's Devastator (user reference, 2026-09-29),
// low and tilted muzzle-up so the two cannons rise from the bottom corners and
// the block joining them stays a strip at the bottom edge. The hand joint must
// stay deeper than the loop's near cull (GTE H, 256), which limits how close
// the weapon can sit; a 1.2 scale widens it instead.
// Playtest passes (user, 2026-09-29): the shotgun (slot 5, key 3) turns in a
// little so barrel and pump show, muzzle raised toward the crosshair; the
// gatling (slot 7, key 4) sits at the bottom edge, muzzle raised toward the
// crosshair; the double barrel (slot 6, key 9) gets a slight raise;
// the throwing blades (slots 1 and 2) lean forward so they read as blades;
// the pistol (slot 4) and knife (slot 1) sit low enough that the glove's cut
// wrist is below the screen edge, so no floating hand shows;
// the energy weapon (slot 10, key 7) and freezer (slot 11, key 0) are scaled
// up and tilted so more of the barrel and tip show (they cannot come closer:
// the hand joint would fall inside the loop's near cull).
static constexpr double weapon_slot_offset[32][3]={
    {},{-60,60,0},{},{},{-10,65,0},{30,10,0},{},{110,80,290},{-20,240,-100},{},{0,-20,0},{0,-20,0},
};
// Per-weapon display tilt (degrees: pitch about the level x axis, negative
// raises a forward-pointing muzzle and lowers the grip; yaw, positive turns
// the muzzle right; roll),
// applied about the grip in the level frame. Developer override:
// DNTTK_FP_WEAPON_TILT<n>=pitch,yaw,roll.
static constexpr double weapon_slot_tilt[32][3]={{},{-30,-20,40},{-40,0,0},{},{-10,0,0},{-16,-15,6},{-6,0,0},{-12,-8.8,16},{42,0,0},{},{-12,0,0},{-12,-10,0}};
// D49F: slot 7 (the Gatling Gun, and its upgrade the Laser Gatling, record
// 28, which shares the framing) was yawed -26 so its side showed. Once the
// Laser Gatling's bolts flew visibly from the drawn barrel to the crosshair
// point, that put the barrel 30 degrees (on screen) off the bolts' line. Both
// Gatlings now use the same pose turned in by yaw alone (-26 to -8.8), so the
// barrel's line on screen runs through the crosshair (its axis meets the view
// ray about 2700 units out); pitch and roll, and with them the accepted raised
// muzzle and side view, are kept. Display only.
// With "boltlaunch off" both Gatlings keep the old pose, so one switch
// compares before and after; redraw workers take the live frame's switch from
// the render state.
static constexpr double gatling_old_tilt[3]={-12,-26,16};
static PSX_RL int laser_toe_in_replay=-1;
PSX_RL_COPY(laser_toe_in_replay)
static bool laser_toe_in() {return laser_toe_in_replay>=0 ? laser_toe_in_replay!=0 : aim_bolt_launch_enabled();}
static const double* slot_tilt(unsigned slot) {
    static double table[32][3];
    static const bool parsed=[]{
        for(unsigned s=0;s<32;++s) {
            for(int i=0;i<3;++i) table[s][i]=weapon_slot_tilt[s][i];
            char name[32];std::snprintf(name,sizeof name,"DNTTK_FP_WEAPON_TILT%u",s);
            const char* text=std::getenv(name);double v[3];
            if(text && std::sscanf(text,"%lf,%lf,%lf",&v[0],&v[1],&v[2])==3)
                for(int i=0;i<3;++i) table[s][i]=std::clamp(v[i],-180.0,180.0);
        }
        return true;
    }();
    (void)parsed;return table[slot];
}
// Per-weapon display scale for the weapon mesh (the original draw's own scale
// argument, a3 of 0x80033e40, 4096 = 1). The eye-view copy draws with the
// mesh's stored vertex colors, so scale does not change its shading.
// Developer override: DNTTK_FP_WEAPON_SCALE<n>=factor.
static constexpr double weapon_slot_scale[32]={0,0,0,0,0,0,0,0,1.2,0,1.4,1.4};
static double slot_scale(unsigned slot) {
    static double table[32];
    static const bool parsed=[]{
        for(unsigned s=0;s<32;++s) {
            table[s]=weapon_slot_scale[s]>0?weapon_slot_scale[s]:1;
            char name[32];std::snprintf(name,sizeof name,"DNTTK_FP_WEAPON_SCALE%u",s);
            const char* text=std::getenv(name);char* end=nullptr;
            const double v=text?std::strtod(text,&end):0;
            if(text && end && !*end && v>=0.25 && v<=4) table[s]=v;
        }
        return true;
    }();
    (void)parsed;return slot<32?table[slot]:1;
}
// D49G: what sits at the drawn barrel scales with the mesh. The slot's muzzle
// vector (shorts at 0x800c45b0 + slot*0x2c, the third-person tip) is in the
// mesh's units at the original scale; the eye view draws the Energy Weapon and
// Freezer at 1.4 and slot 8 at 1.2 about the hand, so their tips stood 1.4
// times as far out as the muzzle flash, the beam's root and the D49E/F bolt
// point: the Energy Weapon's 140 units back inside the barrel (hidden by the
// gun since D36O depth-tests it, the beam then left the barrel's side).
// Display only; DNTTK_FP_MUZZLE_SCALE=0 (A/B) keeps the unscaled vector.
static unsigned weapon_view_slot();
static double drawn_muzzle_scale() {
    static const int on=ttk_env_switch("DNTTK_FP_MUZZLE_SCALE");
    return on ? slot_scale(weapon_view_slot()) : 1.0;
}
static PSX_RL uint32_t drawn_muzzle_vector;   // guest copy for the flash's a3 (three shorts)
PSX_RL_COPY(drawn_muzzle_vector)
static PSX_RL uint64_t muzzle_scaled_flashes;
PSX_RL_COPY(muzzle_scaled_flashes)
// Developer tuning only (not saved): DNTTK_FP_WEAPON_SLOT<n>=x,y,z replaces a
// slot's offset.
static const double* slot_offset(unsigned slot) {
    static double table[32][3];
    static const bool parsed=[]{
        for(unsigned s=0;s<32;++s) {
            for(int i=0;i<3;++i) table[s][i]=weapon_slot_offset[s][i];
            char name[32];std::snprintf(name,sizeof name,"DNTTK_FP_WEAPON_SLOT%u",s);
            const char* text=std::getenv(name);double v[3];
            if(text && std::sscanf(text,"%lf,%lf,%lf",&v[0],&v[1],&v[2])==3)
                for(int i=0;i<3;++i) table[s][i]=std::clamp(v[i],-2000.0,2000.0);
        }
        return true;
    }();
    (void)parsed;return table[slot];
}
static const double* weapon_anchor() {
    static double value[3]={110,150,520};
    static const bool parsed=[]{
        const char* text=std::getenv("DNTTK_FP_WEAPON");double v[3];
        if(text && std::sscanf(text,"%lf,%lf,%lf",&v[0],&v[1],&v[2])==3)
            for(int i=0;i<3;++i) value[i]=std::clamp(v[i],i==2?128.0:-1000.0,2000.0);
        return true;
    }();
    (void)parsed;return value;
}
static double weapon_motion() {
    static const double value=[]{
        const char* text=std::getenv("DNTTK_FP_WEAPON_MOTION");char* end=nullptr;
        const double v=text?std::strtod(text,&end):0;
        return text && end && !*end && v>=0 && v<=1 ? v : 0.5;
    }();
    return value;
}
static bool weapon_view_enabled() {
    static const bool value=[]{const char* t=std::getenv("DNTTK_FP_WEAPON_VIEW");return !(t && t[0]=='0' && !t[1]);}();
    return value;
}
static uint32_t hand_matrix() {
    const uint32_t desc=psx_mod_read_word(player+0x40),mats=psx_mod_read_word(player+0x3c);
    if(desc<0x80010000 || desc>0x801fff00 || mats<0x80010000 || mats>0x801fff00 ||
       psx_mod_read_byte(desc)!=duke_joints) return 0;
    const unsigned hand=psx_mod_read_byte(desc+hand_record_byte);
    return hand<duke_joints ? mats+0x20*hand : 0;
}
static void fade_restore(CPUState* cpu);
static void fade_clear(CPUState* cpu);
static bool kick_leg_joint(CPUState* cpu);
// End a verified draw scope with restoration; world/replay replacement instead
// discards ownership without restoring bytes into a different RAM image.
static void limb_scope_end(CPUState* cpu) {fade_restore(cpu);limb_draw={};}
static PSX_RL bool motion_frame_done;   // D36N: the motion layer stepped in this live frame
PSX_RL_COPY(motion_frame_done)
static void limb_scope_forget() {limb_draw={};joint_light_save={};weapon_live=false;weapon_duke_draw=false;display_hand_done=false;motion_frame_done=false;}
static void limb_claim(CPUState* cpu,LimbOwner owner,int part,bool bridge=false) {
    limb_draw=limb_presentation(owner,part,bridge);
    // D14A: widening past H=256 admits the native root through its H cutoff.
    // Its draw then enables close-camera subtractive fade (0x80034e18), making
    // otherwise correctly clipped contact arms vanish. Correct only that fade
    // in the existing per-joint scope, using Duke's environment brightness and
    // preserving intentional translucent effects. Native pose/world depth stay.
    // D14F: derive the lower H bound from the supported world-FOV maximum.
    const unsigned h=cpu->gte_ctrl[26]&0xffff;
    if(owner==LimbOwner::Interaction && h>=unsigned(fp_fov_projection(fp_fov_max)) && h<256)
        limb_draw.light=LimbLight::CorrectProximityFade;
    if(limb_draw.light==LimbLight::CorrectProximityFade) fade_clear(cpu);
}
static void weapon_release() {weapon_live=false;limb_scope_end(nullptr);}
// Refreshed at every Duke draw, including replay workers. The weapon draw
// replaces this fallback with the native per-joint environment color.
static PSX_RL uint32_t biomask_light;
PSX_RL_COPY(biomask_light)
static void weapon_draw_bounds(bool duke_entry,bool list_step_after_duke) {
    joint_light_save={}; // the native actor epilogue restores its caller's s2
    if(duke_entry) {
        const uint32_t b=psx_mod_read_byte(player+0x1b);
        biomask_light=b|b<<8|b<<16;
    }
    const bool mask=list_step_after_duke && weapon_duke_draw && first_person_view_live() &&
        fp_blend>=0.999 && gameplay_context() && player_identity_ready() &&
        (psx_mod_read_half(player+0x35c)&2) && (int16_t)psx_mod_read_half(player+0x32)>0;
    if(list_step_after_duke && (psx_mod_read_half(player+0x35c)&2) && !psx_mod_replay_active() && std::getenv("DNTTK_MASK_TRACE"))
        std::fprintf(stderr,"mask-draw gate=%d duke=%d fp=%f orbit=%d game=%d ident=%d face=%u\n",mask,weapon_duke_draw,fp_blend,orbit_valid,gameplay_context(),player_identity_ready(),psx_mod_read_half(player+0x854));
    const bool frozen=list_step_after_duke && weapon_duke_draw && first_person_view_live() &&
        fp_policy.effective && fp_blend>=0.999 && frozen_eye_state() &&
        player_identity_ready() && psx_mod_read_half(0x800bcbb0)==1 &&
        !psx_mod_read_half(0x800d2540);
    if(duke_entry) {weapon_duke_draw=true;fp_muzzle_ok=false;}
    if(list_step_after_duke) weapon_duke_draw=false;
    replay_body_camera(duke_entry); // D14H: no-op outside late first-person redraws
    if(list_step_after_duke) replay_beam_roots(); // D49: no-op outside late first-person redraws
    replay_quake_camera(duke_entry); // D44A: no-op without a first-person earthquake
    if(duke_entry || list_step_after_duke) {display_hand_done=false;motion_frame_done=false;weapon_release();near_clip_viewmodel_flush();}
    if(mask && psx_mod_read_half(player+0x35e) && psx_mod_read_half(player+0x854)==2)
        near_clip_biomask(bob_dip,biomask_light);
    // D39E: Polymorph draws frozen blue as a present tint (damage_flash.inc);
    // these PS1 quads remain Classic's.
    if(frozen && screen_flash_classic())near_clip_frozen_tint();
}
// Ready pose (default). At rest Duke carries a drawn weapon raised (pistol)
// or across his body (shotgun), which from the eye shows the weapon's side or
// points it off screen. Each weapon's firing pose (the first frame that draws
// its muzzle flash, 0x800341e4) is recorded per slot: the hand relative to
// Duke's torso (the spine part, the arms' parent) and the torso's pose relative to a
// level eye. The weapon is held in that pose in front of the eye, with a
// short kick on each flash frame; the original flash stays attached to it.
// Seeds: firing poses measured in this build (d12 weapon survey, standing,
// level view). A weapon without a seed records its pose at its first shot in
// first person and uses the pistol's torso pose until then.
// DNTTK_FP_WEAPON_POSE=animated shows the live pose throughout.
struct FirePose { bool known; double q[4]; double rel[3]; double torso_q[4]; double torso[3]; bool seeded; };
// Survey 2026-09-29 (street, standing, level view): first muzzle-flash frame.
// Slots 9 and 10 fire from the carry pose, so the ready pose changes nothing.
// Survey 2026-09-29 (street, standing, level view): first muzzle-flash frame.
// Slots 9 and 10 fire from their carry pose.
static PSX_RL_OBJ FirePose fire_poses[32]={
    {},
    {},
    {},
    {},
    {true,{0.7082,0.6628,-0.2209,-0.1015},{84.7,-149.7,263.4},{0.9992,-0.0398,0.0000,-0.0000},{-0.1,283.0,-28.3},true}, // 4 pistol
    {true,{0.7138,0.6955,0.0065,0.0820},{123.2,-77.3,24.5},{0.9992,-0.0398,0.0000,-0.0000},{-0.1,283.0,-29.7},true}, // 5 shotgun
    {true,{0.7138,0.6955,0.0063,0.0821},{124.0,-77.1,24.7},{0.9994,-0.0344,0.0000,-0.0001},{0.6,283.0,-26.2},true}, // 6
    {true,{0.7033,0.7107,0.0117,-0.0118},{149.5,-65.8,31.7},{0.9992,-0.0398,0.0000,-0.0000},{-1.5,283.0,-28.3},true}, // 7
    {true,{0.5829,0.8123,0.0116,0.0154},{77.9,-209.6,157.0},{0.9992,-0.0398,0.0000,-0.0000},{-0.1,283.0,-28.3},true}, // 8
    {true,{0.6855,0.7262,-0.0094,0.0524},{104.3,-50.7,65.0},{0.9994,-0.0344,0.0000,-0.0001},{0.6,282.0,-26.2},true}, // 9
    {true,{0.6855,0.7262,-0.0094,0.0524},{104.3,-50.7,65.0},{0.9994,-0.0344,0.0000,-0.0001},{0.6,284.0,-26.2},true}, // 10
    {true,{0.7068,0.7073,0.0060,-0.0097},{145.3,-65.2,42.5},{0.9994,-0.0344,0.0000,-0.0001},{-0.1,283.0,-25.5},true}, // 11
};
PSX_RL_COPY(fire_poses)
static bool weapon_ready_pose() {
    static const bool value=[]{const char* t=std::getenv("DNTTK_FP_WEAPON_POSE");return !(t && std::strcmp(t,"animated")==0);}();
    return value;
}
static PSX_RL double live_q[4], live_rel[3], live_torso_q[4], live_torso[3];
PSX_RL_COPY(live_q) PSX_RL_COPY(live_rel) PSX_RL_COPY(live_torso_q) PSX_RL_COPY(live_torso)
static PSX_RL bool live_valid;
PSX_RL_COPY(live_valid)
static PSX_RL uint64_t weapon_readies, poses_recorded;
PSX_RL_COPY(weapon_readies) PSX_RL_COPY(poses_recorded)
using Mat3=double[3][3];
static void mat_mul(const Mat3 a,const Mat3 b,Mat3 out) {
    double t[3][3];
    for(int r=0;r<3;++r) for(int k=0;k<3;++k) t[r][k]=a[r][0]*b[0][k]+a[r][1]*b[1][k]+a[r][2]*b[2][k];
    std::memcpy(out,t,sizeof t);
}
// Unit quaternion (w, x, y, z) of a rotation matrix, and back.
static void mat_quat(const Mat3 m,double* q) {
    const double tr=m[0][0]+m[1][1]+m[2][2];
    if(tr>0) {const double s=std::sqrt(tr+1)*2;q[0]=s/4;q[1]=(m[2][1]-m[1][2])/s;q[2]=(m[0][2]-m[2][0])/s;q[3]=(m[1][0]-m[0][1])/s;}
    else if(m[0][0]>m[1][1] && m[0][0]>m[2][2]) {const double s=std::sqrt(1+m[0][0]-m[1][1]-m[2][2])*2;q[0]=(m[2][1]-m[1][2])/s;q[1]=s/4;q[2]=(m[0][1]+m[1][0])/s;q[3]=(m[0][2]+m[2][0])/s;}
    else if(m[1][1]>m[2][2]) {const double s=std::sqrt(1+m[1][1]-m[0][0]-m[2][2])*2;q[0]=(m[0][2]-m[2][0])/s;q[1]=(m[0][1]+m[1][0])/s;q[2]=s/4;q[3]=(m[1][2]+m[2][1])/s;}
    else {const double s=std::sqrt(1+m[2][2]-m[0][0]-m[1][1])*2;q[0]=(m[1][0]-m[0][1])/s;q[1]=(m[0][2]+m[2][0])/s;q[2]=(m[1][2]+m[2][1])/s;q[3]=s/4;}
    const double n=std::sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);
    for(int i=0;i<4;++i) q[i]/=n;
}
static void quat_mat(const double* q,Mat3 m) {
    const double w=q[0],x=q[1],y=q[2],z=q[3];
    const double r[3][3]={{1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y)},
                          {2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x)},
                          {2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y)}};
    std::memcpy(m,r,sizeof r);
}
// Recoil kick per muzzle-flash frame: up to 7 degrees muzzle up and 30 units
// back, decaying by 0.7 a frame.
static constexpr double kick_angle=7*3.14159265358979/180, kick_back=30, kick_decay=0.7;
static PSX_RL double kick;
PSX_RL_COPY(kick)
static unsigned weapon_view_slot() {
    const unsigned slot=psx_mod_read_byte(player+0x3b8)==2 ? psx_mod_read_byte(player+0x3b9) : 32u;
    // D12D: 8003df40 resolves the upgraded flamethrower, gatling and RPG
    // to separate records, but they retain their base mesh and animation.
    // Share the complete first-person framing, including the seeded pose
    // before the first shot. This is display-only; never change the held
    // record used by the original game's ammo, damage or projectile paths.
    switch(slot) {
    case 27:return 9;
    case 28:return 7;
    case 29:return 8;
    default:return slot;
    }
}
// D08K10: the animated weapons must not inherit the crouch body's shoulder
// compensation. Rebuild the hand relative to the chest from the right arm's
// own animation channel, bypassing crouch_walk_upper's joint-record edits.
// This keeps draw/throw/reload motion, without per-weapon crouch offsets or
// new pose seeds. Standing normally uses the original D12 display path;
// D36H also uses this reconstruction for the Buffalo Rifle reload below.
// Replay workers do not run the stance/animation updates. Their fork-time
// crouch statics are stale, so use the eligibility published with this frame.
static PSX_RL bool override_crouch_weapon, override_swim_weapon;
PSX_RL_COPY(override_crouch_weapon) PSX_RL_COPY(override_swim_weapon)
static bool crouch_weapon_active() {
    if(render_override)return override_crouch_weapon;
    return input_modernized() && crouch_walk_modern() &&
        (crouch_upper_weight>0 || crouch_fire_tilting ||
         (crouch_owned && crouch_pose(psx_mod_read_half(player+0x60))));
}
// D11E: swimming also compensates the shoulder against a pitched torso.
// Reconstruct only the display copy from the same animation channel; never
// carry that world-space compensation into the first-person hand a second time.
static bool swim_weapon_view_active() {
    if(render_override)return override_swim_weapon;
    return input_modernized() && first_person_swimming();
}
// Buffalo presentation follows the original reload clock, but uses a grip
// designed for the eye camera. The retail wrist roll is a third-person pose.
struct RifleReload { double lift=0,pull=0; };
static PSX_RL_OBJ RifleReload override_rifle_reload;
PSX_RL_COPY(override_rifle_reload)
static bool rifle_clip(unsigned channel,unsigned& first,unsigned& count) {
    const unsigned clip=psx_mod_read_half(0x800c2d64+8*27+2*channel);
    if(clip>=2048)return false;
    const uint32_t r=psx_mod_read_word(0x800d8328+4*clip);
    first=r&0xffff;count=r>>16;
    return first!=0xffff && count>0 && count<=64 && first+count<=0xffff;
}
static RifleReload rifle_reload_pose() {
    if(render_override)return override_rifle_reload;
    if(weapon_view_slot()!=6 || psx_mod_read_half(player+0x74)!=27)return {};
    unsigned first,count;if(!rifle_clip(1,first,count))return {};
    const unsigned frame=psx_mod_read_half(player+0x7a);
    if(frame<first || frame>=first+count)return {};
    const uint32_t frm=psx_mod_read_word(0x800d8324);
    double elapsed=0,total=0;
    for(unsigned i=0;i<count;++i) {
        const unsigned ticks=psx_mod_read_word(frm+8*(first+i))>>16;
        if(i<frame-first)elapsed+=ticks;
        if(i==frame-first)elapsed+=std::clamp(int(ticks)-int(psx_mod_read_half(player+0x76)),0,int(ticks));
        total+=ticks;
    }
    if(total<=0)return {};
    const double phase=elapsed/total;
    // Raise, cock back/forward, then lower. Zero at both ends and zero slope
    // at each authored key; no host timer or native event/clip modification.
    constexpr double times[]={0,.22,.42,.59,.78,1};
    constexpr double lifts[]={0,1,1,1,.65,0};
    constexpr double pulls[]={0,0,1,0,0,0};
    for(unsigned i=1;i<6;++i)if(phase<=times[i]) {
        double t=(phase-times[i-1])/(times[i]-times[i-1]);t=t*t*(3-2*t);
        return {lifts[i-1]+t*(lifts[i]-lifts[i-1]),pulls[i-1]+t*(pulls[i]-pulls[i-1])};
    }
    return {};
}
static bool display_arm_channel(const std::array<CrouchQuat,32>& arm,Mat3 hand,double* rel,unsigned shoulder=13) {
    const uint32_t desc=duke_model();if(!desc)return false;
    for(int r=0;r<3;++r){rel[r]=0;for(int k=0;k<3;++k)hand[r][k]=r==k?1:0;}
    for(unsigned part=shoulder;part<shoulder+3;++part) {
        const int joint=duke_part_joint(desc,part);
        if(joint<0)return false;
        const uint32_t record=desc+0x44+0x28*joint;
        if(psx_mod_read_byte(record+2)!=part-shoulder+3)return false;
        double offset[3];
        for(int i=0;i<3;++i)offset[i]=int32_t(psx_mod_read_word(record+0x14+4*i));
        for(int i=0;i<3;++i)rel[i]+=hand[i][0]*offset[0]+hand[i][1]*offset[1]+hand[i][2]*offset[2];
        const auto& a=arm[part];
        const double conventional[4]={a[3],-a[0],-a[1],-a[2]};
        Mat3 local;quat_mat(conventional,local);mat_mul(hand,local,hand);
    }
    return true;
}
static bool rifle_ready_arm(unsigned channel,Mat3 hand,double* rel) {
    unsigned first,count;if(!rifle_clip(channel,first,count))return false;
    std::array<std::array<int32_t,4>,32> raw{};uint32_t mask=0;
    const unsigned shoulder=channel==1?13:10,needed=7u<<shoulder;
    if(!crouch_frame_quats(first+count-1,raw,mask) || (mask&needed)!=needed)return false;
    std::array<CrouchQuat,32> arm{};
    for(unsigned j=shoulder;j<shoulder+3;++j)
        arm[j]=crouch_qnorm({double(raw[j][0]),double(raw[j][1]),double(raw[j][2]),double(raw[j][3])});
    return display_arm_channel(arm,hand,rel,shoulder);
}
// D36H3: the ready weapon is already camera-anchored, but the native run
// loops roll the arm segments around that fixed grip. Retain a small part of
// that motion, blending toward the weapon's own ready chain. Nothing here
// writes the native skeleton, weapon anchor, animation clock or fire events.
struct RunArms {
    double weight=0, q[6][4]{}, left[3]{};
};
static PSX_RL_OBJ RunArms override_run_arms;
PSX_RL_COPY(override_run_arms)
static bool arm_clip(unsigned anim,unsigned channel,unsigned& first,unsigned& count) {
    const unsigned clip=psx_mod_read_half(0x800c2d64+8*anim+2*channel);
    if(clip>=2048)return false;
    const uint32_t r=psx_mod_read_word(0x800d8328+4*clip);
    first=r&0xffff;count=r>>16;
    return first!=0xffff && count>0 && count<=64 && first+count<=0xffff;
}
static bool arm_reference(unsigned anim,unsigned key,RunArms& pose) {
    const uint32_t desc=duke_model();if(!desc)return false;
    Mat3 joints[6];double points[6][3];
    for(unsigned side=0;side<2;++side) {
        unsigned first,count;
        if(!arm_clip(anim,side?1:2,first,count) || key>=count)return false;
        std::array<std::array<int32_t,4>,32> raw{};uint32_t mask=0;
        const unsigned shoulder=side?13:10,needed=7u<<shoulder;
        if(!crouch_frame_quats(first+key,raw,mask))return false;
        // Retail ready clip 29's right chain encodes shoulder/elbow only.
        // Its neutral wrist is implicit; do not reject both Gatling families
        // and silently leave their complete native run swing in place.
        if(anim==29 && side==1 && !(mask&(1u<<15))) {
            raw[15]={0,0,0,4096};mask|=1u<<15;
        }
        if((mask&needed)!=needed)return false;
        Mat3 m={{1,0,0},{0,1,0},{0,0,1}};double pos[3]{};
        for(unsigned part=shoulder;part<shoulder+3;++part) {
            const int j=duke_part_joint(desc,part);if(j<0)return false;
            const uint32_t rec=desc+0x44+0x28*j;
            if(psx_mod_read_byte(rec+2)!=part-shoulder+3)return false;
            double offset[3];for(int k=0;k<3;++k)offset[k]=int32_t(psx_mod_read_word(rec+0x14+4*k));
            for(int r=0;r<3;++r)for(int k=0;k<3;++k)pos[r]+=m[r][k]*offset[k];
            const auto a=crouch_qnorm({double(raw[part][0]),double(raw[part][1]),double(raw[part][2]),double(raw[part][3])});
            const double q[4]={a[3],-a[0],-a[1],-a[2]};Mat3 local;quat_mat(q,local);mat_mul(m,local,m);
            std::memcpy(joints[part-10],m,sizeof m);std::memcpy(points[part-10],pos,sizeof pos);
        }
    }
    Mat3 inverse;for(int r=0;r<3;++r)for(int k=0;k<3;++k)inverse[r][k]=joints[5][k][r];
    for(unsigned n=0;n<6;++n) {Mat3 relative;mat_mul(inverse,joints[n],relative);mat_quat(relative,pose.q[n]);}
    for(int r=0;r<3;++r)for(int k=0;k<3;++k)pose.left[r]+=inverse[r][k]*(points[2][k]-points[5][k]);
    return true;
}
// D08A53: the drawn arms while Duke walks and runs. display_arm_matrix
// takes each arm segment's rotation and the support wrist from the live
// skeleton relative to the live hand. Those joint matrices are rounded (Q12
// rotations, whole-unit positions, GTE products down the chain), and once
// Duke's root moves every tick the rounding differs from tick to tick: the
// forearm and support hand vibrated 2-3 px rms (up to 9 px at 2560 wide)
// in an unchanged upper clip, while standing still they did not move at all.
// The same pose is rebuilt here from the arm channels themselves (previous
// -> current key at the clip timer, as 0x80059004 blends; the model's bone
// offsets), relative to the right wrist like arm_reference, so the arms keep
// their animation without the rounding. Standing ground modes only (crouch
// and swim have their own channel paths, D08K10 / D11E). Redraw workers
// blend the published per-tick pose (D17AY). DNTTK_FP_EXACT_ARMS=0 (A/B).
// Running (D36H3 / D08A29): the seeded weapons keep about a tenth of the
// native run swing, blended toward their ready chain. That weight used to
// ramp over the first run key while the native arm crossed from the ready
// key to the run key, so midway it had moved and the weight had not: the
// Shotgun's support hand swung about 100 px out and back at each run start.
// The weight is now applied to each key (a ready key 0, a run key 0.9 with
// the same per-weapon chains), and the two blended keys are interpolated by
// the clip timer, so the arm moves straight to its run pose (run_baked).
struct ExactArms {bool valid, run_baked, run_keys, held_keys, has_bones; double q[6][4]; double left[3];
    double bone[6][3];   // has_bones: shoulder/elbow child offsets in the joint frame (the live rest bias)
    double scale[6];     // has_bones: the live joint matrices' scale (about 0.99)
    bool has_roll[4]; double roll[4],roll_w[2];   // rest rolls (left upper, left forearm, right upper, right forearm), the lock's eased weight per side
};
static PSX_RL_OBJ ExactArms override_exact_arms;
PSX_RL_COPY(override_exact_arms)
// One key's chains (left from channel 2, right from channel 1), relative to
// the right wrist like arm_reference.
static bool exact_arms_from(const std::array<CrouchQuat,32>* arm,ExactArms& e) {
    const uint32_t desc=duke_model();if(!desc)return false;
    Mat3 joints[6];double points[6][3];
    for(unsigned side=0;side<2;++side) {
        const unsigned shoulder=side?13:10;
        Mat3 m={{1,0,0},{0,1,0},{0,0,1}};double pos[3]{};
        for(unsigned part=shoulder;part<shoulder+3;++part) {
            const int j=duke_part_joint(desc,part);if(j<0)return false;
            const uint32_t rec=desc+0x44+0x28*j;
            if(psx_mod_read_byte(rec+2)!=part-shoulder+3)return false;
            double offset[3];for(int k=0;k<3;++k)offset[k]=int32_t(psx_mod_read_word(rec+0x14+4*k));
            for(int r=0;r<3;++r)for(int k=0;k<3;++k)pos[r]+=m[r][k]*offset[k];
            const auto& a=arm[side][part];
            const double q[4]={a[3],-a[0],-a[1],-a[2]};Mat3 local;quat_mat(q,local);mat_mul(m,local,m);
            std::memcpy(joints[part-10],m,sizeof m);std::memcpy(points[part-10],pos,sizeof pos);
        }
    }
    Mat3 inverse;for(int r=0;r<3;++r)for(int k=0;k<3;++k)inverse[r][k]=joints[5][k][r];
    for(unsigned n=0;n<6;++n) {Mat3 relative;mat_mul(inverse,joints[n],relative);mat_quat(relative,e.q[n]);}
    for(int r=0;r<3;++r){e.left[r]=0;for(int k=0;k<3;++k)e.left[r]+=inverse[r][k]*(points[2][k]-points[5][k]);}
    e.valid=true;
    return true;
}
// A frame's quaternions for one channel's arm joints (missing joints from
// the other key, as crouch_channel_pose does).
static bool exact_key_quats(uint32_t frame,uint32_t other,std::array<CrouchQuat,32>& out,unsigned shoulder) {
    std::array<std::array<int32_t,4>,32> a{},b{};uint32_t ma=0,mb=0;
    if(!crouch_frame_quats(frame,a,ma))return false;
    if(!crouch_frame_quats(other,b,mb))mb=0;
    for(unsigned j=shoulder;j<shoulder+3;++j) {
        const auto* s=(ma>>j&1) ? &a[j] : (mb>>j&1) ? &b[j] : nullptr;
        if(!s) {
            // No key in either frame (retail ready clip 29's right chain has
            // no wrist): the game keeps the joint record's rotation, so do we.
            const uint32_t desc=duke_model(),r=desc ? crouch_joint_record(desc,j) : 0;
            if(!r)return false;
            out[j]=crouch_record_q(r);continue;
        }
        out[j]=crouch_qnorm({double((*s)[0]),double((*s)[1]),double((*s)[2]),double((*s)[3])});
    }
    return true;
}
static void exact_nlerp(double* q,const double* p,double t) {
    const double sign=q[0]*p[0]+q[1]*p[1]+q[2]*p[2]+q[3]*p[3]<0 ? -1 : 1;
    double n=0;
    for(int i=0;i<4;++i) {q[i]+=(sign*p[i]-q[i])*t;n+=q[i]*q[i];}
    n=std::sqrt(n);
    if(n>1e-9) for(int i=0;i<4;++i) q[i]/=n;
}
static bool run_arm_eligible(unsigned slot,unsigned upper);
// The accepted rest look is the live skeleton's (D36H1/H2 grips, painter
// order within a unit). Standing still that pose is exact to the pixel and
// repeatable: its fixed-point rounding is a constant bias (0.15-0.46 degrees
// a joint, about 1.7 units at the support wrist, 5-8 px at 2560 wide), the
// same at every spot. On each live draw while Duke's root and heading hold
// still, the drawn live pose's offset from the channel pose is taken per
// weapon slot (a rotation per joint, the support wrist's shift, the upper arm
// and forearm bones as drawn); it is added to each key, so at rest
// the arms are drawn as before and moving they keep that look without the
// per-tick noise. DNTTK_FP_EXACT_BIAS=0 (A/B) draws the pure channel pose.
struct ArmBias {bool valid; Mat3 rot[6]; double left[3]; double bone[6][3]; double scale[6];};
static PSX_RL_OBJ ArmBias arm_bias[33];
PSX_RL_COPY(arm_bias)
// D08A53 round 2: the forearms rolled about their own axis against the fixed
// hand: 33-39 degrees through the Gatling's and Freezer's run and hop, 77-89
// on the Buffalo's support wrist, 38-117 as the view pitched while walking,
// 40-230 in fire clips. The forearm always keeps a rest roll per slot, eased
// (30% a tick) toward the drawn roll only while Duke stands still on the
// ground, so at rest it settles on the old look within about 0.3 s and
// nothing ever snaps; moving, it holds. The bend and swing stay animated.
// DNTTK_FP_WRIST_ROLL=0 (A/B) keeps the animated roll.
struct ArmRoll {bool valid; double deg;};
static PSX_RL_OBJ ArmRoll arm_roll[33][4];
PSX_RL_COPY(arm_roll)
// The lock's weight eases (30% a tick) toward 1 while a weapon is drawn with a
// rest roll and toward 0 otherwise (the empty hand of a draw, holster or
// switch, slot 32), from 0 again after any gap in the exact pose (crouch,
// swim, climbs): a draw or switch never snaps the forearm (a Pipe Bomb redraw
// turned it 65 degrees in one tick when the lock simply switched off).
static PSX_RL double roll_weight[2],roll_last[4];
PSX_RL_COPY(roll_weight) PSX_RL_COPY(roll_last)
// D36N: seed rest rolls (degrees: left upper, left forearm, right upper,
// right forearm; NAN none). The lock learned a weapon's rest roll only while
// Duke stood still with it, so a weapon first drawn on the move had no lock
// and its native run twisted the arm until the first stop (user, 2026-11-28:
// the Gatling and Buffalo Rifle switched to while running; lab: Gatling right
// forearm 19 degrees, upper arm 26). The values are what the still sampler
// learns: the D08A53 idle traces, confirmed in a fresh session per weapon
// (within 0.2 degrees, the Desert Eagle 0.7). The sampler still refines them
// at rest. A/B DNTTK_FP_ROLL_SEED=0.
static constexpr double roll_none=__builtin_nan("");
static constexpr double arm_roll_seed[15][4]={
    {roll_none,roll_none,roll_none,roll_none},
    {roll_none,roll_none,18.9,-6.57},       // 1 Throwing Knife
    {roll_none,roll_none,5.97,-6.53},       // 2 Throwing Axe
    {35.93,91.85,-154.79,-29.18},           // 3 Crossbow
    {roll_none,roll_none,161.35,8.25},      // 4 Desert Eagle
    {62.21,80.81,164.02,-29.36},            // 5 Combat Shotgun
    {60.76,79.06,73.16,-31.55},             // 6 Buffalo Rifle
    {63.09,78.39,-134.35,0.00},             // 7 Gatling (and Laser)
    {28.40,-6.18,-33.06,-4.52},             // 8 RPG (and Incendiary)
    {31.88,110.08,87.16,-32.05},            // 9 Flamethrower (and upgrade)
    {28.53,111.14,148.63,-30.12},           // 10 Energy Weapon
    {46.77,81.64,-131.62,0.00},             // 11 Freezethrower
    {roll_none,roll_none,-14.90,-5.76},     // 12 Pipe Bomb
    {roll_none,roll_none,-15.59,-5.73},     // 13 Holy Hand Grenade
    {roll_none,roll_none,-15.59,-5.73},     // 14 Dynamite
};
static void arm_roll_seed_slot(unsigned slot) {
    static const int on=ttk_env_switch("DNTTK_FP_ROLL_SEED");
    if(!on || slot>=15)return;
    for(int k=0;k<4;++k)if(!arm_roll[slot][k].valid && arm_roll_seed[slot][k]==arm_roll_seed[slot][k])arm_roll[slot][k]={true,arm_roll_seed[slot][k]};
}
// D36N: learned rest rolls, for the debug port (controls fp_motion.rolls).
static const char* arm_roll_json() {
    static char buf[2048];size_t n=0;buf[0]=0;
    for(unsigned sl=0;sl<33;++sl) {
        if(!arm_roll[sl][0].valid && !arm_roll[sl][1].valid && !arm_roll[sl][2].valid && !arm_roll[sl][3].valid)continue;
        n+=std::snprintf(buf+n,sizeof buf-n,"%u:",sl);
        for(int k=0;k<4;++k)n+=std::snprintf(buf+n,sizeof buf-n,k<3?"%.2f,":"%.2f;",arm_roll[sl][k].valid?arm_roll[sl][k].deg:999.0);
        if(n>sizeof buf-80)break;
    }
    return buf;
}
static PSX_RL uint64_t roll_tick=~0ull,roll_valid_tick;
PSX_RL_COPY(roll_tick) PSX_RL_COPY(roll_valid_tick)
static PSX_RL uint32_t arm_bias_root[3];
PSX_RL_COPY(arm_bias_root)
static PSX_RL uint64_t arm_bias_updates;
PSX_RL_COPY(arm_bias_updates)
static bool arm_still() {
    // Root ground position and heading unchanged since the previous game
    // tick (the idle clip moves the root height, D17C; that adds no noise).
    const uint32_t now[3]={psx_mod_read_word(player+4),psx_mod_read_word(player+12),psx_mod_read_half(player+0x1c)};
    const bool same=std::memcmp(now,arm_bias_root,sizeof now)==0;
    std::memcpy(arm_bias_root,now,sizeof now);
    return same;
}
static PSX_RL bool arm_still_tick;
PSX_RL_COPY(arm_still_tick)
static void arm_bias_apply(const ArmBias& b,ExactArms& e) {
    for(unsigned n=0;n<6;++n) {Mat3 k,o;quat_mat(e.q[n],k);mat_mul(b.rot[n],k,o);mat_quat(o,e.q[n]);}
    for(int r=0;r<3;++r)e.left[r]+=b.left[r];
}
// The ready grip a run blends toward gets the same rest bias, so starting and
// stopping a run moves only by the run swing.
static void arm_bias_apply_run(const ArmBias& b,RunArms& p) {
    for(unsigned n=0;n<6;++n) {Mat3 k,o;quat_mat(p.q[n],k);mat_mul(b.rot[n],k,o);mat_quat(o,p.q[n]);}
    for(int r=0;r<3;++r)p.left[r]+=b.left[r];
}
// Ground (0, 1) and jumping or falling (9): D08A53 round 2, the user bunny
// hops while running and turning, and in the air the arms fell back to the
// rounded skeleton (the wrist vibrating 5 px rms, half the steps reversing),
// with a pose switch at take-off and landing.
// D36N1: jetpack flight (10, a flight clip) too. In the air the arms had
// fallen back to the rounded skeleton again: hovering, the Desert Eagle's
// wrist moved 1.5-2 px rms (a quarter of the steps reversing) where standing
// it is still, the shake the user saw flying.
// D36V: and with the gun out in a mantle or pull-up (8), a ledge hang (6), the
// monkey bars (7) and a climb (3). Running at a ledge the upper clip stays in
// its run swing through the mantle: the gun stood still in the view while the
// forearm behind it swung and shook 10-35 px rms (half the steps reversing).
// Swimming (4, 5), crouching and the bump and slip moves of mode 2 with a gun
// shook the same way (3-27 px).
static bool exact_arm_mode() {
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    return mode<=9 || (mode==10 && jetpack_anim(psx_mod_read_half(player+0x60)));
}
// D36V: a crouch or a swim animates the hand from its own channel (D08K10,
// D11E). Its arms take the exact pose too, but keep their animated roll and
// never teach the standing rest look.
static bool arm_pose_animated() {return crouch_weapon_active() || swim_weapon_view_active();}
static ExactArms exact_arm_pose_live() {
    static const int enabled=ttk_env_switch("DNTTK_FP_EXACT_ARMS");
    ExactArms e{};
    if(!enabled || !input_modernized() || !exact_arm_mode())return e;
    const uint32_t desc=duke_model();if(!desc)return e;
    const unsigned slot=weapon_view_slot(),upper=psx_mod_read_half(player+0x74);
    // The current pose: the arm joints' records, the local rotations the game
    // composes this frame (its own blend and timing, and a joint without a key
    // keeps its record, as retail ready clip 29's right wrist does).
    std::array<CrouchQuat,32> arm[2]{};
    for(unsigned side=0;side<2;++side)
        for(unsigned j=side?13:10;j<(side?16u:13u);++j) {
            const uint32_t r=crouch_joint_record(desc,j);if(!r)return e;
            arm[side][j]=crouch_record_q(r);
        }
    if(!exact_arms_from(arm,e))return e;
    // Per channel (2 = left, 1 = right): keys and timer fraction.
    uint32_t pf[2],cf[2];double t[2];
    for(unsigned side=0;side<2;++side) {
        const uint32_t c=player+0x60+0x14*(side?1:2);
        pf[side]=psx_mod_read_half(c+4);cf[side]=psx_mod_read_half(c+6);
        if(pf[side]==0xffff || cf[side]==0xffff)return {};
        const uint32_t ticks=psx_mod_read_word(psx_mod_read_word(0x800d8324)+8*cf[side])>>16,left=psx_mod_read_half(c+2);
        t[side]=ticks ? std::clamp(double(int32_t(ticks)-int32_t(left))/double(ticks),0.0,1.0) : 1.0;
    }
    const unsigned ready_clip=slot==7 || slot==11?29:20;
    RunArms ready;
    const bool run=run_arm_eligible(slot,upper) && arm_reference(ready_clip,0,ready);
    // This chain's run weight (D08A29 / D36H2 chains) for one key.
    auto key_weight=[&](unsigned side,uint32_t frame,bool& rest) {
        unsigned first,count;bool running=false;
        for(unsigned anim:{18u,19u})
            if(arm_clip(anim,side?1:2,first,count) && frame>=first && frame<first+count)running=true;
        rest=running || (arm_clip(ready_clip,side?1:2,first,count) && frame>=first && frame<first+count);
        double v=running ? .9 : 0;
        // D08A53 round 3: the Shotgun's support hand kept a tenth of the run
        // swing and slid 12-13 px along the gun (a rubbing look, user report); it is
        // held on the ready grip like the Gatling and Freezer support hands.
        if(slot==5 && !side)v=running ? 1 : 0;
        if(slot==7 || slot==11)v=side ? 0 : (running ? 1 : 0);
        if(slot==6)v=side ? (running ? 1 : 0) : 0;
        return v;
    };
    double w[2]{};bool run_keys=false;
    if(run)for(unsigned side=0;side<2;++side) {
        bool prest,crest;
        const double wp=key_weight(side,pf[side],prest),wc=key_weight(side,cf[side],crest);
        // From a ready or run key the weight is the larger one at once, so the
        // arm moves straight to its run pose while the native pose crosses
        // (a weight ramping with the timer let it swing out and back). From
        // another key (a firing key) it ramps, so that pose does not snap.
        w[side]=prest ? std::max(wp,wc) : (1-t[side])*wp+t[side]*wc;
        if(wp>0 || wc>0)run_keys=true;
    }
    static const int bias_on=ttk_env_switch("DNTTK_FP_EXACT_BIAS");
    const unsigned bslot=slot<32?slot:32;
    if(bias_on) {
        // Once per live game tick (the hand pass), never in a redraw.
        static uint64_t measured=~0ull;
        const uint64_t tick=input_host_frame();
        if(tick!=measured) {measured=tick;arm_still_tick=arm_still();}
        if(arm_bias[bslot].valid) {arm_bias_apply(arm_bias[bslot],e);if(run)arm_bias_apply_run(arm_bias[bslot],ready);}
    }
    if(run) {
        for(unsigned n=0;n<6;++n) {
            const double wn=w[n<3?0:1];
            if(wn<=0)continue;
            const auto q=crouch_slerp({e.q[n][0],e.q[n][1],e.q[n][2],e.q[n][3]},
                {ready.q[n][0],ready.q[n][1],ready.q[n][2],ready.q[n][3]},wn);
            for(int i=0;i<4;++i)e.q[n][i]=q[i];
        }
        for(int r=0;r<3;++r)e.left[r]+=(ready.left[r]-e.left[r])*w[0];
    }
    e.run_baked=run;e.run_keys=run_keys;e.held_keys=pf[0]==cf[0] && pf[1]==cf[1];e.valid=true;
    if(bias_on && arm_bias[bslot].valid) {
        e.has_bones=true;std::memcpy(e.bone,arm_bias[bslot].bone,sizeof e.bone);std::memcpy(e.scale,arm_bias[bslot].scale,sizeof e.scale);
    }
    {
        const uint64_t tick=input_host_frame();
        if(slot<32)arm_roll_seed_slot(bslot);   // D36N
        if(tick!=roll_tick) {
            if(tick-roll_valid_tick>4)roll_weight[0]=roll_weight[1]=0;
            for(int s=0;s<2;++s) {
                const bool on=slot<32 && !arm_pose_animated() && arm_roll[bslot][2*s+1].valid;
                if(on)for(int i=0;i<2;++i)if(arm_roll[bslot][2*s+i].valid)roll_last[2*s+i]=arm_roll[bslot][2*s+i].deg;
                roll_weight[s]+=((on?1.0:0.0)-roll_weight[s])*0.3;
                if(roll_weight[s]<0.001)roll_weight[s]=0;
            }
            roll_tick=tick;
        }
        roll_valid_tick=tick;
    }
    for(int k=0;k<4;++k){e.has_roll[k]=roll_weight[k/2]>0 && arm_roll[bslot][k].valid;e.roll[k]=roll_last[k];}
    for(int s=0;s<2;++s)e.roll_w[s]=roll_weight[s];
    return e;
}
static ExactArms exact_arm_pose() {return render_override ? override_exact_arms : exact_arm_pose_live();}
static bool run_arm_eligible(unsigned slot,unsigned upper) {
    return input_modernized() && weapon_ready_pose() &&
       (slot==3 || slot==5 || slot==6 || slot==7 || slot==9 || slot==10 || slot==11) &&
       (upper==18 || upper==19 || upper==20 || upper==29) &&
       !crouch_weapon_active() && !swim_weapon_view_active() &&
       exact_arm_mode();
}
static RunArms running_arm_pose() {
    if(render_override)return override_run_arms;
    RunArms pose;
    const unsigned slot=weapon_view_slot(),upper=psx_mod_read_half(player+0x74);
    if(!run_arm_eligible(slot,upper))return pose;
    auto run_frame=[](unsigned frame) {
        for(unsigned anim:{18u,19u}) {
            unsigned first,count;
            if(arm_clip(anim,1,first,count) && frame>=first && frame<first+count)return 1.0;
        }
        return 0.0;
    };
    const unsigned prev=psx_mod_read_half(player+0x78),cur=psx_mod_read_half(player+0x7a);
    if(prev==0xffff || cur==0xffff)return pose;
    const unsigned ticks=psx_mod_read_word(psx_mod_read_word(0x800d8324)+8*cur)>>16;
    const double t=ticks?std::clamp((double(ticks)-psx_mod_read_half(player+0x76))/ticks,0.0,1.0):1;
    const double weight=.9*((1-t)*run_frame(prev)+t*run_frame(cur));
    if(weight<=0)return pose;
    if(!arm_reference(slot==7 || slot==11?29:20,0,pose))return {};
    pose.weight=weight;
    return pose;
}
// D08A52: the throwables (Pipe Bomb 12, Holy Hand Grenade 13, Dynamite 14)
// have no ready-pose seed, so standing they showed the live skeleton's hand,
// which flickers 1-3 units between ticks through the arm chain's rounding
// even in their one-key hold (clip 39). Their hand is taken from the same
// channel rebuild standing too: exact clip data, so the hold is still and the
// draw and throw keep their motion. Developer A/B: DNTTK_FP_THROW_HAND=live.
// D08A53: the Throwing Knife, Throwing Axe and Crossbow (1-3) have no seed
// either; walking and running their live hand vibrated 2-4 px (a third to
// over half of the steps reversing), so they take the channel hand too.
static PSX_RL uint64_t switch_hold_hands;   // D63C: hands held at the throwables' hold key in a switch
PSX_RL_COPY(switch_hold_hands)
static bool throwable_channel_hand(unsigned slot) {
    static const bool live=[]{const char* t=std::getenv("DNTTK_FP_THROW_HAND");return t && !std::strcmp(t,"live");}();
    return !live && input_modernized() && ((slot>=1 && slot<=3) || slot==12 || slot==13 || slot==14);
}
static bool switch_holds_throwable();   // D63C, switch_motion.inc
static bool animated_weapon_channel_live(double* q,double* pos) {
    const unsigned slot=weapon_view_slot();
    // D63C: while the switch layer drops or raises a throwable or the
    // detonator, the hand holds its hold key (clip 39, one key) instead of
    // the native draw and put-away clip (40), whose arm swing rose well
    // above the hold under the drop and swung the new item past it in the
    // rise; it stays through the channel's blend from clip 40's last frame
    // into the hold (about 8 ticks, the item lifted high), see switch_tick.
    if(switch_holds_throwable()) {
        unsigned first,count;std::array<CrouchQuat,32> key{};Mat3 hand;double rel[3];
        const bool clip=arm_clip(39,1,first,count);
        if(clip && exact_key_quats(first,first,key,13) && display_arm_channel(key,hand,rel)) {
            mat_quat(hand,q);std::memcpy(pos,rel,sizeof rel);++switch_hold_hands;
            return true;
        }
    }
    if((!crouch_weapon_active() && !swim_weapon_view_active() && !throwable_channel_hand(slot)) ||
       !(slot==1 || slot==2 || slot==3 || slot==12 || slot==13 || slot==14 || slot==32))return false;
    // D08A53: the Crossbow shares the Shotgun's ready (20) and run (18, 19)
    // clips but has no seed, so running its hand showed the whole native run
    // swing: the tip held still for about five ticks, then whipped 200-250 px
    // across the view. Standing, the hand is taken 0.9 of the way to the
    // ready key's while a run key is involved (the run-arm weight, D36H3),
    // with exact_arm_pose_live's per-key rule.
    if(slot==3 && !crouch_weapon_active() && !swim_weapon_view_active() &&
       run_arm_eligible(slot,psx_mod_read_half(player+0x74))) {
        const uint32_t desc=duke_model(),pf=psx_mod_read_half(player+0x78),cf=psx_mod_read_half(player+0x7a);
        unsigned rf,rc;
        if(desc && pf!=0xffff && cf!=0xffff && arm_clip(20,1,rf,rc)) {
            // The current hand from the right arm's joint records (as
            // exact_arm_pose_live), the ready hand from clip 20's key.
            std::array<CrouchQuat,32> cur{},rdy{};bool ok=true;
            for(unsigned j=13;j<16 && ok;++j) {const uint32_t r=crouch_joint_record(desc,j);ok=r!=0;if(ok)cur[j]=crouch_record_q(r);}
            ok=ok && exact_key_quats(rf,rf,rdy,13);
            Mat3 hc,hr;double pc[3],pr[3],qc[4],qr[4];
            if(ok && display_arm_channel(cur,hc,pc) && display_arm_channel(rdy,hr,pr)) {
                mat_quat(hc,qc);mat_quat(hr,qr);
                auto weight=[&](uint32_t f,bool& rest) {
                    unsigned first,count;bool running=false;
                    for(unsigned anim:{18u,19u})
                        if(arm_clip(anim,1,first,count) && f>=first && f<first+count)running=true;
                    rest=running || (f>=rf && f<rf+rc);
                    return running ? .9 : 0.0;
                };
                const uint32_t ticks=psx_mod_read_word(psx_mod_read_word(0x800d8324)+8*cf)>>16,left=psx_mod_read_half(player+0x76);
                const double tt=ticks ? std::clamp(double(int32_t(ticks)-int32_t(left))/double(ticks),0.0,1.0) : 1.0;
                bool prest,crest;const double wp=weight(pf,prest),wc=weight(cf,crest);
                const double w=prest ? std::max(wp,wc) : (1-tt)*wp+tt*wc;
                exact_nlerp(qc,qr,w);
                for(int i=0;i<4;++i)q[i]=qc[i];
                for(int i=0;i<3;++i)pos[i]=pc[i]+(pr[i]-pc[i])*w;
                return true;
            }
        }
    }
    std::array<CrouchQuat,32> arm{};uint32_t mask=0;
    if(!crouch_channel_pose(1,arm,mask) || (mask&0xe000u)!=0xe000u)return false;
    Mat3 hand;double rel[3];
    if(!display_arm_channel(arm,hand,rel))return false;
    mat_quat(hand,q);std::memcpy(pos,rel,sizeof rel);
    return true;
}
// D17AY: the channel's keys and timer advance per game tick; a redraw uses
// the hand captured with its game frame, blended toward the next one.
struct ChannelHand {bool valid; double q[4],rel[3];};
static PSX_RL_OBJ ChannelHand override_channel_hand;
PSX_RL_COPY(override_channel_hand)
static bool animated_weapon_channel(double* q,double* pos) {
    if(!render_override || !replay_redraw_active()) return animated_weapon_channel_live(q,pos);
    if(!override_channel_hand.valid) return false;
    std::memcpy(q,override_channel_hand.q,sizeof override_channel_hand.q);
    std::memcpy(pos,override_channel_hand.rel,sizeof override_channel_hand.rel);
    return true;
}
// Level-frame hand (orientation lh, position rel from the eye) for display:
// the torso-relative live pose, blended toward the slot's firing pose, placed
// by that pose's torso (or the pistol's for a weapon not yet seen firing).
static bool display_pose(Mat3 lh,double* rel,bool& ready) {
    ready=false;
    const unsigned slot=weapon_view_slot();
    const FirePose* p=slot<32 && fire_poses[slot].known ? &fire_poses[slot] : nullptr;
    const FirePose& torso=p?*p:fire_poses[4];
    if(!torso.known) return false;
    double q[4],pos[3],w=0;
    std::memcpy(q,live_q,sizeof q);std::memcpy(pos,live_rel,sizeof pos);
    const bool channel_pose=animated_weapon_channel(q,pos);
    // Modernized view aiming (D07A) turns Duke's arms toward the view even at
    // rest, so a live pose blend would add the view pitch twice. The ready
    // pose normally stays at the firing pose; the flash adds its kick below.
    if(p && weapon_ready_pose() && !channel_pose) {w=1;std::memcpy(q,p->q,sizeof q);std::memcpy(pos,p->rel,sizeof pos);}
    double tm[3][3],r[3][3];
    quat_mat(torso.torso_q,tm);quat_mat(q,r);
    mat_mul(tm,r,lh);
    for(int i=0;i<3;++i) rel[i]=torso.torso[i]+tm[i][0]*pos[0]+tm[i][1]*pos[1]+tm[i][2]*pos[2];
    if(slot==6) {
        const auto pose=rifle_reload_pose();
        const double a=28.0*3.141592653589793/180*pose.lift;
        const Mat3 raise={{1,0,0},{0,std::cos(a),-std::sin(a)},{0,std::sin(a),std::cos(a)}};
        mat_mul(raise,lh,lh);rel[0]-=30*pose.lift;rel[1]-=150*pose.lift;rel[2]+=40*pose.lift;
    }
    ready=w>0;
    return true;
}
// Shared draw scratch for display arm segments and hidden unused arms. Each
// transform consumes it immediately; no allocation or saved skeleton is added.
static PSX_RL uint32_t hidden_matrix;
PSX_RL_COPY(hidden_matrix)
static PSX_RL uint64_t arm_hides;
PSX_RL_COPY(arm_hides)
static bool weapon_held() {const unsigned s=psx_mod_read_byte(player+0x3b8);return s==1 || s==2;}
// D08J7D: the one-handed armed pull-up (D08J7C) from the eye. In the armed
// sidearm hang and through the pull-up the off hand (parts 10-12) is on the
// lip, so it takes the contact rig (its native hand, from hang 149 or clip
// 41) instead of being hidden for the viewmodel; the gun arm stays the
// viewmodel, raised beside the head while the clip holds its high ready and
// back to the aimed pose while firing (onehand_view_raise). Replay workers
// get both with the frame. DNTTK_FP_ONEHAND=0 keeps the D08J7C view (A/B).
// D08J6C: the same on a ladder, chain/pole or climbing wall (mode 3) and
// under the ceiling monkey bars (mode 7) with the sidearm out: the original
// keeps the climb clip on the off-hand arm (channel 2, D08J6B probes), so its
// native hand already holds the rung, chain, hold or bar, and the contact rig
// draws it there, as for the holstered climb (D35E/F/H/I). The gun arm stays
// the viewmodel, aimed at the crosshair. lip: the D08J7D lip pin applies
// (ledge only); a climb hand keeps its native world position.
struct OnehandView {bool offhand; double raise; bool lip;};
static PSX_RL_OBJ OnehandView override_onehand_view;
PSX_RL_COPY(override_onehand_view)
// The off hand only while it is on the lip: 140 lifts it off from about
// frame 4 (400-860 units over the lip by frame 5, D35G alley platform), and
// the eye rig would then stretch it into a glove beside the eye. Its native
// world height against the ledge top the hang caught (+0x1c8, game Y down).
// While firing the aimed chest carries the clip's hand 70-190 units up
// (slot 9 copy); within the reach the drawn hand is pinned to the lip
// (first_person_contact_arm), so it stays planted while Duke shoots. The
// aim also draws it back toward the eye (slot 9 copy: level with the eye
// while firing, 90-245 ahead otherwise); closer than offhand_eye_depth it
// would fill the view as a near slab, so it is hidden there.
static constexpr double offhand_lip_reach=250,offhand_lip_rest=40,offhand_eye_depth=128;
static bool offhand_on_lip() {
    const uint32_t desc=duke_model(),mats=psx_mod_read_word(player+0x3c);
    if(!desc || mats<0x80010000 || mats>0x801ffd80)return false;
    const int joint=duke_part_joint(desc,12);
    if(joint<0)return false;
    const uint32_t hand=mats+32*joint;
    const double lip=int32_t(psx_mod_read_word(player+0x1c8));
    double p[3]={double(int32_t(psx_mod_read_word(hand+20))),double(int32_t(psx_mod_read_word(hand+24))),
                 double(int32_t(psx_mod_read_word(hand+28)))};
    if(std::abs(p[1]-lip)>offhand_lip_reach)return false;
    p[1]=lip+std::clamp(p[1]-lip,-offhand_lip_rest,offhand_lip_rest);
    double depth=0;
    for(int k=0;k<3;++k)depth+=int16_t(psx_mod_read_half(camera+12+2*k))/4096.0*(p[k]-int32_t(psx_mod_read_word(camera+20+4*k)));
    return depth>=offhand_eye_depth;
}
static OnehandView onehand_view_live() {
    static const int enabled=ttk_env_switch("DNTTK_FP_ONEHAND");
    if(!enabled || !input_modern_controls())return {};
    const bool sidearm=psx_mod_read_byte(player+0x3b8)==2 &&
        base_weapon(psx_mod_read_byte(player+0x3b9))==climb_sidearm;
    const bool pullup=armed_pullup_active() && onehand_weight>0;
    if(sidearm && (hang_weapon_ready() || pullup))
        return {offhand_on_lip(),pullup ? onehand_view_raise : 0,true};
    static const int climbs=ttk_env_switch("DNTTK_FP_CLIMB_OFFHAND");
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    return {climbs!=0 && sidearm && (mode==3 || mode==7) && climb_weapon_ready(),0,false};
}
static OnehandView onehand_view() {return render_override ? override_onehand_view : onehand_view_live();}
// D53G: the first-person idle gesture's pose (console_idle.inc); redraw
// workers take the published frame's (blended between ticks).
static PSX_RL double override_fp_idle[6];
PSX_RL_COPY(override_fp_idle)
static void fp_idle_view(double* out) {
    if(render_override) std::memcpy(out,override_fp_idle,sizeof override_fp_idle);
    else fp_idle_pose_live(out);
}
// High ready, developer tuning only: DNTTK_FP_ONEHAND_RAISE=pitch,roll,x,y,z
// (degrees muzzle up and rolled out, view units as weapon_slot_offset).
static const double* onehand_raise_pose() {
    static double value[5]={50,-15,40,-120,-60};
    static const bool parsed=[]{
        const char* text=std::getenv("DNTTK_FP_ONEHAND_RAISE");double v[5];
        if(text && std::sscanf(text,"%lf,%lf,%lf,%lf,%lf",&v[0],&v[1],&v[2],&v[3],&v[4])==5)
            for(int i=0;i<5;++i) value[i]=std::clamp(v[i],-1000.0,1000.0);
        return true;
    }();
    (void)parsed;return value;
}
// Close-camera fade. For the root joint the draw loop makes the rest of the
// actor semi-transparent and dark when the root is nearer than 1024
// (0x80034e18: render context +0x48 = 0x2000000, +0x4c = 0x600000, flat
// colors and GTE back color = depth/8). In the eye view the root clears the
// near cull only when looking down steeply, and the weapon then drew faint.
// For the hand and its attached draws the context gets Duke's plain values
// (+0x48/+0x4c 0, colors and back color from his brightness, actor +0x1b),
// restored at the next joint. Actors marked translucent on purpose (word 0
// bits 0x40, 0x2000, 0x4000) keep theirs.
static constexpr uint32_t render_context=0x800d67a8;
struct FadeSave { bool active; uint32_t command,tpage,flat; int32_t bk[3]; };
static PSX_RL_OBJ FadeSave fade_save;
PSX_RL_COPY(fade_save)
static PSX_RL uint64_t fade_clears;
PSX_RL_COPY(fade_clears)
static void fade_clear(CPUState* cpu) {
    const uint32_t command=psx_mod_read_word(render_context+0x48),tpage=psx_mod_read_word(render_context+0x4c);
    if(command!=0x2000000 || tpage!=0x600000 || (psx_mod_read_word(player)&0x6040)) return;
    fade_save={true,command,tpage,psx_mod_read_word(render_context+0x54),{(int32_t)cpu->gte_ctrl[13],(int32_t)cpu->gte_ctrl[14],(int32_t)cpu->gte_ctrl[15]}};
    const uint32_t b=psx_mod_read_byte(player+0x1b);
    const uint32_t sp=cpu->gpr[29];
    if(cpu->gpr[31]==0x80034c6c && weapon_duke_draw && cpu->gpr[20]==player &&
       cpu->gpr[4]==camera && sp>=0x80010000 && sp<=0x801fff60 && !(sp&3) &&
       psx_mod_read_word(sp+0x98)==camera) {
        joint_light_save={true,sp,cpu->gpr[18]};
        cpu->gpr[18]=b;
    }
    psx_mod_write_word(render_context+0x48,0);psx_mod_write_word(render_context+0x4c,0);
    psx_mod_write_word(render_context+0x54,(fade_save.flat&0xff000000u)|b|b<<8|b<<16);
    for(int i=13;i<=15;++i) cpu->gte_ctrl[i]=(b<<4)&0xff0;
    ++fade_clears;
}
// D39H: every actor draw shares one blend state (render context +0x48, the
// packet command; nonzero = see-through or iced, with the flat color at +0x54).
// The prop and enemy draws (0x80031eb0, 0x80033048) clear it before they set
// their own look; Duke's draw (0x800348d8) sets it at his root joint only
// (0x80034d60..0x80034f10), and a root nearer than the projection distance is
// skipped (0x80034c90). His arms and weapon then kept the look of whatever was
// drawn before him: a frozen enemy's ice, an exploding or ghostly actor's
// glow. The original camera is never that near; the eye view always is. His
// draw starts plain, as the others do, and his root still sets his own look.
static void actor_blend_begin() {
    if(!input_modernized() || !identity() || !psx_mod_read_word(render_context+0x48)) return;
    static const bool off=[]{const char* t=std::getenv("DNTTK_ACTOR_BLEND_RESET");return t && !std::strcmp(t,"0");}();
    if(!off) psx_mod_write_word(render_context+0x48,0);
}
static void fade_restore(CPUState* cpu) {
    if(!fade_save.active) return;
    psx_mod_write_word(render_context+0x48,fade_save.command);psx_mod_write_word(render_context+0x4c,fade_save.tpage);
    psx_mod_write_word(render_context+0x54,fade_save.flat);
    if(cpu) for(int i=0;i<3;++i) cpu->gte_ctrl[13+i]=(uint32_t)fade_save.bk[i];
    fade_save.active=false;
}
// D36H9: the legs dangling in a first-person ledge hang read as
// disembodied when looking down (the torso stays hidden). They fade with the
// third-person body's screen-door coverage (Duke in a tight spot), scaled by
// downward pitch: solid to 45 degrees (where they enter the view), gone at
// the 60-degree look limit, through the hang and the pull-up.
// Computed from the draw's camera and pose, so redraws agree.
static double hang_legs_alpha() {
    // Off pending the user's decision (2026-11-04: the user rejected the leg
    // fade); developer A/B only: DNTTK_FP_HANG_LEGS=fade.
    static const bool fade=[]{const char* t=std::getenv("DNTTK_FP_HANG_LEGS");return t && !std::strcmp(t,"fade");}();
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c);
    // A pull-up (140; its previous mode reads 8 after the first tick) keeps
    // the same rule while the legs are below the lip; standing on it they
    // are solid again.
    const bool pullup=fp_policy.action==PerspectiveAction::Mantle && hang_eye_owner() && mode==8 && a==140;
    if(!fade || !(hang_eye_setback() || pullup))return 1;
    const double down=int16_t(psx_mod_read_half(camera+14))/4096.0;
    static const double s0=std::sin(45*tau/360),s1=std::sin(60*tau/360);
    return std::clamp((s1-down)/(s1-s0),0.0,1.0);
}
// Arms preview the same grip as the hand. Only the native right-hand draw
// advances recoil/pose counters, preserving the original once-per-draw timing.
void first_person_muzzle_reset() {fp_muzzle_ok=false;}
bool first_person_drawn_muzzle(double v[3]) {
    if(!fp_muzzle_ok) return false;
    for(int i=0;i<3;++i) v[i]=fp_muzzle_view[i];
    return true;
}
// D08A53: view-locked transforms. The weapon and display arm matrices are
// placed from the eye (eye + C^T v), but their world translation is stored in
// whole units, and 0x800292a0 forms the GTE translation as the view rows
// times (translation - eye). As the view turns, the rotated offset meets the
// unit grid at a new point, so the gun and arms hopped up to about a unit
// against the view (about 2.5 px at 2560 wide on the grip, more nearer the
// eye) whenever the mouse or a turn moved the camera; holding still they did
// not move. For these draws only, 0x800292a0 gets a private camera whose view
// rows are the projection scale alone and a private matrix M C^T whose
// translation is the intended view offset, rounded once in view space: the GTE
// rotation is the same, and the translation no longer changes as the view
// turns. Each matrix's view offset is kept with a copy of the bytes it was
// written as; another writer of the same scratch never matches.
// DNTTK_FP_VIEW_EXACT=0 (A/B) keeps the world-rounded transform.
struct ViewExact {bool valid,has_rot; double view[3],rot[3][3]; uint32_t bytes[8];};
static PSX_RL_OBJ ViewExact weapon_exact, hidden_exact;
PSX_RL_COPY(weapon_exact) PSX_RL_COPY(hidden_exact)
static PSX_RL uint32_t view_lock_camera, view_lock_matrix;
PSX_RL_COPY(view_lock_camera) PSX_RL_COPY(view_lock_matrix)
static PSX_RL uint64_t view_exact_draws;
PSX_RL_COPY(view_exact_draws)
// view: the intended offset from the eye in view axes (C (pos - eye)) as the
// matrix was placed; rounded once at the transform, it stays fixed however
// the camera rows' rounding moves between the write and the draw.
static void view_exact_keep(ViewExact& x,uint32_t matrix,const double* view) {
    x.valid=true;x.has_rot=false;std::memcpy(x.view,view,sizeof x.view);
    for(int i=0;i<8;++i)x.bytes[i]=psx_mod_read_word(matrix+4*i);
}
static bool view_exact_matches(const ViewExact& x,uint32_t matrix,bool translation_only) {
    if(!x.valid)return false;
    for(int i=translation_only?5:0;i<8;++i)if(psx_mod_read_word(matrix+4*i)!=x.bytes[i])return false;
    return true;
}
static bool view_exact_on() {
    static const int enabled=ttk_env_switch("DNTTK_FP_VIEW_EXACT");
    return enabled && input_modernized();
}
// The camera rows are Q12 and not quite orthonormal; going to the world and
// back (C C^T) then moves a view offset by about 0.1 unit, differently as the
// view turns, and an offset near a half unit flips a whole unit (the forearm
// flickered 1 unit, a third of the steps reversing, while turning). With the
// lock the view-locked geometry uses the rows orthonormalized (forward first,
// then up, right from their cross product with the camera's own sign).
static void view_exact_camera(double c[3][3]) {
    if(!view_exact_on())return;
    auto norm=[](double* v){const double n=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(n>1e-9)for(int i=0;i<3;++i)v[i]/=n;};
    double f[3]={c[2][0],c[2][1],c[2][2]},u[3]={c[1][0],c[1][1],c[1][2]};
    norm(f);
    const double fu=f[0]*u[0]+f[1]*u[1]+f[2]*u[2];
    for(int i=0;i<3;++i)u[i]-=fu*f[i];
    norm(u);
    double r[3]={u[1]*f[2]-u[2]*f[1],u[2]*f[0]-u[0]*f[2],u[0]*f[1]-u[1]*f[0]};
    if(r[0]*c[0][0]+r[1]*c[0][1]+r[2]*c[0][2]<0)for(double& x:r)x=-x;
    for(int i=0;i<3;++i){c[0][i]=r[i];c[1][i]=u[i];c[2][i]=f[i];}
}
// D36N: the view lock's camera-space refinement, 4 (quarter units); A/B DNTTK_FP_SUBUNIT=1..4.
static PSX_RL uint64_t view_subunit_limited;
PSX_RL_COPY(view_subunit_limited)
// One factor for every view-locked part of a frame (hand, arms, weapon mesh):
// they sort against each other by depth, and a part at another factor would
// sort as if nearer or farther. Chosen in prepare_display_matrix from the
// view's projection scale and the weapon's display scale (the Energy Weapon
// and Freezer meshes are drawn at 1.4: at 4 their rotation would pass the
// 16-bit limit, their mesh fell back alone and covered Duke's hand).
static PSX_RL double view_subunit_frame=4;
PSX_RL_COPY(view_subunit_frame)
static double view_subunit() {
    static const double k=[]{const char* t=std::getenv("DNTTK_FP_SUBUNIT");const int v=t?std::atoi(t):4;return double(std::clamp(v,1,4));}();
    return k;
}
// D49G: the muzzle flash and held item share the lock; A/B DNTTK_FP_ATTACHED_LOCK=0.
static PSX_RL_OBJ ViewExact attached_exact;
PSX_RL_COPY(attached_exact)
static PSX_RL uint64_t attached_locks;
PSX_RL_COPY(attached_locks)
static bool attached_lock_on() {static const int on=ttk_env_switch("DNTTK_FP_ATTACHED_LOCK");return on!=0;}
static void view_locked_transform(CPUState* cpu,uint32_t ra) {
    const bool enabled=view_exact_on();
    if(!input_modernized() || !weapon_duke_draw || fp_blend<0.999 || !orbit_valid || cpu->gpr[4]!=camera)return;
    const uint32_t m=cpu->gpr[5];
    const ViewExact* x=nullptr;
    if(ra==0x80034c6c && cpu->gpr[20]==player) {
        if(weapon_matrix && m==weapon_matrix && view_exact_matches(weapon_exact,m,false))x=&weapon_exact;
        else if(hidden_matrix && m==hidden_matrix && view_exact_matches(hidden_exact,m,false))x=&hidden_exact;
    } else if(ra==0x80033f14 && weapon_live && !(m&3) &&
              view_exact_matches(weapon_exact,m,true)) {
        x=&weapon_exact;   // the weapon mesh: 0x80033e40's scaled copy of the hand matrix
    } else if((ra==0x8003437c || ra==0x8003414c) && weapon_live && !(m&3) && m>=0x80000000u && m<0x801fffe0u && attached_lock_on()) {
        // D49G: the muzzle flash (0x800341e4) and held item (0x80033f5c)
        // transforms, built on their stacks from the weapon matrix. Left at
        // camera factor 1 they had a quarter of the view depth of the gun
        // and arms (factor 4): D36O's depth slice took the flash for the
        // nearest part and painted it over the whole gun. Same lock, same
        // frame factor, offset from the matrix's own translation.
        double cc[3][3];
        for(int r=0;r<3;++r)for(int k=0;k<3;++k)cc[r][k]=(int16_t)psx_mod_read_half(camera+2*(3*r+k))/4096.0;
        view_exact_camera(cc);
        attached_exact={};attached_exact.valid=true;
        for(int r=0;r<3;++r) {
            double d=0;
            for(int i=0;i<3;++i)d+=cc[r][i]*(int32_t(psx_mod_read_word(m+0x14+4*i))-int32_t(psx_mod_read_word(camera+0x14+4*i)));
            attached_exact.view[r]=d;
        }
        x=&attached_exact;++attached_locks;
    }
    if(!x)return;
    if(!enabled) {
        // A/B: the world-rounded translation the GTE gets (traced like the locked one).
        if(present_trace_enabled()) {
            double w[3];for(int i=0;i<3;++i)w[i]=int32_t(psx_mod_read_word(m+0x14+4*i));
            char name[16];const int part=x==&weapon_exact || x==&attached_exact ? -1 : duke_joint_part(duke_model(),cpu->gpr[23]);
            if(x==&attached_exact)std::snprintf(name,sizeof name,"gte_attached");else if(part<0)std::snprintf(name,sizeof name,"gte_weapon");else std::snprintf(name,sizeof name,"garm%d",part);
            present_trace(name,w);
        }
        return;
    }
    if(!view_lock_camera)view_lock_camera=psx_mod_alloc_guest_memory(0x40,16);
    if(!view_lock_matrix)view_lock_matrix=psx_mod_alloc_guest_memory(0x20,16);
    if(!view_lock_camera || !view_lock_matrix)return;
    double c[3][3],v[3][3],mm[3][3],vp[3][3],mp[3][3];
    for(int r=0;r<3;++r)for(int k=0;k<3;++k) {
        c[r][k]=(int16_t)psx_mod_read_half(camera+2*(3*r+k))/4096.0;
        v[r][k]=(int16_t)psx_mod_read_half(camera+0x20+2*(3*r+k))/4096.0;
        mm[r][k]=(int16_t)psx_mod_read_half(m+2*(3*r+k))/4096.0;
    }
    view_exact_camera(c);   // D08A53
    // V is C with each row scaled (the projection's x scale): Vp = that scale
    // exactly (its Q12 rounding then never changes as the view turns), and
    // Mp = M C^T, so Vp Mp^T = S C M^T = V M^T.
    for(int r=0;r<3;++r) {
        const double cn=std::sqrt(c[r][0]*c[r][0]+c[r][1]*c[r][1]+c[r][2]*c[r][2]);
        const double vn=std::sqrt(v[r][0]*v[r][0]+v[r][1]*v[r][1]+v[r][2]*v[r][2]);
        const double dot=v[r][0]*c[r][0]+v[r][1]*c[r][1]+v[r][2]*c[r][2];
        if(cn<0.5 || dot<0.99*vn*cn)return;   // V's rows are not C's, scaled: leave the call alone
        for(int k=0;k<3;++k)vp[r][k]=r==k ? vn/cn : 0;
        for(int k=0;k<3;++k)mp[r][k]=mm[r][0]*c[k][0]+mm[r][1]*c[k][1]+mm[r][2]*c[k][2];
    }
    int32_t eye[3];
    for(int i=0;i<3;++i)eye[i]=int32_t(psx_mod_read_word(camera+0x14+4*i));
    for(int i=0;i<0x40;i+=4)psx_mod_write_word(view_lock_camera+i,psx_mod_read_word(camera+i));
    // D36N: sub-unit placement. The GTE keeps camera space in whole units, so
    // the drawn viewmodel moved in 1-unit steps (2.5 px at the grip at 2560
    // wide): deliberate slow motion read as stair steps. The private matrix's
    // rotation is scaled by k and its offset given in 1/k units: camera space
    // is k times finer and the projection (x/z, y/z) is unchanged.
    // The GTE rotation (Vp Mp^T, 0x800b41dc) saturates at 16 bits (Q12,
    // under 8): keep k so every entry stays below 7.9, else this call uses less.
    double k=std::min(view_subunit(),view_subunit_frame);
    {
        double peak=0;
        for(int r=0;r<3;++r)for(int c2=0;c2<3;++c2)peak=std::max(peak,std::abs(vp[r][r]*mp[c2][r]));
        while(k>1 && peak*k>=7.9){k-=1;++view_subunit_limited;}
    }
    for(int r=0;r<3;++r)for(int c2=0;c2<3;++c2) {
        psx_mod_write_half(view_lock_camera+0x20+2*(3*r+c2),uint16_t(int16_t(std::clamp(std::lround(vp[r][c2]*4096),-32768L,32767L))));
        psx_mod_write_half(view_lock_matrix+2*(3*r+c2),uint16_t(int16_t(std::clamp(std::lround(mp[r][c2]*k*4096),-32768L,32767L))));
    }
    psx_mod_write_half(view_lock_matrix+0x12,psx_mod_read_half(m+0x12));
    double dp[3];
    for(int r=0;r<3;++r) {
        const int32_t fine=int32_t(std::lround(x->view[r]*k));
        dp[r]=fine/k;
        psx_mod_write_word(view_lock_matrix+0x14+4*r,uint32_t(eye[r]+fine));
    }
    if(present_trace_enabled()) {
        // The world point the GTE now sees: eye + C^T dp (Vp dp = V C^T dp).
        double w[3];for(int i=0;i<3;++i)w[i]=eye[i]+c[0][i]*dp[0]+c[1][i]*dp[1]+c[2][i]*dp[2];
        char name[16];const int part=x==&weapon_exact || x==&attached_exact ? -1 : duke_joint_part(duke_model(),cpu->gpr[23]);
        if(x==&attached_exact)std::snprintf(name,sizeof name,"gte_attached");else if(part<0)std::snprintf(name,sizeof name,"gte_weapon");else std::snprintf(name,sizeof name,"garm%d",part);
        present_trace(name,w);
    }
    cpu->gpr[4]=view_lock_camera;cpu->gpr[5]=view_lock_matrix;++view_exact_draws;
}
static bool quick_kick_live();   // kick.inc (D08A53)
// D36N: the Shotgun's support grip; D65: the Crossbow's (developer: fpgrip
// in the console sets the held one's, session only).
static std::array<double,6> support_grip_dev{};static int support_grip_dev_slot=-1;
static const std::array<double,6>& support_grip(unsigned slot) {
    // Shotgun, placed for the eye (stills sweep, note 572): under the front of
    // the fore-end, a little to its left so the knuckles wrap it, rolled 15 degrees.
    static const std::array<double,6> shotgun{-8,72,12,0,0,15};
    // Crossbow: no fixed offset; the glove is seated on the stock in
    // display_arm_matrix (D65). fpgrip adds a developer offset on top.
    static const std::array<double,6> crossbow{};
    static const std::array<double,6> none{};
    static const int shotgun_on=ttk_env_switch("DNTTK_FP_SHOTGUN_GRIP");
    if(support_grip_dev_slot>=0 && unsigned(support_grip_dev_slot)==slot)return support_grip_dev;
    if(slot==5)return shotgun_on ? shotgun : none;
    if(slot==3)return crossbow;
    return none;
}
// D65: the Crossbow glove seat (display_arm_matrix); developer A/B DNTTK_FP_CROSSBOW_GRIP=0.
static bool crossbow_seat_on() {static const int on=ttk_env_switch("DNTTK_FP_CROSSBOW_GRIP");return on!=0;}
bool fp_grip_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strncmp(line,"fpgrip",6) || (line[6] && line[6]!=' '))return false;
    close=false;double v[6]={0,0,0,0,0,0};
    const int n=line[6]?std::sscanf(line+7,"%lf %lf %lf %lf %lf %lf",&v[0],&v[1],&v[2],&v[3],&v[4],&v[5]):0;
    const unsigned slot=weapon_view_slot();
    if(n>=3) {
        // The held weapon's grip (the Crossbow or the Shotgun; otherwise the Shotgun's).
        for(int i=0;i<6;++i)support_grip_dev[i]=v[i];support_grip_dev_slot=slot==3 ? 3 : 5;
        say(slot==3 ? "Crossbow grip set (session only)." : "Shotgun grip set (session only).");
    }
    else if(line[6] && !std::strcmp(line+7,"off")) {support_grip_dev_slot=-1;say("Support grip back to the build's.");}
    else say("Usage: fpgrip ox oy oz [pitch yaw roll] | fpgrip off (developer: the held Shotgun or Crossbow, D36N/D65)");
    return true;
}
#include "viewmodel_motion.inc"   // D36N
#include "switch_motion.inc"      // D63
#include "rpg_deploy.inc"         // D63A
static bool prepare_display_matrix(uint32_t real,uint32_t desc,bool advance=false) {
    if(!advance && display_hand_done)return true;
    live_valid=false;
    if(!weapon_matrix) weapon_matrix=psx_mod_alloc_guest_memory(0x20,16);
    if(!weapon_matrix) return false;
    if(!drawn_muzzle_vector) drawn_muzzle_vector=psx_mod_alloc_guest_memory(8,4);   // D49G
    double c[3][3],h[3][3];
    for(int r=0;r<3;++r) for(int k=0;k<3;++k) {
        c[r][k]=(int16_t)psx_mod_read_half(camera+2*(3*r+k))/4096.0;
        h[r][k]=(int16_t)psx_mod_read_half(real+2*(3*r+k))/4096.0;
    }
    view_exact_camera(c);   // D08A53
    {
        // D36N: this frame's sub-unit factor (view_locked_transform).
        double sp=0;
        for(int r=0;r<3;++r) {
            double vn=0,cn=0;
            for(int k2=0;k2<3;++k2) {const double v=(int16_t)psx_mod_read_half(camera+0x20+2*(3*r+k2))/4096.0;vn+=v*v;cn+=c[r][k2]*c[r][k2];}
            if(cn>0.25)sp=std::max(sp,std::sqrt(vn/cn));
        }
        const unsigned fs=weapon_view_slot();
        const double peak=std::max(1.0,sp)*std::max(1.0,fs<32 ? slot_scale(fs) : 1.0)*1.03;
        double kf=4;while(kf>1 && peak*kf>=7.9)kf-=1;
        view_subunit_frame=kf;
    }
    // Level frame: the camera's right and forward axes without pitch (game Y down).
    const double rl=std::hypot(c[0][0],c[0][2]),fl=std::hypot(c[2][0],c[2][2]);
    if(rl<0.5 || fl<0.1) return false;
    const double l[3][3]={{c[0][0]/rl,0,c[0][2]/rl},{0,1,0},{c[2][0]/fl,0,c[2][2]/fl}};
    // Joint matrices are stored world-to-joint: the renderer transposes them
    // (0x80010d60) before camera+0x20 times the result, and the flash offset
    // is transpose(hand) times the muzzle vector. So a joint's world rotation
    // is the transpose of its matrix (W = H^T below).
    // Torso joint and the hand relative to it: Jw^T W = Jr H^T, Jw^T (t - Jt) = Jr (t - Jt).
    const int torso_joint=duke_part_joint(desc,part_spine);
    if(torso_joint<0) return false;
    const uint32_t mats=psx_mod_read_word(player+0x3c),torso_m=mats+0x20*torso_joint;
    double jr[3][3],jt[3],t[3],hw[3][3],jw[3][3];
    for(int r=0;r<3;++r) for(int k2=0;k2<3;++k2) jr[r][k2]=(int16_t)psx_mod_read_half(torso_m+2*(3*r+k2))/4096.0;
    for(int i=0;i<3;++i) {jt[i]=(int32_t)psx_mod_read_word(torso_m+0x14+4*i);t[i]=(int32_t)psx_mod_read_word(real+0x14+4*i);}
    for(int r=0;r<3;++r) for(int k2=0;k2<3;++k2) {hw[r][k2]=h[k2][r];jw[r][k2]=jr[k2][r];}
    double hr[3][3],lj[3][3];
    mat_mul(jr,hw,hr);mat_quat(hr,live_q);
    for(int r=0;r<3;++r) live_rel[r]=jr[r][0]*(t[0]-jt[0])+jr[r][1]*(t[1]-jt[1])+jr[r][2]*(t[2]-jt[2]);
    // Torso pose in the level frame, for recording a firing pose.
    mat_mul(l,jw,lj);mat_quat(lj,live_torso_q);
    for(int r=0;r<3;++r) {
        double d=0;for(int i=0;i<3;++i) d+=l[r][i]*(jt[i]-(int32_t)psx_mod_read_word(camera+0x14+4*i));
        live_torso[r]=d;
    }
    live_valid=true;
    double rel[3],v[3],lh[3][3];
    bool ready=false;
    if(!display_pose(lh,rel,ready)) {
        // No torso reference yet: the live pose in the level frame.
        mat_mul(l,hw,lh);
        for(int r=0;r<3;++r) {double d=0;for(int i=0;i<3;++i) d+=l[r][i]*(t[i]-(int32_t)psx_mod_read_word(camera+0x14+4*i));rel[r]=d;}
    }
    if(advance)weapon_readies+=ready;
    if(kick>0.01 && ready) {
        // Muzzle up about the grip's level-frame x axis (game Y is down), and back.
        const double a=-kick_angle*kick,cs=std::cos(a),sn=std::sin(a);
        const double rx[3][3]={{1,0,0},{0,cs,-sn},{0,sn,cs}};
        mat_mul(rx,lh,lh);rel[2]-=kick_back*kick;
    }
    if(advance)kick*=kick_decay;
    {
        // Per-weapon tilt: pitch about x (muzzle up is negative about x, game Y
        // down), yaw about y, roll about z, all in the level frame.
        unsigned tslot=weapon_view_slot();
        // D49F: "boltlaunch off" shows both Gatlings in the old pose.
        const double* tilt=tslot<32 ? slot_tilt(tslot) : weapon_slot_tilt[0];
        if(tslot==7 && !laser_toe_in()) tilt=gatling_old_tilt;
        if(tilt[0] || tilt[1] || tilt[2]) {
            const double d=3.14159265358979/180,p=-tilt[0]*d,y=tilt[1]*d,r=tilt[2]*d;
            const double rx[3][3]={{1,0,0},{0,std::cos(p),-std::sin(p)},{0,std::sin(p),std::cos(p)}};
            const double ry[3][3]={{std::cos(y),0,std::sin(y)},{0,1,0},{-std::sin(y),0,std::cos(y)}};
            const double rz[3][3]={{std::cos(r),-std::sin(r),0},{std::sin(r),std::cos(r),0},{0,0,1}};
            double m[3][3];mat_mul(ry,rx,m);mat_mul(m,rz,m);mat_mul(m,lh,lh);
        }
    }
    // D08J7D: the pull-up's high ready, about the grip in the level frame.
    const double raise=std::clamp(onehand_view().raise,0.0,1.0);
    const double* high=onehand_raise_pose();
    if(raise>0) {
        const double d=3.14159265358979/180,p=high[0]*d*raise,r=high[1]*d*raise;
        const double rx[3][3]={{1,0,0},{0,std::cos(p),-std::sin(p)},{0,std::sin(p),std::cos(p)}};
        const double rz[3][3]={{std::cos(r),-std::sin(r),0},{std::sin(r),std::cos(r),0},{0,0,1}};
        double m[3][3];mat_mul(rz,rx,m);mat_mul(m,lh,lh);
    }
    // D53G: the idle gesture, about the grip in the level frame (as the tilt).
    double idle_pose[6];fp_idle_view(idle_pose);
    // D36N: the viewmodel motion layer, the same pose convention, added on.
    {
        // Once per live frame, at its first build (the arms build before the
        // hand), so every part of the rig draws this frame's pose.
        static uint64_t motion_host=~0ull;
        if(!render_override && !motion_frame_done && input_host_frame()!=motion_host) {
            motion_frame_done=true;motion_host=input_host_frame();motion_update(c);
        }
        double m[6];motion_view(m);
        for(int i=0;i<6;++i) idle_pose[i]+=m[i];
        double sp[6];switch_view(sp);   // D63: the switch's drop and rise
        for(int i=0;i<6;++i) idle_pose[i]+=sp[i];
    }
    if(idle_pose[0] || idle_pose[1] || idle_pose[2]) {
        const double d=3.14159265358979/180,p=idle_pose[0]*d,y=idle_pose[1]*d,r=idle_pose[2]*d;
        const double rx[3][3]={{1,0,0},{0,std::cos(p),-std::sin(p)},{0,std::sin(p),std::cos(p)}};
        const double ry[3][3]={{std::cos(y),0,std::sin(y)},{0,1,0},{-std::sin(y),0,std::cos(y)}};
        const double rz[3][3]={{std::cos(r),-std::sin(r),0},{std::sin(r),std::cos(r),0},{0,0,1}};
        double m[3][3];mat_mul(ry,rx,m);mat_mul(m,rz,m);mat_mul(m,lh,lh);
    }
    const double* anchor=weapon_anchor();const double k=weapon_motion();
    const unsigned slot=weapon_view_slot();
    const double* extra=slot<32 ? slot_offset(slot) : weapon_slot_offset[0];
    for(int r=0;r<3;++r) v[r]=anchor[r]+k*(rel[r]-weapon_reference[r])+extra[r]+raise*high[2+r]+idle_pose[3+r];
    // The level-frame world rotation lh is shown pitched with the view: world
    // rotation C^T lh, stored transposed as lh^T C. The render's C (x scaled)
    // times its transpose gives lh; the flash offset follows the same rotation.
    double out[3][3];
    for(int r=0;r<3;++r) for(int k2=0;k2<3;++k2) out[r][k2]=lh[0][r]*c[0][k2]+lh[1][r]*c[1][k2]+lh[2][r]*c[2][k2];
    for(int r=0;r<3;++r) for(int k2=0;k2<3;++k2)
        psx_mod_write_half(weapon_matrix+2*(3*r+k2),(uint16_t)(int16_t)std::clamp(std::lround(out[r][k2]*4096),-32768L,32767L));
    psx_mod_write_half(weapon_matrix+0x12,0);

    for(int i=0;i<3;++i) {
        const double w=(int32_t)psx_mod_read_word(camera+0x14+4*i)+c[0][i]*v[0]+c[1][i]*v[1]+c[2][i]*v[2];
        psx_mod_write_word(weapon_matrix+0x14+4*i,(uint32_t)(int32_t)std::lround(w));
    }
    view_exact_keep(weapon_exact,weapon_matrix,v);
    std::memcpy(weapon_exact.rot,out,sizeof out);weapon_exact.has_rot=true;
    {
        // D49: the drawn barrel tip, as the muzzle flash 0x800341e4 places it
        // (hand translation + transpose(hand) times the slot's muzzle vector,
        // shorts at 0x800c45b0 + slot*0x2c), in this draw's view frame. The
        // energy beam's drawn root starts here (frame_replay.cpp).
        const uint32_t ws=psx_mod_read_byte(player+0x3b9);
        double m[3],pw[3];
        const double ms=drawn_muzzle_scale();   // D49G: the tip of the mesh as drawn
        for(int i=0;i<3;++i) m[i]=(int16_t)psx_mod_read_half(0x800c45b0u+ws*0x2cu+2*i)*ms;
        for(int i=0;i<3;++i) {
            double d=(int32_t)psx_mod_read_word(weapon_matrix+0x14+4*i);
            for(int r=0;r<3;++r) d+=(int16_t)psx_mod_read_half(weapon_matrix+2*(3*r+i))/4096.0*m[r];
            pw[i]=d-(int32_t)psx_mod_read_word(camera+0x14+4*i);
        }
        for(int r=0;r<3;++r) fp_muzzle_view[r]=c[r][0]*pw[0]+c[r][1]*pw[1]+c[r][2]*pw[2];
        fp_muzzle_ok=ws<32;
        static const bool axis_trace=std::getenv("DNTTK_FP_AXIS_TRACE")!=nullptr;
        if(axis_trace) std::fprintf(stderr,"[TTK fp axis] slot %u m %.0f,%.0f,%.0f lh %.3f,%.3f,%.3f / %.3f,%.3f,%.3f / %.3f,%.3f,%.3f v %.0f,%.0f,%.0f tip %.0f,%.0f,%.0f\n",ws,m[0],m[1],m[2],
            lh[0][0],lh[0][1],lh[0][2],lh[1][0],lh[1][1],lh[1][2],lh[2][0],lh[2][1],lh[2][2],v[0],v[1],v[2],fp_muzzle_view[0],fp_muzzle_view[1],fp_muzzle_view[2]);
    }
    if(present_trace_enabled()) {
        double hand[3];
        for(int i=0;i<3;++i) hand[i]=int32_t(psx_mod_read_word(weapon_matrix+0x14+4*i));
        present_trace("weapon_hand",hand);
        // D08A53: a point off the grip along all three weapon axes, through
        // the written Q12 rotation, so a rotation-only vibration shows too.
        double axis[3];
        for(int k=0;k<3;++k) {
            axis[k]=hand[k];
            for(int r=0;r<3;++r) axis[k]+=(int16_t)psx_mod_read_half(weapon_matrix+2*(3*r+k))/4096.0*128;
        }
        present_trace("weapon_axis",axis);
    }
    if(advance)display_hand_done=true;
    return true;
}
// Retail arm meshes, posed from the accepted wrist toward an offscreen
// shoulder. Each bone retains its native length; the display-only swing puts
// its child endpoint exactly at the next joint. No skeleton or event edits.
static bool display_arm_matrix(uint32_t real,uint32_t desc,unsigned part) {
    const unsigned wrist_part=part<13?12:15;
    const int wrist_joint=duke_part_joint(desc,wrist_part);
    const int elbow_joint=duke_part_joint(desc,wrist_part-1);
    const int shoulder_joint=duke_part_joint(desc,wrist_part-2);
    if(wrist_joint<0 || elbow_joint<0 || shoulder_joint<0)return false;
    const uint32_t mats=psx_mod_read_word(player+0x3c);
    const uint32_t source[3]={mats+0x20*shoulder_joint,mats+0x20*elbow_joint,mats+0x20*wrist_joint};
    Mat3 h,d,delta,c;
    double native[3][3],target[3][3];
    for(int r=0;r<3;++r)for(int k=0;k<3;++k) {
        h[r][k]=(int16_t)psx_mod_read_half(real+2*(3*r+k))/4096.0;
        d[r][k]=(int16_t)psx_mod_read_half(weapon_matrix+2*(3*r+k))/4096.0;
        c[r][k]=(int16_t)psx_mod_read_half(camera+2*(3*r+k))/4096.0;
    }
    view_exact_camera(c);   // D08A53
    // D08A53: with the lock, the weapon's unrounded rotation (not its Q12 copy).
    if(view_exact_on() && weapon_matrix && weapon_exact.has_rot && view_exact_matches(weapon_exact,weapon_matrix,false))
        std::memcpy(d,weapon_exact.rot,sizeof d);
    for(int r=0;r<3;++r)for(int k=0;k<3;++k)
        delta[r][k]=d[0][r]*h[0][k]+d[1][r]*h[1][k]+d[2][r]*h[2][k];
    // D08A53: the grip the chains hang from, unrounded (view_locked_transform),
    // so the arms do not inherit the weapon matrix's whole-unit translation.
    double grip_w[3];
    {
        const bool exact=view_exact_on() && weapon_matrix && view_exact_matches(weapon_exact,weapon_matrix,false);
        for(int r=0;r<3;++r) {
            grip_w[r]=int32_t(psx_mod_read_word(weapon_matrix+0x14+4*r));
            if(exact) {grip_w[r]=int32_t(psx_mod_read_word(camera+0x14+4*r));for(int k=0;k<3;++k)grip_w[r]+=c[k][r]*weapon_exact.view[k];}
        }
    }
    for(int n=0;n<3;++n)for(int r=0;r<3;++r) {
        native[n][r]=grip_w[r];
        for(int k=0;k<3;++k)native[n][r]+=delta[r][k]*((int32_t)psx_mod_read_word(source[n]+0x14+4*k)-(int32_t)psx_mod_read_word(real+0x14+4*k));
    }
    Mat3 posed[3];
    for(int n=0;n<3;++n) {
        Mat3 j;for(int r=0;r<3;++r)for(int k=0;k<3;++k)j[r][k]=(int16_t)psx_mod_read_half(source[n]+2*(3*r+k))/4096.0;
        for(int r=0;r<3;++r)for(int k=0;k<3;++k)posed[n][r][k]=j[r][0]*delta[k][0]+j[r][1]*delta[k][1]+j[r][2]*delta[k][2];
    }
    // Move a chain toward a pose relative to the right wrist (q per joint,
    // left: the support wrist), keeping the native bone lengths.
    auto toward=[&](const double (*pq)[4],const double* pleft,double weight,const double (*pbone)[3]=nullptr,const double* pscale=nullptr) {
        const unsigned base=part<13?0:3;
        for(int n=0;n<3;++n) {
            Mat3 relative,reference,current;quat_mat(pq[base+n],relative);
            for(int r=0;r<3;++r)for(int k=0;k<3;++k) {
                reference[r][k]=relative[0][r]*d[0][k]+relative[1][r]*d[1][k]+relative[2][r]*d[2][k];
                current[r][k]=posed[n][r][k];
            }
            double qa[4],qb[4];mat_quat(current,qa);mat_quat(reference,qb);
            const auto q=crouch_slerp({qa[0],qa[1],qa[2],qa[3]},{qb[0],qb[1],qb[2],qb[3]},weight);
            quat_mat(q.data(),posed[n]);
            if(pscale)for(auto& row:posed[n])for(double& x:row)x*=pscale[base+n];
        }
        if(part<13)for(int r=0;r<3;++r) {
            double wrist=grip_w[r];
            for(int k=0;k<3;++k)wrist+=d[k][r]*pleft[k];
            native[2][r]+=(wrist-native[2][r])*weight;
        }
        // Reconstruct parent origins from the rotated native child offsets:
        // blending positions independently would shorten bones and open seams.
        for(int n=1;n>=0;--n) {
            const unsigned child=duke_part_joint(desc,wrist_part-1+n);
            for(int r=0;r<3;++r) {
                native[n][r]=native[n+1][r];
                for(int k=0;k<3;++k)native[n][r]-=posed[n][k][r]*(pbone ? pbone[(part<13?0:3)+n][k] : double(int32_t(psx_mod_read_word(desc+0x44+0x28*child+0x14+4*k))));
            }
        }
    };
    // D08A53: the current pose from exact channel data, not the rounded skeleton.
    ExactArms exact=exact_arm_pose();
    static const int bias_on=ttk_env_switch("DNTTK_FP_EXACT_BIAS");
    // Only while both arm channels hold one key: then the live skeleton and
    // the channel pose show the same pose, and the difference is the rest
    // bias alone (moving between keys they can be a tick apart; a run key is
    // blended toward the ready grip, which the live pose is not).
    const bool rest_sample=exact.valid && bias_on && !render_override && arm_still_tick && !exact.run_keys && exact.held_keys &&
       psx_mod_read_byte(player+0x22c)==0 && !arm_pose_animated();
    if(rest_sample) {
        // A still live draw: this chain's drawn live pose (posed, native) sets
        // the slot's rest bias, B = R_live E^T B_old (E carries B_old), then the
        // pose is taken again with it.
        const unsigned bslot=weapon_view_slot();
        ArmBias& b=arm_bias[bslot<32?bslot:32];
        if(!b.valid) {b={};for(auto& m:b.rot)for(int r=0;r<3;++r)for(int k=0;k<3;++k)m[r][k]=r==k;for(double& s:b.scale)s=1;}
        const unsigned base=part<13?0:3;
        for(int n=0;n<3;++n) {
            Mat3 live,e,et,tmp,rot;
            // The live matrix is scale s times a rotation: keep both.
            const Mat3& P=posed[n];
            const double det=P[0][0]*(P[1][1]*P[2][2]-P[1][2]*P[2][1])-P[0][1]*(P[1][0]*P[2][2]-P[1][2]*P[2][0])+P[0][2]*(P[1][0]*P[2][1]-P[1][1]*P[2][0]);
            const double s=std::cbrt(std::abs(det));
            if(s<0.5 || s>2)return false;
            {double q[4];mat_quat(P,q);quat_mat(q,rot);}
            b.scale[base+n]=s;
            // relative = d rot^T (posed = relative^T d)
            for(int r=0;r<3;++r)for(int k=0;k<3;++k){live[r][k]=0;for(int i=0;i<3;++i)live[r][k]+=d[r][i]*rot[k][i];}
            quat_mat(exact.q[base+n],e);
            for(int r=0;r<3;++r)for(int k=0;k<3;++k)et[r][k]=e[k][r];
            mat_mul(live,et,tmp);mat_mul(tmp,b.rot[base+n],b.rot[base+n]);
            if(n<2) {
                // bone = -(1/s) rot (parent - child), so (s rot)^T bone = child - parent
                double v[3];for(int r=0;r<3;++r)v[r]=native[n][r]-native[n+1][r];
                for(int k=0;k<3;++k)b.bone[base+n][k]=-(rot[k][0]*v[0]+rot[k][1]*v[1]+rot[k][2]*v[2])/s;
            }
        }
        if(part<13) {
            double v[3],l[3];
            for(int r=0;r<3;++r)v[r]=native[2][r]-grip_w[r];
            for(int r=0;r<3;++r)l[r]=d[r][0]*v[0]+d[r][1]*v[1]+d[r][2]*v[2];
            for(int r=0;r<3;++r)b.left[r]=l[r]-(exact.left[r]-b.left[r]);
        }
        b.valid=true;++arm_bias_updates;
        exact=exact_arm_pose_live();
    }
    if(exact.valid)toward(exact.q,exact.left,1.0,exact.has_bones ? exact.bone : nullptr,exact.has_bones ? exact.scale : nullptr);
    auto run=running_arm_pose();
    double arm_weight=exact.valid && exact.run_baked ? 0 : run.weight;
    const unsigned slot=weapon_view_slot();
    // Keep the accepted right-arm motion. These support hands use the full
    // walking grip during running, with the same native transition ramp.
    if(slot==7 || slot==11)arm_weight=part<13?std::min(1.0,arm_weight/.9):0;
    // D36H2: the Buffalo's native run rolls the forearm cuff through the
    // fixed trigger hand / stock. Keep its ready right-chain relationship
    // during the run contribution; the left grip and reload remain separate.
    if(slot==6)arm_weight=part>=13?std::min(1.0,arm_weight/.9):0;
    // User-selected Flamethrower / Energy contact: the middle firing key is
    // also the ready support grip. Only the left chain changes; events and
    // recoil remain live. Energy retains its additional housing clearance.
    if(part<13 && (slot==9 || slot==10)) {
        RunArms firing;
        if(arm_reference(24,2,firing)) {run=firing;arm_weight=1;}
    }
    // D36H11: the Freezer's firing clip (34) swings the support hand off the
    // weapon. Hold the left chain on its ready grip (clip 29, key 0) through
    // idle, firing and running; the right chain, events and recoil stay live.
    // Developer override: DNTTK_FP_FREEZER_HOLD=anim,key (-1,-1 = native).
    static const std::array<int,2> freezer_hold=[]{
        std::array<int,2> v{29,0};const char* t=std::getenv("DNTTK_FP_FREEZER_HOLD");
        if(t && std::sscanf(t,"%d,%d",&v[0],&v[1])!=2)v={29,0};
        return v;
    }();
    if(part<13 && slot==11 && freezer_hold[0]>=0) {
        RunArms held;
        if(arm_reference(unsigned(freezer_hold[0]),unsigned(freezer_hold[1]),held)) {run=held;arm_weight=1;}
    }
    // D48: the Gatling's firing clip (34) alternates two keys every frame and
    // throws the support hand up over the barrel and back. Hold the left
    // chain on the ready grip (clip 29, key 0) like the Freezer: it then
    // rides the weapon matrix, so only the gun's own recoil kick moves it.
    // Base record 7 and Laser Gatling 28 share display slot 7.
    // Developer override: DNTTK_FP_GATLING_HOLD=anim,key (-1,-1 = native).
    static const std::array<int,2> gatling_hold=[]{
        std::array<int,2> v{29,0};const char* t=std::getenv("DNTTK_FP_GATLING_HOLD");
        if(t && std::sscanf(t,"%d,%d",&v[0],&v[1])!=2)v={29,0};
        return v;
    }();
    if(part<13 && slot==7 && gatling_hold[0]>=0) {
        RunArms held;
        if(arm_reference(unsigned(gatling_hold[0]),unsigned(gatling_hold[1]),held)) {run=held;arm_weight=1;}
    }
    // D36N: the Shotgun's support chain held on its ready grip (clip 20 key 0)
    // through ready, run, fire, pump and return (viewmodel_motion.inc).
    if(part<13 && slot==5) {
        // D36U: on the draw and put-away of a modern switch the hold is full
        // from the first drawn frame (the published value blends in a tick late).
        const unsigned upper=psx_mod_read_half(player+0x74);
        const double hold=(upper==21 || upper==22) && switch_shotgun_grip() ? 1.0 : motion_value(7);
        RunArms held;
        if(hold>0 && arm_reference(20,0,held)) {run=held;arm_weight=std::max(arm_weight,hold);}
    }
    if(arm_weight>0)toward(run.q,run.left,arm_weight);
    if(part<13) {
        const double scale=slot_scale(weapon_view_slot());
        for(int r=0;r<3;++r) {
            const double grip=grip_w[r];
            const double shift=(native[2][r]-grip)*(scale-1);
            for(int n=0;n<3;++n)native[n][r]+=shift;
        }
    }
    Mat3 rifle_wrist{};bool rifle_support=false;
    // D36H1: bring the Gatling support palm onto the underside. Translate
    // the whole left chain before solving its connected endpoints; the right
    // hand, weapon anchor, wrist rotation and native bone lengths stay fixed.
    // Camera-space units (Y down), shared by the base and Laser Gatling.
    if(part<13 && weapon_view_slot()==7) {
        for(int r=0;r<3;++r) {
            const double shift=12*c[0][r]-12*c[1][r];
            for(int n=0;n<3;++n)native[n][r]+=shift;
        }
    }
    // D36H11: seat the Freezer support glove against the housing's left
    // side. Camera-space units (Y down, Z forward): 30 up, 40 toward the eye,
    // whole chain translated before the endpoint solve like D36H1.
    // Developer override: DNTTK_FP_FREEZER_SHIFT=x,y,z.
    if(part<13 && slot==11) {
        static const std::array<double,3> shift=[]{
            std::array<double,3> v{0,-30,-40};const char* t=std::getenv("DNTTK_FP_FREEZER_SHIFT");
            if(t && std::sscanf(t,"%lf,%lf,%lf",&v[0],&v[1],&v[2])!=3)v={0,-30,-40};
            return v;
        }();
        for(int r=0;r<3;++r)for(int n=0;n<3;++n)
            native[n][r]+=shift[0]*c[0][r]+shift[1]*c[1][r]+shift[2]*c[2][r];
    }
    // D65: seat the Crossbow support glove against the stock. The wrist
    // joint lands at the same gun point in every costume, but each costume
    // has its own glove box (part 12's mesh, joint record +0x24), and the
    // native pose left its top 11-19 units below the stock. Each draw, the
    // glove's highest vertex along the gun's z (toward the stock) under the
    // current hand rotation is lifted to the stock's underside: mesh 117's
    // keel at y 248-256 is z 33, plus one unit of embedding so no sliver of
    // background shows. Only lifts; A/B DNTTK_FP_CROSSBOW_GRIP=0.
    if(part<13 && slot==3 && crossbow_seat_on()) {
        const uint32_t mesh=psx_mod_read_word(desc+0x44+0x28*wrist_joint+0x24);
        const unsigned count=(mesh>=0x80010000 && mesh<0x801fff00) || costume_owns(mesh) ? psx_mod_read_byte(mesh+6) : 0;   // D18E: an era costume's copy
        const uint32_t verts=count ? psx_mod_read_word(mesh+0x10) : 0;
        if(count && count<=64 && ((verts>=0x80010000 && verts<0x801fff00) || costume_owns(verts))) {
            double rel[3],wrist=0,top=-1e9;
            for(int y=0;y<3;++y){rel[y]=0;for(int r=0;r<3;++r)rel[y]+=d[2][r]*posed[2][y][r];}
            for(int r=0;r<3;++r)wrist+=d[2][r]*(native[2][r]-grip_w[r]);
            for(unsigned v=0;v<count;++v) {
                double z=wrist;
                for(int y=0;y<3;++y)z+=rel[y]*int16_t(psx_mod_read_half(verts+8*v+2*y));
                top=std::max(top,z);
            }
            const double lift=34-top;
            // Holding only: a draw or switch carries the hand 60-140 units
            // below the stock; it keeps its native path (full lift to 30,
            // fading out by 60).
            const double amount=lift<=0 ? 0 : lift<=30 ? lift : lift<60 ? lift*(60-lift)/30 : 0;
            for(int r=0;r<3;++r)for(int n2=0;n2<3;++n2)native[n2][r]+=d[2][r]*amount;
        }
    }
    // D36N: the Shotgun's support hand on the fore-end; the Crossbow takes a
    // developer offset here too (fpgrip in the console; offset in the gun's
    // own axes, the hand turned in view axes, degrees).
    if(part<13 && (slot==5 || slot==3)) {
        const std::array<double,6>& grip=support_grip(slot);
        // The Shotgun's rack: back along the barrel (the gun's +y), scaled by the hold.
        const double stroke=slot==5 ? -motion_tuning.pump_stroke*motion_value(6)*motion_value(7) : 0;
        double shift[3];
        for(int r=0;r<3;++r) shift[r]=d[0][r]*grip[0]+d[1][r]*(grip[1]+stroke)+d[2][r]*grip[2];
        for(int r=0;r<3;++r)for(int n2=0;n2<3;++n2)native[n2][r]+=shift[r];
        if(grip[3] || grip[4] || grip[5]) {
            // World rotation about the wrist in view axes: W' = C^T R C W; the
            // joint rows are stored world-to-joint (posed = W^T), so posed' = posed C^T R^T C.
            const double dg=3.14159265358979/180,pa=grip[3]*dg,ya=grip[4]*dg,ra=grip[5]*dg;
            const Mat3 rx={{1,0,0},{0,std::cos(pa),-std::sin(pa)},{0,std::sin(pa),std::cos(pa)}};
            const Mat3 ry={{std::cos(ya),0,std::sin(ya)},{0,1,0},{-std::sin(ya),0,std::cos(ya)}};
            const Mat3 rz={{std::cos(ra),-std::sin(ra),0},{std::sin(ra),std::cos(ra),0},{0,0,1}};
            Mat3 rv,m1,ct,w,wt;mat_mul(ry,rx,m1);mat_mul(m1,rz,rv);
            for(int r=0;r<3;++r)for(int k=0;k<3;++k)ct[r][k]=c[k][r];
            Mat3 t1;mat_mul(ct,rv,t1);mat_mul(t1,c,w);   // world rotation C^T R C
            for(int r=0;r<3;++r)for(int k=0;k<3;++k)wt[r][k]=w[k][r];
            Mat3 o;mat_mul(posed[2],wt,o);std::memcpy(posed[2],o,sizeof o);
        }
    }
    // Energy Weapon: move the connected support chain clear of the housing.
    if(part<13 && slot==10)for(int r=0;r<3;++r)for(int n=0;n<3;++n)
        native[n][r]-=20*c[0][r];
    if(part<13 && weapon_view_slot()==6) {
        Mat3 right,left,inverse,relative;double rp[3],lp[3],offset[3];
        if(rifle_ready_arm(1,right,rp) && rifle_ready_arm(2,left,lp)) {
            for(int r=0;r<3;++r)for(int k=0;k<3;++k)inverse[r][k]=right[k][r];
            mat_mul(inverse,left,relative);
            for(int r=0;r<3;++r) {
                offset[r]=0;for(int k=0;k<3;++k)offset[r]+=inverse[r][k]*(lp[k]-rp[k]);
            }
            // D36H2: the glove's upper face and rifle fore-end otherwise
            // differ by less than one depth unit. Camera/GTE rounding during
            // yaw reverses their painter order. Seat the support grip six
            // units farther along the rifle, retaining the native-clock pull
            // and moving the connected chain with its wrist.
            offset[1]+=6-70*rifle_reload_pose().pull;
            for(int r=0;r<3;++r) {
                double wrist=grip_w[r];
                for(int k=0;k<3;++k)wrist+=d[k][r]*offset[k]*slot_scale(6);
                const double shift=wrist-native[2][r];
                for(int n=0;n<3;++n)native[n][r]+=shift;
                for(int k=0;k<3;++k) {
                    rifle_wrist[r][k]=0;
                    for(int j=0;j<3;++j)rifle_wrist[r][k]+=relative[j][r]*d[j][k];
                }
            }
            rifle_support=true;
        }
    }
    std::memcpy(target[2],native[2],sizeof target[2]);
    // D48 trace: the drawn support wrist (recomp/tools/local/present_trace.py).
    if(present_trace_enabled() && part==12) {
        present_trace("support_hand",target[2]);
        // D36U: the support chain's clip and key as drawn, for switch labs.
        present_trace_value("arm_slot",slot);
        present_trace_value("arm_upper",psx_mod_read_half(player+0x74));
        present_trace_value("arm_key",psx_mod_read_half(player+0x78));
        present_trace_value("arm_hold",motion_value(7));
    }
    const double side=part<13?-1:1;
    for(int n=1;n>=0;--n) {
        double length=0;for(int r=0;r<3;++r)length+=std::pow(native[n+1][r]-native[n][r],2);
        length=std::sqrt(length);
        if(length<1 || length>1024)return false;
        // Camera-space direction from child to parent, with Y down. Elbows
        // continue below the wrist; shoulders continue below the screen.
        const double dir[3]={side*(n?0.35:0.2),n?0.85:0.9,n?-0.4:-0.38};
        const double norm=std::sqrt(dir[0]*dir[0]+dir[1]*dir[1]+dir[2]*dir[2]);
        for(int r=0;r<3;++r)target[n][r]=target[n+1][r]+length*(c[0][r]*dir[0]+c[1][r]*dir[1]+c[2][r]*dir[2])/norm;
    }
    const unsigned n=part-(wrist_part-2);
    // A segment's drawn rotation: its pose turned so its bone points at its target.
    auto segment=[&](unsigned i,Mat3 o) {
        Mat3 swing={{1,0,0},{0,1,0},{0,0,1}};
        if(i<2) {
            double a[3],b[3],an=0,bn=0;
            for(int r=0;r<3;++r) {a[r]=native[i+1][r]-native[i][r];b[r]=target[i+1][r]-target[i][r];an+=a[r]*a[r];bn+=b[r]*b[r];}
            for(int r=0;r<3;++r){a[r]/=std::sqrt(an);b[r]/=std::sqrt(bn);}
            const double dot=std::clamp(a[0]*b[0]+a[1]*b[1]+a[2]*b[2],-1.0,1.0);
            if(dot<-.9999) {
                double axis[3]={0,-a[2],a[1]};
                if(std::abs(a[0])>.9){axis[0]=-a[1];axis[1]=a[0];axis[2]=0;}
                const double len=std::sqrt(axis[0]*axis[0]+axis[1]*axis[1]+axis[2]*axis[2]);
                for(double& v:axis)v/=len;
                for(int r=0;r<3;++r)for(int k=0;k<3;++k)swing[r][k]=2*axis[r]*axis[k]-(r==k?1:0);
            } else {
                const double v[3]={a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
                const Mat3 cross={{0,-v[2],v[1]},{v[2],0,-v[0]},{-v[1],v[0],0}};
                Mat3 square;mat_mul(cross,cross,square);
                for(int r=0;r<3;++r)for(int k=0;k<3;++k)swing[r][k]+=cross[r][k]+square[r][k]/(1+dot);
            }
        }
        for(int r=0;r<3;++r)for(int k=0;k<3;++k)o[r][k]=posed[i][r][0]*swing[k][0]+posed[i][r][1]*swing[k][1]+posed[i][r][2]*swing[k][2];
        if(rifle_support && i==2)std::memcpy(o,rifle_wrist,sizeof(Mat3));
    };
    Mat3 out;segment(n,out);
    if(exact.valid && n<2) {
        // D08A53: segment rolls. Each forearm keeps its roll about its own axis
        // against the hand, and each upper arm against its forearm, at a rest
        // value per slot (eased toward the drawn roll only while still); the
        // bend and swing stay animated (joint rows are their axes in the world;
        // twist by swing-twist of R = ref seg^T about a = ref b).
        static const int roll_on=ttk_env_switch("DNTTK_FP_WRIST_ROLL");
        const unsigned side=part<13?0:1,rslot=weapon_view_slot()<32?weapon_view_slot():32;
        const bool sample=!render_override && arm_still_tick && !exact.run_keys && psx_mod_read_byte(player+0x22c)==0 && !arm_pose_animated();
        auto axis_of=[&](unsigned i,double* b) {
            double bn=0;for(int r=0;r<3;++r){b[r]=target[i+1][r]-target[i][r];bn+=b[r]*b[r];}
            bn=std::sqrt(bn);if(bn<=1)return false;
            for(int r=0;r<3;++r)b[r]/=bn;
            return true;
        };
        auto twist=[&](const Mat3& seg,const Mat3& ref,const double* b) {
            Mat3 rel;double q[4],a[3];
            for(int r=0;r<3;++r)for(int k=0;k<3;++k)rel[r][k]=ref[r][0]*seg[k][0]+ref[r][1]*seg[k][1]+ref[r][2]*seg[k][2];
            mat_quat(rel,q);
            for(int r=0;r<3;++r)a[r]=ref[r][0]*b[0]+ref[r][1]*b[1]+ref[r][2]*b[2];
            const double an=std::sqrt(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]);
            return an<1e-6 ? 0.0 : 2*std::atan2((q[1]*a[0]+q[2]*a[1]+q[3]*a[2])/an,q[0])*57.29578;
        };
        // Turn a segment about its axis by +t (adds t to its twist against ref).
        auto turn=[&](Mat3& o,const double* b,double deg) {
            const double th=deg/57.29578,cs=std::cos(th),sn=std::sin(th);
            for(int row=0;row<3;++row) {
                double v[3];std::memcpy(v,o[row],sizeof v);
                const double bv=b[0]*v[0]+b[1]*v[1]+b[2]*v[2];
                const double cx[3]={b[1]*v[2]-b[2]*v[1],b[2]*v[0]-b[0]*v[2],b[0]*v[1]-b[1]*v[0]};
                for(int r=0;r<3;++r)o[row][r]=v[r]*cs+cx[r]*sn+b[r]*bv*(1-cs);
            }
        };
        auto lock=[&](Mat3& o,const Mat3& ref,unsigned i,bool live) {
            double b[3];if(!axis_of(i,b))return;
            const double ang=twist(o,ref,b);
            const unsigned k=side*2+i;
            if(live && sample) {
                ArmRoll& rest=arm_roll[rslot][k];
                static uint64_t eased[4]={~0ull,~0ull,~0ull,~0ull};
                const uint64_t tick=input_host_frame();
                if(!rest.valid)rest={true,ang};
                else if(tick!=eased[k])rest.deg+=0.3*std::remainder(ang-rest.deg,360.0);
                static const bool roll_log=std::getenv("DNTTK_FP_ROLL_LOG")!=nullptr;
                if(roll_log)std::fprintf(stderr,"[TTK roll] slot %u k %u ang %.1f rest %.1f\n",rslot,k,ang,rest.deg);
                eased[k]=tick;
            }
            if(roll_on && exact.has_roll[k])turn(o,b,exact.roll_w[side]*std::remainder(exact.roll[k]-ang,360.0));
        };
        const Mat3& hand=rifle_support ? rifle_wrist : posed[2];
        Mat3 ref;
        if(n==1) {lock(out,hand,1,true);std::memcpy(ref,hand,sizeof ref);}
        else {segment(1,ref);lock(ref,hand,1,false);lock(out,ref,0,true);}
        if(present_trace_enabled()) {
            double b[3];
            if(axis_of(n,b)) {char name[16];std::snprintf(name,sizeof name,"tw%u",part);present_trace_value(name,twist(out,ref,b));}
        }
    }
    if(!hidden_matrix)hidden_matrix=psx_mod_alloc_guest_memory(0x20,16);
    if(!hidden_matrix)return false;
    for(int r=0;r<3;++r)for(int k=0;k<3;++k)
        psx_mod_write_half(hidden_matrix+2*(3*r+k),(uint16_t)(int16_t)std::clamp(std::lround(out[r][k]*4096),-32768L,32767L));
    psx_mod_write_half(hidden_matrix+0x12,0);
    for(int r=0;r<3;++r)psx_mod_write_word(hidden_matrix+0x14+4*r,(uint32_t)(int32_t)std::lround(target[n][r]));
    {
        double view[3];
        for(int r=0;r<3;++r) {view[r]=0;for(int k=0;k<3;++k)view[r]+=c[r][k]*(target[n][k]-int32_t(psx_mod_read_word(camera+0x14+4*k)));}
        view_exact_keep(hidden_exact,hidden_matrix,view);
    }
    if(present_trace_enabled()) {
        // D08A53: each drawn arm segment's origin and a point off it along
        // its three axes (the written matrix), as drawn.
        double o[3],x[3];
        for(int k=0;k<3;++k) {
            o[k]=int32_t(psx_mod_read_word(hidden_matrix+0x14+4*k));x[k]=o[k];
            for(int r=0;r<3;++r) x[k]+=(int16_t)psx_mod_read_half(hidden_matrix+2*(3*r+k))/4096.0*64;
        }
        char name[16];
        std::snprintf(name,sizeof name,"arm%u",part);present_trace(name,o);
        std::snprintf(name,sizeof name,"arm%ux",part);present_trace(name,x);
    }
    return true;
}
// D14E1: the collision solver can move the eye outside the actor, especially
// up and sideways at a corner. A headless world skeleton is not a valid external
// representation. Admit it only inside a conservative eye-over-pelvis envelope.
// Evaluate actual draw matrices, also in replay; no cached camera-valid latch.
static bool first_person_body_eye_inside(uint32_t desc,uint32_t mats,bool crouched_legs=false) {
    const int root=duke_part_joint(desc,0);
    if(root<0)return false;
    const uint32_t base=mats+0x20*root+0x14;
    double dx=double((int32_t)psx_mod_read_word(camera+0x14))-(int32_t)psx_mod_read_word(base);
    double dz=double((int32_t)psx_mod_read_word(camera+0x1c))-(int32_t)psx_mod_read_word(base+8);
    const double height=double((int32_t)psx_mod_read_word(base+4))-(int32_t)psx_mod_read_word(camera+0x18);
    double minimum_height=128;
    if(crouched_legs) {
        const int neck=duke_part_joint(desc,part_neck);
        if(neck>=0) {
            const uint32_t head=mats+0x20*neck+0x14;
            const double nx=double((int32_t)psx_mod_read_word(head))-(int32_t)psx_mod_read_word(base);
            const double nz=double((int32_t)psx_mod_read_word(head+8))-(int32_t)psx_mod_read_word(base+8);
            const double rise=double((int32_t)psx_mod_read_word(base+4))-(int32_t)psx_mod_read_word(head+4);
            const double lean=nx*nx+nz*nz;
            // The crouch gait leans the neck forward while its low eye can
            // lag between neck and pelvis. Admit that swept body footprint,
            // not a globally larger circle or an unconditional crouch bypass.
            // Evaluate draw matrices so replay/save entry needs no new state.
            if(lean<=192.0*192.0 && rise>=0 && rise<=256) {
                const double t=lean>0 ? std::clamp((dx*nx+dz*nz)/lean,0.0,1.0) : 0;
                dx-=t*nx;dz-=t*nz;
                minimum_height=64;
            }
        }
    }
    return dx*dx+dz*dz<=96.0*96.0 && height>=minimum_height && height<=352;
}
// D36H8: empty arms hang from the shoulders, not the pelvis. A forward-leaning
// action (the airborne ledge reach 109) carries the eye up to about 120 units
// ahead of the pelvis while it stays over the neck, so the pelvis envelope
// alone switched the reaching arms on and off between frames. Arms are also
// admitted while the eye sits over the neck joint; a displaced eye fails both.
// Same draw matrices as the body test: no state, identical in replay.
static bool first_person_arms_eye_inside(uint32_t desc,uint32_t mats) {
    const int neck=duke_part_joint(desc,part_neck);
    if(neck<0)return false;
    const uint32_t base=mats+0x20*neck+0x14;
    const double dx=double((int32_t)psx_mod_read_word(camera+0x14))-(int32_t)psx_mod_read_word(base);
    const double dz=double((int32_t)psx_mod_read_word(camera+0x1c))-(int32_t)psx_mod_read_word(base+8);
    const double height=double((int32_t)psx_mod_read_word(base+4))-(int32_t)psx_mod_read_word(camera+0x18);
    return dx*dx+dz*dz<=128.0*128.0 && height>=0 && height<=224;
}
static bool first_person_hide_body_joint(CPUState* cpu,uint32_t desc,uint32_t mats,int part) {
    const bool native_body=(part>=0 && part<=9) || part==20 || part==21;
    const bool empty_arms=psx_mod_read_byte(player+0x3b8)==0 &&
        (fp_policy.action==PerspectiveAction::Ground || fp_policy.action==PerspectiveAction::Committed ||
         fp_policy.action==PerspectiveAction::Fall) && part>=10 && part<=15;
    // D36J5: only ordinary legs return by default; torso/root stay hidden.
    // Explicit "visible" retains the diagnostic comparison, including D14E1.
    // Kick/door owners run first; arms keep their existing policies.
    const char* body=std::getenv("DNTTK_FP_BODY");
    const char* legs=ttk_live_env("DNTTK_FP_LEGS");
    const bool leg_part=(part>=1 && part<=8) || part==21;
    const bool ground=fp_policy.action==PerspectiveAction::Ground ||
        fp_policy.action==PerspectiveAction::Committed || fp_policy.action==PerspectiveAction::Fall;
    const bool show_legs=leg_part && (!legs || std::strcmp(legs,"off")) &&
        (!body || !*body);
    const bool hide_native=native_body && input_modern_controls() &&
        (!body || std::strcmp(body,"visible")) && !show_legs;
    // The upright eye-over-pelvis envelope is only a locomotion safety rule.
    // Authenticated action eyes (climb, use, swimming, flight) intentionally
    // leave that envelope. Their existing perspective owner remains the gate.
    if(show_legs && !ground)return false;
    const unsigned animation=psx_mod_read_half(player+0x60);
    const bool crouched_legs=show_legs && (animation==176 || animation==178) &&
        psx_mod_read_byte(player+0x22c)<=1 && psx_mod_read_byte(player+0x22d)<=1;
    if(!hide_native && ((!native_body && !empty_arms) || first_person_body_eye_inside(desc,mats,crouched_legs) ||
        (empty_arms && first_person_arms_eye_inside(desc,mats))))return false;
    // The camera itself is a valid matrix whose origin is exactly at the eye.
    // Native whole-joint rejection therefore sees depth zero. No scratch
    // allocation can fail open; do not grant the polygon-depth bridge.
    limb_claim(cpu,LimbOwner::HiddenBody,part);
    cpu->gpr[5]=camera;
    return true;
}
// D36J5: move the complete ordinary leg rig behind the eye's horizontal
// heading. At maximum downward pitch the running thighs otherwise expose
// their open hip ends. One rigid translation preserves the gait, proportions,
// foot height and thigh attachment; gameplay and kick matrices stay native.
// D36J5 r5: the horizontal setback (along the view heading) that puts both
// semantic hip roots `margin` below the fixed H=256 picture, from the native
// hip matrices and the current draw camera. Unbounded; 0 when already clear,
// infinite when moving back cannot lower them (looking up).
static double leg_hip_clearance(uint32_t desc,uint32_t mats,double margin) {
    const double x=int16_t(psx_mod_read_half(camera+12)),z=int16_t(psx_mod_read_half(camera+16));
    const double length=std::hypot(x,z);
    if(length<1)return 0;
    const double down=-(x*int16_t(psx_mod_read_half(camera+6))+z*int16_t(psx_mod_read_half(camera+10)))/(4096*length);
    const double gain=down+.5*length/4096;
    double need=0;
    for(unsigned part:{1u,5u}) {
        const int joint=duke_part_joint(desc,part);
        if(joint<0)continue;
        double y=0,zcam=0;
        for(unsigned k=0;k<3;++k) {
            const double delta=double(int32_t(psx_mod_read_word(mats+32*joint+20+4*k)))-int32_t(psx_mod_read_word(camera+20+4*k));
            y+=delta*int16_t(psx_mod_read_half(camera+6+2*k))/4096;
            zcam+=delta*int16_t(psx_mod_read_half(camera+12+2*k))/4096;
        }
        const double short_by=margin-(y-.5*zcam);
        if(short_by<=0)continue;
        need=std::max(need,gain>.001?short_by/gain:HUGE_VAL);
    }
    return need;
}
static constexpr double leg_setback_max=192;
// D35I7: the extra screen-down shift (beyond the D36H6 lowering `base`) that
// keeps both shoulder roots `margin` below the bottom of the fixed H=256
// picture, as leg_hip_clearance does for the hips. Moving along camera row 1
// adds exactly the shift to the view height and leaves depth unchanged, so
// the need is direct. 0 when already clear (ordinary walking and looking).
static double arm_shoulder_margin(double fallback) {
    static const double m=[fallback]{const char* t=std::getenv("DNTTK_FP_ARM_SHOULDER_MARGIN");return t?std::atof(t):fallback;}();
    return m;
}
static double arm_shoulder_clearance(uint32_t desc,uint32_t mats,double base) {
    const double margin=arm_shoulder_margin(160);
    double need=0;
    for(unsigned part:{part_left_shoulder,part_right_shoulder}) {
        const int joint=duke_part_joint(desc,part);
        if(joint<0)continue;
        double y=0,zcam=0;
        for(unsigned k=0;k<3;++k) {
            const double delta=double(int32_t(psx_mod_read_word(mats+32*joint+20+4*k)))-int32_t(psx_mod_read_word(camera+20+4*k));
            y+=delta*int16_t(psx_mod_read_half(camera+6+2*k))/4096;
            zcam+=delta*int16_t(psx_mod_read_half(camera+12+2*k))/4096;
        }
        need=std::max(need,margin-(y+base-.5*zcam));
    }
    return need;
}
// D14G1: while Duke swims underwater (native mode 5) the root-anchored swim
// eye cannot frame his legs. Horizontal strokes keep them out of view, but
// Space / Ctrl stand the body up or dive it, and the thighs then rose into
// the picture without a torso, or around the eye (backwards near walls).
// Underwater swim legs are hidden. Surface treading (mode 4) keeps them with
// the ladder clearance below and a larger margin (the shorts' mesh rises well
// above the hip joints); a stroke (backstroke kicks) that the bounded setback
// cannot clear hides them for that draw instead of showing open shorts.
// Developer A/B only: DNTTK_FP_SWIM_LEGS=native (the plain D36J5 legs);
// DNTTK_FP_SWIM_LEG_MARGIN=<units> tunes the surface margin.
static PSX_RL uint64_t swim_legs_hidden=0;
PSX_RL_COPY(swim_legs_hidden)
static bool swim_legs_native() {
    static const bool native=[]{const char* t=std::getenv("DNTTK_FP_SWIM_LEGS");return t && !std::strcmp(t,"native");}();
    return native;
}
static double swim_surface_leg_margin() {
    static const double m=[]{const char* t=std::getenv("DNTTK_FP_SWIM_LEG_MARGIN");return t?std::atof(t):240.0;}();
    return m;
}
static bool swim_surface_legs() {
    return fp_policy.action==PerspectiveAction::Swimming && psx_mod_read_byte(player+0x22c)==4 && !swim_legs_native();
}
static bool first_person_swim_legs_hidden(uint32_t desc,uint32_t mats) {
    if(fp_policy.action!=PerspectiveAction::Swimming || swim_legs_native())return false;
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    if(mode==5)return true;
    return mode==4 && leg_hip_clearance(desc,mats,swim_surface_leg_margin())>leg_setback_max;
}
// D35I6: planted feet on a climbing wall. The wall climb (D35I2) plants
// both feet on the panel, about 45 units in front of the pelvis, and draws
// the knees up beside the climb eye. The ladder's rigid setback (D36J5 r5,
// the whole rig moved back along the view heading) cleared the open thigh
// tops looking down but carried the feet 110-190 units off the wall. On the
// wall the legs are drawn instead as a two-bone chain: the ankle and toe
// joints keep their native world matrices (the feet stay where the pose
// planted them), the hip roots move back by the setback, and each knee is
// re-solved on its own leg's bend plane with the native thigh and shin
// lengths. The thigh and shin take the smallest world rotation that carries
// their native bone onto the solved one (their twist is kept); the right
// thigh's accessory (part 21) follows the thigh. Draw-only; gameplay
// matrices, the hit skeleton and third person keep the native pose.
// The setback is the smallest that puts both hip roots and both solved
// knees `wall_leg_margin()` below the bottom of the fixed H=256 picture
// (the small negative default leaves a sliver of the knees in view at the
// look limit), bounded by leg_setback_max and by the legs' reach.
// Measured (offscreen, cowboy and medieval): thigh about 224-228, shin about
// 255-260; the largest setback needs about 450 of their 487 reach.
// Joint matrices map local to world as world = M^T local + T (rows are the
// local axes in world), so a world rotation Q gives M' = M Q^T.
// Developer tuning only: DNTTK_FP_WALL_LEG_MARGIN=<units>;
// DNTTK_FP_WALL_LEGS=rigid restores the plain setback for comparison.
static double wall_leg_margin() {
    static const double m=[]{const char* t=std::getenv("DNTTK_FP_WALL_LEG_MARGIN");return t?std::atof(t):-20.0;}();
    return m;
}
static bool wall_legs_rigid() {
    static const bool r=[]{const char* t=std::getenv("DNTTK_FP_WALL_LEGS");return t && !std::strcmp(t,"rigid");}();
    return r;
}
struct WallLeg {double hip[3],knee[3],q_thigh[3][3],q_shin[3][3];};
static void wall_leg_point(uint32_t mats,int joint,double p[3]) {
    for(unsigned k=0;k<3;++k)p[k]=int32_t(psx_mod_read_word(mats+32*joint+20+4*k));
}
// The minimal rotation taking direction a onto direction b (both nonzero).
static void wall_leg_align(const double a[3],const double b[3],double q[3][3]) {
    const double la=std::sqrt(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]),lb=std::sqrt(b[0]*b[0]+b[1]*b[1]+b[2]*b[2]);
    const double u[3]={a[0]/la,a[1]/la,a[2]/la},w[3]={b[0]/lb,b[1]/lb,b[2]/lb};
    const double v[3]={u[1]*w[2]-u[2]*w[1],u[2]*w[0]-u[0]*w[2],u[0]*w[1]-u[1]*w[0]};
    const double c=u[0]*w[0]+u[1]*w[1]+u[2]*w[2],f=1/std::max(1+c,1e-6);
    const double vx[3][3]={{0,-v[2],v[1]},{v[2],0,-v[0]},{-v[1],v[0],0}};
    for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j) {
        double sq=0;for(unsigned k=0;k<3;++k)sq+=vx[i][k]*vx[k][j];
        q[i][j]=(i==j)+vx[i][j]+sq*f;
    }
}
// One leg (hip part `hip`, knee hip+1, ankle hip+2) with its hip root moved
// back by setback along the view heading (hx,hz unit). False when a joint is
// missing, the native leg is straight (no bend plane) or out of reach.
static bool wall_leg_solve(uint32_t desc,uint32_t mats,unsigned hip,double setback,double hx,double hz,WallLeg& out) {
    const int jh=duke_part_joint(desc,hip),jk=duke_part_joint(desc,hip+1),ja=duke_part_joint(desc,hip+2);
    if(jh<0 || jk<0 || ja<0)return false;
    double h[3],k[3],a[3];
    wall_leg_point(mats,jh,h);wall_leg_point(mats,jk,k);wall_leg_point(mats,ja,a);
    const double thigh[3]={k[0]-h[0],k[1]-h[1],k[2]-h[2]},shin[3]={a[0]-k[0],a[1]-k[1],a[2]-k[2]};
    const double l1=std::sqrt(thigh[0]*thigh[0]+thigh[1]*thigh[1]+thigh[2]*thigh[2]);
    const double l2=std::sqrt(shin[0]*shin[0]+shin[1]*shin[1]+shin[2]*shin[2]);
    // The native bend direction: the knee's offset across the hip-ankle line.
    double u[3]={a[0]-h[0],a[1]-h[1],a[2]-h[2]};
    double d=std::sqrt(u[0]*u[0]+u[1]*u[1]+u[2]*u[2]);
    if(l1<1 || l2<1 || d<1)return false;
    for(double& c:u)c/=d;
    double along=thigh[0]*u[0]+thigh[1]*u[1]+thigh[2]*u[2];
    double n[3]={thigh[0]-along*u[0],thigh[1]-along*u[1],thigh[2]-along*u[2]};
    if(std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2])<4)return false;
    // The moved hip root and the solved knee on the same bend side.
    for(unsigned i=0;i<3;++i)out.hip[i]=h[i];
    out.hip[0]-=setback*hx;out.hip[2]-=setback*hz;
    double u2[3]={a[0]-out.hip[0],a[1]-out.hip[1],a[2]-out.hip[2]};
    const double d2=std::sqrt(u2[0]*u2[0]+u2[1]*u2[1]+u2[2]*u2[2]);
    if(d2>=l1+l2-1 || d2<=std::abs(l1-l2)+1)return false;
    for(double& c:u2)c/=d2;
    const double nu=n[0]*u2[0]+n[1]*u2[1]+n[2]*u2[2];
    for(unsigned i=0;i<3;++i)n[i]-=nu*u2[i];
    const double nl=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
    if(nl<1e-3)return false;
    const double t=(l1*l1-l2*l2+d2*d2)/(2*d2),side=std::sqrt(std::max(l1*l1-t*t,0.0));
    for(unsigned i=0;i<3;++i)out.knee[i]=out.hip[i]+t*u2[i]+side*n[i]/nl;
    const double thigh2[3]={out.knee[0]-out.hip[0],out.knee[1]-out.hip[1],out.knee[2]-out.hip[2]};
    const double shin2[3]={a[0]-out.knee[0],a[1]-out.knee[1],a[2]-out.knee[2]};
    wall_leg_align(thigh,thigh2,out.q_thigh);
    wall_leg_align(shin,shin2,out.q_shin);
    return true;
}
// A world point's height above the bottom of the H=256 picture, in the
// units leg_hip_clearance uses (its margin).
static double wall_leg_above_bottom(const double p[3]) {
    double y=0,zcam=0;
    for(unsigned k=0;k<3;++k) {
        const double delta=p[k]-int32_t(psx_mod_read_word(camera+20+4*k));
        y+=delta*int16_t(psx_mod_read_half(camera+6+2*k))/4096;
        zcam+=delta*int16_t(psx_mod_read_half(camera+12+2*k))/4096;
    }
    return y-.5*zcam;
}
// Both legs at the smallest setback in [base, leg_setback_max] that puts
// their hips and solved knees the margin below the picture; the legs' reach
// bounds it, and the reach itself is used when nothing within it clears
// (the hips and knees only descend as the setback grows). False (the caller
// keeps the rigid setback) when the legs cannot be solved at the base.
static bool wall_legs_solve(uint32_t desc,uint32_t mats,double base,double hx,double hz,WallLeg legs[2]) {
    const double margin=wall_leg_margin();
    auto solve=[&](double s,WallLeg out[2]) {
        return wall_leg_solve(desc,mats,1,s,hx,hz,out[0]) && wall_leg_solve(desc,mats,5,s,hx,hz,out[1]);
    };
    auto clear=[&](const WallLeg l[2]) {
        for(unsigned i=0;i<2;++i)
            if(wall_leg_above_bottom(l[i].hip)<margin || wall_leg_above_bottom(l[i].knee)<margin)return false;
        return true;
    };
    if(!solve(base,legs))return false;
    if(clear(legs))return true;
    WallLeg t[2];
    double reach=leg_setback_max;
    if(!solve(reach,t)) {
        double lo=base,hi=reach;
        for(int i=0;i<12;++i) {const double m=(lo+hi)/2;(solve(m,t)?lo:hi)=m;}
        reach=lo;
    }
    double lo=base,hi=reach;
    if(solve(hi,t) && clear(t))
        for(int i=0;i<12;++i) {const double m=(lo+hi)/2;(solve(m,t) && clear(t)?hi:lo)=m;}
    return solve(hi,legs);
}
// Writes the wall leg matrix for part into dst; false leaves the caller's
// rigid setback.
static bool wall_leg_matrix(uint32_t desc,uint32_t mats,int part,const WallLeg legs[2],uint32_t native,uint32_t dst) {
    const unsigned leg=(part>=5)?1:0,role=part==21?0:unsigned(part-(leg?5:1));
    for(unsigned i=0;i<0x20;i+=4)psx_mod_write_word(dst+i,psx_mod_read_word(native+i));
    if(role>=2)return true;      // ankle and toe: native, planted
    const WallLeg& l=legs[leg];
    const double (*q)[3]=role==0?l.q_thigh:l.q_shin;
    double m[3][3];
    for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)m[i][j]=int16_t(psx_mod_read_half(native+2*(3*i+j)))/4096.0;
    for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j) {
        double v=0;for(unsigned k=0;k<3;++k)v+=m[i][k]*q[j][k];   // M Q^T
        psx_mod_write_half(dst+2*(3*i+j),uint16_t(int16_t(std::lround(std::clamp(v*4096,-32768.0,32767.0)))));
    }
    double t[3];
    if(part==21) {   // rides on the right thigh: rotate its offset from the hip root
        const int jh=duke_part_joint(desc,5);
        double h[3],p[3];wall_leg_point(mats,jh,h);
        for(unsigned k=0;k<3;++k)p[k]=int32_t(psx_mod_read_word(native+20+4*k))-h[k];
        for(unsigned i=0;i<3;++i)t[i]=l.hip[i]+q[i][0]*p[0]+q[i][1]*p[1]+q[i][2]*p[2];
    } else for(unsigned i=0;i<3;++i)t[i]=role==0?l.hip[i]:l.knee[i];
    for(unsigned k=0;k<3;++k)psx_mod_write_word(dst+20+4*k,uint32_t(int32_t(std::lround(t[k]))));
    return true;
}
static void first_person_legs_matrix(CPUState* cpu,uint32_t desc,uint32_t mats) {
    const double x=int16_t(psx_mod_read_half(camera+12));
    const double z=int16_t(psx_mod_read_half(camera+16));
    const double length=std::hypot(x,z);
    if(length<1)return;
    double setback=48;
    // D36H9 trial (user, 2026-11-04): in a ledge hang move the dangling legs
    // back along the view heading, toward the bottom of the screen looking
    // down. Tuned with the user to a sliver at the 60-degree look limit (88
    // units: about 2% of the screen height at FOV 90).
    // Developer tuning only: DNTTK_FP_HANG_LEGS_BACK=<units>.
    if(hang_eye_setback()) {
        static const double back=[]{const char* t=std::getenv("DNTTK_FP_HANG_LEGS_BACK");return t?std::atof(t):88.0;}();
        setback+=back;
    }
    // Ladder-end hangs swing both open thigh roots into the eye view, as
    // surface swimming does looking down (D14G1). Move the entire rig only as
    // far as needed to put both roots below the fixed H=256 picture, with room
    // for their mesh cross-sections. Both chains and the attachment share this
    // draw-only translation.
    if(fp_policy.action==PerspectiveAction::Ladder || swim_surface_legs()) {
        const double need=leg_hip_clearance(desc,mats,swim_surface_legs()?swim_surface_leg_margin():48);
        // Looking up, moving back cannot lower them: keep the setback (as r5).
        if(std::isfinite(need))setback=std::min(std::max(setback,need),leg_setback_max);
    }
    // D36T: a grounded pose can swing the hips forward too: the pipe bomb
    // throw lunges them up to about 55 units forward and 35 up, and at the
    // look limit both open thigh tops came into the picture. The ground owners
    // take the computed clearance with an 85-unit margin: the hips' own
    // clearance standing still at the look limit (about 88), so a lunge never
    // raises the legs above the standing framing. 0 whenever the hips are
    // already that low (standing, kicks, jumps; at level and mid pitch).
    // Measured margins: 48 left the throw's thigh tops in view, 64 most of
    // them; 85 held the standing framing through the throw.
    // Developer tuning only: DNTTK_FP_GROUND_LEG_MARGIN=<units> (off: none).
    if(fp_policy.action==PerspectiveAction::Ground || fp_policy.action==PerspectiveAction::Committed ||
       fp_policy.action==PerspectiveAction::Fall) {
        static const double margin=[]{const char* t=std::getenv("DNTTK_FP_GROUND_LEG_MARGIN");
            return !t?85.0:!std::strcmp(t,"off")?-HUGE_VAL:std::atof(t);}();
        if(std::isfinite(margin)) {
            const double need=leg_hip_clearance(desc,mats,margin);
            if(present_trace_enabled() && int(cpu->gpr[23])==duke_part_joint(desc,1)) present_trace_value("ground_leg_need",need);
            if(std::isfinite(need))setback=std::min(std::max(setback,need),leg_setback_max);
        }
    }
    if(!hidden_matrix)hidden_matrix=psx_mod_alloc_guest_memory(0x20,16);
    if(!hidden_matrix)return;
    const uint32_t native=cpu->gpr[5];
    // D35I6: the wall's planted-feet legs (above). A leg that cannot be
    // solved keeps the rigid setback with the hip clearance, as before.
    if(fp_policy.action==PerspectiveAction::Wall) {
        WallLeg legs[2];
        if(!wall_legs_rigid() && wall_legs_solve(desc,mats,setback,x/length,z/length,legs) &&
           wall_leg_matrix(desc,mats,duke_joint_part(desc,cpu->gpr[23]),legs,native,hidden_matrix)) {
            // D14G1 trace (present_trace.py), with the solved knee and the planted ankle.
            if(present_trace_enabled() && int(cpu->gpr[23])==duke_part_joint(desc,1)) {
                present_trace("leg_hip_l",legs[0].hip);present_trace("wall_knee_l",legs[0].knee);
                double ankle[3];wall_leg_point(mats,duke_part_joint(desc,3),ankle);present_trace("wall_ankle_l",ankle);
            }
            cpu->gpr[5]=hidden_matrix;
            return;
        }
        const double need=leg_hip_clearance(desc,mats,240);
        if(std::isfinite(need))setback=std::min(std::max(setback,need),leg_setback_max);
    }
    for(unsigned i=0;i<0x20;i+=4)
        psx_mod_write_word(hidden_matrix+i,psx_mod_read_word(native+i));
    psx_mod_write_word(hidden_matrix+20,psx_mod_read_word(native+20)-int32_t(std::lround(setback*x/length)));
    psx_mod_write_word(hidden_matrix+28,psx_mod_read_word(native+28)-int32_t(std::lround(setback*z/length)));
    // D14G1 trace: the drawn left hip (recomp/tools/local/present_trace.py).
    if(present_trace_enabled() && int(cpu->gpr[23])==duke_part_joint(desc,1)) {
        const double h[3]={double(int32_t(psx_mod_read_word(hidden_matrix+20))),
            double(int32_t(psx_mod_read_word(hidden_matrix+24))),double(int32_t(psx_mod_read_word(hidden_matrix+28)))};
        present_trace("leg_hip_l",h);
    }
    cpu->gpr[5]=hidden_matrix;
}
// D14E: a first-person presentation of the native torso, hinged at its
// existing waist. The retail chest crowds the eye when admitted unchanged,
// especially crouched. Keep the pelvis heading, remove upper-channel pitch,
// and recline the chest as eye-to-waist clearance decreases. No FOV-dependent
// scaling, camera movement, gameplay skeleton edits or new replay state.
// Reuse the pre-reserved arm scratch: each joint consumes it before the next.
static void first_person_torso_matrix(CPUState* cpu,uint32_t desc,uint32_t mats) {
    const int root_joint=duke_part_joint(desc,0);
    if(!hidden_matrix || root_joint<0)return;
    const uint32_t native=cpu->gpr[5],root=mats+0x20*root_joint;
    const double fx=(int16_t)psx_mod_read_half(root+12),fz=(int16_t)psx_mod_read_half(root+16);
    const double length=std::hypot(fx,fz);
    if(length<2048)return; // an unsupported inverted root keeps its native pose
    const double forward[3]={fx/length,0,fz/length};
    const double right[3]={forward[2],0,-forward[0]};
    const double height=double((int32_t)psx_mod_read_word(native+0x18))-
                        double((int32_t)psx_mod_read_word(camera+0x18));
    const double clearance=std::clamp((282.0-height)/70.0,0.0,1.0);
    const double angle=(35.0+25.0*clearance)*3.14159265358979323846/180.0;
    const double cs=std::cos(angle),sn=std::sin(angle);
    for(unsigned i=0;i<0x20;i+=4)
        psx_mod_write_word(hidden_matrix+i,psx_mod_read_word(native+i));
    for(unsigned i=0;i<3;++i) {
        const double up=i==1?1.0:0.0;
        psx_mod_write_half(hidden_matrix+2*i,(uint16_t)(int16_t)std::lround(4096*right[i]));
        psx_mod_write_half(hidden_matrix+6+2*i,(uint16_t)(int16_t)std::lround(4096*(cs*up+sn*forward[i])));
        psx_mod_write_half(hidden_matrix+12+2*i,(uint16_t)(int16_t)std::lround(4096*(-sn*up+cs*forward[i])));
    }
    cpu->gpr[5]=hidden_matrix;
}
// 0x800292a0 entry from the joint loop (ra 0x80034c6c): the hand joint's transform.
static bool interaction_depth_bridge(PerspectiveAction action) {
    // All contact owners admit the complete arm chain to polygon clipping
    // instead of losing whole segments at the joint origin.
    // This changes loop admission only, never their world depth or lighting.
    return action==PerspectiveAction::Push || action==PerspectiveAction::Use ||
        action==PerspectiveAction::Mirror || action==PerspectiveAction::Wall || action==PerspectiveAction::Ladder ||
        action==PerspectiveAction::Pole || action==PerspectiveAction::Mantle ||
        action==PerspectiveAction::Overhead || action==PerspectiveAction::WaterExit;
}
// D14G: holstered swimming strokes carry native hands in front of an eye that
// sits at the pitched body's shoulder plane. Whole-joint culling kept hands and
// cuffs but dropped the arms, and free look exposes open shoulder ends. Empty
// hands share the contact rig; armed swimming keeps its display arms.
static bool swim_contact_arms(PerspectiveAction action) {
    return action==PerspectiveAction::Swimming && psx_mod_read_byte(player+0x3b8)==0;
}
static bool contact_arm_action(PerspectiveAction action) {
    return interaction_depth_bridge(action) || swim_contact_arms(action);
}
// D35D1: a steady first-person grip for push/pull. Pull 119 and push 120 turn
// Duke around to shove with his back; their native hands sweep across the
// view and the shoulders swap sides. In first person the arms instead hold
// the object's near face in front of the body, built from the native grab
// 121 hold (both sides averaged into one mirrored pose), placed by Duke's
// gameplay facing (+0x1c, constant while holding) and the object's box.
// Grab 121 blends from native by how near its hands are to that hold, so
// the reach in and the let-go stay continuous; 119/120 hold fully. The only
// host state is the release marker (push_letgo), carried by render replay.
// Animation, movement and the third-person/reflection draws stay native.
struct PushGrip {contact_arm::Vec pos[3];double rows[3][3][3];double weight;};
// Hold-pose rows of semantic parts 10/11/12 in Duke's body frame (right,
// down, forward), in 1/4096. The right chain mirrors these.
static constexpr int16_t push_grip_rows[3][3][3]={
    {{3760,1554,-477},{-1315,3615,1407},{955,-1138,3817}},
    {{3855,1384,54},{-344,804,4002},{1341,-3770,873}},
    {{3317,1713,1686},{-1720,-316,3704},{1679,-3707,464}},
};
static bool push_grip(uint32_t desc,int first,const contact_arm::Vec* native,PushGrip& out) {
    using contact_arm::Vec;
    if(fp_policy.action!=PerspectiveAction::Push)return false;
    const char* mode=std::getenv("DNTTK_FP_PUSH_GRIP");
    if(mode && !std::strcmp(mode,"native"))return false;
    const unsigned animation=psx_mod_read_half(player+0x60);
    if(!push_animation(animation))return false;
    const uint32_t object=psx_mod_read_word(player+0x290);
    PushBounds box;
    if(!push_bounds(object,box))return false;
    // D17AY: Duke and the object as this draw shows them (in-between game
    // ticks in a redraw); the box moves with the object.
    double at[3],heading=0,object_at[3];
    draw_object_pose(player,at,&heading);
    draw_object_pose(object,object_at,nullptr);
    double object_seen[3];   // D17AY trace reference: where the object is drawn
    present_trace_reference=true;draw_object_pose(object,object_seen,nullptr);present_trace_reference=false;
    {
        const int32_t dx=int32_t(std::lround(object_at[0]))-int32_t(psx_mod_read_word(object+4));
        const int32_t dy=int32_t(std::lround(object_at[1]))-int32_t(psx_mod_read_word(object+8));
        const int32_t dz=int32_t(std::lround(object_at[2]))-int32_t(psx_mod_read_word(object+12));
        box.x0+=dx;box.x1+=dx;box.y0+=dy;box.y1+=dy;box.z0+=dz;box.z1+=dz;
    }
    const double yaw=heading*tau/4096;
    const Vec fwd={std::sin(yaw),0,std::cos(yaw)},right={fwd.z,0,-fwd.x},down={0,1,0};
    const Vec pos={at[0],at[1],at[2]};
    const double side=first==10?-1:1;
    auto world=[&](Vec b){return right*b.x+down*b.y+fwd*b.z;};
    // Native hold hands (body frame) for the grab-121 blend.
    const Vec hold=first==10?Vec{-152,-36,277}:Vec{176,-18,201};
    double weight=1;
    // The release replays 121 from its start: hold until its let-go phase.
    if(animation==121 && !(push_letgo && psx_mod_read_half(player+0x6a)==0)) {
        const Vec d=native[2]-pos,local={d.dot(right),d.y,d.dot(fwd)};
        const double t=std::clamp(1-(local-hold).length()/300,0.0,1.0);
        weight=t*t*(3-2*t);
        if(weight<=0)return false;
    }
    // Near face and lateral extent of the held object's box, from Duke.
    double face=1e9,lmin=1e9,lmax=-1e9;
    for(int32_t x:{box.x0,box.x1})for(int32_t z:{box.z0,box.z1}) {
        const Vec c=Vec{double(x),pos.y,double(z)}-pos;
        face=std::min(face,c.dot(fwd));lmin=std::min(lmin,c.dot(right));lmax=std::max(lmax,c.dot(right));
    }
    // Knuckles on the face at chest height (85 units keeps the glove out of
    // the retail dumpster face), below the top edge and within its width.
    Vec hand={side*150,std::max(-150.0,box.y0-pos.y+60),std::clamp(face-85,180.0,360.0)};
    if(lmax-lmin>160)hand.x=std::clamp(hand.x,lmin+60,lmax-60);
    const Vec shoulder={side*92,-139,75};
    // Fingers pitched 55 degrees up from the hold's forward grip.
    const double c=std::cos(55*tau/360),s=std::sin(55*tau/360);
    for(int n=0;n<3;++n)for(int r=0;r<3;++r) {
        Vec b={push_grip_rows[n][r][0]/4096.0,push_grip_rows[n][r][1]/4096.0,push_grip_rows[n][r][2]/4096.0};
        // Mirror the right chain across the body's sagittal plane.
        if(side>0)b=r==0?Vec{b.x,-b.y,-b.z}:Vec{-b.x,b.y,b.z};
        // Pitch the hand's fingers up toward the face.
        if(n==2)b={b.x,b.y*c-b.z*s,b.y*s+b.z*c};
        const Vec w=world(b);
        out.rows[n][r][0]=w.x;out.rows[n][r][1]=w.y;out.rows[n][r][2]=w.z;
    }
    // Anchor to the eye, not Duke's position: the eye is the view's own
    // in-between point (and the late camera's center), and the push eye sits
    // straight over Duke's position, so in a live frame this is the same place.
    const Vec eye={double(int32_t(psx_mod_read_word(camera+20))),
                   double(int32_t(psx_mod_read_word(camera+24))),
                   double(int32_t(psx_mod_read_word(camera+28)))};
    const Vec anchor={eye.x,pos.y,eye.z};
    out.pos[0]=anchor+world(shoulder);out.pos[2]=anchor+world(hand);
    out.pos[1]=(out.pos[0]+out.pos[2])*.5;
    // D14H draws Duke through the body camera (interpolated yaw) while the
    // object uses the late mouse camera. Place the grip where the late camera
    // sees it: p' = eye + B^T L (p - eye), rows likewise.
    // D17AY trace reference: the object's center, seen like the grip.
    Vec centre={object_seen[0],object_seen[1]+(box.y0+box.y1)*.5-object_at[1],object_seen[2]};
    int16_t late[9];
    if(replay_late_rotation(late)) {
        double m[3][3]={};
        for(int r=0;r<3;++r)for(int k=0;k<3;++k)for(int j=0;j<3;++j)
            m[r][k]+=int16_t(psx_mod_read_half(camera+2*(3*j+r)))/4096.0*late[3*j+k]/4096.0;
        auto map=[&](Vec v){return Vec{m[0][0]*v.x+m[0][1]*v.y+m[0][2]*v.z,
            m[1][0]*v.x+m[1][1]*v.y+m[1][2]*v.z,m[2][0]*v.x+m[2][1]*v.y+m[2][2]*v.z};};
        for(Vec& p:out.pos)p=eye+map(p-eye);
        centre=eye+map(centre-eye);
        for(auto& part:out.rows)for(auto& row:part) {
            const Vec w=map(Vec{row[0],row[1],row[2]});
            row[0]=w.x;row[1]=w.y;row[2]=w.z;
        }
    }
    if(present_trace_enabled() && weight>=1) {
        const double h[3]={out.pos[2].x,out.pos[2].y,out.pos[2].z},o[3]={centre.x,centre.y,centre.z};
        present_trace(first==10?"push_hand_l":"push_hand_r",h);
        if(first==10) {present_trace("push_object",o);present_trace_value("push_heading",heading);}
    }
    out.weight=weight;
    return true;
}
// Blend native rows toward the grip and re-orthonormalize (rows: local axes).
static void push_grip_blend(double rows[3][3],const double grip[3][3],double weight) {
    using contact_arm::Vec;
    Vec r[3];
    for(int k=0;k<3;++k)r[k]={rows[k][0]+(grip[k][0]-rows[k][0])*weight,
        rows[k][1]+(grip[k][1]-rows[k][1])*weight,rows[k][2]+(grip[k][2]-rows[k][2])*weight};
    r[0]=r[0]*(1/r[0].length());
    r[1]=r[1]-r[0]*r[1].dot(r[0]);r[1]=r[1]*(1/r[1].length());
    r[2]={r[0].y*r[1].z-r[0].z*r[1].y,r[0].z*r[1].x-r[0].x*r[1].z,r[0].x*r[1].y-r[0].y*r[1].x};
    for(int k=0;k<3;++k){rows[k][0]=r[k].x;rows[k][1]=r[k].y;rows[k][2]=r[k].z;}
}
// D36H5: a separate first-person contact rig. Hands retain their native world
// matrices; shoulders belong to the eye rig, with elbows solved between them.
// Geometry still uses world depth/lighting, never the weapon overlay. Native
// skeleton, climbing motion, callbacks and saved/replayed simulation stay intact.
static void first_person_contact_arm(CPUState* cpu,uint32_t desc,int part) {
    // Every authenticated contact owner uses the same rig, including Push,
    // Use and Mirror. The perspective resolver owns action eligibility; do
    // not duplicate a traversal-only subset or whitelist animation numbers.
    if(!contact_arm_action(fp_policy.action))return;
    // D08J7D: armed, only the off hand on the lip in the one-handed pull-up.
    const unsigned equipment=psx_mod_read_byte(player+0x3b8);
    if(!input_modern_controls() || part<10 || part>15 ||
       (equipment!=0 && !(equipment==2 && part<13 && onehand_view().offhand)))return;
    const char* mode=std::getenv("DNTTK_FP_CONTACT_ARMS");
    if(mode && !std::strcmp(mode,"native"))return;
    const uint32_t mats=psx_mod_read_word(player+0x3c);
    if(mats<0x80010000 || mats>0x801ffd80)return;
    const int first=part<13?10:13,index=part-first;
    uint32_t source[3];
    using contact_arm::Vec;
    Vec native[3];
    double rows[3][3][3];
    for(int n=0;n<3;++n) {
        const int joint=duke_part_joint(desc,first+n);if(joint<0)return;
        source[n]=mats+32*joint;
        native[n]={double(int32_t(psx_mod_read_word(source[n]+20))),
                   double(int32_t(psx_mod_read_word(source[n]+24))),
                   double(int32_t(psx_mod_read_word(source[n]+28)))};
        for(int r=0;r<3;++r)for(int k=0;k<3;++k)
            rows[n][r][k]=int16_t(psx_mod_read_half(source[n]+2*(3*r+k)))/4096.0;
    }
    if(cpu->gpr[5]!=source[index])return;
    // Bone lengths are the skeleton's; the grip only moves the chain.
    const double upper=(native[1]-native[0]).length(),lower=(native[2]-native[1]).length();
    // Each bone's axis in its own local frame (a skeleton constant), so a
    // gripped source rotation still carries its bone direction.
    Vec bone_axis[2];
    for(int n=0;n<2;++n) {
        const Vec d=native[n+1]-native[n];
        bone_axis[n]={rows[n][0][0]*d.x+rows[n][0][1]*d.y+rows[n][0][2]*d.z,
                 rows[n][1][0]*d.x+rows[n][1][1]*d.y+rows[n][1][2]*d.z,
                 rows[n][2][0]*d.x+rows[n][2][1]*d.y+rows[n][2][2]*d.z};
    }
    PushGrip grip;
    const bool gripped=push_grip(desc,first,native,grip);
    // D08J7D: the armed off hand keeps the lip's height (offhand_on_lip).
    const Vec source_native[3]={native[0],native[1],native[2]};
    const bool pinned=!gripped && equipment==2 && onehand_view().lip;
    if(pinned) {
        const double lip=int32_t(psx_mod_read_word(player+0x1c8));
        native[2].y=lip+std::clamp(native[2].y-lip,-offhand_lip_rest,offhand_lip_rest);
    }
    if(gripped)for(int n=0;n<3;++n) {
        push_grip_blend(rows[n],grip.rows[n],grip.weight);
        native[n]=native[n]+(grip.pos[n]-native[n])*grip.weight;
    }
    // Replay reserves this scratch before forking; 60 Hz without replay may
    // enter directly from a climbing save before any weapon has allocated it.
    auto scratch=[]{
        if(!hidden_matrix)hidden_matrix=psx_mod_alloc_guest_memory(0x20,16);
        return hidden_matrix!=0;
    };
    if(index==2) {
        // Hands keep their native world matrices except in the push grip.
        if((!gripped && !pinned) || !scratch())return;
        for(int r=0;r<3;++r)for(int k=0;k<3;++k)psx_mod_write_half(hidden_matrix+2*(3*r+k),
            uint16_t(int16_t(std::clamp(std::lround(4096*rows[2][r][k]),-32768L,32767L))));
        psx_mod_write_half(hidden_matrix+18,0);
        const double origin[3]={native[2].x,native[2].y,native[2].z};
        for(int k=0;k<3;++k)psx_mod_write_word(hidden_matrix+20+4*k,uint32_t(int32_t(std::lround(origin[k]))));
        cpu->gpr[5]=hidden_matrix;
        return;
    }
    const Vec eye={double(int32_t(psx_mod_read_word(camera+20))),
                   double(int32_t(psx_mod_read_word(camera+24))),
                   double(int32_t(psx_mod_read_word(camera+28)))};
    Vec axes[3];
    for(int r=0;r<3;++r)axes[r]={int16_t(psx_mod_read_half(camera+6*r))/4096.0,
        int16_t(psx_mod_read_half(camera+6*r+2))/4096.0,int16_t(psx_mod_read_half(camera+6*r+4))/4096.0};
    // D36H9: in ledge hangs and mantles the hands stay on the lip while free
    // look turns the eye. Camera-yaw shoulders then slid across the eye and
    // swept each upper arm through the view as a near slab. These shoulders
    // follow Duke's body heading (drawn pose, as the push grip) with the
    // camera's pitch; at zero look offset this is the camera frame.
    // Off by default: looking sideways it brought the shoulder ends beside the
    // eye (user, 2026-11-04). Developer A/B only: DNTTK_FP_CONTACT_ARMS=body.
    if(fp_policy.action==PerspectiveAction::Mantle && mode && !std::strcmp(mode,"body")) {
        double at[3],heading=0;
        draw_object_pose(player,at,&heading);
        const double yaw=heading*tau/4096;
        const Vec fwd={std::sin(yaw),0,std::cos(yaw)};
        const double sp=std::clamp(axes[2].y,-1.0,1.0),cp=std::sqrt(1-sp*sp);
        axes[0]={fwd.z,0,-fwd.x};
        axes[1]=fwd*(-sp)+Vec{0,cp,0};
        axes[2]=fwd*cp+Vec{0,sp,0};
    }
    // Follow the native side continuously through free look, rather than
    // swapping left/right or imposing an angle cutoff. Put the root behind
    // the eye with room for the upper-arm mesh's shoulder surface.
    const double lateral=std::clamp(2*(native[0]-eye).dot(axes[0]),-220.0,220.0);
    const Vec hand_delta=native[2]-eye;
    const Vec hand_local={hand_delta.dot(axes[0]),hand_delta.dot(axes[1]),hand_delta.dot(axes[2])};
    const Vec anchor={lateral,150,-64};
    // Keep the accepted fixed shoulder available for a one-launch A/B test.
    const Vec local=mode && !std::strcmp(mode,"fixed") ? anchor :
        contact_arm::reachable_shoulder(anchor,hand_local,upper,lower);
    const Vec shoulder=eye+axes[0]*local.x+axes[1]*local.y+axes[2]*local.z;
    contact_arm::Pose pose;
    // Author the elbow toward the lower/outside/back of the eye rig. Using
    // the world elbow as the pole lets it bulge into view when free look
    // carries both the shoulder and contact hand behind the camera.
    if(!contact_arm::solve(shoulder,native[2],native[1],axes[0]*(lateral/110)+axes[1]-axes[2],
        upper,lower,pose))return;
    const Vec target[3]={pose.shoulder,pose.elbow,pose.hand};
    // D36H10 trace: the contact hands as drawn (recomp/tools/local/present_trace.py).
    if(present_trace_enabled() && index==0) {const double h[3]={native[2].x,native[2].y,native[2].z};present_trace(first==10?"contact_hand_l":"contact_hand_r",h);}
    Vec a=source_native[index+1]-source_native[index],b=target[index+1]-target[index];
    if(gripped) {
        a={0,0,0};
        for(int r=0;r<3;++r)a=a+Vec{rows[index][r][0],rows[index][r][1],rows[index][r][2]}*
            (r==0?bone_axis[index].x:r==1?bone_axis[index].y:bone_axis[index].z);
    }
    const double scale=b.length()/a.length();
    a=a*(1/a.length());b=b*(1/b.length());
    const double av[3]={a.x,a.y,a.z},bv[3]={b.x,b.y,b.z};
    const double dot=std::clamp(a.dot(b),-1.0,1.0);
    Mat3 swing={{1,0,0},{0,1,0},{0,0,1}};
    if(dot<-.9999) {
        Vec axis=std::abs(a.x)<.9?Vec{0,-a.z,a.y}:Vec{-a.y,a.x,0};
        axis=axis*(1/axis.length());const double v[3]={axis.x,axis.y,axis.z};
        for(int r=0;r<3;++r)for(int k=0;k<3;++k)swing[r][k]=2*v[r]*v[k]-(r==k?1:0);
    } else {
        const double v[3]={av[1]*bv[2]-av[2]*bv[1],av[2]*bv[0]-av[0]*bv[2],av[0]*bv[1]-av[1]*bv[0]};
        const Mat3 cross={{0,-v[2],v[1]},{v[2],0,-v[0]},{-v[1],v[0],0}};
        Mat3 square;mat_mul(cross,cross,square);
        for(int r=0;r<3;++r)for(int k=0;k<3;++k)swing[r][k]+=cross[r][k]+square[r][k]/(1+dot);
    }
    if(!scratch())return;
    for(int r=0;r<3;++r) {
        double row[3]={};
        for(int k=0;k<3;++k)for(int j=0;j<3;++j)
            row[k]+=rows[index][r][j]*swing[k][j];
        const double along=row[0]*bv[0]+row[1]*bv[1]+row[2]*bv[2];
        for(int k=0;k<3;++k)psx_mod_write_half(hidden_matrix+2*(3*r+k),
            uint16_t(int16_t(std::clamp(std::lround(4096*(row[k]+(scale-1)*along*bv[k])),-32768L,32767L))));
    }
    psx_mod_write_half(hidden_matrix+18,0);
    const double origin[3]={target[index].x,target[index].y,target[index].z};
    for(int k=0;k<3;++k)psx_mod_write_word(hidden_matrix+20+4*k,uint32_t(int32_t(std::lround(origin[k]))));
    cpu->gpr[5]=hidden_matrix;
}
static void first_person_weapon_joint(CPUState* cpu,uint32_t ra) {
    if(ra==0x80034c6c && joint_light_save.active) {
        if(weapon_duke_draw && cpu->gpr[20]==player && cpu->gpr[4]==camera &&
           cpu->gpr[29]==joint_light_save.sp && psx_mod_read_word(cpu->gpr[29]+0x98)==camera)
            cpu->gpr[18]=joint_light_save.brightness;
        joint_light_save={};
    }
    // Attached weapon transforms retain their display domain; native arms
    // have always relinquished admission on any intervening transform call.
    if(ra==0x80034c6c) limb_scope_end(cpu);
    else {
        if(limb_draw.world_clip()) limb_scope_end(cpu);
        limb_draw.bridge_joint_depth=false;
    }
    if(ra==0x80034c6c && weapon_duke_draw && fp_blend>=0.5 && orbit_valid &&
       fp_policy.effective && contact_arm_action(fp_policy.action) &&
       cpu->gpr[4]==camera && cpu->gpr[20]==player) {
        const int part=duke_joint_part(duke_model(),cpu->gpr[23]);
        if(part>=int(part_arm_first) && part<=0x0f) {
            if(switch_hides_climb_hands()) {   // D08AK9: between the two weapons, the camera's own matrix (as D42)
                limb_claim(cpu,LimbOwner::HiddenArm,part);
                cpu->gpr[5]=camera;++switch_empty_hides;return;
            }
            limb_claim(cpu,LimbOwner::Interaction,part,true);
            first_person_contact_arm(cpu,duke_model(),part);
        }
    }
    // D12A: the right leg while the first-person quick kick plays (kick.inc).
    if(ra==0x80034c6c && weapon_duke_draw && fp_blend>=0.5 && orbit_valid && kick_leg_joint(cpu)) return;
    // Camera-relative Q/door legs above retain their own complete presentation.
    // Reject unsafe world body before any body-depth bridge or torso fitting.
    if(ra==0x80034c6c && weapon_duke_draw && fp_blend>=0.5 && orbit_valid && fp_policy.effective &&
       cpu->gpr[4]==camera && cpu->gpr[20]==player) {
        const uint32_t desc=duke_model(),mats=psx_mod_read_word(player+0x3c);
        const int part=desc?duke_joint_part(desc,cpu->gpr[23]):-1;
        if(part>=0 && mats>=0x80010000 && mats<=0x801ffd80 &&
           cpu->gpr[5]==mats+0x20*cpu->gpr[23] && fp_policy.action==PerspectiveAction::Death) {
            // D42: the death eye shows none of Duke (as Duke 3D): every joint
            // takes the camera matrix, so the native depth test rejects it.
            limb_claim(cpu,LimbOwner::HiddenBody,part);
            cpu->gpr[5]=camera;
            return;
        }
        if(part>=0 && mats>=0x80010000 && mats<=0x801ffd80 &&
           cpu->gpr[5]==mats+0x20*cpu->gpr[23] && first_person_hide_body_joint(cpu,desc,mats,part))return;
        // Every authenticated first-person action shares the ordinary leg
        // policy. Kick/door chains above already claimed their own parts.
        const char* body=std::getenv("DNTTK_FP_BODY");
        if(((part>=1 && part<=8) || part==21) && (!body || !*body) &&
           mats>=0x80010000 && mats<=0x801ffd80 && cpu->gpr[5]==mats+0x20*cpu->gpr[23]) {
            if(first_person_swim_legs_hidden(desc,mats)) {
                // Hidden at the eye without the polygon-depth bridge (as the body).
                limb_claim(cpu,LimbOwner::HiddenBody,part);
                cpu->gpr[5]=camera;++swim_legs_hidden;
                return;
            }
            limb_claim(cpu,LimbOwner::Legs,part,true);
            first_person_legs_matrix(cpu,desc,mats);
            return;
        }
    }
    // D36J5: ordinary legs retain safe world clipping and native poses.
    // Diagnostic visible-body mode also admits pelvis and fitted torso.
    // Legs/pelvis retain native poses; only the chest gets a draw-local fit.
    // Admit polygons even when their joint origin crosses H. Traversal and
    // interaction bodies keep their accepted policy (D36K owns that review).
    if(ra==0x80034c6c && weapon_duke_draw && fp_blend>=0.5 && orbit_valid &&
       fp_policy.effective && (fp_policy.action==PerspectiveAction::Ground ||
       fp_policy.action==PerspectiveAction::Committed || fp_policy.action==PerspectiveAction::Fall ||
       fp_policy.action==PerspectiveAction::Jetpack) &&
       cpu->gpr[4]==camera && cpu->gpr[20]==player) {
        const uint32_t desc=duke_model(),mats=psx_mod_read_word(player+0x3c);
        const int part=desc?duke_joint_part(desc,cpu->gpr[23]):-1;
        // D36H4: empty hands use the native locomotion skeleton. Give
        // every arm segment the same clipping admission as its hand, retaining
        // world occlusion and the original swing instead of a weapon grip.
        const bool unarmed=psx_mod_read_byte(player+0x3b8)==0;
        // D36K1: flight arms use native world poses and safe clipping too.
        // Keep flight legs and the grounded-only lowering outside this policy.
        // D14H: they also take the display projection (H=256), like the
        // legs and armed display arms, so world FOV never resizes them.
        const bool flying=fp_policy.action==PerspectiveAction::Jetpack;
        if(((!flying && ((part>=0 && part<=int(part_spine)) || part==21)) ||
            (unarmed && part>=10 && part<=15)) && mats>=0x80010000 && mats<=0x801ffd80 &&
           cpu->gpr[5]==mats+0x20*cpu->gpr[23]) {
            if(!flying && unarmed && part>=10 && part<=15 && switch_hides_empty_hands()) {
                // D36U: the empty hands of a weapon switch reach over the shoulder
                // past the eye (a glove 40-110 units away for a tick at 4x); hidden
                // at the eye like the viewmodel's off arm (switch_motion.inc).
                if(!hidden_matrix)hidden_matrix=psx_mod_alloc_guest_memory(0x20,16);
                if(!hidden_matrix)return;
                for(int i=0;i<9;++i) psx_mod_write_half(hidden_matrix+2*i,i%4==0?4096:0);
                psx_mod_write_half(hidden_matrix+0x12,0);
                for(int i=0;i<3;++i) psx_mod_write_word(hidden_matrix+0x14+4*i,psx_mod_read_word(camera+0x14+4*i));
                limb_claim(cpu,LimbOwner::HiddenArm,part);
                if(present_trace_enabled())present_trace_value("empty_hidden",part);
                cpu->gpr[5]=hidden_matrix;++switch_empty_hides;return;
            }
            limb_claim(cpu,flying?LimbOwner::FlightArm:LimbOwner::Body,part,true);
            // D08A53 round 3: while a quick kick plays, the empty hands join the
            // first-person layer, drawn after the kick leg there, so the leg
            // never covers them (in their world slots the later layer always did).
            static const int kick_behind=ttk_env_switch("DNTTK_FP_KICK_BEHIND");
            if(kick_behind && unarmed && part>=10 && part<=15 && quick_kick_live()) limb_draw.depth=LimbDepth::Viewmodel;
            if(part==int(part_spine)) first_person_torso_matrix(cpu,desc,mats);
            if(present_trace_enabled() && unarmed && part>=10 && part<=15) {   // D36U lab: native empty hands drawn
                double o[3];for(int k=0;k<3;++k)o[k]=int32_t(psx_mod_read_word(cpu->gpr[5]+0x14+4*k));
                present_trace(part==12?"empty_hand_l":part==15?"empty_hand_r":"empty_arm",o);
            }
            if(!flying && unarmed && part>=10 && part<=15) {
                // D36H6: direct unarmed loads at 60 Hz can precede both a
                // weapon draw and replay reservation. Apply the same framing
                // from the first arm, independent of earlier equipment use.
                if(!hidden_matrix)hidden_matrix=psx_mod_alloc_guest_memory(0x20,16);
                if(!hidden_matrix)return;
                // Lower both complete chains substantially in screen space.
                // Reuse reserved draw scratch, leaving gameplay matrices and
                // bone relationships intact. Camera row 1 is screen-down.
                const uint32_t native=cpu->gpr[5];
                for(unsigned i=0;i<0x20;i+=4)
                    psx_mod_write_word(hidden_matrix+i,psx_mod_read_word(native+i));
                const double lower=120+arm_shoulder_clearance(desc,mats,120);
                for(unsigned i=0;i<3;++i) {
                    const int32_t down=std::lround(lower*(int16_t)psx_mod_read_half(camera+6+2*i)/4096.0);
                    psx_mod_write_word(hidden_matrix+0x14+4*i,
                        psx_mod_read_word(native+0x14+4*i)+down);
                }
                cpu->gpr[5]=hidden_matrix;
            }
        }
    }
    if(ra!=0x80034c6c || !weapon_duke_draw || fp_blend<0.5 || !orbit_valid || !weapon_view_enabled() || !weapon_held()) return;
    // Draw loop registers: s4 the actor, s7 the joint index.
    const uint32_t real=hand_matrix(),desc=psx_mod_read_word(player+0x40);
    if(!real || cpu->gpr[4]!=camera || cpu->gpr[20]!=player) return;
    const unsigned joint=cpu->gpr[23];
    const int part=duke_joint_part(desc,joint);
    if(part>=(int)part_arm_first && part<=(int)part_arm_last && cpu->gpr[5]==psx_mod_read_word(player+0x3c)+0x20*joint) {
        // D08J7D: the off hand on the lip keeps its contact-rig matrix.
        // D08J6C: and on armed climbs (Ladder, Pole, Wall, Overhead owners).
        if(part<13 && contact_arm_action(fp_policy.action) && onehand_view().offhand)return;
        const unsigned slot=weapon_view_slot();
        // Support grips come from this weapon's native two-handed pose, with
        // its display scale applied about the unchanged right-hand anchor.
        const bool support=slot==3 || (slot>=5 && slot<=11);
        // Developer A/B diagnostics only, never a player preference.
        static const bool arms=[] {const char* t=std::getenv("DNTTK_FP_ARMS");return !(t && !std::strcmp(t,"0"));}();
        // D63A: the RPG's own draw/holster track (36) is the third-person
        // reach over the shoulder; posed about the eye-view grip it swung a
        // glove across the view on direct swaps (shotgun or Gatling to RPG),
        // also while the skeleton blends from it into the ready hold (35).
        // Its arms are out of view at rest and while firing (lab: no pixel
        // with DNTTK_FP_ARMS=0), so while the deploy owns the launcher they
        // stay hidden.
        const bool rpg_reach=slot==8 && rpg_deploy_owned();
        if(arms && !rpg_reach && (part>=13 || support) && prepare_display_matrix(real,desc) &&
           display_arm_matrix(real,desc,part)) {
            limb_claim(cpu,LimbOwner::DisplayArm,part,true);
            cpu->gpr[5]=hidden_matrix;return;
        }
        if(!hidden_matrix) hidden_matrix=psx_mod_alloc_guest_memory(0x20,16);
        if(!hidden_matrix) return;
        for(int i=0;i<9;++i) psx_mod_write_half(hidden_matrix+2*i,i%4==0?4096:0);
        psx_mod_write_half(hidden_matrix+0x12,0);
        for(int i=0;i<3;++i) psx_mod_write_word(hidden_matrix+0x14+4*i,psx_mod_read_word(camera+0x14+4*i));
        // D35G1: armed edge step-ups can enter Mantle without stowing the
        // weapon. These limbs are hidden at the eye for the viewmodel, not
        // native interaction hands. Do not let the traversal near-cull bridge
        // force them back into the draw loop at this artificial transform.
        limb_claim(cpu,LimbOwner::HiddenArm,part);
        if(present_trace_enabled())present_trace_value(part<13?"arm_hide_l":"arm_hide_r",part+100*slot);   // D36U lab
        cpu->gpr[5]=hidden_matrix;++arm_hides;return;
    }
    if(cpu->gpr[5]!=real || joint!=psx_mod_read_byte(desc+hand_record_byte)) return;
    if(!prepare_display_matrix(real,desc,true))return;
    const bool bridge=limb_draw.bridge_joint_depth;
    limb_claim(cpu,LimbOwner::DisplayHand,0x0f);
    limb_draw.bridge_joint_depth=bridge; // preserve armed traversal hand admission
    cpu->gpr[5]=weapon_matrix;weapon_live=true;++weapon_hands;
}
// Attached draws for the hand joint: weapon mesh, muzzle flash, held item.
static void first_person_weapon_attached(CPUState* cpu,uint32_t address,uint32_t ra) {
    // D36U lab: every weapon mesh draw of Duke's: 1 eye-view placed, 0 not (bit 2: gpr4 is the hand matrix).
    if(present_trace_enabled() && address==0x80033e40 && cpu->gpr[20]==player)
        present_trace_value("wdraw",(weapon_live && weapon_duke_draw ? 1 : 0)+(cpu->gpr[4]==hand_matrix() ? 2 : 0)+(ra==0x8003531c ? 4 : 0));
    if(!weapon_live || !weapon_duke_draw || cpu->gpr[20]!=player || cpu->gpr[4]!=hand_matrix()) return;
    if(address==0x80033e40 && ra==0x8003531c) {
        // Native actor lighting has run and close-camera weapon fade is already
        // corrected. Sample before muzzle flashes/other joints change context.
        biomask_light=psx_mod_read_word(render_context+0x54)&0xffffff;
        const double scale=slot_scale(weapon_view_slot());
        // D63: WEAPON SWITCH modern draws the eye-view weapon at full size;
        // the original's switch size (player+0x856) stays for third person.
        if(switch_full_size()) cpu->gpr[7]=4096;
        if(scale!=1) cpu->gpr[7]=(uint32_t)(int32_t)std::lround((int16_t)cpu->gpr[7]*scale);
        ++weapon_draws;
        rpg_deploy_draw(cpu);   // D63A: the RPG's posed deploy instead of its fold flipbook
        static const bool axis_trace=std::getenv("DNTTK_FP_AXIS_TRACE")!=nullptr;
        if(axis_trace) std::fprintf(stderr,"[TTK fp mesh] slot %u mesh %08x scale %d\n",weapon_view_slot(),cpu->gpr[5],(int16_t)cpu->gpr[7]);
    }
    else if(address==0x800341e4 && ra==0x80035348) {
        // Record this weapon's firing pose (live animation, not the displayed one).
        const unsigned slot=weapon_view_slot();
        if(slot<32 && live_valid && (!fire_poses[slot].seeded || std::getenv("DNTTK_FP_WEAPON_TRACE"))) {
            FirePose& p=fire_poses[slot];
            if(!p.seeded) {
                std::memcpy(p.q,live_q,sizeof p.q);std::memcpy(p.rel,live_rel,sizeof p.rel);
                std::memcpy(p.torso_q,live_torso_q,sizeof p.torso_q);std::memcpy(p.torso,live_torso,sizeof p.torso);p.known=true;
            }
            ++poses_recorded;
            // DNTTK_FP_WEAPON_TRACE=1 (developer): log it for the seed survey.
            static const bool trace=std::getenv("DNTTK_FP_WEAPON_TRACE")!=nullptr;
            if(trace) std::fprintf(stderr,"ttk-fp-fire-pose slot=%u {true,{%.4f,%.4f,%.4f,%.4f},{%.1f,%.1f,%.1f},{%.4f,%.4f,%.4f,%.4f},{%.1f,%.1f,%.1f},true} anim=%u\n",
                slot,live_q[0],live_q[1],live_q[2],live_q[3],live_rel[0],live_rel[1],live_rel[2],
                live_torso_q[0],live_torso_q[1],live_torso_q[2],live_torso_q[3],live_torso[0],live_torso[1],live_torso[2],psx_mod_read_half(player+0x60));
        }
        ++weapon_flashes;kick=1;
        // D49G: the flash at the scaled mesh's tip (its a3, the muzzle vector).
        const double ms=drawn_muzzle_scale();
        const uint32_t src=cpu->gpr[7];
        if(ms!=1 && src>=0x80000000u && src<0x801ffffau && !(src&1)) {
            if(drawn_muzzle_vector) {
                for(int i=0;i<3;++i) {
                    const long v=std::lround((int16_t)psx_mod_read_half(src+2*i)*ms);
                    psx_mod_write_half(drawn_muzzle_vector+2*i,(uint16_t)(int16_t)std::clamp(v,-32768L,32767L));
                }
                cpu->gpr[7]=drawn_muzzle_vector;++muzzle_scaled_flashes;
            }
        }
    }
    else if(address==0x80033f5c && ra==0x80035250) ++weapon_items;
    else return;
    cpu->gpr[4]=weapon_matrix;
}

// D35E: the native joint loop skips an entire arm when its origin is
// nearer than GTE H, before the polygon near clipper can see it. The ownership
// contract admits native traversal/interaction arms, D36H display arms and
// D36J body/kick geometry. Eligibility stays with each semantic owner.
// s0 is only the loop's saved joint depth; real transforms and projection remain
// unchanged. Native limbs keep world occlusion; display limbs use viewmodel depth.
static void first_person_ladder_near(CPUState* cpu,uint32_t ra) {
    if(ra!=0x80034c8c || !weapon_duke_draw ||
       !limb_draw.bridge_joint_depth || !fp_policy.effective ||
       !orbit_valid || fp_blend<0.5 || cpu->gpr[20]!=player)return;
    // The actor loop saves a0 (camera) at sp+0x98. s3 is its render context,
    // not the camera pointer (0x8003490c / 0x80034abc).
    const uint32_t sp=cpu->gpr[29];
    if(sp<0x80010000 || sp>0x801fff60 || (sp&3) || psx_mod_read_word(sp+0x98)!=camera)return;
    const int h=cpu->gte_ctrl[26]&0xffff;
    if((int32_t)cpu->gpr[16]<h)cpu->gpr[16]=h;
}

// D46: camera+0xa0 is the depth of the camera's target (Duke), written by the
// actor draw as max(depth, GTE H) (0x80034d04..0x80034d40) and read by the
// portal walk's rectangle test (0x80062258, a5 = camera+0xa0): a portal with
// a corner nearer than that depth takes its parent room's whole rectangle,
// so rooms around Duke never pop. The actor draw returns before that store
// when the target is nearer than H (0x80034c8c), which the original camera
// never allows. Any Modernized camera that does (the eye view, any blend
// toward it) kept the last third-person depth, about 5400 units: every
// portal within that range of the eye then passed its parent's full screen
// on, rooms behind walls were listed, and outdoor rooms behind the apartment
// bathroom wall were drawn over the mirror's reflection. Here the original's
// own formula is completed for that case: max(depth, H) = H. Only the main
// camera's own target; reflections use the stacked mirror camera. Vanilla
// never reaches it. DNTTK_TARGET_DEPTH=0 (developer) keeps the stale value.
static PSX_RL uint64_t target_depth_writes=0;
PSX_RL_COPY(target_depth_writes)
static void camera_target_near(CPUState* cpu,uint32_t ra) {
    if(ra!=0x80034c8c || render_override || !input_modernized())return;
    static const bool off=[]{const char* t=std::getenv("DNTTK_TARGET_DEPTH");return t && !std::strcmp(t,"0");}();
    if(off)return;
    const uint32_t sp=cpu->gpr[29];
    if(sp<0x80010000 || sp>0x801fff60 || (sp&3) || psx_mod_read_word(sp+0x98)!=camera)return;
    if(cpu->gpr[20]!=psx_mod_read_word(camera+0xa4) || !identity())return;
    const int32_t h=cpu->gte_ctrl[26]&0xffff;
    if((int32_t)cpu->gpr[16]>=h || (int32_t)psx_mod_read_word(camera+0xa0)==h)return;
    psx_mod_write_word(camera+0xa0,(uint32_t)h);++target_depth_writes;
}
