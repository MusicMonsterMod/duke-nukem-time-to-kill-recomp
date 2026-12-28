// D24M: an actor's own lists go back to the game's list pool when it goes.
// Included by modern_controls.cpp after spawn.inc (enemy_class). Modernized only.
//
// The game has 1,024 list entries for everything (0x800ce418, 12 bytes: previous,
// next, data; free head 0x800ce408, free count 0x800d141a). With none left it
// stops in its error screen. Flyers and swimmers (classes 21, 27, 52: types 44,
// 847 and 848) hold a list of the flight zones around them at +0x28c, rebuilt
// as they move (0x800a0a04), and the original never gives the last one back:
// not in the actor's own removal 0x800964e4, not in the row removal
// 0x80096924, not in the level's teardown 0x80026f90. It shows little there,
// because the original creates a flyer only when Duke is near. Extended enemy
// reach creates them all at the level's start, so every restart lost their
// zones. +0x28c is another value in other classes, so the class decides.
// (An actor's other list, +0x220, the objects it may touch, is built and freed
// inside its own update; measured, no enemy leaves one behind.)
static constexpr uint32_t list_pool=0x800ce418,list_pool_count=1024,list_free_head=0x800ce408,list_free_count=0x800d141a;
static bool list_entry(uint32_t e) {return e>=list_pool && e<list_pool+12*list_pool_count && (e-list_pool)%12==0;}
// As 0x8001c83c frees a list, the head cleared after it. Only a sound list:
// every entry in the pool and in use (a free one has no data), no loop.
static void list_give_back(uint32_t head) {
    const uint32_t first=psx_mod_read_word(head);
    unsigned n=0;
    for(uint32_t e=first;e;e=psx_mod_read_word(e+4))
        if(!list_entry(e) || !psx_mod_read_word(e+8) || ++n>list_pool_count) return;
    for(uint32_t e=first;e;) {
        const uint32_t next=psx_mod_read_word(e+4);
        psx_mod_write_word(e+8,0);psx_mod_write_word(e+4,psx_mod_read_word(list_free_head));
        psx_mod_write_word(list_free_head,e);
        e=next;
    }
    if(!n) return;
    psx_mod_write_word(head,0);
    psx_mod_write_half(list_free_count,uint16_t(psx_mod_read_half(list_free_count)+n));
}
static void actor_zones_give_back(uint32_t actor) {
    if(!guest_actor_ok(actor)) return;
    const uint8_t cls=enemy_class(psx_mod_read_half(actor+0x2c));
    if(cls==21 || cls==27 || cls==52) list_give_back(actor+0x28c);
}
// 0x800964e4 entry: a0 the actor (killed, or gone by its own code).
static void actor_lists_removed(CPUState* cpu) {if(input_modernized()) actor_zones_give_back(cpu->gpr[4]);}
// 0x80096924 entry: a0 the row whose actor goes.
static void actor_lists_row_removed(CPUState* cpu) {
    if(!input_modernized()) return;
    const uint32_t row=cpu->gpr[4];
    if(!(row&3) && guest_data_ok(row,0x30)) actor_zones_give_back(psx_mod_read_word(row+4));
}
// 0x80026f90 entry: every actor still in the game's list goes with the level.
static void actor_lists_teardown(CPUState*) {
    if(!input_modernized()) return;
    unsigned n=0;
    for(uint32_t e=psx_mod_read_word(0x800c5694);list_entry(e) && n<list_pool_count;e=psx_mod_read_word(e+4),++n)
        actor_zones_give_back(psx_mod_read_word(e+8));
}
// 0x8002b9f4 entry, called last by the teardown: every list of the level is
// gone, and nothing has been put in one for the next level. Measured after
// every level: not one entry is in use here. So whatever is still missing from the
// free list was lost before, in this build or in the savestate the session
// came from, and goes back. No stale head can reach it: the next load clears
// the whole actor pool (0x80024750). Only with every list head the program keeps at
// fixed addresses empty, and only with a sound free list.
static void actor_lists_reclaim(CPUState* cpu) {
    if(cpu->gpr[31]!=0x800270d0u || !input_modernized()) return;
    for(uint32_t head:{0x800c5694u,0x800c5698u,0x800ddafcu,0x800ccbf4u,0x800c0bc0u}) if(psx_mod_read_word(head)) return;
    static PSX_RL bool seen[list_pool_count];
    std::fill(std::begin(seen),std::end(seen),false);
    unsigned n=0;
    for(uint32_t e=psx_mod_read_word(list_free_head);e;e=psx_mod_read_word(e+4),++n) {
        if(!list_entry(e) || seen[(e-list_pool)/12]) return;
        seen[(e-list_pool)/12]=true;
    }
    if(n==list_pool_count || psx_mod_read_half(list_free_count)!=n) return;
    for(unsigned i=0;i<list_pool_count;++i) if(!seen[i]) {
        const uint32_t e=list_pool+12*i;
        psx_mod_write_word(e+8,0);psx_mod_write_word(e+4,psx_mod_read_word(list_free_head));
        psx_mod_write_word(list_free_head,e);
    }
    psx_mod_write_half(list_free_count,uint16_t(list_pool_count));
    std::fprintf(stderr,"[TTK lists] %u list entries lost earlier given back between levels\n",list_pool_count-n);
}
// Spawner tick: say so once when the pool runs low.
static void actor_lists_watch() {
    static bool said=false;
    const int free=int16_t(psx_mod_read_half(list_free_count));
    if(free<100 && !said) std::fprintf(stderr,"[TTK lists] only %d of %u list entries free (level %u)\n",free,list_pool_count,psx_mod_read_word(0x800be570));
    said=free<100 || (said && free<150);
}
