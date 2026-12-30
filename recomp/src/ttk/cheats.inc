// Typed debugging conveniences. Original TTK grant/toggle contracts are decoded
// in documentation/38-debug-cheats.md; the active controls identity gates calls.
// D08G10: a cheat's confirmation: the notice, or (a pad code on our pause
// menu) the text the menu shows itself.
static PSX_RL char* cheat_said;
PSX_RL_COPY(cheat_said)
static PSX_RL unsigned cheat_said_cap;
PSX_RL_COPY(cheat_said_cap)
static void cheat_notice(const char* text) {
    if(cheat_said)std::snprintf(cheat_said,cheat_said_cap,"%s",text);
    else input_notice(text);
}
struct HiddenEnemy {uint32_t row,type;int16_t health;bool active;};
static PSX_RL_OBJ std::vector<HiddenEnemy> hidden_enemies;
PSX_RL_COPY(hidden_enemies)
static PSX_RL uint32_t hidden_table,hidden_count;
PSX_RL_COPY(hidden_table) PSX_RL_COPY(hidden_count)
static PSX_RL bool monsters_hidden;
PSX_RL_COPY(monsters_hidden)
// D26P: the object type table holds 1062 types of 28 bytes (0x8001b634, as
// spawn.inc and push.inc read it); the vest pig 1044 and the CHALLENGE STAGE 3
// flyer 1057 are past 1024, which made dnmonsters refuse those levels.
static constexpr unsigned cheat_type_count=0x7428/28;
static bool cheat_ram(uint32_t a,unsigned n){return !(a&3) && a>=0x80010000 && a<=0x80200000-n;}
// Calls an original function on a copy of the CPU with a private stack and
// scratchpad. D26E: optional a1, a buffer copied into the saved stack area and
// passed as a2, and the v0 result.
static bool cheat_call(CPUState* cpu,uint32_t address,uint32_t actor,uint32_t a1=0,
                       const uint32_t* buffer=nullptr,unsigned words=0,uint32_t* result=nullptr) {
    CPUState copy=*cpu; // original_call normally supplies the player as a0.
    const uint32_t top=copy.gpr[29];
    if(guest_busy || top<0x801f4000 || top>0x801ffff0 || g_precise_mode || g_ls_mode || g_psx_call_bail)return false;
    uint8_t stack[4096],scratch[1024];
    for(unsigned i=0;i<sizeof stack;++i)stack[i]=psx_mod_read_byte(top-4096+i);
    for(unsigned i=0;i<sizeof scratch;++i)scratch[i]=psx_mod_read_byte(0x1f800000+i);
    copy.pc=0;copy.gpr[29]=top-256;copy.gpr[31]=0x800000fc;copy.gpr[4]=actor;
    if(buffer && words && words<=32) {
        copy.gpr[5]=a1;
        const uint32_t at=top-192;
        for(unsigned i=0;i<words;++i)psx_mod_write_word(at+4*i,buffer[i]);
        copy.gpr[6]=at;copy.gpr[7]=0;
    } else if(a1) {copy.gpr[5]=a1;copy.gpr[6]=0;}
    guest_busy=true;psx_mod_host_call_begin();psx_dispatch_call(&copy,address,0x800000fc);psx_mod_host_call_end();guest_busy=false;
    if(result)*result=copy.gpr[2];
    for(unsigned i=0;i<sizeof stack;++i)psx_mod_write_byte(top-4096+i,stack[i]);
    for(unsigned i=0;i<sizeof scratch;++i)psx_mod_write_byte(0x1f800000+i,scratch[i]);
    return copy.pc==0 && !g_psx_call_bail;
}
static bool toggle_monsters(CPUState* cpu) {
    uint32_t table=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0);
    uint32_t types=psx_mod_read_word(0x800d2660);
    if(!spawner_rows_ok(table,count) || !cheat_ram(types,28*cheat_type_count))return false;
    if(monsters_hidden && (table!=hidden_table || count!=hidden_count)) {
        hidden_enemies.clear();monsters_hidden=false;
    }
    if(!monsters_hidden) {
        // Validate the complete selection before mutating it. D26P: an enemy is
        // what auto aim takes (D10H3, note 403): the type's hostile flag
        // 0x10000000 and a class other than 8, so the class 15 turrets, the
        // flyers and the other hostile classes go with the class 6 shooters.
        // Class 8 NPCs (dancers, civilians) and props (class 9) stay.
        std::vector<HiddenEnemy> candidates;
        for(unsigned i=0;i<count;++i) {
            uint32_t row=table+48*i,type=psx_mod_read_word(row),flags=psx_mod_read_word(row+20);
            if(type>=cheat_type_count)return false;
            const uint8_t cls=psx_mod_read_byte(types+type*28+6);
            if(!(psx_mod_read_word(types+type*28)&0x10000000u) || cls==8 || (flags&0x16))continue;
            uint32_t actor=psx_mod_read_word(row+4);
            if(flags&1) {
                if(!guest_actor_ok(actor) || psx_mod_read_half(actor+0x2c)!=type ||
                   psx_mod_read_byte(actor+0x15)!=cls)return false;
                if((psx_mod_read_word(actor)&2) || (int16_t)psx_mod_read_half(actor+0x32)<=0)continue;
            }
            candidates.push_back({row,type,(int16_t)((flags&1)?psx_mod_read_half(actor+0x32):0),bool(flags&1)});
        }
        hidden_table=table;hidden_count=count;
        for(auto entry:candidates) {
            if(entry.active) {
                uint32_t actor=psx_mod_read_word(entry.row+4),pos[3];
                for(unsigned j=0;j<3;++j)pos[j]=psx_mod_read_word(actor+4+4*j);
                if(!cheat_call(cpu,0x80098d70,entry.row))return false;
                for(unsigned j=0;j<3;++j)psx_mod_write_word(entry.row+8+4*j,pos[j]);
            }
            psx_mod_write_word(entry.row+20,psx_mod_read_word(entry.row+20)|16);
            hidden_enemies.push_back(entry);
        }
        monsters_hidden=true;input_notice("Monsters: Off");
    } else {
        for(auto entry:hidden_enemies) {
            if(psx_mod_read_word(entry.row)!=entry.type || psx_mod_read_word(entry.row+4))continue;
            psx_mod_write_word(entry.row+20,psx_mod_read_word(entry.row+20)&~16u);
            if(entry.active && !(psx_mod_read_word(entry.row+20)&6) && cheat_call(cpu,0x80098f3c,entry.row)) {
                auto actor=psx_mod_read_word(entry.row+4);
                if(guest_actor_ok(actor) && psx_mod_read_half(actor+0x2c)==entry.type)
                    psx_mod_write_half(actor+0x32,entry.health);
            }
        }
        hidden_enemies.clear();monsters_hidden=false;input_notice("Monsters: On");
    }
    return true;
}
// D08Q4: Duke3D god mode also keeps health and the jetpack full. Health rises
// to the player's own maximum (object type +0xc, the cap 80040498/80096cac
// use) but is never lowered, so Atomic Health keeps its original 2x ceiling.
// User request (2026-10-06): god mode also gives the jetpack, the way the
// original inventory cheat 8003d738 grants item 1 (owned bit only), and keeps
// it while on (god mode survives level travel and savestates that lose the
// pack); it is topped up to the live item capacity at 800c2716.
// Runs at the 8005a210 step-table entry and again from the 80058120 poll,
// after the mode-10 handler's drain, so the HUD never shows 99%.
static void god_mode_update() {
    if(!psx_mod_read_half(0x800c3cc6) || !player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1)return;
    const uint32_t types=psx_mod_read_word(0x800d2660),type=psx_mod_read_half(player+0x2c);
    if(type>=cheat_type_count || !cheat_ram(types,28*cheat_type_count))return;
    const int16_t most=(int16_t)psx_mod_read_half(types+28*type+0xc),health=(int16_t)psx_mod_read_half(player+0x32);
    if(health>0 && most>0 && health<most)psx_mod_write_half(player+0x32,(uint16_t)most);
    const int16_t fuel=(int16_t)psx_mod_read_half(0x800c2716);
    if(fuel>0 && !(psx_mod_read_half(player+0x358)&1))psx_mod_write_half(player+0x358,psx_mod_read_half(player+0x358)|1);
    if((psx_mod_read_half(player+0x358)&1) && fuel>0 && (int16_t)psx_mod_read_half(player+0x35a)<fuel)
        psx_mod_write_half(player+0x35a,(uint16_t)fuel);
}
// D08G3: the original upgrade bit (8003df40 resolves 7/8/9 to 28/29/27) on the
// six weapons the original upgrade mask +0x85f covers, bit i -> weapon
// 4,5,7,8,9,10 (8003f4d8, 8008328c). The mask is what bonus-level awards set
// and what saves, pickups and the restart loadout reapply, so upgrades persist
// and weapons not yet owned arrive upgraded. Nothing new is granted, but an
// owned 7/8/9 reads ammo from its resolved record, which is unowned and empty
// without dnstuff (the weapon then counts as empty and is skipped). Carry the
// base ammo over, capped at the resolved record's capacity (800c4594).
static void upgrade_weapons() {
    static constexpr unsigned upgradable[]={4,5,7,8,9,10};
    static constexpr unsigned resolved[][2]={{7,28},{8,29},{9,27}};
    for(unsigned id:upgradable)psx_mod_write_half(player+0x2c4+4*id,psx_mod_read_half(player+0x2c4+4*id)|8);
    for(auto [base,up]:resolved) {
        if(!(psx_mod_read_half(player+0x2c4+4*base)&1))continue;
        const int16_t most=(int16_t)psx_mod_read_half(0x800c4594+44*up),ammo=(int16_t)psx_mod_read_half(player+0x2c6+4*base);
        const int16_t carried=std::min(ammo,most);
        psx_mod_write_half(player+0x2c4+4*up,psx_mod_read_half(player+0x2c4+4*up)|1);
        if((int16_t)psx_mod_read_half(player+0x2c6+4*up)<carried)psx_mod_write_half(player+0x2c6+4*up,(uint16_t)carried);
    }
    psx_mod_write_byte(player+0x85f,psx_mod_read_byte(player+0x85f)|0x3f);
}
// D08G8: cheats work in every living player state (ground, air, swimming,
// jetpack flight, ladders, climbs, pushes, frozen). The ground movement lease
// is not required; the grants are plain record writes on the player
// (8003d7bc/8003d738/8003d840 change no pose, mode or held weapon). Refused
// only while dead (D08G9), in a scripted scene (+0x224 bit 0x20000000), outside
// captured single-player gameplay, or when the guest call cannot be made.
// D08G10: ready for a cheat from our pause menu: player_identity_ready's
// checks for a game that is paused.
static bool paused_identity_ready() {
    return input_modernized() && psx_mod_read_half(0x800bcbb0)==1 && psx_mod_read_half(0x800be568) &&
        psx_mod_read_word(camera+0xa4)==player && psx_mod_read_word(player+0x7d4)==camera && identity();
}
static const char* cheat_refusal(CPUState* cpu,bool from_console=false) {
    // D26N: a console cheat does not need the keyboard's capture (the mouse
    // may not have been captured again yet after a level change).
    if((!from_console && !input_snapshot(Context::Gameplay).active) || !(cheat_said?paused_identity_ready():player_identity_ready()) ||
       psx_mod_read_word(0x800c27bc)!=1)
        return "Cheat unavailable here";
    if((psx_mod_read_word(player)&2) || (int16_t)psx_mod_read_half(player+0x32)<=0)
        return "Cheat unavailable - Duke is dead";
    if(psx_mod_read_word(player+0x224)&0x20000000)return "Cheat unavailable during a scene";
    if(guest_busy || cpu->gpr[29]<0x801f4000 || cpu->gpr[29]>0x801ffff0 || g_precise_mode || g_ls_mode || g_psx_call_bail)
        return "Cheat unavailable - try again";
    return nullptr;
}
// D08G7: Duke3D's god-mode feel. Switching off flashes the screen red and, as
// Duke3D's player script does for a hit at full health (ifrnd 128), half the
// time Duke gives the short pain grunt: one of the two the original damage
// handler plays for an ordinary hit (0x800a4604: 0x2009 + rand % 2, via
// 0x8006b270 at Duke's position). No damage is dealt and no rumble; switching
// on shows neither. Host random, so the game's own random sequence is
// untouched.
// D39D: the flash is Duke3D's own, palfrom 32 32 0 0 (D39A, measured from
// dnkroz), on the present tint; SCREEN FLASHES scales it where it is drawn.
// D39G: Classic (no present tint) shows no flash; the D08G7 PS1 quads that
// drew it there were not smooth enough and are gone.
static void god_mode_off_feel(CPUState* cpu) {
    const bool classic=screen_flash_classic();
    if(!classic) screen_flash(32,32,0,0);
    static uint32_t seed=0x2d08a7u^(uint32_t)std::chrono::steady_clock::now().time_since_epoch().count();
    seed=seed*1103515245u+12345u;
    const uint32_t sound=((seed>>16)&0xff)<128?0x2009u+((seed>>24)&1):0;
    const bool played=sound && cheat_call(cpu,0x8006b270,sound,player+4);
    std::fprintf(stderr,"[TTK god] off: flash %s, pain %s\n",classic?"none (Classic)":flash_option_name(screen_flash_option()),!sound?"none":played?(sound==0x2009?"0x2009":"0x200a"):"refused");
}
static void damage_resolve();      // D39E (damage_flash.inc)
static int damage_frame_lost;
static void damage_test_hurt(CPUState* cpu);
static void frozen_tint_update();
static void powerup_tint_update();
// D39B/E: the screen flash's game frame (fade, hits, frozen blue). It runs at
// the entry of Duke's update 0x800412a4, which runs every game frame; this
// step-table entry (0x8005a210) does not while Duke is frozen, so the flash
// would stop there (D39E: no blue while frozen).
static void flash_frame(CPUState* cpu) {
    if(!input_modernized())return;
    screen_flash_update();   // D39B
    damage_resolve();        // D39E: a hit since the last frame
    damage_frame_lost=0;
    damage_test_hurt(cpu);
    powerup_tint_update();   // D36M: power-up tint
    frozen_tint_update();    // D39E: frozen blue
}
// D26D: Duke 3D's dnscotty: episode digit, then the level in two digits
// (01-05), 06 and 07 the episode's two challenge stages; the campaign's
// levels only (level_parse takes no hidden index). Travels as level does.
// As in Duke 3D (EDuke32 cheats.cpp), a number that names no level does
// nothing and says nothing. dead: from the death scene (Duke 3D warps there too).
static bool scotty_travel(bool dead) {
    const int warp=input_cheat_warp(),episode=warp/100,place=warp%100;
    if(warp<0 || place<1)return false;
    char code[16];
    if(place>=6)std::snprintf(code,sizeof code,"e%dc%d",episode,place-5);
    else std::snprintf(code,sizeof code,"e%dl%d",episode,place);
    const long index=level_parse(code);
    if(index<0)return false;
    if(const char* refusal=level_travel(index,false,dead)) {std::fprintf(stderr,"[TTK cheat] dnscotty%03d: %s\n",warp,refusal);return false;}
    return true;
}
// D08G9: on the death scene Duke's update does not run, so game_menu's death
// hook takes the cheats. dnkroz / dncornholio turn god mode on and the caller
// brings Duke back where he fell (Duke 3D); dnscotty travels (2); everything
// else stays refused.
int death_cheat_take() {
    const Cheat command=input_take_cheat();
    if(command==Cheat::None)return 0;
    if(command==Cheat::Scotty)return scotty_travel(true) ? 2 : 0;
    if(command==Cheat::Levels) {cheat_notice(level_select_toggle()?"LEVEL SELECT: ON":"LEVEL SELECT: OFF");return 0;}   // D08G10: the death list has it too
    if(command!=Cheat::God || !player_identity_ready()) {input_notice("Cheat unavailable - Duke is dead");return 0;}
    psx_mod_write_half(0x800c3cc6,1);
    input_notice("GOD MODE: ON");
    return 1;
}
static bool unlock_all(CPUState* cpu);   // D26O (unlock.inc)
// D08G10: a head size the original draws from (0x800c0bf4 Duke's, 0x800c0bf6
// the enemies'; 4096 is 1). The same cheat again puts the normal head back.
static void head_cheat(uint32_t at,uint16_t size,const char* on,const char* off) {
    const bool back=psx_mod_read_half(at)==size;
    psx_mod_write_half(at,back?4096:size);
    cheat_notice(back?off:on);
}
// D08G10: a power-up as its coin gives it: 6000 (20 s) in the player's timer.
static void power_cheat(unsigned at,const char* name) {psx_mod_write_half(player+at,6000);cheat_notice(name);}
static void cheat_run(CPUState* cpu,Cheat command,bool from_console);
static void cheats_update(CPUState* cpu) {
    god_mode_update();
    bool from_console=false;
    auto command=input_take_cheat(&from_console);
    if(command!=Cheat::None)cheat_run(cpu,command,from_console);
}
// D08G10: a pad code entered on our pause menu (game_menu.cpp, the pause
// dispatch): the same cheat, its confirmation returned for the menu.
void pad_cheat(CPUState* cpu,Cheat command,char* text,unsigned cap) {
    if(!text || !cap)return;
    text[0]=0;cheat_said=text;cheat_said_cap=cap;
    cheat_run(cpu,command,true);
    cheat_said=nullptr;
}
static void cheat_run(CPUState* cpu,Cheat command,bool from_console) {
    // D08G10: a menu switch, wherever Duke is.
    if(command==Cheat::Levels) {cheat_notice(level_select_toggle()?"LEVEL SELECT: ON":"LEVEL SELECT: OFF");return;}
    if(auto refusal=cheat_refusal(cpu,from_console)) {cheat_notice(refusal);return;}
    bool ok=true;
    switch(command) {
    case Cheat::Monsters: if(!toggle_monsters(cpu))cheat_notice("Enemy toggle unavailable");return;
    case Cheat::God:
        psx_mod_write_half(0x800c3cc6,!psx_mod_read_half(0x800c3cc6));
        god_mode_update();
        if(psx_mod_read_half(0x800c3cc6))cheat_notice("GOD MODE: ON");
        else {cheat_notice("GOD MODE: OFF");god_mode_off_feel(cpu);}
        return;
    case Cheat::Upgrade: upgrade_weapons();cheat_notice("Weapons Upgraded");return;
    case Cheat::Tlod: cheat_notice("Play Zaxtor's Oblivion!");return;
    case Cheat::Scotty: scotty_travel(false);return;   // D26D
    // D70: Duke 3D's map cheat: the level map shows the rooms not explored yet too.
    case Cheat::ShowMap: cheat_notice(input_automap_toggle_reveal()?"SHOW MAP: ON":"SHOW MAP: OFF");return;
    case Cheat::Unlock: if(!unlock_all(cpu))cheat_notice("Cheat unavailable - try again");return;   // D26O
    case Cheat::BigHead: head_cheat(0x800c0bf4,8192,"BIG HEAD DUKE","NORMAL HEAD DUKE");return;   // D08G10
    case Cheat::TinyHead: head_cheat(0x800c0bf4,2048,"TINY HEAD DUKE","NORMAL HEAD DUKE");return;
    case Cheat::BigEnemy: head_cheat(0x800c0bf6,8192,"BIG HEAD ENEMY","NORMAL HEAD ENEMY");return;
    case Cheat::TinyEnemy: head_cheat(0x800c0bf6,2048,"TINY HEAD ENEMY","NORMAL HEAD ENEMY");return;
    case Cheat::Invisible: power_cheat(0x89c,"INVISIBILITY");return;
    case Cheat::DoubleDuke: power_cheat(0x89e,"DOUBLE DUKE");return;
    case Cheat::Invincible: power_cheat(0x8a0,"INVULNERABILITY");return;
    case Cheat::Unlimited:
        psx_mod_write_half(0x800c3cc4,!psx_mod_read_half(0x800c3cc4));
        cheat_notice(psx_mod_read_half(0x800c3cc4)?"Unlimited ammo ON":"Unlimited ammo OFF");return;
    case Cheat::Stuff: case Cheat::Weapons: ok=original_call(cpu,0x8003d7bc,0);break;
    default:break;
    }
    if(ok && (command==Cheat::Stuff || command==Cheat::Inventory || command==Cheat::Items)) {
        ok=original_call(cpu,0x8003d738,0);
        // D08G4: running steroids stop and a full dose is held; full armor,
        // as the original full armor pickup sets it (0x80082470: below 10000,
        // +0x234 = 10000; the status bar shows /100).
        if(ok) {
            steroids_cheat_grant();
            if((int16_t)psx_mod_read_half(player+0x234)<10000) psx_mod_write_half(player+0x234,10000);
        }
    }
    if(ok && (command==Cheat::Stuff || command==Cheat::Keys || command==Cheat::Items)) {
        // D60: the original key grant (0x8003d840) sets bit 0 on every mission
        // item 6..16, used ones too, which handed a jewel already in the
        // FAMILY JEWELS wheel back (its socket then lost its color, and it
        // could go in twice). An item used up at its lock (D08A19) stays used.
        // D08A49: and it gives only the mission items this level can give
        // (the D08A48 scan): GOLD AND GUNS names a Skeleton Key (item 6) no
        // pickup gives and no lock takes, and the grant made it "found". An
        // item the level cannot give keeps its flag and amount as they were
        // (one Duke already holds stays held). The scan is run now (a cheat
        // typed in the first half second of a level or after a load); if
        // it cannot finish (a pointer failed its checks) the grant stays as
        // the original.
        uint16_t before[17]{},amount_before[17]{};
        for(unsigned i=6;i<17;++i) {
            before[i]=psx_mod_read_half(player+0x354+4*i);
            amount_before[i]=psx_mod_read_half(player+0x356+4*i);
        }
        const unsigned level=psx_mod_read_word(0x800be570);
        givable_scan_tick=29;mission_givable_scan();   // the next call scans
        const bool known=givable_scan_level==level && givable_scan_loads==psx_mod_savestate_loads() && givable_scan_ready;
        const uint32_t givable=givable_scan_items;
        ok=original_call(cpu,0x8003d840,0);
        unsigned withheld=0;
        for(unsigned i=6;i<17;++i) {
            // D60: a used item stays used; D22H3: a crystal seen in the machine stays there.
            if(!(before[i]&1) && (before[i]&(mission_used_bit|mission_seen_bit))) {psx_mod_write_half(player+0x354+4*i,before[i]);continue;}
            if(known && input_modernized() && !((givable>>i)&1) && !(before[i]&1)) {
                psx_mod_write_half(player+0x354+4*i,before[i]);psx_mod_write_half(player+0x356+4*i,amount_before[i]);
                withheld|=1u<<i;
            }
        }
        mission_found_mask=mission_found_now();   // D22H3C: handed over, not picked up: the mission inventory stays shut
        if(withheld || std::getenv("DNTTK_CHEAT_TRACE"))
            std::fprintf(stderr,"[TTK cheat] level %u key grant: givable %05x, withheld %05x (scan %s)\n",level,givable,withheld,known?"ready":"not ready");
    }
    if(command==Cheat::Ammo)for(unsigned i=0;i<36;++i)
        if(psx_mod_read_half(player+0x2c4+4*i)&1)psx_mod_write_half(player+0x2c6+4*i,psx_mod_read_half(0x800c4594+44*i));
    if(command==Cheat::Health)psx_mod_write_half(player+0x32,10000);
    if(command==Cheat::Hyper) {
        psx_mod_write_half(player+0x364,psx_mod_read_half(player+0x364)|2);
        psx_mod_write_half(player+0x366,psx_mod_read_half(0x800c2722));
    }
    const char* message=command==Cheat::Stuff?"Giving Everything!":command==Cheat::Weapons?"Got All Weapons/Ammo":
        command==Cheat::Inventory?"Got All Inventory":command==Cheat::Items?"Giving Everything!":command==Cheat::Keys?"Got All Keys":
        command==Cheat::Ammo?"Owned weapon ammo refilled":command==Cheat::Hyper?"Steroids":"Health restored";
    cheat_notice(ok?message:"Cheat could not complete");
}
