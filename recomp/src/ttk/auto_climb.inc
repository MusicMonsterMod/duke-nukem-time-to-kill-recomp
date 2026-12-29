// D24W5: GRAB: AUTO CLIMB (DNTTK_GRAB=climb, Modernized with JUMP manual only).
// All of AUTO in the air (air_grab.inc), and on the ground Duke climbs what he
// is kept walking into, without E. Included after mantle_flow.inc.
//
// What can be climbed is the original's own answer: where the walk and run
// handlers ask the obstacle action 0x80051cf0, it is run once on a saved Duke
// with Cross lent, as E gives it, and every byte is put back. An answer of 134
// to 139 is a contact (auto_climb.h counts how long he pushes). Then the climb
// is E's: holstered, Cross for this one call, taken back before the Action
// 0x80051890 can use anything with it; with the sidearm out the D08Z8 loan;
// with another weapon E's stow first (pc_input.cpp). The mantle styles, the
// sounds and every refusal are the ones E has.
//
// Not climbed by itself: a movable object (D08T14: Grab takes hold of it, E or a
// jump climbs it), ladders and poles from the ground, anything beside a
// thing E would use (switch, door, pickup), and swimming (the climb out of the
// water is its own code).
static PSX_RL_OBJ AutoClimb auto_climb; PSX_RL_COPY(auto_climb)
static PSX_RL uint64_t auto_climb_epoch,auto_climb_loads; PSX_RL_COPY(auto_climb_epoch) PSX_RL_COPY(auto_climb_loads)
static PSX_RL unsigned auto_climb_mode; PSX_RL_COPY(auto_climb_mode)
static PSX_RL uint32_t auto_climb_word,auto_climb_pad; PSX_RL_COPY(auto_climb_word) PSX_RL_COPY(auto_climb_pad)
static PSX_RL bool auto_climb_asks; PSX_RL_COPY(auto_climb_asks)
static PSX_RL unsigned auto_climb_probes,auto_climb_contacts,auto_climb_starts,auto_climb_armed,auto_climb_stows,auto_climb_uses,auto_climb_turned;
PSX_RL_COPY(auto_climb_probes) PSX_RL_COPY(auto_climb_contacts) PSX_RL_COPY(auto_climb_starts) PSX_RL_COPY(auto_climb_armed)
PSX_RL_COPY(auto_climb_stows) PSX_RL_COPY(auto_climb_uses) PSX_RL_COPY(auto_climb_turned)
static PSX_RL double auto_climb_ms_max,auto_climb_ms_sum; PSX_RL_COPY(auto_climb_ms_max) PSX_RL_COPY(auto_climb_ms_sum)
static PSX_RL unsigned auto_climb_wait; PSX_RL_COPY(auto_climb_wait)   // a plain wall is asked every third update only
static constexpr double auto_climb_push=0.75;          // of the stick's travel past its dead zone
static constexpr double auto_climb_facing=0.82;        // the push within 35 degrees of square
static bool auto_climb_trace() {static const bool on=std::getenv("DNTTK_TRAVERSAL_TRACE")!=nullptr;return on;}
// The weapon goes away as for E: for pc_input's stow.
bool auto_climb_wanted() {
    const auto& f=input_snapshot(Context::Gameplay);
    return auto_climb_asks && f.active && f.epoch==auto_climb_epoch;
}
static bool auto_climb_pushed(const InputFrame& f) {
    const double keys=std::hypot(f.move_x,f.move_y);
    return keys>=auto_climb_push && (f.device!=Device::Controller || f.push>=auto_climb_push);
}
static void auto_climb_cross_restore() {
    if(!auto_climb_word)return;
    psx_mod_write_word(auto_climb_word,(psx_mod_read_word(auto_climb_word)&~1u)|(auto_climb_pad&1u));
    auto_climb_word=0;
}
// Once per player update (0x8005a210 entry), before the walk handler.
static void auto_climb_update() {
    auto_climb_cross_restore();
    if(!grab_climb()) {auto_climb.spent=true;auto_climb.held=0;auto_climb_asks=false;return;}
    const auto& f=input_snapshot(Context::Gameplay);
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    const uint64_t loads=psx_mod_savestate_loads();
    AutoClimb::Step s;
    s.active=f.active;s.pushed=auto_climb_pushed(f);
    s.stale=f.epoch!=auto_climb_epoch || loads!=auto_climb_loads;
    s.busy=f.held[fire] || f.held[original_aim] || f.held[holster] || f.held[grab] || f.held[crouch] || f.held[jump] || f.held[jetpack] ||
        input_jump_pending() || input_push_grab_owns_cross() || psx_mod_read_byte(player+0x27d)!=0;
    s.grounded=mode==0 && psx_mod_read_byte(player+0x22d)==0 && !(psx_mod_read_word(player)&0x20002) && !(psx_mod_read_word(player+0x224)&0x241u);
    s.dropped=mode==9 && (auto_climb_mode==3 || auto_climb_mode==6 || auto_climb_mode==7);
    auto_climb_epoch=f.epoch;auto_climb_loads=loads;auto_climb_mode=mode;
    auto_climb.step(s);
    if(!auto_climb.held)auto_climb_asks=false;
}
// Would E climb here, now? The same call on a saved Duke; toward: square at it.
static bool auto_climb_probe(CPUState* cpu,uint32_t word,Vec2& toward,double& top) {
    const PlayerKeep keep;
    const uint32_t pad=psx_mod_read_word(word);
    const unsigned lower=psx_mod_read_half(player+0x60);
    if(psx_mod_read_byte(player+0x3b8)) {psx_mod_write_byte(player+0x3b8,0);psx_mod_write_half(player+0x74,uint16_t(lower));}
    psx_mod_write_word(word,pad|1u);
    int32_t result=0;++auto_climb_probes;
    const bool ok=original_call(cpu,0x80051cf0,0,&result);
    const unsigned a=psx_mod_read_half(player+0x60);
    const double yaw=(psx_mod_read_half(player+0x24)&4095)*tau/4096;
    toward={std::sin(yaw),std::cos(yaw)};
    top=(int32_t)psx_mod_read_word(player+0x1c8)+(double)(int32_t)psx_mod_read_word(player+0x1c4);
    keep.restore();psx_mod_write_word(word,pad);
    return ok && (result&0xffff) && a!=lower && a>=134 && a<=139;
}
// Something in front that E would use instead: the finder's object, with a use
// of its own (switch, pickup, door) or a mount.
static bool auto_climb_use_ahead(CPUState* cpu) {
    if(ladder_top_available())return true;
    const HullState saved=hull_save();
    const bool called=door_call(cpu,0x80077f28);
    const uint32_t object=psx_mod_read_word(player+0x174);
    hull_restore(saved);
    return !called || (object && ((object_type_flags(object)&(0x01c00000u|0x700u)) || door_object(object)));
}
// 0x80051cf0 entry from the walk / run handlers, before sidearm_obstacle_action.
static void auto_climb_action(CPUState* cpu,uint32_t ra) {
    auto_climb_cross_restore();
    if(cpu->gpr[4]!=player || (ra!=0x80052544 && ra!=0x8005349c && ra!=0x8005384c) || !grab_climb() || auto_climb.spent)return;
    const auto& f=input_snapshot(Context::Gameplay);
    if(!f.active || !auto_climb_pushed(f) || f.held[fire] || f.held[interact] || (input_interact_owns_cross() && !auto_climb_asks) ||
       sidearm_request.load()!=0 || !player_identity_ready())return;
    const uint32_t word=door_action_word();
    if(!word)return;
    if(push_movable_here()) {auto_climb_asks=false;return;}
    const Vec2 wish=movement(view_yaw(),f.move_x,f.move_y);const double n=std::hypot(wish.x,wish.z);
    if(n<0.3)return;
    // The weapon he puts away for this climb is gone but his arms are still at it:
    // the original refuses every obstacle until then. The push goes on counting.
    if(auto_climb_asks && !psx_mod_read_byte(player+0x3b8)) {
        grab_end_stow();   // D08AK9
        const unsigned upper=psx_mod_read_half(player+0x74);
        if(upper<280 && (psx_mod_read_word(0x800c2824+4*upper)&8)) {auto_climb.missing=0;return;}
    }
    const auto t0=std::chrono::steady_clock::now();
    const double yaw=(psx_mod_read_half(player+0x24)&4095)*tau/4096;
    const double body=(std::sin(yaw)*wish.x+std::cos(yaw)*wish.z)/n;
    const double x=(int32_t)psx_mod_read_word(player+4),z=(int32_t)psx_mod_read_word(player+12);
    const double floor=(int32_t)psx_mod_read_word(player+0x1c8);
    Vec2 toward;double top=0;
    if(auto_climb_wait) {--auto_climb_wait;return;}
    const bool climbs=body>=0.7 && auto_climb_probe(cpu,word,toward,top);
    if(!climbs)auto_climb_wait=2;
    const double facing=climbs?(toward.x*wish.x+toward.z*wish.z)/n:0;
    bool ready=false;
    if(climbs && facing<auto_climb_facing)++auto_climb_turned;
    else if(climbs) {++auto_climb_contacts;ready=auto_climb.contact(x,z,floor,top);}
    const bool use=ready && auto_climb_use_ahead(cpu);
    if(use) {++auto_climb_uses;ready=false;}
    const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    auto_climb_ms_max=std::max(auto_climb_ms_max,ms);auto_climb_ms_sum+=ms;
    if(auto_climb_trace())
        std::fprintf(stderr,"ttk-auto-climb anim=%u climbs=%d body=%.2f facing=%.2f rise=%.0f held=%u rest=%u use=%d ready=%d\n",
            psx_mod_read_half(player+0x60),climbs,body,facing,climbs?floor-top:0.0,auto_climb.held,auto_climb.rest,use,ready);
    if(!ready) {auto_climb_asks=false;return;}
    if(!psx_mod_read_byte(player+0x3b8)) {
        auto_climb_word=word;auto_climb_pad=psx_mod_read_word(word);psx_mod_write_word(word,auto_climb_pad|1u);
        auto_climb_asks=false;++auto_climb_starts;
    } else if(sidearm_owner()) {
        sidearm_request.store(1);auto_climb_asks=false;++auto_climb_starts;++auto_climb_armed;   // sidearm_obstacle_action, next
    } else {
        if(!auto_climb_asks)++auto_climb_stows;
        auto_climb_asks=true;
    }
}
static const char* auto_climb_debug_json() {
    static char buffer[320];
    std::snprintf(buffer,sizeof buffer,"{\"on\":%s,\"held\":%u,\"rest\":%u,\"spent\":%s,\"asks\":%s,\"probes\":%u,\"contacts\":%u,\"starts\":%u,\"armed\":%u,\"stows\":%u,\"uses\":%u,\"turned\":%u,\"ms_max\":%.3f,\"ms_avg\":%.3f}",
        grab_climb()?"true":"false",auto_climb.held,auto_climb.rest,auto_climb.spent?"true":"false",auto_climb_asks?"true":"false",
        auto_climb_probes,auto_climb_contacts,auto_climb_starts,auto_climb_armed,auto_climb_stows,auto_climb_uses,auto_climb_turned,auto_climb_ms_max,auto_climb_probes?auto_climb_ms_sum/auto_climb_probes:0.0);
    return buffer;
}
