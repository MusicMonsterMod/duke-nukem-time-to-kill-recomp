// D45B: the props of HOG HEAVEN's forecourt and LET THE GAMES BEGIN's start
// (hog_forecourt.h; the court itself is built in sky_borrow.cpp). Included by
// modern_controls.cpp after exit_tunnel.inc.
//
// Each prop of forecourt_props (the gold doors' posts 492, lintel 493 and
// closed leaves 491, the emblem 379 and cypresses 951, all models the level
// has loaded) is made by
// the game's own creator, CreateObject 0x80095A74 (spawn.inc), in its room and
// turned to its yaw and pitch (+0x1c and +0x1e, and their copies at +0x24 and
// +0x26 as the level's own objects hold them) and given its light byte (+0x1b)
// where the game left none: once per level start or savestate load, only where no
// object of that type already stands (a savestate made later holds them).
// They are decoration: no door controller (type 1059) is made, so the doors
// never open. Modernized only; DNTTK_HOG_FORECOURT=0 makes none.
static PSX_RL uint32_t forecourt_prop_level=~0u,forecourt_prop_loads=~0u;
PSX_RL_COPY(forecourt_prop_level) PSX_RL_COPY(forecourt_prop_loads)
static PSX_RL unsigned forecourt_prop_tries;
PSX_RL_COPY(forecourt_prop_tries)
static bool forecourt_prop_present(uint32_t room_record,uint16_t type,int32_t x,int32_t y,int32_t z) {
    uint32_t node=psx_mod_read_word(room_record+0x48);
    for(unsigned guard=0;guard<2048 && node>=0x80010000u && node<0x801ffff4u && !(node&3);++guard) {
        const uint32_t o=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
        if(o<0x80010000u || o>0x801fffa0u || (o&3)) continue;
        if(psx_mod_read_half(o+0x2c)!=type) continue;
        const int32_t dx=(int32_t)psx_mod_read_word(o+4)-x,dy=(int32_t)psx_mod_read_word(o+8)-y,dz=(int32_t)psx_mod_read_word(o+12)-z;
        if(std::abs(dx)<256 && std::abs(dy)<256 && std::abs(dz)<256) return true;
    }
    return false;
}
static void hog_forecourt_props(CPUState* cpu) {
    if(!input_modernized() || !hog_forecourt_on()) return;
    const uint32_t level=psx_mod_read_word(0x800be570),loads=psx_mod_savestate_loads();
    if(level!=forecourt_prop_level || loads!=forecourt_prop_loads) {forecourt_prop_level=level;forecourt_prop_loads=loads;forecourt_prop_tries=0;}
    if(forecourt_prop_tries>=120) return;   // placed, or given up for this load
    const ForecourtPropRoom* pr=nullptr;
    for(const auto& r:forecourt_prop_rooms) if(r.level==level) pr=&r;
    if(!pr) {forecourt_prop_tries=120;return;}
    if(!player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1 || guest_busy || cpu->gpr[29]<0x801f4000 ||
       g_precise_mode || g_ls_mode || g_psx_call_bail) return;   // not yet: tried again next tick
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(pr->room>=rooms || table<0x80010000u || (table&3)) {forecourt_prop_tries=120;return;}
    const uint32_t a=table+88*pr->room;
    for(int k=0;k<3;++k) if((int32_t)psx_mod_read_word(a+4*k)!=pr->org[k] || (int32_t)psx_mod_read_word(a+0x20+4*k)!=pr->max[k]) {forecourt_prop_tries=120;return;}
    unsigned want=0,there=0,made=0;
    for(const ForecourtProp& p:forecourt_props) {
        if(p.level!=level || p.room!=pr->room) continue;
        ++want;
        if(!spawn_model_ready(p.type)) continue;   // never loaded here: left out
        if(forecourt_prop_present(a,p.type,p.x,p.y,p.z)) {++there;continue;}
        if(!psx_mod_read_word(spawn_free)) break;
        const uint32_t position[4]={uint32_t(p.x),uint32_t(p.y),uint32_t(p.z),0};
        uint32_t object=0;
        if(!cheat_call(cpu,0x80095a74,p.type,p.room,position,4,&object) || !cheat_ram(object,96) ||
           psx_mod_read_half(object+0x2c)!=p.type) break;
        psx_mod_write_half(object+0x1c,p.yaw);psx_mod_write_half(object+0x24,p.yaw);
        psx_mod_write_half(object+0x1e,p.pitch);psx_mod_write_half(object+0x26,p.pitch);
        if(!psx_mod_read_byte(object+0x1b)) psx_mod_write_byte(object+0x1b,p.light);
        ++made;++there;
    }
    if(there==want || forecourt_prop_tries+1>=120) {
        forecourt_prop_tries=120;
        if(std::getenv("DNTTK_SKY_SHAFT_TRACE")) std::fprintf(stderr,"[TTK sky] D45B level %u room %u: %u of %u props stand (%u made)\n",level,pr->room,there,want,made);
    } else ++forecourt_prop_tries;
}
