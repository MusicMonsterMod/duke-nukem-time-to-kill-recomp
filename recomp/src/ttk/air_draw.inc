// The weapon back in Duke's hands while he keeps jumping (Modernized).
// documentation/715-weapon-back-in-the-air.md.
// A reach for a ledge or ladder needs empty hands, so E and GRAB: AUTO put the
// weapon away in flight (pc_input.cpp, restore_owned). Both ways back, the
// restore and held fire's own draw, wait for a settled walk (movement_ready),
// which a chain of jumps never gives: the arms stayed on the legs' clips (the
// standing jump 97 and the reach 109 hold them up) and fire did nothing until
// he stood. The original takes a weapon request (+0x3ba, +0x224 bit 4) in the
// air too, as the number keys use it there (D08A36), so:
//  * held fire draws in the air as on the ground, and its unarmed Cross, which
//    is the original's reach, stays off the pad meanwhile;
//  * a weapon put away for a catch comes back in the first flight after he
//    has been on his feet again. The flight it was put away in keeps the hands
//    free to its end: the catch may still come.
// Never while a reach is asked for (E, a direction at a ledge under AUTO).
static constexpr unsigned air_draw_quiet=2;   // flight updates without a reach asked for
static PSX_RL bool air_draw_due;              // on his feet since the weapon went away
PSX_RL_COPY(air_draw_due)
static PSX_RL unsigned air_draw_updates;
PSX_RL_COPY(air_draw_updates)
// The flight clip the reach 109 took over from, where it was.
static PSX_RL_OBJ struct {unsigned animation,key,time;} air_draw_flight;
PSX_RL_COPY(air_draw_flight)
static void air_draw_loaded() {air_draw_flight={};air_draw_due=false;air_draw_updates=0;}   // a loaded savestate
static bool air_draw_ready() {
    const unsigned upper=psx_mod_read_half(player+0x74),w=base_weapon(psx_mod_read_byte(player+0x3ba));
    return airborne_shot_ready() && !roll_state_early() && psx_mod_read_byte(player+0x3b8)==0 && w>=1 && w<=14 && usable_weapon(w) &&
        !(psx_mod_read_word(player+0x224)&0x202002cd) && !(psx_mod_read_word(player)&0x20002) &&
        upper<280 && !(psx_mod_read_word(0x800c2824+4*upper)&8) && !input_airborne_reach_held();
}
// Input thread: fire is no Cross while the weapon is on its way.
bool air_draw_cross_masked() {return air_draw_ready();}
// Once per player update, after every traversal helper.
static void air_draw_update(const InputFrame& f) {
    const unsigned mode=psx_mod_read_byte(player+0x22c),a=psx_mod_read_half(player+0x60);
    if(mode!=9)air_draw_flight={};
    else if(a==98 || a==103 || a==104 || a==108)air_draw_flight={a,psx_mod_read_half(player+0x68),psx_mod_read_half(player+0x6a)};
    if(mode==0)air_draw_due=psx_mod_read_byte(player+0x3b8)==0;
    else if(mode!=9 || psx_mod_read_byte(player+0x3b8)!=0)air_draw_due=false;
    if(!f.active || f.held[original_aim] || f.held[holster] || switch_target<=14 || switch_drawing<=14 || !air_draw_ready()) {air_draw_updates=0;return;}
    if(mode==9)++air_draw_updates; else air_draw_updates=0;
    if(!f.held[fire] && !(air_draw_due && input_restore_owned() && air_draw_updates>air_draw_quiet))return;
    // The legs out of a reach that caught nothing: armed, every shot (fire is
    // Cross) would go on asking the original for a catch.
    if(a==109 && air_draw_flight.animation) {
        psx_mod_write_half(player+0x60,air_draw_flight.animation);
        psx_mod_write_half(player+0x68,air_draw_flight.key);psx_mod_write_half(player+0x6a,air_draw_flight.time);
    }
    psx_mod_write_word(player+0x224,psx_mod_read_word(player+0x224)|4u);
    input_restore_served();++selections;
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))std::fprintf(stderr,"ttk-air-draw weapon=%u fire=%d anim=%u\n",psx_mod_read_byte(player+0x3ba),f.held[fire],a);
}
