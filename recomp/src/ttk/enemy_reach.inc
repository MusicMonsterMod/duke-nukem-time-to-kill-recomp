// D17AQ dormant enemies (Modernized "extended" draw distance; Vanilla and
// "original" are unchanged). Included after draw_distance.inc.
//
// The original creates spawner enemies within its own fog edge and removes
// them past it. Level load stores fade start + 0x13d0 (the original mesh far
// limit, 25552 in level 6) at 0x800da474; the spawner setup 0x8009934c squares
// it into 0x800dd9e0 and loads a per-level cap of spawned enemies (0x800c56a8;
// live count 0x800c56a4). Each frame the spawner tick 0x80099530 (called with
// Duke's position, single player only) visits four spawners (records at
// *0x800de720, 0x30 bytes: +0 type, +4 actor, +8 position, +0x14 flags, bit 0
// spawned, 0x16 skip): a spawned one goes to the removal check 0x800992fc, an
// empty one to the spawn check 0x8009926c, which also replaces the farthest
// enemy (0x80099048) when the cap is full and creates through 0x80098f3c. Both
// ask the range test 0x80099164 (a0 Duke's position, a1 the record), which
// answers "too far" when the squared distance from 0x800675d4 exceeds the
// radius; that distance saturates to 0x7fffffff once an axis differs by 32768.
// Extended draw distance shows twice that range and more, so enemies appeared
// out of nothing in plain view.
//
// As in Duke 3D, enemies are now there before they come into view but do not
// react until Duke is near or they are hurt:
// - The range test answers with the exact distance against the extended mesh
//   limit to spawn and that plus 4096 to remove, by pointing a0 at the
//   record's own position (distance 0, in range) or at a far point (saturated,
//   out of range). No game variable is written. The cap, the live count and
//   the nearest-first replacement are the original's, so no more enemies exist
//   than the original allows (a failed creation disables its spawner for good,
//   flag 0x10), and a nearer spawner still replaces the farthest, dormant one.
// - Dormant: a spawned enemy farther than the original radius that has not
//   lost health since it was spawned. The actor loop (0x80025ac8) runs each
//   actor's prep 0x80025944 and then its class controller, handler table
//   *0x800dd850 indexed by byte +0x15 (class 0 is the empty handler
//   0x800632b8). For a dormant enemy the prep hook gives it class 0 and the
//   empty handler's hook puts its class straight back, so its controller does
//   not run that frame and nothing else ever sees the swap (0x8006cefc, right
//   after the loop, restores any left over; a savestate taken inside that
//   short window is healed at the first tick after loading it, from the type
//   table *0x800d2660, 28-byte entries, byte 6 the class the actor was created
//   with; only then, so a class the game itself clears is left alone). Within the
//   original radius it is
//   the original enemy; shot or caught in a blast it wakes for good.
// - D52: with the cap full, the spawn check asks the replacement 0x80099048
//   for the farthest live enemy (largest 0x800675d4 distance from Duke) and
//   replaces it unless the new spawner is farther. Past 32768 units on an
//   axis that distance saturates to 0x7fffffff, so far spawners tied and each
//   replaced the last: one actor hopped between them every tick and their
//   enemies showed one frame in six (security monitors, distant views). With
//   the cap full a spawner now counts as in reach only if the enemy that
//   replacement would remove (worked out here with the original's saturated
//   distances) is farther from Duke than the spawner by exact distance, so
//   every replacement brings a nearer enemy in and none can repeat. D17BF:
//   the victim is measured at the nearer of its position and its row's, as a
//   hovering Necro and a ground enemy otherwise traded the last slot forever.
// Developer: DNTTK_ENEMY_REACH=0 keeps the original spawner range.
static const DistanceGuard reach_guards[]={
    {0x80099164,0x58,"66356f6fc46dbb1e47c505564f0f50d792c179430bb225a19fd595b73bb5e9c9"},
    {0x800991bc,0x190,"0822d02fea0d9fd09ef33ced347246665fd22a61965ad462610c459629855395"},
    {0x8009934c,0xb4,"e55a581f179a5f7858131d7f7f0da5864c54e10e112e60533a6de590bfea8f97"},
    {0x80099530,0xe4,"d81fb9a6de284246bebd1087651b0f470557352c586900d55cfb93e3667ffbc7"},
    {0x80025ac8,0x1d4,"ce0ba458f4fc8518425e9b5b3144d9cfb83e1cf82d06c7af45a1a8c9d59f0206"},
    {0x80099048,0x11c,"d88d5e063bd93cf473a293616ff3fb7a7aef4c34be41227f88e1d7fe98286863"},
    {0x800675d4,0xa8,"32e7b08ed2721b9c6f60a4ef56d6c4f0b22213c2fe388bb5869a1763ab503cbc"},
};
static PSX_RL_OBJ std::array<std::vector<uint32_t>,7> reach_words;
PSX_RL_COPY(reach_words)
static uint64_t reach_spawn_in=0,reach_spawn_out=0,reach_kept=0,reach_removed=0,reach_refusals=0;
static uint64_t reach_held=0,reach_woken=0,reach_healed=0,reach_churn=0;
static uint32_t reach_far_point=0;
// D17BF3 more enemy slots. The level load allocates the enemy pool (actors
// 0x2cc bytes at *0x800ddb04, one 0x544-byte skeleton each at *0x800ddb08)
// from its heap with the count in the halfword table 0x800c56b4[level], right
// after the spawner setup 0x8009934c sets the cap 0x800c56a8 from the same
// entry; the creation's slot search 0x80096614 reads it again as its bound.
// At the setup's entry (single caller, 0x800246c4) the entry is written for
// the level being loaded: the level's own count plus slots_extra in Modernized
// extended, the own count otherwise (Vanilla and "original" always load the
// original pool, even from a Modernized savestate). Pool, cap and search
// bound so always agree for the whole level. Levels with one slot (the
// arenas) are left alone. The heap keeps 36-58 KB free after every level
// load measured; 8 more slots take 16.5 KB.
static constexpr uint32_t slots_table=0x800c56b4,slots_levels=32;
static constexpr uint16_t slots_original[slots_levels]={12,20,10,12,12,12,12,12,12,12,12,12,12,12,20,1,1,1,1,1,1,10,18,16,16,20,10,1,1,1,1,20};
static PSX_RL_OBJ std::vector<uint32_t> reach_engaged;
PSX_RL_COPY(reach_engaged)
static std::atomic<int> reach_fighters{0};   // D17BF8D1: 0 = the level's own count
// D17BF8B far tier: an enemy that would only stand dormant away from Duke
// becomes a record again (the game's removal 0x80098d70; its row keeps its
// place and the stand-in of D17BF draws it), and comes back through the
// game's own creation when it is wanted: within tier_near of Duke (where it
// must block him), or inside the original radius with a fighting place free.
// Hits on a record wake it as before (far_hits.inc). Only rows the player has
// not hurt, not dying, not held by a level script, not the level's spare
// (reinforcement) rows, ground shooters only (class 6 and 15), after
// tier_wait ticks dormant, at most tier_per_tick a tick. DNTTK_TIER=0 off;
// DNTTK_TIER_NEAR=units (default 600).
static bool tier_on() {static const bool on=[]{const char* t=std::getenv("DNTTK_TIER");return !t || std::strcmp(t,"0");}();return on && horde_mode();}
static double tier_near2() {static const double r=[]{const char* t=std::getenv("DNTTK_TIER_NEAR");const long v=t?std::strtol(t,nullptr,10):600;return double(std::clamp<long>(v,0,20000));}();return r*r;}
static constexpr unsigned tier_wait=20,tier_per_tick=8,tier_promote_per_tick=6;
static uint64_t tier_demoted=0,tier_promoted=0;
// Why live enemies stayed real at the last tick (developer, debug JSON).
static unsigned tier_why[8]={};   // engaged, dying, held, near, grace, script, class, spare/other
static std::unordered_map<uint32_t,unsigned> tier_streak;   // actor -> ticks dormant
// An enemy Duke woke (a far hit) stays real for tier_hold_ticks spawner ticks.
static constexpr unsigned tier_hold_ticks=120;
static PSX_RL_OBJ std::unordered_map<uint32_t,unsigned> tier_held;   // actor -> ticks left
PSX_RL_COPY(tier_held)
static void tier_hold_actor(uint32_t actor) {tier_held[actor]=tier_hold_ticks;}
// A hurt enemy that went back to its row: its health, given back when the
// row's enemy is created again (it returns hurt and woken, never healed).
static std::unordered_map<uint32_t,int16_t> tier_hurt;   // row -> health
static bool tier_class_ok(uint32_t type) {
    const uint32_t types=psx_mod_read_word(0x800d2660);
    if(type>=1024 || !guest_data_ok(types+28*type,28)) return false;
    const uint8_t cls=psx_mod_read_byte(types+28*type+6);
    return (cls==6 || cls==15) && type!=61 && type!=62 && type!=901;
}
// How many unhurt enemies may fight at once (fighters N, or the level's own count).
static uint32_t tier_fighters() {
    const int f=reach_fighters.load(std::memory_order_relaxed);
    const uint32_t level=psx_mod_read_word(0x800be570),cap=psx_mod_read_word(0x800c56a8);
    return f>0?uint32_t(f):level<slots_levels?slots_original[level]:cap;
}
static uint64_t reach_waiting=0,slots_grown=0,slots_restored=0,slots_refused=0;
static uint32_t slots_heap_free=0,slots_heap_low=0xffffffffu;
// The lowest free heap seen at a spawner tick since the level loaded.
static void slots_heap_watch() {
    const uint32_t f=psx_mod_read_word(0x800d269c)-psx_mod_read_word(0x800d2698);
    if(f<slots_heap_low) slots_heap_low=f;
}
static unsigned slots_extra() {
    static const unsigned v=[]{const char* t=std::getenv("DNTTK_ENEMY_SLOTS");
        if(!t) return 8u;const long n=std::strtol(t,nullptr,10);return n<0?0u:n>16?16u:(unsigned)n;}();
    return v;
}
// D17BF6 enemy pool in mod memory (note 578 section 3). In Modernized
// extended the pool, its pointer table and the skeletons come from a block
// pinned at the top of Expansion 1 at startup (enemy_pool.h), so the heap keeps
// count * 2068 bytes and a level can have up to pool_slots slots. The load's
// three requests to the bump allocator 0x8002b8bc (pool ra 0x80024708, table
// ra 0x80024774, one skeleton per slot ra 0x800247c0) become zero-byte
// requests, which return the current pointer without bumping it. The clear
// 0x800bb61c (ra 0x80024758) then zeroes count * 0x2cc bytes of free heap
// (checked to fit); at the table request the pool pointer 0x800ddb04 is
// pointed at the block (cleared here), at the first skeleton request the
// table pointer 0x800ddb08 (the game then stores its zero-byte results into
// the block's table), and at 0x8002b834 (ra 0x8002480c, right after the loop)
// the table entries become the block's skeletons. Nothing reads the pool in
// between. Vanilla and "original" always load the original pool in the heap;
// a savestate keeps whichever pool it was saved with (guest pointers), and the
// block survives a load whatever order this process allocated mod memory in
// (framework PIN1 tail).
static constexpr uint32_t pool_slots=64,pool_actor=0x2cc,pool_skeleton=0x544;
static constexpr uint32_t pool_bytes=pool_slots*(pool_actor+4+pool_skeleton);
// D17BF8D1: the horde pool, a high block of Expansion 1 (above the first
// megabyte, framework PIN2) with room for horde_slots enemies. The level load
// still sees at most pool_slots (its heap clear zeroes count * 0x2cc bytes at
// the heap's pointer), then pool_after_load grows the level to horde_slots:
// the extra actors cleared, their table entries pointed at their skeletons,
// the level's slot count and live cap raised. The 64-slot block stays pinned
// below it, so savestates whose pool lives there load as before. The two
// blocks are contiguous (the pinned block ends at the first megabyte, where
// the high region starts): enemy_pool_lo/hi cover both. Spawner rows and AI
// nodes of the second cast list follow the pool in the same block.
static constexpr uint32_t horde_slots=1024;
static constexpr uint32_t horde_pool_bytes=horde_slots*(pool_actor+4+pool_skeleton);
static uint32_t pin_base=0,horde_base=0;
static uint32_t pool_base=0,pool_cap=pool_slots;   // the block new loads use, and its layout
static const DistanceGuard pool_guards[]={
    {0x800246c4,0x14c,"9d0aa85eba7507a45067787a2a048a02a8aab458b297b5cb66f5f699dc8d21f8"},
    {0x8002b834,0xc8,"b8ed744c4798314adab193850a9c5ac5b267a8bd8b460c4305aa4bf038ab7094"},
};
static std::array<std::vector<uint32_t>,2> pool_words;
static PSX_RL uint32_t pool_state=0,pool_count=0,pool_level=0,pool_skeletons_seen=0;
PSX_RL_COPY(pool_state) PSX_RL_COPY(pool_count) PSX_RL_COPY(pool_level) PSX_RL_COPY(pool_skeletons_seen)
static PSX_RL uint64_t pool_moved=0,pool_heap_loads=0,pool_aborted=0;
PSX_RL_COPY(pool_moved) PSX_RL_COPY(pool_heap_loads) PSX_RL_COPY(pool_aborted)
static uint32_t pool_heap_kept=0;
// Startup (registration): pin the block once, at its largest size.
static uint32_t cast_reserve();   // the second cast list's rows and nodes (spawn.inc)
static void sleep_reserve();      // D17BF8B: the stand-ins (sleeping_enemies.inc)
static void enemy_pool_reserve() {
    if(pin_base) return;
    pin_base=psx_mod_alloc_guest_memory_pinned(pool_bytes,16);
    if(pin_base) {enemy_pool_lo=pin_base;enemy_pool_hi=pin_base+pool_bytes;pool_base=pin_base;pool_cap=pool_slots;}
    std::fprintf(stderr,"[TTK enemy pool] %u slots pinned in Expansion 1 at %08x (%u bytes)\n",pin_base?pool_slots:0,pin_base,pool_bytes);
    // D17BF8D1 (DNTTK_HORDE_POOL=0: the 64-slot block only).
    const char* t=std::getenv("DNTTK_HORDE_POOL");
    if(t && !std::strcmp(t,"0")) return;
    horde_base=psx_mod_alloc_guest_memory_high(horde_pool_bytes,16);
    const uint32_t cast=horde_base?cast_reserve():0;
    if(horde_base && pin_base && pin_base+pool_bytes<=horde_base) {
        pool_base=horde_base;pool_cap=horde_slots;
        enemy_pool_hi=std::max(horde_base+horde_pool_bytes,cast);
    }
    std::fprintf(stderr,"[TTK enemy pool] horde pool: %u slots at %08x (%u bytes), second cast list to %08x\n",
        horde_base?horde_slots:0,horde_base,horde_pool_bytes,cast);
    if(horde_base) sleep_reserve();   // after the pool range: never taken for an enemy
}
static uint32_t pool_actors() {return pool_base;}
static uint32_t pool_table() {return pool_base+pool_cap*pool_actor;}
static uint32_t pool_skeletons() {return pool_table()+pool_cap*4;}
static bool pool_usable() {
    static const bool enabled=[]{const char* t=std::getenv("DNTTK_ENEMY_POOL");return !t || std::strcmp(t,"0");}();
    return enabled && pool_base && code_identity(pool_guards,pool_words);
}
static void pool_clear(uint32_t at,uint32_t bytes) {for(uint32_t o=0;o<bytes;o+=4) psx_mod_write_word(at+o,0);}
// Leave the sequence. Once the pool request was made zero-byte (state 2+),
// the pool must still move into the block, and any skeleton request already
// made zero-byte must get the block's skeleton, or heap data would overlap
// them; the rest comes from the heap as in the original.
static void pool_abort(const char* why) {
    if(!pool_state) return;
    ++pool_aborted;
    std::fprintf(stderr,"[TTK enemy pool] level %u: load sequence left (%s) in state %u\n",pool_level,why,pool_state);
    if(pool_state==2) {pool_clear(pool_actors(),pool_count*pool_actor);psx_mod_write_word(0x800ddb04,pool_actors());}
    if(pool_state==3) for(uint32_t i=0;i<pool_skeletons_seen;++i)
        psx_mod_write_word(pool_table()+4*i,pool_skeletons()+i*pool_skeleton);
    pool_state=0;
}
// Entry of the bump allocator 0x8002b8bc (a0 bytes). Requests from other
// callers pass unchanged.
static void pool_alloc_entry(CPUState* cpu) {
    if(!pool_state) return;
    const uint32_t ra=cpu->gpr[31],bytes=cpu->gpr[4];
    if(ra!=0x80024708u && ra!=0x80024774u && ra!=0x800247c0u) return;
    if(pool_state==1) {
        if(ra!=0x80024708u || bytes!=pool_count*pool_actor) {pool_abort("pool request");return;}
        cpu->gpr[4]=0;pool_state=2;return;
    }
    if(pool_state==2) {
        if(ra!=0x80024774u || bytes!=pool_count*4) {pool_abort("table request");return;}
        cpu->gpr[4]=0;
        pool_clear(pool_actors(),pool_count*pool_actor);
        psx_mod_write_word(0x800ddb04,pool_actors());
        pool_skeletons_seen=0;pool_state=3;return;
    }
    if(pool_state==3) {
        // The game stores the previous result before the next request.
        if(pool_skeletons_seen) psx_mod_write_word(pool_table()+4*(pool_skeletons_seen-1),pool_skeletons()+(pool_skeletons_seen-1)*pool_skeleton);
        if(ra!=0x800247c0u || bytes!=pool_skeleton || pool_skeletons_seen>=pool_count) {pool_abort("skeleton request");return;}
        cpu->gpr[4]=0;
        if(!pool_skeletons_seen++) psx_mod_write_word(0x800ddb08,pool_table());
    }
}
// Entry of 0x8002b834, right after the skeleton loop.
static void pool_after_load(CPUState* cpu) {
    if(cpu->gpr[31]!=0x8002480cu || !pool_state) return;
    if(pool_state!=3) {pool_abort("after the loop");return;}
    pool_state=0;
    pool_clear(pool_skeletons(),pool_skeletons_seen*pool_skeleton);
    for(uint32_t i=0;i<pool_skeletons_seen;++i) psx_mod_write_word(pool_table()+4*i,pool_skeletons()+i*pool_skeleton);
    if(pool_skeletons_seen!=pool_count || psx_mod_read_word(0x800ddb04)!=pool_actors() || psx_mod_read_word(0x800ddb08)!=pool_table()) {
        ++pool_aborted;
        std::fprintf(stderr,"[TTK enemy pool] level %u: sequence incomplete (%u of %u skeletons)\n",pool_level,pool_skeletons_seen,pool_count);
        return;
    }
    ++pool_moved;
    uint32_t grown=pool_count;
    if(pool_cap>pool_count && horde_mode()) {   // D17BF8: horde mode only
        // D17BF8D1: the rest of the horde pool, as the load leaves its slots.
        pool_clear(pool_actors()+pool_count*pool_actor,(pool_cap-pool_count)*pool_actor);
        pool_clear(pool_skeletons()+pool_count*pool_skeleton,(pool_cap-pool_count)*pool_skeleton);
        for(uint32_t i=pool_count;i<pool_cap;++i) psx_mod_write_word(pool_table()+4*i,pool_skeletons()+i*pool_skeleton);
        psx_mod_write_half(slots_table+2*pool_level,uint16_t(pool_cap));
        psx_mod_write_half(0x800c56a8,uint16_t(pool_cap));
        grown=pool_cap;
    }
    std::fprintf(stderr,"[TTK enemy pool] level %u: %u enemy slots in Expansion 1 (%u at the load), heap kept %u bytes (free now %u)\n",
        pool_level,grown,pool_count,pool_heap_kept,psx_mod_read_word(0x800d269c)-psx_mod_read_word(0x800d2698));
}
// D17BF3/D17BF6 slots: at the spawner setup (single caller 0x800246c4), right
// before the pool is allocated. In Modernized extended with the pool in mod
// memory: room for every row the level file places plus its 6 spare rows, at
// least the own count plus slots_extra, at most pool_slots
// (DNTTK_ENEMY_SLOTS=N: the own count plus N instead). Without the pool
// (DNTTK_ENEMY_POOL=0, guards) the D17BF3 rule: own + slots_extra (at most
// 16) inside the heap when 100 KB stay spare. Vanilla and "original": own.
// D45C: every level start passes here, a restart of the same level too.
static PSX_RL uint32_t level_setups=0; PSX_RL_COPY(level_setups)
static void reach_slots_setup(CPUState* cpu) {
    if(cpu->gpr[31]!=0x800246ccu) return;
    ++level_setups;
    draw_distance_latch();   // D17P1: a level load takes the confirmed value
    pool_abort("new load");
    const uint32_t level=psx_mod_read_word(0x800be570);
    if(level>=slots_levels || slots_original[level]<2) return;
    const uint16_t own=slots_original[level],now=psx_mod_read_half(slots_table+2*level);
    const bool grow=input_modernized() && draw_distance_extended();
    if(now<own || now>std::max(pool_slots,pool_cap)) {++slots_refused;return;}   // not ours: leave it
    slots_heap_free=psx_mod_read_word(0x800d269c)-psx_mod_read_word(0x800d2698);
    slots_heap_low=0xffffffffu;
    uint16_t want=own;
    bool pool=false;
    if(grow && pool_usable()) {
        const uint32_t rows=cpu->gpr[4];   // the setup stores it to 0x800c56a0 itself
        const char* t=std::getenv("DNTTK_ENEMY_SLOTS");
        uint32_t n=t?own+std::min<uint32_t>((uint32_t)std::max(0L,std::strtol(t,nullptr,10)),pool_slots):
                     std::max<uint32_t>(own+slots_extra(),rows<=512?rows+6:0);
        n=std::min(n,pool_slots);
        // The clear still zeroes count * 0x2cc bytes at the heap's current pointer.
        if(n*pool_actor<=slots_heap_free) {want=uint16_t(n);pool=true;}
        else ++slots_refused;
    }
    if(grow && !pool && slots_extra()) {
        want=uint16_t(std::min<unsigned>(own+slots_extra(),own+16u));
        // The rest of the load takes 63-85 KB after the pool (levels 1-12
        // measured): grow only with 100 KB to spare beyond the extra slots.
        if(slots_heap_free<100000u+(want-own)*2068u) {want=own;++slots_refused;}
    }
    if(now!=want) psx_mod_write_half(slots_table+2*level,want);
    ++(want>own?slots_grown:slots_restored);
    if(pool) {pool_state=1;pool_count=want;pool_level=level;pool_heap_kept=want*2068u;}
    else ++pool_heap_loads;
    std::fprintf(stderr,"[TTK enemy slots] level %u: %u enemy slots (own %u, rows %u) in %s, heap free before the pool %u\n",
        level,want,own,cpu->gpr[4],pool?"mod memory":"the heap",slots_heap_free);
}
static const char* enemy_pool_debug_json() {
    static char buffer[320];
    const uint32_t actors=psx_mod_read_word(0x800ddb04);
    std::snprintf(buffer,sizeof buffer,"{\"base\":%u,\"slots\":%u,\"in_pool\":%s,\"moved\":%llu,\"heap_loads\":%llu,\"aborted\":%llu,\"heap_kept\":%u,"
        "\"pinned\":%u,\"bump\":%u,\"count\":%u}",
        pool_base,pool_cap,enemy_pool_has(actors)?"true":"false",(unsigned long long)pool_moved,(unsigned long long)pool_heap_loads,
        (unsigned long long)pool_aborted,pool_heap_kept,psx_mod_guest_memory_pinned_bytes(),psx_mod_guest_memory_bump_bytes(),
        (unsigned)psx_mod_read_half(slots_table+2*(psx_mod_read_word(0x800be570)%slots_levels)));
    return buffer;
}
struct ReachActor {uint32_t record,actor;int16_t health;bool woken,dormant;uint8_t grace=0;};
static PSX_RL_OBJ std::vector<ReachActor> reach_actors;
PSX_RL_COPY(reach_actors)
struct ReachSwap {uint32_t actor;uint8_t cls;};
static std::vector<ReachSwap> reach_swaps;
static bool enemy_reach_live() {
    static const bool enabled=[]{const char* t=std::getenv("DNTTK_ENEMY_REACH");return !t || std::strcmp(t,"0");}();
    return enabled && draw_distance_extended() && code_identity(reach_guards,reach_words);
}
static double reach_extended() {
    const int32_t fade=(int32_t)psx_mod_read_word(level_fade);
    return fade>0 && fade+0x13d0<0xffff ? extend_limit(fade+0x13d0) : 0;
}
static double reach_distance2(uint32_t a,uint32_t b) {
    double d=0;
    for(int i=0;i<3;++i) {const double x=(double)(int32_t)psx_mod_read_word(a+4*i)-(int32_t)psx_mod_read_word(b+4*i);d+=x*x;}
    return d;
}
// D52: 0x800675d4 (squared distance, 0x7fffffff once an axis differs by
// 32768) and the replacement 0x80099048 (the record of the farthest live enemy
// whose actor +0 lacks bit 2, or 0 when the new record is farther).
static uint32_t reach_saturated(uint32_t a,uint32_t b) {
    int32_t d[3];uint32_t any=0;
    for(int i=0;i<3;++i) {d[i]=(int32_t)(psx_mod_read_word(b+4*i)-psx_mod_read_word(a+4*i));any|=(uint32_t)(d[i]<0?-d[i]:d[i]);}
    if((int32_t)any>>15) return 0x7fffffffu;
    uint32_t r=0;for(int i=0;i<3;++i) r+=(uint32_t)d[i]*(uint32_t)d[i];
    return r;
}
static uint32_t reach_victim(uint32_t duke,uint32_t record) {
    const uint32_t records=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0);
    if(!spawner_rows_ok(records,count)) return 0;
    uint32_t most=0,victim=0;
    for(uint32_t i=0;i<count;++i) {
        const uint32_t row=records+0x30*i,actor=psx_mod_read_word(row+4);
        if(!(psx_mod_read_word(row+0x14)&1)) continue;
        if(!guest_actor_ok(actor)) return 0;
        if(psx_mod_read_word(actor)&2) continue;
        const uint32_t d=reach_saturated(duke,actor+4);
        if(most<d) {most=d;victim=row;}
    }
    return victim && most>=reach_saturated(duke,record+8) ? victim : 0;
}
// D17BF1: an enemy the player has hurt stays: the replacement never removes
// it while a dormant one could go instead, and the range test keeps it however
// far it is. An enemy created by a far hit (far_hits.inc) is listed at once
// with its health at creation, so damage in the same update still wakes it.
static bool reach_dormant(uint32_t actor);
static bool cast_range(uint32_t& first,uint32_t& end);   // D17BF8D1 (spawn.inc)
// Hurt by the player, or just created by a far hit (30 ticks of grace, so a
// round that only grazed it does not see it replaced and created again).
static bool reach_woken_actor(uint32_t actor) {
    for(const auto& a:reach_actors) if(a.actor==actor) return a.woken || a.grace;
    return false;
}
// D22I1: a place among the fighting ones for an enemy the spawn tool made, so
// it acts at once where the level's own already fill every place.
static void reach_engage(uint32_t actor) {
    if(guest_actor_ok(actor)) reach_engaged.push_back(actor);
}
static void reach_note_created(uint32_t record,uint32_t actor) {
    // The pool reuses the slot of the enemy that gave way: replace its entry.
    const ReachActor fresh{record,actor,(int16_t)psx_mod_read_half(actor+0x32),false,false,30};
    for(auto& a:reach_actors) if(a.actor==actor) {a=fresh;return;}
    reach_actors.push_back(fresh);
}
// The farthest live enemy that may give way: not hurt by the player, not
// dying (actor +0 bit 2), not held by a level script (row +0x16) and, with
// dormant_only, past the original radius. 0 when there is none.
static uint32_t reach_yielding(uint32_t duke,bool dormant_only,double* distance2=nullptr) {
    const uint32_t records=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0);
    if(!spawner_rows_ok(records,count)) return 0;
    uint32_t best=0;double most=-1;
    for(uint32_t i=0;i<count;++i) {
        const uint32_t row=records+0x30*i,actor=psx_mod_read_word(row+4);
        if((psx_mod_read_word(row+0x14)&0x17)!=1 || psx_mod_read_half(row+0x16)) continue;
        if(!guest_actor_ok(actor) || (psx_mod_read_word(actor)&6)) continue;
        if(reach_woken_actor(actor)) continue;
        if(dormant_only && !reach_dormant(actor)) continue;
        const double d=std::min(reach_distance2(duke,actor+4),reach_distance2(duke,row+8));
        if(d>most) {most=d;best=row;}
    }
    if(distance2) *distance2=most;
    return best;
}
static uint64_t reach_spared=0,reach_yielded=0;
// D17CA spot fixes: spawners whose enemies keep the original reach in
// EXTENDED. A scripted hazard can run through a spawn point that only
// EXTENDED fills early: in TIME TO KILL the ticket booth sends the subway
// train west from room 23 and, in the same press, enables spawners 62-64
// (pig cops, row flags 0x10010 cleared) on its track behind it. The
// original creates them only inside its radius (28072 there), long after
// the train has gone (Duke is about 30000 units away at the booth);
// EXTENDED created them at once, standing dormant, and the train's tail
// (the car is 9470 long) ran over one or two of them. A listed spawner gets
// the original range test, creation and removal (an enemy Duke has hurt or
// woken by a far hit still stays, as everywhere); its sleeping copy still
// shows. One line per spawner: level (internal index), row, enemy type (a
// row of another type is left alone, so a wrong line does nothing). New
// lines come from the detector below and the atlas sweep (D17CB).
// Developer: DNTTK_REACH_KEEP=0 ignores the list.
struct ReachKeep {uint8_t level;uint16_t row,type;};
static constexpr ReachKeep reach_keep_list[]={
    {0,62,57},{0,63,57},{0,64,57},   // TIME TO KILL: pig cops behind the subway train (D17CA)
};
static uint64_t reach_keep_tests=0;
static bool reach_keep_on() {static const bool on=[]{const char* t=std::getenv("DNTTK_REACH_KEEP");return !t || std::strcmp(t,"0");}();return on;}
static bool reach_keeps_original(uint32_t record) {
    if(!reach_keep_on()) return false;
    const uint32_t records=psx_mod_read_word(0x800de720),level=psx_mod_read_word(0x800be570);
    if(record<records || (record-records)%0x30) return false;
    const uint32_t row=(record-records)/0x30,type=psx_mod_read_word(record);
    for(const auto& k:reach_keep_list) if(k.level==level && k.row==row && k.type==type) return true;
    return false;
}
// D17CA detector: a dormant enemy (created early by EXTENDED, standing) that
// is hurt or killed while Duke has not attacked lately was most likely hit by
// a level hazard the original never let it meet. Duke's attacks are his
// rounds (each sweep, far_hits.inc), blasts and flames he or a barrel chain
// caused, and kicks; reach_duke_attacked stamps the game frame of each. A
// dormant enemy within 2048 of Duke, or hurt within 90 frames of an attack,
// is not reported. Each spawner is reported once a level load, with the line
// for the list above; the debug JSON keeps the last ones ("hazard").
static PSX_RL uint32_t reach_duke_attack_frame=0;
PSX_RL_COPY(reach_duke_attack_frame)
static PSX_RL bool reach_duke_attack_seen=false;
PSX_RL_COPY(reach_duke_attack_seen)
static void reach_duke_attacked() {reach_duke_attack_frame=psx_mod_read_word(0x800bcba4);reach_duke_attack_seen=true;}
static uint64_t reach_hazard_hits=0;
static std::vector<uint32_t> reach_hazard_rows;   // rows reported this level load
static std::string reach_hazard_last;
static void reach_hazard_check(const ReachActor& old,uint32_t duke,uint32_t records) {
    const uint32_t frame=psx_mod_read_word(0x800bcba4);
    if(reach_duke_attack_seen && frame-reach_duke_attack_frame<90u) return;
    const uint32_t flags=psx_mod_read_word(old.record+0x14),actor_word=psx_mod_read_word(old.actor);
    const bool same=(flags&1) && psx_mod_read_word(old.record+4)==old.actor;
    const int16_t health=same?(int16_t)psx_mod_read_half(old.actor+0x32):old.health;
    const bool killed=(flags&4) || (same && (actor_word&4)),hurt=same && health<old.health;
    if(!killed && !hurt) return;
    if(reach_distance2(duke,old.record+8)<=2048.0*2048.0) return;
    const uint32_t row=(old.record-records)/0x30,level=psx_mod_read_word(0x800be570),type=psx_mod_read_word(old.record);
    ++reach_hazard_hits;
    if(std::find(reach_hazard_rows.begin(),reach_hazard_rows.end(),row)!=reach_hazard_rows.end()) return;
    reach_hazard_rows.push_back(row);
    const int32_t x=(int32_t)psx_mod_read_word(old.record+8),y=(int32_t)psx_mod_read_word(old.record+12),z=(int32_t)psx_mod_read_word(old.record+16);
    char line[96];std::snprintf(line,sizeof line,"{%u,%u,%u}",level,row,type);
    std::fprintf(stderr,"[TTK reach hazard] level %u: dormant enemy of spawner %u (type %u) %s with no attack from Duke, spawn point %d %d %d, %.0f from Duke; to keep its original reach add %s to reach_keep_list (enemy_reach.inc)\n",
        level,row,type,killed?"killed":"hurt",x,y,z,std::sqrt(reach_distance2(duke,old.record+8)),line);
    reach_hazard_last=line;
}
// The range test, by caller: spawn (0x800991ec, 0x80099288) or removal
// (0x80099310). The three types the original never tests (0x3d, 0x385, 0x3e)
// and every other caller are left to it.
// D17BF4 lab (developer console "farhits hold N"): the spawner never creates
// row N, so its sleeping copy can stand near Duke; only a far hit wakes it.
static std::atomic<int> reach_hold_row{-1};
static void reach_range(CPUState* cpu) {
    const uint32_t ra=cpu->gpr[31];
    const bool spawn=ra==0x800991ecu || ra==0x80099288u,remove=ra==0x80099310u;
    if((!spawn && !remove) || !enemy_reach_live()) return;
    const uint32_t duke=cpu->gpr[4],record=cpu->gpr[5];
    if(duke<0x80010000u || duke>0x801ffff0u || (duke&3) || record<0x80010000u || record>0x801fffe8u || (record&3)) return;
    const uint32_t type=psx_mod_read_word(record);
    if(type==0x3d || type==0x385 || type==0x3e) return;
    // D17CA: a listed spawner keeps the original range; an enemy the player
    // has hurt or woken still stays (D17BF1).
    if(reach_keeps_original(record)) {
        ++reach_keep_tests;
        if(remove && reach_woken_actor(psx_mod_read_word(record+4))) {cpu->gpr[4]=record+8;++reach_spared;}
        return;
    }
    const double reach=reach_extended()+(remove?4096.0:0.0);
    if(reach<=4096) {++reach_refusals;return;}
    bool in=reach_distance2(duke,record+8)<=reach*reach;
    // D17BF8B: a record comes back only where it is wanted (see tier_on).
    if(spawn && in && tier_on() && tier_class_ok(type)) {
        const double d2=reach_distance2(duke,record+8),r2=(double)psx_mod_read_word(0x800dd9e0);
        in=d2<=tier_near2() || (d2<=r2 && reach_engaged.size()<tier_fighters());
        if(!in) ++reach_spawn_out;
    }
    const int hold=reach_hold_row.load(std::memory_order_relaxed);
    if(spawn && hold>=0 && record==psx_mod_read_word(0x800de720)+0x30u*(uint32_t)hold) in=false;
    if(in && spawn && (int32_t)psx_mod_read_word(0x800c56a4)>=(int32_t)psx_mod_read_word(0x800c56a8)) {
        const uint32_t victim=reach_victim(duke,record);
        // D17BF: the victim counts at the nearer of where it stands and where
        // its row places it. Actor positions alone swapped a hovering Necro
        // (about 1100 above its row) and a settled ground enemy back and forth
        // every 19 frames; with the nearer of the two a replacement can never
        // be undone by the reverse one.
        if(victim && victim!=record) {
            const double stand=reach_distance2(duke,psx_mod_read_word(victim+4)+4),placed=reach_distance2(duke,victim+8);
            if(std::min(stand,placed)<=reach_distance2(duke,record+8)) {in=false;++reach_churn;}
            else if(reach_woken_actor(psx_mod_read_word(victim+4))) {
                // D17BF1: the original would remove an enemy the player has
                // hurt. The farthest one that may give way goes instead, if it
                // is farther than this spawner (the same no-reversal rule);
                // with the cap then not full the original simply creates.
                double d2=0;const uint32_t other=reach_yielding(duke,false,&d2);
                if(other && other!=record && d2>reach_distance2(duke,record+8) &&
                   cheat_call(cpu,0x80098d70,other,0,nullptr,0,nullptr) && !(psx_mod_read_word(other+0x14)&1)) ++reach_yielded;
                else in=false;
                ++reach_spared;
            }
        }
    }
    if(remove && !in && reach_woken_actor(psx_mod_read_word(record+4))) {in=true;++reach_spared;}
    if(in) cpu->gpr[4]=record+8;
    else {
        if(!reach_far_point) reach_far_point=psx_mod_alloc_guest_memory(16,16);
        if(!reach_far_point) {++reach_refusals;return;}
        for(int i=0;i<3;++i) psx_mod_write_word(reach_far_point+4*i,0x40000000u);
        cpu->gpr[4]=reach_far_point;
    }
    if(spawn) ++(in?reach_spawn_in:reach_spawn_out); else ++(in?reach_kept:reach_removed);
}
// D17BF8B: dormant enemies away from Duke go back to their rows.
static void tier_demote(CPUState* cpu,uint32_t duke,uint32_t records,uint32_t count) {
    if(!tier_on()) {tier_streak.clear();return;}
    const uint32_t first_spare=psx_mod_read_half(0x800d253e);
    uint32_t cast_first=0,cast_end=0;
    if(!cast_range(cast_first,cast_end)) cast_first=cast_end=0;
    for(auto it=tier_held.begin();it!=tier_held.end();) {if(it->second<=1) it=tier_held.erase(it); else {--it->second;++it;}}
    std::unordered_map<uint32_t,unsigned> next;
    unsigned done=0;
    for(auto& w:tier_why) w=0;
    for(const auto& a:reach_actors) {
        if(psx_mod_read_word(a.actor)&6) {++tier_why[1];continue;}
        if(!a.dormant) {++tier_why[0];continue;}
        if(tier_held.count(a.actor)) {++tier_why[2];continue;}
        if(a.grace) {++tier_why[4];continue;}
        const uint32_t index=(a.record-records)/0x30;
        const bool own=index<first_spare,cast=index>=cast_first && index<cast_end;
        if(!own && !cast) {++tier_why[7];continue;}
        if(psx_mod_read_half(a.record+0x16)) {++tier_why[5];continue;}
        if(!tier_class_ok(psx_mod_read_word(a.record))) {++tier_why[6];continue;}
        if(reach_distance2(duke,a.actor+4)<=tier_near2()) {++tier_why[3];continue;}
        const auto it=tier_streak.find(a.actor);
        const unsigned streak=(it==tier_streak.end()?0:it->second)+1;
        if(streak<tier_wait || done>=tier_per_tick) {next[a.actor]=streak;continue;}
        const int16_t hp=(int16_t)psx_mod_read_half(a.actor+0x32);
        if(a.woken && hp<=0) continue;
        if(!cheat_call(cpu,0x80098d70,a.record,0,nullptr,0,nullptr)) continue;
        if(a.woken) tier_hurt[a.record]=hp;
        // A cast row past the spares is one-shot to the game (flag 0x10 on
        // removal); it stays a record here.
        if(cast) psx_mod_write_word(a.record+0x14,psx_mod_read_word(a.record+0x14)&~0x10u);
        ++done;++tier_demoted;
    }
    tier_streak.swap(next);
    (void)count;
}
// D20L: behind the level-end vista the level lives around the shot, not
// around Duke: the spawner tick (and with it the range test, the dormant
// enemies and the far tier, below) is given the vista's eye as Duke's
// position, so enemies in the picture are there and awake, as when Duke
// stands there, and those at the exit with Duke (out of the picture, now
// past the radius) go dormant or are removed as the original removes far
// ones: none fight on at the exit. Duke is never near them, so none comes
// for him. The level ends after the hold.
static uint32_t vista_center_point=0;
static uint64_t vista_center_ticks=0;
static void vista_spawner_center(CPUState* cpu) {
    if(!(level_end_vista_on() || title_vista_live()) || !vista_active() || !input_modernized()) return;   // D19AM: the title's vistas too
    if(!vista_center_point) vista_center_point=psx_mod_alloc_guest_memory(16,16);
    if(!vista_center_point) return;
    const VistaPose v=vista_get();
    for(int i=0;i<3;++i) psx_mod_write_word(vista_center_point+4*i,(uint32_t)(int32_t)std::lround(v.eye[i]));
    cpu->gpr[4]=vista_center_point;++vista_center_ticks;
}
// Spawner tick (a0 Duke's position), before the actor loop: decide which
// spawned enemies are dormant this frame.
static void reach_ears_copy();   // D49I, below
static void reach_tick(CPUState* cpu) {
    slots_heap_watch();
    if(!enemy_reach_live()) {reach_actors.clear();return;}
    const uint32_t duke=cpu->gpr[4],records=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0);
    const uint32_t r2=psx_mod_read_word(0x800dd9e0);
    const bool duke_ok=(duke>=0x80010000u && duke<=0x801ffff0u && !(duke&3)) || (duke && duke==vista_center_point);   // D20L: the vista's eye (expansion memory)
    if(!duke_ok || !spawner_rows_ok(records,count) || !r2) {reach_actors.clear();return;}
    static uint32_t loads=psx_mod_savestate_loads();
    const bool heal=loads!=psx_mod_savestate_loads();
    loads=psx_mod_savestate_loads();
    if(heal) reach_swaps.clear();
    // D17BF8B: a level load (a new row table) or a savestate load ends the
    // tier's bookkeeping (row and actor addresses change meaning).
    {static uint32_t tier_rows=0;if(records!=tier_rows || heal) {tier_rows=records;tier_hurt.clear();tier_held.clear();tier_streak.clear();reach_hazard_rows.clear();reach_duke_attack_seen=false;}}
    std::vector<ReachActor> next;
    // D17BF8D1: the second cast list's rows too (past the level's total).
    uint32_t cast_first=0,cast_end=0;
    if(!cast_range(cast_first,cast_end)) cast_first=cast_end=0;
    for(uint32_t k=0;k<count+(cast_end-cast_first);++k) {
        const uint32_t i=k<count?k:cast_first+(k-count);
        const uint32_t record=records+0x30*i,actor=psx_mod_read_word(record+4);
        if(!(psx_mod_read_word(record+0x14)&1) || !guest_actor_ok(actor)) continue;
        if(heal && !psx_mod_read_byte(actor+0x15)) {
            const uint32_t types=psx_mod_read_word(0x800d2660),type=psx_mod_read_half(actor+0x2c);
            const uint8_t cls=types>=0x80010000u && types<0x801f0000u && type<4096 ? psx_mod_read_byte(types+28*type+6) : 0;
            if(cls) {psx_mod_write_byte(actor+0x15,cls);++reach_healed;}
        }
        int16_t health=(int16_t)psx_mod_read_half(actor+0x32);
        bool returned_hurt=false;
        if(!tier_hurt.empty()) {
            const auto it=tier_hurt.find(record);
            bool known=false;for(const auto& old:reach_actors) if(old.actor==actor && old.record==record) {known=true;break;}
            if(it!=tier_hurt.end() && !known) {
                if(it->second>0 && it->second<health) {psx_mod_write_half(actor+0x32,uint16_t(it->second));health=it->second;}
                tier_hurt.erase(it);returned_hurt=true;
            }
        }
        ReachActor a{record,actor,health,returned_hurt,false};
        for(const auto& old:reach_actors) if(old.actor==actor && old.record==record) {
            a.grace=old.grace?uint8_t(old.grace-1):0;
            a.woken=old.woken || health<old.health;
            if(!old.woken && a.woken) ++reach_woken;
            break;
        }
        a.dormant=!a.woken && reach_distance2(duke,actor+4)>(double)r2;
        // (D20L: those nearer Duke than the vista were kept dormant here; Duke is
        // now invisible to enemies while the page is up, game_menu.cpp vista_unseen.)
        next.push_back(a);
    }
    for(const auto& old:reach_actors) if(old.grace) {
        bool kept=false;for(const auto& a:next) if(a.actor==old.actor) kept=true;
        if(!kept) std::fprintf(stderr,"[TTK far hits] created enemy %08x (row %08x) gone within its grace: row flags %x actor +0 %x hp %d frame %u\n",old.actor,old.record,psx_mod_read_word(old.record+0x14),psx_mod_read_word(old.actor),(int16_t)psx_mod_read_half(old.actor+0x32),psx_mod_read_word(0x800bcba4));
    }
    // D17CA: dormant enemies hurt or killed since the last tick (detector).
    if(!heal) for(const auto& old:reach_actors) if(old.dormant && !old.woken) reach_hazard_check(old,duke,records);
    reach_actors.swap(next);
    // D17BF3: with more slots than the level's own count, at most that many
    // enemies the player has not hurt are active inside the original radius,
    // as in the original: those already active stay so while inside it, free
    // places go nearest first, and the rest wait dormant (standing) until a
    // place frees or a hit wakes them.
    const uint32_t level=psx_mod_read_word(0x800be570),cap=psx_mod_read_word(0x800c56a8);
    // D17BF8D1: "fighters N" (console, this session) sets how many fight at once.
    const int fighters=reach_fighters.load(std::memory_order_relaxed);
    const uint32_t own=fighters>0?uint32_t(fighters):level<slots_levels?slots_original[level]:cap;
    if(cap>own && own) {
        std::vector<std::pair<double,size_t>> near;
        unsigned active=0;
        // D17BF8B: hurt enemies count toward the fighting number too, so a
        // crowd shot into stays bounded; one Duke woke in the last seconds,
        // and a dying one, always fights. The rest wait dormant (and, away
        // from Duke, go back to their rows with their health kept).
        const bool count_hurt=tier_on();
        for(size_t i=0;i<reach_actors.size();++i) {
            auto& a=reach_actors[i];
            if(count_hurt && a.woken && ((psx_mod_read_word(a.actor)&6) || tier_held.count(a.actor))) {++active;continue;}
            if((a.woken && !count_hurt) || a.dormant) continue;
            const bool was=std::find(reach_engaged.begin(),reach_engaged.end(),a.actor)!=reach_engaged.end();
            // D17BF8B: with the tier, everyone is ranked (those already
            // fighting 20% nearer, so the set does not flap); without it the
            // D17BF3 rule: those already active stay so.
            if(was && !count_hurt) ++active;
            else near.push_back({reach_distance2(duke,a.actor+4)*(was?0.64:1.0),i});
        }
        std::sort(near.begin(),near.end());
        for(const auto& n:near) {
            if(active<own) ++active;
            else {reach_actors[n.second].dormant=true;++reach_waiting;}
        }
        reach_engaged.clear();
        for(const auto& a:reach_actors) if((count_hurt || !a.woken) && !a.dormant) reach_engaged.push_back(a.actor);
    } else reach_engaged.clear();
    tier_demote(cpu,duke,records,count);
    reach_ears_copy();
}
static bool reach_dormant(uint32_t actor) {
    for(const auto& a:reach_actors) if(a.actor==actor) return a.dormant;
    return false;
}
// D49I: dormant enemies do not hear. A noise (a round's impact, a shot, a
// blast: the 11 callers of 0x800a62f4) walks the active list *0x800c5694
// (0x8001c9f4 first, then 0x8001ca4c from 0x800a64a8, ra 0x800a64b0) and
// every enemy that hears it (0x800a61f4: its state's radius and a random
// roll; no line of sight) plays its type's "heard" voice once (0x800a5668:
// 0x8006b270(group << 12 | 1, actor + 4, 0x800) at ra 0x800a5720, then +0x290
// |= 2) and keeps where and when (+0x2bc..+0x2c4, +0x296, +0x2a0). The
// original has no enemy past its radius or over its cap; a dormant one here
// heard Duke's rounds from 30,000 units and called out (a Drak's 0x5001 on
// MINER 69ER, five at once). So the noise loop's step passes over dormant
// enemies, and the first one, which 0x8001c9f4 hands over unhooked, has its
// voice refused (a0 = -1: 0x8006b270 bails on it) and those fields put back
// from the tick's copy at the loop's next step. Awake enemies hear as before.
struct ReachEar {uint32_t actor,heard,at[3];uint16_t when;uint8_t mood;};
static PSX_RL_OBJ std::vector<ReachEar> reach_ears;
PSX_RL_COPY(reach_ears)
static PSX_RL uint64_t reach_unheard=0,reach_ear_restored=0,reach_voice_refused=0;
PSX_RL_COPY(reach_unheard) PSX_RL_COPY(reach_ear_restored) PSX_RL_COPY(reach_voice_refused)
static PSX_RL uint32_t reach_ears_loads=0;PSX_RL_COPY(reach_ears_loads)   // savestate loads when copied: a load since makes the copy stale
static void reach_ears_copy() {
    reach_ears.clear();reach_ears_loads=psx_mod_savestate_loads();
    for(const auto& a:reach_actors) if(a.dormant) {
        ReachEar e{a.actor,psx_mod_read_word(a.actor+0x290)&2u,{},psx_mod_read_half(a.actor+0x296),psx_mod_read_byte(a.actor+0x2a0)};
        for(int k=0;k<3;++k) e.at[k]=psx_mod_read_word(a.actor+0x2bc+4*k);
        reach_ears.push_back(e);
    }
}
// Entry of 0x8001ca4c (a1 the cursor: the node of the actor just asked).
static void reach_noise_step(CPUState* cpu) {
    if(cpu->gpr[31]!=0x800a64b0u || reach_actors.empty() || !enemy_reach_live()) return;
    const uint32_t cursor=cpu->gpr[5];
    if(!guest_data_ok(cursor)) return;
    uint32_t node=psx_mod_read_word(cursor);
    if(!guest_data_ok(node,12)) return;
    const uint32_t asked=psx_mod_read_word(node+8);
    if(guest_actor_ok(asked) && reach_ears_loads==psx_mod_savestate_loads()) for(const auto& e:reach_ears) if(e.actor==asked) {
        psx_mod_write_word(asked+0x290,(psx_mod_read_word(asked+0x290)&~2u)|e.heard);
        psx_mod_write_half(asked+0x296,e.when);psx_mod_write_byte(asked+0x2a0,e.mood);
        for(int k=0;k<3;++k) psx_mod_write_word(asked+0x2bc+4*k,e.at[k]);
        ++reach_ear_restored;break;
    }
    for(unsigned n=0;n<4096;++n) {
        const uint32_t next=psx_mod_read_word(node+4);
        if(!guest_data_ok(next,12) || !reach_dormant(psx_mod_read_word(next+8))) break;
        node=next;++reach_unheard;
    }
    psx_mod_write_word(cursor,node);
}
// D49I refinement (Modernized): the "heard" voice comes a moment after the
// noise. The original calls it in the same update as the shot, so a Drak's
// screech sounded like part of the gun; as Duke 3D's roam sounds, it now
// follows a short, varied pause (heard_delay_ms, 280-520 ms of game time:
// the frame step 0x800d21fc, 300 units a second, so a pause holds it), from
// where the enemy then stands. Played through the same call 0x8006b270(id,
// actor + 4, 0x800) from the player update, only if the enemy is still the
// same type, alive and awake. The hearing itself (+0x290 |= 2, the timer
// and position) happens at once, as before. Developer DNTTK_HEARD_DELAY=0
// (at once), =MS or =MIN-MAX.
struct HeardVoice {uint32_t id,actor,due;uint16_t type;};
static PSX_RL_OBJ std::vector<HeardVoice> heard_voices;
PSX_RL_COPY(heard_voices)
static PSX_RL uint32_t heard_clock=0,heard_loads=0,heard_seed=0x2545f491u;
PSX_RL_COPY(heard_clock) PSX_RL_COPY(heard_loads) PSX_RL_COPY(heard_seed)
static PSX_RL uint64_t heard_delayed=0,heard_played=0,heard_dropped=0;
PSX_RL_COPY(heard_delayed) PSX_RL_COPY(heard_played) PSX_RL_COPY(heard_dropped)
static void heard_delay_ms(uint32_t& lo,uint32_t& hi) {
    static const std::pair<uint32_t,uint32_t> v=[]{
        const char* t=std::getenv("DNTTK_HEARD_DELAY");
        if(!t || !*t) return std::make_pair(280u,520u);
        char* end=nullptr;const unsigned long a=std::strtoul(t,&end,10);
        const unsigned long b=end && *end=='-' ? std::strtoul(end+1,nullptr,10) : a;
        return std::make_pair(uint32_t(std::min(a,3000ul)),uint32_t(std::clamp(b,a,3000ul)));
    }();
    lo=v.first;hi=v.second;
}
// Entry of 0x8006b270: a "heard" voice (ra 0x800a5720, a1 = actor + 4). A
// dormant enemy's is refused; an awake one's waits for its moment.
static void reach_noise_voice(CPUState* cpu) {
    if(cpu->gpr[31]!=0x800a5720u) return;
    const uint32_t actor=cpu->gpr[5]-4;
    if(!reach_actors.empty() && enemy_reach_live() && reach_dormant(actor)) {cpu->gpr[4]=0xffffffffu;++reach_voice_refused;return;}
    uint32_t lo,hi;heard_delay_ms(lo,hi);
    if(!input_modernized() || !hi || !guest_actor_ok(actor) || heard_voices.size()>=16) return;
    if(heard_loads!=psx_mod_savestate_loads()) {heard_voices.clear();heard_loads=psx_mod_savestate_loads();}
    heard_seed=heard_seed*1664525u+1013904223u+actor;   // host-side: the game's random sequence is untouched
    const uint32_t ms=lo+(hi>lo?(heard_seed>>8)%(hi-lo+1):0);
    heard_voices.push_back({cpu->gpr[4],actor,heard_clock+ms*300u/1000u,psx_mod_read_half(actor+0x2c)});
    cpu->gpr[4]=0xffffffffu;++heard_delayed;
}
// From the player update (Modernized gameplay): advance game time, play what is due.
static void heard_voice_update(CPUState* cpu) {
    if(heard_loads!=psx_mod_savestate_loads()) {heard_voices.clear();heard_loads=psx_mod_savestate_loads();}
    heard_clock+=std::min<uint32_t>(psx_mod_read_word(0x800d21fc),60u);
    for(size_t i=0;i<heard_voices.size();) {
        const HeardVoice v=heard_voices[i];
        if((int32_t)(heard_clock-v.due)<0) {++i;continue;}
        heard_voices.erase(heard_voices.begin()+i);
        const bool same=guest_actor_ok(v.actor) && psx_mod_read_half(v.actor+0x2c)==v.type && (int16_t)psx_mod_read_half(v.actor+0x32)>0 &&
            !(psx_mod_read_word(v.actor)&6) && !(enemy_reach_live() && reach_dormant(v.actor));
        const uint32_t top=cpu->gpr[29];
        if(!same || guest_busy || top<0x801f4000 || top>0x801ffff0 || g_precise_mode || g_ls_mode || g_psx_call_bail) {++heard_dropped;continue;}
        uint32_t saved[1024],scratch[256];
        const uint32_t base=(top-4096)&~3u;
        for(unsigned k=0;k<1024;++k) saved[k]=psx_mod_read_word(base+4*k);
        for(unsigned k=0;k<256;++k) scratch[k]=psx_mod_read_word(0x1f800000+4*k);
        CPUState call=*cpu;call.pc=0;call.gpr[29]=top-0x100;call.gpr[31]=0x800000fc;
        call.gpr[4]=v.id;call.gpr[5]=v.actor+4;call.gpr[6]=0x800;call.gpr[7]=0;
        guest_busy=true;psx_mod_host_call_begin();psx_dispatch_call(&call,0x8006b270,0x800000fc);psx_mod_host_call_end();guest_busy=false;
        for(unsigned k=0;k<1024;++k) if(psx_mod_read_word(base+4*k)!=saved[k]) psx_mod_write_word(base+4*k,saved[k]);
        for(unsigned k=0;k<256;++k) if(psx_mod_read_word(0x1f800000+4*k)!=scratch[k]) psx_mod_write_word(0x1f800000+4*k,scratch[k]);
        ++heard_played;
    }
}
// D17BF8A (developer, DNTTK_CROWD_DRAW_BOUND=1): the cost bound of a crowd
// draw. The actor renderer 0x80032e78 (kind 2) returns at once for a dormant
// enemy, so it is not drawn at all; every other actor draws as before. Only
// for measuring what a host crowd path can take off the emulation thread
// (note 586); the entry hooks inside the routine do not run for those actors.
static uint64_t crowd_bound_skips=0;
static int crowd_bound_draw(CPUState* cpu,uint32_t) {
    if(!enemy_reach_live() || !reach_dormant(cpu->gpr[5])) return 0;
    ++crowd_bound_skips;
    cpu->pc=cpu->gpr[31];
    return 1;
}
static void crowd_bound_register() {
    const char* t=std::getenv("DNTTK_CROWD_DRAW_BOUND");
    if(!t || std::strcmp(t,"1")) return;
    if(dirty_ram_register_native_function(0x80032e78u,crowd_bound_draw))
        std::fprintf(stderr,"ttk: developer crowd draw bound (dormant enemies not drawn)\n");
    std::atexit([]{std::fprintf(stderr,"[TTK crowd bound] %llu dormant draws skipped\n",(unsigned long long)crowd_bound_skips);});
}
static void reach_restore() {
    for(const auto& s:reach_swaps) if(!psx_mod_read_byte(s.actor+0x15)) psx_mod_write_byte(s.actor+0x15,s.cls);
    reach_swaps.clear();
}
// Actor prep (a0 the actor), from the actor loop only.
static void reach_hold(CPUState* cpu) {
    const uint32_t ra=cpu->gpr[31],actor=cpu->gpr[4];
    if((ra!=0x80025be0u && ra!=0x80025c58u) || reach_actors.empty() || !reach_dormant(actor)) return;
    const uint8_t cls=psx_mod_read_byte(actor+0x15);
    if(!cls) return;
    reach_swaps.push_back({actor,cls});
    psx_mod_write_byte(actor+0x15,0);
    ++reach_held;
}
// The empty class handler (a0 the actor) and the call after the loop.
static void reach_release(CPUState* cpu) {
    if(reach_swaps.empty()) return;
    const uint32_t actor=cpu->gpr[4];
    for(size_t i=0;i<reach_swaps.size();++i) if(reach_swaps[i].actor==actor) {
        psx_mod_write_byte(actor+0x15,reach_swaps[i].cls);
        reach_swaps.erase(reach_swaps.begin()+i);
        return;
    }
}
static const char* sleeping_debug_json();
static const char* far_hits_debug_json();
static const char* enemy_reach_debug_json() {
    static char buffer[3072];
    unsigned dormant=0;for(const auto& a:reach_actors) dormant+=a.dormant;
    std::snprintf(buffer,sizeof buffer,"{\"spawn_in\":%llu,\"spawn_out\":%llu,\"kept\":%llu,\"removed\":%llu,\"refusals\":%llu,"
        "\"held\":%llu,\"woken\":%llu,\"healed\":%llu,\"churn\":%llu,\"spared\":%llu,\"yielded\":%llu,\"waiting\":%llu,\"engaged\":%u,\"slots\":{\"grown\":%llu,\"restored\":%llu,\"refused\":%llu,\"heap_low\":%u},\"spawned\":%u,\"dormant\":%u,\"live\":%u,\"cap\":%u,\"tier\":{\"on\":%s,\"demoted\":%llu,\"promoted\":%llu,\"why\":[%u,%u,%u,%u,%u,%u,%u,%u]},\"sleeping\":%s,\"far_hits\":%s,\"pool\":%s,\"keep\":{\"on\":%s,\"entries\":%u,\"tests\":%llu},\"hazard\":{\"hits\":%llu,\"reported\":%u,\"last\":\"%s\"},\"noise\":{\"unheard\":%llu,\"restored\":%llu,\"voices_refused\":%llu,\"heard_delayed\":%llu,\"heard_played\":%llu,\"heard_dropped\":%llu}}",
        (unsigned long long)reach_spawn_in,(unsigned long long)reach_spawn_out,(unsigned long long)reach_kept,
        (unsigned long long)reach_removed,(unsigned long long)reach_refusals,(unsigned long long)reach_held,
        (unsigned long long)reach_woken,(unsigned long long)reach_healed,(unsigned long long)reach_churn,(unsigned long long)reach_spared,(unsigned long long)reach_yielded,(unsigned long long)reach_waiting,(unsigned)reach_engaged.size(),(unsigned long long)slots_grown,(unsigned long long)slots_restored,(unsigned long long)slots_refused,slots_heap_low,(unsigned)reach_actors.size(),dormant,psx_mod_read_half(0x800c56a4),psx_mod_read_half(0x800c56a8),tier_on()?"true":"false",(unsigned long long)tier_demoted,(unsigned long long)tier_promoted,tier_why[0],tier_why[1],tier_why[2],tier_why[3],tier_why[4],tier_why[5],tier_why[6],tier_why[7],sleeping_debug_json(),far_hits_debug_json(),enemy_pool_debug_json(),reach_keep_on()?"true":"false",(unsigned)(sizeof reach_keep_list/sizeof reach_keep_list[0]),(unsigned long long)reach_keep_tests,(unsigned long long)reach_hazard_hits,(unsigned)reach_hazard_rows.size(),reach_hazard_last.c_str(),
        (unsigned long long)reach_unheard,(unsigned long long)reach_ear_restored,(unsigned long long)reach_voice_refused,
        (unsigned long long)heard_delayed,(unsigned long long)heard_played,(unsigned long long)heard_dropped);
    return buffer;
}
