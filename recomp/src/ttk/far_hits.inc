// D17BF2/D17BF1 far hits (Modernized "extended" draw distance; Vanilla and
// "original" are unchanged). Included after sleeping_enemies.inc. Note 564.
//
// Extended draw distance shows enemies far past where the original let them
// exist (D17AQ keeps real enemies out to the extended limit, D17BF draws the
// rest asleep). Two things stopped Duke reaching them:
//
// 1. Round range. Rounds move in 0x8006ed5c: each update adds the step (+0x46,
//    speed +0x44 times the frame scale 0x800d21fc) to the travel counter +0x40
//    and ends the round once the counter passes its kind's range, word +0x1c of
//    the projectile type table 0x800c4bc0 (64-byte entries, kind byte +0x30):
//    32767 for bullets, 25000 for several others, 3072 for flames. The counter
//    does nothing else (every type's falloff distance +0x20 is 0, so damage
//    never depends on it). Rocket kinds move in 0x80070568, which has no range
//    check (only the life +0x32). For Duke's own rounds of a kind whose range
//    is at least 25000, the round sweep 0x8006dd2c, called from 0x8006ed5c
//    (ra 0x8006efc0) after that update's range check, takes the part of this
//    update's step that would exceed the far range out of the counter again:
//    it grows by step * range / far, so the round's own range is used up over
//    the far range: the extended view limit times 1.16 (a target at the edge
//    of a 60-degree half view is 1/cos(30) farther than the view depth). Speed,
//    spread, damage and the hit tests are the original's; enemy rounds and
//    short kinds (flames) keep their range.
// 2. Sleeping copies (D17BF) had no body. Before any of Duke's projectiles is
//    swept (rounds, rockets, bolts: 0x8006dd2c from 0x8006ed5c, 0x80070568 and
//    0x8006ddb8), its path this update is tested against each copy; a path
//    that passes within reach of one creates the real enemy there first, with
//    the creation the spawner itself uses (0x80098f3c on the copy's row), so
//    the original sweep that follows meets it and hits it with its own model
//    test, walls and damage. At the cap (0x800c56a4 of 0x800c56a8) the
//    farthest dormant enemy that is not hurt or held by a script gives way
//    (0x80098d70, the removal the replacement uses); if none can, the round
//    passes and the copy sleeps on. A copy made real by a near miss is an
//    ordinary dormant D17AQ enemy (it stands still and may give way again);
//    one the round hurts wakes for good (enemy_reach.inc keeps it).
// Developer: DNTTK_ROUND_RANGE=original keeps the original range;
// DNTTK_FAR_WAKE=0 leaves copies untouchable; console "farhits".
static constexpr uint32_t projectile_table=0x800da978,projectile_end=0x800dcd78,projectile_types=0x800c4bc0;
static const DistanceGuard far_guards[]={
    {0x8006ed5c,0xc0,"b87345c23d52f862d1b5ade375c84be0afb4fd3718f023564695f9371bccd2f9"},   // the round update's range check
    {0x8006efa0,0x30,"bcee69d8d6c62aaca61bb1a5397ef1a9c340dfd994b3f3358226ce946d4a406b"},   // its sweep call
    {0x80098f3c,0x40,"ae43313fa6f82a0c9ecc9e7dc1c3040d88f8846f592242e49654a14b2046a154"},   // spawner creation
    {0x80098d70,0x40,"cd1f161338f229d66741ebc56f66ddd01fbef9b36323fe6a97275e6fead35842"},   // spawner removal
};
static PSX_RL_OBJ std::array<std::vector<uint32_t>,4> far_words;
PSX_RL_COPY(far_words)
static std::atomic<int> far_override{-1};   // console: -1 default, 0 off, 1 on
static PSX_RL uint64_t far_stretched=0,far_rounds=0,far_wakes=0,far_wake_fail=0,far_wake_full=0,far_wake_yield=0,far_tests=0,far_refusals=0;
PSX_RL_COPY(far_stretched) PSX_RL_COPY(far_rounds) PSX_RL_COPY(far_wakes) PSX_RL_COPY(far_wake_fail)
PSX_RL_COPY(far_wake_full) PSX_RL_COPY(far_wake_yield) PSX_RL_COPY(far_tests) PSX_RL_COPY(far_refusals)
static int32_t far_last_range=0;
static PSX_RL uint32_t far_last_yield=0;
PSX_RL_COPY(far_last_yield)
static bool far_range_enabled() {
    static const bool v=[]{const char* t=std::getenv("DNTTK_ROUND_RANGE");return !t || std::strcmp(t,"original");}();
    const int o=far_override.load(std::memory_order_relaxed);
    return (o<0?v:o!=0) && input_modernized() && draw_distance_extended();
}
static bool far_wake_enabled() {
    static const bool v=[]{const char* t=std::getenv("DNTTK_FAR_WAKE");return !t || std::strcmp(t,"0");}();
    const int o=far_override.load(std::memory_order_relaxed);
    return (o<0?v:o!=0) && sleeping_live() && enemy_reach_live();
}
static bool far_projectile(uint32_t p) {
    return p>=projectile_table && p<projectile_end && !((p-projectile_table)%0x60) && psx_mod_read_word(p+0x10)==player;
}
// The far range: the extended view limit, out to the edge of the view.
static int32_t far_range() {
    const double limit=reach_extended();
    return (int32_t)std::lround((limit>0?limit:65535.0)*1.16);
}
static void far_stretch(uint32_t p) {
    const uint32_t kind=psx_mod_read_byte(p+0x30);
    if(kind>=0x25) return;
    const int32_t range=(int32_t)psx_mod_read_word(projectile_types+64*kind+0x1c),far=far_range();
    if(range<25000 || range>=far) return;
    const int32_t step=psx_mod_read_half(p+0x46),travel=(int32_t)psx_mod_read_word(p+0x40);
    if(step<=0 || travel<step) return;
    // This update added step; keep step*range/far of it.
    const int32_t keep=(int32_t)((int64_t)step*range/far);
    psx_mod_write_word(p+0x40,(uint32_t)(travel-step+keep));
    far_last_range=far;++far_stretched;
}
// Shortest distance between segment p0-p1 and the vertical segment
// x=c[0], z=c[2], y in [ylo,yhi]; squared.
static double far_segment_column2(const double p0[3],const double p1[3],const double c[3],double ylo,double yhi) {
    // Sample-free: minimize over t in [0,1] the horizontal distance, then the
    // vertical gap at that t; refine with a few golden-section steps (the
    // function is convex in t for a column, the clamp keeps it unimodal).
    auto f=[&](double t){
        double q[3];for(int k=0;k<3;++k) q[k]=p0[k]+(p1[k]-p0[k])*t;
        const double dx=q[0]-c[0],dz=q[2]-c[2];
        const double dy=q[1]<ylo?ylo-q[1]:q[1]>yhi?q[1]-yhi:0;
        return dx*dx+dz*dz+dy*dy;
    };
    double a=0,b=1;const double g=0.6180339887498949;
    double x1=b-g*(b-a),x2=a+g*(b-a),f1=f(x1),f2=f(x2);
    for(int i=0;i<40;++i) {
        if(f1<f2) {b=x2;x2=x1;f2=f1;x1=b-g*(b-a);f1=f(x1);}
        else {a=x1;x1=x2;f1=f2;x2=a+g*(b-a);f2=f(x2);}
    }
    return std::min({f(0),f(1),f1,f2});
}
// yield: at the cap another enemy may give way (its removal unlinks it from
// the actor lists, D17BF4: never inside a chained blast, whose walk 0x800a9d98
// holds the next node across the hit).
static bool far_wake_row(CPUState* cpu,uint32_t row,bool yield=true) {
    const uint32_t duke=player+4;far_last_yield=0;
    if((int32_t)(int16_t)psx_mod_read_half(0x800c56a4)>=(int32_t)(int16_t)psx_mod_read_half(0x800c56a8)) {
        if(!yield) {++far_wake_full;return false;}
        const uint32_t other=reach_yielding(duke,true);
        if(!other || other==row) {++far_wake_full;return false;}
        if(!cheat_call(cpu,0x80098d70,other) || (psx_mod_read_word(other+0x14)&1)) {++far_wake_fail;return false;}
        ++far_wake_yield;far_last_yield=other;
    }
    const uint32_t before=psx_mod_read_word(row+0x14);
    if(!cheat_call(cpu,0x80098f3c,row) || !(psx_mod_read_word(row+0x14)&1)) {
        psx_mod_write_word(row+0x14,before&~0x10u);   // a failed creation never disables the spawner for good
        ++far_wake_fail;return false;
    }
    const uint32_t actor=psx_mod_read_word(row+4);
    if(!guest_actor_ok(actor)) {++far_wake_fail;return false;}
    reach_note_created(row,actor);
    tier_hold_actor(actor);   // D17BF8B: woken by Duke, not demoted again at once
    ++far_wakes;
    if(far_wakes<=64) std::fprintf(stderr,"[TTK far hits] wake row %08x (gave way: %08x) flags %x->%x frame %u projectile %08x type %u actor %08x at %d,%d,%d\n",row,far_last_yield,before,psx_mod_read_word(row+0x14),psx_mod_read_word(0x800bcba4),cpu->gpr[4],psx_mod_read_word(row),actor,
        (int32_t)psx_mod_read_word(actor+4),(int32_t)psx_mod_read_word(actor+8),(int32_t)psx_mod_read_word(actor+12));
    return true;
}
static void far_wake(CPUState* cpu,uint32_t p) {
    const uint32_t n=sleep_table?psx_mod_read_word(sleep_table):0;
    if(!n || n>sleep_max) return;
    double p0[3],p1[3];
    for(int k=0;k<3;++k) {p0[k]=(int32_t)psx_mod_read_word(p+0x14+4*k);p1[k]=(int32_t)psx_mod_read_word(p+4+4*k);}
    // The path this update, lengthened by half a step at each end: the copy's
    // reach is generous, the original sweep decides the actual hit.
    double lo[3],hi[3];
    for(int k=0;k<3;++k) {lo[k]=std::min(p0[k],p1[k]);hi[k]=std::max(p0[k],p1[k]);}
    // D17BF8B: in a crowd every round passed several copies, and waking up to
    // two a round turned a whole horde real within seconds. In horde mode only the first
    // copy along the path whose body column the path crosses (0.6 of its
    // radius) wakes; the original sweep decides the hit.
    const double dx=p1[0]-p0[0],dy=p1[1]-p0[1],dz=p1[2]-p0[2],len2=dx*dx+dy*dy+dz*dz;
    uint32_t best_row=0;double best_t=2;
    const bool horde=horde_mode();unsigned woke=0;   // horde mode: the first copy only
    for(uint32_t i=0;i<n;++i) {
        const uint32_t e=sleep_table+16+16*i,row=psx_mod_read_word(e),a=psx_mod_read_word(e+4);
        if(!guest_data_ok(row,0x30) || !a || (psx_mod_read_word(row+0x14)&0x17)) continue;
        const double rad=std::max<double>(256,(int16_t)psx_mod_read_half(a+0x5a));
        double c[3];for(int k=0;k<3;++k) c[k]=(int32_t)psx_mod_read_word(a+4+4*k);
        // Body column: from the actor's position up two radii (y grows down)
        // and half a radius below; reach 1.25 radii.
        const double ylo=c[1]-2*rad,yhi=c[1]+0.5*rad,reach=(horde?0.6:1.25)*rad;
        if(c[0]+reach<lo[0] || c[0]-reach>hi[0] || c[2]+reach<lo[2] || c[2]-reach>hi[2] || yhi+reach<lo[1] || ylo-reach>hi[1]) continue;
        ++far_tests;
        if(far_segment_column2(p0,p1,c,ylo,yhi)>reach*reach) continue;
        if(!horde) {if(far_wake_row(cpu,row) && ++woke>=2) break;continue;}   // the D17BF1 rule (up to two a round)
        const double t=len2>0?std::clamp(((c[0]-p0[0])*dx+(c[1]-p0[1])*dy+(c[2]-p0[2])*dz)/len2,0.0,1.0):0.0;
        if(t<best_t) {best_t=t;best_row=row;}
    }
    if(best_row) far_wake_row(cpu,best_row);
}
// Round sweep entry (a0 the projectile).
static void far_hits_sweep(CPUState* cpu) {
    const uint32_t p=cpu->gpr[4],ra=cpu->gpr[31];
    if(psx_mod_replay_active() || guest_busy || g_precise_mode || g_ls_mode || g_psx_call_bail || !far_projectile(p)) return;
    const bool round=ra==0x8006efc0u,rocket=ra==0x8007067cu,other=ra==0x8006dec4u;
    if(!round && !rocket && !other) return;
    reach_duke_attacked();   // D17CA detector: Duke has a round in flight
    if(!code_identity(far_guards,far_words)) {++far_refusals;return;}
    if(round) {++far_rounds;if(far_range_enabled()) far_stretch(p);}
    if(far_wake_enabled() && psx_mod_read_word(0x800c27bc)==1) far_wake(cpu,p);
}
// D17BF4: blasts, flames and kicks that reach a sleeping copy (note 577).
// The radius damage 0x800a9bf8 (blasts) and the flame damage 0x800a9ee0 take
// a0 the center, a1 the radius and the source at sp+0x10. Both walk the
// center's room and its neighbors (room table *0x800da454, lists +0x48 and
// +0x4c) and test each actor with 0x800a9390: |actor+4 - center|^2 below
// radius^2 + R^2, R the actor's own size (the sphere list +0x44, or the
// model's +0x12); a blast also needs a clear line from the center to the
// actor (0x80060980). At their entry, before the walk, every copy inside the
// same reach (and, for a blast, on a clear line by that same 0x80060980) is
// made real with the spawner's creation, so the walk that follows meets it
// and hurts it through the type's own handler. The kick sphere 0x800a979c
// (Duke's ankle or the quick kick's point, radius 96) starts with the same
// reach test (then a model box test); its copies wake just before each call,
// with no line test (the sphere ignores walls, as the original does).
// Sources: Duke, Duke's own projectiles (flames, the rocket's blast), and an
// exploding object (0x80096c94, ra 0x80096c9c, a barrel and its chain: the copy wakes only
// into a free slot there, never by making another enemy give way, because
// the outer blast's walk may hold that enemy's node).
// Developer: DNTTK_FAR_TRACE=1 logs each blast and flame call and each copy
// it reaches.
static PSX_RL uint64_t far_area_calls[3]={},far_area_wakes[3]={},far_area_near=0,far_area_blocked=0,far_area_skipped=0;
PSX_RL_COPY(far_area_calls) PSX_RL_COPY(far_area_wakes) PSX_RL_COPY(far_area_near) PSX_RL_COPY(far_area_blocked)
PSX_RL_COPY(far_area_skipped)
static PSX_RL uint32_t far_los_block=0;
PSX_RL_COPY(far_los_block)
static const DistanceGuard far_area_guards[]={
    {0x800a9390,0x1a4,"dc91d6458c865ad87dd5537b9c0b4f118b9cb411a8028840b1f99a39c7d2319d"},   // the reach test
    {0x800a95f8,0x38,"263dc8978414a5991951289f0024b46384d401e3c2c2049b40debacab03803c2"},    // the blast walk's line test call
    {0x800a9bf8,0x1a0,"3b81bdd0a58d12153f6477b3dddbf7792f25de964c8834a362d9b5adbca2f650"},   // blast damage
    {0x800a9d98,0x148,"cd75915d1af68d775a8d5854b47551ae2894903c6de0d1fa9cd41086b71e3ea1"},   // flame walk
    {0x800a9ee0,0x18c,"836cac553e4c935a7ec24052d74aa753581ce7bf59097545d4848ddf3b59e65e"},   // flame damage
    {0x80096c74,0x28,"21ff72332ae2fef5f2b0a7a6c27f3cc3544ffc21687a4863770ec4757a9b20cd"},    // an exploding object's blast call
    {0x80060980,0x40,"98f07c6c4a8fdc036a2ddf00c0ffa865578f6a7eeb6924feb55cd64d549ec8e8"},    // the line test
};
static PSX_RL_OBJ std::array<std::vector<uint32_t>,7> far_area_words;
PSX_RL_COPY(far_area_words)
static bool far_trace() {static const bool v=[]{const char* t=std::getenv("DNTTK_FAR_TRACE");return t && !std::strcmp(t,"1");}();return v;}
// Game RAM, or the mod memory at physical 0x1f000000 (1 MB) that holds the
// stand-ins and their skeleton copies.
static bool far_mem(uint32_t a,uint32_t n) {
    const uint32_t phys=a&0x1fffffffu;
    return !(a&3) && (sleep_ram(a,n) || (phys>=0x1f000000u && phys+n<=0x1f800000u));
}
// The actor's own size as 0x800a9390 reads it: the largest sphere of its
// list (+0x44: count +4, 16-byte spheres from +8, radius +0xe) or, without
// one, its model's radius (+0x40 -> +0x12; types with flag 0x2000 keep a part
// list there instead, read here as the bounding radius +0x5a).
static double far_body_radius(uint32_t a) {
    const double bound=std::max<double>(64,(int16_t)psx_mod_read_half(a+0x5a));
    const uint32_t parts=psx_mod_read_word(a+0x44);
    if(parts) {
        if(!far_mem(parts,12)) return bound;
        const unsigned n=psx_mod_read_byte(parts+4);const uint32_t list=psx_mod_read_word(parts+8);
        if(!n || n>32 || !far_mem(list,16*n)) return bound;
        double r=0;for(unsigned i=0;i<n;++i) r=std::max<double>(r,(int16_t)psx_mod_read_half(list+16*i+0xe));
        return r>0?r:bound;
    }
    const uint32_t types=psx_mod_read_word(0x800d2660),type=psx_mod_read_half(a+0x2c),model=psx_mod_read_word(a+0x40);
    if(types<0x80010000u || types>0x801f0000u || type>=4096 || (psx_mod_read_word(types+28*type)&0x2000) || !far_mem(model,0x14)) return bound;
    const double r=(int16_t)psx_mod_read_half(model+0x12);
    return r>0?r:bound;
}
// A guest call with four register and two stack arguments (stack and
// scratch pad restored afterwards), for the blast's own line test.
static bool far_guest_call(CPUState* source,uint32_t address,const uint32_t (&args)[6],uint32_t& result) {
    const uint32_t top=source->gpr[29];
    if(guest_busy || top<0x801f4000 || top>0x801ffff0 || (top&3) || g_precise_mode || g_ls_mode || g_psx_call_bail) return false;
    uint32_t saved[1024],scratch[256];
    for(unsigned i=0;i<1024;++i) saved[i]=psx_mod_read_word(top-4096+4*i);
    for(unsigned i=0;i<256;++i) scratch[i]=psx_mod_read_word(0x1f800000+4*i);
    CPUState cpu=*source;cpu.pc=0;cpu.gpr[29]=top-0x100;cpu.gpr[31]=0x800000fc;
    for(int i=0;i<4;++i) cpu.gpr[4+i]=args[i];
    psx_mod_write_word(cpu.gpr[29]+0x10,args[4]);psx_mod_write_word(cpu.gpr[29]+0x14,args[5]);
    guest_busy=true;psx_mod_host_call_begin();psx_dispatch_call(&cpu,address,0x800000fc);psx_mod_host_call_end();guest_busy=false;
    const bool ok=cpu.pc==0 && !g_psx_call_bail;result=ok?cpu.gpr[2]:0;
    for(unsigned i=0;i<1024;++i) psx_mod_write_word(top-4096+4*i,saved[i]);
    for(unsigned i=0;i<256;++i) psx_mod_write_word(0x1f800000+4*i,scratch[i]);
    return ok;
}
// kind: 0 blast, 1 flame, 2 kick. center: a guest vector (s32 x, y, z).
static unsigned far_wake_area(CPUState* cpu,uint32_t centre,int32_t radius,int kind,bool yield) {
    if(!far_wake_enabled() || psx_mod_read_word(0x800c27bc)!=1 || !far_mem(centre,12) || radius<=0 || radius>0x4000) return 0;
    const uint32_t n=sleep_table?psx_mod_read_word(sleep_table):0;
    if(!n || n>sleep_max) return 0;
    ++far_area_calls[kind];
    double c[3];for(int k=0;k<3;++k) c[k]=(int32_t)psx_mod_read_word(centre+4*k);
    const double r2=(double)radius*radius;
    unsigned woke=0;double nearest2=-1;uint32_t nearest_row=0,nearest_actor=0;
    for(uint32_t i=0;i<n && woke<4;++i) {
        const uint32_t e=sleep_table+16+16*i,row=psx_mod_read_word(e),a=psx_mod_read_word(e+4);
        if(!guest_data_ok(row,0x30) || !far_mem(a,0x60) || (psx_mod_read_word(row+0x14)&0x17)) continue;
        double d2=0;for(int k=0;k<3;++k) {const double d=(int32_t)psx_mod_read_word(a+4+4*k)-c[k];d2+=d*d;}
        if(nearest2<0 || d2<nearest2) {nearest2=d2;nearest_row=row;nearest_actor=a;}
        // The walk's own reach test (0x800a979c starts with it too, then
        // tests the model's box; a copy woken by a near miss stays an
        // ordinary dormant enemy).
        const double R=far_body_radius(a),reach2=r2+R*R;
        if(d2>=reach2) continue;
        ++far_area_near;
        if(kind==0) {
            if(!far_los_block) far_los_block=psx_mod_alloc_guest_memory(64,16);
            uint32_t blocked=0;
            if(far_los_block) {
                for(unsigned k=0;k<64;k+=4) psx_mod_write_word(far_los_block+k,0);
                if(far_guest_call(cpu,0x80060980,{centre,a+4,far_los_block,far_los_block+0x10,far_los_block+0x20,far_los_block+0x30},blocked) && blocked) {++far_area_blocked;continue;}
            }
        }
        if(far_wake_row(cpu,row,yield)) {++woke;++far_area_wakes[kind];}
        if(far_trace()) std::fprintf(stderr,"[TTK far hits] %s near row %u at %.0f (reach %.0f) woke %d\n",kind==0?"blast":kind==1?"flame":"kick",
            (row-psx_mod_read_word(0x800de720))/0x30,std::sqrt(d2),std::sqrt(reach2),psx_mod_read_word(row+0x14)&1);
    }
    if(far_trace() && nearest_row) std::fprintf(stderr,"[TTK far hits] %s: %u copies, nearest row %u at %.0f (stand-in at %d,%d,%d, size %.0f, bound %d)\n",kind==0?"blast":kind==1?"flame":"kick",n,
        (nearest_row-psx_mod_read_word(0x800de720))/0x30,std::sqrt(nearest2),(int32_t)psx_mod_read_word(nearest_actor+4),(int32_t)psx_mod_read_word(nearest_actor+8),(int32_t)psx_mod_read_word(nearest_actor+12),far_body_radius(nearest_actor),(int16_t)psx_mod_read_half(nearest_actor+0x5a));
    return woke;
}
// Entry of 0x800a9bf8 / 0x800a9ee0.
static void far_area_entry(CPUState* cpu,bool blast) {
    if(psx_mod_replay_active() || guest_busy || g_precise_mode || g_ls_mode || g_psx_call_bail) return;
    const uint32_t sp=cpu->gpr[29],ra=cpu->gpr[31];
    if(sp<0x801f4000 || sp>0x801ffff0 || (sp&3)) return;
    const uint32_t source=psx_mod_read_word(sp+0x10);
    const bool duke=source==player || far_projectile(source),chained=blast && ra==0x80096c9cu;   // return address of the call at 0x80096c94
    if(far_trace() && far_area_calls[0]+far_area_calls[1]+far_area_skipped<400) std::fprintf(stderr,"[TTK far hits] %s ra %08x source %08x (type %u) radius %d at %d,%d,%d\n",blast?"blast":"flame",ra,source,
        sleep_ram(source,0x30)?psx_mod_read_half(source+0x2c):0,(int32_t)cpu->gpr[5],sleep_ram(cpu->gpr[4],12)?(int32_t)psx_mod_read_word(cpu->gpr[4]):0,
        sleep_ram(cpu->gpr[4],12)?(int32_t)psx_mod_read_word(cpu->gpr[4]+4):0,sleep_ram(cpu->gpr[4],12)?(int32_t)psx_mod_read_word(cpu->gpr[4]+8):0);
    if(!duke && !chained) {++far_area_skipped;return;}
    reach_duke_attacked();   // D17CA detector
    if(!far_wake_enabled() || !sleep_table || !psx_mod_read_word(sleep_table)) return;
    if(!code_identity(far_area_guards,far_area_words) || !code_identity(far_guards,far_words)) {++far_refusals;return;}
    far_wake_area(cpu,cpu->gpr[4],(int32_t)cpu->gpr[5],blast?0:1,!chained);
}
// The kick sphere 0x800a979c: the original kick's own call (its entry) or the
// host's call for the eye-view and third-person quick kicks (just before it).
static void far_kick(CPUState* cpu,uint32_t point,int32_t radius) {
    if(psx_mod_replay_active() || guest_busy || g_precise_mode || g_ls_mode || g_psx_call_bail || radius<=0 || radius>512) return;
    reach_duke_attacked();   // D17CA detector: a kick
    if(!far_wake_enabled() || !sleep_table || !psx_mod_read_word(sleep_table)) return;
    if(!code_identity(far_guards,far_words)) {++far_refusals;return;}
    far_wake_area(cpu,point,radius,2,true);
}
static void far_kick_entry(CPUState* cpu) {
    const uint32_t sp=cpu->gpr[29];
    if(sp<0x801f4000 || sp>0x801ffff0 || (sp&3) || psx_mod_read_word(sp+0x10)!=player) return;
    far_kick(cpu,cpu->gpr[4],(int32_t)cpu->gpr[5]);
}
// Auto aim and the beam lock (weapon_aim.cpp): copies as targets.
// D49H: the aim point is the one a live enemy of the type is aimed at, its
// aim center +0xec, which the actor renderer writes when it draws the copy
// (copies never move, so a written center stays current): pig cops 121-124
// units above the position +4, which is the body's center height, not its
// feet. Until the copy is drawn (+0xec still zero) the position itself. The
// earlier position minus the bounding radius +0x5a (1022 for a pig cop) sat
// about 900 units above the body: near copies drew auto aimed bolts 27-30
// degrees over the crowd into the ceiling. bodies (optional): the game's own
// size of the body (far_body_radius), for "a trace ending on a wall inside
// the body" (radii stays the bounding radius the beam lock's reach uses).
int far_copy_targets(uint32_t* rows,double (*points)[3],double* radii,int max,double* bodies) {
    if(!far_wake_enabled() || !sleep_table || max<=0) return 0;
    const uint32_t n=psx_mod_read_word(sleep_table);
    if(n>sleep_max) return 0;
    int out=0;
    for(uint32_t i=0;i<n && out<max;++i) {
        const uint32_t e=sleep_table+16+16*i,row=psx_mod_read_word(e),a=psx_mod_read_word(e+4);
        if(!guest_data_ok(row,0x30) || !far_mem(a,0x100) || (psx_mod_read_word(row+0x14)&0x17)) continue;
        const double rad=std::max<double>(256,(int16_t)psx_mod_read_half(a+0x5a));
        double pos[3],centre[3],d2=0;
        for(int k=0;k<3;++k) {
            pos[k]=(int32_t)psx_mod_read_word(a+4+4*k);centre[k]=(int32_t)psx_mod_read_word(a+0xec+4*k);
            d2+=(centre[k]-pos[k])*(centre[k]-pos[k]);
        }
        const bool drawn=d2<=rad*rad;
        for(int k=0;k<3;++k) points[out][k]=drawn?centre[k]:pos[k];
        if(bodies) bodies[out]=far_body_radius(a);
        rows[out]=row;radii[out]=rad;++out;
    }
    return out;
}
static PSX_RL uint64_t far_beam_wakes=0,far_beam_fail=0;
PSX_RL_COPY(far_beam_wakes) PSX_RL_COPY(far_beam_fail)
static PSX_RL uint64_t far_aim_copies=0;   // auto aim shots that took a copy (weapon_aim.cpp)
PSX_RL_COPY(far_aim_copies)
void far_note_aim_copy() {++far_aim_copies;}
uint32_t far_copy_wake(CPUState* cpu,uint32_t row) {
    if(!far_wake_enabled() || !guest_data_ok(row,0x30) || (psx_mod_read_word(row+0x14)&0x17) || !code_identity(far_guards,far_words)) {++far_beam_fail;return 0;}
    if(!far_wake_row(cpu,row,true)) {++far_beam_fail;return 0;}
    ++far_beam_wakes;return psx_mod_read_word(row+4);
}
// Developer "farhits probe": which copies Duke can see from where he stands
// (the game's own segment query from his eye to each copy's body), written to
// the log (row:distance:clear) with the count in the debug JSON.
static std::atomic<bool> far_probe_request{false};
static char far_probe_text[1024]="";
static unsigned far_probe_clear=0;
static void far_probe(CPUState* cpu) {
    if(!far_probe_request.exchange(false)) return;
    std::string out;unsigned clear=0;
    const uint32_t n=sleep_table?psx_mod_read_word(sleep_table):0;
    double eye[3];for(int k=0;k<3;++k) eye[k]=(int32_t)psx_mod_read_word(player+4+4*k);
    eye[1]-=1000;
    for(uint32_t i=0;i<n && i<sleep_max;++i) {
        const uint32_t e=sleep_table+16+16*i,row=psx_mod_read_word(e),a=psx_mod_read_word(e+4);
        if(!guest_data_ok(row,0x30) || !a) continue;
        const double rad=std::max<double>(256,(int16_t)psx_mod_read_half(a+0x5a));
        double c[3],hit[3];for(int k=0;k<3;++k) c[k]=(int32_t)psx_mod_read_word(a+4+4*k);
        c[1]-=rad;
        int kind=0;
        const bool ok=atlas_segment_query(cpu,eye,c,hit,kind);
        double d=0,h=0;for(int k=0;k<3;++k) {d+=(c[k]-eye[k])*(c[k]-eye[k]);h+=(c[k]-hit[k])*(c[k]-hit[k]);}
        const bool seen=ok && (kind==0 || h<=rad*rad*4);
        clear+=seen;
        char item[48];std::snprintf(item,sizeof item,"%s%u:%.0f:%d",out.empty()?"":";",(row-psx_mod_read_word(0x800de720))/0x30,std::sqrt(d),seen?1:0);
        if(out.size()+std::strlen(item)<sizeof far_probe_text-1) out+=item;
    }
    std::snprintf(far_probe_text,sizeof far_probe_text,"%s",out.c_str());far_probe_clear=clear;
    std::fprintf(stderr,"[TTK far hits] probe from %.0f,%.0f,%.0f: %u of %u copies in clear view: %s\n",eye[0],eye[1],eye[2],clear,n,far_probe_text);
}
static bool far_hits_console(const char* line,void (*say)(const char*)) {
    if(!std::strcmp(line,"farhits probe")) {far_probe_request.store(true);say("Far hits: probing the sleeping enemies in view (see the log)");return true;}
    if(!std::strncmp(line,"farhits hold",12)) {
        const char* v=line+12;while(*v==' ') ++v;
        char text[120];
        if(!*v || !std::strcmp(v,"off")) {reach_hold_row.store(-1);say("Far hits: no row held");return true;}
        const int r=std::atoi(v);
        if(r<0 || r>=512) {say("Usage: farhits hold ROW|off (developer: the spawner never creates that row; session only)");return true;}
        reach_hold_row.store(r);std::snprintf(text,sizeof text,"Far hits: row %d held asleep against the spawner (developer, session only)",r);say(text);return true;
    }
    if(std::strcmp(line,"farhits") && std::strncmp(line,"farhits ",8)) return false;
    const char* v=line[7]?line+8:"";
    if(!std::strcmp(v,"on")) far_override.store(1);
    else if(!std::strcmp(v,"off")) far_override.store(0);
    else if(!std::strcmp(v,"default")) far_override.store(-1);
    else if(*v) {say("Usage: farhits [on|off|default] (Duke's rounds reach the far view; far sleeping enemies wake when hit; session only)");return true;}
    char text[200];
    std::snprintf(text,sizeof text,"Far hits %s: round range %d, %llu far wakes (session only). Default on with Extended draw distance.",
        far_range_enabled()||far_wake_enabled()?"on":"off",far_range_enabled()?far_range():0,(unsigned long long)far_wakes);
    say(text);return true;
}
// D17BF8C step 1, Doom sight (horde mode only). An enemy's sight of Duke,
// 0x800a5958(a0 the looker, a1 a segment: start +0, end +0x10), runs the
// round segment query 0x8006d980 and sees Duke only when the first thing the
// segment hits is Duke (type 32). In a crowd that query tests and poses every
// enemy along the line, and close fighters look almost every update (note
// 588 section 7: about 7-8 ms an update per fighter in a crowd). As in Doom
// (P_CheckSight), other monsters do not block sight here: the world line test
// 0x80060980 alone, then Duke if his body lies on the segment. A native body
// on the D17BF10 table; it declines (the game's own routine runs) outside
// horde mode and Modernized extended, on a wrapped CPU or when the routine's
// bytes differ. DNTTK_DOOM_SIGHT=0 off.
static const DistanceGuard doom_sight_guards[]={
    {0x800a5958,0x74,"30afba7c9e3b1e55c3447ddd92f6f8b9dc4780a7ea6985bcb4ca813668c87ee8"},
    {0x80060980,0x40,"98f07c6c4a8fdc036a2ddf00c0ffa865578f6a7eeb6924feb55cd64d549ec8e8"},
};
extern "C" void psx_write_word(uint32_t addr,uint32_t val);   // the default store callbacks (memory.c)
extern "C" void psx_write_half(uint32_t addr,uint16_t val);
extern "C" void psx_write_byte(uint32_t addr,uint8_t val);
static std::array<std::vector<uint32_t>,2> doom_sight_words;
static uint64_t doom_sight_calls=0,doom_sight_seen=0,doom_sight_blocked=0,doom_sight_declined=0;
static uint32_t doom_sight_block=0;
static int doom_sight(CPUState* c,uint32_t) {
    static const bool on=[]{const char* t=std::getenv("DNTTK_DOOM_SIGHT");return !(t && !std::strcmp(t,"0"));}();
    if(!on || !horde_mode() || !enemy_reach_live() || guest_busy) return 0;
    if(c->write_word!=psx_write_word || c->write_half!=psx_write_half || c->write_byte!=psx_write_byte) return 0;
    if(!code_identity(doom_sight_guards,doom_sight_words)) {++doom_sight_declined;return 0;}
    const uint32_t seg=c->gpr[5];
    if(!guest_data_ok(seg,0x20) && !((seg&0x1fffffffu)>=0x1f800000u && (seg&0x1fffffffu)+0x20<=0x1f800400u)) {++doom_sight_declined;return 0;}
    if(!doom_sight_block) {++doom_sight_declined;return 0;}
    // The segment's ends, copied out of the caller's frame (the nested call
    // uses the stack below it), then the line test's four outputs.
    const uint32_t pts=doom_sight_block+0x40;
    for(uint32_t o=0;o<0x20;o+=4) psx_mod_write_word(pts+o,psx_mod_read_word(seg+o));
    uint32_t blocked=1;
    if(!far_guest_call(c,0x80060980,{pts,pts+0x10,doom_sight_block,doom_sight_block+0x10,doom_sight_block+0x20,doom_sight_block+0x30},blocked)) {++doom_sight_declined;return 0;}
    ++doom_sight_calls;
    uint32_t result=0;
    if(!blocked) {
        // Duke on the segment: his position within 1.5 of his radius of it.
        const uint32_t duke=player;
        double p0[3],p1[3],d[3];
        for(int k=0;k<3;++k) {p0[k]=(int32_t)psx_mod_read_word(pts+4*k);p1[k]=(int32_t)psx_mod_read_word(pts+0x10+4*k);d[k]=(int32_t)psx_mod_read_word(duke+4+4*k);}
        const double rad=std::max(256.0,(double)(int16_t)psx_mod_read_half(duke+0x5a));
        const double c2=far_segment_column2(p0,p1,d,d[1]-2*rad,d[1]+0.5*rad);
        if(c2<=2.25*rad*rad && psx_mod_read_half(duke+0x2c)==32) result=duke;
    } else ++doom_sight_blocked;
    if(result) ++doom_sight_seen;
    c->gpr[2]=result;c->gpr[4]=result;
    c->pc=c->gpr[31];
    return 1;
}
static void doom_sight_register() {
    // Allocated at registration, so the bump layout does not depend on play.
    doom_sight_block=psx_mod_alloc_guest_memory(0x60,16);
    if(dirty_ram_register_native_function(0x800a5958u,doom_sight))
        std::fprintf(stderr,"ttk: Doom sight for enemies 0x800a5958 (horde mode only)\n");
}
static const char* far_hits_debug_json() {
    static char buffer[640];
    std::snprintf(buffer,sizeof buffer,"{\"range\":%s,\"wake\":%s,\"far_range\":%d,\"rounds\":%llu,\"stretched\":%llu,\"tests\":%llu,\"wakes\":%llu,\"yield\":%llu,\"full\":%llu,\"fail\":%llu,\"refusals\":%llu,\"probe_clear\":%u,"
        "\"blasts\":%llu,\"flames\":%llu,\"kicks\":%llu,\"blast_wakes\":%llu,\"flame_wakes\":%llu,\"kick_wakes\":%llu,\"area_near\":%llu,\"area_blocked\":%llu,\"area_skipped\":%llu,\"aim_copies\":%llu,\"beam_wakes\":%llu,\"beam_fail\":%llu}",
        far_range_enabled()?"true":"false",far_wake_enabled()?"true":"false",far_last_range,(unsigned long long)far_rounds,(unsigned long long)far_stretched,
        (unsigned long long)far_tests,(unsigned long long)far_wakes,(unsigned long long)far_wake_yield,(unsigned long long)far_wake_full,(unsigned long long)far_wake_fail,(unsigned long long)far_refusals,far_probe_clear,
        (unsigned long long)far_area_calls[0],(unsigned long long)far_area_calls[1],(unsigned long long)far_area_calls[2],(unsigned long long)far_area_wakes[0],(unsigned long long)far_area_wakes[1],(unsigned long long)far_area_wakes[2],
        (unsigned long long)far_area_near,(unsigned long long)far_area_blocked,(unsigned long long)far_area_skipped,(unsigned long long)far_aim_copies,(unsigned long long)far_beam_wakes,(unsigned long long)far_beam_fail);
    return buffer;
}
