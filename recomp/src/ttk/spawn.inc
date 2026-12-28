// D26E debug spawn (backtick console "spawn <item>"), the TTK counterpart of
// EDuke32's spawn: a new pickup object in front of Duke, made by the game's own
// creator. Contract: documentation/111-d26e-debug-spawn.md.
//
// 80095A74 CreateObject(type, cell hint, position*) takes a 96-byte object from
// the free list 800DDAFC, copies x/y/z/w, finds the map cell of the position
// (8005D790, the hint when it fails), links the object into that cell's list
// and calls 80095504, which sets +0x2c and attaches the type's model. It is what
// a destroyed container or enemy uses to drop its item (80096B98 calls it with
// its own position and sets the new object's +0x35 to 1); this does the same.
// 80095504 needs a model only when the type's flags (type table 800D2660,
// 28 bytes per type) have bit 2; the model comes from the per-level table
// *800DDB18 at the type's +0x10. A level loads only its own models, so a type
// without one here is refused instead of creating an invisible object.
struct SpawnItem {const char* name;uint16_t type;int8_t level;uint8_t group=0;}; // group: 0 item, 1 weapon, 2 ammo
// Names follow the game's own strings. Mission slots 153/154 change name per
// level (inventory screen); -1 = any level.
static constexpr SpawnItem spawn_items[]={
    {"subway security key",153,0},{"transport room id",154,0},
    {"warehouse key",153,5},{"gantry key",153,7},{"valve key",154,7},
    {"lab key",153,9},{"valve room key",154,9},
    {"key 1",153,-1},{"key 2",154,-1},
    {"generic crystal",761,-1},
    {"skeleton key",542,-1},{"scrap of paper",547,-1},{"old note",548,-1},{"torn paper",549,-1},
    {"family jewel",854,-1},{"family jewel 2",855,-1},{"family jewel 3",856,-1},
    {"steroids",638,-1},{"armor",320,-1},{"health",473,-1},{"atomic health",581,-1},
    {"medkit",580,-1},{"biomask",560,-1},{"goggles",573,-1},{"jetpack",753,-1},
    {"invulnerability",1047,-1},{"invisibility",1045,-1},{"double duke",1046,-1},
    // Weapons and ammo: the type cases of the pickup dispatcher 0x80081a48
    // that give a weapon (0x800818ec, or bit 0 set with the ammo for 12-14)
    // or only its ammo (0x80081720). Names follow the weapon slots
    // (documentation/33-controls-shortcuts.md). Upgraded slots (27-29) come
    // from the same pickups when Duke has the upgrade.
    {"throwing knife",45,-1,1},{"throwing axe",1,-1,1},{"crossbow",21,-1,1},
    {"desert eagle",59,-1,1},{"combat shotgun",66,-1,1},{"buffalo rifle",10,-1,1},
    {"gatling gun",41,-1,1},{"rpg",47,-1,1},{"flamethrower",37,-1,1},
    {"energy weapon",34,-1,1},{"freezer",641,-1,1},{"pipe bomb",58,-1,1},
    {"holy hand grenade",608,-1,1},{"dynamite",126,-1,1},
    {"crossbow ammo",609,-1,2},{"desert eagle ammo",33,-1,2},{"shotgun ammo",65,-1,2},
    {"buffalo rifle ammo",124,-1,2},{"gatling ammo",562,-1,2},{"rpg ammo",106,-1,2},
    {"flamethrower ammo",38,-1,2},{"energy weapon ammo",125,-1,2},{"freezer ammo",642,-1,2},
};
static constexpr uint32_t spawn_types=0x800d2660,spawn_models=0x800ddb18,spawn_free=0x800ddafc;
static constexpr unsigned spawn_type_count=0x7428/28,spawn_distance=600;
static std::atomic<int> spawn_request{-1};
static std::atomic<unsigned> spawn_requests;
// D39E debug enemy spawn ("spawn enemy <type>"): the level's own spawner
// records (*0x800de720, 48 bytes, count 0x800c56a0: +0 type, +4 live actor,
// +8 x/y/z, +0x14 flags: bit 0 spawned, 0x10 failed for good, 0x16 skipped;
// note 335). A record of that type is moved in front of Duke and created by
// the original 0x80098f3c, as dnmonsters restores one; an already spawned
// one is first removed by 0x80098d70. Since D17BF8D1 (second cast list) and
// D22I1 (spawn_places.inc) see spawn_one: nothing in play is moved, and at
// the live cap (0x800c56a4 of 0x800c56a8) the farthest standing enemy goes
// back to its row. Only types this level places (their models are loaded)
// can be spawned.
static std::atomic<int> enemy_request{-1},enemy_request_count{1};
static void spawn_enemy(CPUState* cpu,int type,int count);
static void spawn_pending_update(CPUState* cpu);   // D17BF8B: a large batch over several frames
static constexpr unsigned enemy_distance=1500;

// A model is needed and loaded, or not needed (the original's own rule).
static bool spawn_model_ready(unsigned type) {
    const uint32_t types=psx_mod_read_word(spawn_types),models=psx_mod_read_word(spawn_models);
    if(type==0 || type>=spawn_type_count || !cheat_ram(types,28*spawn_type_count))return false;
    if(!(psx_mod_read_word(types+28*type)&2))return true;
    const unsigned model=psx_mod_read_half(types+28*type+16);
    if(!cheat_ram(models,4*(model+1)))return false;
    const uint32_t address=psx_mod_read_word(models+4*model);
    return address>=0x80010000u && address<0x80200000u;
}
static const char* spawn_name(unsigned type,unsigned level) {
    for(auto& item:spawn_items)if(item.type==type && (item.level<0 || unsigned(item.level)==level))return item.name;
    return nullptr;
}
// D26F custom pickups: the level crystals as walk-over items. Contract:
// documentation/117-d26f-crystals.md ("Custom pickups").
//
// The game's crystals (types 176/177/178) sit in holders and are taken with
// the action button by 80091CEC, which sets inventory item 11/12/13. Their type
// flags lack the walk-over pickup bit 0x20000000, so the pickup loop (8007FD04)
// never touches them and the dispatcher 80081A48 has no case for them. Type 761
// is a different, generic walk-over crystal that sets item 14.
// Console-only numbers (above the 1062 real types) create the real crystal
// object; spawn_crystal_update then performs the pickup the way the
// dispatcher's common tail does for a touched item.
struct SpawnCrystal {const char* name;uint16_t number,type,item,message;};
static constexpr SpawnCrystal spawn_crystals[]={
    {"red energy crystal",1761,176,11,113},
    {"blue energy crystal",2761,177,12,114},
    {"green energy crystal",3761,178,13,115},
};
// Only levels whose inventory names items 11-13 (0x80087D4C): 0, 5, 9.
static bool spawn_crystal_level(unsigned level){return level==0 || level==5 || level==9;}
static const SpawnCrystal* spawn_crystal(int number) {
    for(auto& c:spawn_crystals)if(c.number==number)return &c;
    return nullptr;
}
struct SpawnedCrystal {uint32_t object;const SpawnCrystal* crystal;};
static PSX_RL_OBJ std::vector<SpawnedCrystal> spawned_crystals;
PSX_RL_COPY(spawned_crystals)
static PSX_RL uint32_t spawned_level,spawned_loads;
PSX_RL_COPY(spawned_level) PSX_RL_COPY(spawned_loads)
static bool spawn_item_found(unsigned item){return psx_mod_read_half(player+0x354+4*item)&1;}
// The level's own objects (table 800D2550, 64 pointers) include its real
// crystals. A tracked address that shows up there is never ours.
static bool spawn_level_object(uint32_t object) {
    for(unsigned i=0;i<64;++i)if(psx_mod_read_word(0x800d2550+4*i)==object)return true;
    return false;
}
// Touch range of the original pickup loop (8007FD04): |dx| and |dz| below the
// object's radius +0x5a when it exceeds 0x100, else below 0x100. Its object
// query box is 0x258 tall; |dy| is held to that.
static bool spawn_crystal_touched(uint32_t object) {
    const int32_t dx=(int32_t)psx_mod_read_word(object+4)-(int32_t)psx_mod_read_word(player+4);
    const int32_t dy=(int32_t)psx_mod_read_word(object+8)-(int32_t)psx_mod_read_word(player+8);
    const int32_t dz=(int32_t)psx_mod_read_word(object+12)-(int32_t)psx_mod_read_word(player+12);
    const int32_t radius=std::max<int32_t>(0x100,(int16_t)psx_mod_read_half(object+0x5a));
    return std::abs(dx)<radius && std::abs(dz)<radius && std::abs(dy)<0x258;
}
// The dispatcher's common tail (80082D04..80082E4C) for a touched item, minus
// the multiplayer respawn: message, sound, out of its cell, out of the active
// list, back to the free list.
static bool spawn_crystal_collect(CPUState* cpu,uint32_t object,const SpawnCrystal& c) {
    const unsigned index=psx_mod_read_byte(player+0x233);
    const uint32_t players=std::max<uint32_t>(1,psx_mod_read_word(0x800c27bc));
    const uint32_t cells=psx_mod_read_word(0x800da454);
    const int cell=int8_t(psx_mod_read_byte(object+0x2e));
    if(!cheat_ram(cells,4) || cell<0)return false;
    const uint32_t list[1]={object};
    uint32_t removed=0;
    if(!cheat_call(cpu,0x8001c9ac,cells+88*cell+0x48,object,list,1,&removed) || !removed)return false; // out of the cell
    const uint32_t flag=player+0x354+4*c.item;
    psx_mod_write_half(flag,psx_mod_read_half(flag)|1);           // as 80091FC4 stores a taken crystal
    psx_mod_write_half(0x800dcd90+2*index,c.message);             // pickup message id (80082D20)
    psx_mod_write_word(0x800dcd98+4*index,0x4b0/players);         // its display time (80082DD4)
    if(mission_pickup_item((1u<<c.item)&~mission_found_mask,psx_mod_read_word(0x800be570),psx_mod_savestate_loads()))
        mission_message_clear();                                  // D22H3B: the strip shows it instead
    cheat_call(cpu,0x8006bbd8,0x7005);                            // 761's pickup sound
    if(psx_mod_read_byte(object+0x35)==2)                          // still bouncing: as 80082D4C
        cheat_call(cpu,0x8008f104,psx_mod_read_word(object+0x10));
    cheat_call(cpu,0x8001c9ac,0x800c5694,object,list,1);           // out of the active list (search: safe when absent)
    if((int16_t)psx_mod_read_half(object+0x30)==-1)cheat_call(cpu,0x80095c7c,object); // back to the free list
    else psx_mod_write_byte(object+0x35,0x63);
    return true;
}
static void spawn_crystal_update(CPUState* cpu) {
    if(spawned_crystals.empty())return;
    // Forget everything across a savestate load or level change: the pool is
    // rebuilt and an address may then hold an unrelated object.
    if(psx_mod_savestate_loads()!=spawned_loads || psx_mod_read_word(0x800be570)!=spawned_level) {
        spawned_crystals.clear();return;
    }
    // Collect only where cheat_call can run (same gate as the spawn itself), so
    // the flag is never set without the object leaving the world.
    if(!player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1 || guest_busy ||
       cpu->gpr[29]<0x801f4000 || g_precise_mode || g_ls_mode || g_psx_call_bail)return;
    for(size_t i=0;i<spawned_crystals.size();) {
        const SpawnedCrystal s=spawned_crystals[i];
        if(!cheat_ram(s.object,96) || psx_mod_read_half(s.object+0x2c)!=s.crystal->type || spawn_level_object(s.object)) {
            spawned_crystals.erase(spawned_crystals.begin()+i);continue;
        }
        // The bounce engine ends with +0x35 = 0xff; a pickup's own update turns
        // that into 0 (800816BC). A crystal has no such update, so do it here.
        if(psx_mod_read_byte(s.object+0x35)==0xff)psx_mod_write_byte(s.object+0x35,0);
        if(spawn_crystal_touched(s.object)) {
            const bool ok=spawn_crystal_collect(cpu,s.object,*s.crystal);
            std::fprintf(stderr,"[TTK spawn] crystal %u object %08x collected item %u %s\n",
                         s.crystal->number,s.object,s.crystal->item,ok?"ok":"FAILED");
            spawned_crystals.erase(spawned_crystals.begin()+i);continue;
        }
        ++i;
    }
}
// D26H: out of Duke's pickup reach. The pickup loop's touch test is a square
// (|dx| and |dz| each below max(0x100, +0x5a), see spawn_crystal_touched), and
// +0x5a is the model's bounding radius set at creation: 579 for the
// flamethrower. 600 along a diagonal view is only 424 per axis, inside it.
// Move the new object out until its larger axis offset clears the reach by
// spawn_reach_margin: along the view, else up to spawn_turn_limit degrees to
// either side (nearest first; nearer an axis needs less distance). A spot is
// usable when the way there is open (original segment query 0x8006d980 at
// Duke's height, no world hit before the spot + spawn_wall_margin), no solid
// placed object (a dumpster: not world to that query) crosses the way or the
// spot, and a floor lies within spawn_drop_limit below Duke's feet there (no
// ledge). With none, it stays at spawn_distance, as before. 0x80095cb0 relinks
// it to its new cell.
static constexpr int32_t spawn_reach_margin=128,spawn_wall_margin=128,spawn_drop_limit=256;
static constexpr int spawn_turn_step=10,spawn_turn_limit=40;
static PSX_RL unsigned spawn_moves,spawn_blocked;
PSX_RL_COPY(spawn_moves) PSX_RL_COPY(spawn_blocked)
// The room lists (0x800da454, 88-byte rooms, list at +0x48) hold every placed
// object; solid ones are those push_step_clear also stops at (type flags set,
// no flag 8). The way from Duke to the spot + margin, widened by the margin,
// must miss each of their boxes that spans Duke's standing height.
static bool spawn_objects_clear(uint32_t object,double px,double pz,double tx,double tz,int32_t feet) {
    const uint32_t rooms=psx_mod_read_word(0x800da454),count=psx_mod_read_word(0x800da47c);
    if(count>128 || (count && (rooms<0x80010000 || rooms>0x80200000-count*88 || (rooms&3))))return false;
    for(unsigned room=0;room<count;++room) {
        uint32_t node=psx_mod_read_word(rooms+88*room+0x48);
        for(unsigned n=0;node && n<1024;++n) {
            if(node<0x80010000 || node>0x801ffff0 || (node&3))return false;
            const uint32_t other=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            const uint32_t flags=object_type_flags(other);
            if(other==object || other==player || !flags || (flags&8))continue;
            for(unsigned i=0,boxes=object_box_count(other);i<boxes;++i) {
                PushBounds q;if(!push_bounds(other,q,i))continue;
                if(q.y1<=feet-0x370 || q.y0>=feet)continue;
                // Segment against the widened box on the floor plane (slabs).
                double t0=0,t1=1;
                const double from[2]={px,pz},span[2]={tx-px,tz-pz};
                const double lo[2]={double(q.x0-spawn_wall_margin),double(q.z0-spawn_wall_margin)};
                const double hi[2]={double(q.x1+spawn_wall_margin),double(q.z1+spawn_wall_margin)};
                for(int k=0;k<2 && t0<=t1;++k) {
                    if(std::fabs(span[k])<1e-6){if(from[k]<lo[k] || from[k]>hi[k])t0=2;continue;}
                    double a=(lo[k]-from[k])/span[k],b=(hi[k]-from[k])/span[k];
                    if(a>b)std::swap(a,b);
                    t0=std::max(t0,a);t1=std::min(t1,b);
                }
                if(t0<=t1)return false;
            }
        }
        if(node)return false;
    }
    return true;
}
static bool spawn_clear_of_reach(CPUState* cpu,uint32_t object,double view) {
    const int32_t reach=std::max<int32_t>(0x100,(int16_t)psx_mod_read_half(object+0x5a));
    const double px=(int32_t)psx_mod_read_word(player+4),py=(int32_t)psx_mod_read_word(player+8),pz=(int32_t)psx_mod_read_word(player+12);
    const int32_t feet=(int32_t)psx_mod_read_word(player+0x1c8);
    for(int turn=0;turn<=spawn_turn_limit;turn=turn>0?-turn:spawn_turn_step-turn) {
        const double a=view+turn*3.141592653589793/180,s=std::sin(a),c=std::cos(a);
        const double need=std::max<double>(spawn_distance,(reach+spawn_reach_margin)/std::max(std::fabs(s),std::fabs(c)));
        if(!turn && need<=spawn_distance)return true;
        const double from[3]={px,py,pz},ahead[3]={px+s*(need+spawn_wall_margin),py,pz+c*(need+spawn_wall_margin)};
        const double spot[3]={px+s*need,py,pz+c*need},below[3]={spot[0],double(feet+spawn_drop_limit),spot[2]};
        double hit[3];int wall=0,floor=0;
        if(!view_segment_query(cpu,from,ahead,hit,wall) || wall==1 ||
           !view_segment_query(cpu,spot,below,hit,floor) || floor!=1 ||
           !spawn_objects_clear(object,px,pz,ahead[0],ahead[2],feet))continue;
        psx_mod_write_word(object+4,uint32_t(int32_t(std::lround(spot[0]))));
        psx_mod_write_word(object+12,uint32_t(int32_t(std::lround(spot[2]))));
        int32_t ignored=0;
        hull_call(cpu,0x80095cb0,object,&ignored);
        ++spawn_moves;
        std::fprintf(stderr,"[TTK spawn] reach %d: moved to %.0f ahead, %+d degrees\n",reach,need,turn);
        return true;
    }
    ++spawn_blocked;
    std::fprintf(stderr,"[TTK spawn] reach %d: no clear spot within %d degrees, kept at %u\n",reach,spawn_turn_limit,spawn_distance);
    return false;
}
// D08A43 developer warp (backtick console, Modernized, lab use): "warp x y z"
// [degrees]" (D57C: facing that compass angle, 0 = +Z, 90 = +X, view too)
// or "warp object N [distance] [degrees]" (in front of level object N of the
// table 800D2550, facing it). Applied on the game thread in one step: the
// position, Duke's map cell (+0x2e, the smallest room box holding the point;
// cells are the room indices) and his facing (+0x1c). Not a cheat for play.
struct WarpRequest {bool on=false,object=false,face=false;int32_t x=0,y=0,z=0;int n=0,distance=600,degrees=0;};
static std::mutex warp_mutex;static WarpRequest warp_request;
static int warp_cell(int32_t x,int32_t y,int32_t z) {
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(!rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88)return -1;
    int best=-1;double volume=0;
    for(uint32_t r=0;r<rooms;++r) {
        const uint32_t a=table+r*88;const int32_t p[3]={x,y,z};bool in=true;double v=1;
        for(int k=0;k<3 && in;++k){const int32_t lo=(int32_t)psx_mod_read_word(a+4*k),hi=(int32_t)psx_mod_read_word(a+0x20+4*k);in=p[k]>=lo&&p[k]<=hi;v*=double(hi-lo)+1;}
        if(in && (best<0 || v<volume)){best=int(r);volume=v;}
    }
    return best;
}
static bool goto_relink(CPUState* cpu,const char* why);   // goto.inc
static bool swim_teleport_exit(CPUState* cpu);   // swim.inc
static void goto_arrival_events(CPUState* cpu,const char* why);   // goto.inc
static void warp_update(CPUState* cpu) {
    WarpRequest w;
    {std::lock_guard<std::mutex> lock(warp_mutex);if(!warp_request.on)return;w=warp_request;warp_request.on=false;}
    if(!player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1) {input_notice("Warp unavailable here");std::fprintf(stderr,"[TTK warp] %s\n","Warp unavailable here");return;}
    int32_t tx=w.x,tz=w.z;
    if(w.object) {
        const uint32_t o=(w.n>=0 && w.n<64)?psx_mod_read_word(0x800d2550+4*w.n):0;
        if(o<0x80010000u || o>=0x801fff00u) {input_notice("Warp: no such object");std::fprintf(stderr,"[TTK warp] %s\n","Warp: no such object");return;}
        tx=(int32_t)psx_mod_read_word(o+4);tz=(int32_t)psx_mod_read_word(o+12);
        const double a=w.degrees*3.14159265358979/180.0;
        w.x=tx+int32_t(std::lround(std::sin(a)*w.distance));w.z=tz+int32_t(std::lround(std::cos(a)*w.distance));
        w.y=(int32_t)psx_mod_read_word(o+8);
    }
    const int cell=warp_cell(w.x,w.y,w.z);
    if(cell<0) {input_notice("Warp: outside every room");std::fprintf(stderr,"[TTK warp] %s\n","Warp: outside every room");return;}
    psx_mod_write_word(player+4,uint32_t(w.x));psx_mod_write_word(player+8,uint32_t(w.y));psx_mod_write_word(player+12,uint32_t(w.z));
    psx_mod_write_byte(player+0x2e,uint8_t(cell));
    if(w.object && (tx!=w.x || tz!=w.z)) yaw=std::atan2(double(tx-w.x),double(tz-w.z)); // the view faces it too
    if(w.object && (tx!=w.x || tz!=w.z))
        psx_mod_write_half(player+0x1c,uint16_t(int(std::lround(std::atan2(double(tx-w.x),double(tz-w.z))/(2*3.14159265358979)*4096))&4095));
    if(w.face) {   // D57C: plain warp with a facing
        const double a=w.degrees*3.14159265358979/180.0;yaw=a;
        psx_mod_write_half(player+0x1c,uint16_t(int(std::lround(a/(2*3.14159265358979)*4096))&4095));
    }
    goto_relink(cpu,"warp");   // D61 fix: into that room's object list too (else drawn and heard by the old room)
    swim_teleport_exit(cpu);   // D61: out of the swim state too
    goto_arrival_events(cpu,"warp");   // D61: the room's ambience and level cues, the music reset
    std::fprintf(stderr,"[TTK warp] %d %d %d cell %d\n",w.x,w.y,w.z,psx_mod_read_byte(player+0x2e));
    input_notice("WARPED");
}
// D61 goto (goto.inc, included after level_lights.inc).
static bool goto_console_command(const char* line,void (*say)(const char*),bool& close);
static bool vista_console_command(const char* line,void (*say)(const char*),bool& close);
static void goto_update(CPUState* cpu);
static int spawn_pending=-1;
static PSX_RL uint64_t spawn_deadline;
PSX_RL_COPY(spawn_deadline)
static void spawn_update(CPUState* cpu) {
    // A typed request arrives while the console has just released the mouse,
    // so it does not need captured input, only a verified Modernized gameplay
    // player. Wait up to ~5 s (300 host frames) for one, then give up.
    spawn_crystal_update(cpu);
    warp_update(cpu);
    goto_update(cpu);   // D61
    spawn_pending_update(cpu);   // D17BF8B: the rest of a large batch
    if(const int e=enemy_request.exchange(-1);e>=0) {
        if(player_identity_ready() && psx_mod_read_word(0x800c27bc)==1 && !guest_busy && cpu->gpr[29]>=0x801f4000 &&
           !g_precise_mode && !g_ls_mode && !g_psx_call_bail) spawn_enemy(cpu,e,enemy_request_count.exchange(1));
        else input_notice("Spawn unavailable here");
    }
    const int fresh=spawn_request.exchange(-1);
    if(fresh>=0){spawn_pending=fresh;spawn_deadline=input_host_frame()+300;}
    if(spawn_pending<0)return;
    if(!player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1 ||
       guest_busy || cpu->gpr[29]<0x801f4000 || g_precise_mode || g_ls_mode || g_psx_call_bail) {
        if(input_host_frame()>spawn_deadline){spawn_pending=-1;input_notice("Spawn unavailable here");}
        return;
    }
    const SpawnCrystal* crystal=spawn_crystal(spawn_pending);
    const int type=crystal?crystal->type:spawn_pending;spawn_pending=-1;
    const unsigned level=psx_mod_read_word(0x800be570);
    if(crystal && !spawn_crystal_level(level)) {input_notice("Spawn: no energy crystals in this level");return;}
    if(!spawn_model_ready(unsigned(type))) {input_notice("Spawn: not available in this level");return;}
    if(!psx_mod_read_word(spawn_free)) {input_notice("Spawn: no free object");return;}
    // In front of the camera (the modern view yaw, 0 = +Z, 1024 = +X), so the
    // item lands where the player looks even when Duke's body faces elsewhere.
    const double a=view_yaw();
    const int32_t x=(int32_t)psx_mod_read_word(player+4)+int32_t(std::lround(std::sin(a)*spawn_distance));
    const int32_t z=(int32_t)psx_mod_read_word(player+12)+int32_t(std::lround(std::cos(a)*spawn_distance));
    const int32_t feet=(int32_t)psx_mod_read_word(player+8);
    const uint32_t position[4]={uint32_t(x),uint32_t(feet),uint32_t(z),psx_mod_read_word(player+16)};
    const uint32_t cell=uint32_t(int32_t(int8_t(psx_mod_read_byte(player+0x2e))));
    uint32_t object=0;
    if(!cheat_call(cpu,0x80095a74,uint32_t(type),cell,position,4,&object) || !cheat_ram(object,96) ||
       psx_mod_read_half(object+0x2c)!=unsigned(type)) {
        input_notice("Spawn could not complete");return;
    }
    const bool clear=spawn_clear_of_reach(cpu,object,a);
    // Like a real drop (80096B98), the original fall then places the item: it
    // overrides this start height and rests where the game's own enemy drops
    // rest (checked: a pig cop's ammo drop and a spawned item settle at the same
    // height on the level 0 street). Any "half in the ground" look is the game's.
    psx_mod_write_byte(object+0x35,1); // as 80096B98 marks a dropped item: the original fall and bounce
    // A pickup type's own update (800814D4) starts that fall. A crystal type is
    // static scenery and never runs it, so run it once: with +0x35 == 1 it
    // registers the object with the bounce engine (8008F150, handle in +0x10,
    // the engine clears +0x35 on landing) or, failing that, rests it at the
    // floor (8005D358) - 50. Its type-specific spin skips 176-178.
    if(crystal)cheat_call(cpu,0x800814d4,object);
    char text[64];
    const char* name=spawn_name(unsigned(type),level);
    if(crystal) {
        if(spawned_crystals.empty() || spawned_loads!=psx_mod_savestate_loads() || spawned_level!=level) {
            spawned_crystals.clear();spawned_loads=psx_mod_savestate_loads();spawned_level=level;
        }
        spawned_crystals.push_back({object,crystal});
        std::snprintf(text,sizeof text,"Spawned %s%s",crystal->name,spawn_item_found(crystal->item)?" (already found)":"");
    } else if(type==761 && spawn_crystal_level(level))
        std::snprintf(text,sizeof text,"Spawned generic crystal (item 14)");
    else if(name)std::snprintf(text,sizeof text,"Spawned %s",name);
    else std::snprintf(text,sizeof text,"Spawned type %d",type);
    if(!clear)std::strncat(text," (close: way ahead blocked)",sizeof text-std::strlen(text)-1);
    for(char* c=text;*c;++c)*c=char(std::toupper((unsigned char)*c));
    input_notice(text);
    std::fprintf(stderr,"[TTK spawn] type %d object %08x at %d,%d,%d cell %d\n",type,object,(int32_t)psx_mod_read_word(object+4),
                 (int32_t)position[1],(int32_t)psx_mod_read_word(object+12),(int)int8_t(psx_mod_read_byte(object+0x2e)));
}
// D17BF8D1: the second cast list. The level's spawner rows (*0x800de720,
// 0x30 bytes) hold its enemy rows ([0, count 0x800c56a0): the file's K enemy
// rows, then 6 spares from half 0x800d253e), then every placed object's row
// (to the total 0x800de724: player starts, props). Objects keep their row
// index (+0x30), so new rows can only go after the total. At the first new
// enemy of a level the whole array (with a zero guard row before it: a
// CreateObject's +0x30 of -1 would reach row -1) and the AI node table
// (*0x800d2548, 32 bytes an entry, int16 count 0x800d2668; +0/+4/+8 position,
// +0xc 0x8000 valid, +0xe row, +0x10 six neighbor ids, +0x1c owner) are
// copied into the horde block at the same indices and both pointers moved
// there; nothing in the game caches either. The game's own counts stay.
// A new enemy is a row of our own past the total: type, facing, AI kind and
// +0x28 from a row of that type, its own position, flags without spawned /
// dead / disabled bits and without a script hold, no item (+0x2c), no script
// tag (+0x2f), and a node of its own at its spot (valid, linked to the nearest
// node and its neighbors, so it has a local patrol graph). The game's creation
// 0x80098f3c makes it. The game never visits rows past its count (no tick, no
// death write-back: 0x800964e4 only writes rows below the count), so
// cast_tick does what it would: a row whose enemy is gone gets its live count
// back, the one-shot flag 0x10 and no actor. The header lives in guest memory
// beside them, so savestates carry the list; a level load (new heap arrays)
// ends it. Note 587.
static constexpr uint32_t cast_rows_cap=4096,cast_nodes_cap=4096,cast_batch_max=256;
static constexpr uint32_t cast_magic=0x31545343u;   // "CST1"
static uint32_t cast_base=0;   // header (64 bytes), guard row, rows, nodes
static uint32_t cast_rows_at() {return cast_base+64+0x30;}
static uint32_t cast_nodes_at() {return cast_rows_at()+cast_rows_cap*0x30;}
// D22I1: the node table's last entries hold the flight zones (spawn_places.inc;
// both are 32 bytes an entry, so the block's layout, which savestates carry, is
// unchanged) and, after them, two entries of scratch for guest calls.
static constexpr uint32_t cast_zones_cap=126,cast_nodes_max=cast_nodes_cap-cast_zones_cap-2;
static uint32_t cast_zones_at() {return cast_nodes_at()+cast_nodes_max*32;}
static uint32_t cast_scratch_at() {return cast_zones_at()+cast_zones_cap*32;}
static uint32_t cast_reserve() {
    if(!cast_base) cast_base=psx_mod_alloc_guest_memory_high(64+0x30+cast_rows_cap*0x30+cast_nodes_cap*32,16);
    return cast_base?cast_nodes_at()+cast_nodes_cap*32:0;
}
// Header words: 0 magic, 1 first new row, 2 next row, 3 rows copied from, 4 nodes copied from; 8 the flight zones' magic.
static bool cast_live() {
    return cast_base && psx_mod_read_word(cast_base)==cast_magic && psx_mod_read_word(0x800de720)==cast_rows_at() &&
           psx_mod_read_word(0x800d2548)==cast_nodes_at();
}
static bool cast_range(uint32_t& first,uint32_t& end) {
    if(!cast_live()) return false;
    first=psx_mod_read_word(cast_base+4);end=psx_mod_read_word(cast_base+8);
    return first<=end && end<=cast_rows_cap;
}
static void cast_copy(uint32_t to,uint32_t from,uint32_t bytes) {for(uint32_t o=0;o<bytes;o+=4) psx_mod_write_word(to+o,psx_mod_read_word(from+o));}
static bool cast_begin() {
    if(cast_live()) return true;
    if(!cast_base) return false;
    const uint32_t rows=psx_mod_read_word(0x800de720),total=psx_mod_read_word(0x800de724);
    const uint32_t nodes=psx_mod_read_word(0x800d2548);const int ncount=(int16_t)psx_mod_read_half(0x800d2668);
    if(!total || total>=cast_rows_cap || !guest_data_ok(rows,total*0x30) || ncount<1 || uint32_t(ncount)>=cast_nodes_max || !guest_data_ok(nodes,uint32_t(ncount)*32)) return false;
    for(uint32_t o=0;o<32;o+=4) psx_mod_write_word(cast_base+o,0);
    for(uint32_t o=0;o<0x30;o+=4) psx_mod_write_word(cast_base+64+o,0);
    cast_copy(cast_rows_at(),rows,total*0x30);
    cast_copy(cast_nodes_at(),nodes,uint32_t(ncount)*32);
    psx_mod_write_word(cast_base+4,total);psx_mod_write_word(cast_base+8,total);
    psx_mod_write_word(cast_base+12,rows);psx_mod_write_word(cast_base+16,nodes);
    psx_mod_write_word(0x800de720,cast_rows_at());
    psx_mod_write_word(0x800d2548,cast_nodes_at());
    psx_mod_write_word(cast_base,cast_magic);
    std::fprintf(stderr,"[TTK cast] second cast list: %u rows (count %u) and %d nodes moved to %08x / %08x\n",
        total,psx_mod_read_word(0x800c56a0),ncount,cast_rows_at(),cast_nodes_at());
    return true;
}
// A node of our own at (x, y, z), linked to the nearest valid node and its neighbors.
static uint32_t cast_node(int32_t x,int32_t y,int32_t z,uint32_t row_index) {
    const uint32_t nodes=cast_nodes_at();const int count=(int16_t)psx_mod_read_half(0x800d2668);
    if(count<1 || uint32_t(count)>=cast_nodes_max) return 0;
    int best=0;double most=-1;
    for(int i=1;i<count;++i) {
        const uint32_t n=nodes+32u*uint32_t(i);
        if(!(psx_mod_read_half(n+0xc)&0x8000)) continue;
        const double dx=(int32_t)psx_mod_read_word(n)-x,dy=(int32_t)psx_mod_read_word(n+4)-y,dz=(int32_t)psx_mod_read_word(n+8)-z,d=dx*dx+dy*dy+dz*dz;
        if(most<0 || d<most) {most=d;best=i;}
    }
    const uint32_t n=nodes+32u*uint32_t(count);
    for(uint32_t o=0;o<32;o+=4) psx_mod_write_word(n+o,0);
    psx_mod_write_word(n,uint32_t(x));psx_mod_write_word(n+4,uint32_t(y));psx_mod_write_word(n+8,uint32_t(z));
    psx_mod_write_half(n+0xc,0x8000);psx_mod_write_half(n+0xe,uint16_t(row_index));
    if(best) {
        psx_mod_write_half(n+0x10,uint16_t(best));
        const uint32_t b=nodes+32u*uint32_t(best);
        for(int k=0,j=1;k<6 && j<6;++k) {const uint16_t l=psx_mod_read_half(b+0x10+2*k);if(l && l<count) psx_mod_write_half(n+0x10+2*j++,l);}
    }
    psx_mod_write_half(0x800d2668,uint16_t(count+1));
    return uint32_t(count);
}
// The spawner tick (before the actor loop): the death and removal write-back
// the game does for its own rows.
static PSX_RL uint64_t cast_made=0,cast_returned=0;
PSX_RL_COPY(cast_made) PSX_RL_COPY(cast_returned)
static void cast_promote(CPUState* cpu,uint32_t first,uint32_t end);
static void cast_tick(CPUState* cpu) {
    uint32_t first=0,end=0;
    if(!cast_range(first,end)) return;
    cast_promote(cpu,first,end);
    const uint32_t rows=cast_rows_at();
    for(uint32_t i=first;i<end;++i) {
        const uint32_t row=rows+0x30*i,flags=psx_mod_read_word(row+0x14);
        if(!(flags&1)) continue;
        const uint32_t actor=psx_mod_read_word(row+4);
        if(guest_actor_ok(actor) && (psx_mod_read_word(actor)&1) && (int16_t)psx_mod_read_half(actor+0x30)==int16_t(i)) continue;
        const int16_t live=(int16_t)psx_mod_read_half(0x800c56a4);
        if(live>0) psx_mod_write_half(0x800c56a4,uint16_t(live-1));
        psx_mod_write_word(row+0x14,(flags&~1u)|0x10u);
        psx_mod_write_word(row+4,0);
        if(cast_returned++<64) std::fprintf(stderr,"[TTK cast] row %u: its enemy is gone (actor %08x hp %d), live %d\n",i,actor,
            guest_actor_ok(actor)?(int16_t)psx_mod_read_half(actor+0x32):0,(int16_t)psx_mod_read_half(0x800c56a4));
    }
}
// D17BF8B: the game never visits the second cast list's rows, so a record
// there comes back here, by the spawner's own rule for its rows (reach_range):
// within tier_near of Duke, or inside the original radius with a fighting
// place free; nearest first, at most tier_promote_per_tick a tick.
static void cast_promote(CPUState* cpu,uint32_t first,uint32_t end) {
    if(!tier_on() || !enemy_reach_live()) return;
    const uint32_t duke=cpu->gpr[4];
    if((duke<0x80010000u || duke>0x801ffff0u || (duke&3)) && !(duke && duke==vista_center_point)) return;   // D20L: the vista's eye
    const uint32_t rows=cast_rows_at();
    const double r2=(double)psx_mod_read_word(0x800dd9e0);
    struct C {double d;uint32_t row;};
    static std::vector<C> c;c.clear();
    for(uint32_t i=first;i<end;++i) {
        const uint32_t row=rows+0x30*i;
        if(psx_mod_read_word(row+0x14)&0x17) continue;
        const double d=reach_distance2(duke,row+8);
        if(d<=std::max(tier_near2(),r2)) c.push_back({d,row});
    }
    if(c.empty()) return;
    std::sort(c.begin(),c.end(),[](const C& a,const C& b){return a.d<b.d;});
    size_t engaged=reach_engaged.size();unsigned made=0;
    const int16_t cap=(int16_t)psx_mod_read_half(0x800c56a8);
    for(const auto& x:c) {
        if(made>=tier_promote_per_tick || (int16_t)psx_mod_read_half(0x800c56a4)>=cap) break;
        const bool near=x.d<=tier_near2();
        if(!near && engaged>=tier_fighters()) continue;
        const uint32_t before=psx_mod_read_word(x.row+0x14);
        if(!cheat_call(cpu,0x80098f3c,x.row) || !(psx_mod_read_word(x.row+0x14)&1)) {psx_mod_write_word(x.row+0x14,before&~0x10u);continue;}
        ++made;++tier_promoted;if(!near) ++engaged;
    }
}
#include "spawn_places.inc"   // D22I1: flight zones and turret stands
// The level's own row of a type, the model for new ones: one the game would
// still create, else any. 0 when the level places none.
static uint32_t spawn_template(int type) {
    const uint32_t table=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0);
    if(!spawner_rows_ok(table,count)) return 0;
    uint32_t any=0;
    for(unsigned i=0;i<count;++i) {
        const uint32_t row=table+48*i;
        if(psx_mod_read_word(row)!=unsigned(type)) continue;
        if(!(psx_mod_read_word(row+20)&0x16)) return row;
        if(!any) any=row;
    }
    return any;
}
// D22I1: at the enemy limit the farthest standing enemy past the original
// radius goes back to its row (the far hits' rule, far_wake_row), so a level
// that fills its slots at the load (BLOOD BATHS) can still spawn.
static bool spawn_slot_free(CPUState* cpu) {
    if((int16_t)psx_mod_read_half(0x800c56a4)<(int16_t)psx_mod_read_half(0x800c56a8)) return true;
    const uint32_t other=reach_yielding(player+4,true);
    return other && cheat_call(cpu,0x80098d70,other) && !(psx_mod_read_word(other+0x14)&1);
}
// One enemy of type at the spot: a level row of that type not yet in play,
// else a new row of the second cast list. A flyer or a turret always gets a
// new row: the level's own belong to their zone or their stand. The row, or 0.
static uint32_t spawn_one(CPUState* cpu,int type,const SpawnSpot& at,SpawnPlace place,bool& made_new) {
    made_new=false;
    const uint32_t table=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0);
    uint32_t templ=spawn_template(type),pick=0;
    if(!templ || !spawn_slot_free(cpu)) return 0;
    if(place==SpawnPlace::ground) for(unsigned i=0;i<count && !pick;++i) {
        const uint32_t row=table+48*i;
        if(psx_mod_read_word(row)==unsigned(type) && !(psx_mod_read_word(row+20)&0x17)) pick=row;   // not in play, held by a script, dead or disabled
    }
    if(!pick) {
        if(!cast_begin()) return 0;
        uint32_t first=0,end=0;
        if(!cast_range(first,end) || end>=cast_rows_cap) return 0;
        const uint32_t rows=cast_rows_at();templ=rows+(templ-table);
        pick=rows+0x30*end;
        for(uint32_t o=0;o<0x30;o+=4) psx_mod_write_word(pick+o,0);
        psx_mod_write_word(pick,uint32_t(type));
        for(uint32_t o=0x18;o<0x28;o+=4) psx_mod_write_word(pick+o,psx_mod_read_word(templ+o));
        psx_mod_write_byte(pick+0x28,psx_mod_read_byte(templ+0x28));
        psx_mod_write_byte(pick+0x29,psx_mod_read_byte(templ+0x29));
        psx_mod_write_word(pick+0x14,psx_mod_read_word(templ+0x14)&0xffffu&~0x17u);
        const uint32_t node=cast_node(at.x,at.y,at.z,end);
        if(!node) return 0;
        psx_mod_write_half(pick+0x2a,uint16_t(node));
        psx_mod_write_word(cast_base+8,end+1);
        made_new=true;
    }
    psx_mod_write_word(pick+8,uint32_t(at.x));psx_mod_write_word(pick+12,uint32_t(at.y+(place==SpawnPlace::air?flight_lift:0)));psx_mod_write_word(pick+16,uint32_t(at.z));
    if(place!=SpawnPlace::ground)
        place_face(pick,std::atan2(double((int32_t)psx_mod_read_word(player+4)-at.x),double((int32_t)psx_mod_read_word(player+12)-at.z)));
    const uint32_t before=psx_mod_read_word(pick+20);
    if(!cheat_call(cpu,0x80098f3c,pick) || !(psx_mod_read_word(pick+20)&1)) {
        psx_mod_write_word(pick+20,before&~0x10u);   // never leave the record disabled for good
        return 0;
    }
    if(made_new) ++cast_made;
    const uint32_t actor=psx_mod_read_word(pick+4);
    std::fprintf(stderr,"[TTK spawn] enemy %d record %08x actor %08x class %u at %d,%d,%d%s\n",type,pick,actor,
        guest_actor_ok(actor)?psx_mod_read_byte(actor+0x15):0,(int32_t)psx_mod_read_word(actor+4),(int32_t)psx_mod_read_word(actor+8),
        (int32_t)psx_mod_read_word(actor+12),made_new?" (second cast list)":"");
    return pick;
}
struct CastPending {int type=-1,count=0,made=0,fresh=0;SpawnPlace place=SpawnPlace::ground;Stand stand;size_t next=0;unsigned tried=0;std::vector<SpawnSpot> spots;};
static CastPending cast_pending;
static constexpr unsigned cast_batch_per_frame=8;
static void spawn_pending_update(CPUState* cpu);
// Up to count spots on open floor around Duke: rings from first units out (300
// apart) and, in each ring, directions from the view's outward (front first,
// behind last), each spot with a clear way from Duke at his height (no world
// hit up to it + spawn_wall_margin) and floor within spawn_drop_limit below
// his feet (the item spawn's rules), at least spacing from every other spot of
// the batch. The spots are at Duke's height; accept may refuse one or move it.
static constexpr double cast_spacing=260.0;
template<class Accept> static std::vector<SpawnSpot> spawn_floor_spots(CPUState* cpu,int count,double view,double first,double spacing,unsigned& tried,Accept accept) {
    const int32_t px=(int32_t)psx_mod_read_word(player+4),py=(int32_t)psx_mod_read_word(player+8),pz=(int32_t)psx_mod_read_word(player+12);
    const int32_t feet=(int32_t)psx_mod_read_word(player+0x1c8);
    std::vector<SpawnSpot> spots;
    for(double d=first;d<=6000 && int(spots.size())<count;d+=300) {
        const int steps=std::max(8,int(2*3.141592653589793*d/cast_spacing));
        for(int k=0;k<steps && int(spots.size())<count;++k) {
            const int side=(k+1)/2*(k%2?1:-1);   // 0, +1, -1, +2, -2 ...
            const double a=view+side*2*3.141592653589793/steps;
            if(std::fabs(side*2*3.141592653589793/steps)>3.141592653589793+1e-9) continue;
            const double sx=px+std::sin(a)*d,sz=pz+std::cos(a)*d;
            bool near=false;for(auto& q:spots) near|=(q.x-sx)*(q.x-sx)+(q.z-sz)*(q.z-sz)<spacing*spacing;
            if(near) continue;
            ++tried;
            const double from[3]={double(px),double(py),double(pz)};
            const double ahead[3]={px+std::sin(a)*(d+spawn_wall_margin),double(py),pz+std::cos(a)*(d+spawn_wall_margin)};
            const double spot[3]={sx,double(py),sz},below[3]={sx,double(feet+spawn_drop_limit),sz};
            double hit[3];int wall=0,floor=0;
            if(!view_segment_query(cpu,from,ahead,hit,wall) || wall==1 ||
               !view_segment_query(cpu,spot,below,hit,floor) || floor!=1) continue;
            SpawnSpot at{int32_t(std::lround(sx)),py,int32_t(std::lround(sz))};
            if(accept(at)) spots.push_back(at);
        }
    }
    return spots;
}
// Floor spots for a turret and its stand: level floor under the whole stand
// (within 64 units), the turret at the level's own height over it.
static std::vector<SpawnSpot> spawn_stand_spots(CPUState* cpu,int count,double view,const Stand& stand,unsigned& tried) {
    const auto taken=spawn_occupied();
    const auto level=[&](SpawnSpot& q) {
        for(const auto& t:taken) if(std::hypot(double(t.x-q.x),double(t.z-q.z))<stand_spacing) return false;
        int32_t floor=0,ceiling=0;
        if(!place_layer(cpu,q.x,q.y,q.z,floor,ceiling)) return false;
        for(int k=0;k<4;++k) {
            int32_t f=0,c=0;
            if(!place_layer(cpu,q.x+(k&1?300:-300),q.y,q.z+(k&2?300:-300),f,c) || std::abs(f-floor)>64) return false;
        }
        q.y=floor-stand.height;
        return q.y-200>ceiling;
    };
    auto spots=spawn_floor_spots(cpu,count,view,stand_distance,stand_spacing,tried,level);
    // Nearer only where there is no room farther out.
    if(spots.empty()) spots=spawn_floor_spots(cpu,count,view,stand_distance*0.6,stand_spacing,tried,level);
    return spots;
}
// count enemies of type around Duke, each where its kind belongs (D22I1): on
// open floor, in the air, or on the stand the level gives it.
static void spawn_enemy(CPUState* cpu,int type,int count) {
    CastPending next;
    next.type=type;next.count=count;next.place=spawn_place(type);
    const double view=view_yaw();
    if(next.place==SpawnPlace::stand && (!spawn_template(type) || !stand_read(cpu,spawn_template(type),next.stand))) next.place=SpawnPlace::ground;
    if(next.place==SpawnPlace::air) next.spots=spawn_air_spots(cpu,count,view,next.tried);
    else if(next.place==SpawnPlace::stand) next.spots=spawn_stand_spots(cpu,count,view,next.stand,next.tried);
    else next.spots=spawn_floor_spots(cpu,count,view,700,cast_spacing,next.tried,[](SpawnSpot&){return true;});
    // D17BF8B: a large batch is made over several frames (cast_batch_per_frame
    // a frame, spawn_pending_update): 60 creations in one frame was a spike.
    cast_pending=std::move(next);
    spawn_pending_update(cpu);
}
// One frame's share of a pending batch, and the notice when it ends.
static void spawn_pending_update(CPUState* cpu) {
    if(cast_pending.type<0) return;
    const int type=cast_pending.type,count=cast_pending.count;
    const auto& spots=cast_pending.spots;
    int& made=cast_pending.made;int& fresh=cast_pending.fresh;
    bool stopped=false;
    for(unsigned k=0;k<cast_batch_per_frame && cast_pending.next<spots.size();++k) {
        const SpawnSpot& q=spots[cast_pending.next++];
        bool made_new=false;
        const uint32_t row=spawn_one(cpu,type,q,cast_pending.place,made_new);
        if(!row) {stopped=true;break;}
        if(count==1) reach_engage(psx_mod_read_word(row+4));
        if(cast_pending.place==SpawnPlace::stand) stand_build(cpu,cast_pending.stand,q);
        ++made;fresh+=made_new;
    }
    if(!stopped && cast_pending.next<spots.size()) return;
    cast_pending.type=-1;
    const unsigned tried=cast_pending.tried;
    char text[64];
    if(!made) {
        const int16_t live=(int16_t)psx_mod_read_half(0x800c56a4),cap=(int16_t)psx_mod_read_half(0x800c56a8);
        if(spots.empty()) std::snprintf(text,sizeof text,cast_pending.place==SpawnPlace::air?"SPAWN: NO OPEN AIR NEARBY":"SPAWN: NO OPEN FLOOR NEARBY");
        else std::snprintf(text,sizeof text,live>=cap?"SPAWN: ENEMY LIMIT %d REACHED":"SPAWN COULD NOT COMPLETE",cap);
    } else if(made<count) std::snprintf(text,sizeof text,"SPAWNED %d OF %d (%s)",made,count,int(spots.size())<count?"NO MORE ROOM":"LIMIT");
    else if(count>1) std::snprintf(text,sizeof text,"SPAWNED %d ENEMY %d",made,type);
    else std::snprintf(text,sizeof text,"SPAWNED ENEMY %d",type);
    input_notice(text);
    std::fprintf(stderr,"[TTK spawn] %d of %d enemy %d (%d new in the second cast list; %zu open spots of %u tried), live %d of %d\n",made,count,type,fresh,
        spots.size(),tried,(int16_t)psx_mod_read_half(0x800c56a4),(int16_t)psx_mod_read_half(0x800c56a8));
}
static bool spawn_same(const char* a,const char* b) {
    for(;*a && *b;++a,++b)if(std::tolower((unsigned char)*a)!=std::tolower((unsigned char)*b))return false;
    return !*a && !*b;
}
// Runtime event-pump thread, between guest frames: parse and queue only (the
// emulation thread checks identity and the player before creating anything).
// "enemies" / "spawn enemy": the enemy types this level places and so can
// spawn (spawner records with a creature class; class 0 records are not
// creatures). Names only where verified.
static const char* enemy_name(unsigned type) {
    switch(type) {
    case 44: return "Flyer";
    case 50: return "Necro";
    case 204: case 540: case 605: return "Turret";
    case 847: return "Bat";
    default: return nullptr;
    }
}
static void enemy_list(void (*say)(const char*)) {
    if(!input_modernized() || psx_mod_read_half(0x800bcbb0)!=1) {say("Spawn enemy: Modernized gameplay only");return;}
    const uint32_t table=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0),types=psx_mod_read_word(spawn_types);
    if(!spawner_rows_ok(table,count) || !cheat_ram(types,28*spawn_type_count)) {say("Spawn enemy: no enemies placed in this level");return;}
    unsigned seen[64]={},n[64]={},k=0;
    for(unsigned i=0;i<count;++i) {
        const unsigned t=psx_mod_read_word(table+48*i);
        if(!t || t>=spawn_type_count || !psx_mod_read_byte(types+28*t+6))continue;
        unsigned j=0;while(j<k && seen[j]!=t)++j;
        if(j==k){if(k==64)continue;seen[k++]=t;}
        ++n[j];
    }
    if(!k) {say("Spawn enemy: no enemies placed in this level");return;}
    say("Enemies you can spawn here: spawn enemy TYPE");
    for(unsigned j=0;j<k;++j) {
        const unsigned cls=psx_mod_read_byte(types+28*seen[j]+6);
        const char* name=enemy_name(seen[j]);
        // D26L4: aligned rows (type, name, how many the level places).
        char row[96];std::snprintf(row,sizeof row,"%s\t%u%s%s\t(%u placed%s)",j?"":"TYPE",seen[j],name?" ":"",name?name:"",
            n[j],cls==8?", non-hostile":"");
        say(row);
    }
}
bool spawn_console_command(const char* line,void (*say)(const char*),bool& close) {
    close=false;
    if(goto_console_command(line,say,close))return true;   // D61 (goto.inc)
    if(vista_console_command(line,say,close))return true;   // D20L (goto.inc)
    if(far_hits_console(line,say))return true;   // D17BF2 (far_hits.inc)
    if(near_clip_collision_console(line,say))return true;   // D17BT1 (collision_view.inc)
    // D17BF8D1: how many enemies the player has not hurt fight at once
    // (enemy_reach.inc's combat count); the rest stand until a place frees.
    // D17BF8 developer horde mode for this session (enemy_pool.h); the pool's
    // growth applies from the next level load.
    if(!std::strcmp(line,"horde") || !std::strncmp(line,"horde ",6)) {
        if(!std::strcmp(line,"horde on")) horde_mode_state=1;
        else if(!std::strcmp(line,"horde off")) horde_mode_state=0;
        else if(line[5]) {say("Usage: horde on|off");return true;}
        say(horde_mode()?"Horde mode on (far tier, 1,024-slot pool from the next level load, horde stand-ins)":
                         "Horde mode off: enemies as before (horde on: developer, for this session)");
        return true;
    }
    if(!std::strcmp(line,"fighters") || !std::strncmp(line,"fighters ",9)) {
        char reply[96];
        if(line[8]) {
            const char* v=line+9;
            if(!std::strcmp(v,"default")) reach_fighters=0;
            else {char* end=nullptr;const long n=std::strtol(v,&end,10);
                if(end==v || *end || n<1 || n>1024) {say("Usage: fighters N (1-1024) or fighters default");return true;}
                reach_fighters=int(n);}
        }
        const int f=reach_fighters.load();
        if(f) std::snprintf(reply,sizeof reply,"Fighters: %d at once (this session; fighters default: the level's own count)",f);
        else std::snprintf(reply,sizeof reply,"Fighters: the level's own count (fighters N sets it for this session)");
        say(reply);return true;
    }
    if(!std::strncmp(line,"warp ",5)) {
        if(!input_modernized()) {say("Warp: Modernized profile only");return true;}
        WarpRequest w;w.on=true;
        if(!std::strncmp(line+5,"object ",7)) {
            w.object=true;const int got=std::sscanf(line+12,"%d %d %d",&w.n,&w.distance,&w.degrees);
            if(got<1) {say("Warp: warp object N [distance] [degrees]");return true;}
        } else {
            const int got=std::sscanf(line+5,"%d %d %d %d",&w.x,&w.y,&w.z,&w.degrees);
            if(got<3) {say("Warp: warp x y z [degrees], or warp object N [distance] [degrees]");return true;}
            w.face=got==4;
        }
        {std::lock_guard<std::mutex> lock(warp_mutex);warp_request=w;}
        say("Warping...");close=true;return true;
    }
    if(!std::strcmp(line,"enemies") || !std::strcmp(line,"spawn enemy") || !std::strcmp(line,"spawn enemies")) {
        enemy_list(say);return true;
    }
    const bool list=!std::strcmp(line,"items") || !std::strcmp(line,"spawn");
    if(!list && std::strncmp(line,"spawn ",6))return false;
    if(!input_modernized()) {say("Spawn: Modernized profile only (Vanilla is unchanged)");return true;}
    if(psx_mod_read_half(0x800bcbb0)!=1 || psx_mod_read_half(0x800ce1b0)!=2) {
        say("Spawn: start or load a game first");return true;
    }
    const unsigned level=psx_mod_read_word(0x800be570);
    if(list) {
        // D26L4: one aligned block (label, then three "name type" cells a row;
        // the console lines the tabbed rows up). D08A33: weapons and their ammo
        // get their own rows (user, 2026-11-02).
        say("Spawnable here: spawn NAME or spawn TYPE");
        std::string row;unsigned cells=0;
        auto flush=[&]{if(cells)say(row.c_str());row.clear();cells=0;};
        auto cell=[&](const char* label,const std::string& text) {
            if(cells==3)flush();
            if(!cells)row=label;
            row+='\t';row+=text;++cells;
        };
        static const char* const labels[]={"ITEMS","WEAPONS","AMMO"};
        for(unsigned group=0;group<3;++group) {
            const char* label=labels[group];
            for(auto& item:spawn_items) {
                if(item.group!=group || (item.level>=0 && unsigned(item.level)!=level) || !spawn_model_ready(item.type))continue;
                char entry[48];std::snprintf(entry,sizeof entry,"%s %u",item.name,item.type);
                cell(label,entry);label="";
            }
            flush();
            if(group==0 && spawn_crystal_level(level)) {
                const char* l="CRYSTALS";
                for(auto& c:spawn_crystals){char entry[48];std::snprintf(entry,sizeof entry,"%s %d",c.name,c.number);cell(l,entry);l="";}
                flush();
            }
        }
        // Every other pickup-class type (type byte 6 == 1) whose model this
        // level has loaded, by number: unnamed slots.
        const uint32_t types=psx_mod_read_word(spawn_types);
        std::string others;
        for(unsigned type=1;cheat_ram(types,28*spawn_type_count) && type<spawn_type_count;++type) {
            if(psx_mod_read_byte(types+28*type+6)!=1 || !(psx_mod_read_word(types+28*type)&2) || !spawn_model_ready(type))continue;
            bool named=false;
            for(auto& item:spawn_items)named|=item.type==type && (item.level<0 || unsigned(item.level)==level);
            if(named)continue;
            if(others.size()>60) {say(("OTHER (TYPE)\t"+others).c_str());others.clear();}
            if(!others.empty())others+=' ';
            others+=std::to_string(type);
        }
        if(!others.empty())say(("OTHER (TYPE)\t"+others).c_str());
        return true;
    }
    const char* what=line+6;
    while(*what==' ')++what;
    if(!std::strncmp(what,"enemy",5) && (what[5]==' ' || !what[5])) {
        char* e=nullptr;const long t=std::strtol(what+5,&e,10);
        long n=1;
        if(e!=what+5 && *e==' ') {char* e2=nullptr;n=std::strtol(e,&e2,10);if(e2==e || n<1 || n>cast_batch_max) e=e2=nullptr;else e=e2;}
        if(!e || e==what+5 || *e || t<=0 || unsigned(t)>=spawn_type_count) {say("Spawn enemy: spawn enemy TYPE [COUNT 1-256], a type from the list:");enemy_list(say);return true;}
        if(!spawn_template(int(t))) {
            char reply[80];std::snprintf(reply,sizeof reply,"Spawn enemy: this level places no enemy %ld. It has:",t);
            say(reply);enemy_list(say);return true;
        }
        enemy_request_count.store(int(n));
        enemy_request.store(int(t));
        char reply[64];
        if(n>1) std::snprintf(reply,sizeof reply,"Spawning %ld of enemy %ld...",n,t);
        else std::snprintf(reply,sizeof reply,"Spawning enemy %ld...",t);
        say(reply);
        close=true;return true;
    }
    int type=-1;
    char* end=nullptr;
    const long number=std::strtol(what,&end,10);
    if(end!=what && !*end) type=int(number);
    else {
        for(auto& c:spawn_crystals)if(spawn_same(what,c.name)){type=c.number;break;}
    }
    if(const SpawnCrystal* c=spawn_crystal(type)) {
        if(!spawn_crystal_level(level)) {say("Spawn: no energy crystals in this level (levels 0, 5 and 9)");return true;}
        if(!spawn_model_ready(c->type)) {say("Spawn: that crystal is not loaded in this level");return true;}
        spawn_request.store(type);++spawn_requests;
        char reply[80];std::snprintf(reply,sizeof reply,"Spawning %s...",c->name);
        say(reply);
        close=true;
        return true;
    }
    if(type<0) {
        for(auto& item:spawn_items)
            if(spawn_same(what,item.name) && (item.level<0 || unsigned(item.level)==level)){type=item.type;break;}
    }
    if(type<=0 || unsigned(type)>=spawn_type_count) {say("Spawn: unknown item - type items for the list");return true;}
    if(!spawn_model_ready(unsigned(type))) {say("Spawn: that item is not loaded in this level");return true;}
    if(type==761 && spawn_crystal_level(level))
        say("Note: 761 is the generic crystal (item 14); this level's crystals are 1761-3761");
    spawn_request.store(type);++spawn_requests;
    char reply[80];std::snprintf(reply,sizeof reply,"Spawning %s...",what);
    say(reply);
    close=true;
    return true;
}
