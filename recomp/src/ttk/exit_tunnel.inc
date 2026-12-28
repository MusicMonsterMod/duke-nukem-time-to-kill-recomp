// D45A: the exit tunnel's two wall lanterns (exit_tunnel.h; the tunnel itself
// is built in sky_borrow.cpp). Included by modern_controls.cpp after spawn.inc.
//
// Two of the level's own lanterns (type 371, the model room 22 hangs) are made
// by the game's own creator, CreateObject 0x80095A74 (spawn.inc), on the side
// walls of the tunnel's second cell, at room 22's lantern height and yaw. The
// level's lamp file (recomp/assets/lights/level02.lights) gives each a candle
// lamp bound to its place. They are made once per level start or savestate
// load, only when no lantern already hangs there (a savestate made later holds
// them). Modernized only; DNTTK_EXIT_TUNNEL=0 makes none.
static PSX_RL uint32_t exit_lantern_level=~0u,exit_lantern_loads=~0u;
PSX_RL_COPY(exit_lantern_level) PSX_RL_COPY(exit_lantern_loads)
static PSX_RL unsigned exit_lantern_tries;
PSX_RL_COPY(exit_lantern_tries)
static bool exit_lantern_present(uint32_t room_record,int32_t x,int32_t y,int32_t z) {
    uint32_t node=psx_mod_read_word(room_record+0x48);
    for(unsigned guard=0;guard<2048 && node>=0x80010000u && node<0x801ffff4u && !(node&3);++guard) {
        const uint32_t o=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
        if(o<0x80010000u || o>0x801fffa0u || (o&3)) continue;
        if(psx_mod_read_half(o+0x2c)!=exit_tunnel_lantern_type) continue;
        const int32_t dx=(int32_t)psx_mod_read_word(o+4)-x,dy=(int32_t)psx_mod_read_word(o+8)-y,dz=(int32_t)psx_mod_read_word(o+12)-z;
        if(std::abs(dx)<256 && std::abs(dy)<256 && std::abs(dz)<256) return true;
    }
    return false;
}
static void exit_tunnel_lanterns(CPUState* cpu) {
    if(!input_modernized() || !exit_tunnel_on()) return;
    const uint32_t level=psx_mod_read_word(0x800be570),loads=psx_mod_savestate_loads();
    if(level!=exit_lantern_level || loads!=exit_lantern_loads) {exit_lantern_level=level;exit_lantern_loads=loads;exit_lantern_tries=0;}
    if(exit_lantern_tries>=120) return;   // placed, or given up for this load
    const ExitTunnel* et=exit_tunnel_for(level);
    if(!et) {exit_lantern_tries=120;return;}
    if(!player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1 || guest_busy || cpu->gpr[29]<0x801f4000 ||
       g_precise_mode || g_ls_mode || g_psx_call_bail) return;   // not yet: tried again next tick
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(et->room>=rooms || table<0x80010000u || (table&3)) {exit_lantern_tries=120;return;}
    const uint32_t a=table+88*et->room;
    for(int k=0;k<3;++k) if((int32_t)psx_mod_read_word(a+4*k)!=et->org[k] || (int32_t)psx_mod_read_word(a+0x20+4*k)!=et->max[k]) {exit_lantern_tries=120;return;}
    if(!spawn_model_ready(exit_tunnel_lantern_type)) {exit_lantern_tries=120;return;}
    unsigned made=0,there=0;
    for(int side=0;side<2;++side) {
        const int32_t x=et->lantern_x,y=et->lantern_y,z=et->lantern_z[side];
        if(exit_lantern_present(a,x,y,z)) {++there;continue;}
        if(!psx_mod_read_word(spawn_free)) break;
        const uint32_t position[4]={uint32_t(x),uint32_t(y),uint32_t(z),0};
        uint32_t object=0;
        if(!cheat_call(cpu,0x80095a74,exit_tunnel_lantern_type,et->room,position,4,&object) || !cheat_ram(object,96) ||
           psx_mod_read_half(object+0x2c)!=exit_tunnel_lantern_type) break;
        psx_mod_write_half(object+0x1c,et->lantern_yaw[side]);
        ++made;++there;
    }
    if(there==2) {
        exit_lantern_tries=120;
        if(made && std::getenv("DNTTK_SKY_SHAFT_TRACE")) std::fprintf(stderr,"[TTK sky] D45A level %u room %u: %u wall lanterns hung\n",level,et->room,made);
    } else ++exit_lantern_tries;
}
