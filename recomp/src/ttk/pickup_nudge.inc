// D08A41: placed pickups moved out of awkward spots (Modernized only).
// D22H6 adds level 9's Valve Room Key case: the key and the case door.
// The original pickup loop (8007FD04) touches an item only when Duke's center
// is within max(0x100, +0x5a) of it on X and on Z. Duke's hull keeps his
// center off the walls, so an item pushed deep into a corner is only touched
// on some approaches. Each entry names one level item by level, type and its
// original X/Z; when that object is found at that exact spot (a fresh level
// or any savestate) it is moved by the offset and relinked to its cell with
// the original 0x80095cb0. A moved item no longer matches, so each object
// moves once. Vanilla never reaches this code. dy (D22H8) also lifts or
// lowers it, for a move onto another floor of the same room.
struct PickupNudge {unsigned level;uint16_t type;int32_t x,z,dx,dz;const char* name;int32_t dy=0;};
static constexpr PickupNudge pickup_nudges[]={
    // Level 0, the corner of the stone room (user's UI slot 8).
    {0,581,-2907,19306,128,-160,"atomic health"},
    // D22H6, level 9 room 25: the Valve Room Key case door (object 10, type
    // 978, hinge at its origin) was placed 55 in front of the case's front
    // face, so the closed door floated off the case. Moved onto the face; it
    // swings open from there. The key itself: valve_key_place below.
    {9,978,47388,51572,-55,0,"valve room key case door"},
    // D22H8, level 10 room 1: the level file rests this atomic health (row
    // 417) on the lava pit floor (5120), inside the lava's damage volume, where
    // no route or jetpack hover reaches it alive. Moved onto the hidden jetpack
    // ledge of the same room (floor 3584, 81 above it like any resting item),
    // 755 south of the jetpack.
    {10,581,-38468,-57721,6724,-1479,"atomic health",-1536},
};
static PSX_RL unsigned pickup_nudge_ticks,pickup_nudge_moves;
PSX_RL_COPY(pickup_nudge_ticks) PSX_RL_COPY(pickup_nudge_moves)
// D22H6: the Valve Room Key (placement row 150, type 154) sits in the middle
// of its case (object 9, front face x 47333). The original standing step
// treats the case as a wall and stops Duke's center 320 off the key, outside
// the 256 reach. Once the door opens (+0x35 no longer 0) the key slides 90
// toward the open front (6 a player update), where standing Duke takes it
// (about 230 off). While the door is closed it stays at its original spot:
// the key spins, sweeping 37 either side, and 90 forward it would show
// through the closed door. Relinked to its cell with 0x80095cb0 on arrival.
static constexpr int32_t valve_key_x=47213,valve_key_z=51852,valve_key_forward=90;
static void valve_key_place(CPUState* cpu) {
    if(psx_mod_read_word(0x800be570)!=9 || !player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1 || guest_busy ||
       cpu->gpr[29]<0x801f4000 || g_precise_mode || g_ls_mode || g_psx_call_bail)return;
    const uint32_t rows=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800de724);
    if(count<=150 || count>4096 || !cheat_ram(rows,48*count))return;
    const uint32_t key=psx_mod_read_word(rows+48*150+4),door=psx_mod_read_word(0x800d2550+4*10);
    if(!cheat_ram(key,96) || psx_mod_read_half(key+0x2c)!=154 || psx_mod_read_byte(key+0x35)==0x63 ||
       int32_t(psx_mod_read_word(key+12))!=valve_key_z || !cheat_ram(door,96) || psx_mod_read_half(door+0x2c)!=978)return;
    const int32_t x=int32_t(psx_mod_read_word(key+4));
    if(x<valve_key_x || x>valve_key_x+valve_key_forward)return;
    const int32_t target=valve_key_x+(psx_mod_read_byte(door+0x35)?valve_key_forward:0);
    if(x==target)return;
    const int32_t next=x<target?std::min(x+6,target):std::max(x-6,target);
    psx_mod_write_word(key+4,uint32_t(next));
    if(next==target) {
        int32_t ignored=0;
        hull_call(cpu,0x80095cb0,key,&ignored);
        std::fprintf(stderr,"[TTK pickup] level 9 valve room key %08x at x %d (case %s)\n",key,next,target==valve_key_x?"closed":"open");
    }
}
static void pickup_nudge_update(CPUState* cpu) {
    // Rescan every 30 player updates: covers a fresh level, a restart after
    // death and savestate loads without tracking each.
    static const bool off=[]{const char* e=std::getenv("DNTTK_PICKUP_NUDGE");return e && *e=='0';}(); // A/B testing
    if(off)return;
    valve_key_place(cpu);
    if(++pickup_nudge_ticks%30)return;
    const unsigned level=psx_mod_read_word(0x800be570);
    bool wanted=false;
    for(const PickupNudge& n:pickup_nudges)wanted|=n.level==level;
    if(!wanted || !player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1 || guest_busy ||
       cpu->gpr[29]<0x801f4000 || g_precise_mode || g_ls_mode || g_psx_call_bail)return;
    const uint32_t rooms=psx_mod_read_word(0x800da454),count=psx_mod_read_word(0x800da47c);
    if(count>128 || (count && (rooms<0x80010000 || rooms>0x80200000-count*88 || (rooms&3))))return;
    for(const PickupNudge& n:pickup_nudges) {
        if(n.level!=level)continue;
        for(unsigned room=0;room<count;++room) {
            uint32_t node=psx_mod_read_word(rooms+88*room+0x48);
            for(unsigned k=0;node && k<1024;++k) {
                if(node<0x80010000 || node>0x801ffff0 || (node&3))return;
                const uint32_t object=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
                if(!cheat_ram(object,96) || psx_mod_read_half(object+0x2c)!=n.type ||
                   (int32_t)psx_mod_read_word(object+4)!=n.x || (int32_t)psx_mod_read_word(object+12)!=n.z ||
                   psx_mod_read_byte(object+0x35)==0x63)continue;
                psx_mod_write_word(object+4,uint32_t(n.x+n.dx));
                psx_mod_write_word(object+12,uint32_t(n.z+n.dz));
                if(n.dy)psx_mod_write_word(object+8,psx_mod_read_word(object+8)+uint32_t(n.dy));
                int32_t ignored=0;
                hull_call(cpu,0x80095cb0,object,&ignored);
                ++pickup_nudge_moves;
                std::fprintf(stderr,"[TTK pickup] level %u %s %08x moved %+d,%+d,%+d\n",
                             level,n.name,object,n.dx,n.dy,n.dz);
                goto next; // the scan above may now be stale; one object per entry
            }
        }
        next:;
    }
}
// D22H6: the original pickup touch (0x8007fd04) measures distance only, so a
// close crouch walk took the Valve Room Key through the closed case door,
// skipping the crystal. At the dispatcher's entry (0x80081a48, called only from
// that loop) the key is swapped for a stand-in whose type (2) the dispatcher
// has no case for: it returns at once (0x80082e50) and the key stays. The door
// (level object 10, type 978) opens when the crystal goes into socket 14; its
// state byte +0x35 is 0 until then. Modernized only (the entry hook returns
// earlier in Vanilla).
static PSX_RL uint32_t pickup_stand_in;
PSX_RL_COPY(pickup_stand_in)
static PSX_RL unsigned valve_key_refusals;
PSX_RL_COPY(valve_key_refusals)
static bool valve_key_closed(CPUState* cpu) {
    const uint32_t key=cpu->gpr[5];
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x8007fe6c || psx_mod_read_word(0x800be570)!=9 || !cheat_ram(key,96) ||
       psx_mod_read_half(key+0x2c)!=154 || int32_t(psx_mod_read_word(key+12))!=51852)return false;
    const int32_t x=int32_t(psx_mod_read_word(key+4));
    if(x<valve_key_x || x>valve_key_x+valve_key_forward)return false;
    const uint32_t door=psx_mod_read_word(0x800d2550+4*10);
    if(!cheat_ram(door,96) || psx_mod_read_half(door+0x2c)!=978 || psx_mod_read_byte(door+0x35)!=0)return false;
    if(!pickup_stand_in) {
        pickup_stand_in=psx_mod_alloc_guest_memory(0x60,16);
        if(!pickup_stand_in)return false;
        for(unsigned i=0;i<0x60;i+=4)psx_mod_write_word(pickup_stand_in+i,0);
    }
    psx_mod_write_half(pickup_stand_in+0x2c,2);
    cpu->gpr[5]=pickup_stand_in;
    if(!valve_key_refusals++)std::fprintf(stderr,"[TTK pickup] level 9 valve room key: its case is closed, not taken\n");
    return true;
}
