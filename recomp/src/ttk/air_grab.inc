// D08AH5 and D08AH10: catching ladders and ledges, and with GRAB automatic
// chains, poles and climbing walls (pole_grab.inc), in the air (Modernized with
// JUMP manual only; unset or any other value is the original).
//  * DNTTK_GRAB_REACH=long: the standing jump 97 gets the D08X reach help too,
//    a ladder is caught from 500 off its panel and a ledge from 430 off its
//    face, square on within 45 degrees and with a clear way there, and Duke is
//    drawn to the place over a few updates instead of set there.
//  * DNTTK_GRAB=auto (and climb, which adds the ground, auto_climb.inc): in the air, a direction held at a ladder or ledge in
//    reach, within 45 degrees of square, counts as E held, for grabbing only.
//    Never on the ground, never without a direction or moving away, not with
//    fire, aim or crouch held, and not right after leaving a hang or ladder.
//    D08AH11: a ladder that hangs over him is also caught by the jump straight up under it, no direction held.
// The host only finds the target (high_ledge.inc). The catch itself, its type,
// its place and its refusals stay the original acquisition's (0x80055208), run
// in isolation from a point it would accept, as the D08X retries are.
static bool grab_reach_long() {return stand_setting("DNTTK_GRAB_REACH","long");}
static constexpr double grab_ladder_reach=500,grab_ledge_reach=430,grab_native_reach=400,grab_crate_reach=330,grab_seek=1300;
static constexpr double grab_low_rise=448;
static bool source_ground_on();                                     // source_move.inc
static constexpr unsigned grab_leave_updates=12,grab_pull_updates=6;
static PSX_RL bool grab_wanted;
PSX_RL_COPY(grab_wanted)
static PSX_RL unsigned grab_stow_ends; PSX_RL_COPY(grab_stow_ends)
static PSX_RL unsigned grab_unpulls; PSX_RL_COPY(grab_unpulls)
static PSX_RL uint64_t grab_pull_loads;
PSX_RL_COPY(grab_pull_loads)
static PSX_RL uint64_t grab_wanted_epoch,grab_wanted_sequence;
PSX_RL_COPY(grab_wanted_epoch) PSX_RL_COPY(grab_wanted_sequence)
static PSX_RL unsigned grab_left,grab_last_mode,grab_autos,grab_catches,grab_ladders,grab_ledges,grab_pulls,grab_blocked_ways,grab_refusals;
PSX_RL_COPY(grab_left) PSX_RL_COPY(grab_last_mode) PSX_RL_COPY(grab_autos) PSX_RL_COPY(grab_catches)
PSX_RL_COPY(grab_ladders) PSX_RL_COPY(grab_ledges) PSX_RL_COPY(grab_pulls) PSX_RL_COPY(grab_blocked_ways)
PSX_RL_COPY(grab_refusals)
static PSX_RL_OBJ struct {bool active;double from[3];int32_t given[3];bool height;unsigned ticks;bool pole;} grab_pull;
PSX_RL_COPY(grab_pull)
static PSX_RL_OBJ struct {bool valid;int32_t at[3],step[3];} grab_flight;
PSX_RL_COPY(grab_flight)
// A target that refused twice in a flight is asked every third update only.
static PSX_RL_OBJ struct {uint32_t key;unsigned refused,wait;} grab_retry;
PSX_RL_COPY(grab_retry)
static PSX_RL double grab_ms_max,grab_ms_try,grab_ms_sum; PSX_RL_COPY(grab_ms_max) PSX_RL_COPY(grab_ms_try) PSX_RL_COPY(grab_ms_sum)
static PSX_RL unsigned grab_ms_over; PSX_RL_COPY(grab_ms_over)
static PSX_RL unsigned grab_ms_n,grab_tries,grab_looks;
PSX_RL_COPY(grab_ms_n) PSX_RL_COPY(grab_tries) PSX_RL_COPY(grab_looks)
static bool grab_may_try(uint32_t key) {
    if(grab_retry.key!=key)grab_retry={key,0,0};
    if(grab_retry.wait) {--grab_retry.wait;return false;}
    return true;
}
static void grab_refused() {if(++grab_retry.refused>=2)grab_retry.wait=2;}
// D08AH11: his feet when he last stood, and a ladder whose bottom is well over them: nothing to walk up to. Pushed at it
// from close by he would pass under it before his hands are up there, so he waits in front of it (stand_under).
static PSX_RL_OBJ struct {bool valid;double feet;} grab_ground;
PSX_RL_COPY(grab_ground)
static PSX_RL unsigned grab_waits; PSX_RL_COPY(grab_waits)
static constexpr double grab_hanging=640,grab_under=300;
static bool grab_overhead(const GrabFace& t) {return grab_ground.valid && grab_ground.feet-t.bottom>=grab_hanging;}
static bool ladder_settling();   // the ladder entry's own ease (ladder_grab.inc)
static bool climb_wall_easing();   // the wall idle's (climb_catch.inc)
static void stand_wall_note(Vec2 heading) {
    jump_wall_vx=heading.x;jump_wall_vz=heading.z;jump_wall_age=0;
}
// The flight itself: Duke in the air under the normal rules, not a jetpack.
static bool grab_flying() {
    const unsigned a=psx_mod_read_half(player+0x60);
    return psx_mod_read_byte(player+0x22c)==9 && psx_mod_read_byte(player+0x22d)==9 &&
        (a==97 || a==98 || a==103 || a==104 || a==108 || a==109) && player_identity_ready() &&
        !(psx_mod_read_word(player)&0x20002) && !(psx_mod_read_word(player+0x224)&0x20000241u);
}
// D08AK9: a weapon is away but a two-handed one leaves its arms' blend (0-2) playing
// for 0.05 to 0.15 s more, and every catch and climb of the original waits for it.
// His hands are empty: a catch is tried through it, the arms on the reach's own clip.
// One timing for poles, ladders and ledges, whatever he carried. Not with another
// weapon on its way into his hands.
static bool grab_stow_tail() {
    return psx_mod_read_byte(player+0x3b8)==0 && psx_mod_read_byte(player+0x3ba)==psx_mod_read_byte(player+0x3b9) && psx_mod_read_half(player+0x74)<=2;
}
static bool grab_hands_free() {
    const unsigned upper=psx_mod_read_half(player+0x74);
    return grab_stow_tail() || (psx_mod_read_byte(player+0x3b8)==0 && upper<280 && !(psx_mod_read_word(0x800c2824+4*upper)&8));
}
// For a climb begun on his feet or over a lip: the blend ends here as it ends by
// itself, the arms on the legs' clip.
static void grab_end_stow() {
    if(!grab_stow_tail())return;
    for(unsigned i=0;i<0x14;i+=4)psx_mod_write_word(player+0x74+i,psx_mod_read_word(player+0x60+i));
    ++grab_stow_ends;
}
// E by itself: for pc_input's reach, stow and Cross.
bool air_grab_wanted() {
    const auto& f=input_snapshot(Context::Gameplay);
    return grab_wanted && f.epoch==grab_wanted_epoch && within_frame(f.sequence,grab_wanted_sequence) && f.active;
}
// D08AH13: any jump or fall of his own, the standing jump 97 too: pc_input's
// airborne_input_ready knows only the flights with a lease.
bool air_grab_flying() {return grab_flying();}
bool air_grab_hands_ready() {return air_grab_wanted() && grab_flying() && grab_hands_free();}
// One isolated acquisition from (x, y, z) facing toward; a catch stands.
static bool grab_acquire(CPUState* cpu,const GrabFace& face,double shift,double side,double lift,bool ladder) {
    static uint32_t saved[0x8a4/4];
    ++grab_tries;
    for(unsigned i=0;i<0x8a4/4;++i)saved[i]=psx_mod_read_word(player+4*i);
    auto restore=[&]{for(unsigned i=0;i<0x8a4/4;++i)if(psx_mod_read_word(player+4*i)!=saved[i])psx_mod_write_word(player+4*i,saved[i]);};
    const int32_t x=(int32_t)saved[1],y=(int32_t)saved[2],z=(int32_t)saved[3];
    const int dx=(int)std::lround(face.toward.x*shift+face.toward.z*side),dz=(int)std::lround(face.toward.z*shift-face.toward.x*side);
    const int heading=int(std::lround(std::atan2(face.toward.x,face.toward.z)*4096/tau))&4095;
    if(dx || dz) {
        // Turned first: side on, his hull is wider than it will be there.
        psx_mod_write_half(player+0x1c,uint16_t(heading));psx_mod_write_half(player+0x24,uint16_t(heading));
        psx_mod_write_half(player+0xfc,(uint16_t)(int16_t)dx);psx_mod_write_half(player+0xfe,0);psx_mod_write_half(player+0x100,(uint16_t)(int16_t)dz);
        int32_t result=0;
        const bool swept=original_call(cpu,0x8007a98c,0,&result);
        restore();
        if(!swept || result!=0) {++grab_blocked_ways;return false;}
    }
    const int32_t raised=y+(int32_t)std::lround(lift);
    psx_mod_write_word(player+4,uint32_t(x+dx));psx_mod_write_word(player+8,uint32_t(raised));psx_mod_write_word(player+12,uint32_t(z+dz));
    psx_mod_write_half(player+0x1c,uint16_t(heading));psx_mod_write_half(player+0x24,uint16_t(heading));
    // The reach's own probe (400 ahead, 200 up), whatever jump this is.
    if(grab_stow_tail())psx_mod_write_half(player+0x74,109);
    psx_mod_write_half(player+0x60,109);
    const uint32_t held=psx_mod_read_word(0x800d1b50+4*psx_mod_read_byte(player+0x233));
    if(held<0x80010000u || held>=0x80200000u || (held&3)) {restore();return false;}
    const uint32_t buttons=psx_mod_read_word(held);
    psx_mod_write_word(held,buttons|1u);
    int32_t caught=0;
    const bool called=original_call(cpu,0x80055208,0,&caught);
    psx_mod_write_word(held,buttons);
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    if(!called || !(caught&0xffff) || mode!=(ladder?3u:6u)) {restore();++grab_refusals;return false;}
    psx_mod_write_half(player+0x1c,psx_mod_read_half(player+0x24));
    // His real height; the hang settles from it, a ladder keeps the original's
    // own correction (D22H4).
    const int32_t placed=(int32_t)psx_mod_read_word(player+8)-raised;
    psx_mod_write_word(player+8,uint32_t(y+(ladder?placed:0)));
    ++grab_catches;if(ladder)++grab_ladders;else ++grab_ledges;
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
        std::fprintf(stderr,"ttk-air-grab %s dist=%.0f shift=%.0f lift=%.0f auto=%d\n",ladder?"ladder":"ledge",face.dist,shift,lift,grab_wanted);
    return true;
}
// Duke drawn from where he flew to where the catch holds him. Runs at
// 0x800411b8 (after the animation runner, before the model build): the catch
// clips 147/148 step him up to about 130 back in their first updates, so the
// place is only complete there, and no frame shows it. Duke eases from where he
// flew into the clip's own path, which takes over as the ease ends.
// The offset is in his real position meanwhile. It comes out whole when he
// leaves the catch early, goes into a savestate's sidecar beside the slot, and
// comes out again when that state is loaded.
static bool mantle_flow_set() {const char* v=ttk_live_env("DNTTK_MANTLE");return v && (!std::strcmp(v,"flow") || !std::strcmp(v,"quick") || !std::strcmp(v,"calm"));}
static void grab_pull_end() {
    for(int k=0;k<3;++k)if(grab_pull.given[k])psx_mod_write_word(player+4+4*k,psx_mod_read_word(player+4+4*k)-uint32_t(grab_pull.given[k]));
    grab_pull={};
}
bool grab_pull_offset(int32_t* out) {
    if(!grab_pull.active || grab_pull_loads!=psx_mod_savestate_loads())return false;
    for(int k=0;k<3;++k)out[k]=grab_pull.given[k];
    return out[0] || out[1] || out[2];
}
static void grab_loaded() {
    grab_ground={};stand_under={};grab_pull={};grab_flight={};grab_retry={};grab_column_kept=0;push_turned=false;grab_wanted=false;grab_left=0;grab_left_object=0;grab_wall_left=false;
    int32_t off[3];
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    if((mode==3 || mode==6 || mode==8) && savestate_catch_offset(off)) {
        for(int k=0;k<3;++k)grab_pull.given[k]=off[k];
        grab_pull_end();++grab_unpulls;
    }
}
// What the ease has put into his height: the climb hand-overs read the catch without it.
static int32_t grab_pull_height() {return grab_pull.active?grab_pull.given[1]:0;}
static void grab_pull_update(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634)return;
    motion_loaded();
    const unsigned mode=psx_mod_read_byte(player+0x22c),a=psx_mod_read_half(player+0x60);
    auto& p=grab_pull;
    // On a pole or chain the original sets him 225 from its axis every update, so the
    // ease goes on into the climb and nothing is left to take back at its end.
    const bool held=((mode==3 || mode==6) && (a==147 || a==148 || a==149)) || (p.active && p.pole && mode==3 && a>=192 && a<=195);
    auto at=[](int k) {return (int32_t)psx_mod_read_word(player+4+4*k);};
    if(!p.active && held && grab_flight.valid && grab_reach_long() && player_identity_ready() &&
       (mode==6 || plain_ladder(object_type_flags(psx_mod_read_word(player+0x17c))) || climb_wall_object(object_type_flags(psx_mod_read_word(player+0x17c))) || grab_column_object)) {
        // One more step of the flight, then into the hang.
        double d=0;
        for(int k=0;k<3;++k) {p.from[k]=grab_flight.at[k]+std::clamp<int32_t>(grab_flight.step[k],-90,90);p.given[k]=0;d=std::max(d,std::abs(p.from[k]-at(k)));}
        p.height=true;p.ticks=0;            // D22H11: a ladder's too, up to 480 at once with GRAB REACH: LONG
        p.pole=mode==3 && pole_object(object_type_flags(psx_mod_read_word(player+0x17c)));
        if(d<900) {p.active=true;grab_pull_loads=psx_mod_savestate_loads();++grab_pulls;}
    }
    if(mode==9)for(int k=0;k<3;++k) {
        const int32_t now=at(k);
        grab_flight.step[k]=grab_flight.valid?now-grab_flight.at[k]:0;grab_flight.at[k]=now;
    }
    grab_flight.valid=mode==9;
    if(!p.active)return;
    // The ladder entry eases on from where he is by now.
    if(ladder_settling() || (p.pole && !held) || climb_wall_easing()) {
        if(p.given[1])psx_mod_write_word(player+8,psx_mod_read_word(player+8)-uint32_t(p.given[1]));
        p={};return;
    }
    // A climb straight out of the catch: the flow mantle (D08AH9) starts from
    // the last place drawn by itself; under the original climb the ease goes on.
    if(!held && (mode!=8 || mantle_flow_set())) {grab_pull_end();return;}
    const double u=std::min(1.0,double(p.ticks++)/grab_pull_updates),left=1-u*u*(3-2*u);
    for(int k=0;k<3;++k) {
        if(k==1 && !p.height)continue;
        if(p.pole && k!=1)p.given[k]=0;
        const int32_t want=held?(int32_t)std::lround((p.from[k]-(at(k)-p.given[k]))*left):p.given[k]*2/3;
        if(want!=p.given[k])psx_mod_write_word(player+4+4*k,uint32_t(at(k)+want-p.given[k]));
        p.given[k]=want;
    }
    if(u>=1 && !p.pole)grab_pull_end();
    if(u>=1)p={};
}
// Once per player update, before the D08X helpers read whether E asks.
static void air_grab_look(CPUState* cpu) {
    const auto& f=input_snapshot(Context::Gameplay);
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    if(mode==9 && (grab_last_mode==3 || grab_last_mode==6 || grab_last_mode==7))grab_left=grab_leave_updates;
    else if(mode!=9)grab_left=0;
    else if(grab_left)--grab_left;
    grab_column_left(mode,grab_last_mode);
    grab_last_mode=mode;
    grab_wanted=false;grab_column_object=0;
    const bool by_itself=grab_auto(),far=grab_reach_long();
    if((!by_itself && !far) || !f.active || !grab_flying() || f.held[original_aim] || input_ledge_dropping())return;
    const bool pushed=f.move_x || f.move_y;
    if(!pushed)grab_wall_left=false;
    const bool push=by_itself && pushed && !f.held[fire] && !f.held[crouch],may=push && !grab_left;
    const bool asked=input_airborne_reach_held(),leap=push && !may && !asked;   // from one chain to the next: no wait
    const bool still=by_itself && !pushed && !asked && !grab_left && !f.held[fire] && !f.held[crouch] && grab_ground.valid &&
        psx_mod_read_half(player+0x60)==97;
    if(!may && !asked && !leap && !still)return;
    Vec2 dir;
    if(may || leap) {
        const Vec2 wish=flight_wish(f);const double n=std::hypot(wish.x,wish.z);
        if(n<0.3)return;
        dir={wish.x/n,wish.z/n};
        // Moving away from where he pushes (a turn in the air): not yet.
        const double mx=(int32_t)psx_mod_read_word(player+0x1f4),mz=(int32_t)psx_mod_read_word(player+0x1fc);
        if(mx*dir.x+mz*dir.z<-400 && !asked)return;
    }
    else if(still)dir={std::sin(view_yaw()),std::cos(view_yaw())};
    else {
        const double heading=(psx_mod_read_half(player+0x24)&4095)*tau/4096;
        dir={std::sin(heading),std::cos(heading)};
    }
    ++grab_looks;
    GrabScan s;if(!s.open(grab_seek))return;
    // Falling, a top just over the feet already stops him: the hands get ready.
    const bool falling=(int32_t)psx_mod_read_word(player+0x1f8)>0;
    if(falling)s.step=16;
    // D08AK8: nothing a jump simply lands on is caught by itself.
    if(!asked || input_grab_stow())s.low=grab_low_rise;
    GrabFace face,ladder;
    bool rungs=!leap && grab_ladder(s,dir,grab_seek,ladder);
    if(still && (!rungs || !grab_overhead(ladder) || ladder.dist>(far?grab_ladder_reach:grab_native_reach)))return;
    const bool wall=!leap && !still && grab_face(s,dir,grab_seek,false,face);
    // The nearer of a ladder and a chain, pole or climbing wall.
    GrabColumn column;bool pole=false;
    if(may || leap) {
        const bool seen=grab_column(s,dir,grab_seek,column,grab_retry.refused&1,!asked || input_grab_stow());
        if(!seen || !column.wall)grab_wall_left=false;
        // What he has just let go of, before anything else he could want.
        const double behind=grab_wall_left?column.face.dist:column.left;
        const double first=std::min({seen && !grab_wall_left?column.face.dist:1e9,rungs?ladder.dist+64:1e9,wall?face.dist+64:1e9});
        if(!asked && behind<first)return;
        if(seen && !(column.wall && (leap || grab_wall_left)) && (!rungs || column.face.dist<ladder.dist)) {ladder=column.face;rungs=pole=true;}
    }
    // Where this flight takes him: a target it passes under, falls short of or
    // clears on its own is no reason to put the weapon away.
    const double g=stand_gravity(),vx=(int32_t)psx_mod_read_word(player+0x1f4),vz=(int32_t)psx_mod_read_word(player+0x1fc);
    const bool pushed_jump=stand_push_owned(),arc=stand.active && stand.quick;
    auto reach=[&](const GrabFace& t,double up,double near,double low,double high,bool solid) {
        const double v=std::max(0.0,(vx*t.toward.x+vz*t.toward.z)*stand_ticks/1024);
        GrabArc a{(double)(int32_t)psx_mod_read_word(player+0x1f8),arc?stand_arc().rise_gravity():g,arc?stand_arc().fall_gravity():g,
            pushed_jump?v:std::max(v,800.0),stand_push_pace*stand_ticks/1024,pushed_jump?stand_push_t90:0};
        return grab_in_reach(a,t.dist,up,near,low,high,solid);
    };
    const double under=s.feet-ladder.bottom,up=wall?s.feet-face.top:0;
    const bool rungs_near=rungs && s.feet-ladder.top>=500 &&
        reach(ladder,under,far?grab_ladder_reach:grab_native_reach,500-(ladder.bottom-ladder.top),reach_hands,false);
    const bool wall_near=wall && up>=(falling && !face.crate?16:256) &&
        (face.crate?reach(face,up,grab_crate_reach,256,reach_mantle_top,true):
                    reach(face,up,far?grab_ledge_reach:grab_native_reach,reach_hands-736,reach_hands,true));
    // D08AK3: with SOURCE ground a jump that takes his feet over a top by itself does
    // not stop to catch it.
    const double vy=(int32_t)psx_mod_read_word(player+0x1f8);
    const bool cleared=wall && !falling && up+64<=vy*vy/(2*g*1024) && source_ground_on();
    // Pushed at a ledge, the slow standing jump rises past the hands' band
    // before the weapon is away: asked for on the way there, and over the top
    // at once when he meets it (ledge_reach_retry's lowered tries).
    bool over=false;
    if(far && may && !falling && psx_mod_read_half(player+0x60)==97) {
        GrabFace lip=face;bool found=wall;
        if(!found) {s.step=96;found=grab_face(s,dir,grab_seek,false,lip);}
        const double high=s.feet-lip.top;
        over=found && !lip.crate && high>=96 && high<=reach_hands && lip.dist<=grab_ledge_reach+0.2*stand_push_pace*stand_ticks/1024;
    }
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
        std::fprintf(stderr,"ttk-air-look may=%d asked=%d dir=%.2f,%.2f ladder=%d %.0f near=%d wall=%d %.0f up=%.0f near=%d v=%.0f,%.0f\n",may,asked,dir.x,dir.z,rungs,ladder.dist,rungs_near,
            wall,face.dist,up,wall_near,(double)(int32_t)psx_mod_read_word(player+0x1f4),(double)(int32_t)psx_mod_read_word(player+0x1fc));
    // Both ways there: by itself, or with E held and a direction.
    if(rungs_near && !pole && pushed && (may || asked) && under>reach_hands-160 && grab_overhead(ladder) &&
       (psx_mod_read_half(player+0x60)==97 || psx_mod_read_half(player+0x60)==98)) {
        stand_under.on=true;stand_under.toward=ladder.toward;stand_under.room=std::max(0.0,ladder.dist-grab_under);++grab_waits;
        const double into=vx*ladder.toward.x+vz*ladder.toward.z;
        if((!pushed_jump || psx_mod_read_half(player+0x60)==98) && into>0 && ladder.dist<=grab_under+40) {
            psx_mod_write_word(player+0x1f4,(uint32_t)(int32_t)std::lround(vx-into*ladder.toward.x));
            psx_mod_write_word(player+0x1fc,(uint32_t)(int32_t)std::lround(vz-into*ladder.toward.z));
        }
    }
    if((may || leap || still) && (rungs_near || (!cleared && (wall_near || over)))) {
        if(rungs_near && pole)grab_column_object=grab_column_kept=ladder.object;
        grab_wanted=true;grab_wanted_epoch=f.epoch;grab_wanted_sequence=f.sequence;++grab_autos;
        // The fall 108 has no reach of its own in time: arm it as D08X does.
        const uint32_t flags=psx_mod_read_word(player+0x224);
        if(psx_mod_read_half(player+0x60)==108 && !(flags&reach_armed))psx_mod_write_word(player+0x224,flags|reach_armed);
    }
    if(!(grab_wanted || asked) || !grab_hands_free())return;
    const double y=(int32_t)psx_mod_read_word(player+8);
    if(rungs_near && ladder.dist<=(far?grab_ladder_reach:grab_native_reach) && under<=reach_hands && grab_may_try(ladder.object)) {
        // The probe inside the panel's height: raised to its foot if need be.
        const double lift=std::min(0.0,ladder.bottom-100-(y-200));
        if(pole) {
            if(lift>=-480 && grab_acquire(cpu,ladder,std::max(0.0,ladder.dist-385),column.side,lift,true))return;
            grab_refused();
        }
        int16_t b[8];LadderPanel pa;
        if(!pole && lift>=-480 && ladder_box(ladder.object,b) && ladder_panel(ladder.object,b,pa)) {
            // Beside the panel's edge: in front of its width.
            const double lateral=(s.px-pa.cx)*ladder.toward.z-(s.pz-pa.cz)*ladder.toward.x;
            const double inside=std::max(0.0,pa.half-60),over=std::clamp(lateral,-inside,inside)-lateral;
            if(grab_acquire(cpu,ladder,std::max(0.0,ladder.dist-385),over,lift,true))return;
            grab_refused();
        }
    }
    if(wall_near && !(cleared && !asked) && !face.crate && face.dist<=(far?grab_ledge_reach:grab_native_reach)) {
        const double lift=std::min(0.0,face.top-(y-200));
        if(lift>=-480 && up>=reach_hands-480-256 && grab_may_try(uint32_t((int32_t)face.top)|1u) &&
           !grab_acquire(cpu,face,std::max(0.0,face.dist-385),0,lift,false))grab_refused();
    }
}
static void air_grab_update(CPUState* cpu) {
    const unsigned now=psx_mod_read_byte(player+0x22c);
    if(now!=9)grab_retry={};
    if(now==0)grab_ground={true,(double)(int32_t)psx_mod_read_word(player+8)+stand_offset};
    else if(now!=9)grab_ground.valid=false;       // off a ladder, a hang or out of water: not from the floor
    stand_under.on=false;
    const unsigned looks=grab_looks,tries=grab_tries;
    const auto t0=std::chrono::steady_clock::now();
    air_grab_look(cpu);
    if(looks==grab_looks)return;
    const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    double& most=tries==grab_tries?grab_ms_max:grab_ms_try;most=std::max(most,ms);if(ms>1)++grab_ms_over;
    grab_ms_sum+=ms;++grab_ms_n;
}
static const char* auto_climb_debug_json();   // auto_climb.inc
static const char* air_grab_debug_json() {
    static char buffer[880];
    std::snprintf(buffer,sizeof buffer,"{\"auto\":%s,\"long\":%s,\"wanted\":%s,\"autos\":%u,\"catches\":%u,\"ladders\":%u,\"ledges\":%u,\"pulls\":%u,\"blocked\":%u,\"refused\":%u,\"tries\":%u,\"unpulls\":%u,\"looks\":%u,\"waits\":%u,\"stow_ends\":%u,\"ms_look\":%.3f,\"ms_try\":%.3f,\"over_ms\":%u,\"ms_avg\":%.3f,\"climb\":%s}",
        grab_auto()?"true":"false",grab_reach_long()?"true":"false",grab_wanted?"true":"false",grab_autos,grab_catches,grab_ladders,grab_ledges,grab_pulls,grab_blocked_ways,grab_refusals,grab_tries,grab_unpulls,grab_looks,grab_waits,grab_stow_ends,grab_ms_max,grab_ms_try,grab_ms_over,grab_ms_n?grab_ms_sum/grab_ms_n:0.0,auto_climb_debug_json());
    return buffer;
}
