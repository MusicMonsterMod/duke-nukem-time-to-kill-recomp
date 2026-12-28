// D17BF12 (Modernized): native actor hit test 0x80076330.
// Included by native_pose.cpp inside its anonymous namespace, after Ctx.
//
// The game's actor hit test 0x80076330 (a0 the actor to ignore, a1 the actor
// tested, a2/a3 the hit point and normal outputs, stack arguments 5 and 6)
// is called for every candidate of the gunfire actor query 0x80076984 (under
// the round segment query 0x8006d980, D10G), by the E use finder and the
// movement segment query. It runs:
//   0x800755ac  the bounding-box pre-test (the actor's box about its +0x5a
//               radius, through the box clipper);
//   0x80075f0c  the model-box test (actors with a +0x40 model and no +0x44):
//               the skeleton pose 0x80098204 (native, D17BF10), then for each
//               joint its rotation (0x800b4c9c / 0x80010dc0, 0x800b4ccc) and
//               the segment in joint space (0x80010e20, ApplyMatrixLV's body
//               at 0x800b4478), then each box of the joint through
//   0x80074b18  the box clipper (outcodes, then the face tests 0x8007492c,
//               0x800749d0, 0x80074a74 with their plane intersections
//               0x80074778, 0x800745c4, 0x8007441c; a 22-entry jump table at
//               0x80016c38 picks the face normal).
// Each of those calls and returns went through the dispatcher (note 580:
// 0.48 ms per fighting enemy per game update, 0.21 of it dispatch).
//
// The routines below are ported instruction by instruction onto the live
// CPUState, in the D17BF10 manner: every general register, HI/LO, every store
// in program order (the dead stack frames included) and every COP2 transfer
// and command (the two MVMVA forms run on Ctx's fast GTE path). They were
// drafted from the owned EXE by the lab translator (analysis/d17bf12/xlate.py,
// local) and reviewed; each statement carries its guest address. "n+=K"
// counts the instructions of each basic block entered (the pose's sine,
// cosine and matrix normalize by their usual lengths): with the divides it is
// the cycle charge's measure (below). The two other actor tests are ported as
// well: 0x80075840 (actors with a +0x44 box list) and 0x80075bfc (the plain
// box), with their angles-to-matrix builder 0x8002afe4 (on the pose's sine,
// cosine and normalize). The rarer branches run the game's own code as nested
// guest calls with the original's registers: 0x800987cc (flag 2: the pose of
// an attached model), 0x8001fe80 (the no-boxes report), and the skeleton pose
// when the native pose is off or would decline (no table, too many joints).
// A jump-table word outside the table's EXE targets continues in the
// compiled clipper from that address (a nested guest call returning to the
// clipper's caller). The entry hook of 0x80076330 (apartment switch and
// mirror use queries, the D23N4b hit hash) is called at the same point.
//
// Used only while the live text of every ported routine (and the native
// pose's) is native-safe, and only on a CPU whose store callbacks are the
// defaults: a sandboxed or recording CPU (the redraw checks, D23N4b's
// hit_hash) keeps the compiled body. Vanilla never registers it.
//
// Developer switches:
//   DNTTK_NATIVE_HIT=0         off (the compiled body, A/B)
//   DNTTK_NATIVE_HIT=orig      the original through this entry (timing A/B)
//   DNTTK_NATIVE_HIT_CHECK=N   every Nth call: the original, then the native
//                              from the same state; compare all main RAM, the
//                              scratchpad, the enemy pool, the registers and
//                              the GTE; keep the original's; fit the cycles
//   DNTTK_NATIVE_HIT_FAULT=1   the check's negative control (one output word)
//   DNTTK_NATIVE_HIT_CYC=B,I,D cycle charge: B a call, I per 1000 instructions
//                              (milli-cycles), D a divide
//   DNTTK_NATIVE_HIT_TIME=1    host time per call (stderr)

extern "C" void psx_write_byte(uint32_t addr, uint8_t val);
inline void sb(u32 a,u32 v) {psx_write_byte(a,(uint8_t)v);}

bool pose_registered=false;   // the native pose is in the table (native_pose_activate)
PSX_RL bool hit_in_check=false, hit_check_on=false, hit_time_on=false, hit_run_orig=false;
PSX_RL_COPY(hit_in_check) PSX_RL_COPY(hit_check_on) PSX_RL_COPY(hit_time_on) PSX_RL_COPY(hit_run_orig)
PSX_RL uint64_t hit_check_every=0, hit_calls=0, hit_wrapped=0;
PSX_RL_COPY(hit_check_every) PSX_RL_COPY(hit_calls) PSX_RL_COPY(hit_wrapped)
PSX_RL uint64_t hit_checks=0, hit_exact=0, hit_diverged=0, hit_skipped=0, hit_outliers=0, hit_samples=0;
PSX_RL_COPY(hit_checks) PSX_RL_COPY(hit_exact) PSX_RL_COPY(hit_diverged) PSX_RL_COPY(hit_skipped)
PSX_RL_COPY(hit_outliers) PSX_RL_COPY(hit_samples)
PSX_RL uint64_t hit_ns_orig=0, hit_ns_native=0, hit_t_calls=0, hit_t_ns=0;
PSX_RL_COPY(hit_ns_orig) PSX_RL_COPY(hit_ns_native) PSX_RL_COPY(hit_t_calls) PSX_RL_COPY(hit_t_ns)
int hit_fault=0;
// Cycle charge: by default the original's, from the check mode's least-squares
// fit over 29,284 exact calls (level 9, 13 enemies, CPU SPEED 150%): 356 a
// call + 1.332 an instruction + 30 a divide, on top of the native pose's own
// charge and what nested guest calls charge themselves. I in milli-cycles.
s32 hit_cyc_base=356, hit_cyc_insn_m=1332, hit_cyc_div=30;
PSX_RL double hit_sum_y=0, hit_sum_charge=0;   // the original's cycles and the charge, over the fitted checks
PSX_RL_COPY(hit_sum_y) PSX_RL_COPY(hit_sum_charge)
// Paths taken: model-box tests, 0x80075840, 0x80075bfc, 0x800987cc, poses
// native / guest, jump-table fall-outs, 0x8001fe80; and their sums over the
// exact checks (for the report).
enum {P_MBOX,P_75840,P_75BFC,P_987CC,P_POSE,P_POSE_GUEST,P_JUMP_OUT,P_FE80,P_N};
PSX_RL uint64_t hit_path[P_N]={}, hit_path_exact[P_N]={};
PSX_RL_COPY(hit_path) PSX_RL_COPY(hit_path_exact)
const char* const hit_path_name[P_N]={"model-box","80075840","80075BFC","800987CC","pose native","pose guest","jump-table fall-out","8001FE80"};
// Least squares of the original's cycles (less what the native's own nested
// calls charge) against instructions and divides: y = B + I*n + D*d.
PSX_RL double hit_ls[4][5]={};
PSX_RL_COPY(hit_ls)

struct HitCtx : Ctx {
    u32 n=0, nd=0;          // instructions executed, divides (the charge's measure)
    int64_t nested=0;       // cycles the native pose charges inside this call
    uint64_t path[P_N]={};
    void div(u32 a,u32 b) {
        ++nd;
        const s32 x=(s32)a,y=(s32)b;
        if(y==0) {c->lo=x>=0?0xffffffffu:1u;c->hi=a;}
        else if(x==INT32_MIN && y==-1) {c->lo=a;c->hi=0;}   // (the compiled body's C division faults here)
        else {c->lo=(u32)(x/y);c->hi=(u32)(x%y);}
    }
    // A nested guest call: the game's own routine, returning to ret.
    void guest(u32 target,u32 ret) {
        switch(target) {
        case 0x800987ccu: ++path[P_987CC];break;
        case 0x8001fe80u: ++path[P_FE80];break;
        case 0x80098204u: ++path[P_POSE_GUEST];break;
        default: ++path[P_JUMP_OUT];break;
        }
        Ctx::guest(target,ret);
    }
    // 0x80098204 from 0x80075f0c (a1 the joint table 0x800d6a30): the native
    // pose under its own conditions, its cycles charged with ours; else the
    // game's (the dispatcher, where the native pose declines likewise).
    void pose_call() {
        const u32 model=lw(r[A0]+0x40u);
        if(!pose_registered || !r[A1] || (s32)(lbu(model)+lbu(model+1u))>=0x23) {guest(0x80098204u,r[RA]);return;}
        ++path[P_POSE];
        canon_done=true;   // the pose makes the backing canonical itself
        joints_this=aims_this=0;
        pose();
        nested+=(int64_t)cyc_base+(int64_t)cyc_joint*joints_this+(int64_t)cyc_aim*aims_this;
    }
    // 0x80010e20: ApplyMatrixLV with the GTE's current rotation, entered at
    // 0x800b4478 through a0 (lui a0,0x800b; addiu a0,a0,0x4478; jr a0; lw t0,0(a1)).
    void apply_rot() {
        n+=4;
        r[A0]=0x800b4478u;r[T0]=lw(r[A1]);
        apply_tail();
    }
    // COP2 through Ctx's fast path, the backing made canonical at the first
    // access (as the original's first GTE transfer does); a call that never
    // reaches the GTE (most pre-test misses) leaves it untouched.
    bool canon_done=false;
    void gte_first() {if(!canon_done) {canon_done=true;if(!gte_ref) canon();}}
    TTK_POSE_INLINE void mtc2(int reg,u32 v) {gte_first();Ctx::mtc2(reg,v);}
    TTK_POSE_INLINE u32 mfc2(int reg) {gte_first();return Ctx::mfc2(reg);}
    void ctc2(int reg,u32 v) {gte_first();Ctx::ctc2(reg,v);}
    u32 cfc2(int reg) {gte_first();return Ctx::cfc2(reg);}
    TTK_POSE_INLINE void cop2(u32 cmd) {gte_first();Ctx::cop2(cmd);}
    // The three actor tests, counted.
    void mbox_call() {++path[P_MBOX];mbox();}
    void box_list_call() {++path[P_75840];box_list();}
    void box_plain_call() {++path[P_75BFC];box_plain();}
    // A jump-table target the port does not know: the compiled clipper
    // continues from it and returns to the clipper's caller (its ra at +0x2c).
    void jump_out(u32 t) {guest(t,lw(r[SP]+0x2cu));}

    // ---- the port (analysis/d17bf12/xlate.py; reviewed) ----
    // 80076330-80076458
    void hit() {
        n+=18;
        /* 80076330 */ r[SP]=r[SP]-0x38u;
        /* 80076334 */ sw(r[SP]+0x24u,r[S3]);
        /* 80076338 */ r[S3]=r[A0];
        /* 8007633c */ sw(r[SP]+0x1cu,r[S1]);
        /* 80076340 */ r[S1]=r[A1];
        /* 80076344 */ sw(r[SP]+0x28u,r[S4]);
        /* 80076348 */ r[S4]=r[A2];
        /* 8007634c */ sw(r[SP]+0x2cu,r[S5]);
        /* 80076350 */ r[S5]=r[A3];
        /* 80076354 */ sw(r[SP]+0x20u,r[S2]);
        /* 80076358 */ r[S2]=lw(r[SP]+0x4cu);
        /* 8007635c */ sw(r[SP]+0x30u,r[RA]);
        /* 80076360 */ r[RA]=0x80076368u;sw(r[SP]+0x18u,r[S0]); sphere();
        /* 80076368 */ r[V1]=lw(r[S1]+0x44u);
        /* 80076370 */ {const bool t=r[V1]==0u;r[S0]=0xffffffffu; if(t) goto L8007639c;}
        n+=2;
        /* 80076378 */ {const bool t=r[V0]==0u;r[A0]=r[S3]; if(t) goto L80076430;}
        n+=7;
        /* 80076380 */ sw(r[SP]+0x10u,r[S2]);
        /* 80076384 */ r[A1]=r[S1];
        /* 80076388 */ r[A2]=r[S4];
        /* 8007638c */ r[RA]=0x80076394u;r[A3]=r[S5]; box_list_call();
        /* 80076394 */ r[S0]=r[V0]; goto L80076430;
    L8007639c:
        n+=2;
        /* 8007639c */ {const bool t=r[V0]==0u;r[A0]=0x800d0000u; if(t) goto L80076430;}
        n+=12;
        /* 800763a4 */ r[V1]=lhu(r[S1]+0x2cu);
        /* 800763ac */ r[V0]=r[V1]<<3;
        /* 800763b0 */ r[V0]=r[V0]-r[V1];
        /* 800763b4 */ r[V1]=lw(r[A0]+0x2660u);
        /* 800763b8 */ r[V0]=r[V0]<<2;
        /* 800763bc */ r[V0]=r[V0]+r[V1];
        /* 800763c0 */ r[V0]=lw(r[V0]);
        /* 800763c8 */ r[V0]=r[V0]&0x2000u;
        /* 800763cc */ if(r[V0]!=0u) goto L800763e8;
        n+=5;
        /* 800763d4 */ r[V0]=lw(r[SP]+0x48u);
        /* 800763dc */ r[V0]=r[V0]&0x2u;
        /* 800763e0 */ if(r[V0]==0u) goto L80076414;
    L800763e8:
        n+=4;
        /* 800763e8 */ r[V0]=lw(r[S1]+0x40u);
        /* 800763f0 */ {const bool t=r[V0]==0u;r[A0]=r[S3]; if(t) goto L80076414;}
        n+=7;
        /* 800763f8 */ sw(r[SP]+0x10u,r[S2]);
        /* 800763fc */ r[A1]=r[S1];
        /* 80076400 */ r[A2]=r[S4];
        /* 80076404 */ r[RA]=0x8007640cu;r[A3]=r[S5]; mbox_call();
        /* 8007640c */ r[S0]=r[V0]; goto L80076430;
    L80076414:
        n+=7;
        /* 80076414 */ sw(r[SP]+0x10u,r[S2]);
        /* 80076418 */ r[A0]=r[S3];
        /* 8007641c */ r[A1]=r[S1];
        /* 80076420 */ r[A2]=r[S4];
        /* 80076424 */ r[RA]=0x8007642cu;r[A3]=r[S5]; box_plain_call();
        /* 8007642c */ r[S0]=r[V0];
    L80076430:
        n+=10;
        /* 80076430 */ r[V0]=r[S0];
        /* 80076434 */ r[RA]=lw(r[SP]+0x30u);
        /* 80076438 */ r[S5]=lw(r[SP]+0x2cu);
        /* 8007643c */ r[S4]=lw(r[SP]+0x28u);
        /* 80076440 */ r[S3]=lw(r[SP]+0x24u);
        /* 80076444 */ r[S2]=lw(r[SP]+0x20u);
        /* 80076448 */ r[S1]=lw(r[SP]+0x1cu);
        /* 8007644c */ r[S0]=lw(r[SP]+0x18u);
        /* 80076450 */ r[SP]=r[SP]+0x38u; return;
    }
    // 800755ac-800756a4
    void sphere() {
        n+=62;
        /* 800755ac */ r[SP]=r[SP]-0x68u;
        /* 800755b0 */ sw(r[SP]+0x60u,r[RA]);
        /* 800755b4 */ r[T3]=lw(r[A1]+0x4u);
        /* 800755bc */ sw(r[SP]+0x10u,r[T3]);
        /* 800755c0 */ r[T4]=lw(r[A1]+0x8u);
        /* 800755c8 */ sw(r[SP]+0x14u,r[T4]);
        /* 800755cc */ r[T5]=lw(r[A1]+0xcu);
        /* 800755d4 */ sw(r[SP]+0x18u,r[T5]);
        /* 800755d8 */ r[A2]=lw(r[A0]);
        /* 800755e0 */ sw(r[SP]+0x40u,r[A2]);
        /* 800755e4 */ r[A3]=lw(r[A0]+0x4u);
        /* 800755ec */ sw(r[SP]+0x44u,r[A3]);
        /* 800755f0 */ r[T0]=lw(r[A0]+0x8u);
        /* 800755f8 */ sw(r[SP]+0x48u,r[T0]);
        /* 800755fc */ r[T1]=lw(r[A0]+0x10u);
        /* 80075604 */ sw(r[SP]+0x50u,r[T1]);
        /* 80075608 */ r[T2]=lw(r[A0]+0x14u);
        /* 80075610 */ sw(r[SP]+0x54u,r[T2]);
        /* 80075614 */ r[A0]=lw(r[A0]+0x18u);
        /* 8007561c */ sw(r[SP]+0x58u,r[A0]);
        /* 80075620 */ r[V1]=lh(r[A1]+0x5au);
        /* 80075624 */ r[A1]=r[SP]+0x20u;
        /* 80075628 */ r[V0]=r[V1]<<1;
        /* 8007562c */ r[T3]=r[T3]-r[V1];
        /* 80075630 */ r[T4]=r[T4]-r[V1];
        /* 80075634 */ r[T5]=r[T5]-r[V1];
        /* 80075638 */ r[A2]=r[A2]-r[T3];
        /* 8007563c */ r[A3]=r[A3]-r[T4];
        /* 80075640 */ r[T0]=r[T0]-r[T5];
        /* 80075644 */ r[T1]=r[T1]-r[T3];
        /* 80075648 */ r[T2]=r[T2]-r[T4];
        /* 8007564c */ r[A0]=r[A0]-r[T5];
        /* 80075650 */ sw(r[SP]+0x58u,r[A0]);
        /* 80075654 */ r[A0]=r[SP]+0x40u;
        /* 80075658 */ sw(r[SP]+0x40u,r[A2]);
        /* 8007565c */ r[A2]=r[SP]+0x30u;
        /* 80075660 */ sw(r[SP]+0x44u,r[A3]);
        /* 80075664 */ r[A3]=0u;
        /* 80075668 */ sw(r[SP]+0x28u,r[V0]);
        /* 8007566c */ sw(r[SP]+0x24u,r[V0]);
        /* 80075670 */ sw(r[SP]+0x20u,r[V0]);
        /* 80075674 */ sw(r[SP]+0x10u,r[T3]);
        /* 80075678 */ sw(r[SP]+0x14u,r[T4]);
        /* 8007567c */ sw(r[SP]+0x18u,r[T5]);
        /* 80075680 */ sw(r[SP]+0x48u,r[T0]);
        /* 80075684 */ sw(r[SP]+0x50u,r[T1]);
        /* 80075688 */ r[RA]=0x80075690u;sw(r[SP]+0x54u,r[T2]); clip();
        /* 80075690 */ r[V0]=~(0u|r[V0]);
        /* 80075694 */ r[RA]=lw(r[SP]+0x60u);
        /* 80075698 */ r[V0]=(u32)(0u<r[V0]);
        /* 8007569c */ r[SP]=r[SP]+0x68u; return;
    }
    // 80075f0c-80076330
    void mbox() {
        n+=20;
        /* 80075f0c */ r[SP]=r[SP]-0xb8u;
        /* 80075f10 */ sw(r[SP]+0xb4u,r[RA]);
        /* 80075f14 */ sw(r[SP]+0xb0u,r[FP]);
        /* 80075f18 */ sw(r[SP]+0xacu,r[S7]);
        /* 80075f1c */ sw(r[SP]+0xa8u,r[S6]);
        /* 80075f20 */ sw(r[SP]+0xa4u,r[S5]);
        /* 80075f24 */ sw(r[SP]+0xa0u,r[S4]);
        /* 80075f28 */ sw(r[SP]+0x9cu,r[S3]);
        /* 80075f2c */ sw(r[SP]+0x98u,r[S2]);
        /* 80075f30 */ sw(r[SP]+0x94u,r[S1]);
        /* 80075f34 */ sw(r[SP]+0x90u,r[S0]);
        /* 80075f38 */ sw(r[SP]+0xb8u,r[A0]);
        /* 80075f3c */ sw(r[SP]+0xbcu,r[A1]);
        /* 80075f40 */ sw(r[SP]+0xc0u,r[A2]);
        /* 80075f44 */ sw(r[SP]+0xc4u,r[A3]);
        /* 80075f48 */ r[V0]=lw(r[A1]);
        /* 80075f4c */ r[S4]=lw(r[SP]+0xc8u);
        /* 80075f50 */ r[V0]=r[V0]&0x2u;
        /* 80075f54 */ {const bool t=r[V0]==0u;r[A0]=r[A1]; if(t) goto L80075f78;}
        n+=5;
        /* 80075f5c */ r[A1]=0x800d0000u;
        /* 80075f60 */ r[RA]=0x80075f68u;r[A1]=r[A1]+0x6a30u; guest(0x800987ccu,0x80075f68u);
        /* 80075f68 */ {const bool t=r[V0]==0u;r[V0]=0xffffffffu; if(t) goto L80075f90;}
        n+=2;
        /* 80075f70 */  goto L80076300;
    L80075f78:
        n+=6;
        /* 80075f78 */ r[A0]=lw(r[SP]+0xbcu);
        /* 80075f7c */ r[A1]=0x800d0000u;
        /* 80075f80 */ r[RA]=0x80075f88u;r[A1]=r[A1]+0x6a30u; pose_call();
        /* 80075f88 */ {const bool t=r[V0]!=0u;r[V0]=0xffffffffu; if(t) goto L80076300;}
    L80075f90:
        n+=12;
        /* 80075f90 */ r[FP]=0x7fff0000u;
        /* 80075f94 */ r[A0]=0x800c0000u;
        /* 80075f98 */ r[RA]=0x80075fa0u;r[A0]=r[A0]-0x14d8u; set_trans();
        /* 80075fa0 */ r[T3]=lw(r[SP]+0xbcu);
        /* 80075fa4 */ r[FP]=r[FP]|0xffffu;
        /* 80075fa8 */ r[V0]=lw(r[T3]+0x40u);
        /* 80075fac */ r[S3]=0xffffffffu;
        /* 80075fb0 */ r[V0]=lbu(r[V0]);
        /* 80075fb4 */ r[S5]=0u;
        /* 80075fb8 */ {const bool t=r[V0]==0u;sw(r[SP]+0x80u,r[V0]); if(t) goto L800762f0;}
        n+=8;
        /* 80075fc0 */ r[T4]=r[SP]+0x10u;
        /* 80075fc4 */ r[T5]=r[SP]+0x60u;
        /* 80075fc8 */ r[S6]=r[SP]+0x30u;
        /* 80075fcc */ r[V0]=0x800d0000u;
        /* 80075fd0 */ r[S1]=r[V0]+0x6a30u;
        /* 80075fd4 */ r[S7]=r[S5];
        /* 80075fd8 */ sw(r[SP]+0x8cu,r[T4]);
        /* 80075fdc */ sw(r[SP]+0x88u,r[T5]);
    L80075fe0:
        n+=9;
        /* 80075fe0 */ r[T6]=lw(r[SP]+0xbcu);
        /* 80075fe8 */ r[V0]=lw(r[T6]+0x40u);
        /* 80075ff0 */ r[V0]=r[V0]+r[S7];
        /* 80075ff4 */ r[V0]=lw(r[V0]+0x68u);
        /* 80075ffc */ {const bool t=r[V0]!=0u;r[V0]=0x800c0000u; if(t) goto L80076024;}
        n+=4;
        /* 80076004 */ r[V0]=lhu(r[V0]+0x3d16u);
        /* 8007600c */ {const bool t=r[V0]==0u;r[A0]=0x80010000u; if(t) goto L800762d8;}
        n+=4;
        /* 80076014 */ r[RA]=0x8007601cu;r[A0]=r[A0]+0x6c90u; guest(0x8001fe80u,0x8007601cu);
        /* 8007601c */ r[S1]=r[S1]+0x20u; goto L800762dc;
    L80076024:
        n+=6;
        /* 80076024 */ r[RA]=0x8007602cu;r[A0]=r[S1]; set_rot();
        /* 8007602c */ r[T2]=0u;
        /* 80076030 */ r[A2]=r[S1];
        /* 80076034 */ r[A1]=lw(r[SP]+0x8cu);
        /* 80076038 */ r[A0]=lw(r[SP]+0xb8u);
    L8007603c:
        n+=19;
        /* 80076040 */ r[V0]=lw(r[A0]);
        /* 80076044 */ r[V1]=lw(r[A2]+0x14u);
        /* 8007604c */ r[V0]=r[V0]-r[V1];
        /* 80076050 */ sw(r[A1]+0x0u,r[V0]);
        /* 80076054 */ r[V0]=lw(r[A0]+0x4u);
        /* 80076058 */ r[V1]=lw(r[A2]+0x18u);
        /* 8007605c */ r[T2]=r[T2]+0x1u;
        /* 80076060 */ r[V0]=r[V0]-r[V1];
        /* 80076064 */ sw(r[A1]+0x4u,r[V0]);
        /* 80076068 */ r[V0]=lw(r[A0]+0x8u);
        /* 8007606c */ r[V1]=lw(r[A2]+0x1cu);
        /* 80076070 */ r[A0]=r[A0]+0x10u;
        /* 80076074 */ r[V0]=r[V0]-r[V1];
        /* 80076078 */ sw(r[A1]+0x8u,r[V0]);
        /* 8007607c */ r[V0]=slti(r[T2],2);
        /* 80076080 */ {const bool t=r[V0]!=0u;r[A1]=r[A1]+0x10u; if(t) goto L8007603c;}
        n+=21;
        /* 80076088 */ r[A0]=0u;
        /* 8007608c */ r[A1]=r[SP]+0x10u;
        /* 80076090 */ r[RA]=0x80076098u;r[A2]=r[A1]; apply_rot();
        /* 80076098 */ r[A0]=0u;
        /* 8007609c */ r[A1]=r[SP]+0x20u;
        /* 800760a0 */ r[RA]=0x800760a8u;r[A2]=r[A1]; apply_rot();
        /* 800760a8 */ r[T7]=lw(r[SP]+0xbcu);
        /* 800760b0 */ r[V0]=lw(r[T7]+0x40u);
        /* 800760b8 */ r[V0]=r[V0]+r[S7];
        /* 800760bc */ r[V0]=lw(r[V0]+0x68u);
        /* 800760c4 */ r[T3]=lbu(r[V0]+0x4u);
        /* 800760cc */ sw(r[SP]+0x84u,r[T3]);
        /* 800760d0 */ r[A1]=lw(r[V0]+0x8u);
        /* 800760d4 */ {const bool t=r[T3]==0u;r[S2]=0u; if(t) goto L800762d8;}
        n+=1;
        /* 800760dc */ r[S0]=r[A1];
    L800760e0:
        n+=39;
        /* 800760e0 */ r[T2]=0u;
        /* 800760e4 */ r[A1]=lhu(r[S0]);
        /* 800760e8 */ r[T1]=lw(r[SP]+0x88u);
        /* 800760ec */ r[T0]=lw(r[SP]+0x8cu);
        /* 800760f0 */ r[A1]=r[A1]-r[S4];
        /* 800760f4 */ sh(r[SP]+0x50u,r[A1]);
        /* 800760f8 */ r[A1]=r[A1]<<16;
        /* 800760fc */ r[A2]=lhu(r[S0]+0x2u);
        /* 80076100 */ r[A1]=sra(r[A1],16);
        /* 80076104 */ r[A2]=r[A2]-r[S4];
        /* 80076108 */ sh(r[SP]+0x52u,r[A2]);
        /* 8007610c */ r[A2]=r[A2]<<16;
        /* 80076110 */ r[A3]=lhu(r[S0]+0x4u);
        /* 80076114 */ r[A2]=sra(r[A2],16);
        /* 80076118 */ r[A3]=r[A3]-r[S4];
        /* 8007611c */ sh(r[SP]+0x54u,r[A3]);
        /* 80076120 */ r[A3]=r[A3]<<16;
        /* 80076124 */ r[V0]=lhu(r[S0]+0x8u);
        /* 80076128 */ r[A3]=sra(r[A3],16);
        /* 8007612c */ r[V0]=r[V0]+r[S4];
        /* 80076130 */ sh(r[SP]+0x58u,r[V0]);
        /* 80076134 */ r[V0]=r[V0]<<16;
        /* 80076138 */ r[V0]=sra(r[V0],16);
        /* 8007613c */ r[V1]=lhu(r[S0]+0xau);
        /* 80076140 */ r[V0]=r[V0]-r[A1];
        /* 80076144 */ r[V1]=r[V1]+r[S4];
        /* 80076148 */ sh(r[SP]+0x5au,r[V1]);
        /* 8007614c */ r[V1]=r[V1]<<16;
        /* 80076150 */ r[V1]=sra(r[V1],16);
        /* 80076154 */ r[A0]=lhu(r[S0]+0xcu);
        /* 80076158 */ r[V1]=r[V1]-r[A2];
        /* 8007615c */ sw(r[SP]+0x40u,r[V0]);
        /* 80076160 */ sw(r[SP]+0x44u,r[V1]);
        /* 80076164 */ r[A0]=r[A0]+r[S4];
        /* 80076168 */ sh(r[SP]+0x5cu,r[A0]);
        /* 8007616c */ r[A0]=r[A0]<<16;
        /* 80076170 */ r[A0]=sra(r[A0],16);
        /* 80076174 */ r[A0]=r[A0]-r[A3];
        /* 80076178 */ sw(r[SP]+0x48u,r[A0]);
    L8007617c:
        n+=18;
        /* 8007617c */ r[V1]=lh(r[SP]+0x50u);
        /* 80076180 */ r[V0]=lw(r[T0]);
        /* 80076188 */ r[V0]=r[V0]-r[V1];
        /* 8007618c */ sw(r[T1]+0x0u,r[V0]);
        /* 80076190 */ r[V1]=lh(r[SP]+0x52u);
        /* 80076194 */ r[V0]=lw(r[T0]+0x4u);
        /* 80076198 */ r[T2]=r[T2]+0x1u;
        /* 8007619c */ r[V0]=r[V0]-r[V1];
        /* 800761a0 */ sw(r[T1]+0x4u,r[V0]);
        /* 800761a4 */ r[V1]=lh(r[SP]+0x54u);
        /* 800761a8 */ r[V0]=lw(r[T0]+0x8u);
        /* 800761ac */ r[T0]=r[T0]+0x10u;
        /* 800761b0 */ r[V0]=r[V0]-r[V1];
        /* 800761b4 */ sw(r[T1]+0x8u,r[V0]);
        /* 800761b8 */ r[V0]=slti(r[T2],2);
        /* 800761bc */ {const bool t=r[V0]!=0u;r[T1]=r[T1]+0x10u; if(t) goto L8007617c;}
        n+=8;
        /* 800761c4 */ r[A0]=r[SP]+0x60u;
        /* 800761c8 */ r[A1]=r[SP]+0x40u;
        /* 800761cc */ r[A3]=lw(r[SP]+0xc4u);
        /* 800761d0 */ r[RA]=0x800761d8u;r[A2]=r[S6]; clip();
        /* 800761d8 */ r[V1]=r[V0];
        /* 800761dc */ {const bool t=(s32)r[V1]<0;r[V0]=slt(r[V1],r[FP]); if(t) goto L800762c4;}
        n+=2;
        /* 800761e4 */ if(r[V0]==0u) goto L800762c4;
        n+=51;
        /* 800761ec */ r[FP]=r[V1];
        /* 800761f0 */ r[RA]=0x800761f8u;r[A0]=r[S1]; set_rot_short();
        /* 800761f8 */ r[A0]=0u;
        /* 800761fc */ r[A1]=r[S6];
        /* 80076200 */ r[A2]=r[S6];
        /* 80076204 */ r[V1]=lh(r[SP]+0x50u);
        /* 80076208 */ r[V0]=lw(r[SP]+0x30u);
        /* 8007620c */ r[A3]=lh(r[SP]+0x52u);
        /* 80076210 */ r[T0]=lh(r[SP]+0x54u);
        /* 80076214 */ r[V0]=r[V0]+r[V1];
        /* 80076218 */ sw(r[SP]+0x30u,r[V0]);
        /* 8007621c */ r[V0]=lw(r[SP]+0x34u);
        /* 80076220 */ r[V1]=lw(r[SP]+0x38u);
        /* 80076224 */ r[V0]=r[V0]+r[A3];
        /* 80076228 */ r[V1]=r[V1]+r[T0];
        /* 8007622c */ sw(r[SP]+0x34u,r[V0]);
        /* 80076230 */ r[RA]=0x80076238u;sw(r[SP]+0x38u,r[V1]); apply_rot();
        /* 80076238 */ r[V0]=lw(r[SP]+0x30u);
        /* 8007623c */ r[V1]=lw(r[S1]+0x14u);
        /* 80076244 */ r[V0]=r[V0]+r[V1];
        /* 80076248 */ sw(r[SP]+0x30u,r[V0]);
        /* 8007624c */ r[V0]=lw(r[SP]+0x34u);
        /* 80076250 */ r[V1]=lw(r[S1]+0x18u);
        /* 80076254 */ r[T4]=lw(r[SP]+0xbcu);
        /* 80076258 */ r[V0]=r[V0]+r[V1];
        /* 8007625c */ sw(r[SP]+0x34u,r[V0]);
        /* 80076260 */ r[V0]=lw(r[SP]+0x38u);
        /* 80076264 */ r[V1]=lw(r[S1]+0x1cu);
        /* 80076268 */ r[S3]=r[S5];
        /* 8007626c */ sw(r[SP]+0x3cu,r[S3]);
        /* 80076270 */ r[V0]=r[V0]+r[V1];
        /* 80076274 */ sw(r[SP]+0x38u,r[V0]);
        /* 80076278 */ r[V0]=lw(r[T4]+0x40u);
        /* 80076280 */ sb(r[V0]+0x2u,r[S3]);
        /* 80076284 */ r[T5]=lw(r[SP]+0xc0u);
        /* 80076288 */ r[T6]=lw(r[SP]+0x30u);
        /* 8007628c */ r[T7]=lw(r[SP]+0x34u);
        /* 80076290 */ r[T3]=lw(r[SP]+0x38u);
        /* 80076294 */ r[T4]=lw(r[SP]+0x3cu);
        /* 80076298 */ sw(r[T5]+0x0u,r[T6]);
        /* 8007629c */ sw(r[T5]+0x4u,r[T7]);
        /* 800762a0 */ sw(r[T5]+0x8u,r[T3]);
        /* 800762a4 */ sw(r[T5]+0xcu,r[T4]);
        /* 800762a8 */ r[T5]=lw(r[SP]+0xc4u);
        /* 800762b0 */ {const bool t=r[T5]==0u;r[A0]=0u; if(t) goto L800762c4;}
        n+=3;
        /* 800762b8 */ r[A1]=r[T5];
        /* 800762bc */ r[RA]=0x800762c4u;r[A2]=r[A1]; apply_rot();
    L800762c4:
        n+=5;
        /* 800762c4 */ r[T6]=lw(r[SP]+0x84u);
        /* 800762c8 */ r[S2]=r[S2]+0x1u;
        /* 800762cc */ r[V0]=slt(r[S2],r[T6]);
        /* 800762d0 */ {const bool t=r[V0]!=0u;r[S0]=r[S0]+0x10u; if(t) goto L800760e0;}
    L800762d8:
        n+=1;
        /* 800762d8 */ r[S1]=r[S1]+0x20u;
    L800762dc:
        n+=5;
        /* 800762dc */ r[T7]=lw(r[SP]+0x80u);
        /* 800762e0 */ r[S5]=r[S5]+0x1u;
        /* 800762e4 */ r[V0]=slt(r[S5],r[T7]);
        /* 800762e8 */ {const bool t=r[V0]!=0u;r[S7]=r[S7]+0x28u; if(t) goto L80075fe0;}
    L800762f0:
        n+=3;
        /* 800762f0 */ r[V1]=0xffffffffu;
        /* 800762f4 */ {const bool t=r[S3]!=r[V1];r[V0]=r[FP]; if(t) goto L80076300;}
        n+=1;
        /* 800762fc */ r[V0]=0xffffffffu;
    L80076300:
        n+=12;
        /* 80076300 */ r[RA]=lw(r[SP]+0xb4u);
        /* 80076304 */ r[FP]=lw(r[SP]+0xb0u);
        /* 80076308 */ r[S7]=lw(r[SP]+0xacu);
        /* 8007630c */ r[S6]=lw(r[SP]+0xa8u);
        /* 80076310 */ r[S5]=lw(r[SP]+0xa4u);
        /* 80076314 */ r[S4]=lw(r[SP]+0xa0u);
        /* 80076318 */ r[S3]=lw(r[SP]+0x9cu);
        /* 8007631c */ r[S2]=lw(r[SP]+0x98u);
        /* 80076320 */ r[S1]=lw(r[SP]+0x94u);
        /* 80076324 */ r[S0]=lw(r[SP]+0x90u);
        /* 80076328 */ r[SP]=r[SP]+0xb8u; return;
    }
    // 80074b18-800755ac
    void clip() {
        n+=20;
        /* 80074b18 */ r[SP]=r[SP]-0x30u;
        /* 80074b1c */ sw(r[SP]+0x24u,r[S5]);
        /* 80074b20 */ r[S5]=r[A0];
        /* 80074b24 */ sw(r[SP]+0x20u,r[S4]);
        /* 80074b28 */ r[S4]=r[A1];
        /* 80074b2c */ sw(r[SP]+0x28u,r[S6]);
        /* 80074b30 */ r[S6]=r[A2];
        /* 80074b34 */ sw(r[SP]+0x1cu,r[S3]);
        /* 80074b38 */ r[S3]=r[A3];
        /* 80074b3c */ r[A1]=0u;
        /* 80074b40 */ r[A2]=r[A1];
        /* 80074b44 */ r[A3]=r[A1];
        /* 80074b48 */ sw(r[SP]+0x2cu,r[RA]);
        /* 80074b4c */ sw(r[SP]+0x18u,r[S2]);
        /* 80074b50 */ sw(r[SP]+0x14u,r[S1]);
        /* 80074b54 */ sw(r[SP]+0x10u,r[S0]);
        /* 80074b58 */ r[V1]=lw(r[S5]);
        /* 80074b60 */ {const bool t=(s32)r[V1]>=0;r[A0]=r[A1]; if(t) goto L80074b70;}
        n+=2;
        /* 80074b68 */ r[A1]=0x2u; goto L80074b94;
    L80074b70:
        n+=5;
        /* 80074b70 */ r[V0]=lw(r[S4]);
        /* 80074b78 */ r[V0]=slt(r[V0],r[V1]);
        /* 80074b7c */ if(r[V0]==0u) goto L80074b8c;
        n+=2;
        /* 80074b84 */ r[A1]=0x1u; goto L80074b94;
    L80074b8c:
        n+=2;
        /* 80074b8c */ r[A2]=0x1u;
        /* 80074b90 */ r[A3]=r[A2];
    L80074b94:
        n+=4;
        /* 80074b94 */ r[V1]=lw(r[S5]+0x4u);
        /* 80074b9c */ if((s32)r[V1]>=0) goto L80074bac;
        n+=2;
        /* 80074ba4 */ r[A1]=r[A1]|0x8u; goto L80074bd0;
    L80074bac:
        n+=5;
        /* 80074bac */ r[V0]=lw(r[S4]+0x4u);
        /* 80074bb4 */ r[V0]=slt(r[V0],r[V1]);
        /* 80074bb8 */ if(r[V0]==0u) goto L80074bc8;
        n+=2;
        /* 80074bc0 */ r[A1]=r[A1]|0x4u; goto L80074bd0;
    L80074bc8:
        n+=2;
        /* 80074bc8 */ r[A2]=r[A2]|0x4u;
        /* 80074bcc */ r[A3]=r[A3]+0x1u;
    L80074bd0:
        n+=4;
        /* 80074bd0 */ r[V1]=lw(r[S5]+0x8u);
        /* 80074bd8 */ if((s32)r[V1]>=0) goto L80074be8;
        n+=2;
        /* 80074be0 */ r[A1]=r[A1]|0x20u; goto L80074c0c;
    L80074be8:
        n+=5;
        /* 80074be8 */ r[V0]=lw(r[S4]+0x8u);
        /* 80074bf0 */ r[V0]=slt(r[V0],r[V1]);
        /* 80074bf4 */ if(r[V0]==0u) goto L80074c04;
        n+=2;
        /* 80074bfc */ r[A1]=r[A1]|0x10u; goto L80074c0c;
    L80074c04:
        n+=2;
        /* 80074c04 */ r[A2]=r[A2]|0x10u;
        /* 80074c08 */ r[A3]=r[A3]+0x1u;
    L80074c0c:
        n+=4;
        /* 80074c0c */ r[V1]=r[A3]&0xffu;
        /* 80074c10 */ r[V0]=0x3u;
        /* 80074c14 */ {const bool t=r[V1]!=r[V0];r[V0]=0u; if(t) goto L80074c40;}
        n+=9;
        /* 80074c1c */ r[T0]=lw(r[S5]);
        /* 80074c20 */ r[T1]=lw(r[S5]+0x4u);
        /* 80074c24 */ r[T2]=lw(r[S5]+0x8u);
        /* 80074c28 */ r[T3]=lw(r[S5]+0xcu);
        /* 80074c2c */ sw(r[S6]+0x0u,r[T0]);
        /* 80074c30 */ sw(r[S6]+0x4u,r[T1]);
        /* 80074c34 */ sw(r[S6]+0x8u,r[T2]);
        /* 80074c38 */ sw(r[S6]+0xcu,r[T3]); goto L80075584;
    L80074c40:
        n+=4;
        /* 80074c40 */ r[V1]=lw(r[S5]+0x10u);
        /* 80074c48 */ if((s32)r[V1]>=0) goto L80074c58;
        n+=2;
        /* 80074c50 */ r[A0]=r[A0]|0x2u; goto L80074c70;
    L80074c58:
        n+=5;
        /* 80074c58 */ r[V0]=lw(r[S4]);
        /* 80074c60 */ r[V0]=slt(r[V0],r[V1]);
        /* 80074c64 */ if(r[V0]==0u) goto L80074c70;
        n+=1;
        /* 80074c6c */ r[A0]=r[A0]|0x1u;
    L80074c70:
        n+=4;
        /* 80074c70 */ r[V1]=lw(r[S5]+0x14u);
        /* 80074c78 */ if((s32)r[V1]>=0) goto L80074c88;
        n+=2;
        /* 80074c80 */ r[A0]=r[A0]|0x8u; goto L80074ca0;
    L80074c88:
        n+=5;
        /* 80074c88 */ r[V0]=lw(r[S4]+0x4u);
        /* 80074c90 */ r[V0]=slt(r[V0],r[V1]);
        /* 80074c94 */ if(r[V0]==0u) goto L80074ca0;
        n+=1;
        /* 80074c9c */ r[A0]=r[A0]|0x4u;
    L80074ca0:
        n+=4;
        /* 80074ca0 */ r[V1]=lw(r[S5]+0x18u);
        /* 80074ca8 */ if((s32)r[V1]>=0) goto L80074cb8;
        n+=2;
        /* 80074cb0 */ r[A0]=r[A0]|0x20u; goto L80074cd0;
    L80074cb8:
        n+=5;
        /* 80074cb8 */ r[V0]=lw(r[S4]+0x8u);
        /* 80074cc0 */ r[V0]=slt(r[V0],r[V1]);
        /* 80074cc4 */ {const bool t=r[V0]==0u;r[V0]=r[A1]&r[A0]; if(t) goto L80074cd4;}
        n+=1;
        /* 80074ccc */ r[A0]=r[A0]|0x10u;
    L80074cd0:
        n+=1;
        /* 80074cd0 */ r[V0]=r[A1]&r[A0];
    L80074cd4:
        n+=3;
        /* 80074cd4 */ r[V0]=r[V0]&0xffu;
        /* 80074cd8 */ {const bool t=r[V0]!=0u;r[V0]=0xffffffffu; if(t) goto L80075584;}
        n+=4;
        /* 80074ce0 */ r[V1]=r[A3]&0xffu;
        /* 80074ce4 */ r[V0]=0x2u;
        /* 80074ce8 */ {const bool t=r[V1]!=r[V0];r[V0]=0x1u; if(t) goto L80074e24;}
        n+=4;
        /* 80074cf0 */ r[A2]=r[A2]^0x15u;
        /* 80074cf4 */ r[A0]=r[A2]&0xffu;
        /* 80074cf8 */ {const bool t=r[A0]!=r[V0];r[V0]=0x4u; if(t) goto L80074d68;}
        n+=3;
        /* 80074d00 */ r[V0]=r[A1]&0xffu;
        /* 80074d04 */ {const bool t=r[V0]!=r[A0];r[A0]=r[S5]; if(t) goto L80074d34;}
        n+=6;
        /* 80074d0c */ r[A1]=r[S4];
        /* 80074d10 */ r[A2]=lw(r[A1]);
        /* 80074d14 */ r[RA]=0x80074d1cu;r[A3]=r[S6]; face_yz();
        /* 80074d1c */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 80074d24 */ r[V0]=0x1000u;
        /* 80074d28 */ sw(r[S3]+0x0u,r[V0]);
        /* 80074d2c */ sw(r[S3]+0x4u,0u); goto L80075574;
    L80074d34:
        n+=2;
        /* 80074d34 */ {const bool t=r[V0]!=r[V1];r[V0]=0u-0x2u; if(t) goto L80075584;}
        n+=7;
        /* 80074d3c */ r[A0]=r[S5];
        /* 80074d40 */ r[A1]=r[S4];
        /* 80074d44 */ r[A2]=0u;
        /* 80074d48 */ r[RA]=0x80074d50u;r[A3]=r[S6]; face_yz();
        /* 80074d50 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 80074d58 */ r[V0]=0u-0x1000u;
        /* 80074d5c */ sw(r[S3]+0x0u,r[V0]);
        /* 80074d60 */ sw(r[S3]+0x4u,0u); goto L80075574;
    L80074d68:
        n+=2;
        /* 80074d68 */ {const bool t=r[A0]!=r[V0];r[V0]=0x10u; if(t) goto L80074dd4;}
        n+=3;
        /* 80074d70 */ r[V1]=r[A1]&0xffu;
        /* 80074d74 */ {const bool t=r[V1]!=r[A0];r[V0]=0x8u; if(t) goto L80074da4;}
        n+=7;
        /* 80074d7c */ r[A0]=r[S5];
        /* 80074d80 */ r[A1]=r[S4];
        /* 80074d84 */ r[A2]=lw(r[A1]+0x4u);
        /* 80074d88 */ r[RA]=0x80074d90u;r[A3]=r[S6]; face_xz();
        /* 80074d90 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 80074d98 */ r[V0]=0x1000u;
        /* 80074d9c */ sw(r[S3]+0x0u,0u); goto L80075570;
    L80074da4:
        n+=2;
        /* 80074da4 */ {const bool t=r[V1]!=r[V0];r[V0]=0u-0x2u; if(t) goto L80075584;}
        n+=7;
        /* 80074dac */ r[A0]=r[S5];
        /* 80074db0 */ r[A1]=r[S4];
        /* 80074db4 */ r[A2]=0u;
        /* 80074db8 */ r[RA]=0x80074dc0u;r[A3]=r[S6]; face_xz();
        /* 80074dc0 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 80074dc8 */ r[V0]=0u-0x1000u;
        /* 80074dcc */ sw(r[S3]+0x0u,0u); goto L80075570;
    L80074dd4:
        n+=2;
        /* 80074dd4 */ {const bool t=r[A0]!=r[V0];r[V0]=0u-0x2u; if(t) goto L80075584;}
        n+=3;
        /* 80074ddc */ r[V1]=r[A1]&0xffu;
        /* 80074de0 */ {const bool t=r[V1]!=r[A0];r[V0]=0x20u; if(t) goto L80074df8;}
        n+=4;
        /* 80074de8 */ r[A1]=r[S4];
        /* 80074dec */ r[A2]=lw(r[A1]+0x8u);
        /* 80074df0 */ r[A0]=r[S5]; goto L800751b8;
    L80074df8:
        n+=2;
        /* 80074df8 */ {const bool t=r[V1]!=r[V0];r[V0]=0u-0x2u; if(t) goto L80075584;}
        n+=7;
        /* 80074e00 */ r[A0]=r[S5];
        /* 80074e04 */ r[A1]=r[S4];
        /* 80074e08 */ r[A2]=0u;
        /* 80074e0c */ r[RA]=0x80074e14u;r[A3]=r[S6]; face_xy();
        /* 80074e14 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=2;
        /* 80074e1c */ r[V0]=0u-0x1000u; goto L800751cc;
    L80074e24:
        n+=2;
        /* 80074e24 */ {const bool t=r[V1]!=r[V0];r[V0]=r[A1]&0xffu; if(t) goto L80075428;}
        n+=3;
        /* 80074e2c */ r[A0]=r[A2]&0xffu;
        /* 80074e30 */ {const bool t=r[A0]!=r[V1];r[V0]=0x4u; if(t) goto L80074ff8;}
        n+=10;
        /* 80074e38 */ r[V1]=lw(r[S5]+0x14u);
        /* 80074e3c */ r[A0]=lw(r[S5]+0x4u);
        /* 80074e40 */ r[V0]=lw(r[S5]+0x18u);
        /* 80074e44 */ r[A2]=lw(r[S5]+0x8u);
        /* 80074e48 */ r[S1]=r[V1]-r[A0];
        /* 80074e4c */ r[S2]=r[V0]-r[A2];
        /* 80074e50 */ r[V1]=r[A1]&0x3cu;
        /* 80074e54 */ r[V0]=0x28u;
        /* 80074e58 */ {const bool t=r[V1]!=r[V0];r[V0]=0x18u; if(t) goto L80074ecc;}
        n+=10;
        /* 80074e60 */ r[S0]=0u-r[A2];
        /* 80074e64 */ mult(r[S1],r[S0]);
        /* 80074e68 */ r[V1]=c->lo;
        /* 80074e6c */ r[V0]=0u-r[A0];
        /* 80074e74 */ mult(r[S2],r[V0]);
        /* 80074e78 */ r[T4]=c->lo;
        /* 80074e7c */ r[V1]=r[V1]-r[T4];
        /* 80074e80 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L80074ea8;}
        n+=6;
        /* 80074e88 */ r[A1]=r[S4];
        /* 80074e8c */ r[A2]=0u;
        /* 80074e90 */ r[RA]=0x80074e98u;r[A3]=r[S6]; face_xy();
        /* 80074e98 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=2;
        /* 80074ea0 */ r[V0]=0u-0x1000u; goto L800751cc;
    L80074ea8:
        n+=6;
        /* 80074ea8 */ r[A1]=r[S4];
        /* 80074eac */ r[A2]=0u;
        /* 80074eb0 */ r[RA]=0x80074eb8u;r[A3]=r[S6]; face_xz();
        /* 80074eb8 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 80074ec0 */ r[V0]=0u-0x1000u;
        /* 80074ec4 */ sw(r[S3]+0x0u,0u); goto L80075570;
    L80074ecc:
        n+=2;
        /* 80074ecc */ {const bool t=r[V1]!=r[V0];r[V0]=0x24u; if(t) goto L80074f28;}
        n+=12;
        /* 80074ed4 */ r[A3]=lw(r[S4]+0x8u);
        /* 80074edc */ r[S0]=r[A3]-r[A2];
        /* 80074ee0 */ mult(r[S1],r[S0]);
        /* 80074ee4 */ r[V1]=c->lo;
        /* 80074ee8 */ r[V0]=0u-r[A0];
        /* 80074ef0 */ mult(r[S2],r[V0]);
        /* 80074ef4 */ r[T4]=c->lo;
        /* 80074ef8 */ r[V1]=r[V1]-r[T4];
        /* 80074efc */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L800751ac;}
        n+=6;
        /* 80074f04 */ r[A1]=r[S4];
        /* 80074f08 */ r[A2]=0u;
        /* 80074f0c */ r[RA]=0x80074f14u;r[A3]=r[S6]; face_xz();
        /* 80074f14 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 80074f1c */ r[V0]=0u-0x1000u;
        /* 80074f20 */ sw(r[S3]+0x0u,0u); goto L80075570;
    L80074f28:
        n+=2;
        /* 80074f28 */ {const bool t=r[V1]!=r[V0];r[V0]=0x14u; if(t) goto L80074f9c;}
        n+=11;
        /* 80074f30 */ r[S0]=0u-r[A2];
        /* 80074f34 */ mult(r[S1],r[S0]);
        /* 80074f38 */ r[A2]=lw(r[S4]+0x4u);
        /* 80074f3c */ r[V1]=c->lo;
        /* 80074f40 */ r[V0]=r[A2]-r[A0];
        /* 80074f48 */ mult(r[S2],r[V0]);
        /* 80074f4c */ r[T4]=c->lo;
        /* 80074f50 */ r[V1]=r[V1]-r[T4];
        /* 80074f54 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L80074f7c;}
        n+=5;
        /* 80074f5c */ r[A1]=r[S4];
        /* 80074f60 */ r[RA]=0x80074f68u;r[A3]=r[S6]; face_xz();
        /* 80074f68 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 80074f70 */ r[V0]=0x1000u;
        /* 80074f74 */ sw(r[S3]+0x0u,0u); goto L80075570;
    L80074f7c:
        n+=6;
        /* 80074f7c */ r[A1]=r[S4];
        /* 80074f80 */ r[A2]=0u;
        /* 80074f84 */ r[RA]=0x80074f8cu;r[A3]=r[S6]; face_xy();
        /* 80074f8c */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=2;
        /* 80074f94 */ r[V0]=0u-0x1000u; goto L800751cc;
    L80074f9c:
        n+=2;
        /* 80074f9c */ {const bool t=r[V1]!=r[V0];r[V0]=0u-0x2u; if(t) goto L80075584;}
        n+=13;
        /* 80074fa4 */ r[A3]=lw(r[S4]+0x8u);
        /* 80074fac */ r[S0]=r[A3]-r[A2];
        /* 80074fb0 */ mult(r[S1],r[S0]);
        /* 80074fb4 */ r[A2]=lw(r[S4]+0x4u);
        /* 80074fb8 */ r[V1]=c->lo;
        /* 80074fbc */ r[V0]=r[A2]-r[A0];
        /* 80074fc4 */ mult(r[S2],r[V0]);
        /* 80074fc8 */ r[T4]=c->lo;
        /* 80074fcc */ r[V1]=r[V1]-r[T4];
        /* 80074fd0 */ {const bool t=(s32)r[V1]>0;r[A0]=r[S5]; if(t) goto L800751b0;}
        n+=5;
        /* 80074fd8 */ r[A1]=r[S4];
        /* 80074fdc */ r[RA]=0x80074fe4u;r[A3]=r[S6]; face_xz();
        /* 80074fe4 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 80074fec */ r[V0]=0x1000u;
        /* 80074ff0 */ sw(r[S3]+0x0u,0u); goto L80075570;
    L80074ff8:
        n+=2;
        /* 80074ff8 */ {const bool t=r[A0]!=r[V0];r[V0]=0x10u; if(t) goto L80075200;}
        n+=10;
        /* 80075000 */ r[V1]=lw(r[S5]+0x10u);
        /* 80075004 */ r[A0]=lw(r[S5]);
        /* 80075008 */ r[V0]=lw(r[S5]+0x18u);
        /* 8007500c */ r[A2]=lw(r[S5]+0x8u);
        /* 80075010 */ r[S1]=r[V1]-r[A0];
        /* 80075014 */ r[S2]=r[V0]-r[A2];
        /* 80075018 */ r[V1]=r[A1]&0x33u;
        /* 8007501c */ r[V0]=0x22u;
        /* 80075020 */ {const bool t=r[V1]!=r[V0];r[V0]=0x12u; if(t) goto L80075098;}
        n+=10;
        /* 80075028 */ r[S0]=0u-r[A2];
        /* 8007502c */ mult(r[S1],r[S0]);
        /* 80075030 */ r[V1]=c->lo;
        /* 80075034 */ r[V0]=0u-r[A0];
        /* 8007503c */ mult(r[S2],r[V0]);
        /* 80075040 */ r[T4]=c->lo;
        /* 80075044 */ r[V1]=r[V1]-r[T4];
        /* 80075048 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L80075070;}
        n+=6;
        /* 80075050 */ r[A1]=r[S4];
        /* 80075054 */ r[A2]=0u;
        /* 80075058 */ r[RA]=0x80075060u;r[A3]=r[S6]; face_xy();
        /* 80075060 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=2;
        /* 80075068 */ r[V0]=0u-0x1000u; goto L800751cc;
    L80075070:
        n+=6;
        /* 80075070 */ r[A1]=r[S4];
        /* 80075074 */ r[A2]=0u;
        /* 80075078 */ r[RA]=0x80075080u;r[A3]=r[S6]; face_yz();
        /* 80075080 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 80075088 */ r[V0]=0u-0x1000u;
        /* 8007508c */ sw(r[S3]+0x0u,r[V0]);
        /* 80075090 */ sw(r[S3]+0x4u,0u); goto L80075574;
    L80075098:
        n+=2;
        /* 80075098 */ {const bool t=r[V1]!=r[V0];r[V0]=0x21u; if(t) goto L800750f8;}
        n+=12;
        /* 800750a0 */ r[A3]=lw(r[S4]+0x8u);
        /* 800750a8 */ r[S0]=r[A3]-r[A2];
        /* 800750ac */ mult(r[S1],r[S0]);
        /* 800750b0 */ r[V1]=c->lo;
        /* 800750b4 */ r[V0]=0u-r[A0];
        /* 800750bc */ mult(r[S2],r[V0]);
        /* 800750c0 */ r[T4]=c->lo;
        /* 800750c4 */ r[V1]=r[V1]-r[T4];
        /* 800750c8 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L800751ac;}
        n+=6;
        /* 800750d0 */ r[A1]=r[S4];
        /* 800750d4 */ r[A2]=0u;
        /* 800750d8 */ r[RA]=0x800750e0u;r[A3]=r[S6]; face_yz();
        /* 800750e0 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 800750e8 */ r[V0]=0u-0x1000u;
        /* 800750ec */ sw(r[S3]+0x0u,r[V0]);
        /* 800750f0 */ sw(r[S3]+0x4u,0u); goto L80075574;
    L800750f8:
        n+=2;
        /* 800750f8 */ {const bool t=r[V1]!=r[V0];r[V0]=0x11u; if(t) goto L80075170;}
        n+=11;
        /* 80075100 */ r[S0]=0u-r[A2];
        /* 80075104 */ mult(r[S1],r[S0]);
        /* 80075108 */ r[A2]=lw(r[S4]);
        /* 8007510c */ r[V1]=c->lo;
        /* 80075110 */ r[V0]=r[A2]-r[A0];
        /* 80075118 */ mult(r[S2],r[V0]);
        /* 8007511c */ r[T4]=c->lo;
        /* 80075120 */ r[V1]=r[V1]-r[T4];
        /* 80075124 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L80075150;}
        n+=5;
        /* 8007512c */ r[A1]=r[S4];
        /* 80075130 */ r[RA]=0x80075138u;r[A3]=r[S6]; face_yz();
        /* 80075138 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 80075140 */ r[V0]=0x1000u;
        /* 80075144 */ sw(r[S3]+0x0u,r[V0]);
        /* 80075148 */ sw(r[S3]+0x4u,0u); goto L80075574;
    L80075150:
        n+=6;
        /* 80075150 */ r[A1]=r[S4];
        /* 80075154 */ r[A2]=0u;
        /* 80075158 */ r[RA]=0x80075160u;r[A3]=r[S6]; face_xy();
        /* 80075160 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=2;
        /* 80075168 */ r[V0]=0u-0x1000u; goto L800751cc;
    L80075170:
        n+=2;
        /* 80075170 */ {const bool t=r[V1]!=r[V0];r[V0]=0u-0x2u; if(t) goto L80075584;}
        n+=13;
        /* 80075178 */ r[A3]=lw(r[S4]+0x8u);
        /* 80075180 */ r[S0]=r[A3]-r[A2];
        /* 80075184 */ mult(r[S1],r[S0]);
        /* 80075188 */ r[A2]=lw(r[S4]);
        /* 8007518c */ r[V1]=c->lo;
        /* 80075190 */ r[V0]=r[A2]-r[A0];
        /* 80075198 */ mult(r[S2],r[V0]);
        /* 8007519c */ r[T4]=c->lo;
        /* 800751a0 */ r[V1]=r[V1]-r[T4];
        /* 800751a4 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L800751dc;}
    L800751ac:
        n+=1;
        /* 800751ac */ r[A0]=r[S5];
    L800751b0:
        n+=2;
        /* 800751b0 */ r[A1]=r[S4];
        /* 800751b4 */ r[A2]=r[A3];
    L800751b8:
        n+=4;
        /* 800751b8 */ r[RA]=0x800751c0u;r[A3]=r[S6]; face_xy();
        /* 800751c0 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=1;
        /* 800751c8 */ r[V0]=0x1000u;
    L800751cc:
        n+=2;
        /* 800751cc */ sw(r[S3]+0x0u,0u);
        /* 800751d0 */ sw(r[S3]+0x4u,0u);
    L800751d4:
        n+=2;
        /* 800751d4 */ sw(r[S3]+0x8u,r[V0]); goto L80075578;
    L800751dc:
        n+=5;
        /* 800751dc */ r[A1]=r[S4];
        /* 800751e0 */ r[RA]=0x800751e8u;r[A3]=r[S6]; face_yz();
        /* 800751e8 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 800751f0 */ r[V0]=0x1000u;
        /* 800751f4 */ sw(r[S3]+0x0u,r[V0]);
        /* 800751f8 */ sw(r[S3]+0x4u,0u); goto L80075574;
    L80075200:
        n+=2;
        /* 80075200 */ {const bool t=r[A0]!=r[V0];r[V0]=0u-0x2u; if(t) goto L80075584;}
        n+=10;
        /* 80075208 */ r[V1]=lw(r[S5]+0x10u);
        /* 8007520c */ r[A0]=lw(r[S5]);
        /* 80075210 */ r[V0]=lw(r[S5]+0x14u);
        /* 80075214 */ r[A2]=lw(r[S5]+0x4u);
        /* 80075218 */ r[S1]=r[V1]-r[A0];
        /* 8007521c */ r[S2]=r[V0]-r[A2];
        /* 80075220 */ r[V1]=r[A1]&0xfu;
        /* 80075224 */ r[V0]=0xau;
        /* 80075228 */ {const bool t=r[V1]!=r[V0];r[V0]=0x6u; if(t) goto L800752a4;}
        n+=10;
        /* 80075230 */ r[S0]=0u-r[A2];
        /* 80075234 */ mult(r[S1],r[S0]);
        /* 80075238 */ r[V1]=c->lo;
        /* 8007523c */ r[V0]=0u-r[A0];
        /* 80075244 */ mult(r[S2],r[V0]);
        /* 80075248 */ r[T4]=c->lo;
        /* 8007524c */ r[V1]=r[V1]-r[T4];
        /* 80075250 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L8007527c;}
        n+=6;
        /* 80075258 */ r[A1]=r[S4];
        /* 8007525c */ r[A2]=0u;
        /* 80075260 */ r[RA]=0x80075268u;r[A3]=r[S6]; face_xz();
        /* 80075268 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 80075270 */ r[V0]=0u-0x1000u;
        /* 80075274 */ sw(r[S3]+0x0u,0u); goto L80075570;
    L8007527c:
        n+=6;
        /* 8007527c */ r[A1]=r[S4];
        /* 80075280 */ r[A2]=0u;
        /* 80075284 */ r[RA]=0x8007528cu;r[A3]=r[S6]; face_yz();
        /* 8007528c */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 80075294 */ r[V0]=0u-0x1000u;
        /* 80075298 */ sw(r[S3]+0x0u,r[V0]);
        /* 8007529c */ sw(r[S3]+0x4u,0u); goto L80075574;
    L800752a4:
        n+=2;
        /* 800752a4 */ {const bool t=r[V1]!=r[V0];r[V0]=0x9u; if(t) goto L80075328;}
        n+=12;
        /* 800752ac */ r[A3]=lw(r[S4]+0x4u);
        /* 800752b4 */ r[S0]=r[A3]-r[A2];
        /* 800752b8 */ mult(r[S1],r[S0]);
        /* 800752bc */ r[V1]=c->lo;
        /* 800752c0 */ r[V0]=0u-r[A0];
        /* 800752c8 */ mult(r[S2],r[V0]);
        /* 800752cc */ r[T4]=c->lo;
        /* 800752d0 */ r[V1]=r[V1]-r[T4];
        /* 800752d4 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L80075304;}
        n+=6;
        /* 800752dc */ r[A1]=r[S4];
        /* 800752e0 */ r[A2]=0u;
        /* 800752e4 */ r[RA]=0x800752ecu;r[A3]=r[S6]; face_yz();
        /* 800752ec */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 800752f4 */ r[V0]=0u-0x1000u;
        /* 800752f8 */ sw(r[S3]+0x0u,r[V0]);
        /* 800752fc */ sw(r[S3]+0x4u,0u); goto L80075574;
    L80075304:
        n+=6;
        /* 80075304 */ r[A1]=r[S4];
        /* 80075308 */ r[A2]=r[A3];
        /* 8007530c */ r[RA]=0x80075314u;r[A3]=r[S6]; face_xz();
        /* 80075314 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 8007531c */ r[V0]=0x1000u;
        /* 80075320 */ sw(r[S3]+0x0u,0u); goto L80075570;
    L80075328:
        n+=2;
        /* 80075328 */ {const bool t=r[V1]!=r[V0];r[V0]=0x5u; if(t) goto L800753a4;}
        n+=11;
        /* 80075330 */ r[S0]=0u-r[A2];
        /* 80075334 */ mult(r[S1],r[S0]);
        /* 80075338 */ r[A2]=lw(r[S4]);
        /* 8007533c */ r[V1]=c->lo;
        /* 80075340 */ r[V0]=r[A2]-r[A0];
        /* 80075348 */ mult(r[S2],r[V0]);
        /* 8007534c */ r[T4]=c->lo;
        /* 80075350 */ r[V1]=r[V1]-r[T4];
        /* 80075354 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L80075380;}
        n+=5;
        /* 8007535c */ r[A1]=r[S4];
        /* 80075360 */ r[RA]=0x80075368u;r[A3]=r[S6]; face_yz();
        /* 80075368 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 80075370 */ r[V0]=0x1000u;
        /* 80075374 */ sw(r[S3]+0x0u,r[V0]);
        /* 80075378 */ sw(r[S3]+0x4u,0u); goto L80075574;
    L80075380:
        n+=6;
        /* 80075380 */ r[A1]=r[S4];
        /* 80075384 */ r[A2]=0u;
        /* 80075388 */ r[RA]=0x80075390u;r[A3]=r[S6]; face_xz();
        /* 80075390 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 80075398 */ r[V0]=0u-0x1000u;
        /* 8007539c */ sw(r[S3]+0x0u,0u); goto L80075570;
    L800753a4:
        n+=2;
        /* 800753a4 */ {const bool t=r[V1]!=r[V0];r[V0]=0u-0x2u; if(t) goto L80075584;}
        n+=13;
        /* 800753ac */ r[A3]=lw(r[S4]+0x4u);
        /* 800753b4 */ r[S0]=r[A3]-r[A2];
        /* 800753b8 */ mult(r[S1],r[S0]);
        /* 800753bc */ r[A2]=lw(r[S4]);
        /* 800753c0 */ r[V1]=c->lo;
        /* 800753c4 */ r[V0]=r[A2]-r[A0];
        /* 800753cc */ mult(r[S2],r[V0]);
        /* 800753d0 */ r[T4]=c->lo;
        /* 800753d4 */ r[V1]=r[V1]-r[T4];
        /* 800753d8 */ {const bool t=(s32)r[V1]<=0;r[A0]=r[S5]; if(t) goto L80075404;}
        n+=6;
        /* 800753e0 */ r[A1]=r[S4];
        /* 800753e4 */ r[A2]=r[A3];
        /* 800753e8 */ r[RA]=0x800753f0u;r[A3]=r[S6]; face_xz();
        /* 800753f0 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=3;
        /* 800753f8 */ r[V0]=0x1000u;
        /* 800753fc */ sw(r[S3]+0x0u,0u); goto L80075570;
    L80075404:
        n+=5;
        /* 80075404 */ r[A1]=r[S4];
        /* 80075408 */ r[RA]=0x80075410u;r[A3]=r[S6]; face_yz();
        /* 80075410 */ {const bool t=r[S3]==0u;r[V1]=r[V0]; if(t) goto L80075578;}
        n+=4;
        /* 80075418 */ r[V0]=0x1000u;
        /* 8007541c */ sw(r[S3]+0x0u,r[V0]);
        /* 80075420 */ sw(r[S3]+0x4u,0u); goto L80075574;
    L80075428:
        n+=4;
        /* 80075428 */ r[V1]=r[V0]-0x15u;
        /* 8007542c */ r[V0]=(u32)(r[V1]<0x16u);
        /* 80075430 */ {const bool t=r[V0]==0u;r[V0]=0x80010000u; if(t) goto L800754ac;}
        n+=7;
        /* 80075438 */ r[V0]=r[V0]+0x6c38u;
        /* 8007543c */ r[V1]=r[V1]<<2;
        /* 80075440 */ r[V1]=r[V1]+r[V0];
        /* 80075444 */ r[V0]=lw(r[V1]);
        /* 8007544c */ {const u32 t=r[V0]; switch(t) {case 0x80075454u: goto L80075454; case 0x8007545cu: goto L8007545c; case 0x8007546cu: goto L8007546c; case 0x80075478u: goto L80075478; case 0x80075488u: goto L80075488; case 0x80075490u: goto L80075490; case 0x8007549cu: goto L8007549c; case 0x800754acu: goto L800754ac; default: jump_out(t); return;}}
    L80075454:
        n+=2;
        /* 80075454 */ r[S1]=0u; goto L8007547c;
    L8007545c:
        n+=4;
        /* 8007545c */ r[S1]=0u;
        /* 80075460 */ r[S0]=lw(r[S4]);
        /* 80075464 */ r[S2]=0u; goto L800754b8;
    L8007546c:
        n+=3;
        /* 8007546c */ r[S1]=0u;
        /* 80075470 */ r[S0]=r[S1]; goto L800754b4;
    L80075478:
        n+=1;
        /* 80075478 */ r[S1]=lw(r[S4]+0x8u);
    L8007547c:
        n+=3;
        /* 8007547c */ r[S0]=0u;
        /* 80075480 */ r[S2]=0u; goto L800754b8;
    L80075488:
        n+=2;
        /* 80075488 */ r[S1]=0u; goto L800754b0;
    L80075490:
        n+=3;
        /* 80075490 */ r[S1]=lw(r[S4]+0x8u);
        /* 80075494 */ r[S0]=0u; goto L800754b4;
    L8007549c:
        n+=4;
        /* 8007549c */ r[S1]=lw(r[S4]+0x8u);
        /* 800754a0 */ r[S0]=lw(r[S4]);
        /* 800754a4 */ r[S2]=0u; goto L800754b8;
    L800754ac:
        n+=1;
        /* 800754ac */ r[S1]=lw(r[S4]+0x8u);
    L800754b0:
        n+=1;
        /* 800754b0 */ r[S0]=lw(r[S4]);
    L800754b4:
        n+=1;
        /* 800754b4 */ r[S2]=lw(r[S4]+0x4u);
    L800754b8:
        n+=8;
        /* 800754b8 */ r[A0]=r[S5];
        /* 800754bc */ r[A1]=r[S4];
        /* 800754c0 */ r[A2]=r[S1];
        /* 800754c4 */ r[RA]=0x800754ccu;r[A3]=r[S6]; face_xy();
        /* 800754cc */ r[V1]=r[V0];
        /* 800754d0 */ {const bool t=(s32)r[V1]<0;r[A0]=r[S5]; if(t) goto L800754fc;}
        n+=2;
        /* 800754d8 */ if(r[S3]==0u) goto L80075578;
        n+=3;
        /* 800754e0 */ sw(r[S3]+0x0u,0u);
        /* 800754e4 */ {const bool t=r[S1]==0u;sw(r[S3]+0x4u,0u); if(t) goto L800754f4;}
        n+=2;
        /* 800754ec */ r[V0]=0x1000u; goto L800751d4;
    L800754f4:
        n+=2;
        /* 800754f4 */ r[V0]=0u-0x1000u; goto L800751d4;
    L800754fc:
        n+=7;
        /* 800754fc */ r[A1]=r[S4];
        /* 80075500 */ r[A2]=r[S0];
        /* 80075504 */ r[RA]=0x8007550cu;r[A3]=r[S6]; face_yz();
        /* 8007550c */ r[V1]=r[V0];
        /* 80075510 */ {const bool t=(s32)r[V1]<0;r[A0]=r[S5]; if(t) goto L80075538;}
        n+=2;
        /* 80075518 */ if(r[S3]==0u) goto L80075578;
        n+=2;
        /* 80075520 */ {const bool t=r[S0]!=0u;r[V0]=0x1000u; if(t) goto L8007552c;}
        n+=1;
        /* 80075528 */ r[V0]=0u-0x1000u;
    L8007552c:
        n+=3;
        /* 8007552c */ sw(r[S3]+0x0u,r[V0]);
        /* 80075530 */ sw(r[S3]+0x4u,0u); goto L80075574;
    L80075538:
        n+=7;
        /* 80075538 */ r[A1]=r[S4];
        /* 8007553c */ r[A2]=r[S2];
        /* 80075540 */ r[RA]=0x80075548u;r[A3]=r[S6]; face_xz();
        /* 80075548 */ r[V1]=r[V0];
        /* 8007554c */ if((s32)r[V1]<0) goto L80075580;
        n+=2;
        /* 80075554 */ if(r[S3]==0u) goto L80075578;
        n+=2;
        /* 8007555c */ {const bool t=r[S2]==0u;sw(r[S3]+0x0u,0u); if(t) goto L8007556c;}
        n+=2;
        /* 80075564 */ r[V0]=0x1000u; goto L80075570;
    L8007556c:
        n+=1;
        /* 8007556c */ r[V0]=0u-0x1000u;
    L80075570:
        n+=1;
        /* 80075570 */ sw(r[S3]+0x4u,r[V0]);
    L80075574:
        n+=1;
        /* 80075574 */ sw(r[S3]+0x8u,0u);
    L80075578:
        n+=2;
        /* 80075578 */ r[V0]=r[V1]; goto L80075584;
    L80075580:
        n+=1;
        /* 80075580 */ r[V0]=0xffffffffu;
    L80075584:
        n+=10;
        /* 80075584 */ r[RA]=lw(r[SP]+0x2cu);
        /* 80075588 */ r[S6]=lw(r[SP]+0x28u);
        /* 8007558c */ r[S5]=lw(r[SP]+0x24u);
        /* 80075590 */ r[S4]=lw(r[SP]+0x20u);
        /* 80075594 */ r[S3]=lw(r[SP]+0x1cu);
        /* 80075598 */ r[S2]=lw(r[SP]+0x18u);
        /* 8007559c */ r[S1]=lw(r[SP]+0x14u);
        /* 800755a0 */ r[S0]=lw(r[SP]+0x10u);
        /* 800755a4 */ r[SP]=r[SP]+0x30u; return;
    }
    // 8007492c-800749d0
    void face_xy() {
        n+=12;
        /* 8007492c */ r[SP]=r[SP]-0x28u;
        /* 80074930 */ sw(r[SP]+0x1cu,r[S1]);
        /* 80074934 */ r[S1]=r[A1];
        /* 80074938 */ sw(r[SP]+0x18u,r[S0]);
        /* 8007493c */ r[S0]=r[A3];
        /* 80074940 */ r[A1]=r[A2];
        /* 80074944 */ r[A2]=r[S0];
        /* 80074948 */ sw(r[SP]+0x20u,r[RA]);
        /* 8007494c */ r[RA]=0x80074954u;r[A3]=r[SP]+0x10u; plane_z();
        /* 80074954 */ {const bool t=(s32)r[V0]<0;r[V0]=0xffffffffu; if(t) goto L800749bc;}
        n+=5;
        /* 8007495c */ r[A1]=lw(r[SP]+0x10u);
        /* 80074964 */ r[V0]=(u32)(r[A1]<0x1001u);
        /* 80074968 */ {const bool t=r[V0]==0u;r[V0]=0xffffffffu; if(t) goto L800749bc;}
        n+=4;
        /* 80074970 */ r[A0]=lw(r[S0]);
        /* 80074978 */ if((s32)r[A0]<0) goto L800749bc;
        n+=5;
        /* 80074980 */ r[V1]=lw(r[S1]);
        /* 80074988 */ r[V1]=slt(r[V1],r[A0]);
        /* 8007498c */ if(r[V1]!=0u) goto L800749bc;
        n+=4;
        /* 80074994 */ r[A2]=lw(r[S0]+0x4u);
        /* 8007499c */ if((s32)r[A2]<0) goto L800749bc;
        n+=5;
        /* 800749a4 */ r[V1]=lw(r[S1]+0x4u);
        /* 800749ac */ r[V1]=slt(r[V1],r[A2]);
        /* 800749b0 */ if(r[V1]!=0u) goto L800749bc;
        n+=1;
        /* 800749b8 */ r[V0]=r[A1];
    L800749bc:
        n+=5;
        /* 800749bc */ r[RA]=lw(r[SP]+0x20u);
        /* 800749c0 */ r[S1]=lw(r[SP]+0x1cu);
        /* 800749c4 */ r[S0]=lw(r[SP]+0x18u);
        /* 800749c8 */ r[SP]=r[SP]+0x28u; return;
    }
    // 800749d0-80074a74
    void face_xz() {
        n+=12;
        /* 800749d0 */ r[SP]=r[SP]-0x28u;
        /* 800749d4 */ sw(r[SP]+0x1cu,r[S1]);
        /* 800749d8 */ r[S1]=r[A1];
        /* 800749dc */ sw(r[SP]+0x18u,r[S0]);
        /* 800749e0 */ r[S0]=r[A3];
        /* 800749e4 */ r[A1]=r[A2];
        /* 800749e8 */ r[A2]=r[S0];
        /* 800749ec */ sw(r[SP]+0x20u,r[RA]);
        /* 800749f0 */ r[RA]=0x800749f8u;r[A3]=r[SP]+0x10u; plane_y();
        /* 800749f8 */ {const bool t=(s32)r[V0]<0;r[V0]=0xffffffffu; if(t) goto L80074a60;}
        n+=5;
        /* 80074a00 */ r[A1]=lw(r[SP]+0x10u);
        /* 80074a08 */ r[V0]=(u32)(r[A1]<0x1001u);
        /* 80074a0c */ {const bool t=r[V0]==0u;r[V0]=0xffffffffu; if(t) goto L80074a60;}
        n+=4;
        /* 80074a14 */ r[A0]=lw(r[S0]);
        /* 80074a1c */ if((s32)r[A0]<0) goto L80074a60;
        n+=5;
        /* 80074a24 */ r[V1]=lw(r[S1]);
        /* 80074a2c */ r[V1]=slt(r[V1],r[A0]);
        /* 80074a30 */ if(r[V1]!=0u) goto L80074a60;
        n+=4;
        /* 80074a38 */ r[A2]=lw(r[S0]+0x8u);
        /* 80074a40 */ if((s32)r[A2]<0) goto L80074a60;
        n+=5;
        /* 80074a48 */ r[V1]=lw(r[S1]+0x8u);
        /* 80074a50 */ r[V1]=slt(r[V1],r[A2]);
        /* 80074a54 */ if(r[V1]!=0u) goto L80074a60;
        n+=1;
        /* 80074a5c */ r[V0]=r[A1];
    L80074a60:
        n+=5;
        /* 80074a60 */ r[RA]=lw(r[SP]+0x20u);
        /* 80074a64 */ r[S1]=lw(r[SP]+0x1cu);
        /* 80074a68 */ r[S0]=lw(r[SP]+0x18u);
        /* 80074a6c */ r[SP]=r[SP]+0x28u; return;
    }
    // 80074a74-80074b18
    void face_yz() {
        n+=12;
        /* 80074a74 */ r[SP]=r[SP]-0x28u;
        /* 80074a78 */ sw(r[SP]+0x1cu,r[S1]);
        /* 80074a7c */ r[S1]=r[A1];
        /* 80074a80 */ sw(r[SP]+0x18u,r[S0]);
        /* 80074a84 */ r[S0]=r[A3];
        /* 80074a88 */ r[A1]=r[A2];
        /* 80074a8c */ r[A2]=r[S0];
        /* 80074a90 */ sw(r[SP]+0x20u,r[RA]);
        /* 80074a94 */ r[RA]=0x80074a9cu;r[A3]=r[SP]+0x10u; plane_x();
        /* 80074a9c */ {const bool t=(s32)r[V0]<0;r[V0]=0xffffffffu; if(t) goto L80074b04;}
        n+=5;
        /* 80074aa4 */ r[A1]=lw(r[SP]+0x10u);
        /* 80074aac */ r[V0]=(u32)(r[A1]<0x1001u);
        /* 80074ab0 */ {const bool t=r[V0]==0u;r[V0]=0xffffffffu; if(t) goto L80074b04;}
        n+=4;
        /* 80074ab8 */ r[A0]=lw(r[S0]+0x4u);
        /* 80074ac0 */ if((s32)r[A0]<0) goto L80074b04;
        n+=5;
        /* 80074ac8 */ r[V1]=lw(r[S1]+0x4u);
        /* 80074ad0 */ r[V1]=slt(r[V1],r[A0]);
        /* 80074ad4 */ if(r[V1]!=0u) goto L80074b04;
        n+=4;
        /* 80074adc */ r[A2]=lw(r[S0]+0x8u);
        /* 80074ae4 */ if((s32)r[A2]<0) goto L80074b04;
        n+=5;
        /* 80074aec */ r[V1]=lw(r[S1]+0x8u);
        /* 80074af4 */ r[V1]=slt(r[V1],r[A2]);
        /* 80074af8 */ if(r[V1]!=0u) goto L80074b04;
        n+=1;
        /* 80074b00 */ r[V0]=r[A1];
    L80074b04:
        n+=5;
        /* 80074b04 */ r[RA]=lw(r[SP]+0x20u);
        /* 80074b08 */ r[S1]=lw(r[SP]+0x1cu);
        /* 80074b0c */ r[S0]=lw(r[SP]+0x18u);
        /* 80074b10 */ r[SP]=r[SP]+0x28u; return;
    }
    // 8007441c-800745c4
    void plane_x() {
        n+=12;
        /* 8007441c */ r[T1]=r[A0];
        /* 80074420 */ r[T2]=lw(r[T1]);
        /* 80074424 */ r[V0]=lw(r[T1]+0x10u);
        /* 80074428 */ r[T3]=lw(r[T1]+0x4u);
        /* 8007442c */ r[T4]=lw(r[T1]+0x8u);
        /* 80074430 */ r[A0]=r[V0]-r[T2];
        /* 80074434 */ r[A1]=r[A1]-r[T2];
        /* 80074438 */ r[V0]=r[A0]<<12;
        /* 8007443c */ r[T0]=sra(r[V0],12);
        /* 80074440 */ r[A1]=r[A1]<<12;
        /* 80074444 */ {const bool t=r[T0]==0u;r[A1]=sra(r[A1],12); if(t) goto L80074578;}
        n+=2;
        /* 8007444c */ {const bool t=r[A3]==0u;r[V0]=r[A1]<<12; if(t) goto L80074488;}
        n+=3;
        /* 80074454 */ div(r[V0],r[T0]);
        /* 80074458 */ if(r[T0]!=0u) goto L80074464;
        n+=1;
    L80074464:
        n+=3;
        /* 80074464 */ r[AT]=0xffffffffu;
        /* 80074468 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L8007447c;}
        n+=2;
        /* 80074470 */ if(r[V0]!=r[AT]) goto L8007447c;
        n+=1;
    L8007447c:
        n+=3;
        /* 8007447c */ r[V0]=c->lo;
        /* 80074484 */ sw(r[A3]+0x0u,r[V0]);
    L80074488:
        n+=2;
        /* 80074488 */ {const bool t=r[A2]==0u;mult(r[A0],r[A1]); if(t) goto L80074570;}
        n+=6;
        /* 80074490 */ r[V1]=c->lo;
        /* 8007449c */ div(r[V1],r[T0]);
        /* 800744a0 */ if(r[T0]!=0u) goto L800744ac;
        n+=1;
    L800744ac:
        n+=3;
        /* 800744ac */ r[AT]=0xffffffffu;
        /* 800744b0 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L800744c4;}
        n+=2;
        /* 800744b8 */ if(r[V1]!=r[AT]) goto L800744c4;
        n+=1;
    L800744c4:
        n+=11;
        /* 800744c4 */ r[A0]=c->lo;
        /* 800744c8 */ r[V0]=lw(r[T1]+0x14u);
        /* 800744d0 */ r[V0]=r[V0]-r[T3];
        /* 800744d4 */ mult(r[V0],r[A1]);
        /* 800744d8 */ r[V1]=c->lo;
        /* 800744e4 */ div(r[V1],r[T0]);
        /* 800744e8 */ if(r[T0]!=0u) goto L800744f4;
        n+=1;
    L800744f4:
        n+=3;
        /* 800744f4 */ r[AT]=0xffffffffu;
        /* 800744f8 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L8007450c;}
        n+=2;
        /* 80074500 */ if(r[V1]!=r[AT]) goto L8007450c;
        n+=1;
    L8007450c:
        n+=11;
        /* 8007450c */ r[V1]=c->lo;
        /* 80074510 */ r[V0]=lw(r[T1]+0x18u);
        /* 80074518 */ r[V0]=r[V0]-r[T4];
        /* 8007451c */ mult(r[V0],r[A1]);
        /* 80074520 */ r[T1]=c->lo;
        /* 8007452c */ div(r[T1],r[T0]);
        /* 80074530 */ if(r[T0]!=0u) goto L8007453c;
        n+=1;
    L8007453c:
        n+=3;
        /* 8007453c */ r[AT]=0xffffffffu;
        /* 80074540 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L80074554;}
        n+=2;
        /* 80074548 */ if(r[T1]!=r[AT]) goto L80074554;
        n+=1;
    L80074554:
        n+=7;
        /* 80074554 */ r[V0]=c->lo;
        /* 80074558 */ r[A0]=r[T2]+r[A0];
        /* 8007455c */ sw(r[A2]+0x0u,r[A0]);
        /* 80074560 */ r[V1]=r[T3]+r[V1];
        /* 80074564 */ sw(r[A2]+0x4u,r[V1]);
        /* 80074568 */ r[V0]=r[T4]+r[V0];
        /* 8007456c */ sw(r[A2]+0x8u,r[V0]);
    L80074570:
        n+=2;
        /* 80074570 */ r[V0]=0u; return;
    L80074578:
        n+=2;
        /* 80074578 */ {const bool t=r[A1]!=0u;r[V0]=0xffffffffu; if(t) goto L800745bc;}
        n+=2;
        /* 80074580 */ if(r[A3]==0u) goto L8007458c;
        n+=1;
        /* 80074588 */ sw(r[A3]+0x0u,0u);
    L8007458c:
        n+=2;
        /* 8007458c */ if(r[A2]==0u) goto L800745b4;
        n+=8;
        /* 80074594 */ r[T5]=lw(r[T1]);
        /* 80074598 */ r[T6]=lw(r[T1]+0x4u);
        /* 8007459c */ r[T7]=lw(r[T1]+0x8u);
        /* 800745a0 */ r[T8]=lw(r[T1]+0xcu);
        /* 800745a4 */ sw(r[A2]+0x0u,r[T5]);
        /* 800745a8 */ sw(r[A2]+0x4u,r[T6]);
        /* 800745ac */ sw(r[A2]+0x8u,r[T7]);
        /* 800745b0 */ sw(r[A2]+0xcu,r[T8]);
    L800745b4:
        n+=2;
        /* 800745b4 */ r[V0]=0x1u; return;
    L800745bc:
        n+=2;
        /* 800745bc */  return;
    }
    // 800745c4-80074778
    void plane_y() {
        n+=12;
        /* 800745c4 */ r[T1]=r[A0];
        /* 800745c8 */ r[T2]=lw(r[T1]+0x4u);
        /* 800745cc */ r[V0]=lw(r[T1]+0x14u);
        /* 800745d0 */ r[T4]=lw(r[T1]);
        /* 800745d4 */ r[T5]=lw(r[T1]+0x8u);
        /* 800745d8 */ r[T3]=r[V0]-r[T2];
        /* 800745dc */ r[A1]=r[A1]-r[T2];
        /* 800745e0 */ r[V0]=r[T3]<<12;
        /* 800745e4 */ r[T0]=sra(r[V0],12);
        /* 800745e8 */ r[A1]=r[A1]<<12;
        /* 800745ec */ {const bool t=r[T0]==0u;r[A1]=sra(r[A1],12); if(t) goto L8007472c;}
        n+=2;
        /* 800745f4 */ {const bool t=r[A3]==0u;r[V0]=r[A1]<<12; if(t) goto L80074630;}
        n+=3;
        /* 800745fc */ div(r[V0],r[T0]);
        /* 80074600 */ if(r[T0]!=0u) goto L8007460c;
        n+=1;
    L8007460c:
        n+=3;
        /* 8007460c */ r[AT]=0xffffffffu;
        /* 80074610 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L80074624;}
        n+=2;
        /* 80074618 */ if(r[V0]!=r[AT]) goto L80074624;
        n+=1;
    L80074624:
        n+=3;
        /* 80074624 */ r[V0]=c->lo;
        /* 8007462c */ sw(r[A3]+0x0u,r[V0]);
    L80074630:
        n+=2;
        /* 80074630 */ if(r[A2]==0u) goto L80074724;
        n+=10;
        /* 80074638 */ r[V0]=lw(r[T1]+0x10u);
        /* 80074640 */ r[V0]=r[V0]-r[T4];
        /* 80074644 */ mult(r[V0],r[A1]);
        /* 80074648 */ r[V1]=c->lo;
        /* 80074654 */ div(r[V1],r[T0]);
        /* 80074658 */ if(r[T0]!=0u) goto L80074664;
        n+=1;
    L80074664:
        n+=3;
        /* 80074664 */ r[AT]=0xffffffffu;
        /* 80074668 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L8007467c;}
        n+=2;
        /* 80074670 */ if(r[V1]!=r[AT]) goto L8007467c;
        n+=1;
    L8007467c:
        n+=10;
        /* 8007467c */ r[A0]=c->lo;
        /* 80074688 */ mult(r[T3],r[A1]);
        /* 8007468c */ r[V1]=c->lo;
        /* 80074698 */ div(r[V1],r[T0]);
        /* 8007469c */ if(r[T0]!=0u) goto L800746a8;
        n+=1;
    L800746a8:
        n+=3;
        /* 800746a8 */ r[AT]=0xffffffffu;
        /* 800746ac */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L800746c0;}
        n+=2;
        /* 800746b4 */ if(r[V1]!=r[AT]) goto L800746c0;
        n+=1;
    L800746c0:
        n+=11;
        /* 800746c0 */ r[V1]=c->lo;
        /* 800746c4 */ r[V0]=lw(r[T1]+0x18u);
        /* 800746cc */ r[V0]=r[V0]-r[T5];
        /* 800746d0 */ mult(r[V0],r[A1]);
        /* 800746d4 */ r[T1]=c->lo;
        /* 800746e0 */ div(r[T1],r[T0]);
        /* 800746e4 */ if(r[T0]!=0u) goto L800746f0;
        n+=1;
    L800746f0:
        n+=3;
        /* 800746f0 */ r[AT]=0xffffffffu;
        /* 800746f4 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L80074708;}
        n+=2;
        /* 800746fc */ if(r[T1]!=r[AT]) goto L80074708;
        n+=1;
    L80074708:
        n+=7;
        /* 80074708 */ r[V0]=c->lo;
        /* 8007470c */ r[A0]=r[T4]+r[A0];
        /* 80074710 */ sw(r[A2]+0x0u,r[A0]);
        /* 80074714 */ r[V1]=r[T2]+r[V1];
        /* 80074718 */ sw(r[A2]+0x4u,r[V1]);
        /* 8007471c */ r[V0]=r[T5]+r[V0];
        /* 80074720 */ sw(r[A2]+0x8u,r[V0]);
    L80074724:
        n+=2;
        /* 80074724 */ r[V0]=0u; return;
    L8007472c:
        n+=2;
        /* 8007472c */ {const bool t=r[A1]!=0u;r[V0]=0xffffffffu; if(t) goto L80074770;}
        n+=2;
        /* 80074734 */ if(r[A3]==0u) goto L80074740;
        n+=1;
        /* 8007473c */ sw(r[A3]+0x0u,0u);
    L80074740:
        n+=2;
        /* 80074740 */ if(r[A2]==0u) goto L80074768;
        n+=8;
        /* 80074748 */ r[T6]=lw(r[T1]);
        /* 8007474c */ r[T7]=lw(r[T1]+0x4u);
        /* 80074750 */ r[T8]=lw(r[T1]+0x8u);
        /* 80074754 */ r[T9]=lw(r[T1]+0xcu);
        /* 80074758 */ sw(r[A2]+0x0u,r[T6]);
        /* 8007475c */ sw(r[A2]+0x4u,r[T7]);
        /* 80074760 */ sw(r[A2]+0x8u,r[T8]);
        /* 80074764 */ sw(r[A2]+0xcu,r[T9]);
    L80074768:
        n+=2;
        /* 80074768 */ r[V0]=0x1u; return;
    L80074770:
        n+=2;
        /* 80074770 */  return;
    }
    // 80074778-8007492c
    void plane_z() {
        n+=12;
        /* 80074778 */ r[T1]=r[A0];
        /* 8007477c */ r[T2]=lw(r[T1]+0x8u);
        /* 80074780 */ r[V0]=lw(r[T1]+0x18u);
        /* 80074784 */ r[T4]=lw(r[T1]);
        /* 80074788 */ r[T5]=lw(r[T1]+0x4u);
        /* 8007478c */ r[T3]=r[V0]-r[T2];
        /* 80074790 */ r[A1]=r[A1]-r[T2];
        /* 80074794 */ r[V0]=r[T3]<<12;
        /* 80074798 */ r[T0]=sra(r[V0],12);
        /* 8007479c */ r[A1]=r[A1]<<12;
        /* 800747a0 */ {const bool t=r[T0]==0u;r[A1]=sra(r[A1],12); if(t) goto L800748e0;}
        n+=2;
        /* 800747a8 */ {const bool t=r[A3]==0u;r[V0]=r[A1]<<12; if(t) goto L800747e4;}
        n+=3;
        /* 800747b0 */ div(r[V0],r[T0]);
        /* 800747b4 */ if(r[T0]!=0u) goto L800747c0;
        n+=1;
    L800747c0:
        n+=3;
        /* 800747c0 */ r[AT]=0xffffffffu;
        /* 800747c4 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L800747d8;}
        n+=2;
        /* 800747cc */ if(r[V0]!=r[AT]) goto L800747d8;
        n+=1;
    L800747d8:
        n+=3;
        /* 800747d8 */ r[V0]=c->lo;
        /* 800747e0 */ sw(r[A3]+0x0u,r[V0]);
    L800747e4:
        n+=2;
        /* 800747e4 */ if(r[A2]==0u) goto L800748d8;
        n+=10;
        /* 800747ec */ r[V0]=lw(r[T1]+0x10u);
        /* 800747f4 */ r[V0]=r[V0]-r[T4];
        /* 800747f8 */ mult(r[V0],r[A1]);
        /* 800747fc */ r[V1]=c->lo;
        /* 80074808 */ div(r[V1],r[T0]);
        /* 8007480c */ if(r[T0]!=0u) goto L80074818;
        n+=1;
    L80074818:
        n+=3;
        /* 80074818 */ r[AT]=0xffffffffu;
        /* 8007481c */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L80074830;}
        n+=2;
        /* 80074824 */ if(r[V1]!=r[AT]) goto L80074830;
        n+=1;
    L80074830:
        n+=10;
        /* 80074830 */ r[A0]=c->lo;
        /* 8007483c */ mult(r[T3],r[A1]);
        /* 80074840 */ r[V1]=c->lo;
        /* 8007484c */ div(r[V1],r[T0]);
        /* 80074850 */ if(r[T0]!=0u) goto L8007485c;
        n+=1;
    L8007485c:
        n+=3;
        /* 8007485c */ r[AT]=0xffffffffu;
        /* 80074860 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L80074874;}
        n+=2;
        /* 80074868 */ if(r[V1]!=r[AT]) goto L80074874;
        n+=1;
    L80074874:
        n+=11;
        /* 80074874 */ r[V1]=c->lo;
        /* 80074878 */ r[V0]=lw(r[T1]+0x14u);
        /* 80074880 */ r[V0]=r[V0]-r[T5];
        /* 80074884 */ mult(r[V0],r[A1]);
        /* 80074888 */ r[T1]=c->lo;
        /* 80074894 */ div(r[T1],r[T0]);
        /* 80074898 */ if(r[T0]!=0u) goto L800748a4;
        n+=1;
    L800748a4:
        n+=3;
        /* 800748a4 */ r[AT]=0xffffffffu;
        /* 800748a8 */ {const bool t=r[T0]!=r[AT];r[AT]=0x80000000u; if(t) goto L800748bc;}
        n+=2;
        /* 800748b0 */ if(r[T1]!=r[AT]) goto L800748bc;
        n+=1;
    L800748bc:
        n+=7;
        /* 800748bc */ r[V0]=c->lo;
        /* 800748c0 */ r[A0]=r[T4]+r[A0];
        /* 800748c4 */ sw(r[A2]+0x0u,r[A0]);
        /* 800748c8 */ r[V1]=r[T2]+r[V1];
        /* 800748cc */ sw(r[A2]+0x8u,r[V1]);
        /* 800748d0 */ r[V0]=r[T5]+r[V0];
        /* 800748d4 */ sw(r[A2]+0x4u,r[V0]);
    L800748d8:
        n+=2;
        /* 800748d8 */ r[V0]=0u; return;
    L800748e0:
        n+=2;
        /* 800748e0 */ {const bool t=r[A1]!=0u;r[V0]=0xffffffffu; if(t) goto L80074924;}
        n+=2;
        /* 800748e8 */ if(r[A3]==0u) goto L800748f4;
        n+=1;
        /* 800748f0 */ sw(r[A3]+0x0u,0u);
    L800748f4:
        n+=2;
        /* 800748f4 */ if(r[A2]==0u) goto L8007491c;
        n+=8;
        /* 800748fc */ r[T6]=lw(r[T1]);
        /* 80074900 */ r[T7]=lw(r[T1]+0x4u);
        /* 80074904 */ r[T8]=lw(r[T1]+0x8u);
        /* 80074908 */ r[T9]=lw(r[T1]+0xcu);
        /* 8007490c */ sw(r[A2]+0x0u,r[T6]);
        /* 80074910 */ sw(r[A2]+0x4u,r[T7]);
        /* 80074914 */ sw(r[A2]+0x8u,r[T8]);
        /* 80074918 */ sw(r[A2]+0xcu,r[T9]);
    L8007491c:
        n+=2;
        /* 8007491c */ r[V0]=0x1u; return;
    L80074924:
        n+=2;
        /* 80074924 */  return;
    }
    // 800b4ccc-800b4cec
    void set_trans() {
        n+=8;
        /* 800b4ccc */ r[T0]=lw(r[A0]+0x14u);
        /* 800b4cd0 */ r[T1]=lw(r[A0]+0x18u);
        /* 800b4cd4 */ r[T2]=lw(r[A0]+0x1cu);
        /* 800b4cd8 */ ctc2(5,r[T0]);
        /* 800b4cdc */ ctc2(6,r[T1]);
        /* 800b4ce0 */ ctc2(7,r[T2]);
        /* 800b4ce4 */  return;
    }
    // 800b4c9c-800b4ccc
    void set_rot() {
        n+=12;
        /* 800b4c9c */ r[T0]=lw(r[A0]);
        /* 800b4ca0 */ r[T1]=lw(r[A0]+0x4u);
        /* 800b4ca4 */ r[T2]=lw(r[A0]+0x8u);
        /* 800b4ca8 */ r[T3]=lw(r[A0]+0xcu);
        /* 800b4cac */ r[T4]=lw(r[A0]+0x10u);
        /* 800b4cb0 */ ctc2(0,r[T0]);
        /* 800b4cb4 */ ctc2(1,r[T1]);
        /* 800b4cb8 */ ctc2(2,r[T2]);
        /* 800b4cbc */ ctc2(3,r[T3]);
        /* 800b4cc0 */ ctc2(4,r[T4]);
        /* 800b4cc4 */  return;
    }
    // 80010dc0-80010e20
    void set_rot_short() {
        n+=24;
        /* 80010dc0 */ r[V1]=0xffff0000u;
        /* 80010dc4 */ r[T0]=lw(r[A0]);
        /* 80010dc8 */ r[T1]=lw(r[A0]+0x4u);
        /* 80010dcc */ r[T2]=lw(r[A0]+0x8u);
        /* 80010dd0 */ r[T3]=lw(r[A0]+0xcu);
        /* 80010dd4 */ r[V0]=lw(r[A0]+0x10u);
        /* 80010dd8 */ r[T4]=r[T0]&r[V1];
        /* 80010ddc */ r[T0]=r[T0]&0xffffu;
        /* 80010de0 */ r[T5]=r[T2]&r[V1];
        /* 80010de4 */ r[T6]=r[T2]&0xffffu;
        /* 80010de8 */ r[A0]=r[T3]&r[V1];
        /* 80010dec */ r[A0]=r[A0]|r[T6];
        /* 80010df0 */ r[T3]=r[T3]&0xffffu;
        /* 80010df4 */ r[T4]=r[T3]|r[T4];
        /* 80010df8 */ r[T6]=r[T1]&r[V1];
        /* 80010dfc */ r[T1]=r[T1]&0xffffu;
        /* 80010e00 */ r[T0]=r[T0]|r[T6];
        /* 80010e04 */ r[T1]=r[T5]|r[T1];
        /* 80010e08 */ ctc2(0,r[T0]);
        /* 80010e0c */ ctc2(1,r[T4]);
        /* 80010e10 */ ctc2(2,r[A0]);
        /* 80010e14 */ ctc2(3,r[T1]);
        /* 80010e18 */ ctc2(4,r[V0]); return;
    }
    // 800b4478-800b45ac
    void apply_tail() {
        n+=4;
        /* 800b4478 */ r[T1]=lw(r[A1]+0x4u);
        /* 800b447c */ r[T2]=lw(r[A1]+0x8u);
        /* 800b4480 */ if((s32)r[T0]>=0) goto L800b44a0;
        n+=6;
        /* 800b4488 */ r[T0]=0u-r[T0];
        /* 800b448c */ r[T3]=sra(r[T0],15);
        /* 800b4490 */ r[T3]=0u-r[T3];
        /* 800b4494 */ r[T0]=r[T0]&0x7fffu;
        /* 800b4498 */ {const bool t=0u==0u;r[T0]=0u-r[T0]; if(t) goto L800b44a8;}
    L800b44a0:
        n+=2;
        /* 800b44a0 */ r[T3]=sra(r[T0],15);
        /* 800b44a4 */ r[T0]=r[T0]&0x7fffu;
    L800b44a8:
        n+=2;
        /* 800b44a8 */ if((s32)r[T1]>=0) goto L800b44c8;
        n+=6;
        /* 800b44b0 */ r[T1]=0u-r[T1];
        /* 800b44b4 */ r[T4]=sra(r[T1],15);
        /* 800b44b8 */ r[T4]=0u-r[T4];
        /* 800b44bc */ r[T1]=r[T1]&0x7fffu;
        /* 800b44c0 */ {const bool t=0u==0u;r[T1]=0u-r[T1]; if(t) goto L800b44d0;}
    L800b44c8:
        n+=2;
        /* 800b44c8 */ r[T4]=sra(r[T1],15);
        /* 800b44cc */ r[T1]=r[T1]&0x7fffu;
    L800b44d0:
        n+=2;
        /* 800b44d0 */ if((s32)r[T2]>=0) goto L800b44f0;
        n+=6;
        /* 800b44d8 */ r[T2]=0u-r[T2];
        /* 800b44dc */ r[T5]=sra(r[T2],15);
        /* 800b44e0 */ r[T5]=0u-r[T5];
        /* 800b44e4 */ r[T2]=r[T2]&0x7fffu;
        /* 800b44e8 */ {const bool t=0u==0u;r[T2]=0u-r[T2]; if(t) goto L800b44f8;}
    L800b44f0:
        n+=2;
        /* 800b44f0 */ r[T5]=sra(r[T2],15);
        /* 800b44f4 */ r[T2]=r[T2]&0x7fffu;
    L800b44f8:
        n+=15;
        /* 800b44f8 */ mtc2(9,r[T3]);
        /* 800b44fc */ mtc2(10,r[T4]);
        /* 800b4500 */ mtc2(11,r[T5]);
        /* 800b4508 */ cop2(0x41e012u);
        /* 800b450c */ r[T3]=mfc2(25);
        /* 800b4510 */ r[T4]=mfc2(26);
        /* 800b4514 */ r[T5]=mfc2(27);
        /* 800b4518 */ mtc2(9,r[T0]);
        /* 800b451c */ mtc2(10,r[T1]);
        /* 800b4520 */ mtc2(11,r[T2]);
        /* 800b4528 */ cop2(0x49e012u);
        /* 800b452c */ if((s32)r[T3]>=0) goto L800b4544;
        n+=4;
        /* 800b4534 */ r[T3]=0u-r[T3];
        /* 800b4538 */ r[T3]=r[T3]<<3;
        /* 800b453c */ {const bool t=0u==0u;r[T3]=0u-r[T3]; if(t) goto L800b4548;}
    L800b4544:
        n+=1;
        /* 800b4544 */ r[T3]=r[T3]<<3;
    L800b4548:
        n+=2;
        /* 800b4548 */ if((s32)r[T4]>=0) goto L800b4560;
        n+=4;
        /* 800b4550 */ r[T4]=0u-r[T4];
        /* 800b4554 */ r[T4]=r[T4]<<3;
        /* 800b4558 */ {const bool t=0u==0u;r[T4]=0u-r[T4]; if(t) goto L800b4564;}
    L800b4560:
        n+=1;
        /* 800b4560 */ r[T4]=r[T4]<<3;
    L800b4564:
        n+=2;
        /* 800b4564 */ if((s32)r[T5]>=0) goto L800b457c;
        n+=4;
        /* 800b456c */ r[T5]=0u-r[T5];
        /* 800b4570 */ r[T5]=r[T5]<<3;
        /* 800b4574 */ {const bool t=0u==0u;r[T5]=0u-r[T5]; if(t) goto L800b4580;}
    L800b457c:
        n+=1;
        /* 800b457c */ r[T5]=r[T5]<<3;
    L800b4580:
        n+=11;
        /* 800b4580 */ r[T0]=mfc2(25);
        /* 800b4584 */ r[T1]=mfc2(26);
        /* 800b4588 */ r[T2]=mfc2(27);
        /* 800b458c */ r[T0]=r[T0]+r[T3];
        /* 800b4590 */ r[T1]=r[T1]+r[T4];
        /* 800b4594 */ r[T2]=r[T2]+r[T5];
        /* 800b4598 */ sw(r[A2]+0x0u,r[T0]);
        /* 800b459c */ sw(r[A2]+0x4u,r[T1]);
        /* 800b45a0 */ sw(r[A2]+0x8u,r[T2]);
        /* 800b45a4 */ r[V0]=r[A2]; return;
    }
    // 80075840-80075bfc
    void box_list() {
        n+=32;
        /* 80075840 */ r[SP]=r[SP]-0xb8u;
        /* 80075844 */ sw(r[SP]+0x98u,r[S2]);
        /* 80075848 */ r[S2]=r[A1];
        /* 8007584c */ sw(r[SP]+0xacu,r[S7]);
        /* 80075850 */ r[S7]=r[A3];
        /* 80075854 */ sw(r[SP]+0xb4u,r[RA]);
        /* 80075858 */ sw(r[SP]+0xb0u,r[FP]);
        /* 8007585c */ sw(r[SP]+0xa8u,r[S6]);
        /* 80075860 */ sw(r[SP]+0xa4u,r[S5]);
        /* 80075864 */ sw(r[SP]+0xa0u,r[S4]);
        /* 80075868 */ sw(r[SP]+0x9cu,r[S3]);
        /* 8007586c */ sw(r[SP]+0x94u,r[S1]);
        /* 80075870 */ sw(r[SP]+0x90u,r[S0]);
        /* 80075874 */ sw(r[SP]+0xb8u,r[A0]);
        /* 80075878 */ sw(r[SP]+0xc0u,r[A2]);
        /* 8007587c */ r[V0]=lw(r[S2]+0x4u);
        /* 80075880 */ r[S4]=lw(r[SP]+0xc8u);
        /* 80075884 */ r[S6]=0x7fff0000u;
        /* 80075888 */ sw(r[SP]+0x10u,r[V0]);
        /* 8007588c */ r[V0]=lw(r[S2]+0x8u);
        /* 80075890 */ r[A0]=0x800c0000u;
        /* 80075894 */ sw(r[SP]+0x14u,r[V0]);
        /* 80075898 */ r[V0]=lw(r[S2]+0xcu);
        /* 8007589c */ r[A0]=r[A0]-0x14d8u;
        /* 800758a0 */ r[RA]=0x800758a8u;sw(r[SP]+0x18u,r[V0]); set_trans();
        /* 800758a8 */ r[V0]=lw(r[S2]+0x44u);
        /* 800758ac */ r[S6]=r[S6]|0xffffu;
        /* 800758b0 */ r[FP]=lbu(r[V0]+0x4u);
        /* 800758b8 */ {const bool t=r[FP]==0u;r[S1]=0u; if(t) goto L80075bb8;}
        n+=2;
        /* 800758c0 */ r[S3]=r[SP]+0x20u;
        /* 800758c4 */ r[S5]=r[SP]+0x40u;
    L800758c8:
        n+=82;
        /* 800758c8 */ r[V0]=lw(r[S2]+0x44u);
        /* 800758d0 */ r[V0]=lw(r[V0]+0x8u);
        /* 800758d4 */ r[T1]=r[S1]<<4;
        /* 800758d8 */ r[V0]=r[T1]+r[V0];
        /* 800758dc */ r[A3]=lhu(r[V0]);
        /* 800758e4 */ r[A3]=r[A3]-r[S4];
        /* 800758e8 */ sh(r[SP]+0x80u,r[A3]);
        /* 800758ec */ r[V0]=lw(r[S2]+0x44u);
        /* 800758f0 */ r[A0]=r[S2]+0x1cu;
        /* 800758f4 */ r[V0]=lw(r[V0]+0x8u);
        /* 800758f8 */ r[S0]=r[SP]+0x60u;
        /* 800758fc */ r[V0]=r[T1]+r[V0];
        /* 80075900 */ r[T0]=lhu(r[V0]+0x2u);
        /* 80075904 */ r[A1]=r[S0];
        /* 80075908 */ r[T0]=r[T0]-r[S4];
        /* 8007590c */ sh(r[SP]+0x82u,r[T0]);
        /* 80075910 */ r[V0]=lw(r[S2]+0x44u);
        /* 80075914 */ r[A3]=r[A3]<<16;
        /* 80075918 */ r[V0]=lw(r[V0]+0x8u);
        /* 8007591c */ r[A3]=sra(r[A3],16);
        /* 80075920 */ r[V0]=r[T1]+r[V0];
        /* 80075924 */ r[T2]=lhu(r[V0]+0x4u);
        /* 80075928 */ r[T0]=r[T0]<<16;
        /* 8007592c */ r[T2]=r[T2]-r[S4];
        /* 80075930 */ sh(r[SP]+0x84u,r[T2]);
        /* 80075934 */ r[V0]=lw(r[S2]+0x44u);
        /* 80075938 */ r[T0]=sra(r[T0],16);
        /* 8007593c */ r[V0]=lw(r[V0]+0x8u);
        /* 80075940 */ r[T2]=r[T2]<<16;
        /* 80075944 */ r[V0]=r[T1]+r[V0];
        /* 80075948 */ r[V1]=lhu(r[V0]+0x8u);
        /* 8007594c */ r[T2]=sra(r[T2],16);
        /* 80075950 */ r[V1]=r[V1]+r[S4];
        /* 80075954 */ sh(r[SP]+0x88u,r[V1]);
        /* 80075958 */ r[V0]=lw(r[S2]+0x44u);
        /* 8007595c */ r[V1]=r[V1]<<16;
        /* 80075960 */ r[V0]=lw(r[V0]+0x8u);
        /* 80075964 */ r[V1]=sra(r[V1],16);
        /* 80075968 */ r[V0]=r[T1]+r[V0];
        /* 8007596c */ r[A2]=lhu(r[V0]+0xau);
        /* 80075970 */ r[V1]=r[V1]-r[A3];
        /* 80075974 */ r[A2]=r[A2]+r[S4];
        /* 80075978 */ sh(r[SP]+0x8au,r[A2]);
        /* 8007597c */ r[V0]=lw(r[S2]+0x44u);
        /* 80075980 */ r[A2]=r[A2]<<16;
        /* 80075984 */ r[V0]=lw(r[V0]+0x8u);
        /* 80075988 */ r[A2]=sra(r[A2],16);
        /* 8007598c */ r[T1]=r[T1]+r[V0];
        /* 80075990 */ r[V0]=lhu(r[T1]+0xcu);
        /* 80075994 */ r[A2]=r[A2]-r[T0];
        /* 80075998 */ sw(r[SP]+0x50u,r[V1]);
        /* 8007599c */ sw(r[SP]+0x54u,r[A2]);
        /* 800759a0 */ r[V0]=r[V0]+r[S4];
        /* 800759a4 */ sh(r[SP]+0x8cu,r[V0]);
        /* 800759a8 */ r[V0]=r[V0]<<16;
        /* 800759ac */ r[V0]=sra(r[V0],16);
        /* 800759b0 */ r[V0]=r[V0]-r[T2];
        /* 800759b4 */ r[RA]=0x800759bcu;sw(r[SP]+0x58u,r[V0]); rot_xyz();
        /* 800759bc */ r[RA]=0x800759c4u;r[A0]=r[S0]; set_rot();
        /* 800759c4 */ r[A1]=0u;
        /* 800759c8 */ r[T3]=lw(r[SP]+0xb8u);
        /* 800759cc */ r[A0]=r[S3];
        /* 800759d0 */ r[T4]=lw(r[T3]);
        /* 800759d4 */ r[T5]=lw(r[T3]+0x4u);
        /* 800759d8 */ r[T6]=lw(r[T3]+0x8u);
        /* 800759dc */ r[T7]=lw(r[T3]+0xcu);
        /* 800759e0 */ sw(r[SP]+0x20u,r[T4]);
        /* 800759e4 */ sw(r[SP]+0x24u,r[T5]);
        /* 800759e8 */ sw(r[SP]+0x28u,r[T6]);
        /* 800759ec */ sw(r[SP]+0x2cu,r[T7]);
        /* 800759f0 */ r[T4]=lw(r[T3]+0x10u);
        /* 800759f4 */ r[T5]=lw(r[T3]+0x14u);
        /* 800759f8 */ r[T6]=lw(r[T3]+0x18u);
        /* 800759fc */ r[T7]=lw(r[T3]+0x1cu);
        /* 80075a00 */ sw(r[SP]+0x30u,r[T4]);
        /* 80075a04 */ sw(r[SP]+0x34u,r[T5]);
        /* 80075a08 */ sw(r[SP]+0x38u,r[T6]);
        /* 80075a0c */ sw(r[SP]+0x3cu,r[T7]);
    L80075a10:
        n+=18;
        /* 80075a10 */ r[V0]=lw(r[A0]);
        /* 80075a14 */ r[V1]=lw(r[SP]+0x10u);
        /* 80075a1c */ r[V0]=r[V0]-r[V1];
        /* 80075a20 */ sw(r[A0]+0x0u,r[V0]);
        /* 80075a24 */ r[V0]=lw(r[A0]+0x4u);
        /* 80075a28 */ r[V1]=lw(r[SP]+0x14u);
        /* 80075a30 */ r[V0]=r[V0]-r[V1];
        /* 80075a34 */ sw(r[A0]+0x4u,r[V0]);
        /* 80075a38 */ r[V0]=lw(r[A0]+0x8u);
        /* 80075a3c */ r[V1]=lw(r[SP]+0x18u);
        /* 80075a40 */ r[A1]=r[A1]+0x1u;
        /* 80075a44 */ r[V0]=r[V0]-r[V1];
        /* 80075a48 */ sw(r[A0]+0x8u,r[V0]);
        /* 80075a4c */ r[V0]=slti(r[A1],2);
        /* 80075a50 */ {const bool t=r[V0]!=0u;r[A0]=r[A0]+0x10u; if(t) goto L80075a10;}
        n+=10;
        /* 80075a58 */ r[A0]=0u;
        /* 80075a5c */ r[A1]=r[S3];
        /* 80075a60 */ r[RA]=0x80075a68u;r[A2]=r[S3]; apply_rot();
        /* 80075a68 */ r[A0]=0u;
        /* 80075a6c */ r[A1]=r[SP]+0x30u;
        /* 80075a70 */ r[RA]=0x80075a78u;r[A2]=r[A1]; apply_rot();
        /* 80075a78 */ r[A1]=0u;
        /* 80075a7c */ r[A0]=r[S3];
    L80075a80:
        n+=18;
        /* 80075a80 */ r[V1]=lh(r[SP]+0x80u);
        /* 80075a84 */ r[V0]=lw(r[A0]);
        /* 80075a8c */ r[V0]=r[V0]-r[V1];
        /* 80075a90 */ sw(r[A0]+0x0u,r[V0]);
        /* 80075a94 */ r[V1]=lh(r[SP]+0x82u);
        /* 80075a98 */ r[V0]=lw(r[A0]+0x4u);
        /* 80075aa0 */ r[V0]=r[V0]-r[V1];
        /* 80075aa4 */ sw(r[A0]+0x4u,r[V0]);
        /* 80075aa8 */ r[V1]=lh(r[SP]+0x84u);
        /* 80075aac */ r[V0]=lw(r[A0]+0x8u);
        /* 80075ab0 */ r[A1]=r[A1]+0x1u;
        /* 80075ab4 */ r[V0]=r[V0]-r[V1];
        /* 80075ab8 */ sw(r[A0]+0x8u,r[V0]);
        /* 80075abc */ r[V0]=slti(r[A1],2);
        /* 80075ac0 */ {const bool t=r[V0]!=0u;r[A0]=r[A0]+0x10u; if(t) goto L80075a80;}
        n+=8;
        /* 80075ac8 */ r[A0]=r[SP]+0x20u;
        /* 80075acc */ r[A1]=r[SP]+0x50u;
        /* 80075ad0 */ r[A2]=r[S5];
        /* 80075ad4 */ r[RA]=0x80075adcu;r[A3]=r[S7]; clip();
        /* 80075adc */ r[V1]=r[V0];
        /* 80075ae0 */ {const bool t=(s32)r[V1]<0;r[V0]=slt(r[V1],r[S6]); if(t) goto L80075ba8;}
        n+=2;
        /* 80075ae8 */ if(r[V0]==0u) goto L80075ba8;
        n+=43;
        /* 80075af0 */ r[S6]=r[V1];
        /* 80075af4 */ r[RA]=0x80075afcu;r[A0]=r[SP]+0x60u; set_rot_short();
        /* 80075afc */ r[A0]=0u;
        /* 80075b00 */ r[A1]=r[S5];
        /* 80075b04 */ r[A2]=r[S5];
        /* 80075b08 */ r[V1]=lh(r[SP]+0x80u);
        /* 80075b0c */ r[V0]=lw(r[SP]+0x40u);
        /* 80075b10 */ r[A3]=lh(r[SP]+0x82u);
        /* 80075b14 */ r[T0]=lh(r[SP]+0x84u);
        /* 80075b18 */ r[V0]=r[V0]+r[V1];
        /* 80075b1c */ sw(r[SP]+0x40u,r[V0]);
        /* 80075b20 */ r[V0]=lw(r[SP]+0x44u);
        /* 80075b24 */ r[V1]=lw(r[SP]+0x48u);
        /* 80075b28 */ r[V0]=r[V0]+r[A3];
        /* 80075b2c */ r[V1]=r[V1]+r[T0];
        /* 80075b30 */ sw(r[SP]+0x44u,r[V0]);
        /* 80075b34 */ r[RA]=0x80075b3cu;sw(r[SP]+0x48u,r[V1]); apply_rot();
        /* 80075b3c */ r[V0]=lw(r[SP]+0x40u);
        /* 80075b40 */ r[V1]=lw(r[SP]+0x10u);
        /* 80075b44 */ r[A0]=lw(r[SP]+0x14u);
        /* 80075b48 */ r[A1]=lw(r[SP]+0x18u);
        /* 80075b4c */ r[T3]=lw(r[SP]+0xc0u);
        /* 80075b50 */ sw(r[SP]+0x4cu,r[S1]);
        /* 80075b54 */ r[V0]=r[V0]+r[V1];
        /* 80075b58 */ sw(r[SP]+0x40u,r[V0]);
        /* 80075b5c */ r[V0]=lw(r[SP]+0x44u);
        /* 80075b60 */ r[V1]=lw(r[SP]+0x48u);
        /* 80075b64 */ r[V0]=r[V0]+r[A0];
        /* 80075b68 */ r[V1]=r[V1]+r[A1];
        /* 80075b6c */ sw(r[SP]+0x44u,r[V0]);
        /* 80075b70 */ sw(r[SP]+0x48u,r[V1]);
        /* 80075b74 */ r[T4]=lw(r[SP]+0x40u);
        /* 80075b78 */ r[T5]=lw(r[SP]+0x44u);
        /* 80075b7c */ r[T6]=lw(r[SP]+0x48u);
        /* 80075b80 */ r[T7]=lw(r[SP]+0x4cu);
        /* 80075b84 */ sw(r[T3]+0x0u,r[T4]);
        /* 80075b88 */ sw(r[T3]+0x4u,r[T5]);
        /* 80075b8c */ sw(r[T3]+0x8u,r[T6]);
        /* 80075b90 */ sw(r[T3]+0xcu,r[T7]);
        /* 80075b94 */ {const bool t=r[S7]==0u;r[A0]=0u; if(t) goto L80075ba8;}
        n+=3;
        /* 80075b9c */ r[A1]=r[S7];
        /* 80075ba0 */ r[RA]=0x80075ba8u;r[A2]=r[S7]; apply_rot();
    L80075ba8:
        n+=4;
        /* 80075ba8 */ r[S1]=r[S1]+0x1u;
        /* 80075bac */ r[V0]=slt(r[S1],r[FP]);
        /* 80075bb0 */ if(r[V0]!=0u) goto L800758c8;
    L80075bb8:
        n+=4;
        /* 80075bb8 */ r[V1]=0x7fff0000u;
        /* 80075bbc */ r[V1]=r[V1]|0xffffu;
        /* 80075bc0 */ {const bool t=r[S6]!=r[V1];r[V0]=r[S6]; if(t) goto L80075bcc;}
        n+=1;
        /* 80075bc8 */ r[V0]=0xffffffffu;
    L80075bcc:
        n+=12;
        /* 80075bcc */ r[RA]=lw(r[SP]+0xb4u);
        /* 80075bd0 */ r[FP]=lw(r[SP]+0xb0u);
        /* 80075bd4 */ r[S7]=lw(r[SP]+0xacu);
        /* 80075bd8 */ r[S6]=lw(r[SP]+0xa8u);
        /* 80075bdc */ r[S5]=lw(r[SP]+0xa4u);
        /* 80075be0 */ r[S4]=lw(r[SP]+0xa0u);
        /* 80075be4 */ r[S3]=lw(r[SP]+0x9cu);
        /* 80075be8 */ r[S2]=lw(r[SP]+0x98u);
        /* 80075bec */ r[S1]=lw(r[SP]+0x94u);
        /* 80075bf0 */ r[S0]=lw(r[SP]+0x90u);
        /* 80075bf4 */ r[SP]=r[SP]+0xb8u; return;
    }
    // 80075bfc-80075f0c
    void box_plain() {
        n+=89;
        /* 80075bfc */ r[SP]=r[SP]-0xa8u;
        /* 80075c00 */ sw(r[SP]+0x90u,r[S0]);
        /* 80075c04 */ r[S0]=r[A1];
        /* 80075c08 */ sw(r[SP]+0xa0u,r[RA]);
        /* 80075c0c */ sw(r[SP]+0x9cu,r[S3]);
        /* 80075c10 */ sw(r[SP]+0x98u,r[S2]);
        /* 80075c14 */ sw(r[SP]+0x94u,r[S1]);
        /* 80075c18 */ r[V0]=lw(r[S0]+0x4u);
        /* 80075c1c */ r[V1]=lw(r[SP]+0xb8u);
        /* 80075c20 */ sw(r[SP]+0x10u,r[V0]);
        /* 80075c24 */ r[V0]=lw(r[S0]+0x8u);
        /* 80075c2c */ sw(r[SP]+0x14u,r[V0]);
        /* 80075c30 */ r[V0]=lw(r[S0]+0xcu);
        /* 80075c38 */ sw(r[SP]+0x18u,r[V0]);
        /* 80075c3c */ r[V0]=lw(r[S0]+0x40u);
        /* 80075c44 */ r[V0]=lhu(r[V0]+0x4u);
        /* 80075c4c */ r[V0]=r[V0]-r[V1];
        /* 80075c50 */ sh(r[SP]+0x80u,r[V0]);
        /* 80075c54 */ r[V0]=lw(r[S0]+0x40u);
        /* 80075c5c */ r[V0]=lhu(r[V0]+0x6u);
        /* 80075c64 */ r[V0]=r[V0]-r[V1];
        /* 80075c68 */ sh(r[SP]+0x82u,r[V0]);
        /* 80075c6c */ r[V0]=lw(r[S0]+0x40u);
        /* 80075c74 */ r[V0]=lhu(r[V0]+0x8u);
        /* 80075c7c */ r[V0]=r[V0]-r[V1];
        /* 80075c80 */ sh(r[SP]+0x84u,r[V0]);
        /* 80075c84 */ r[V0]=lw(r[S0]+0x40u);
        /* 80075c8c */ r[V0]=lhu(r[V0]+0xcu);
        /* 80075c90 */ r[S1]=r[A0];
        /* 80075c94 */ r[V0]=r[V0]+r[V1];
        /* 80075c98 */ sh(r[SP]+0x88u,r[V0]);
        /* 80075c9c */ r[V0]=lw(r[S0]+0x40u);
        /* 80075ca0 */ r[S3]=r[A2];
        /* 80075ca4 */ r[V0]=lhu(r[V0]+0xeu);
        /* 80075ca8 */ r[S2]=r[A3];
        /* 80075cac */ r[V0]=r[V0]+r[V1];
        /* 80075cb0 */ sh(r[SP]+0x8au,r[V0]);
        /* 80075cb4 */ r[V0]=lw(r[S0]+0x40u);
        /* 80075cb8 */ r[A0]=0x800c0000u;
        /* 80075cbc */ r[V0]=lhu(r[V0]+0x10u);
        /* 80075cc0 */ r[A0]=r[A0]-0x14d8u;
        /* 80075cc4 */ r[V0]=r[V0]+r[V1];
        /* 80075cc8 */ r[RA]=0x80075cd0u;sh(r[SP]+0x8cu,r[V0]); set_trans();
        /* 80075cd0 */ r[A0]=r[S0]+0x1cu;
        /* 80075cd4 */ r[S0]=r[SP]+0x60u;
        /* 80075cd8 */ r[A1]=r[S0];
        /* 80075cdc */ r[V0]=lh(r[SP]+0x88u);
        /* 80075ce0 */ r[V1]=lh(r[SP]+0x80u);
        /* 80075ce4 */ r[A2]=lh(r[SP]+0x82u);
        /* 80075ce8 */ r[A3]=lh(r[SP]+0x84u);
        /* 80075cec */ r[V0]=r[V0]-r[V1];
        /* 80075cf0 */ sw(r[SP]+0x50u,r[V0]);
        /* 80075cf4 */ r[V0]=lh(r[SP]+0x8au);
        /* 80075cf8 */ r[V1]=lh(r[SP]+0x8cu);
        /* 80075cfc */ r[V0]=r[V0]-r[A2];
        /* 80075d00 */ r[V1]=r[V1]-r[A3];
        /* 80075d04 */ sw(r[SP]+0x54u,r[V0]);
        /* 80075d08 */ r[RA]=0x80075d10u;sw(r[SP]+0x58u,r[V1]); rot_xyz();
        /* 80075d10 */ r[RA]=0x80075d18u;r[A0]=r[S0]; set_rot();
        /* 80075d18 */ r[A1]=0u;
        /* 80075d1c */ r[A0]=r[SP]+0x20u;
        /* 80075d20 */ r[T1]=lw(r[S1]);
        /* 80075d24 */ r[T2]=lw(r[S1]+0x4u);
        /* 80075d28 */ r[T3]=lw(r[S1]+0x8u);
        /* 80075d2c */ r[T4]=lw(r[S1]+0xcu);
        /* 80075d30 */ sw(r[SP]+0x20u,r[T1]);
        /* 80075d34 */ sw(r[SP]+0x24u,r[T2]);
        /* 80075d38 */ sw(r[SP]+0x28u,r[T3]);
        /* 80075d3c */ sw(r[SP]+0x2cu,r[T4]);
        /* 80075d40 */ r[T1]=lw(r[S1]+0x10u);
        /* 80075d44 */ r[T2]=lw(r[S1]+0x14u);
        /* 80075d48 */ r[T3]=lw(r[S1]+0x18u);
        /* 80075d4c */ r[T4]=lw(r[S1]+0x1cu);
        /* 80075d50 */ sw(r[SP]+0x30u,r[T1]);
        /* 80075d54 */ sw(r[SP]+0x34u,r[T2]);
        /* 80075d58 */ sw(r[SP]+0x38u,r[T3]);
        /* 80075d5c */ sw(r[SP]+0x3cu,r[T4]);
    L80075d60:
        n+=18;
        /* 80075d60 */ r[V0]=lw(r[A0]);
        /* 80075d64 */ r[V1]=lw(r[SP]+0x10u);
        /* 80075d6c */ r[V0]=r[V0]-r[V1];
        /* 80075d70 */ sw(r[A0]+0x0u,r[V0]);
        /* 80075d74 */ r[V0]=lw(r[A0]+0x4u);
        /* 80075d78 */ r[V1]=lw(r[SP]+0x14u);
        /* 80075d80 */ r[V0]=r[V0]-r[V1];
        /* 80075d84 */ sw(r[A0]+0x4u,r[V0]);
        /* 80075d88 */ r[V0]=lw(r[A0]+0x8u);
        /* 80075d8c */ r[V1]=lw(r[SP]+0x18u);
        /* 80075d90 */ r[A1]=r[A1]+0x1u;
        /* 80075d94 */ r[V0]=r[V0]-r[V1];
        /* 80075d98 */ sw(r[A0]+0x8u,r[V0]);
        /* 80075d9c */ r[V0]=slti(r[A1],2);
        /* 80075da0 */ {const bool t=r[V0]!=0u;r[A0]=r[A0]+0x10u; if(t) goto L80075d60;}
        n+=10;
        /* 80075da8 */ r[A0]=0u;
        /* 80075dac */ r[S0]=r[SP]+0x20u;
        /* 80075db0 */ r[A1]=r[S0];
        /* 80075db4 */ r[RA]=0x80075dbcu;r[A2]=r[S0]; apply_rot();
        /* 80075dbc */ r[A0]=0u;
        /* 80075dc0 */ r[A1]=r[SP]+0x30u;
        /* 80075dc4 */ r[RA]=0x80075dccu;r[A2]=r[A1]; apply_rot();
        /* 80075dcc */ r[A1]=0u;
    L80075dd0:
        n+=18;
        /* 80075dd0 */ r[V1]=lh(r[SP]+0x80u);
        /* 80075dd4 */ r[V0]=lw(r[S0]);
        /* 80075ddc */ r[V0]=r[V0]-r[V1];
        /* 80075de0 */ sw(r[S0]+0x0u,r[V0]);
        /* 80075de4 */ r[V1]=lh(r[SP]+0x82u);
        /* 80075de8 */ r[V0]=lw(r[S0]+0x4u);
        /* 80075df0 */ r[V0]=r[V0]-r[V1];
        /* 80075df4 */ sw(r[S0]+0x4u,r[V0]);
        /* 80075df8 */ r[V1]=lh(r[SP]+0x84u);
        /* 80075dfc */ r[V0]=lw(r[S0]+0x8u);
        /* 80075e00 */ r[A1]=r[A1]+0x1u;
        /* 80075e04 */ r[V0]=r[V0]-r[V1];
        /* 80075e08 */ sw(r[S0]+0x8u,r[V0]);
        /* 80075e0c */ r[V0]=slti(r[A1],2);
        /* 80075e10 */ {const bool t=r[V0]!=0u;r[S0]=r[S0]+0x10u; if(t) goto L80075dd0;}
        n+=9;
        /* 80075e18 */ r[A0]=r[SP]+0x20u;
        /* 80075e1c */ r[A1]=r[SP]+0x50u;
        /* 80075e20 */ r[S0]=r[SP]+0x40u;
        /* 80075e24 */ r[A2]=r[S0];
        /* 80075e28 */ r[RA]=0x80075e30u;r[A3]=r[S2]; clip();
        /* 80075e30 */ r[S1]=r[V0];
        /* 80075e34 */ {const bool t=(s32)r[S1]<0;r[V0]=r[S1]; if(t) goto L80075ef0;}
        n+=41;
        /* 80075e3c */ r[RA]=0x80075e44u;r[A0]=r[SP]+0x60u; set_rot_short();
        /* 80075e44 */ r[A0]=0u;
        /* 80075e48 */ r[A1]=r[S0];
        /* 80075e4c */ r[A2]=r[A1];
        /* 80075e50 */ r[V1]=lh(r[SP]+0x80u);
        /* 80075e54 */ r[V0]=lw(r[SP]+0x40u);
        /* 80075e58 */ r[A3]=lh(r[SP]+0x82u);
        /* 80075e5c */ r[T0]=lh(r[SP]+0x84u);
        /* 80075e60 */ r[V0]=r[V0]+r[V1];
        /* 80075e64 */ sw(r[SP]+0x40u,r[V0]);
        /* 80075e68 */ r[V0]=lw(r[SP]+0x44u);
        /* 80075e6c */ r[V1]=lw(r[SP]+0x48u);
        /* 80075e70 */ r[V0]=r[V0]+r[A3];
        /* 80075e74 */ r[V1]=r[V1]+r[T0];
        /* 80075e78 */ sw(r[SP]+0x44u,r[V0]);
        /* 80075e7c */ r[RA]=0x80075e84u;sw(r[SP]+0x48u,r[V1]); apply_rot();
        /* 80075e84 */ r[V0]=lw(r[SP]+0x40u);
        /* 80075e88 */ r[V1]=lw(r[SP]+0x10u);
        /* 80075e8c */ r[A0]=lw(r[SP]+0x14u);
        /* 80075e90 */ r[A1]=lw(r[SP]+0x18u);
        /* 80075e94 */ sw(r[SP]+0x4cu,0u);
        /* 80075e98 */ r[V0]=r[V0]+r[V1];
        /* 80075e9c */ sw(r[SP]+0x40u,r[V0]);
        /* 80075ea0 */ r[V0]=lw(r[SP]+0x44u);
        /* 80075ea4 */ r[V1]=lw(r[SP]+0x48u);
        /* 80075ea8 */ r[V0]=r[V0]+r[A0];
        /* 80075eac */ r[V1]=r[V1]+r[A1];
        /* 80075eb0 */ sw(r[SP]+0x44u,r[V0]);
        /* 80075eb4 */ sw(r[SP]+0x48u,r[V1]);
        /* 80075eb8 */ r[T1]=lw(r[SP]+0x40u);
        /* 80075ebc */ r[T2]=lw(r[SP]+0x44u);
        /* 80075ec0 */ r[T3]=lw(r[SP]+0x48u);
        /* 80075ec4 */ r[T4]=lw(r[SP]+0x4cu);
        /* 80075ec8 */ sw(r[S3]+0x0u,r[T1]);
        /* 80075ecc */ sw(r[S3]+0x4u,r[T2]);
        /* 80075ed0 */ sw(r[S3]+0x8u,r[T3]);
        /* 80075ed4 */ sw(r[S3]+0xcu,r[T4]);
        /* 80075ed8 */ {const bool t=r[S2]==0u;r[A0]=0u; if(t) goto L80075eec;}
        n+=3;
        /* 80075ee0 */ r[A1]=r[S2];
        /* 80075ee4 */ r[RA]=0x80075eecu;r[A2]=r[A1]; apply_rot();
    L80075eec:
        n+=1;
        /* 80075eec */ r[V0]=r[S1];
    L80075ef0:
        n+=7;
        /* 80075ef0 */ r[RA]=lw(r[SP]+0xa0u);
        /* 80075ef4 */ r[S3]=lw(r[SP]+0x9cu);
        /* 80075ef8 */ r[S2]=lw(r[SP]+0x98u);
        /* 80075efc */ r[S1]=lw(r[SP]+0x94u);
        /* 80075f00 */ r[S0]=lw(r[SP]+0x90u);
        /* 80075f04 */ r[SP]=r[SP]+0xa8u; return;
    }
    // 8002afe4-8002b1b4
    void rot_xyz() {
        n+=31;
        /* 8002afe4 */ r[SP]=r[SP]-0x30u;
        /* 8002afe8 */ sw(r[SP]+0x10u,r[S0]);
        /* 8002afec */ r[S0]=r[A0];
        /* 8002aff0 */ sw(r[SP]+0x28u,r[RA]);
        /* 8002aff4 */ sw(r[SP]+0x24u,r[S5]);
        /* 8002aff8 */ sw(r[SP]+0x20u,r[S4]);
        /* 8002affc */ sw(r[SP]+0x1cu,r[S3]);
        /* 8002b000 */ sw(r[SP]+0x18u,r[S2]);
        /* 8002b004 */ sw(r[SP]+0x14u,r[S1]);
        /* 8002b008 */ r[A0]=lh(r[S0]);
        /* 8002b00c */ r[RA]=0x8002b014u;r[S2]=r[A1]; n+=16,sin_();
        /* 8002b014 */ r[A0]=lh(r[S0]+0x2u);
        /* 8002b018 */ r[RA]=0x8002b020u;r[S5]=r[V0]; n+=16,sin_();
        /* 8002b020 */ r[A0]=lh(r[S0]+0x4u);
        /* 8002b024 */ r[RA]=0x8002b02cu;r[S3]=r[V0]; n+=16,sin_();
        /* 8002b02c */ r[A0]=lh(r[S0]);
        /* 8002b030 */ r[RA]=0x8002b038u;r[S1]=r[V0]; n+=12,cos_();
        /* 8002b038 */ r[A0]=lh(r[S0]+0x2u);
        /* 8002b03c */ r[RA]=0x8002b044u;r[S4]=r[V0]; n+=12,cos_();
        /* 8002b044 */ r[A0]=lh(r[S0]+0x4u);
        /* 8002b048 */ r[RA]=0x8002b050u;r[S0]=r[V0]; n+=12,cos_();
        /* 8002b050 */ mult(r[S1],r[S5]);
        /* 8002b054 */ r[V1]=c->lo;
        /* 8002b058 */ {const bool t=(s32)r[V1]>=0;r[A2]=r[V0]; if(t) goto L8002b064;}
        n+=1;
        /* 8002b060 */ r[V1]=r[V1]+0xfffu;
    L8002b064:
        n+=4;
        /* 8002b064 */ mult(r[S1],r[S4]);
        /* 8002b068 */ r[V0]=c->lo;
        /* 8002b06c */ {const bool t=(s32)r[V0]>=0;r[T1]=sra(r[V1],12); if(t) goto L8002b078;}
        n+=1;
        /* 8002b074 */ r[V0]=r[V0]+0xfffu;
    L8002b078:
        n+=4;
        /* 8002b078 */ mult(r[A2],r[S5]);
        /* 8002b07c */ r[V1]=c->lo;
        /* 8002b080 */ {const bool t=(s32)r[V1]>=0;r[A3]=sra(r[V0],12); if(t) goto L8002b08c;}
        n+=1;
        /* 8002b088 */ r[V1]=r[V1]+0xfffu;
    L8002b08c:
        n+=4;
        /* 8002b08c */ mult(r[A2],r[S4]);
        /* 8002b090 */ r[V0]=c->lo;
        /* 8002b094 */ {const bool t=(s32)r[V0]>=0;r[A1]=sra(r[V1],12); if(t) goto L8002b0a0;}
        n+=1;
        /* 8002b09c */ r[V0]=r[V0]+0xfffu;
    L8002b0a0:
        n+=4;
        /* 8002b0a0 */ mult(r[T1],r[S3]);
        /* 8002b0a4 */ r[V1]=c->lo;
        /* 8002b0a8 */ {const bool t=(s32)r[V1]>=0;r[T0]=sra(r[V0],12); if(t) goto L8002b0b4;}
        n+=1;
        /* 8002b0b0 */ r[V1]=r[V1]+0xfffu;
    L8002b0b4:
        n+=6;
        /* 8002b0b4 */ mult(r[S1],r[S0]);
        /* 8002b0b8 */ r[V0]=sra(r[V1],12);
        /* 8002b0bc */ r[V0]=r[T0]+r[V0];
        /* 8002b0c0 */ r[A0]=c->lo;
        /* 8002b0c4 */ {const bool t=(s32)r[A0]>=0;sh(r[S2]+0x0u,r[V0]); if(t) goto L8002b0d0;}
        n+=1;
        /* 8002b0cc */ r[A0]=r[A0]+0xfffu;
    L8002b0d0:
        n+=6;
        /* 8002b0d0 */ mult(r[A3],r[S3]);
        /* 8002b0d4 */ r[V0]=sra(r[A0],12);
        /* 8002b0d8 */ sh(r[S2]+0x2u,r[V0]);
        /* 8002b0dc */ r[V1]=c->lo;
        /* 8002b0e0 */ {const bool t=(s32)r[V1]>=0;r[A0]=0u-r[A1]; if(t) goto L8002b0ec;}
        n+=1;
        /* 8002b0e8 */ r[V1]=r[V1]+0xfffu;
    L8002b0ec:
        n+=7;
        /* 8002b0ec */ mult(r[A1],r[S3]);
        /* 8002b0f0 */ r[V0]=sra(r[V1],12);
        /* 8002b0f4 */ r[V0]=r[A0]+r[V0];
        /* 8002b0f8 */ sh(r[S2]+0x4u,r[V0]);
        /* 8002b0fc */ r[A1]=c->lo;
        /* 8002b100 */ {const bool t=(s32)r[A1]>=0;r[V1]=0u-r[A3]; if(t) goto L8002b10c;}
        n+=1;
        /* 8002b108 */ r[A1]=r[A1]+0xfffu;
    L8002b10c:
        n+=6;
        /* 8002b10c */ mult(r[A2],r[S0]);
        /* 8002b110 */ r[V0]=sra(r[A1],12);
        /* 8002b114 */ r[V0]=r[V1]+r[V0];
        /* 8002b118 */ r[A0]=c->lo;
        /* 8002b11c */ {const bool t=(s32)r[A0]>=0;sh(r[S2]+0x6u,r[V0]); if(t) goto L8002b128;}
        n+=1;
        /* 8002b124 */ r[A0]=r[A0]+0xfffu;
    L8002b128:
        n+=5;
        /* 8002b128 */ mult(r[T0],r[S3]);
        /* 8002b12c */ r[V0]=sra(r[A0],12);
        /* 8002b130 */ r[V1]=c->lo;
        /* 8002b134 */ {const bool t=(s32)r[V1]>=0;sh(r[S2]+0x8u,r[V0]); if(t) goto L8002b140;}
        n+=1;
        /* 8002b13c */ r[V1]=r[V1]+0xfffu;
    L8002b140:
        n+=6;
        /* 8002b140 */ mult(r[S0],r[S5]);
        /* 8002b144 */ r[V0]=sra(r[V1],12);
        /* 8002b148 */ r[V0]=r[T1]+r[V0];
        /* 8002b14c */ r[A0]=c->lo;
        /* 8002b150 */ {const bool t=(s32)r[A0]>=0;sh(r[S2]+0xau,r[V0]); if(t) goto L8002b15c;}
        n+=1;
        /* 8002b158 */ r[A0]=r[A0]+0xfffu;
    L8002b15c:
        n+=7;
        /* 8002b15c */ mult(r[S0],r[S4]);
        /* 8002b160 */ r[V0]=sra(r[A0],12);
        /* 8002b164 */ sh(r[S2]+0xcu,r[V0]);
        /* 8002b168 */ r[V0]=0u-r[S3];
        /* 8002b16c */ r[V1]=c->lo;
        /* 8002b170 */ {const bool t=(s32)r[V1]>=0;sh(r[S2]+0xeu,r[V0]); if(t) goto L8002b17c;}
        n+=1;
        /* 8002b178 */ r[V1]=r[V1]+0xfffu;
    L8002b17c:
        n+=14;
        /* 8002b17c */ r[V0]=sra(r[V1],12);
        /* 8002b180 */ r[A0]=r[S2];
        /* 8002b184 */ r[A1]=r[A0];
        /* 8002b188 */ r[RA]=0x8002b190u;sh(r[S2]+0x10u,r[V0]); n+=176,mnorm();
        /* 8002b190 */ r[RA]=lw(r[SP]+0x28u);
        /* 8002b194 */ r[S5]=lw(r[SP]+0x24u);
        /* 8002b198 */ r[S4]=lw(r[SP]+0x20u);
        /* 8002b19c */ r[S3]=lw(r[SP]+0x1cu);
        /* 8002b1a0 */ r[S2]=lw(r[SP]+0x18u);
        /* 8002b1a4 */ r[S1]=lw(r[SP]+0x14u);
        /* 8002b1a8 */ r[S0]=lw(r[SP]+0x10u);
        /* 8002b1ac */ r[SP]=r[SP]+0x30u; return;
    }
};

// Every routine the hit native replaces (0x800b444c covers the body at
// 0x800b4478 that 0x80010e20 enters).
constexpr u32 hit_replaced[]={0x80076330u,0x800755acu,0x80075f0cu,0x80074b18u,0x8007492cu,0x800749d0u,
                              0x80074a74u,0x8007441cu,0x800745c4u,0x80074778u,0x800b4cccu,0x800b4c9cu,
                              0x80010dc0u,0x80010e20u,0x800b444cu,0x80075840u,0x80075bfcu,0x8002afe4u};
// (text_ok: the native pose's routines, whose sine, cosine and normalize the
// port uses even when the pose itself is off.)
bool hit_text_ok() {
    for(u32 a:hit_replaced) if(!psx_game_text_native_ok(a)) return false;
    return text_ok();
}
int64_t hit_charge_of(const HitCtx& x) {
    return (int64_t)hit_cyc_base+(int64_t)hit_cyc_insn_m*x.n/1000+(int64_t)hit_cyc_div*x.nd;
}
void hit_charge(const HitCtx& x) {
    const int64_t k=hit_charge_of(x)+x.nested;
    if(k>0) {psx_cyc_batch_flush();psx_advance_cycles((u32)k);}
}

// Solve the normal equations for y = B + I*n + D*d (Gaussian elimination).
bool hit_fit(double& b,double& i,double& d) {
    double m[3][4];
    for(int a=0;a<3;++a) for(int k=0;k<4;++k) m[a][k]=hit_ls[a][k];
    for(int a=0;a<3;++a) {
        int p=a;for(int k=a+1;k<3;++k) if(std::fabs(m[k][a])>std::fabs(m[p][a])) p=k;
        if(std::fabs(m[p][a])<1e-9) return false;
        for(int k=0;k<4;++k) std::swap(m[a][k],m[p][k]);
        for(int k=0;k<3;++k) if(k!=a) {const double f=m[k][a]/m[a][a];for(int q=0;q<4;++q) m[k][q]-=f*m[a][q];}
    }
    b=m[0][3]/m[0][0];i=m[1][3]/m[1][1];d=m[2][3]/m[2][2];return true;
}

void hit_report() {
    double b=0,i=0,d=0;
    if(hit_fit(b,i,d)) std::fprintf(stderr,"[native hit] cycle fit (original less nested calls): %.1f per call + %.3f per instruction + %.1f per divide\n",b,i,d);
    if(hit_samples) {
        std::fprintf(stderr,"[native hit] host time per call (check): original %.2f us, native %.2f us\n",hit_ns_orig/1e3/hit_samples,hit_ns_native/1e3/hit_samples);
        std::fprintf(stderr,"[native hit] cycles a call less nested calls: original %.1f, charged %.1f (%+.2f%%)\n",
                     hit_sum_y/hit_samples,hit_sum_charge/hit_samples,hit_sum_y?100.0*(hit_sum_charge-hit_sum_y)/hit_sum_y:0.0);
    }
    std::fprintf(stderr,"[native hit] paths over exact checks:");
    for(int p=0;p<P_N;++p) std::fprintf(stderr," %s %llu;",hit_path_name[p],(unsigned long long)hit_path_exact[p]);
    std::fprintf(stderr,"\n[native hit] calls %llu (declined on a wrapped CPU %llu), checks %llu: exact %llu, diverged %llu, skipped (interrupt) %llu, cycle outliers %llu\n",
                 (unsigned long long)hit_calls,(unsigned long long)hit_wrapped,(unsigned long long)hit_checks,(unsigned long long)hit_exact,
                 (unsigned long long)hit_diverged,(unsigned long long)hit_skipped,(unsigned long long)hit_outliers);
}

// The first difference between the native's state and the original's, or "".
void hit_diff(const CPUState* c,const CPUState& c1,const Image& mine,const Image& orig,u32 sp,char* what,size_t len) {
    *what=0;
    for(int i=1;i<32 && !*what;++i) if(c->gpr[i]!=c1.gpr[i]) std::snprintf(what,len,"gpr %d %08X vs %08X",i,c->gpr[i],c1.gpr[i]);
    if(!*what && (c->hi!=c1.hi || c->lo!=c1.lo)) std::snprintf(what,len,"hi/lo %08X/%08X vs %08X/%08X",c->hi,c->lo,c1.hi,c1.lo);
    for(int i=0;i<32 && !*what;++i) if(c->gte_data[i]!=c1.gte_data[i]) std::snprintf(what,len,"gte data %d %08X vs %08X",i,c->gte_data[i],c1.gte_data[i]);
    for(int i=0;i<32 && !*what;++i) if(c->gte_ctrl[i]!=c1.gte_ctrl[i]) std::snprintf(what,len,"gte ctrl %d %08X vs %08X",i,c->gte_ctrl[i],c1.gte_ctrl[i]);
    if(!*what && std::memcmp(mine.ram.data(),orig.ram.data(),0x200000))
        for(u32 i=0;i<0x200000u && !*what;i+=4) if(std::memcmp(&mine.ram[i],&orig.ram[i],4)) {
            u32 a,b;std::memcpy(&a,&mine.ram[i],4);std::memcpy(&b,&orig.ram[i],4);
            std::snprintf(what,len,"ram %08X %08X vs %08X (sp %08X)",0x80000000u+i,a,b,sp);
        }
    for(u32 i=0;i<256 && !*what;++i) if(mine.pad[i]!=orig.pad[i]) std::snprintf(what,len,"scratch %08X %08X vs %08X",0x1f800000u+4*i,mine.pad[i],orig.pad[i]);
    for(u32 i=0;i<(u32)mine.pool.size() && !*what;++i) if(mine.pool[i]!=orig.pool[i]) std::snprintf(what,len,"pool %08X %08X vs %08X",enemy_pool_lo+4*i,mine.pool[i],orig.pool[i]);
}

// Run the original, then the native from the same state; compare; keep the original.
int hit_checked(CPUState* c) {
    ++hit_checks;
    const u32 ret=c->gpr[RA];
    const CPUState c0=*c;
    static Image before,orig,mine;
    take(before);
    const uint64_t e0=exceptions(),k0=cycles_now();
    const auto h0=std::chrono::steady_clock::now();
    hit_in_check=true;
    psx_mod_host_call_begin();
    psx_dispatch_call(c,0x80076330u,ret);
    psx_mod_host_call_end();
    hit_in_check=false;
    const auto h1=std::chrono::steady_clock::now();
    const uint64_t k1=cycles_now();
    if(exceptions()!=e0) {++hit_skipped;c->pc=ret;return 1;}
    const CPUState c1=*c;
    take(orig);
    put(before);
    std::memcpy(c->gpr,c0.gpr,sizeof c->gpr);c->hi=c0.hi;c->lo=c0.lo;
    std::memcpy(c->gte_data,c0.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c0.gte_ctrl,sizeof c->gte_ctrl);
    const uint64_t k2=cycles_now();
    const auto h2=std::chrono::steady_clock::now();
    HitCtx x;x.c=c;x.r=c->gpr;
    psx_mod_function_entry(c,0x80076330u);
    x.hit();
    const auto h3=std::chrono::steady_clock::now();
    const uint64_t k3=cycles_now();
    if(hit_fault) {const u32 out=c0.gpr[A2];sw(out,lw(out)^1u);}
    const uint64_t e1=exceptions();
    take(mine);
    char what[200];
    hit_diff(c,c1,mine,orig,c0.gpr[SP],what,sizeof what);
    if(e1!=e0) ++hit_skipped;
    else if(*what) {
        ++hit_diverged;
        if(hit_diverged<=20) std::fprintf(stderr,"[native hit] divergence (from %08X, actor %08X, ra %08X, %u instructions): %s\n",c0.gpr[A0],c0.gpr[A1],ret,x.n,what);
    } else {
        ++hit_exact;
        for(int p=0;p<P_N;++p) hit_path_exact[p]+=x.path[p];
        const int64_t d0=(int64_t)(k1-k0),d1=(int64_t)(k3-k2);
        if(d0<0 || d1<0 || d0>4000000 || d1>4000000) ++hit_outliers;
        else {
            hit_ns_orig+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(h1-h0).count();
            hit_ns_native+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(h3-h2).count();
            ++hit_samples;
            const double f[3]={1.0,(double)x.n,(double)x.nd},y=(double)d0-(double)d1-(double)x.nested;
            for(int a=0;a<3;++a) {for(int k=0;k<3;++k) hit_ls[a][k]+=f[a]*f[k];hit_ls[a][3]+=f[a]*y;}
            hit_sum_y+=y;hit_sum_charge+=(double)hit_charge_of(x);
        }
    }
    put(orig);
    std::memcpy(c->gpr,c1.gpr,sizeof c->gpr);c->hi=c1.hi;c->lo=c1.lo;
    std::memcpy(c->gte_data,c1.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c1.gte_ctrl,sizeof c->gte_ctrl);
    c->pc=ret;
    if(hit_checks%2000==0) hit_report();
    return 1;
}

int native_hit(CPUState* c,u32) {
    if(hit_in_check) return 0;
    if(c->write_word!=psx_write_word || c->write_half!=psx_write_half || c->write_byte!=psx_write_byte) {++hit_wrapped;return 0;}
    if(!hit_text_ok()) return 0;
    ++hit_calls;
    if(hit_check_on && hit_calls%hit_check_every==0) return hit_checked(c);
    const auto t0=hit_time_on ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    const u32 ret=c->gpr[RA];
    if(hit_run_orig) {   // DNTTK_NATIVE_HIT=orig: the original through this entry (timing A/B)
        hit_in_check=true;psx_mod_host_call_begin();psx_dispatch_call(c,0x80076330u,ret);psx_mod_host_call_end();hit_in_check=false;
    } else {
        psx_mod_function_entry(c,0x80076330u);
        HitCtx x;x.c=c;x.r=c->gpr;
        x.hit();
        for(int p=0;p<P_N;++p) hit_path[p]+=x.path[p];
        hit_charge(x);
    }
    c->pc=ret;
    if(hit_time_on) {
        hit_t_ns+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count();
        if(++hit_t_calls%20000==0) std::fprintf(stderr,"[native hit] %s: %.2f us a call over %llu calls\n",hit_run_orig?"original":"native",hit_t_ns/1e3/hit_t_calls,(unsigned long long)hit_t_calls);
    }
    return 1;
}
