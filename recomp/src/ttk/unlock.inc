// D26O: the dnunlock cheat (Modernized; Vanilla never runs it). Included in
// modern_controls.cpp after goto.inc. Note 675; the levels' locks are in
// unlock_rules.h.
//
// Duke 3D (EDuke32 cheats.cpp): dnunlock clears the lock bit of every locked
// sector for good and operates every door sector, so typing it again shuts
// what it opened; then "ALL LOCKS TOGGLED". Here:
// - Every lock, switch and puzzle is set as its own handler leaves it, once.
// - Every door they open is run by the game's own controller (its class byte
//   +0x15, the active list 0x800c5694), as the handler starts it: the shut
//   ones first; with nothing shut, a further use shuts them.
// - The energy crystals go to the exit machine and the FAMILY JEWELS into the
//   wheel, out of Duke's pockets and wherever else they are, and count as used
//   (D60: nothing used is given back; a key Duke holds stays his).
// - PIG FACTORY's end-section wheels are turned (the water goes) and its
//   portal gets its third condition, so the level can be ended.
// Left alone: plain doors, lifts, secret switches, security monitors and
// everything that ends a level.
namespace ur=unlock_rules;
static constexpr uint32_t unlock_objects=0x800d2550,unlock_active=0x800c5694,unlock_progress=0x800dd878;
static bool unlock_ram(uint32_t a,uint32_t n) {return !(a&3) && a>=0x80010000u && a<=0x80200000u-n;}
static uint32_t unlock_object(unsigned slot) {
    const uint32_t o=slot<64?psx_mod_read_word(unlock_objects+4*slot):0;
    return unlock_ram(o,0x60)?o:0;
}
static uint8_t unlock_state(uint32_t o) {return psx_mod_read_byte(o+0x35);}
static bool unlock_listed(uint32_t o) {
    uint32_t n=psx_mod_read_word(unlock_active);
    for(unsigned i=0;i<1024 && unlock_ram(n,12);++i) {
        if(psx_mod_read_word(n+8)==o)return true;
        n=psx_mod_read_word(n+4);
    }
    return false;
}
// On the active list, once: a second node would run the controller twice.
static bool unlock_start(CPUState* cpu,uint32_t o,int cls=-1) {
    if(!o || unlock_listed(o))return false;
    uint32_t head=0;
    if(!goto_call2(cpu,0x8001c6dc,psx_mod_read_word(unlock_active),o,&head) || !head)return false;
    if(cls>=0)psx_mod_write_byte(o+0x15,uint8_t(cls));
    psx_mod_write_word(unlock_active,head);
    return true;
}
static void unlock_model(CPUState* cpu,uint32_t o,unsigned n) {original_call(cpu,0x80092bdc,n,nullptr,-1,o);}
static uint32_t unlock_record(uint32_t o) {
    const uint32_t r=o?psx_mod_read_word(o+0x10):0;
    return unlock_ram(r,0x1c)?r:0;
}
static bool unlock_rest(const ur::Door& d,uint32_t o,ur::Rest& rest) {
    if(!o)return false;
    if(d.kind==ur::Kind::Wall)rest=ur::wall_rest(unlock_state(o));
    else if(d.kind==ur::Kind::Swing)rest=ur::swing_rest(unlock_state(o),unlock_listed(o));
    else {
        const uint32_t r=unlock_record(o);
        if(!r)return false;
        rest=ur::slide_rest(psx_mod_read_half(r+2),unlock_listed(o));
    }
    return true;
}
static unsigned unlock_doors(CPUState* cpu,const ur::Level& l,ur::Rest& which) {
    unsigned shut=0,moving=0,ran=0;ur::Rest rest;
    for(unsigned i=0;i<l.door_count;++i) if(unlock_rest(l.doors[i],unlock_object(l.doors[i].slot),rest)) {
        shut+=rest==ur::Rest::Shut;moving+=rest==ur::Rest::Moving;
    }
    which=ur::target(shut,moving);
    if(which==ur::Rest::Moving)return 0;
    for(unsigned i=0;i<l.door_count;++i) {
        const ur::Door& d=l.doors[i];
        const uint32_t o=unlock_object(d.slot);
        if(!unlock_rest(d,o,rest) || rest!=which)continue;
        if(d.kind==ur::Kind::Wall)ran+=original_call(cpu,rest==ur::Rest::Shut?0x80092d20:0x80092c34,d.slot);
        else ran+=unlock_start(cpu,o,d.kind==ur::Kind::Swing?32:43);
    }
    return ran;
}
// The mission flag of an item that is now in its device: used, not held.
static void unlock_item_used(int item) {
    const uint32_t f=player+0x354+4*uint32_t(item);
    psx_mod_write_half(f,uint16_t((psx_mod_read_half(f)|mission_used_bit)&~1u));
    if(psx_mod_read_byte(player+0x3b9)==item){psx_mod_write_byte(player+0x3b8,0);psx_mod_write_byte(player+0x3b9,0);}
}
// Every crystal into the exit machine (D22H7's exit holders), by the holder's
// own seat routine (its mode 3), from wherever it is.
static unsigned unlock_crystals(CPUState* cpu,unsigned level) {
    const cr::ExitSet* e=cr::exit_set(level);
    if(!e)return 0;
    unsigned seated=0;
    for(uint8_t slot:e->slots) {
        const uint32_t holder=unlock_object(slot);
        if(!crystal_generic_holder_object(holder) || unlock_state(holder))continue;
        const auto placed=[&](int item) {
            for(uint8_t s:e->slots) if(const uint32_t o=unlock_object(s);o && unlock_state(o)==cr::state_of(item))return true;
            return false;
        };
        int item=cr::holder_item(psx_mod_read_half(holder+0x2c));
        for(int k=cr::first_item;k<=cr::last_item && (!cr::is_crystal(item) || placed(item));++k)item=k;
        if(!cr::is_crystal(item) || placed(item))continue;
        const unsigned state=cr::state_of(item);
        int32_t seat=-1;   // the crystal's slot in this level (0 red, 1 green, 2 blue)
        if(!original_call(cpu,0x80092d78,state-1,&seat,-1,level) || seat<0 || seat>=64)continue;
        const uint32_t crystal=unlock_object(unsigned(seat)),rooms=psx_mod_read_word(0x800da454);
        const unsigned room=crystal?psx_mod_read_byte(crystal+0x2e):0xff;
        if(!crystal || !unlock_ram(rooms,88) || room>=psx_mod_read_word(0x800da47c))continue;
        // Out of the holder, wall socket or power slot it is in, and its room.
        for(unsigned i=0;i<64;++i) {
            const uint32_t o=unlock_object(i);
            if(!o || unlock_state(o)!=state)continue;
            const unsigned type=psx_mod_read_half(o+0x2c);
            if(crystal_generic_holder_object(o))psx_mod_write_byte(o+0x35,0);
            else if(type==cr::wall_socket_type || type==728){psx_mod_write_byte(o+0x35,0);unlock_model(cpu,o,0);}
        }
        if(!goto_call2(cpu,0x8001c9ac,rooms+88*room+0x48,crystal))continue;
        const uint8_t hand=psx_mod_read_byte(player+0x3b8),held=psx_mod_read_byte(player+0x3b9);
        psx_mod_write_half(holder+0x2c,uint16_t(cr::holder_type(item)));
        psx_mod_write_byte(holder+0x35,uint8_t(state));
        psx_mod_write_word(0x800c5680,uint32_t(seat));
        original_call(cpu,crystal_generic_holder,holder,nullptr,3);   // seats it; empties the hand
        psx_mod_write_byte(player+0x3b8,hand);psx_mod_write_byte(player+0x3b9,held);
        unlock_item_used(item);
        ++seated;
    }
    return seated;
}
// Slot from 0 to 1 (a lock or switch not used yet).
static bool unlock_set(unsigned slot) {
    const uint32_t o=unlock_object(slot);
    if(!o || unlock_state(o))return false;
    psx_mod_write_byte(o+0x35,1);
    return true;
}
static void unlock_flags(uint32_t set,uint32_t clear=0) {
    psx_mod_write_word(unlock_progress,(psx_mod_read_word(unlock_progress)|set)&~clear);
}
// What a level's handlers do beyond a state and a door.
static unsigned unlock_special(CPUState* cpu,unsigned level) {
    unsigned n=0;
    const auto show=[&](unsigned slot,unsigned state) {
        if(const uint32_t o=unlock_object(slot)){psx_mod_write_byte(o+0x35,uint8_t(state));unlock_model(cpu,o,state);}
    };
    if(level==0) {   // the ticket booth 21: the train 1 runs its crash (class 31)
        const uint32_t train=unlock_object(1);
        if(train && !unlock_state(train) && !(psx_mod_read_word(unlock_progress)&1) && unlock_set(21)) {
            unlock_model(cpu,unlock_object(21),1);n+=unlock_start(cpu,train,31);
        }
    } else if(level==1) {   // the vault 7: its door 14 swings (class 38); 23's flag
        const uint32_t door=unlock_object(14);
        if(door && !unlock_state(door))n+=unlock_start(cpu,door,38);
        unlock_flags(4);
    } else if(level==3) {   // the guns' lamps and the elevator switch's
        for(unsigned s:{25u,26u,27u,11u,29u})show(s,1);
        for(unsigned s:{6u,7u,10u})show(s,0);
        if(const uint32_t o=unlock_object(28))unlock_model(cpu,o,0);
    } else if(level==6) {   // the wheel 22 with its three jewels
        const uint32_t wheel=unlock_object(22),models=psx_mod_read_word(0x800ddb18);
        const uint32_t mesh=unlock_ram(models,0x1a00)?psx_mod_read_word(models+0x1988):0;
        if(wheel && unlock_state(wheel)<3 && unlock_ram(mesh,16)) {
            psx_mod_write_byte(wheel+0x35,3);psx_mod_write_word(wheel+0x44,mesh);
            for(int item=14;item<=16;++item)unlock_item_used(item);
            ++n;
        }
    } else if(level==8) {   // levers 12 (13, bit 4) and 4 (3, bit 8); both lower the platform 14 on
        const bool a=unlock_set(12),b=unlock_set(4);
        const uint32_t platform=unlock_object(14),r=unlock_record(platform);
        if(a)n+=unlock_start(cpu,unlock_object(13));
        if(b)n+=unlock_start(cpu,unlock_object(3));
        if((a || b) && r) {
            unlock_flags(4|8);
            psx_mod_write_word(r+0xc,psx_mod_read_word(r+0xc)+0xe00);
            psx_mod_write_half(r+2,psx_mod_read_half(r+2)|1);
            n+=unlock_start(cpu,platform);
        }
    } else if(level==9) {
        // Wheels 15 and 5: room 61 drains and room 40 fills, one step at a time
        // in the level's own update (bits 4 and 8); lock 22 and wheel 5 run the
        // valve 6; switch 30 turns the machine's arm 7 (the portal's condition).
        unlock_set(15);
        const bool end=unlock_set(5),valve=unlock_set(22);
        if(end) {
            original_call(cpu,0x8009131c,0,nullptr,-1,61);
            original_call(cpu,0x8009131c,0x3400,nullptr,-1,40);
            unlock_flags(4|8,2);
        }
        if(const uint32_t r=unlock_record(unlock_object(6));r && (end || valve)) {
            psx_mod_write_half(r+0xc,0);psx_mod_write_half(r,psx_mod_read_half(r)|1);psx_mod_write_half(r+8,1);
            n+=unlock_start(cpu,unlock_object(6));
        }
        unlock_set(30);
        if(const uint32_t arm=unlock_object(7);arm && !unlock_state(arm)) {
            n+=unlock_start(cpu,arm);psx_mod_write_byte(arm+0x35,1);
        }
    } else if(level==11) {   // the switches' two shutters; the ambush is over
        for(unsigned s:{11u,12u}) if(const uint32_t o=unlock_object(s))psx_mod_write_half(o+0x1e,uint16_t(-0x400));
        unlock_flags(1|8,2);
    }
    return n;
}
// False: something in Duke's hands is going into a lock right now.
static bool unlock_all(CPUState* cpu) {
    if(psx_mod_read_byte(player+0x27d))return false;
    const unsigned level=psx_mod_read_word(0x800be570);
    const ur::Level* l=ur::find(level);
    unsigned solved=0,special=0,crystals=0,ran=0;ur::Rest which=ur::Rest::Shut;
    if(l) {
        for(unsigned i=0;i<l->solve_count;++i) {
            const ur::Solve& s=l->solves[i];
            if(!unlock_set(s.slot))continue;
            if(s.model)unlock_model(cpu,unlock_object(s.slot),1);
            if(s.flags)unlock_flags(s.flags);
            ++solved;
        }
        special=unlock_special(cpu,level);
        crystals=unlock_crystals(cpu,level);
        ran=unlock_doors(cpu,*l,which);
    }
    std::fprintf(stderr,"[TTK unlock] level %u: %u locks set, %u devices, %u crystals; %u doors %s\n",level,solved,special,crystals,ran,
                 which==ur::Rest::Shut?"open":which==ur::Rest::Open?"shut":"run (some still move)");
    input_notice(ur::notice);
    return true;
}
