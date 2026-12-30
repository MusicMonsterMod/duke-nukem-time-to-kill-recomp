// D77 FREEZETHROWER (Modernized, DNTTK_FREEZETHROWER): DUKE 3D (the
// default) gives the Freezer EDuke32's rules; ORIGINAL keeps the game's own.
// Sources: EDuke32 and the Duke 3D 1.5 CONs (note 729), this game's handlers.
//
// The original: every hit goes through the damage table 0x800c5ecc by the
// victim's class byte +0x16 (1 objects and turrets 0x800a2e30, 2 Duke
// 0x800a40a8, 3 enemies 0x800a39a0, 4 NPCs 0x800a47bc, 6 flyers 0x800a383c).
// Damage type 7 (projectile row 13) takes no health at first: that hit sets
// 0x20000 (frozen) and a timer +0x214 (ms; 8000, Duke 3000). More ice takes its
// 650; any other hit on a frozen enemy sets its health to 0 and shatters it, and
// so does Duke's touch: 0x800411b8 sends type 10, amount 1, to what he stands
// against. A round that meets a living body bounces off it (row flag 0x800).
//
// DUKE 3D: an ice shot takes health, 20 to 27 of 100 on Duke's scale, halved
// by each wall or floor it bounced off. The hit that takes the last of it
// freezes instead of killing. Frozen: 4.6 s, further ice does nothing, any
// other hit shatters, a touch does nothing, and Duke kicks by himself when he
// faces a frozen enemy within reach. Thawed: 1 health. Duke's own the same.
// A round ends on the body it hits: it only bounces off walls and floors.
// An enemy keeps its own health, and one shot takes the share of it that it
// takes in Duke 3D (freezer_kind), so it freezes after the same shots.
//
// The handlers are always reached through the table, so a native body on the
// D17BF10 table sees each hit first and declines what it does not change:
// kills, drops, counts and scripts stay the original's code. The host only
// writes health and the timer. Nothing here is saved: frozen, timer and
// health are the game's own memory.
uint32_t round_generation(uint32_t rec);   // native_pose.cpp
static bool freezer_duke3d() {
    const char* v=ttk_live_env("DNTTK_FREEZETHROWER");
    return input_modernized() && (!v || std::strcmp(v,"original"));
}
static const DistanceGuard freezer_guards[]={
    {0x800a39a0,0x3e4,"4ef415600c819854bd5b6d181c40df822797ea0d1ba016ce4bb6a945ee948c7e"},
    {0x800a40a8,0x714,"ddf5d91011d7c097e4b4a10119ba4c851deb74a8994b6e0c8857f9fb92d37906"},
    {0x800a383c,0x164,"e2c94f869012769e771085a83feb04cc589c7e8c0e09ed525be2b8f7c57a7df5"},
    {0x800a47bc,0xd4,"81b6734744f564fd05001cdb1261ea53134a95f443a1d87c779b8e72f39efbc0"},
    {0x800a2e30,0x27c,"20f8d3f5ee9609272a867a78a4f1abbea959d2b6e4edb139aff927800ea63e34"},
    {0x800411b8,0xec,"ecdb24257bebeddf082df00b952cab648dee2e09cadfddde8f8a8a00929fa4d5"},
    {0x800c598c,0x540,"4beee4da47d8916826751cc591cb1ab6a2dd4d1aee8ee0bdcf881f6f8e81596c"},
    {0x8006f7a8,0xae0,"cce70dd886ba25cefa245b70f5c99dbc5bc3dc2d3f16f80d9beb38f9295f7ebf"},
    {0x8006ed5c,0x29c,"7803af7c29ce731492d4f79c0ef4e3c762587d5b3cf22bdc6cdac9f24f0429c0"},
};
static std::array<std::vector<uint32_t>,9> freezer_words;
static constexpr uint32_t freezer_enemy_handler=0x800a39a0,freezer_duke_handler=0x800a40a8,freezer_npc_handler=0x800a47bc,freezer_object_handler=0x800a2e30;
static constexpr uint32_t freezer_resist=0x800c598c,frozen_bit=0x20000,freezer_shard_fx=0x8006d6ac;
static constexpr int freezer_type=7,freezer_kick_type=10,freezer_thaw_ms=4600;   // THAWTIME 138 at 30 a second
static constexpr int freezer_unit=100;              // Duke's 10000 is Duke 3D's 100
static constexpr int freezer_hold=0x7000;           // the health a victim is lent while the original judges a hit
static constexpr unsigned freezer_wall_ra[2]={0x8006fa74,0x8006fbec};   // 0x8006f1b8 for a wall and a floor
// Build units to this game's, by Duke's height (1040 and 643, note 631).
static constexpr double freezer_scale=1040.0/643;
static constexpr double freezer_kick_range=980*freezer_scale;     // FROZENQUICKKICKDIST
static constexpr double freezer_knee_range=1024*freezer_scale;    // KNEE's reach
static constexpr double freezer_eye_drop=160*freezer_scale;       // A_FindPlayer adds eye - 28 z units
// Third person shows the foot: it reaches about 480 from the pelvis, so it
// meets a frozen body up to about 720 from Duke's (he stands against one at
// about 590). There the kick starts at that distance plus what he closes in the
// 138 ms to the strike, and hits no farther than the foot could look to.
static constexpr double freezer_foot_range=720,freezer_foot_miss=200,freezer_foot_height=500,freezer_strike_ms=138;
static constexpr double freezer_facing=0.92387953251128674;       // cos 22.5: pfacing, 128 of 2048 either side

static PSX_RL uint64_t freezer_hits,freezer_freezes,freezer_ignored,freezer_touches,freezer_shatters,freezer_kicks,freezer_duke_hits,freezer_duke_freezes,freezer_thaws;
PSX_RL_COPY(freezer_hits) PSX_RL_COPY(freezer_freezes) PSX_RL_COPY(freezer_ignored) PSX_RL_COPY(freezer_touches) PSX_RL_COPY(freezer_shatters)
PSX_RL_COPY(freezer_kicks) PSX_RL_COPY(freezer_duke_hits) PSX_RL_COPY(freezer_duke_freezes) PSX_RL_COPY(freezer_thaws)
static PSX_RL bool freezer_inside;        // the original handler runs for us: no second look
PSX_RL_COPY(freezer_inside)
static PSX_RL bool freezer_duke_was;      // Duke was frozen at the last update
PSX_RL_COPY(freezer_duke_was)
struct FreezerClock {uint32_t actor;int32_t timer;};
static PSX_RL_OBJ FreezerClock freezer_clocks[16];   // the timers of the frozen, as the last update left them
PSX_RL_COPY(freezer_clocks)
static PSX_RL uint32_t freezer_random=0x2545f491u;   // our own sequence: the game's is never drawn
PSX_RL_COPY(freezer_random)
struct FreezerBounce {uint32_t generation;uint32_t count;};
static PSX_RL_OBJ FreezerBounce freezer_bounces[96];
PSX_RL_COPY(freezer_bounces)

// How the ice treats an enemy type: freezes at 0, takes damage but dies in the
// ordinary way (machines and the three level bosses, whose Duke 3D
// counterparts never freeze), or nothing (the original's own choice).
enum class FreezerRule {none,freeze,damage};
struct FreezerKind {FreezerRule rule;int strength;};   // strength: its counterpart's health in USER.CON
static FreezerKind freezer_kind(unsigned type,unsigned resistance,bool npc) {
    switch(type) {
    case 61: case 62: case 901: return {FreezerRule::damage,4500};   // level bosses: BOSS1-3, which spritepal 0 never freezes
    case 204: return {FreezerRule::damage,40};                       // turret: ROTATEGUN
    case 621: case 622: case 623: return {FreezerRule::damage,150};  // robots that drive around: DRONE
    case 540: case 579: case 605: return {FreezerRule::none,0};      // explosives only, or not at all: this game's design
    case 42: case 50: case 849: case 1057:                           // the Necros, this game's Octabrain
    case 44: case 847: case 848: return {FreezerRule::freeze,175};   // flyers: Octabrain
    default: break;
    }
    if(npc) return {FreezerRule::freeze,20};                         // bystanders: FEM1 and kin (TOUGH)
    if(resistance>=16 || !psx_mod_read_half(freezer_resist+4*(21*resistance+freezer_type))) return {FreezerRule::none,0};
    return {FreezerRule::freeze,100};                                // pig cops, lizards and kin: PIGCOP, LIZMAN
}
static int freezer_roll() {
    freezer_random^=freezer_random<<13;freezer_random^=freezer_random>>17;freezer_random^=freezer_random<<5;
    return 20+int((freezer_random>>11)&7);
}
// The share of a full health that one shot takes, at least 1.
static int freezer_loss(int full,int strength,int roll,unsigned bounces) {
    roll>>=std::min(bounces,5u);
    return strength>0 ? std::max(1,int((int64_t(full)*roll+strength/2)/strength)) : 0;
}
// A round meets a wall or a floor (0x8006f1b8, before the original turns it).
static void freezer_bounce(CPUState* cpu) {
    const uint32_t p=cpu->gpr[4],ra=cpu->gpr[31];
    if((ra!=freezer_wall_ra[0] && ra!=freezer_wall_ra[1]) || p<0x800da978u || p>=0x800dcd78u || (p-0x800da978u)%0x60u || psx_mod_read_byte(p+0x30)!=13) return;
    FreezerBounce& b=freezer_bounces[(p-0x800da978u)/0x60u];
    const uint32_t g=round_generation(p);
    if(b.generation!=g) b={g,0};
    ++b.count;
}
// A round leaves its shooter alone until it has bounced. The mover clears the
// owner of an ice round for its collision query, so at arm's length half of
// Duke's shots met Duke. At the entry of the query's sweep over the actors
// (0x8006dd2c) a1 is the actor to pass over, and the owner is the s0 that
// 0x8006ed5c, whose frame this is, saved.
static void freezer_sweep(CPUState* cpu) {
    const uint32_t p=cpu->gpr[4];
    if(cpu->gpr[31]!=0x8006efc0u || cpu->gpr[5] || p<0x800da978u || p>=0x800dcd78u || (p-0x800da978u)%0x60u || psx_mod_read_byte(p+0x30)!=13) return;
    if(!freezer_duke3d() || !code_identity(freezer_guards,freezer_words)) return;
    const FreezerBounce& b=freezer_bounces[(p-0x800da978u)/0x60u];
    if(b.count && b.generation==round_generation(p)) return;
    const uint32_t owner=psx_mod_read_word(cpu->gpr[29]+0x40);
    if(guest_actor_ok(owner)) cpu->gpr[5]=owner;
}
static unsigned freezer_bounced(const CPUState* cpu) {
    const uint32_t p=cpu->gpr[17];
    if(cpu->gpr[31]!=0x8006febcu || p<0x800da978u || p>=0x800dcd78u || (p-0x800da978u)%0x60u) return 0;
    const FreezerBounce& b=freezer_bounces[(p-0x800da978u)/0x60u];
    return b.generation==round_generation(p) ? b.count : 0;
}
// The round ends on this body. Its mover (0x8006f7a8, whose frame this is) ends
// it after the handler when bit 0x40 of its collision flags is set, by its own
// routine 0x8006cee0; nothing else reads them from here on.
static void freezer_end_round(const CPUState* c) {
    const uint32_t p=c->gpr[17];
    if(c->gpr[31]!=0x8006febcu || p<0x800da978u || p>=0x800dcd78u || (p-0x800da978u)%0x60u || psx_mod_read_byte(p+0x30)!=13) return;
    psx_mod_write_word(c->gpr[29]+0x30,psx_mod_read_word(c->gpr[29]+0x30)|0x40);
}
static int freezer_finish(CPUState* c,uint32_t result) {c->gpr[2]=result;c->pc=c->gpr[31];return 1;}
// The original handler, on the caller's own stack and return address.
struct FreezerCall {uint32_t arg[4],stack[4],ra,sp;};
static FreezerCall freezer_save(const CPUState* c) {
    FreezerCall s{};
    for(int i=0;i<4;++i) {s.arg[i]=c->gpr[4+i];s.stack[i]=psx_mod_read_word(c->gpr[29]+0x10+4*i);}
    s.ra=c->gpr[31];s.sp=c->gpr[29];return s;
}
static uint32_t freezer_original(CPUState* c,const FreezerCall& s,uint32_t handler,uint32_t type,uint32_t amount) {
    c->gpr[4]=s.arg[0];c->gpr[5]=s.arg[1];c->gpr[6]=amount;c->gpr[7]=type;c->gpr[29]=s.sp;c->gpr[31]=s.ra;
    for(int i=0;i<4;++i) psx_mod_write_word(s.sp+0x10+4*i,s.stack[i]);
    freezer_inside=true;psx_mod_host_call_begin();
    psx_dispatch_call(c,handler,s.ra);
    psx_mod_host_call_end();freezer_inside=false;
    c->gpr[31]=s.ra;
    return c->gpr[2];
}
static bool freezer_trace() {static const bool v=[]{const char* t=std::getenv("DNTTK_FREEZER_TRACE");return t && t[0]=='1';}();return v;}
// The flyers' controllers go on flying while frozen (the original shatters them
// at once, so it never shows). While frozen they have the game's empty class 0
// handler, as its sleeping enemies do; their class comes back from the type
// table, so a save made meanwhile thaws them too.
static bool freezer_flyer(unsigned type) {return type==44 || type==847 || type==848;}
static void freezer_wake_class(uint32_t a) {
    const uint32_t types=psx_mod_read_word(0x800d2660);
    const unsigned type=psx_mod_read_half(a+0x2c);
    if(freezer_flyer(type) && !psx_mod_read_byte(a+0x15) && types>=0x80010000u && types<=0x801f0000u) psx_mod_write_byte(a+0x15,psx_mod_read_byte(types+28*type+6));
}
static int freezer_enemy(CPUState* c,uint32_t handler) {
    if(freezer_inside || !freezer_duke3d() || c->write_word!=psx_write_word) return 0;
    const uint32_t a=c->gpr[4],type=c->gpr[7],ra=c->gpr[31];
    if(!guest_actor_ok(a)) return 0;
    const uint32_t flags=psx_mod_read_word(a);
    const bool frozen=flags&frozen_bit;
    if(frozen && !(flags&2) && type==(uint32_t)freezer_kick_type && (ra==0x80041228u || ra==0x80041294u)) {
        if(freezer_trace() && !(freezer_touches%30)) std::fprintf(stderr,"[TTK freezer] touch %08x\n",a);
        ++freezer_touches;return freezer_finish(c,0);      // Duke's touch
    }
    if(type!=(uint32_t)freezer_type) {
        if(frozen && !(flags&2)) {++freezer_shatters;freezer_wake_class(a);}
        return 0;
    }
    if((flags&2) || !code_identity(freezer_guards,freezer_words)) return 0;
    freezer_end_round(c);
    if(flags&0x10000) return 0;
    if(frozen) {++freezer_ignored;return freezer_finish(c,0);}
    const uint32_t from=psx_mod_read_word(c->gpr[29]+0x10),types=psx_mod_read_word(0x800d2660);
    const unsigned id=psx_mod_read_half(a+0x2c);
    if(from==a || types<0x80010000u || types>0x801f0000u || id>=4096) return 0;
    if((handler&0x1fffffffu)==(freezer_npc_handler&0x1fffffffu) && from!=player) return 0;
    const FreezerKind kind=freezer_kind(id,psx_mod_read_byte(types+28*id+0x18),psx_mod_read_byte(types+28*id+6)==8);
    const bool object=(handler&0x1fffffffu)==(freezer_object_handler&0x1fffffffu);
    if(kind.rule==FreezerRule::none || (object && kind.rule!=FreezerRule::damage)) return 0;
    const int health=psx_mod_read_half(a+0x32),full=psx_mod_read_half(types+28*id+0xc);
    if(!health || !full) return 0;
    const unsigned bounces=freezer_bounced(c);
    const int loss=freezer_loss(full,kind.strength,freezer_roll(),bounces);
    const FreezerCall s=freezer_save(c);
    uint32_t result=0;
    if(health>loss) {
        // The original judges the hit (who may hurt whom, pain, Duke's hit
        // count) on a lent health; type 14 wounds everything that ice may.
        psx_mod_write_half(a+0x32,freezer_hold);
        freezer_original(c,s,object?freezer_object_handler:freezer_enemy_handler,14,4000);
        const bool taken=psx_mod_read_half(a+0x32)<freezer_hold;
        psx_mod_write_half(a+0x32,(uint16_t)(taken?health-loss:health));
        if(taken) ++freezer_hits;
        if(s.arg[1]>=0x80000000u) {   // the original ice spark (0x800a2d8c)
            const uint32_t shade=std::min<uint32_t>(0x80,psx_mod_read_byte(a+0x1b));
            c->gpr[4]=6;c->gpr[5]=s.arg[1];c->gpr[6]=shade;c->gpr[7]=freezer_random&7;c->gpr[31]=s.ra;
            freezer_inside=true;psx_mod_host_call_begin();psx_dispatch_call(c,freezer_shard_fx,s.ra);psx_mod_host_call_end();freezer_inside=false;
        }
    } else if(kind.rule==FreezerRule::freeze) {
        // Straight to the enemy handler: 0x800a383c would shatter it at once.
        freezer_original(c,s,freezer_enemy_handler,freezer_type,s.arg[2]);
        if(psx_mod_read_word(a)&frozen_bit) {
            psx_mod_write_half(a+0x32,1);psx_mod_write_word(a+0x214,freezer_thaw_ms);++freezer_freezes;
            if(freezer_flyer(id)) psx_mod_write_byte(a+0x15,0);
        }
    } else {
        psx_mod_write_half(a+0x32,1);
        result=freezer_original(c,s,handler|0x80000000u,2,20000);   // an ordinary death
        if(!(psx_mod_read_word(a)&2)) psx_mod_write_half(a+0x32,(uint16_t)health);
    }
    if(freezer_trace()) std::fprintf(stderr,"[TTK freezer] %08x id %u health %d of %d loss %d bounces %u -> %d%s\n",a,id,health,full,loss,bounces,psx_mod_read_half(a+0x32),(psx_mod_read_word(a)&frozen_bit)?" frozen":"");
    c->gpr[31]=s.ra;c->gpr[29]=s.sp;
    return freezer_finish(c,result);
}
// The handler scales Duke's damage by the difficulty (0x800c3d7c) before his
// armor; Duke 3D does not, so the amount is raised by what that takes.
static int freezer_undo_difficulty(int amount) {
    switch((int16_t)psx_mod_read_half(0x800c3d7c)) {
    case 0: return (amount*100+21)/42;
    case 1: return (amount*100+37)/75;
    case 3: return (amount*100+53)/106;
    default: return amount;
    }
}
static int freezer_duke(CPUState* c,uint32_t) {
    if(freezer_inside || !freezer_duke3d() || c->write_word!=psx_write_word || c->gpr[4]!=player || !player_identity_ready()) return 0;
    const uint32_t flags=psx_mod_read_word(player),type=c->gpr[7];
    if(type==(uint32_t)freezer_type && code_identity(freezer_guards,freezer_words)) freezer_end_round(c);
    const int health=(int16_t)psx_mod_read_half(player+0x32);
    if((flags&0x20000002u) || health<=0 || !code_identity(freezer_guards,freezer_words)) return 0;
    if(flags&frozen_bit) {
        if(type==(uint32_t)freezer_type) {++freezer_ignored;return freezer_finish(c,0);}
        if((int32_t)c->gpr[6]<=0) return 0;
        // Any other hit shatters him, armor or not; god mode still refuses it.
        const FreezerCall s=freezer_save(c);
        const uint16_t armor=psx_mod_read_half(player+0x234);
        psx_mod_write_half(player+0x234,0);
        const uint32_t result=freezer_original(c,s,freezer_duke_handler,type,std::max<uint32_t>(s.arg[2],20000));
        if((int16_t)psx_mod_read_half(player+0x32)>0) psx_mod_write_half(player+0x234,armor);
        else ++freezer_shatters;
        c->gpr[31]=s.ra;c->gpr[29]=s.sp;
        return freezer_finish(c,result);
    }
    if(type!=(uint32_t)freezer_type) return 0;
    const unsigned bounces=freezer_bounced(c);
    const int amount=(freezer_roll()*freezer_unit)>>std::min(bounces,5u);
    const FreezerCall s=freezer_save(c);
    psx_mod_write_half(player+0x32,freezer_hold);
    freezer_original(c,s,freezer_duke_handler,14,(uint32_t)freezer_undo_difficulty(amount));   // armor, god mode, coins, pain
    const int loss=freezer_hold-(int16_t)psx_mod_read_half(player+0x32);
    psx_mod_write_half(player+0x32,(uint16_t)std::max(1,health-loss));
    if(damage_hit.pending) damage_hit.health=(int16_t)health;    // the flash reads what he really lost
    if(loss>0) ++freezer_duke_hits;
    if(loss>=health) {
        freezer_original(c,s,freezer_duke_handler,freezer_type,s.arg[2]);
        if(psx_mod_read_word(player)&frozen_bit) {psx_mod_write_word(player+0x214,freezer_thaw_ms);++freezer_duke_freezes;}
    }
    if(freezer_trace()) std::fprintf(stderr,"[TTK freezer] Duke health %d amount %d loss %d bounces %u -> %d%s\n",health,amount,loss,bounces,(int16_t)psx_mod_read_half(player+0x32),(psx_mod_read_word(player)&frozen_bit)?" frozen":"");
    c->gpr[31]=s.ra;c->gpr[29]=s.sp;
    return freezer_finish(c,0);
}
static void freezer_register() {
    for(uint32_t a:{freezer_enemy_handler,0x800a383cu,freezer_npc_handler,freezer_object_handler})
        if(!dirty_ram_register_native_function(a,freezer_enemy)) std::fprintf(stderr,"ttk: freezethrower %08x refused\n",a);
    if(!dirty_ram_register_native_function(freezer_duke_handler,freezer_duke)) std::fprintf(stderr,"ttk: freezethrower %08x refused\n",freezer_duke_handler);
}
// EDuke32's freezer auto aim passes over a frozen enemy (player.cpp).
bool freezer_aim_skips(uint32_t actor) {
    return freezer_duke3d() && psx_mod_read_byte(player+0x3b8)==2 && psx_mod_read_byte(player+0x3b9)==11 && (psx_mod_read_word(actor)&frozen_bit);
}
template<class F> static void freezer_each_actor(F f) {
    const uint32_t rooms=psx_mod_read_word(0x800da454),count=psx_mod_read_word(0x800da47c);
    if(rooms<0x80010000u || rooms>0x801f0000u || count>256) return;
    for(uint32_t r=0;r<count;++r) {
        uint32_t node=psx_mod_read_word(rooms+88*r+0x4c);
        for(unsigned i=0;node && i<256;++i) {
            if(node<0x80010000u || node>0x801ffff0u || (node&3)) break;
            const uint32_t a=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            if(guest_actor_ok(a) && a!=player) f(a);
        }
    }
}
// EDuke32's distance from Duke to a sprite (Manhattan, eye height included),
// in this game's units, and pfacing by Duke's heading: the view's in first
// person, the body's in third.
// Duke 3D measures the height between the feet; here the bodies' roots lie up to
// a quarter of a body apart on level ground (a pig cop's 160 to 180 below
// Duke's), which is taken as level.
static constexpr double freezer_root_spread=250;
static double freezer_distance(const double* d) {
    const double rise=std::copysign(std::max(0.0,std::abs(d[1])-freezer_root_spread),d[1]);
    return std::abs(d[0])+std::abs(d[2])+std::abs(-rise-freezer_eye_drop);
}
static bool freezer_faces(double fx,double fz,double dx,double dz) {
    const double n=std::hypot(fx,fz)*std::hypot(dx,dz);
    return n<1 || fx*dx+fz*dz>freezer_facing*n;
}
// The frozen enemy a kick is for: faced, within range, nothing but it between.
static PSX_RL double freezer_step[2];   // Duke's move in the last update, a millisecond of it
PSX_RL_COPY(freezer_step)
static PSX_RL double freezer_at[2];     // where he was
PSX_RL_COPY(freezer_at)
static uint32_t freezer_target(CPUState* cpu,double range,double* point) {
    if(!freezer_duke3d()) return 0;
    double fx,fz;const bool eye=fp_blend>=0.5;
    if(eye) {fx=(int16_t)psx_mod_read_half(camera+12);fz=(int16_t)psx_mod_read_half(camera+16);}
    else {double f[3];tp_kick_heading(f);fx=f[0];fz=f[2];}
    double at[3];for(int i=0;i<3;++i) at[i]=(int32_t)psx_mod_read_word(player+4+4*i);
    uint32_t best=0;double nearest=range;
    freezer_each_actor([&](uint32_t a) {
        const uint32_t flags=psx_mod_read_word(a);
        const unsigned kind=psx_mod_read_byte(a+0x16);
        if(!(flags&frozen_bit) || (flags&2) || !psx_mod_read_half(a+0x32) || (kind!=3 && kind!=4 && kind!=6)) return;
        double d[3];for(int i=0;i<3;++i) d[i]=(int32_t)psx_mod_read_word(a+4+4*i)-at[i];
        const double far_=freezer_distance(d);
        if(far_>=nearest || !freezer_faces(fx,fz,d[0],d[2])) return;
        if(!eye) {
            const double flat=std::hypot(d[0],d[2]);
            const double closing=point||flat<1 ? freezer_foot_miss : std::clamp((freezer_step[0]*d[0]+freezer_step[1]*d[2])/flat*freezer_strike_ms,0.0,freezer_foot_miss);
            if(flat>freezer_foot_range+closing || std::abs(d[1])>freezer_foot_height) return;
        }
        nearest=far_;best=a;
    });
    if(!best) return 0;
    double body[3],hit[3];int kind=0;
    for(int i=0;i<3;++i) body[i]=(int32_t)psx_mod_read_word(best+0xec+4*i);
    if(view_segment_query(cpu,at,body,hit,kind) && kind==1) {            // a wall between
        if(freezer_trace()) std::fprintf(stderr,"[TTK freezer] blocked %08x at %.0f: duke %.0f %.0f %.0f body %.0f %.0f %.0f hit %.0f %.0f %.0f\n",best,nearest,at[0],at[1],at[2],body[0],body[1],body[2],hit[0],hit[1],hit[2]);
        return 0;
    }
    if(point) std::copy(body,body+3,point);
    return best;
}
static bool freezer_kick_point(CPUState* cpu,double* point) {return freezer_target(cpu,freezer_knee_range,point)!=0;}
// The controllers of the walkers and the NPCs run the timer down (13653 x the
// frame's delta >> 12, a millisecond each) and thaw; the flyers and the vest
// pig have no such code, since in the original they never thaw. A timer that
// stood still since the last update is run down here, and thawed as those do.
static void freezer_thaw_clock() {
    FreezerClock now[16]{};int n=0;
    const int32_t step=int32_t((13653*int64_t(int32_t(psx_mod_read_word(0x800d21fc))))>>12);
    freezer_each_actor([&](uint32_t a) {
        const uint32_t flags=psx_mod_read_word(a);
        const unsigned kind=psx_mod_read_byte(a+0x16);
        if(!(flags&frozen_bit) || (flags&2) || n>=16 || (kind!=3 && kind!=4 && kind!=6)) return;
        for(int i=0;i<n;++i) if(now[i].actor==a) return;
        int32_t timer=(int32_t)psx_mod_read_word(a+0x214);
        for(const FreezerClock& c:freezer_clocks) if(c.actor==a && c.timer==timer) {
            timer=std::max(0,timer-step);psx_mod_write_word(a+0x214,(uint32_t)timer);
            if(!timer) {psx_mod_write_word(a,flags&~0x22000u);freezer_wake_class(a);return;}
            if(!(flags&0x2000)) {psx_mod_write_word(a,flags|0x2000);psx_mod_write_byte(a+0x1b,0xff);}   // their ice look
            break;
        }
        now[n++]={a,timer};
    });
    std::copy(now,now+16,freezer_clocks);
}
// On his feet, in a jump or a fall: not climbing, hanging, swimming, flying,
// pushing or in a scene.
static bool freezer_can_kick() {
    if(psx_mod_read_half(0x800bcbb0)!=1 || !player_identity_ready() || (psx_mod_read_word(player)&0x20020002u) || (int16_t)psx_mod_read_half(player+0x32)<=0) return false;
    if(jetpack_camera_only() || push_state_early() || mantle_state_early() || ladder_mount_early() || climb_state_early()) return false;
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    return mode==0 || mode==9;
}
// Every game frame (the entry of Duke's update 0x800412a4, which runs while he
// is frozen too): the thaws, and how fast he moves.
static void freezer_tick() {
    if(!player_identity_ready()) return;
    if(!freezer_duke3d()) {freezer_duke_was=false;return;}
    const bool frozen=psx_mod_read_word(player)&frozen_bit;
    if(freezer_duke_was && !frozen && !(psx_mod_read_word(player)&2)) {
        // Thawed with Duke 3D's 1 of 100.
        const int health=(int16_t)psx_mod_read_half(player+0x32);
        if(health>0 && health<freezer_unit) psx_mod_write_half(player+0x32,freezer_unit);
        ++freezer_thaws;
    }
    freezer_duke_was=frozen;
    freezer_thaw_clock();
    {
        const double x=(int32_t)psx_mod_read_word(player+4),z=(int32_t)psx_mod_read_word(player+12);
        const double ms=std::max(1.0,(int32_t)psx_mod_read_word(0x800d21fc)*10.0/3);
        const bool jumped=std::hypot(x-freezer_at[0],z-freezer_at[1])>400;     // a load or a teleport
        freezer_step[0]=jumped?0:(x-freezer_at[0])/ms;freezer_step[1]=jumped?0:(z-freezer_at[1])/ms;
        freezer_at[0]=x;freezer_at[1]=z;
    }
}
// Once per player step, before the kicks' own: his kick at a frozen enemy.
static void freezer_update(CPUState* cpu) {
    if(!freezer_duke3d()) {freezer_kick_live=false;return;}
    if(kick_active || tp_active) return;
    freezer_kick_live=false;
    static const bool off=[]{const char* v=std::getenv("DNTTK_FREEZER_KICK");return v && v[0]=='0';}();   // developer
    if(off || !freezer_can_kick()) return;
    const uint32_t target=freezer_target(cpu,freezer_kick_range,nullptr);
    if(!target) return;
    freezer_kick_live=true;      // with KICK on ORIGINAL too: the weapon must stay up
    if(kick_request(false) || tp_kick_request(false)) {
        ++freezer_kicks;
        if(freezer_trace()) std::fprintf(stderr,"[TTK freezer] kick at %08x from %.0f\n",target,std::hypot(double((int32_t)psx_mod_read_word(target+4))-(int32_t)psx_mod_read_word(player+4),double((int32_t)psx_mod_read_word(target+12))-(int32_t)psx_mod_read_word(player+12)));
    }
    else freezer_kick_live=false;
}
// Developer (DNTTK_TEST_INPUT strike=type,amount,id): one hit by Duke on the
// nearest living actor of that type, through its own handler in the table.
static std::atomic<uint64_t> freezer_strike{0};
void freezer_test_strike(int type,int amount,int id) {
    freezer_strike.store(1ull<<63|(uint64_t)std::clamp(type,0,255)<<40|(uint64_t)std::clamp(amount,0,0xffff)<<16|(uint64_t)std::clamp(id,0,0xffff));
}
static void freezer_strike_update(CPUState* cpu) {
    const uint64_t q=freezer_strike.exchange(0);
    if(!q || !player_identity_ready()) return;
    const unsigned id=unsigned(q&0xffff);uint32_t best=0;double nearest=1e30;
    freezer_each_actor([&](uint32_t a) {
        if(psx_mod_read_half(a+0x2c)!=id || (psx_mod_read_word(a)&2)) return;
        double d=0;for(int i=0;i<3;++i) {const double v=(int32_t)psx_mod_read_word(a+4+4*i)-(double)(int32_t)psx_mod_read_word(player+4+4*i);d+=v*v;}
        if(d<nearest) {nearest=d;best=a;}
    });
    if(!best) {std::fprintf(stderr,"[TTK freezer] strike: no %u\n",id);return;}
    const unsigned kind=psx_mod_read_byte(best+0x16);
    const int before=psx_mod_read_half(best+0x32);
    const bool ok=kind<7 && kick_call(cpu,psx_mod_read_word(0x800c5ecc+4*kind),{best,best+0xec,uint32_t(q>>16)&0xffff,uint32_t(q>>40)&0xff,player,0});
    std::fprintf(stderr,"[TTK freezer] strike %08x id %u class %u type %u amount %u: %s health %d -> %d flags %08x timer %d\n",best,id,kind,unsigned(q>>40)&0xff,unsigned(q>>16)&0xffff,
        ok?"ok":"failed",before,psx_mod_read_half(best+0x32),psx_mod_read_word(best),(int32_t)psx_mod_read_word(best+0x214));
}
static const char* freezer_debug_json() {
    static char buffer[320];
    std::snprintf(buffer,sizeof buffer,"{\"mode\":\"%s\",\"hits\":%llu,\"freezes\":%llu,\"ignored\":%llu,\"touches\":%llu,\"shatters\":%llu,\"kicks\":%llu,\"duke_hits\":%llu,\"duke_freezes\":%llu,\"thaws\":%llu}",
        freezer_duke3d()?"duke3d":"original",(unsigned long long)freezer_hits,(unsigned long long)freezer_freezes,(unsigned long long)freezer_ignored,(unsigned long long)freezer_touches,
        (unsigned long long)freezer_shatters,(unsigned long long)freezer_kicks,(unsigned long long)freezer_duke_hits,(unsigned long long)freezer_duke_freezes,(unsigned long long)freezer_thaws);
    return buffer;
}
