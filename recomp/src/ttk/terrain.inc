// Small-drop, run-off and obstructed-takeoff handoff. Original queries, gravity and swept
// motion remain authoritative; this adapter never commits a player position.
static bool terrain_probe(CPUState* cpu,uint32_t function,Vec2 direction,int32_t& result,int32_t& floor) {
    if(guest_busy || cpu->gpr[29]<0x801f4000 || cpu->gpr[29]>0x801ffff0 ||
       g_precise_mode || g_ls_mode || g_psx_call_bail)return false;
    uint8_t saved[0x60];
    for(unsigned i=0;i<sizeof saved;++i)saved[i]=psx_mod_read_byte(player+0x174+i);
    auto heading=psx_mod_read_half(player+0x1c),offset=psx_mod_read_half(player+0x2b4);
    psx_mod_write_half(player+0x1c,int(std::lround(std::atan2(direction.x,direction.z)*4096/tau))&4095);
    psx_mod_write_half(player+0x2b4,0);
    // The standing probe measures both floor and head clearance from its cached
    // foot height. Use the original animated foot (+10), not the model origin
    // (+8), which can sit roughly 512 units above it. Restore the cache afterwards.
    if(function==0x800797f4)psx_mod_write_word(player+0x1c8,psx_mod_read_word(player+0x10));
    bool ok=original_call(cpu,function,4,&result);
    floor=(int32_t)psx_mod_read_word(player+0x1c4);
    psx_mod_write_half(player+0x1c,heading);psx_mod_write_half(player+0x2b4,offset);
    for(unsigned i=0;i<sizeof saved;++i)psx_mod_write_byte(player+0x174+i,saved[i]);
    return ok;
}
static bool terrain_step_probe(CPUState* cpu) {
    const auto& f=input_snapshot(Context::Gameplay);
    if(f.held[crouch] || f.held[interact] || (psx_mod_read_word(player+0x224)&0x202002c1) ||
       (psx_mod_read_word(player+0x20c) && !grounded_water_modern()))return false;
    int32_t result=0,floor=0;
    return terrain_probe(cpu,0x8007926c,movement(view_yaw(),f.move_x,f.move_y),result,floor) &&
        result==6 && floor>256;
}
// D08Z13: the walking jump 98 launches at about -5445 where the standing
// jump 97 launches at -9268 (measured at the first airborne update). With its
// tucked feet the walking arc lifts the feet about 560 over the floor: tops up
// to 448 (3.5 of the level's 128 steps) leave room to move on over them.
static constexpr int32_t walk_jump_reach=448, walk_jump_vy_gap=9268-5445;
static PSX_RL unsigned walk_arc_takeoffs, walk_speed_releases, high_speed_releases;
PSX_RL_COPY(walk_arc_takeoffs) PSX_RL_COPY(walk_speed_releases) PSX_RL_COPY(high_speed_releases)
static PSX_RL uint64_t walk_hold_epoch;
PSX_RL_COPY(walk_hold_epoch)
static PSX_RL double walk_hold_speed;
PSX_RL_COPY(walk_hold_speed)
static void source_departure(Vec2& direction,double& speed,bool& slow);   // source_move.inc
static void terrain_update(CPUState* cpu) {
    const auto& f=input_snapshot(Context::Gameplay);
    const unsigned animation=psx_mod_read_half(player+0x60);
    static unsigned last_animation;
    const unsigned previous=last_animation;last_animation=animation;
    if(!f.active || !player_identity_ready() || (psx_mod_read_word(player)&0x20002) ||
       (psx_mod_read_word(player+0x224)&0x202002c1) || f.held[original_aim] || f.held[crouch]) {
        short_fall=delayed_takeoff=fall_velocity_pending=small_landing=walk_hold=false;landing_until=0;return;
    }
    if(terrain_epoch!=f.epoch) {short_fall=delayed_takeoff=fall_velocity_pending=small_landing=walk_hold=false;terrain_epoch=f.epoch;}
    small_landing=short_fall && animation>=72 && animation<=79;
    if(small_landing) {landing_until=f.sequence+12;landing_epoch=f.epoch;}
    if(short_fall && animation!=108 && animation!=105)short_fall=fall_velocity_pending=false;
    if(delayed_takeoff && animation!=98)delayed_takeoff=false;
    // D08L/D08L1: run-offs and walk-offs from larger ledges keep the lease
    // (the dispatcher uses the original run fall path at walking speed). The fall
    // directly follows a ground stride, so it departs at running speed, not
    // the original fall initializer's 3058. Capped below a running jump's
    // 10085 and without its upward impulse, so it never outreaches a jump.
    const int32_t drop=(int32_t)psx_mod_read_word(player+0x1c4);
    const bool run_off=drop>768 && previous>=72 && previous<=79;
    if(std::getenv("DNTTK_TRAVERSAL_TRACE") && animation==108 && !short_fall)
        std::fprintf(stderr,"ttk-runoff seq=%llu drop=%d run=%d previous=%u had=%d gap=%lld\n",(unsigned long long)f.sequence,drop,input_running(),
            previous,had_movement,(long long)(f.sequence-movement_frame));
    if(animation==108 && !short_fall && had_movement && intent_epoch==f.epoch &&
       f.sequence>=movement_frame && f.sequence-movement_frame<=8 &&
       drop>256 && (drop<=768 || run_off) && (!psx_mod_read_word(player+0x20c) || grounded_water_modern())) {
        short_fall=true;fall_velocity_pending=true;fall_walking=!input_running();large_fall=drop>768;
        fall_speed=stride_epoch==f.epoch && (f.move_x || f.move_y)?stride_speed:0;flight_valid=true;flight_epoch=f.epoch;flight_intent=intent;air_cap=0;
        source_departure(flight_intent,fall_speed,fall_walking);   // D08AK3
        if(large_fall)++run_offs; else ++step_drops;
    }
    if(std::getenv("DNTTK_TRAVERSAL_TRACE") && input_jump_pending())
        std::fprintf(stderr,"ttk-edge seq=%llu ground=%llu epochs=%llu/%llu anim=%u short=%d state=%u vy=%d object=%08x floor=%d move=%d had=%d gap=%llu\n",
            (unsigned long long)f.sequence,(unsigned long long)ground_frame,
            (unsigned long long)f.epoch,(unsigned long long)ground_epoch,animation,short_fall,
            psx_mod_read_byte(player+0x22c),(int32_t)psx_mod_read_word(player+0x1f8),psx_mod_read_word(player+0x174),
            (int32_t)psx_mod_read_word(player+0x1c4),bool(f.move_x || f.move_y),had_movement,(unsigned long long)(f.sequence-movement_frame));
    // Separate edge grace: at most six input sequences since verified ground,
    // and only an original small drop (not a launched jump or a large fall).
    // Reuse original jump velocity/animation and clearance, never move the actor.
    // D08Z manual jump style: any run-off (large drops included, nothing
    // required of the floor ahead) within a slightly longer grace.
    const bool manual=manual_jump();
    if(animation==108 && short_fall && (!large_fall || manual) && independent_camera() && input_jump_pending() &&
       ground_frame && ground_epoch==f.epoch && f.sequence>=ground_frame &&
       f.sequence-ground_frame<=(manual?manual_edge_grace:6) && psx_mod_read_byte(player+0x22c)==9 &&
       (int32_t)psx_mod_read_word(player+0x1f8)>=0 &&
       !psx_mod_read_word(player+0x174) && (f.move_x || f.move_y)) {
        int32_t result=0,floor=0,clearance=0;
        if(original_call(cpu,0x8007765c,player+4,&clearance) && clearance>=0x370 &&
           terrain_probe(cpu,0x800797f4,flight_intent,result,floor) && result==0 &&
           (manual || (floor>=0 && floor<=768))) {
            const unsigned jump_animation=fall_walking?98:103;
            if(original_call(cpu,0x8003e2d0,jump_animation)) {
                input_take_jump();
                intent=takeoff_intent=flight_intent;movement_frame=takeoff_frame=f.sequence;
                intent_epoch=takeoff_epoch=f.epoch;had_movement=true;
                takeoff_valid=takeoff_direction=true;takeoff_obstacle=false;
                short_fall=fall_velocity_pending=small_landing=flight_valid=false;
                landing_until=0;ground_frame=0;
                psx_mod_write_half(player+0x60,jump_animation);
                psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
                ++edge_jumps;if(large_fall)++coyote_jumps;
                return;
            }
        }
    }
    // D08Z13: the walking jump from contact: held off the face until the feet
    // clear the top and the original forward check finds a surface there, then
    // on at the walking jump's speed. Any other state ends the hold.
    if(walk_hold) {
        if(animation!=98 || walk_hold_epoch!=f.epoch || psx_mod_read_byte(player+0x22c)!=9 ||
           !takeoff_owned() || !(f.move_x || f.move_y)) {walk_hold=false;return;}
        psx_mod_write_word(player+0x1f4,0);psx_mod_write_word(player+0x1fc,0);
        if((int32_t)psx_mod_read_word(player+0x10)>takeoff_top)return;
        auto wish=movement(view_yaw(),f.move_x,f.move_y);
        if(wish.x*takeoff_intent.x+wish.z*takeoff_intent.z<0.8)return;
        int32_t result=0,floor=0;
        if(!terrain_probe(cpu,0x800797f4,takeoff_intent,result,floor) || result!=0 || floor<0)return;
        walk_hold=false;
        psx_mod_write_word(player+0x1f4,(int32_t)std::lround(takeoff_intent.x*walk_hold_speed));
        psx_mod_write_word(player+0x1fc,(int32_t)std::lround(takeoff_intent.z*walk_hold_speed));
        air_cap=std::max(air_cap,walk_hold_speed);
        ++walk_speed_releases;
        if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
            std::fprintf(stderr,"ttk-walk-hold release speed=%.0f vy=%d foot=%d top=%d\n",walk_hold_speed,
                (int32_t)psx_mod_read_word(player+0x1f8),(int32_t)psx_mod_read_word(player+0x10),takeoff_top);
        return;
    }
    // Retain the vertical arc until the original forward clearance check accepts
    // a landing surface at/below the feet. A held original takeoff direction may
    // then enter the original directional handler, without a second upward impulse.
    if(animation!=97 || !takeoff_owned() || !takeoff_direction ||
       psx_mod_read_byte(player+0x22c)!=9 || (int32_t)psx_mod_read_word(player+0x1f8)>=0 ||
       !(f.move_x || f.move_y))return;
    if(stand_high_owned())return;   // D08AH8: already the jump that reaches it
    // A head-height ray can report clear while the feet still intersect a
    // low obstacle. Retain the original refused query's absolute support top;
    // do not start horizontal flight until the existing vertical arc clears it.
    const int32_t rise=(int32_t)psx_mod_read_word(player+0x1c4);
    if(!takeoff_obstacle && rise<0 && rise>=-2048) {
        takeoff_top=(int32_t)psx_mod_read_word(player+0x1c8)+rise;
        takeoff_obstacle=true;
        // D08Z13: the same jump as from a step away. Pressed against something
        // (a bed, a cart, a ledge: Duke stands in 63) the original picks the
        // high standing jump 97: over a bed a 1000-unit hop and 70+ fields in
        // the air, where the walking jump 98 from a step away is a low lunge of
        // about 37 that lands on it. When the walking jump reaches the top,
        // become it now: its own initializer (as the edge jumps use it) and
        // pose (the tucked legs are most of its reach), its arc from here, and
        // no travel into the face until the feet clear the top (walk_hold).
        // Taller obstacles keep the high jump.
        const int32_t vy=stand_native_vy();   // D08AH4: on the normal arc
        if(-rise<=walk_jump_reach && vy<-walk_jump_vy_gap && original_call(cpu,0x8003e2d0,98)) {
            stand_jump_release();
            walk_hold_speed=std::hypot((double)(int32_t)psx_mod_read_word(player+0x1f4),(double)(int32_t)psx_mod_read_word(player+0x1fc));
            psx_mod_write_word(player+0x1f8,vy+walk_jump_vy_gap);
            psx_mod_write_word(player+0x1f4,0);psx_mod_write_word(player+0x1fc,0);
            psx_mod_write_half(player+0x60,98);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
            walk_hold=true;walk_hold_epoch=f.epoch;
            ++walk_arc_takeoffs;
            return;
        }
    }
    if(stand_push_owned())return;   // D08AH3: the push itself goes over the top
    if(takeoff_obstacle && (int32_t)psx_mod_read_word(player+0x10)>takeoff_top)return;
    auto direction=movement(view_yaw(),f.move_x,f.move_y);
    if(direction.x*takeoff_intent.x+direction.z*takeoff_intent.z<0.8)return;
    int32_t result=0,floor=0;
    if(!terrain_probe(cpu,0x800797f4,takeoff_intent,result,floor) || result!=0 || floor<0)return;
    delayed_vertical=(int32_t)psx_mod_read_word(player+0x1f8);
    delayed_takeoff=true;terrain_epoch=f.epoch;flight_valid=false;
    // D08Z13: on over the top at the walking jump's own speed (the original
    // initializer, as the edge jumps use it; the vertical arc stays the one in
    // flight), not the standing jump's slow 2733 drift.
    const double before=std::hypot((double)(int32_t)psx_mod_read_word(player+0x1f4),(double)(int32_t)psx_mod_read_word(player+0x1fc));
    if(original_call(cpu,0x8003e2d0,98)) {
        const double after=std::hypot((double)(int32_t)psx_mod_read_word(player+0x1f4),(double)(int32_t)psx_mod_read_word(player+0x1fc));
        if(after>before)++high_speed_releases;
        if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
            std::fprintf(stderr,"ttk-blocked-release speed=%.0f->%.0f vy=%d\n",before,after,delayed_vertical);
    }
    psx_mod_write_word(player+0x1f8,delayed_vertical);
    psx_mod_write_half(player+0x60,98);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    ++delayed_jumps;
}
