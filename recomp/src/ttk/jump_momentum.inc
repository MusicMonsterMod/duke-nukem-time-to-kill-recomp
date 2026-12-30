// D08AM: JUMP MOMENTUM (DNTTK_JUMP_MOMENTUM=keep, a row of CUSTOMIZE STYLE; the
// rule is in jump_momentum.h, from air_drive.h). Read live. Unset or "original": no path changes.
static bool stand_setting(const char* name,const char* value);         // standing_jump.inc
static bool momentum_keep() {return stand_setting("DNTTK_JUMP_MOMENTUM","keep");}
static bool momentum_steers(const InputFrame& f) {return momentum_side(f.move_x,f.move_y) && momentum_keep();}
static PSX_RL double air_carry;            // momentum_steer's carry, in the flight's units
static PSX_RL_OBJ Vec2 air_way;            // the flight as the keys steer it, without what a wall took
static PSX_RL uint64_t air_carry_loads;
PSX_RL_COPY(air_carry) PSX_RL_COPY(air_way) PSX_RL_COPY(air_carry_loads)
static PSX_RL unsigned momentum_leans;
PSX_RL_COPY(momentum_leans)
static void momentum_begin(Vec2 v) {air_carry=std::hypot(v.x,v.z);air_way=v;air_carry_loads=psx_mod_savestate_loads();}
static Vec2 flight_velocity() {return {(double)(int32_t)psx_mod_read_word(player+0x1f4),(double)(int32_t)psx_mod_read_word(player+0x1fc)};}
// Before a step: not carried by a savestate, and a flight thrown back (a bounce) starts afresh.
static void momentum_check(Vec2 v) {
    if(air_carry_loads!=psx_mod_savestate_loads() || momentum_bounced(v,air_way))momentum_begin(v);
}
// One update of the capped flights' steering.
static Vec2 momentum_flight(Vec2 v,Vec2 wish,const InputFrame& f,double cap,double accel) {
    if(!momentum_keep())return air_steer(v,wish,cap,accel);
    momentum_check(v);
    if(momentum_steers(f)) {
        ++momentum_leans;
        const Vec2 was=momentum_kept(v,air_way,view_yaw(),f.move_x);
        air_way=momentum_steer(was,view_yaw(),f.move_x,f.move_y,cap,accel,air_carry);
        return momentum_toward(v,was,air_way,cap,accel);
    }
    v=air_steer(v,wish,cap,accel);air_way=air_steer(air_way,wish,cap,accel);air_carry=std::hypot(v.x,v.z);
    return v;
}
// The keys' direction in a flight: movement(), or with a side alone the way he was going too.
static Vec2 flight_wish(const InputFrame& f) {
    if(!momentum_steers(f))return movement(view_yaw(),f.move_x,f.move_y);
    momentum_check(flight_velocity());
    return momentum_heading(air_way,view_yaw(),f.move_x,f.move_y,1024);
}
