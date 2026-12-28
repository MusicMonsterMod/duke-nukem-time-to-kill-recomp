// D08A56: an opened item lock refuses a further use (Modernized; Vanilla
// never runs it). Included in modern_controls.cpp after crystal_order.inc.
//
// The original (note in jobs/items.md, D08A56):
// - The use action 0x80051890 sends an item lock (type flag 0x01000000, none
//   of 0x08000000 / 0x00400000 / 0x00800000) down one of two paths. Types
//   180-182, 728 and 1003 (crystal holders and power slots) branch on the
//   object's open byte +0x35 and get a removal (kind 4) when it is set. Every
//   other item lock asks its handler's mode 0 alone: 0 starts the use (kind
//   3: clip 47 with the item in hand, the insert 266, then mode 3), nonzero
//   is Duke's refusal (+0x224 |= 0x20, no sound or line).
// - The shared lock helper 0x80092a84 answers mode 0 with 1 once +0x35 is
//   set, and so do the overlays' own readers (LEVEL 9 type 1002 sub-kind 22,
//   LEVEL 5 type 832). LEVEL 7's reader type 971 (class 8 handler
//   0x800cc26c, sub-kind 25, 0x800cc3ac) has the same routine with 0 in the
//   open branch's delay slot: once open it answers "usable", every press
//   replays 47 and 266 with the used-up card, and mode 3 puts the reader's
//   targets (level objects 21-24) on the activation list again, closing the
//   door and lowering platforms it opened; a third use opens them again.
//
// Here, at the use press (0x80051890 entry, fresh Cross, no use running):
// an item lock on the generic path that is already open and whose item
// (its own mode 2) Duke neither owns nor holds gets the original's refusal:
// the press is shown as not fresh to this call and the release latch is set,
// as the action does on a nonzero mode 0. The rule reads the game's state,
// never a level or type table, so a custom level's reader with the same
// slip is covered too. Locks that take more than one item (the FAMILY JEWELS
// wheel) still answer for each item Duke owns. Developer:
// DNTTK_OPENED_LOCK=0 off, DNTTK_OPENED_LOCK_TRACE=1 log.
static PSX_RL uint64_t opened_lock_refusals=0;
PSX_RL_COPY(opened_lock_refusals)
static bool opened_lock_on() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_OPENED_LOCK");return !t || std::strcmp(t,"0");}();
    return on;
}
namespace ol=opened_lock_rules;
static bool opened_lock_ram(uint32_t a,uint32_t n) {return a>=0x80010000u && a+n<=0x80200000u && !(a&3);}
static uint16_t opened_lock_flag(unsigned item) {return psx_mod_read_half(player+0x354+4*item);}
// Any mission item used up: only then can an open lock be one whose item
// Duke no longer has, so the press costs no finder call otherwise.
static bool opened_lock_item_used() {
    uint16_t f[ol::last_item-ol::first_item+1];
    for(unsigned i=0;i<=ol::last_item-ol::first_item;++i)f[i]=opened_lock_flag(ol::first_item+i);
    return ol::any_used(f);
}
// True when a use of object must be refused (opened_lock_rules::refuses).
// Outside guest calls only: it asks the lock's handler for its item (mode 2).
static bool opened_lock_refuses(CPUState* cpu,uint32_t object) {
    if(!opened_lock_on() || !opened_lock_ram(object,0x60) || !psx_mod_read_byte(object+0x35))return false;
    const uint32_t types=psx_mod_read_word(0x800d2660),handlers=psx_mod_read_word(0x800dd84c);
    if(!opened_lock_ram(types,28) || !opened_lock_ram(handlers,4))return false;
    const unsigned type=psx_mod_read_half(object+0x2c);
    if(type>=4096 || !ol::generic_lock(type,psx_mod_read_word(types+28*type)))return false;
    const uint32_t handler=psx_mod_read_word(handlers+4*psx_mod_read_byte(object+0x19));
    if(!opened_lock_ram(handler,4))return false;
    int32_t wanted=-1;
    if(!original_call(cpu,handler,object,&wanted,2) || !ol::mission_item(wanted))return false;
    if(!ol::refuses(true,true,wanted,opened_lock_flag(unsigned(wanted)),psx_mod_read_byte(player+0x3b8),psx_mod_read_byte(player+0x3b9)))
        return false;
    ++opened_lock_refusals;
    if(std::getenv("DNTTK_OPENED_LOCK_TRACE"))
        std::fprintf(stderr,"[TTK opened lock] object %08x type %u (item %d used): refused\n",object,type,(int)wanted);
    return true;
}
// 0x80051890 entry (the idle Action). Inside a guest call (guest_busy) this
// cannot call the game, so it leaves the press alone.
static void opened_lock_action(CPUState* cpu) {
    if(!opened_lock_on() || guest_busy || cpu->gpr[4]!=player || !player_identity_ready() || !gameplay_context() ||
       psx_mod_read_byte(player+0x27d) || (psx_mod_read_word(player+0x224)&0x241) ||
       psx_mod_read_half(player+0x3b8)==0xe02)return;
    const uint32_t word=door_action_word();
    if(!word)return;
    const uint32_t pad=psx_mod_read_word(word);
    if((pad&3)!=1 || !opened_lock_item_used())return;
    const uint32_t contact=psx_mod_read_word(player+0x174);
    const uint16_t contact_side=psx_mod_read_half(player+0x178);
    const bool found=original_call(cpu,0x80077f28,0);
    const uint32_t object=psx_mod_read_word(player+0x174);
    psx_mod_write_word(player+0x174,contact);psx_mod_write_half(player+0x178,contact_side);
    if(!found || !opened_lock_refuses(cpu,object))return;
    // The original's refusal: no fresh press for this call, the release latch.
    psx_mod_write_word(word,pad|2u);
    psx_mod_write_word(player+0x224,psx_mod_read_word(player+0x224)|0x20u);
}
