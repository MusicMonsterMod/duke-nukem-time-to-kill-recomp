// D22H7: the energy crystal puzzles take the crystals in any order
// (Modernized; Vanilla never runs it). Included in modern_controls.cpp after
// crystal_slots.inc. Note 611; the rules are in crystal_order_rules.h.
//
// The original: every crystal holder and receptacle of TIME TO KILL, OBEY OR
// DIE and PIG FACTORY is the generic holder (handler 0x80092e98, kind 17),
// and its own type names the one crystal it takes (180 red, 181 blue, 182
// green): mode 0 accepts only that crystal's found bit or that crystal in
// hand, mode 2 answers it, mode 1 stores its state (1 red, 2 green, 3 blue)
// in +0x35 and mode 3 seats the crystal object named by the state. So a
// crystal fits one receptacle only, and a crystal taken from a holder whose
// type names another one (TIME TO KILL's start holders 18 and 37) never goes
// back. Each level's exit test (the overlay's, every frame) wants each exit
// holder at its own type's state and then calls 0x80094a38(2), which opens
// the portal once (exit state 0x800c5684 0 -> 1); the game's take closes it
// again when a crystal comes out (0x80091e98).
//
// Here:
// - At the action press (0x80051890 entry, fresh Cross, no use running) on
//   an empty generic holder, the holder's type becomes the type that takes
//   the crystal Duke uses (crystal_rules::choice). The three types share one
//   type row and one mesh, so nothing else about the holder changes; the
//   press, line-up, use animation, store, seat and take are the original's
//   with the real crystal, so its color, Duke's hand and the mission flags
//   stay true. D08A18's Enter on a browsed crystal retypes the same way.
// - Each player update, once every exit holder of the level holds a
//   different crystal (and PIG FACTORY's slot 7 is set), the game's own
//   0x80094a38(2) runs, as the overlay's test does for its one arrangement.
// - TIME TO KILL's lines at a placement (0x80092dfc entry) count the filled
//   receptacles instead of those holding their own crystal.
// The retyped holders live in guest RAM, so savestates carry them.
// Developer: DNTTK_CRYSTAL_ORDER=0 off, DNTTK_CRYSTAL_TRACE=1 log.
namespace cr=crystal_rules;
static uint64_t crystal_retypes=0,crystal_exit_opens=0,crystal_hint_lines=0;
static bool crystal_order_on() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_CRYSTAL_ORDER");return !t || std::strcmp(t,"0");}();
    return on;
}
static bool crystal_trace() {static const bool on=std::getenv("DNTTK_CRYSTAL_TRACE")!=nullptr;return on;}
// A generic crystal holder (object pointer checked), else false.
static bool crystal_generic_holder_object(uint32_t o) {
    if(!crystal_ram(o,0x60))return false;
    const uint32_t handlers=psx_mod_read_word(0x800dd84c);
    if(!crystal_ram(handlers,4))return false;
    return psx_mod_read_word(handlers+4*psx_mod_read_byte(o+0x19))==crystal_generic_holder &&
           cr::is_holder_type(psx_mod_read_half(o+0x2c));
}
static int crystal_hand() {
    return psx_mod_read_byte(player+0x3b8)==1?int(psx_mod_read_byte(player+0x3b9)):-1;
}
// Make an empty holder take item. True when it now does.
static bool crystal_holder_retype(uint32_t holder,int item,const char* why) {
    if(!crystal_order_on() || !cr::is_crystal(item) || !crystal_generic_holder_object(holder) || psx_mod_read_byte(holder+0x35))return false;
    const unsigned type=psx_mod_read_half(holder+0x2c),want=cr::holder_type(item);
    if(type==want)return true;
    psx_mod_write_half(holder+0x2c,uint16_t(want));++crystal_retypes;
    if(crystal_trace())std::fprintf(stderr,"[TTK crystal order] %s: holder %08x type %u -> %u (item %d)\n",why,holder,type,want,item);
    return true;
}
// 0x80051890 entry (the idle Action) on a fresh Cross.
static void crystal_order_action(CPUState* cpu) {
    if(!crystal_order_on() || cpu->gpr[4]!=player || !player_identity_ready() || !gameplay_context() ||
       psx_mod_read_byte(player+0x27d) || (psx_mod_read_word(player+0x224)&0x241))return;
    if(!spawn_crystal_level(psx_mod_read_word(0x800be570)))return;
    const uint32_t word=door_action_word();
    if(!word || (psx_mod_read_word(word)&3)!=1)return;
    bool found[3];bool any=false;
    for(int i=0;i<3;++i) {found[i]=psx_mod_read_half(crystal_flag(unsigned(cr::first_item+i)))&1;any|=found[i];}
    const int hand=crystal_hand();
    if(!any && !cr::is_crystal(hand))return;
    const uint32_t contact=psx_mod_read_word(player+0x174);
    const uint16_t contact_side=psx_mod_read_half(player+0x178);
    const bool ok=original_call(cpu,0x80077f28,0);
    const uint32_t holder=psx_mod_read_word(player+0x174);
    psx_mod_write_word(player+0x174,contact);psx_mod_write_half(player+0x178,contact_side);
    if(!ok || !crystal_generic_holder_object(holder) || psx_mod_read_byte(holder+0x35))return;
    const int item=cr::choice(found,hand,cr::holder_item(psx_mod_read_half(holder+0x2c)));
    if(item>=0)crystal_holder_retype(holder,item,"press");
}
// D08A18 Enter on a browsed crystal at an empty generic holder: the holder
// takes it; the E use Enter starts then uses it (the holder's own crystal).
static bool crystal_holder_usable(CPUState* cpu,uint32_t handler,uint32_t object,int item) {
    if(!crystal_order_on() || handler!=crystal_generic_holder || !cr::is_crystal(item) ||
       !(psx_mod_read_half(crystal_flag(unsigned(item)))&1) || psx_mod_read_byte(object+0x35))return false;
    if(!crystal_holder_retype(object,item,"enter"))return false;
    int32_t blocked=1;
    return original_call(cpu,handler,object,&blocked,0) && blocked==0;
}
// The exit holders' states, or false.
static bool crystal_exit_states(const cr::ExitSet& e,uint8_t states[3]) {
    for(int i=0;i<3;++i) {
        const uint32_t o=psx_mod_read_word(0x800d2550+4*e.slots[i]);
        if(!crystal_generic_holder_object(o))return false;
        states[i]=psx_mod_read_byte(o+0x35);
    }
    return true;
}
// Each player update (after crystal_slots_update).
static void crystal_order_update(CPUState* cpu) {
    if(!crystal_order_on() || !player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1 || !gameplay_context())return;
    const cr::ExitSet* e=cr::exit_set(psx_mod_read_word(0x800be570));
    if(!e || psx_mod_read_byte(0x800c5684))return;
    uint8_t states[3];
    if(!crystal_exit_states(*e,states) || !cr::exit_filled(states))return;
    if(e->extra_slot>=0) {
        const uint32_t o=psx_mod_read_word(0x800d2550+4*uint32_t(e->extra_slot));
        if(!crystal_ram(o,0x60) || psx_mod_read_byte(o+0x35)!=e->extra_state)return;
    }
    if(!original_call(cpu,0x80094a38,0,nullptr,-1,2))return;
    if(psx_mod_read_byte(0x800c5684)) {
        ++crystal_exit_opens;
        if(crystal_trace())std::fprintf(stderr,"[TTK crystal order] level %u: exit holders %u %u %u, the portal opens\n",
                                        e->level,states[0],states[1],states[2]);
    }
}
// 0x80092dfc entry (a0 = level): TIME TO KILL's lines by the filled count.
// a0 = 1 makes the original return at once (its level test).
static void crystal_hint_entry(CPUState* cpu) {
    if(!crystal_order_on() || cpu->gpr[4]!=0 || psx_mod_read_word(0x800be570)!=0)return;
    const cr::ExitSet* e=cr::exit_set(0);
    uint8_t states[3];
    if(!e || !crystal_exit_states(*e,states))return;
    const int line=cr::hint_line(cr::filled(states));
    if(line>=0 && !original_call(cpu,0x8006cad8,0,nullptr,-1,line))return;   // the original's own count then
    cpu->gpr[4]=1;++crystal_hint_lines;
    if(crystal_trace())std::fprintf(stderr,"[TTK crystal order] level 0 placement, %u filled: line %d\n",cr::filled(states),line);
}
