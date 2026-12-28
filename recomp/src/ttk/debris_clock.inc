// D23AS: cosmetic debris off the emulated clock (Modernized).
//
// When explosives kill a group, the game's particle system (live list
// 0x800dd7f0, free list 0x800dd7f8, created by 0x8008f150 from a descriptor,
// updated by the walk 0x8008ee34 -> per particle 0x8008e668 from the world
// update 0x8008f040, drawn by 0x8008efd0) holds a few hundred gibs and debris
// pieces. Each one moves, spins, looks up its cell and traces its path
// through the level every update: 1.0-2.2M emulated cycles an update against
// about 50k normally, so the game fell from 30 to 8-12 updates a second for
// about 1.5 s (note 633). The thrown explosives use the same system.
//
// This file takes over the walk (15 instructions, ported exactly) and runs
// the original per-particle routine for every particle through the
// dispatcher: gameplay particles exactly as before, cosmetic ones inside a
// psx_cycles_free span, so their exact original motion and collision no
// longer charge the emulated CPU. The effect draws below run the same way.
// The particle data, the order of updates and the drawing are unchanged.
//
// Cosmetic means made by one of the explosion debris and gib creators below
// (call sites of 0x8008f150, from the census): a record is marked when one of
// them makes it and unmarked when anything else does. The thrown weapons'
// particles (0x80071764), other or unknown creators, and every record alive
// at a savestate load stay on the emulated clock.
//
// Developer: DNTTK_DEBRIS_CENSUS=1 logs each particle creator (its caller and
// descriptor flags), the live records by creator and the cycles each effect
// draw takes back.

extern "C" PSX_RL uint64_t s_frame_count;
namespace debris {

struct Src {uint64_t n=0; u32 flags_or=0, flags_and=0xffffffffu;};
std::map<u32,Src> by_caller;   // census: creator call site -> descriptors
std::unordered_map<u32,u32> tag;   // record -> creator call site (census)

constexpr u32 cosmetic_sites[]={
    0x8006d678u,   // explosion debris (flags 0x406)
    0x8006d814u,   // explosion sparks and chunks (0x700-0x707)
    0x8009be24u,   // gib burst (0x04002700-0x0400270f)
    0x8009d8c4u,0x8009e880u,0x8009ed74u,   // body parts (0x0d010700)
};
// D23AV: spent casings and enemy rocket smoke (note 636). The casing
// creator 0x800726b8 (weapon table 0x800c4590, flags 0x0501070x, kind 5:
// they bounce with collision) and the rocket trail 0x800704a4 (from the
// rocket mover 0x80070568, flags 0x0400330c, kind 12) only build a
// descriptor and make the record (the casing one then asks the water query
// and may sink it); nothing keeps the pointer, and only the list manager,
// the walk and the draw read the list. DNTTK_CASING_CLOCK=0 keeps them
// billed (developer A/B).
constexpr u32 trail_sites[]={
    0x800727f8u,   // spent casings
    0x80070550u,   // enemy rocket smoke
};
bool trails=true;
bool on=false, census=false, in_walk=false, in_create=false;
PSX_RL bool free_open=false;   // a psx_cycles_free span is open (they do not nest)
PSX_RL_COPY(free_open)
uint64_t creates_free=0, create_cycles_back=0;
std::unordered_map<u32,bool> cosmetic_rec;   // record -> made by a cosmetic site
PSX_RL_OBJ std::unordered_map<u32,u32> generation;      // record -> creation count (redraw blending)
PSX_RL_COPY(generation)
u32 creations=0;
uint32_t loads_seen=0;
void sync_loads() {
    const uint32_t l=psx_mod_savestate_loads();
    if(l!=loads_seen) {loads_seen=l;cosmetic_rec.clear();tag.clear();generation.clear();}
}
uint64_t walks=0, parts=0, free_parts=0, cycles_back=0;

// The creator 0x8008f150 (a0 the descriptor, its +0 the flags; the only
// caller of the allocator 0x8008ce24, so every record is made here): the
// original runs through the entry, off the clock for a cosmetic call site,
// and the new record is marked by its call site. It never declines in game
// code, so a reused record is always marked afresh.
int create(CPUState* c,u32) {
    if(c->write_word!=psx_write_word || c->write_half!=psx_write_half || c->write_byte!=psx_write_byte) return 0;
    if(in_create) return 0;
    sync_loads();
    const u32 ret=c->gpr[RA],site=ret-8u,flags=census?psx_read_word(c->gpr[A0]):0u;
    bool cos=false;for(u32 a:cosmetic_sites) cos|=a==site;
    if(trails) for(u32 a:trail_sites) cos|=a==site;
    const bool span=cos && !free_open && !psx_mod_replay_active();
    in_create=true;psx_mod_host_call_begin();
    if(span) {psx_cycles_free_begin();free_open=true;}
    psx_dispatch_call(c,0x8008f150u,ret);
    if(span) {free_open=false;create_cycles_back+=psx_cycles_free_end();++creates_free;}
    psx_mod_host_call_end();in_create=false;
    c->pc=ret;
    if(const u32 r=c->gpr[V0]) {
        cosmetic_rec[r]=cos;generation[r]=++creations;
        if(census) tag[r]=site;
    }
    if(census) {Src& s=by_caller[site];++s.n;s.flags_or|=flags;s.flags_and&=flags;}
    return 1;
}

// The walk 0x8008ee34 (a0 the first record, a1 the step), exactly:
//   for(r=a0;r;r=next) {next=r->next; if(0x8008e668(r,a1)) {0x8008cdfc(r);0x8008ce64(r);} ++n;} return n;
// with the original's frame (0x28 bytes; s0-s3 and ra saved as it saves them).
constexpr u32 per_part=(9u*400u)/256u+6u, per_removal=(4u*400u)/256u, entry_exit=(18u*400u)/256u+30u;
int walk_port(CPUState* c);
int check_every=0;uint64_t checks=0,check_diffs=0,check_kernel=0;
// Developer (DNTTK_DEBRIS_CHECK=N): every Nth walk runs the original, then
// the port from the same state, compares RAM, scratchpad and registers, and
// keeps the original's result.
int walk_checked(CPUState* c) {
    ++checks;
    const u32 ret=c->gpr[RA];
    const CPUState c0=*c;
    static Image before,orig,mine;
    take(before);
    in_walk=true;psx_mod_host_call_begin();psx_dispatch_call(c,0x8008ee34u,ret);psx_mod_host_call_end();in_walk=false;
    const CPUState c1=*c;
    take(orig);
    put(before);
    std::memcpy(c->gpr,c0.gpr,sizeof c->gpr);c->hi=c0.hi;c->lo=c0.lo;
    std::memcpy(c->gte_data,c0.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c0.gte_ctrl,sizeof c->gte_ctrl);
    walk_port(c);
    take(mine);
    char what[200]="";unsigned words=0,kernel=0;
    for(int i=1;i<32;++i) if(i!=26 && i!=27 && c->gpr[i]!=c1.gpr[i] && !*what) std::snprintf(what,sizeof what,"gpr %d %08X vs %08X",i,c->gpr[i],c1.gpr[i]);
    // Below 0x10000 is the BIOS kernel's interrupt state and exception frame:
    // it differs when an interrupt lands at another point, as it does when the
    // emulated clock is spared. Counted, not a divergence of the game.
    for(u32 i=0;i<0x200000u;i+=4) if(std::memcmp(&mine.ram[i],&orig.ram[i],4)) {
        if(i<0x10000u) {++kernel;continue;}
        ++words;
        if(words<=12) std::fprintf(stderr,"[debris check]   %08X\n",0x80000000u+i);
        if(!*what) {u32 a,b;std::memcpy(&a,&mine.ram[i],4);std::memcpy(&b,&orig.ram[i],4);
            std::snprintf(what,sizeof what,"ram %08X %08X vs %08X (sp %08X)",0x80000000u+i,a,b,c0.gpr[SP]);}
    }
    for(u32 i=0;i<256;++i) if(mine.pad[i]!=orig.pad[i]) {++words;if(!*what) std::snprintf(what,sizeof what,"scratch %08X",0x1f800000u+4*i);}
    if(kernel) ++check_kernel;
    if(*what) {++check_diffs;std::fprintf(stderr,"[debris check] walk %llu differs: %s (%u words)\n",(unsigned long long)checks,what,words);}
    put(orig);
    std::memcpy(c->gpr,c1.gpr,sizeof c->gpr);c->hi=c1.hi;c->lo=c1.lo;
    std::memcpy(c->gte_data,c1.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c1.gte_ctrl,sizeof c->gte_ctrl);
    c->pc=ret;
    return 1;
}

int walk(CPUState* c,u32) {
    if(c->write_word!=psx_write_word || c->write_half!=psx_write_half || c->write_byte!=psx_write_byte) return 0;
    if(in_walk) return 0;
    if(check_every && ++walks%check_every==0) return walk_checked(c);
    return walk_port(c);
}

int walk_port(CPUState* c) {
    const u32 ret=c->gpr[RA],sp0=c->gpr[SP],sp=sp0-0x28u;
    const u32 s0=c->gpr[S0],s1=c->gpr[S1],s2=c->gpr[S2],s3=c->gpr[S3];
    psx_write_word(sp+0x1cu,s3);psx_write_word(sp+0x18u,s2);psx_write_word(sp+0x10u,s0);
    psx_write_word(sp+0x20u,ret);psx_write_word(sp+0x14u,s1);
    const u32 step=c->gpr[A1];
    u32 r=c->gpr[A0],n=0;
    in_walk=true;psx_mod_host_call_begin();
    c->gpr[SP]=sp;c->gpr[S3]=step;c->gpr[S2]=0;
    bool free_span=false;
    uint64_t loop_cyc=entry_exit;
    sync_loads();
    static const bool all_billed=std::getenv("DNTTK_DEBRIS_BILLED")!=nullptr;   // developer: the port alone
    const bool free_ok=!all_billed && !free_open && !psx_mod_replay_active();
    if(!check_every) ++walks;
    while(r) {
        const u32 next=psx_read_word(r);
        const auto it=cosmetic_rec.find(r);
        const bool cosmetic=free_ok && it!=cosmetic_rec.end() && it->second;
        if(cosmetic!=free_span) {
            if(cosmetic) psx_cycles_free_begin(); else cycles_back+=psx_cycles_free_end();
            free_span=free_open=cosmetic;
        }
        c->gpr[S0]=r;c->gpr[S1]=next;c->gpr[A0]=r;c->gpr[A1]=step;c->gpr[RA]=0x8008ee6cu;
        psx_dispatch_call(c,0x8008e668u,0x8008ee6cu);
        ++n;c->gpr[S2]=n;   // the original counts in the delay slot, before the removal
        const bool removed=c->gpr[V0]!=0;
        if(removed) {
            c->gpr[A0]=r;c->gpr[RA]=0x8008ee7cu;psx_dispatch_call(c,0x8008cdfcu,0x8008ee7cu);
            c->gpr[A0]=r;c->gpr[RA]=0x8008ee84u;psx_dispatch_call(c,0x8008ce64u,0x8008ee84u);
        }
        if(!cosmetic) loop_cyc+=per_part+(removed?per_removal:0u);
        ++parts;free_parts+=cosmetic;
        r=next;
    }
    if(free_span) {cycles_back+=psx_cycles_free_end();free_open=false;}
    // The loop's own instructions, billed as the fast CPU timing bills the
    // original (400/256 cycles an instruction, 6 a RAM load) for every
    // particle on the clock: 9 instructions and a load a particle, 4 more for
    // a removal, 18 and 5 loads for the entry and exit.
    if(free_ok) {psx_cyc_batch_flush();psx_advance_cycles((u32)loop_cyc);}
    psx_mod_host_call_end();in_walk=false;
    c->gpr[V0]=n;c->gpr[RA]=ret;c->gpr[SP]=sp0;
    c->gpr[S0]=s0;c->gpr[S1]=s1;c->gpr[S2]=s2;c->gpr[S3]=s3;
    c->pc=ret;
    if(census) {
        static uint64_t last_walk=0;
        if(walks-last_walk>=30) {
            last_walk=walks;
            std::map<u32,unsigned> live;unsigned untagged=0;
            for(u32 p=psx_read_word(0x800dd7f0u),k=0;p && k<1024;p=psx_read_word(p),++k) {
                auto it=tag.find(p);if(it==tag.end()) ++untagged; else ++live[it->second];
            }
            std::fprintf(stderr,"[debris census] live by creator:");
            for(auto& kv:live) std::fprintf(stderr," %08x=%u",kv.first,kv.second);
            std::fprintf(stderr," untagged=%u\n",untagged);
        }
    }
    return 1;
}

// The effect draws of the view composition's tail (0x8002e7f0-0x8002e828):
// the particle draw walk 0x8008eeb0 (called from 0x8008efd0), the decal queue
// 0x8009b750 (blood and scorch decals, note 348), the bullet holes and blood
// objects 0x800a29a4 (notes 418, 348) and the effect lists 0x800390b0 and
// 0x80038e5c. Each runs through its entry inside a psx_cycles_free span: the
// same instructions, the same GPU packets and the same writes, without
// charging the emulated CPU. After a grenade blast they cost 0.6-0.9M cycles
// an update, enough on their own to hold the game at 20 updates a second.
// Not while a redraw worker replays or captures the frame (wrapped writes, as
// native_draw checks): those run the original.
constexpr u32 effect_draws[]={0x8008eeb0u,0x8009b750u,0x800390b0u,0x800a29a4u,0x80038e5cu};

// D23AT: breaking objects (note 634). When an object breaks apart (the
// wicker baskets of HOG HEAVEN, gibbed enemies), the death routine 0x80097418
// calls the shatter 0x800a072c: for each piece of the object's model,
// 0x800a0614 -> 0x800a0204 / 0x800a043c -> 0x8009efa8 / 0x8009fa3c ->
// 0x8009e5c0 / 0x8009eab4 fill one entry of the burning-piece table
// (0x800df0f0, 128 entries of 0x5c bytes, allocated by 0x8009daec) and make
// one cosmetic particle (the creator sites above). Six baskets make 168
// pieces: 0.95M emulated cycles in the blast's update. Every update the
// table's tick 0x8009db98 (from the world update at 0x80025c94) moves the
// pieces' flames, queues their fire sprites (0x8009b7fc) and starts their
// crackle (0x8006b270); only the effect list draw 0x800390b0 reads the
// table. Neither writes anything but the table, the new particles, the
// random seed and saved GTE registers, so both run through their entries
// inside a free span like the draws above.
constexpr u32 shatter_work[]={0x800a072cu,0x8009db98u};
uint64_t shatters=0, shatter_cycles_back=0;
int shatter_call(CPUState* c,u32 address) {
    if(c->write_word!=psx_write_word || c->write_half!=psx_write_half || c->write_byte!=psx_write_byte) return 0;
    if(free_open || psx_mod_replay_active()) return 0;
    const u32 ret=c->gpr[RA];
    psx_mod_host_call_begin();psx_cycles_free_begin();free_open=true;
    psx_dispatch_call(c,address,ret);
    free_open=false;const uint64_t back=psx_cycles_free_end();psx_mod_host_call_end();
    shatter_cycles_back+=back;++shatters;
    c->pc=ret;
    if(census && back>100000) std::fprintf(stderr,"[debris meter] field %llu: %08x took back %llu\n",
        (unsigned long long)s_frame_count,address,(unsigned long long)back);
    return 1;
}

PSX_RL bool in_draw=false;
PSX_RL_COPY(in_draw)
PSX_RL uint64_t draws=0, draw_cycles_back=0;
PSX_RL_COPY(draws) PSX_RL_COPY(draw_cycles_back)
int effect_draw(CPUState* c,u32 address) {
    if(c->write_word!=psx_write_word || c->write_half!=psx_write_half || c->write_byte!=psx_write_byte) return 0;
    if(in_draw || free_open || psx_mod_replay_active()) return 0;
    const u32 ret=c->gpr[RA];
    in_draw=true;psx_mod_host_call_begin();psx_cycles_free_begin();free_open=true;
    psx_dispatch_call(c,address,ret);
    free_open=false;const uint64_t back=psx_cycles_free_end();psx_mod_host_call_end();in_draw=false;
    draw_cycles_back+=back;++draws;
    c->pc=ret;
    if(census) {   // developer meter: cycles each draw took back, per update
        static std::map<u32,uint64_t> meter;static uint64_t calls=0;
        meter[address]+=back;
        if(address==effect_draws[0] && ++calls%15==0) {
            std::fprintf(stderr,"[debris meter] field %llu:",(unsigned long long)s_frame_count);
            for(auto& kv:meter) std::fprintf(stderr," %08x=%llu",kv.first,(unsigned long long)(kv.second/15));
            std::fputc('\n',stderr);meter.clear();
        }
    }
    return 1;
}

// Developer (DNTTK_CYCLE_FUNCS=addr,...): the emulated cycles each listed
// function takes, callees included, printed for each field over 200k.
std::map<u32,uint64_t> fn_cyc;std::map<u32,unsigned> fn_n;std::set<u32> fn_busy;
uint64_t fn_last_field=0;
int cycle_fn(CPUState* c,u32 address) {
    if(c->write_word!=psx_write_word || fn_busy.count(address)) return 0;
    if(s_frame_count!=fn_last_field) {
        uint64_t t=0;for(auto& kv:fn_cyc) t=std::max(t,kv.second);
        if(t>200000) {
            std::fprintf(stderr,"[cycle fn] field %llu:",(unsigned long long)fn_last_field);
            for(auto& kv:fn_cyc) std::fprintf(stderr," %08x=%llu/%u",kv.first,(unsigned long long)kv.second,fn_n[kv.first]);
            std::fputc('\n',stderr);
        }
        fn_cyc.clear();fn_n.clear();fn_last_field=s_frame_count;
    }
    const u32 ret=c->gpr[RA];
    fn_busy.insert(address);psx_mod_host_call_begin();
    psx_cyc_batch_flush();const uint64_t t0=psx_get_cycle_count();
    psx_dispatch_call(c,address,ret);
    psx_cyc_batch_flush();fn_cyc[address]+=psx_get_cycle_count()-t0;++fn_n[address];
    psx_mod_host_call_end();fn_busy.erase(address);
    c->pc=ret;
    return 1;
}

void report() {
    if(check_every) std::fprintf(stderr,"[debris check] %llu walks checked, %llu differ (%llu with BIOS kernel interrupt state moved only)\n",(unsigned long long)checks,(unsigned long long)check_diffs,(unsigned long long)check_kernel);
    std::fprintf(stderr,"[debris] effect draws %llu off the clock, cycles taken back %llu\n",(unsigned long long)draws,(unsigned long long)draw_cycles_back);
    std::fprintf(stderr,"[debris] walks %llu, particles %llu, off the clock %llu, cycles taken back %llu\n",
        (unsigned long long)walks,(unsigned long long)parts,(unsigned long long)free_parts,(unsigned long long)cycles_back);
    std::fprintf(stderr,"[debris] shatters and piece ticks %llu off the clock, cycles taken back %llu\n",(unsigned long long)shatters,(unsigned long long)shatter_cycles_back);
    std::fprintf(stderr,"[debris] cosmetic creations %llu off the clock, cycles taken back %llu\n",(unsigned long long)creates_free,(unsigned long long)create_cycles_back);
    if(census) for(auto& kv:by_caller)
        std::fprintf(stderr,"[debris census] creator %08x: %llu made, flags all %08x any %08x (kind %u)\n",kv.first,
            (unsigned long long)kv.second.n,kv.second.flags_and,kv.second.flags_or,kv.second.flags_and&0x1fu);
}

}  // namespace debris
