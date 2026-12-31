// D08J4: camera-relative travel along a climbable ceiling (monkey bars).
//
// The original object hang is mode 7 (0x80055208 enters it for any object
// whose type flags hold 0x80; 149 hangs, 150/151 are the hand-over-hand
// cycle). Its controls are tank controls: Up/Down carry Duke along his own
// facing and Left/Right only turn him on the spot. The original keeps him
// under the ceiling objects (+0x17c moves on to the next grate) and stops him
// at an end without letting go; only Square lets go.
//
// In Modernized, on such a hang under any climbable object that is not a crate
// (crates, 0xc0, still let go at once: D08X), WASD picks a direction relative
// to the camera. Duke turns toward it at a fixed rate and the original Up
// carries him once he faces it closely enough; the original decides where he
// can go. Ctrl lets go (original Square, as Space already does). Vanilla and
// every other hang are unchanged.
static constexpr int ceiling_turn_rate=320;      // game yaw units per player update (4096 = 360 degrees)
static constexpr int ceiling_advance_window=640; // advance once within ~56 degrees of the wanted heading
static PSX_RL unsigned ceiling_updates,ceiling_turns,ceiling_advances,ceiling_drops;
PSX_RL_COPY(ceiling_updates) PSX_RL_COPY(ceiling_turns) PSX_RL_COPY(ceiling_advances) PSX_RL_COPY(ceiling_drops)
static PSX_RL bool ceiling_advance,ceiling_drop;
PSX_RL_COPY(ceiling_advance) PSX_RL_COPY(ceiling_drop)

static bool ceiling_hang_state() {
    const unsigned animation=psx_mod_read_half(player+0x60);
    if(psx_mod_read_byte(player+0x22c)!=7 || animation<149 || animation>151)return false;
    const uint32_t flags=object_type_flags(psx_mod_read_word(player+0x17c));
    return (flags&object_climbable)==0x80u;
}
bool ceiling_hang_ready() {return traversal_input_ready() && ceiling_hang_state();}

// Player update (0x8005a210), before the original mode-7 handler reads its
// buttons and moves Duke along his yaw.
static void ceiling_hang_update() {
    ceiling_advance=ceiling_drop=false;
    if(!ceiling_hang_ready())return;
    ++ceiling_updates;
    const auto& f=input_snapshot(Context::Gameplay);
    if(f.held[crouch]) {ceiling_drop=true;++ceiling_drops;return;}
    if((!f.move_x && !f.move_y) || shimmy_overhead_owns())return;   // D08AJ5: the host carries him (shimmy.inc)
    // D08J6D: held fire stops the travel at the next hang for the sidearm draw.
    if(f.held[fire] && !f.held[holster] && !f.held[interact] && climb_fire_hold_ready())return;
    const auto dir=movement(view_yaw(),f.move_x,f.move_y);
    const int wanted=static_cast<int>(std::lround(std::atan2(dir.x,dir.z)*4096/tau)) & 4095;
    const int heading=psx_mod_read_half(player+0x1c)&4095;
    const int error=((wanted-heading+2048)&4095)-2048;
    if(error) {
        const int step=std::clamp(error,-ceiling_turn_rate,ceiling_turn_rate);
        const int turned=(heading+step)&4095;
        psx_mod_write_half(player+0x1c,turned);
        psx_mod_write_half(player+0x24,turned);
        ++ceiling_turns;
    }
    if(std::abs(error)<=ceiling_advance_window) {ceiling_advance=true;++ceiling_advances;}
}
// The host's picks for the original pad: Up once Duke faces the wanted way,
// Square for Ctrl. pc_input sends no Left/Right (they would turn him) or Down.
bool ceiling_hang_advance() {return ceiling_advance && ceiling_hang_ready();}
bool ceiling_hang_drop() {return ceiling_drop && ceiling_hang_ready();}
// D08J6D: Ctrl lets go with the sidearm out too (original Square, as armed
// Space already does); the weapon stays out.
bool ceiling_armed_drop() {
    return ceiling_weapon_ready() && psx_mod_read_byte(player+0x3b8)==2 && input_snapshot(Context::Gameplay).held[crouch];
}

// D08J4A: the update that catches the bars runs their handler (0x800476e0) too,
// before the pad is read again (input_pad and climb_attached have it from then
// on). A held Square lets go there: the Space of the jump itself threw Duke off.
// A held direction starts the original's own travel (150/151), which goes on as
// long as it is held, so the host's (shimmy.inc) never began. The hang's clip
// starts (0x800493a4) between the two: these buttons are hidden there and come
// back at the next step of the update.
static bool shimmy_enabled();   // shimmy.inc
static PSX_RL uint32_t ceiling_catch_word[5],ceiling_catch_value[5];
PSX_RL_COPY(ceiling_catch_word) PSX_RL_COPY(ceiling_catch_value)
static void ceiling_catch_restore() {
    for(int i=0;i<5;++i) {
        const uint32_t word=ceiling_catch_word[i];
        if(!word)continue;
        // Only our own write is undone; a newer sample stays.
        if(psx_mod_read_word(word)==(ceiling_catch_value[i]&~1u))psx_mod_write_word(word,ceiling_catch_value[i]);
        ceiling_catch_word[i]=0;
    }
}
static void ceiling_catch_hide(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x8005a3a0u || psx_mod_read_byte(player+0x22d)!=9 || !ceiling_hang_state() ||
       !input_modern_controls() || !player_identity_ready())return;
    // Square; then Up, Down, Left and Right, as the handler reads them.
    static constexpr uint32_t tables[5]={0x800d1b88u,0x800d1ce8u,0x800d14f8u,0x800d1a68u,0x800d1b80u};
    for(int i=0;i<(shimmy_enabled()?5:1);++i) {
        const uint32_t word=psx_mod_read_word(tables[i]+4*(psx_mod_read_byte(player+0x233)&3u));
        if(word<0x80010000u || word>=0x80200000u || (word&3))continue;
        const uint32_t value=psx_mod_read_word(word);
        if(!(value&1u))continue;
        psx_mod_write_word(word,value&~1u);
        ceiling_catch_word[i]=word;ceiling_catch_value[i]=value;
    }
}
