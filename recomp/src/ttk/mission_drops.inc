// D24W2: a mission item an enemy carried can always be reached (Modernized
// only). Included after pickup_nudge.inc; the rules are in
// mission_drop_rules.h, note 712.
//
// Once a second every enemy row (*0x800de720, 0x30 bytes, count 0x800c56a0)
// that is dead (+0x14 bit 2) and carried a walk-over mission item (+0x2c) is
// checked against the objects in the level. The state decides, not the kill,
// so a save made after the item was lost recovers too:
// - no such object: it is dropped again where the carrier died (row +8, the
//   death write-back 0x800964e4), through the game's own CreateObject and
//   fall. If it is lost once more, it is laid where Duke stands.
// - it came to rest far below the carrier (a pit), or Duke has been close to
//   it for a while without getting it (behind a door, in a tight corner):
//   laid where Duke stands.
// - the pool of 32 free objects is empty, which is how the original loses a
//   drop: the ordinary dropped pickup farthest from Duke makes room.
// An item Duke has or had is never given back (D60). A save without the used
// marker (made in Vanilla) cannot tell used from lost, so nothing is created
// unless a lock that wants the item is still shut.
namespace md=mission_drop_rules;
struct MissionDrop {uint16_t type=0;uint8_t missing=0,sunk=0,close=0,restored=0;};
static PSX_RL MissionDrop mission_drops[8];
PSX_RL_COPY(mission_drops)
static PSX_RL unsigned mission_drop_ticks,mission_drop_level=~0u;
PSX_RL_COPY(mission_drop_ticks) PSX_RL_COPY(mission_drop_level)
static PSX_RL uint32_t mission_drop_loads;
PSX_RL_COPY(mission_drop_loads)
static constexpr uint32_t walk_over_flag=0x20000000;

static uint32_t mission_drop_rooms(uint32_t& count) {
    const uint32_t rooms=psx_mod_read_word(0x800da454);
    count=psx_mod_read_word(0x800da47c);
    return count && count<=128 && cheat_ram(rooms,count*88)?rooms:0;
}
// Every object in the rooms' lists; false ends the walk.
template<class F> static void mission_drop_objects(F each) {
    uint32_t count=0;const uint32_t rooms=mission_drop_rooms(count);
    if(!rooms)return;
    for(uint32_t room=0;room<count;++room) {
        uint32_t node=psx_mod_read_word(rooms+88*room+0x48);
        for(unsigned k=0;node && k<1024 && cheat_ram(node,12);++k) {
            const uint32_t object=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            if(cheat_ram(object,96) && psx_mod_read_byte(object+0x35)!=0x63 && !each(object,room))return;
        }
    }
}
// A lock of this level that takes the item and is still shut (+0x35 0).
static bool mission_lock_shut(CPUState* cpu,unsigned item) {
    for(unsigned i=0;i<64;++i) {
        const uint32_t object=psx_mod_read_word(0x800d2550+4*i);
        if(!cheat_ram(object,96) || psx_mod_read_byte(object+0x35) || !(object_type_flags(object)&0x01000000) ||
           (object_type_flags(object)&0x08c00000))continue;
        const uint32_t handler=psx_mod_read_word(psx_mod_read_word(0x800dd84c)+4*psx_mod_read_byte(object+0x19));
        int32_t wanted=-1;
        if(handler>=0x80010000 && handler<0x80200000 && original_call(cpu,handler,object,&wanted,2) && wanted==int32_t(item))return true;
    }
    return false;
}
// The original's own way out for a dropped pickup (80082D04..80082E4C).
static bool mission_drop_make_room(CPUState* cpu) {
    uint32_t best=0,cell=0;double most=-1;
    mission_drop_objects([&](uint32_t object,uint32_t room) {
        if((int16_t)psx_mod_read_half(object+0x30)==-1 && !psx_mod_read_byte(object+0x35) &&
           (object_type_flags(object)&walk_over_flag) && !mission_item_for_type(psx_mod_read_half(object+0x2c))) {
            const double d=reach_distance2(player+4,object+4);
            if(d>most) {most=d;best=object;cell=room;}
        }
        return true;
    });
    if(!best)return false;
    const uint32_t list[1]={best};uint32_t removed=0,count=0;
    const uint32_t rooms=mission_drop_rooms(count);
    const unsigned type=psx_mod_read_half(best+0x2c);
    if(!rooms || !cheat_call(cpu,0x8001c9ac,rooms+88*cell+0x48,best,list,1,&removed) || !removed)return false;
    cheat_call(cpu,0x8001c9ac,0x800c5694,best,list,1);
    cheat_call(cpu,0x80095c7c,best);
    std::fprintf(stderr,"[TTK mission drop] no free object: pickup type %u, %.0f away, made room\n",type,std::sqrt(most));
    return psx_mod_read_word(0x800ddafc)!=0;
}
// Duke stands on the ground: his place can be reached. His foot is +0x10.
static bool mission_drop_duke_stands() {
    return !(psx_mod_read_word(player)&0x20002) && (int16_t)psx_mod_read_half(player+0x32)>0 &&
           !psx_mod_read_byte(player+0x22c) && !psx_mod_read_byte(player+0x22d);
}
static bool mission_drop_act(CPUState* cpu,md::Step step,unsigned type,uint32_t row,uint32_t object) {
    const bool bring=step==md::Step::Bring;
    if(bring && !mission_drop_duke_stands())return false;
    uint32_t at[4]={psx_mod_read_word(row+8),psx_mod_read_word(row+12),psx_mod_read_word(row+16),0};
    if(bring) {at[0]=psx_mod_read_word(player+4);at[1]=psx_mod_read_word(player+0x10)-60;at[2]=psx_mod_read_word(player+12);}
    if(!object) {
        if(!mission_lock_shut(cpu,mission_item_for_type(type)))return false;
        if(!psx_mod_read_word(0x800ddafc) && !mission_drop_make_room(cpu))return false;
        const uint32_t cell=uint32_t(int32_t(int8_t(psx_mod_read_byte(player+0x2e))));
        if(!cheat_call(cpu,0x80095a74,type,cell,at,4,&object) || !cheat_ram(object,96) || psx_mod_read_half(object+0x2c)!=type)return false;
        psx_mod_write_byte(object+0x35,bring?0:1);   // 1: the original fall, as 80096b98 starts it
    } else {
        for(int k=0;k<3;++k)psx_mod_write_word(object+4+4*k,at[k]);
        int32_t ignored=0;hull_call(cpu,0x80095cb0,object,&ignored);
    }
    std::fprintf(stderr,"[TTK mission drop] type %u %s at %d,%d,%d\n",type,bring?"laid where Duke stands":"dropped again where its carrier died",
                 int32_t(at[0]),int32_t(at[1]),int32_t(at[2]));
    return true;
}
static void mission_drops_update(CPUState* cpu) {
    if(++mission_drop_ticks%30)return;
    if(!player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1 || guest_busy ||
       cpu->gpr[29]<0x801f4000 || g_precise_mode || g_ls_mode || g_psx_call_bail)return;
    const unsigned level=psx_mod_read_word(0x800be570);const uint32_t loads=psx_mod_savestate_loads();
    if(level!=mission_drop_level || loads!=mission_drop_loads) {
        mission_drop_level=level;mission_drop_loads=loads;
        for(MissionDrop& d:mission_drops)d=MissionDrop{};
    }
    const uint32_t rows=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0);
    if(!spawner_rows_ok(rows,count))return;
    for(uint32_t i=0;i<count;++i) {
        const uint32_t row=rows+0x30*i;
        const unsigned type=psx_mod_read_half(row+0x2c),item=mission_item_for_type(type);
        if(!item || !(psx_mod_read_word(row+0x14)&4) || !(psx_mod_read_word(psx_mod_read_word(0x800d2660)+28*type)&walk_over_flag))continue;
        MissionDrop* kept=nullptr;
        for(MissionDrop& d:mission_drops)if(d.type==type || !d.type) {kept=&d;break;}
        if(!kept)continue;
        kept->type=uint16_t(type);
        md::Drop d;
        d.carrier_dead=true;d.flag=psx_mod_read_half(player+0x354+4*item);
        d.in_hand=psx_mod_read_byte(player+0x3b8)==1 && psx_mod_read_byte(player+0x3b9)==item;
        if(md::had(d)) {*kept=MissionDrop{uint16_t(type)};continue;}
        uint32_t object=0;
        mission_drop_objects([&](uint32_t o,uint32_t) {
            if(psx_mod_read_half(o+0x2c)!=type)return true;
            object=o;return false;
        });
        d.present=object!=0;d.resting=object && !psx_mod_read_byte(object+0x35);
        d.rest_y=object?int32_t(psx_mod_read_word(object+8)):0;d.death_y=int32_t(psx_mod_read_word(row+12));
        kept->missing=object?0:uint8_t(std::min(kept->missing+1,255));
        kept->sunk=md::sunk(d)?uint8_t(std::min(kept->sunk+1,255)):0;
        if(d.resting && md::close_by(int64_t(int32_t(psx_mod_read_word(object+4)))-int32_t(psx_mod_read_word(player+4)),
                                     int64_t(d.rest_y)-int32_t(psx_mod_read_word(player+0x10)),
                                     int64_t(int32_t(psx_mod_read_word(object+12)))-int32_t(psx_mod_read_word(player+12))))
            kept->close=uint8_t(std::min(kept->close+1,255));
        d.missing=kept->missing;d.sunk=kept->sunk;d.close=kept->close;d.restored=kept->restored;
        const md::Step step=md::step(d);
        if(step!=md::Step::None && mission_drop_act(cpu,step,type,row,object)) {
            kept->missing=kept->sunk=kept->close=0;if(step==md::Step::Restore)++kept->restored;
        }
    }
}
