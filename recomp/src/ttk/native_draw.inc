// D17BF8A A1b (Modernized): native actor renderer 0x80032e78.
// Included by native_pose.cpp inside its anonymous namespace, after
// native_hit.inc (DrawCtx builds on HitCtx).
//
// The actor renderer 0x80032e78(camera a0, actor a1, view rect a2) draws every
// kind 2 object (enemies and other skeletal actors), reached by jalr from the
// object passes 0x800374cc, 0x80037104 and 0x80037778 (note 586 section 1).
// Per drawn enemy its own code, the per-joint transform 0x800292a0 and their
// leaves went through the dispatcher about 40 times (note 586 section 2).
//
// Ported instruction by instruction onto the live CPUState, in the D17BF10 /
// D17BF12 manner (every general register, HI/LO, every store in program order
// with the dead stack frames, every COP2 transfer and command), drafted from the
// owned EXE by the lab translator (analysis/d17bf12/xlate.py with
// analysis/d17bf8/gen_draw.sh, local) and reviewed:
//   0x80032e78  the renderer: early-outs, root transform, pose, lighting into
//               the render context 0x800d67a8, the joint loop, the frame stamp
//   0x800292a0  one transform: the object's translation less the camera's, its
//               rotation times the camera's, loaded into the GTE
//   0x80031584  the sphere test against the view rect
//   0x80033dd8  the vertex buffers for a mesh
//   0x800b4d2c  read H;  0x800b4dd0  DPCS;  0x800b41dc  MulMatrix0;
//   0x800b444c  ApplyMatrixLV;  0x80010d60  the table copy
// with the skeleton pose (native, D17BF10), the angles-to-matrix builder
// 0x8002afe4 and the GTE rotation and translation loads of the hit test port.
// The entry hooks of every ported routine are called at the same point as the
// compiled body calls them (the redraw's draw list and transform record or
// substitution, the room rect, the security monitor feed, the night vision
// glow). Everything else is the game's own code as nested guest calls with the
// original's registers: the object renderer 0x80010000 (the near clip's emit),
// the attachment points 0x80032364 / 0x80032bd8 / 0x80032da4, the effects,
// sparks, flames and muzzle flashes, rand, the squash and big-head transforms,
// the debug bounds and the heap getter.
//
// Used only while the live text of every ported routine (and the native
// pose's and hit test's leaves it reuses) is native-safe, and only on a CPU
// whose store callbacks are the defaults. Vanilla never registers it.
//
// Developer switches:
//   DNTTK_NATIVE_DRAW=0         off (the compiled body, A/B)
//   DNTTK_NATIVE_DRAW=orig      the original through this entry (timing A/B)
//   DNTTK_NATIVE_DRAW_CHECK=N   every Nth call: the original, then the native
//                               from the same state; compare all main RAM, the
//                               scratchpad, the enemy pool, the registers and
//                               the GTE; keep the original's; fit the cycles
//   DNTTK_NATIVE_DRAW_FAULT=1   the check's negative control (one RAM word)
//   DNTTK_NATIVE_DRAW_CYC=B,I   cycle charge: B a call, I per 1000 instructions
//   DNTTK_NATIVE_DRAW_TIME=1    host time per call (stderr)

PSX_RL bool draw_in_check=false, draw_check_on=false, draw_time_on=false, draw_run_orig=false;
PSX_RL_COPY(draw_in_check) PSX_RL_COPY(draw_check_on) PSX_RL_COPY(draw_time_on) PSX_RL_COPY(draw_run_orig)
PSX_RL uint64_t draw_packet_words=0, draw_check_every=0, draw_calls=0, draw_wrapped=0, draw_guest_calls=0;
PSX_RL_COPY(draw_packet_words) PSX_RL_COPY(draw_check_every) PSX_RL_COPY(draw_calls) PSX_RL_COPY(draw_wrapped)
PSX_RL_COPY(draw_guest_calls)
PSX_RL uint64_t draw_checks=0, draw_exact=0, draw_diverged=0, draw_skipped=0, draw_outliers=0, draw_samples=0;
PSX_RL_COPY(draw_checks) PSX_RL_COPY(draw_exact) PSX_RL_COPY(draw_diverged) PSX_RL_COPY(draw_skipped)
PSX_RL_COPY(draw_outliers) PSX_RL_COPY(draw_samples)
PSX_RL uint64_t draw_ns_orig=0, draw_ns_native=0, draw_t_calls=0, draw_t_ns=0;
PSX_RL_COPY(draw_ns_orig) PSX_RL_COPY(draw_ns_native) PSX_RL_COPY(draw_t_calls) PSX_RL_COPY(draw_t_ns)
int draw_fault=0;
// Cycle charge: the original's own cycles (its call less what nested guest
// calls and the pose charge themselves) in proportion to the instructions the
// native counts: 1.034 cycles an instruction, the mean of two check runs
// (1.023 over 8,420 and 1.045 over 8,320 exact calls; level 9, 0 to 13
// enemies, CPU SPEED 150%, FAST timing), so within about 2% of the original's
// cycles either way. The two-term fit is shown too, but under FAST timing it
// gives a negative base. I in milli-cycles.
s32 draw_cyc_base=0, draw_cyc_insn_m=1034;
PSX_RL double draw_sum_y=0, draw_sum_n=0, draw_sum_charge=0;
PSX_RL_COPY(draw_sum_y) PSX_RL_COPY(draw_sum_n) PSX_RL_COPY(draw_sum_charge)
PSX_RL double draw_ls[2][3]={};
PSX_RL_COPY(draw_ls)

// D17BF8B: the rest poses of stand-ins, by stand-in address.
struct StandInPose {
    bool valid=false;u32 type=0,skel=0,joints=0,clip=0,pos[3]={},rot[3]={},table_at=0,v0=0,h10=0;std::vector<u32> table;
    StandInPose()=default;
    explicit StandInPose(const StandInPose& k,bool):type(k.type),skel(k.skel),joints(k.joints),clip(k.clip) {for(int i=0;i<3;++i){pos[i]=k.pos[i];rot[i]=k.rot[i];}}
    bool same(const StandInPose& k) const {
        if(type!=k.type || skel!=k.skel || joints!=k.joints || clip!=k.clip) return false;
        for(int i=0;i<3;++i) if(pos[i]!=k.pos[i] || rot[i]!=k.rot[i]) return false;
        return true;
    }
};
PSX_RL_OBJ std::unordered_map<u32,StandInPose> stand_in_poses;
PSX_RL_COPY(stand_in_poses)
PSX_RL uint64_t stand_in_pose_hits=0,stand_in_pose_builds=0;
PSX_RL_COPY(stand_in_pose_hits) PSX_RL_COPY(stand_in_pose_builds)
bool stand_in_pose_cache_on() {static const bool on=[]{const char* t=std::getenv("DNTTK_STAND_IN_POSE");return !t || std::strcmp(t,"0");}();return on;}
struct DrawCtx : HitCtx {
    int64_t guest_cycles=0;   // not used for the charge: nested guest calls charge themselves
    // A nested guest call (the game's own routine, its entry hooks included).
    void guest(u32 target,u32 ret) {++draw_guest_calls;Ctx::guest(target,ret);}
    // A ported routine entered as the compiled body would be: its entry hooks first.
    void entry(u32 a) {psx_mod_function_entry(c,a);}
    void xf_call() {entry(0x800292a0u);xf();}
    void sphere_t_call() {entry(0x80031584u);sphere_t();}
    void bufs_call() {entry(0x80033dd8u);bufs();}
    void read_h_call() {entry(0x800b4d2cu);read_h();}
    void dpcs_call() {entry(0x800b4dd0u);dpcs();}
    void rot_xyz_call() {entry(0x8002afe4u);rot_xyz();}
    void alv_call() {entry(0x800b444cu);alv();}
    void tcopy_call() {entry(0x80010d60u);tcopy();}
    void mul0_call() {entry(0x800b41dcu);mul0();}
    void set_rot_call() {entry(0x800b4c9cu);set_rot();}
    void set_trans_call() {entry(0x800b4cccu);set_trans();}
    // D17BF8B: 0x800987cc, the static joint builder (a0 actor, a1 its joint
    // table): the game's own code, except for a D17BF stand-in whose rest pose
    // was already built with the same inputs (type, skeleton, position,
    // facing, clip): its joint table, root height (+0x10) and result are
    // written back from the cache. Stand-ins are drawn on a CPU copy with the
    // stack, scratchpad and render state restored (sleeping_enemies.inc), so
    // the builder's other leftovers do not reach the game. DNTTK_STAND_IN_POSE=0
    // builds every time.
    void static_pose_call() {
        const u32 actor=r[A0],table=r[A1],ret=r[RA];
        if(!stand_in_pose_cache_on() || !stand_in_has(actor)) {guest(0x800987ccu,ret);return;}
        const u32 skel=lw(actor+0x40u);
        if(!(guest_data_ok(skel,4) || stand_in_has(skel)) || !guest_data_ok(table,4)) {guest(0x800987ccu,ret);return;}
        const u32 joints=lbu(skel)+lbu(skel+1u);
        if(!joints || joints>=0x23u || !guest_data_ok(table,joints*32u)) {guest(0x800987ccu,ret);return;}
        StandInPose key;
        key.type=lhu(actor+0x2cu);key.skel=skel;key.joints=joints;key.clip=lhu(actor+0x60u);
        for(int k=0;k<3;++k) key.pos[k]=lw(actor+4u+4u*k);
        for(int k=0;k<3;++k) key.rot[k]=lhu(actor+0x1cu+2u*k);
        auto& e=stand_in_poses[actor];
        if(e.valid && e.same(key) && e.table_at==table) {
            for(u32 i=0;i<joints*8u;++i) sw(table+4u*i,e.table[i]);
            sw(actor+0x10u,e.h10);
            r[V0]=e.v0;c->pc=0;++stand_in_pose_hits;
            return;
        }
        guest(0x800987ccu,ret);
        e=StandInPose(key,true);e.table_at=table;e.v0=r[V0];e.h10=lw(actor+0x10u);
        e.table.resize(joints*8u);for(u32 i=0;i<joints*8u;++i) e.table[i]=lw(table+4u*i);
        e.valid=true;++stand_in_pose_builds;
    }

    // ---- the port (analysis/d17bf12/xlate.py; reviewed) ----
    // 80032e78-80033af8
    void draw() {
        n+=26;
        /* 80032e78 */ r[SP]=r[SP]-0xa0u;
        /* 80032e7c */ sw(r[SP]+0x94u,r[S7]);
        /* 80032e80 */ r[S7]=r[A0];
        /* 80032e84 */ sw(r[SP]+0x84u,r[S3]);
        /* 80032e88 */ r[S3]=r[A1];
        /* 80032e8c */ sw(r[SP]+0x90u,r[S6]);
        /* 80032e90 */ r[S6]=r[S3];
        /* 80032e94 */ sw(r[SP]+0x9cu,r[RA]);
        /* 80032e98 */ sw(r[SP]+0x98u,r[FP]);
        /* 80032e9c */ sw(r[SP]+0x8cu,r[S5]);
        /* 80032ea0 */ sw(r[SP]+0x88u,r[S4]);
        /* 80032ea4 */ sw(r[SP]+0x80u,r[S2]);
        /* 80032ea8 */ sw(r[SP]+0x7cu,r[S1]);
        /* 80032eac */ sw(r[SP]+0x78u,r[S0]);
        /* 80032eb0 */ sw(r[SP]+0xa8u,r[A2]);
        /* 80032eb4 */ sw(r[SP]+0x70u,0u);
        /* 80032eb8 */ r[V1]=lhu(r[S3]+0x2cu);
        /* 80032ebc */ r[A0]=0x800d0000u;
        /* 80032ec0 */ r[V0]=r[V1]<<3;
        /* 80032ec4 */ r[V0]=r[V0]-r[V1];
        /* 80032ec8 */ r[V0]=r[V0]<<2;
        /* 80032ecc */ r[V1]=lw(r[A0]+0x2660u);
        /* 80032ed0 */ r[A0]=(u32)(s32)(int8_t)lbu(r[S3]+0x2eu);
        /* 80032ed8 */ {const bool t=(s32)r[A0]<0;r[S1]=r[V1]+r[V0]; if(t) goto L80033ac8;}
        n+=6;
        /* 80032ee0 */ r[V0]=0x800e0000u;
        /* 80032ee4 */ r[V0]=lw(r[V0]-0x5b84u);
        /* 80032eec */ r[V0]=slt(r[A0],r[V0]);
        /* 80032ef0 */ {const bool t=r[V0]==0u;r[V0]=0x800c0000u; if(t) goto L80033ac8;}
        n+=4;
        /* 80032ef8 */ r[V0]=lw(r[V0]+0x3ca0u);
        /* 80032f00 */ if(r[V0]==0u) goto L80033ac8;
        n+=4;
        /* 80032f08 */ r[V0]=lw(r[S3]+0x40u);
        /* 80032f10 */ {const bool t=r[V0]==0u;r[A1]=r[SP]+0x18u; if(t) goto L80033ac8;}
        n+=18;
        /* 80032f18 */ r[V0]=lw(r[S3]+0x4u);
        /* 80032f20 */ sw(r[SP]+0x2cu,r[V0]);
        /* 80032f24 */ r[V0]=lw(r[S3]+0x8u);
        /* 80032f28 */ r[A0]=r[S3]+0x1cu;
        /* 80032f2c */ sw(r[SP]+0x30u,r[V0]);
        /* 80032f30 */ r[V0]=lw(r[S3]+0xcu);
        /* 80032f34 */ r[RA]=0x80032f3cu;sw(r[SP]+0x34u,r[V0]); rot_xyz_call();
        /* 80032f3c */ r[A0]=r[S7];
        /* 80032f40 */ r[RA]=0x80032f48u;r[A1]=r[SP]+0x18u; xf_call();
        /* 80032f48 */ r[V1]=0x800d0000u;
        /* 80032f4c */ r[V1]=lw(r[V1]+0x681cu);
        /* 80032f50 */ r[S0]=r[V0];
        /* 80032f54 */ r[V1]=slt(r[V1],r[S0]);
        /* 80032f58 */ if(r[V1]!=0u) goto L80033ac8;
        n+=5;
        /* 80032f60 */ r[RA]=0x80032f68u; read_h_call();
        /* 80032f68 */ r[V0]=slt(r[S0],r[V0]);
        /* 80032f6c */ if(r[V0]!=0u) goto L80033ac8;
        n+=6;
        /* 80032f74 */ r[A0]=lh(r[S3]+0x5au);
        /* 80032f78 */ r[A1]=lw(r[SP]+0xa8u);
        /* 80032f7c */ r[RA]=0x80032f84u; sphere_t_call();
        /* 80032f84 */ if(r[V0]==0u) goto L80033ac8;
        n+=4;
        /* 80032f8c */ r[V0]=lw(r[S3]+0x3cu);
        /* 80032f94 */ {const bool t=r[V0]!=0u;sh(r[S3]+0x240u,r[S0]); if(t) goto L80032fa8;}
        n+=3;
        /* 80032f9c */ r[V0]=0x800d0000u;
        /* 80032fa0 */ r[V0]=r[V0]+0x6a30u;
        /* 80032fa4 */ sw(r[S3]+0x3cu,r[V0]);
    L80032fa8:
        n+=5;
        /* 80032fa8 */ r[V0]=lw(r[S1]);
        /* 80032fac */ r[V1]=0x20000u;
        /* 80032fb0 */ r[V0]=r[V0]&r[V1];
        /* 80032fb4 */ {const bool t=r[V0]!=0u;r[V0]=0xdcu; if(t) goto L80032fe0;}
        n+=4;
        /* 80032fbc */ r[V1]=lh(r[S3]+0x60u);
        /* 80032fc4 */ if(r[V1]==r[V0]) goto L80032fe0;
        n+=5;
        /* 80032fcc */ r[V0]=lw(r[S3]);
        /* 80032fd4 */ r[V0]=r[V0]&0x2u;
        /* 80032fd8 */ if(r[V0]==0u) goto L80032ff4;
    L80032fe0:
        n+=5;
        /* 80032fe0 */ r[A1]=lw(r[S3]+0x3cu);
        /* 80032fe4 */ r[RA]=0x80032fecu;r[A0]=r[S3]; static_pose_call();
        /* 80032fec */  goto L80033000;
    L80032ff4:
        n+=3;
        /* 80032ff4 */ r[A1]=lw(r[S3]+0x3cu);
        /* 80032ff8 */ r[RA]=0x80033000u;r[A0]=r[S3]; pose_call();
    L80033000:
        n+=2;
        /* 80033000 */ if(r[V0]!=0u) goto L80033ac8;
        n+=32;
        /* 80033008 */ r[A1]=lw(r[S3]+0x3cu);
        /* 8003300c */ r[RA]=0x80033014u;r[A0]=r[S3]; guest(0x80032364u,0x80033014u);
        /* 80033014 */ r[A1]=lw(r[S3]+0x3cu);
        /* 80033018 */ r[RA]=0x80033020u;r[A0]=r[S3]; guest(0x80032bd8u,0x80033020u);
        /* 80033020 */ r[A1]=lw(r[S3]+0x3cu);
        /* 80033024 */ r[RA]=0x8003302cu;r[A0]=r[S6]; guest(0x80032da4u,0x8003302cu);
        /* 8003302c */ r[V0]=0x800d0000u;
        /* 80033030 */ r[A1]=r[V0]+0x67a8u;
        /* 80033034 */ r[V0]=0x600000u;
        /* 80033038 */ sw(r[A1]+0x4cu,r[V0]);
        /* 8003303c */ r[V0]=lw(r[A1]+0x50u);
        /* 80033040 */ r[V1]=0u-0x81u;
        /* 80033044 */ sw(r[A1]+0x60u,0u);
        /* 80033048 */ sw(r[A1]+0x48u,0u);
        /* 8003304c */ r[V0]=r[V0]&r[V1];
        /* 80033050 */ r[V0]=r[V0]|0x2u;
        /* 80033054 */ sw(r[A1]+0x50u,r[V0]);
        /* 80033058 */ r[V1]=lhu(r[S3]+0x2cu);
        /* 8003305c */ r[A0]=0x800d0000u;
        /* 80033060 */ r[V0]=r[V1]<<3;
        /* 80033064 */ r[V0]=r[V0]-r[V1];
        /* 80033068 */ r[V1]=lw(r[A0]+0x2660u);
        /* 8003306c */ r[V0]=r[V0]<<2;
        /* 80033070 */ r[V0]=r[V0]+r[V1];
        /* 80033074 */ r[V0]=lw(r[V0]);
        /* 80033078 */ r[V1]=0x80000u;
        /* 8003307c */ r[V0]=r[V0]&r[V1];
        /* 80033080 */ if(r[V0]!=0u) goto L8003309c;
        n+=5;
        /* 80033088 */ r[V1]=lw(r[A1]+0x6cu);
        /* 80033090 */ r[V0]=slt(r[S0],r[V1]);
        /* 80033094 */ {const bool t=r[V0]==0u;r[V1]=r[S0]-r[V1]; if(t) goto L800330b4;}
    L8003309c:
        n+=6;
        /* 8003309c */ r[V0]=lbu(r[S3]+0x1au);
        /* 800330a4 */ sb(r[A1]+0x5eu,r[V0]);
        /* 800330a8 */ sb(r[A1]+0x5du,r[V0]);
        /* 800330ac */ sb(r[A1]+0x5cu,r[V0]); goto L80033110;
    L800330b4:
        n+=6;
        /* 800330b4 */ r[V0]=lbu(r[S3]+0x1au);
        /* 800330bc */ sb(r[SP]+0x3au,r[V0]);
        /* 800330c0 */ sb(r[SP]+0x39u,r[V0]);
        /* 800330c4 */ {const bool t=(s32)r[V1]<0;sb(r[SP]+0x38u,r[V0]); if(t) goto L800330e0;}
        n+=3;
        /* 800330cc */ r[V0]=slti(r[V1],4097);
        /* 800330d0 */ {const bool t=r[V0]==0u;r[A1]=0x1000u; if(t) goto L800330e4;}
        n+=2;
        /* 800330d8 */ r[A1]=r[V1]; goto L800330e4;
    L800330e0:
        n+=1;
        /* 800330e0 */ r[A1]=0u;
    L800330e4:
        n+=11;
        /* 800330e4 */ r[A0]=r[SP]+0x38u;
        /* 800330e8 */ r[RA]=0x800330f0u;r[A2]=r[SP]+0x40u; dpcs_call();
        /* 800330f0 */ r[V0]=0x800d0000u;
        /* 800330f4 */ r[V1]=lbu(r[SP]+0x40u);
        /* 800330f8 */ r[A0]=lbu(r[SP]+0x41u);
        /* 800330fc */ r[A1]=lbu(r[SP]+0x42u);
        /* 80033100 */ r[V0]=r[V0]+0x67a8u;
        /* 80033104 */ sb(r[V0]+0x5cu,r[V1]);
        /* 80033108 */ sb(r[V0]+0x5du,r[A0]);
        /* 8003310c */ sb(r[V0]+0x5eu,r[A1]);
    L80033110:
        n+=5;
        /* 80033110 */ r[V1]=lw(r[S3]);
        /* 80033114 */ r[A1]=lbu(r[S3]+0x1bu);
        /* 80033118 */ r[V0]=r[V1]&0x400u;
        /* 8003311c */ {const bool t=r[V0]==0u;r[V0]=0u-0x401u; if(t) goto L80033130;}
        n+=3;
        /* 80033124 */ r[V0]=r[V1]&r[V0];
        /* 80033128 */ sw(r[S3]+0x0u,r[V0]);
        /* 8003312c */ r[A1]=0xffu;
    L80033130:
        n+=14;
        /* 80033130 */ r[V1]=(u32)(s32)(int8_t)lbu(r[S3]+0x2eu);
        /* 80033134 */ r[A0]=0x800e0000u;
        /* 80033138 */ r[V0]=r[V1]<<1;
        /* 8003313c */ r[V0]=r[V0]+r[V1];
        /* 80033140 */ r[V0]=r[V0]<<2;
        /* 80033144 */ r[V0]=r[V0]-r[V1];
        /* 80033148 */ r[V1]=lw(r[A0]-0x5bacu);
        /* 8003314c */ r[V0]=r[V0]<<3;
        /* 80033150 */ r[V1]=r[V0]+r[V1];
        /* 80033154 */ r[V0]=lw(r[V1]+0xcu);
        /* 8003315c */ r[V0]=r[V0]&0x2u;
        /* 80033160 */ if(r[V0]==0u) goto L8003316c;
        n+=1;
        /* 80033168 */ r[A1]=lbu(r[V1]+0x54u);
    L8003316c:
        n+=5;
        /* 8003316c */ r[V1]=lw(r[S3]);
        /* 80033174 */ r[V0]=r[V1]&0x2000u;
        /* 80033178 */ {const bool t=r[V0]==0u;r[V0]=0x800d0000u; if(t) goto L80033198;}
        n+=6;
        /* 80033180 */ r[V0]=r[V0]+0x67a8u;
        /* 80033184 */ r[V1]=0x2000000u;
        /* 80033188 */ sw(r[V0]+0x48u,r[V1]);
        /* 8003318c */ r[V1]=0x200000u;
        /* 80033190 */ sw(r[V0]+0x4cu,r[V1]); goto L800331b4;
    L80033198:
        n+=3;
        /* 80033198 */ r[V0]=r[V1]&0x4000u;
        /* 8003319c */ {const bool t=r[V0]==0u;r[V0]=0x800d0000u; if(t) goto L800331b4;}
        n+=4;
        /* 800331a4 */ r[V0]=r[V0]+0x67a8u;
        /* 800331a8 */ r[V1]=0x2000000u;
        /* 800331ac */ sw(r[V0]+0x48u,r[V1]);
        /* 800331b0 */ sw(r[V0]+0x4cu,0u);
    L800331b4:
        n+=5;
        /* 800331b4 */ r[V0]=0x800c0000u;
        /* 800331b8 */ r[V1]=lw(r[V0]+0xbb8u);
        /* 800331c0 */ {const bool t=r[V1]==0u;r[V0]=0x800d0000u; if(t) goto L800331d0;}
        n+=2;
        /* 800331c8 */ sw(r[V0]+0x67fcu,r[V1]); goto L800332ec;
    L800331d0:
        n+=5;
        /* 800331d0 */ r[V1]=lw(r[S3]);
        /* 800331d8 */ r[V0]=r[V1]&0x400u;
        /* 800331dc */ {const bool t=r[V0]!=0u;r[V0]=0x20000u; if(t) goto L800331fc;}
        n+=6;
        /* 800331e4 */ r[V0]=0x800d0000u;
        /* 800331e8 */ r[V0]=lw(r[V0]+0x6814u);
        /* 800331f0 */ r[V0]=slt(r[S0],r[V0]);
        /* 800331f4 */ {const bool t=r[V0]==0u;r[V0]=0x20000u; if(t) goto L80033250;}
    L800331fc:
        n+=3;
        /* 800331fc */ r[V0]=r[V1]&r[V0];
        /* 80033200 */ {const bool t=r[V0]==0u;r[V0]=0x800d0000u; if(t) goto L8003323c;}
        n+=13;
        /* 80033208 */ r[V0]=r[V0]+0x67a8u;
        /* 8003320c */ r[V1]=r[A1]<<4;
        /* 80033210 */ r[V1]=r[V1]-r[A1];
        /* 80033214 */ r[V1]=r[V1]<<3;
        /* 80033218 */ r[V1]=r[V1]-r[A1];
        /* 8003321c */ r[V1]=sra(r[V1],7);
        /* 80033220 */ sb(r[V0]+0x55u,r[V1]);
        /* 80033224 */ r[V1]=r[A1]<<8;
        /* 80033228 */ r[V1]=r[V1]-r[A1];
        /* 8003322c */ r[V1]=sra(r[V1],8);
        /* 80033230 */ sb(r[V0]+0x54u,0u);
        /* 80033234 */ sb(r[V0]+0x56u,r[V1]); goto L800332ec;
    L8003323c:
        n+=5;
        /* 8003323c */ r[V0]=r[V0]+0x67a8u;
        /* 80033240 */ sb(r[V0]+0x56u,r[A1]);
        /* 80033244 */ sb(r[V0]+0x55u,r[A1]);
        /* 80033248 */ sb(r[V0]+0x54u,r[A1]); goto L800332ec;
    L80033250:
        n+=3;
        /* 80033250 */ r[V0]=r[V1]&r[V0];
        /* 80033254 */ {const bool t=r[V0]==0u;r[V0]=r[A1]<<3; if(t) goto L80033288;}
        n+=11;
        /* 8003325c */ r[V0]=r[V0]-r[A1];
        /* 80033260 */ r[V0]=r[V0]<<3;
        /* 80033264 */ r[V0]=r[V0]+r[A1];
        /* 80033268 */ r[V0]=sra(r[V0],6);
        /* 8003326c */ sb(r[SP]+0x39u,r[V0]);
        /* 80033270 */ r[V0]=r[A1]<<8;
        /* 80033274 */ r[V0]=r[V0]-r[A1];
        /* 80033278 */ r[V0]=sra(r[V0],8);
        /* 8003327c */ sb(r[SP]+0x38u,0u);
        /* 80033280 */ sb(r[SP]+0x3au,r[V0]); goto L80033294;
    L80033288:
        n+=3;
        /* 80033288 */ sb(r[SP]+0x3au,r[A1]);
        /* 8003328c */ sb(r[SP]+0x39u,r[A1]);
        /* 80033290 */ sb(r[SP]+0x38u,r[A1]);
    L80033294:
        n+=6;
        /* 80033294 */ r[V0]=0x800d0000u;
        /* 80033298 */ r[V0]=lw(r[V0]+0x6814u);
        /* 800332a0 */ r[V1]=r[S0]-r[V0];
        /* 800332a4 */ {const bool t=(s32)r[V1]<0;r[V0]=slti(r[V1],4097); if(t) goto L800332bc;}
        n+=2;
        /* 800332ac */ {const bool t=r[V0]==0u;r[A1]=0x1000u; if(t) goto L800332c0;}
        n+=2;
        /* 800332b4 */ r[A1]=r[V1]; goto L800332c0;
    L800332bc:
        n+=1;
        /* 800332bc */ r[A1]=0u;
    L800332c0:
        n+=11;
        /* 800332c0 */ r[A0]=r[SP]+0x38u;
        /* 800332c4 */ r[RA]=0x800332ccu;r[A2]=r[SP]+0x40u; dpcs_call();
        /* 800332cc */ r[V0]=0x800d0000u;
        /* 800332d0 */ r[V1]=lbu(r[SP]+0x40u);
        /* 800332d4 */ r[A0]=lbu(r[SP]+0x41u);
        /* 800332d8 */ r[A1]=lbu(r[SP]+0x42u);
        /* 800332dc */ r[V0]=r[V0]+0x67a8u;
        /* 800332e0 */ sb(r[V0]+0x54u,r[V1]);
        /* 800332e4 */ sb(r[V0]+0x55u,r[A0]);
        /* 800332e8 */ sb(r[V0]+0x56u,r[A1]);
    L800332ec:
        n+=5;
        /* 800332ec */ r[V0]=lw(r[S3]);
        /* 800332f4 */ r[V0]=r[V0]&0x40u;
        /* 800332f8 */ {const bool t=r[V0]==0u;r[V1]=0x800d0000u; if(t) goto L80033308;}
        n+=2;
        /* 80033300 */ r[V0]=0x2000000u;
        /* 80033304 */ sw(r[V1]+0x67f0u,r[V0]);
    L80033308:
        n+=6;
        /* 80033308 */ r[V0]=0x800c0000u;
        /* 8003330c */ r[V1]=lw(r[S3]+0x5cu);
        /* 80033310 */ r[V0]=lw(r[V0]-0x345cu);
        /* 80033318 */ {const bool t=r[V1]==r[V0];r[V1]=0x48000000u; if(t) goto L80033344;}
        n+=6;
        /* 80033320 */ r[V0]=lw(r[S3]);
        /* 80033328 */ r[V0]=r[V0]&r[V1];
        /* 8003332c */ r[V1]=0x40000000u;
        /* 80033330 */ {const bool t=r[V0]!=r[V1];r[A0]=r[S3]; if(t) goto L80033344;}
        n+=3;
        /* 80033338 */ r[A1]=lw(r[S3]+0x3cu);
        /* 8003333c */ r[RA]=0x80033344u;r[A2]=0u; guest(0x8009d514u,0x80033344u);
    L80033344:
        n+=6;
        /* 80033344 */ r[A2]=lw(r[S3]+0x40u);
        /* 8003334c */ r[V0]=lbu(r[A2]);
        /* 80033354 */ {const bool t=r[V0]==0u;r[S5]=0u; if(t) goto L80033838;}
        n+=4;
        /* 8003335c */ r[V0]=0x800c0000u;
        /* 80033360 */ r[FP]=r[V0]+0x45b0u;
        /* 80033364 */ r[S2]=r[S5];
        /* 80033368 */ r[S4]=r[S5];
    L8003336c:
        n+=9;
        /* 8003336c */ r[V0]=0x1e0000u;
        /* 80033370 */ r[V0]=r[V0]|0xffffu;
        /* 80033374 */ r[A1]=r[A2]+r[S4];
        /* 80033378 */ r[V1]=lw(r[A1]+0x68u);
        /* 8003337c */ r[A0]=0x7fff0000u;
        /* 80033380 */ r[V1]=r[V1]+r[A0];
        /* 80033384 */ r[V0]=(u32)(r[V0]<r[V1]);
        /* 80033388 */ if(r[V0]!=0u) goto L80033818;
        n+=5;
        /* 80033390 */ r[V1]=lbu(r[A1]+0x44u);
        /* 80033398 */ r[V0]=r[V1]&0x4u;
        /* 8003339c */ {const bool t=r[V0]==0u;r[V0]=r[V1]&0x1u; if(t) goto L800333c0;}
        n+=7;
        /* 800333a4 */ r[T0]=0x800d0000u;
        /* 800333a8 */ r[T0]=r[T0]+0x67a8u;
        /* 800333ac */ r[V0]=lw(r[T0]+0x50u);
        /* 800333b4 */ r[V0]=r[V0]&0x400u;
        /* 800333b8 */ {const bool t=r[V0]==0u;r[V0]=r[V1]&0x1u; if(t) goto L80033818;}
    L800333c0:
        n+=2;
        /* 800333c0 */ {const bool t=r[V0]!=0u;r[V0]=0x40000000u; if(t) goto L80033818;}
        n+=5;
        /* 800333c8 */ r[V1]=lw(r[S3]);
        /* 800333d0 */ r[V0]=r[V1]&r[V0];
        /* 800333d4 */ {const bool t=r[V0]==0u;r[V0]=0xc100000u; if(t) goto L80033414;}
        n+=4;
        /* 800333dc */ r[V0]=r[V0]|0x20u;
        /* 800333e0 */ r[V0]=r[V1]&r[V0];
        /* 800333e4 */ {const bool t=r[V0]==0u;r[A0]=r[S7]; if(t) goto L800333f8;}
        n+=3;
        /* 800333ec */ r[A2]=lw(r[S6]+0x8u);
        /* 800333f0 */  goto L800333fc;
    L800333f8:
        n+=1;
        /* 800333f8 */ r[A2]=lw(r[S6]+0x1c8u);
    L800333fc:
        n+=6;
        /* 800333fc */ r[A1]=lw(r[S3]+0x3cu);
        /* 80033400 */ r[A3]=lhu(r[S3]+0x3au);
        /* 80033404 */ r[RA]=0x8003340cu;r[A1]=r[A1]+r[S2]; guest(0x800297ecu,0x8003340cu);
        /* 8003340c */ r[S0]=r[V0]; goto L80033588;
    L80033414:
        n+=4;
        /* 80033414 */ r[V0]=lbu(r[A2]+0x34u);
        /* 8003341c */ {const bool t=r[S5]!=r[V0];r[V0]=0x800c0000u; if(t) goto L80033570;}
        n+=4;
        /* 80033424 */ r[V1]=lh(r[V0]+0xbf6u);
        /* 80033428 */ r[V0]=0x1000u;
        /* 8003342c */ {const bool t=r[V1]==r[V0];r[A0]=r[SP]+0x18u; if(t) goto L80033570;}
        n+=79;
        /* 80033434 */ r[V0]=lw(r[S3]+0x3cu);
        /* 8003343c */ r[V0]=r[S2]+r[V0];
        /* 80033440 */ r[V0]=lhu(r[V0]);
        /* 80033448 */ sh(r[SP]+0x18u,r[V0]);
        /* 8003344c */ r[V0]=lw(r[S3]+0x3cu);
        /* 80033454 */ r[V0]=r[S2]+r[V0];
        /* 80033458 */ r[V0]=lhu(r[V0]+0x2u);
        /* 80033460 */ sh(r[SP]+0x1au,r[V0]);
        /* 80033464 */ r[V0]=lw(r[S3]+0x3cu);
        /* 8003346c */ r[V0]=r[S2]+r[V0];
        /* 80033470 */ r[V0]=lhu(r[V0]+0x4u);
        /* 80033478 */ sh(r[SP]+0x1cu,r[V0]);
        /* 8003347c */ r[V0]=lw(r[S3]+0x3cu);
        /* 80033484 */ r[V0]=r[S2]+r[V0];
        /* 80033488 */ r[V0]=lhu(r[V0]+0x6u);
        /* 80033490 */ sh(r[SP]+0x1eu,r[V0]);
        /* 80033494 */ r[V0]=lw(r[S3]+0x3cu);
        /* 8003349c */ r[V0]=r[S2]+r[V0];
        /* 800334a0 */ r[V0]=lhu(r[V0]+0x8u);
        /* 800334a8 */ sh(r[SP]+0x20u,r[V0]);
        /* 800334ac */ r[V0]=lw(r[S3]+0x3cu);
        /* 800334b4 */ r[V0]=r[S2]+r[V0];
        /* 800334b8 */ r[V0]=lhu(r[V0]+0xau);
        /* 800334c0 */ sh(r[SP]+0x22u,r[V0]);
        /* 800334c4 */ r[V0]=lw(r[S3]+0x3cu);
        /* 800334cc */ r[V0]=r[S2]+r[V0];
        /* 800334d0 */ r[V0]=lhu(r[V0]+0xcu);
        /* 800334d8 */ sh(r[SP]+0x24u,r[V0]);
        /* 800334dc */ r[V0]=lw(r[S3]+0x3cu);
        /* 800334e4 */ r[V0]=r[S2]+r[V0];
        /* 800334e8 */ r[V0]=lhu(r[V0]+0xeu);
        /* 800334f0 */ sh(r[SP]+0x26u,r[V0]);
        /* 800334f4 */ r[V0]=lw(r[S3]+0x3cu);
        /* 800334fc */ r[V0]=r[S2]+r[V0];
        /* 80033500 */ r[V0]=lhu(r[V0]+0x10u);
        /* 80033508 */ sh(r[SP]+0x28u,r[V0]);
        /* 8003350c */ r[V0]=lw(r[S3]+0x3cu);
        /* 80033514 */ r[V0]=r[S2]+r[V0];
        /* 80033518 */ r[V0]=lw(r[V0]+0x14u);
        /* 80033520 */ sw(r[SP]+0x2cu,r[V0]);
        /* 80033524 */ r[V0]=lw(r[S3]+0x3cu);
        /* 8003352c */ r[V0]=r[S2]+r[V0];
        /* 80033530 */ r[V0]=lw(r[V0]+0x18u);
        /* 80033538 */ sw(r[SP]+0x30u,r[V0]);
        /* 8003353c */ r[V0]=lw(r[S3]+0x3cu);
        /* 80033544 */ r[V0]=r[S2]+r[V0];
        /* 80033548 */ r[V0]=lw(r[V0]+0x1cu);
        /* 8003354c */ r[A1]=r[SP]+0x48u;
        /* 80033550 */ sw(r[SP]+0x34u,r[V0]);
        /* 80033554 */ sw(r[SP]+0x48u,r[V1]);
        /* 80033558 */ sw(r[SP]+0x4cu,r[V1]);
        /* 8003355c */ r[RA]=0x80033564u;sw(r[SP]+0x50u,r[V1]); guest(0x800b4b5cu,0x80033564u);
        /* 80033564 */ r[A0]=r[S7];
        /* 80033568 */ r[A1]=r[SP]+0x18u; goto L8003357c;
    L80033570:
        n+=3;
        /* 80033570 */ r[A1]=lw(r[S3]+0x3cu);
        /* 80033574 */ r[A0]=r[S7];
        /* 80033578 */ r[A1]=r[A1]+r[S2];
    L8003357c:
        n+=3;
        /* 8003357c */ r[RA]=0x80033584u; xf_call();
        /* 80033584 */ r[S0]=r[V0];
    L80033588:
        n+=7;
        /* 80033588 */ r[T0]=0x800d0000u;
        /* 8003358c */ r[T0]=r[T0]+0x67a8u;
        /* 80033590 */ r[V0]=lw(r[T0]+0x74u);
        /* 80033598 */ r[V0]=slt(r[V0],r[S0]);
        /* 8003359c */ if(r[V0]!=0u) goto L80033818;
        n+=5;
        /* 800335a4 */ r[RA]=0x800335acu; read_h_call();
        /* 800335ac */ r[V0]=slt(r[S0],r[V0]);
        /* 800335b0 */ if(r[V0]!=0u) goto L80033818;
        n+=12;
        /* 800335b8 */ r[V0]=lw(r[S3]+0x40u);
        /* 800335c0 */ r[V0]=r[V0]+r[S4];
        /* 800335c4 */ r[V0]=lw(r[V0]+0x68u);
        /* 800335cc */ r[V0]=lw(r[V0]+0x8u);
        /* 800335d0 */ r[A1]=lw(r[SP]+0xa8u);
        /* 800335d4 */ r[A0]=lh(r[V0]+0xeu);
        /* 800335d8 */ r[RA]=0x800335e0u; sphere_t_call();
        /* 800335e0 */ if(r[V0]==0u) goto L80033818;
        n+=2;
        /* 800335e8 */ {const bool t=r[S5]!=0u;r[V0]=0x800c0000u; if(t) goto L80033620;}
        n+=4;
        /* 800335f0 */ r[V0]=lw(r[V0]+0x3c90u);
        /* 800335f8 */ if(r[V0]==0u) goto L80033620;
        n+=8;
        /* 80033600 */ r[RA]=0x80033608u;r[A0]=r[S3]+0x4cu; guest(0x80036108u,0x80033608u);
        /* 80033608 */ r[A0]=lw(r[S3]+0x40u);
        /* 8003360c */ r[RA]=0x80033614u;r[A0]=r[A0]+0x4u; guest(0x80036108u,0x80033614u);
        /* 80033614 */ r[A0]=lw(r[S3]+0x40u);
        /* 80033618 */ r[RA]=0x80033620u;r[A0]=r[A0]+0x14u; guest(0x80036108u,0x80033620u);
    L80033620:
        n+=13;
        /* 80033620 */ r[V0]=lw(r[S3]+0x40u);
        /* 80033628 */ r[V0]=r[V0]+r[S4];
        /* 8003362c */ r[V0]=lw(r[V0]+0x68u);
        /* 80033634 */ r[A0]=lbu(r[V0]+0x6u);
        /* 80033638 */ r[RA]=0x80033640u; bufs_call();
        /* 80033640 */ r[V0]=0x800c0000u;
        /* 80033644 */ r[V0]=lw(r[V0]+0x3c94u);
        /* 8003364c */ {const bool t=r[V0]==0u;r[V0]=0x800c0000u; if(t) goto L800336c8;}
        n+=9;
        /* 80033654 */ r[V1]=lw(r[S3]+0x40u);
        /* 8003365c */ r[V0]=r[V1]+r[S4];
        /* 80033660 */ r[V0]=lw(r[V0]+0x68u);
        /* 80033668 */ r[V0]=lbu(r[V0]+0x4u);
        /* 80033670 */ {const bool t=r[V0]==0u;r[S0]=0u; if(t) goto L80033778;}
        n+=2;
        /* 80033678 */ r[S1]=r[S4];
        /* 8003367c */ r[V0]=r[V1]+r[S1];
    L80033680:
        n+=16;
        /* 80033680 */ r[V0]=lw(r[V0]+0x68u);
        /* 80033688 */ r[V0]=lw(r[V0]+0x8u);
        /* 8003368c */ r[A0]=r[S0]<<4;
        /* 80033690 */ r[RA]=0x80033698u;r[A0]=r[V0]+r[A0]; guest(0x80035cc8u,0x80033698u);
        /* 80033698 */ r[V1]=lw(r[S3]+0x40u);
        /* 800336a0 */ r[V0]=r[V1]+r[S1];
        /* 800336a4 */ r[V0]=lw(r[V0]+0x68u);
        /* 800336ac */ r[V0]=lbu(r[V0]+0x4u);
        /* 800336b0 */ r[S0]=r[S0]+0x1u;
        /* 800336b4 */ r[V0]=slt(r[S0],r[V0]);
        /* 800336b8 */ {const bool t=r[V0]!=0u;r[V0]=r[V1]+r[S1]; if(t) goto L80033680;}
        n+=2;
        /* 800336c0 */  goto L80033778;
    L800336c8:
        n+=4;
        /* 800336c8 */ r[V0]=lw(r[V0]+0x3c98u);
        /* 800336d0 */ {const bool t=r[V0]==0u;r[A1]=0x800d0000u; if(t) goto L8003374c;}
        n+=9;
        /* 800336d8 */ r[V1]=lw(r[S3]+0x40u);
        /* 800336e0 */ r[V0]=r[V1]+r[S4];
        /* 800336e4 */ r[V0]=lw(r[V0]+0x68u);
        /* 800336ec */ r[V0]=lbu(r[V0]+0x4u);
        /* 800336f4 */ {const bool t=r[V0]==0u;r[S0]=0u; if(t) goto L80033778;}
        n+=2;
        /* 800336fc */ r[S1]=r[S4];
        /* 80033700 */ r[V0]=r[V1]+r[S1];
    L80033704:
        n+=16;
        /* 80033704 */ r[V0]=lw(r[V0]+0x68u);
        /* 8003370c */ r[V0]=lw(r[V0]+0x8u);
        /* 80033710 */ r[A0]=r[S0]<<4;
        /* 80033714 */ r[RA]=0x8003371cu;r[A0]=r[V0]+r[A0]; guest(0x80036108u,0x8003371cu);
        /* 8003371c */ r[V1]=lw(r[S3]+0x40u);
        /* 80033724 */ r[V0]=r[V1]+r[S1];
        /* 80033728 */ r[V0]=lw(r[V0]+0x68u);
        /* 80033730 */ r[V0]=lbu(r[V0]+0x4u);
        /* 80033734 */ r[S0]=r[S0]+0x1u;
        /* 80033738 */ r[V0]=slt(r[S0],r[V0]);
        /* 8003373c */ {const bool t=r[V0]!=0u;r[V0]=r[V1]+r[S1]; if(t) goto L80033704;}
        n+=2;
        /* 80033744 */  goto L80033778;
    L8003374c:
        n+=11;
        /* 8003374c */ r[A1]=r[A1]+0x27a0u;
        /* 80033750 */ r[T0]=0x800d0000u;
        /* 80033754 */ r[A2]=r[T0]+0x67a8u;
        /* 80033758 */ r[A3]=0x800d0000u;
        /* 8003375c */ r[V0]=lw(r[S3]+0x40u);
        /* 80033760 */ r[A3]=r[A3]+0x26a0u;
        /* 80033764 */ r[V0]=r[V0]+r[S4];
        /* 80033768 */ r[A0]=lw(r[V0]+0x68u);
        /* 8003376c */ r[T0]=0x1u;
        /* 80033770 */ r[RA]=0x80033778u;sw(r[SP]+0x70u,r[T0]); guest(0x80010000u,0x80033778u);
    L80033778:
        n+=4;
        /* 80033778 */ r[V0]=lw(r[S6]+0xc8u);
        /* 80033780 */ if(r[S5]!=r[V0]) goto L800337c8;
        n+=5;
        /* 80033788 */ r[V0]=lw(r[S6]);
        /* 80033790 */ r[V0]=r[V0]&0x8u;
        /* 80033794 */ {const bool t=r[V0]==0u;r[A2]=r[S7]; if(t) goto L800337c8;}
        n+=11;
        /* 8003379c */ r[A0]=lw(r[S3]+0x3cu);
        /* 800337a0 */ r[A1]=lbu(r[S6]+0x22bu);
        /* 800337a4 */ sw(r[SP]+0x10u,r[S3]);
        /* 800337a8 */ r[A0]=r[A0]+r[S2];
        /* 800337ac */ r[A3]=r[A1]<<1;
        /* 800337b0 */ r[A3]=r[A3]+r[A1];
        /* 800337b4 */ r[A3]=r[A3]<<2;
        /* 800337b8 */ r[A3]=r[A3]-r[A1];
        /* 800337bc */ r[A3]=r[A3]<<2;
        /* 800337c0 */ r[RA]=0x800337c8u;r[A3]=r[A3]+r[FP]; guest(0x800341e4u,0x800337c8u);
    L800337c8:
        n+=4;
        /* 800337c8 */ r[V0]=lw(r[S6]+0xd8u);
        /* 800337d0 */ {const bool t=r[S5]!=r[V0];r[V1]=0x200000u; if(t) goto L80033818;}
        n+=5;
        /* 800337d8 */ r[V0]=lw(r[S6]);
        /* 800337e0 */ r[V0]=r[V0]&r[V1];
        /* 800337e4 */ {const bool t=r[V0]==0u;r[A2]=r[S7]; if(t) goto L80033818;}
        n+=11;
        /* 800337ec */ r[A0]=lw(r[S3]+0x3cu);
        /* 800337f0 */ r[A1]=lbu(r[S6]+0x22bu);
        /* 800337f4 */ sw(r[SP]+0x10u,r[S3]);
        /* 800337f8 */ r[A0]=r[A0]+r[S2];
        /* 800337fc */ r[A3]=r[A1]<<1;
        /* 80033800 */ r[A3]=r[A3]+r[A1];
        /* 80033804 */ r[A3]=r[A3]<<2;
        /* 80033808 */ r[A3]=r[A3]-r[A1];
        /* 8003380c */ r[A3]=r[A3]<<2;
        /* 80033810 */ r[RA]=0x80033818u;r[A3]=r[A3]+r[FP]; guest(0x800341e4u,0x80033818u);
    L80033818:
        n+=8;
        /* 80033818 */ r[S2]=r[S2]+0x20u;
        /* 8003381c */ r[A2]=lw(r[S3]+0x40u);
        /* 80033824 */ r[V0]=lbu(r[A2]);
        /* 80033828 */ r[S5]=r[S5]+0x1u;
        /* 8003382c */ r[V0]=slt(r[S5],r[V0]);
        /* 80033830 */ {const bool t=r[V0]!=0u;r[S4]=r[S4]+0x28u; if(t) goto L8003336c;}
    L80033838:
        n+=6;
        /* 80033838 */ r[V0]=0x800c0000u;
        /* 8003383c */ r[V1]=lw(r[S3]+0x5cu);
        /* 80033840 */ r[V0]=lw(r[V0]-0x345cu);
        /* 80033848 */ if(r[V1]==r[V0]) goto L80033870;
        n+=5;
        /* 80033850 */ r[V0]=lw(r[S3]);
        /* 80033858 */ r[V0]=r[V0]&0x800u;
        /* 8003385c */ if(r[V0]==0u) goto L80033870;
        n+=3;
        /* 80033864 */ r[A1]=lw(r[S3]+0x3cu);
        /* 80033868 */ r[RA]=0x80033870u;r[A0]=r[S3]; guest(0x8003012cu,0x80033870u);
    L80033870:
        n+=4;
        /* 80033870 */ r[V1]=lhu(r[S3]+0x2cu);
        /* 80033874 */ r[V0]=0x20u;
        /* 80033878 */ {const bool t=r[V1]==r[V0];r[V0]=0x8000000u; if(t) goto L80033a84;}
        n+=5;
        /* 80033880 */ r[V1]=lw(r[S3]);
        /* 80033888 */ r[V0]=r[V1]&r[V0];
        /* 8003388c */ {const bool t=r[V0]==0u;r[A0]=0x800d0000u; if(t) goto L8003399c;}
        n+=7;
        /* 80033894 */ r[V0]=lh(r[S6]+0x238u);
        /* 80033898 */ r[V1]=lw(r[A0]+0x21fcu);
        /* 800338a0 */ r[V0]=slt(r[V0],r[V1]);
        /* 800338a4 */ r[V1]=lhu(r[S6]+0x238u);
        /* 800338a8 */ if(r[V0]==0u) goto L80033988;
        n+=54;
        /* 800338b0 */ r[V0]=lw(r[S3]+0x40u);
        /* 800338b8 */ r[V0]=lbu(r[V0]+0x34u);
        /* 800338bc */ r[V1]=lw(r[S3]+0x3cu);
        /* 800338c0 */ r[V0]=r[V0]<<5;
        /* 800338c4 */ r[V0]=r[V0]+r[V1];
        /* 800338c8 */ r[V0]=lw(r[V0]+0x14u);
        /* 800338d0 */ sw(r[SP]+0x58u,r[V0]);
        /* 800338d4 */ r[V0]=lw(r[S3]+0x40u);
        /* 800338dc */ r[V0]=lbu(r[V0]+0x34u);
        /* 800338e0 */ r[V1]=lw(r[S3]+0x3cu);
        /* 800338e4 */ r[V0]=r[V0]<<5;
        /* 800338e8 */ r[V0]=r[V0]+r[V1];
        /* 800338ec */ r[V0]=lw(r[V0]+0x18u);
        /* 800338f4 */ sw(r[SP]+0x5cu,r[V0]);
        /* 800338f8 */ r[V0]=lw(r[S3]+0x40u);
        /* 80033900 */ r[V0]=lbu(r[V0]+0x34u);
        /* 80033904 */ r[V1]=lw(r[S3]+0x3cu);
        /* 80033908 */ r[V0]=r[V0]<<5;
        /* 8003390c */ r[V0]=r[V0]+r[V1];
        /* 80033910 */ r[V0]=lw(r[V0]+0x1cu);
        /* 80033914 */ r[RA]=0x8003391cu;sw(r[SP]+0x60u,r[V0]); guest(0x800bb64cu,0x8003391cu);
        /* 8003391c */ r[A0]=r[S6];
        /* 80033920 */ r[V1]=r[V0]>>31;
        /* 80033924 */ r[V1]=r[V0]+r[V1];
        /* 80033928 */ r[V1]=sra(r[V1],1);
        /* 8003392c */ r[V1]=r[V1]<<1;
        /* 80033930 */ r[V0]=r[V0]-r[V1];
        /* 80033934 */ r[A1]=r[V0]+0x1u;
        /* 80033938 */ r[RA]=0x80033940u;r[A2]=r[SP]+0x58u; guest(0x80044fa4u,0x80033940u);
        /* 80033940 */ r[RA]=0x80033948u; guest(0x800bb64cu,0x80033948u);
        /* 80033948 */ r[V1]=0x1b4e0000u;
        /* 8003394c */ r[V1]=r[V1]|0x81b5u;
        /* 80033950 */ mult(r[V0],r[V1]);
        /* 80033954 */ r[A0]=sra(r[V0],31);
        /* 80033958 */ r[T0]=c->hi;
        /* 8003395c */ r[V1]=sra(r[T0],6);
        /* 80033960 */ r[V1]=r[V1]-r[A0];
        /* 80033964 */ r[A0]=r[V1]<<2;
        /* 80033968 */ r[A0]=r[A0]+r[V1];
        /* 8003396c */ r[V1]=r[A0]<<4;
        /* 80033970 */ r[V1]=r[V1]-r[A0];
        /* 80033974 */ r[V1]=r[V1]<<3;
        /* 80033978 */ r[V0]=r[V0]-r[V1];
        /* 8003397c */ r[V0]=r[V0]+0x12cu;
        /* 80033980 */ sh(r[S6]+0x238u,r[V0]); goto L80033a80;
    L80033988:
        n+=5;
        /* 80033988 */ r[V0]=lhu(r[A0]+0x21fcu);
        /* 80033990 */ r[V0]=r[V1]-r[V0];
        /* 80033994 */ sh(r[S6]+0x238u,r[V0]); goto L80033a80;
    L8003399c:
        n+=4;
        /* 8003399c */ r[V0]=0x4000000u;
        /* 800339a0 */ r[V0]=r[V1]&r[V0];
        /* 800339a4 */ {const bool t=r[V0]==0u;r[A0]=0u; if(t) goto L80033a80;}
        n+=8;
        /* 800339ac */ r[A1]=r[S6]+0x4u;
        /* 800339b0 */ r[A3]=r[SP]+0x68u;
        /* 800339b4 */ r[S5]=r[A0];
        /* 800339b8 */ r[A2]=(u32)(s32)(int8_t)lbu(r[S6]+0x2eu);
        /* 800339bc */ r[V0]=r[SP]+0x6cu;
        /* 800339c0 */ r[RA]=0x800339c8u;sw(r[SP]+0x10u,r[V0]); guest(0x8005b85cu,0x800339c8u);
        /* 800339c8 */ r[S1]=r[V0];
    L800339cc:
        n+=9;
        /* 800339cc */ r[RA]=0x800339d4u; guest(0x800bb64cu,0x800339d4u);
        /* 800339d4 */ r[V1]=lw(r[S3]+0x40u);
        /* 800339dc */ r[V1]=lbu(r[V1]);
        /* 800339e4 */ div(r[V0],r[V1]);
        /* 800339e8 */ if(r[V1]!=0u) goto L800339f4;
        n+=1;
    L800339f4:
        n+=3;
        /* 800339f4 */ r[AT]=0xffffffffu;
        /* 800339f8 */ {const bool t=r[V1]!=r[AT];r[AT]=0x80000000u; if(t) goto L80033a0c;}
        n+=2;
        /* 80033a00 */ if(r[V0]!=r[AT]) goto L80033a0c;
        n+=1;
    L80033a0c:
        n+=16;
        /* 80033a0c */ r[S0]=c->hi;
        /* 80033a10 */ r[V0]=lw(r[S3]+0x3cu);
        /* 80033a14 */ r[A3]=r[S0]<<5;
        /* 80033a18 */ r[V0]=r[A3]+r[V0];
        /* 80033a1c */ r[V0]=lw(r[V0]+0x14u);
        /* 80033a24 */ sw(r[SP]+0x58u,r[V0]);
        /* 80033a28 */ r[V0]=lw(r[S3]+0x3cu);
        /* 80033a30 */ r[V0]=r[A3]+r[V0];
        /* 80033a34 */ r[V0]=lw(r[V0]+0x18u);
        /* 80033a3c */ r[V1]=r[V0];
        /* 80033a40 */ r[V0]=slt(r[V1],r[S1]);
        /* 80033a44 */ {const bool t=r[V0]==0u;r[A0]=r[S6]; if(t) goto L80033a50;}
        n+=1;
        /* 80033a4c */ r[V1]=r[S1];
    L80033a50:
        n+=12;
        /* 80033a50 */ r[A1]=0x1u;
        /* 80033a54 */ sw(r[SP]+0x5cu,r[V1]);
        /* 80033a58 */ r[V0]=lw(r[S3]+0x3cu);
        /* 80033a5c */ r[A2]=r[SP]+0x58u;
        /* 80033a60 */ r[V0]=r[A3]+r[V0];
        /* 80033a64 */ r[V0]=lw(r[V0]+0x1cu);
        /* 80033a68 */ r[S5]=r[S5]+r[A1];
        /* 80033a6c */ r[RA]=0x80033a74u;sw(r[SP]+0x60u,r[V0]); guest(0x80044fa4u,0x80033a74u);
        /* 80033a74 */ r[V0]=slti(r[S5],4);
        /* 80033a78 */ if(r[V0]!=0u) goto L800339cc;
    L80033a80:
        n+=1;
        /* 80033a80 */ r[V1]=lhu(r[S3]+0x2cu);
    L80033a84:
        n+=3;
        /* 80033a84 */ r[V0]=0x3du;
        /* 80033a88 */ {const bool t=r[V1]==r[V0];r[V0]=0x385u; if(t) goto L80033aa0;}
        n+=2;
        /* 80033a90 */ {const bool t=r[V1]==r[V0];r[V0]=0x3eu; if(t) goto L80033aa0;}
        n+=2;
        /* 80033a98 */ if(r[V1]!=r[V0]) goto L80033aa8;
    L80033aa0:
        n+=2;
        /* 80033aa0 */ r[RA]=0x80033aa8u;r[A0]=r[S3]; guest(0x800a1f00u,0x80033aa8u);
    L80033aa8:
        n+=5;
        /* 80033aa8 */ sw(r[S3]+0x3cu,0u);
        /* 80033aac */ r[T0]=lw(r[SP]+0x70u);
        /* 80033ab4 */ {const bool t=r[T0]==0u;r[V0]=0x800c0000u; if(t) goto L80033ac8;}
        n+=3;
        /* 80033abc */ r[V0]=lw(r[V0]-0x345cu);
        /* 80033ac4 */ sw(r[S3]+0x5cu,r[V0]);
    L80033ac8:
        n+=12;
        /* 80033ac8 */ r[RA]=lw(r[SP]+0x9cu);
        /* 80033acc */ r[FP]=lw(r[SP]+0x98u);
        /* 80033ad0 */ r[S7]=lw(r[SP]+0x94u);
        /* 80033ad4 */ r[S6]=lw(r[SP]+0x90u);
        /* 80033ad8 */ r[S5]=lw(r[SP]+0x8cu);
        /* 80033adc */ r[S4]=lw(r[SP]+0x88u);
        /* 80033ae0 */ r[S3]=lw(r[SP]+0x84u);
        /* 80033ae4 */ r[S2]=lw(r[SP]+0x80u);
        /* 80033ae8 */ r[S1]=lw(r[SP]+0x7cu);
        /* 80033aec */ r[S0]=lw(r[SP]+0x78u);
        /* 80033af0 */ r[SP]=r[SP]+0xa0u; return;
    }
    // 800292a0-80029438
    void xf() {
        n+=28;
        /* 800292a0 */ r[SP]=r[SP]-0x28u;
        /* 800292a4 */ sw(r[SP]+0x20u,r[S4]);
        /* 800292a8 */ r[S4]=r[A1];
        /* 800292ac */ r[T1]=0x1f800000u;
        /* 800292b0 */ r[T1]=r[T1]|0x320u;
        /* 800292b4 */ sw(r[SP]+0x10u,r[S0]);
        /* 800292b8 */ r[S0]=0x1f800000u;
        /* 800292bc */ r[S0]=r[S0]|0x108u;
        /* 800292c0 */ sw(r[SP]+0x24u,r[RA]);
        /* 800292c4 */ sw(r[SP]+0x1cu,r[S3]);
        /* 800292c8 */ sw(r[SP]+0x18u,r[S2]);
        /* 800292cc */ sw(r[SP]+0x14u,r[S1]);
        /* 800292d0 */ r[V1]=lw(r[S4]+0x14u);
        /* 800292d4 */ r[V0]=lw(r[A0]+0x14u);
        /* 800292d8 */ r[S2]=0x1f800000u;
        /* 800292dc */ r[A2]=r[V1]-r[V0];
        /* 800292e0 */ sw(r[T1]+0x0u,r[A2]);
        /* 800292e4 */ r[V1]=lw(r[S4]+0x18u);
        /* 800292e8 */ r[V0]=lw(r[A0]+0x18u);
        /* 800292ec */ r[S2]=r[S2]|0x148u;
        /* 800292f0 */ r[A1]=r[V1]-r[V0];
        /* 800292f4 */ sw(r[T1]+0x4u,r[A1]);
        /* 800292f8 */ r[V1]=lw(r[S4]+0x1cu);
        /* 800292fc */ r[V0]=lw(r[A0]+0x1cu);
        /* 80029300 */ r[A3]=r[A2];
        /* 80029304 */ r[V1]=r[V1]-r[V0];
        /* 80029308 */ {const bool t=(s32)r[A2]>=0;sw(r[T1]+0x8u,r[V1]); if(t) goto L80029314;}
        n+=1;
        /* 80029310 */ r[A3]=r[A2]+0x7fffu;
    L80029314:
        n+=3;
        /* 80029314 */ r[V0]=r[A1];
        /* 80029318 */ {const bool t=(s32)r[A1]>=0;r[T0]=sra(r[A3],15); if(t) goto L80029324;}
        n+=1;
        /* 80029320 */ r[V0]=r[A1]+0x7fffu;
    L80029324:
        n+=4;
        /* 80029324 */ r[A3]=r[V1];
        /* 80029328 */ r[V0]=sra(r[V0],15);
        /* 8002932c */ {const bool t=(s32)r[V1]>=0;r[T0]=r[T0]|r[V0]; if(t) goto L80029338;}
        n+=1;
        /* 80029334 */ r[A3]=r[V1]+0x7fffu;
    L80029338:
        n+=4;
        /* 80029338 */ r[V0]=sra(r[A3],15);
        /* 8002933c */ r[S1]=r[T0]|r[V0];
        /* 80029340 */ {const bool t=r[S1]==0u;r[V0]=r[A2]>>31; if(t) goto L80029374;}
        n+=11;
        /* 80029348 */ r[V0]=r[A2]+r[V0];
        /* 8002934c */ r[V0]=sra(r[V0],1);
        /* 80029350 */ sw(r[T1]+0x0u,r[V0]);
        /* 80029354 */ r[V0]=r[A1]>>31;
        /* 80029358 */ r[V0]=r[A1]+r[V0];
        /* 8002935c */ r[V0]=sra(r[V0],1);
        /* 80029360 */ sw(r[T1]+0x4u,r[V0]);
        /* 80029364 */ r[V0]=r[V1]>>31;
        /* 80029368 */ r[V0]=r[V1]+r[V0];
        /* 8002936c */ r[V0]=sra(r[V0],1);
        /* 80029370 */ sw(r[T1]+0x8u,r[V0]);
    L80029374:
        n+=9;
        /* 80029374 */ r[S3]=r[A0]+0x20u;
        /* 80029378 */ r[A0]=r[S3];
        /* 8002937c */ r[A1]=0x1f800000u;
        /* 80029380 */ r[A1]=r[A1]|0x320u;
        /* 80029384 */ r[A2]=0x1f800000u;
        /* 80029388 */ r[RA]=0x80029390u;r[A2]=r[A2]|0x108u; alv_call();
        /* 80029390 */ if(r[S1]==0u) goto L800293bc;
        n+=9;
        /* 80029398 */ r[V0]=lw(r[S0]);
        /* 8002939c */ r[V1]=lw(r[S0]+0x8u);
        /* 800293a0 */ r[V0]=r[V0]<<1;
        /* 800293a4 */ sw(r[S0]+0x0u,r[V0]);
        /* 800293a8 */ r[V0]=lw(r[S0]+0x4u);
        /* 800293ac */ r[V1]=r[V1]<<1;
        /* 800293b0 */ sw(r[S0]+0x8u,r[V1]);
        /* 800293b4 */ r[V0]=r[V0]<<1;
        /* 800293b8 */ sw(r[S0]+0x4u,r[V0]);
    L800293bc:
        n+=31;
        /* 800293bc */ r[A0]=r[S4];
        /* 800293c0 */ r[A1]=0x1f800000u;
        /* 800293c4 */ r[V0]=lw(r[S0]);
        /* 800293c8 */ r[V1]=lw(r[S0]+0x4u);
        /* 800293cc */ r[A2]=lw(r[S0]+0x8u);
        /* 800293d0 */ r[A1]=r[A1]|0x1e8u;
        /* 800293d4 */ sw(r[S2]+0x14u,r[V0]);
        /* 800293d8 */ sw(r[S2]+0x18u,r[V1]);
        /* 800293dc */ r[RA]=0x800293e4u;sw(r[S2]+0x1cu,r[A2]); tcopy_call();
        /* 800293e4 */ r[A0]=r[S3];
        /* 800293e8 */ r[A1]=0x1f800000u;
        /* 800293ec */ r[A1]=r[A1]|0x1e8u;
        /* 800293f0 */ r[A2]=0x1f800000u;
        /* 800293f4 */ r[RA]=0x800293fcu;r[A2]=r[A2]|0x148u; mul0_call();
        /* 800293fc */ r[A0]=0x1f800000u;
        /* 80029400 */ r[RA]=0x80029408u;r[A0]=r[A0]|0x148u; set_rot_call();
        /* 80029408 */ r[A0]=0x1f800000u;
        /* 8002940c */ r[RA]=0x80029414u;r[A0]=r[A0]|0x148u; set_trans_call();
        /* 80029414 */ r[V0]=lw(r[S2]+0x1cu);
        /* 80029418 */ r[RA]=lw(r[SP]+0x24u);
        /* 8002941c */ r[S4]=lw(r[SP]+0x20u);
        /* 80029420 */ r[S3]=lw(r[SP]+0x1cu);
        /* 80029424 */ r[S2]=lw(r[SP]+0x18u);
        /* 80029428 */ r[S1]=lw(r[SP]+0x14u);
        /* 8002942c */ r[S0]=lw(r[SP]+0x10u);
        /* 80029430 */ r[SP]=r[SP]+0x28u; return;
    }
    // 80031584-8003177c
    void sphere_t() {
        n+=9;
        /* 80031584 */ r[A2]=r[A0];
        /* 80031588 */ r[T2]=cfc2(7);
        /* 8003158c */ r[T0]=cfc2(5);
        /* 80031590 */ r[T1]=cfc2(6);
        /* 80031594 */ r[T3]=cfc2(26);
        /* 80031598 */ r[V0]=0u-r[A2];
        /* 8003159c */ r[V0]=slt(r[T2],r[V0]);
        /* 800315a0 */ {const bool t=r[V0]==0u;r[V0]=slt(r[T2],r[A2]); if(t) goto L800315b0;}
    L800315a8:
        n+=2;
        /* 800315a8 */ r[V0]=0u; return;
    L800315b0:
        n+=2;
        /* 800315b0 */ {const bool t=r[V0]==0u;mult(r[T0],r[T3]); if(t) goto L800315c0;}
        n+=2;
        /* 800315b8 */ r[V0]=0x1u; return;
    L800315c0:
        n+=6;
        /* 800315c0 */ r[V1]=c->lo;
        /* 800315cc */ div(r[V1],r[T2]);
        /* 800315d0 */ if(r[T2]!=0u) goto L800315dc;
        n+=1;
    L800315dc:
        n+=3;
        /* 800315dc */ r[AT]=0xffffffffu;
        /* 800315e0 */ {const bool t=r[T2]!=r[AT];r[AT]=0x80000000u; if(t) goto L800315f4;}
        n+=2;
        /* 800315e8 */ if(r[V1]!=r[AT]) goto L800315f4;
        n+=1;
    L800315f4:
        n+=10;
        /* 800315f4 */ r[T0]=c->lo;
        /* 80031600 */ mult(r[T1],r[T3]);
        /* 80031604 */ r[V1]=c->lo;
        /* 80031610 */ div(r[V1],r[T2]);
        /* 80031614 */ if(r[T2]!=0u) goto L80031620;
        n+=1;
    L80031620:
        n+=3;
        /* 80031620 */ r[AT]=0xffffffffu;
        /* 80031624 */ {const bool t=r[T2]!=r[AT];r[AT]=0x80000000u; if(t) goto L80031638;}
        n+=2;
        /* 8003162c */ if(r[V1]!=r[AT]) goto L80031638;
        n+=1;
    L80031638:
        n+=21;
        /* 80031638 */ r[T1]=c->lo;
        /* 8003163c */ r[A0]=0x800d0000u;
        /* 80031640 */ r[A0]=r[A0]+0x2210u;
        /* 80031644 */ r[V1]=lh(r[A0]+0x4u);
        /* 8003164c */ mult(r[A2],r[V1]);
        /* 80031650 */ r[V1]=c->lo;
        /* 80031654 */ r[V0]=0x66660000u;
        /* 80031658 */ r[V0]=r[V0]|0x6667u;
        /* 8003165c */ mult(r[V1],r[V0]);
        /* 80031660 */ r[V1]=sra(r[V1],31);
        /* 80031664 */ r[A3]=c->hi;
        /* 80031668 */ r[V0]=sra(r[A3],7);
        /* 8003166c */ r[V0]=r[V0]-r[V1];
        /* 80031670 */ mult(r[V0],r[T3]);
        /* 80031674 */ r[V1]=c->lo;
        /* 80031680 */ div(r[V1],r[T2]);
        /* 80031684 */ if(r[T2]!=0u) goto L80031690;
        n+=1;
    L80031690:
        n+=3;
        /* 80031690 */ r[AT]=0xffffffffu;
        /* 80031694 */ {const bool t=r[T2]!=r[AT];r[AT]=0x80000000u; if(t) goto L800316a8;}
        n+=2;
        /* 8003169c */ if(r[V1]!=r[AT]) goto L800316a8;
        n+=1;
    L800316a8:
        n+=21;
        /* 800316a8 */ r[A3]=c->lo;
        /* 800316ac */ r[V0]=lh(r[A0]+0x6u);
        /* 800316b4 */ mult(r[A2],r[V0]);
        /* 800316b8 */ r[V0]=c->lo;
        /* 800316bc */ r[V1]=0x88880000u;
        /* 800316c0 */ r[V1]=r[V1]|0x8889u;
        /* 800316c4 */ mult(r[V0],r[V1]);
        /* 800316c8 */ r[V1]=c->hi;
        /* 800316cc */ r[V1]=r[V1]+r[V0];
        /* 800316d0 */ r[V1]=sra(r[V1],7);
        /* 800316d4 */ r[V0]=sra(r[V0],31);
        /* 800316d8 */ r[V1]=r[V1]-r[V0];
        /* 800316dc */ mult(r[V1],r[T3]);
        /* 800316e0 */ r[A0]=lh(r[A1]);
        /* 800316e4 */ r[V1]=c->lo;
        /* 800316e8 */ r[V0]=r[A0]-r[A3];
        /* 800316ec */ r[V0]=slt(r[T0],r[V0]);
        /* 800316f0 */ div(r[V1],r[T2]);
        /* 800316f4 */ if(r[T2]!=0u) goto L80031700;
        n+=1;
    L80031700:
        n+=3;
        /* 80031700 */ r[AT]=0xffffffffu;
        /* 80031704 */ {const bool t=r[T2]!=r[AT];r[AT]=0x80000000u; if(t) goto L80031718;}
        n+=2;
        /* 8003170c */ if(r[V1]!=r[AT]) goto L80031718;
        n+=1;
    L80031718:
        n+=3;
        /* 80031718 */ r[A2]=c->lo;
        /* 8003171c */ if(r[V0]!=0u) goto L800315a8;
        n+=7;
        /* 80031724 */ r[V0]=lh(r[A1]+0x4u);
        /* 8003172c */ r[V0]=r[A0]+r[V0];
        /* 80031730 */ r[V0]=r[V0]+r[A3];
        /* 80031734 */ r[V0]=slt(r[V0],r[T0]);
        /* 80031738 */ if(r[V0]!=0u) goto L800315a8;
        n+=6;
        /* 80031740 */ r[V1]=lh(r[A1]+0x2u);
        /* 80031748 */ r[V0]=r[V1]-r[A2];
        /* 8003174c */ r[V0]=slt(r[T1],r[V0]);
        /* 80031750 */ if(r[V0]!=0u) goto L800315a8;
        n+=7;
        /* 80031758 */ r[V0]=lh(r[A1]+0x6u);
        /* 80031760 */ r[V0]=r[V1]+r[V0];
        /* 80031764 */ r[V0]=r[V0]+r[A2];
        /* 80031768 */ r[V0]=slt(r[V0],r[T1]);
        /* 8003176c */ {const bool t=r[V0]!=0u;r[V0]=0x1u; if(t) goto L800315a8;}
        n+=2;
        /* 80031774 */  return;
    }
    // 80033dd8-80033e40
    void bufs() {
        n+=5;
        /* 80033dd8 */ r[SP]=r[SP]-0x18u;
        /* 80033ddc */ r[V0]=slti(r[A0],127);
        /* 80033de0 */ sw(r[SP]+0x14u,r[RA]);
        /* 80033de4 */ {const bool t=r[V0]==0u;sw(r[SP]+0x10u,r[S0]); if(t) goto L80033e10;}
        n+=7;
        /* 80033dec */ r[V0]=0x800d0000u;
        /* 80033df0 */ r[S0]=r[V0]+0x67a8u;
        /* 80033df4 */ r[V0]=0x1f800000u;
        /* 80033df8 */ sw(r[S0]+0x10u,r[V0]);
        /* 80033dfc */ r[V0]=slti(r[A0],85);
        /* 80033e00 */ {const bool t=r[V0]==0u;r[V0]=0x1f800000u; if(t) goto L80033e20;}
        n+=2;
        /* 80033e08 */ r[V0]=r[V0]|0x2a0u; goto L80033e2c;
    L80033e10:
        n+=4;
        /* 80033e10 */ r[RA]=0x80033e18u;r[S0]=0x800d0000u; guest(0x8002b834u,0x80033e18u);
        /* 80033e18 */ r[S0]=r[S0]+0x67a8u;
        /* 80033e1c */ sw(r[S0]+0x10u,r[V0]);
    L80033e20:
        n+=3;
        /* 80033e20 */ r[RA]=0x80033e28u; guest(0x8002b834u,0x80033e28u);
        /* 80033e28 */ r[V0]=r[V0]+0x800u;
    L80033e2c:
        n+=5;
        /* 80033e2c */ sw(r[S0]+0x14u,r[V0]);
        /* 80033e30 */ r[RA]=lw(r[SP]+0x14u);
        /* 80033e34 */ r[S0]=lw(r[SP]+0x10u);
        /* 80033e38 */ r[SP]=r[SP]+0x18u; return;
    }
    // 800b4d2c-800b4d38
    void read_h() {
        n+=3;
        /* 800b4d2c */ r[V0]=cfc2(26);
        /* 800b4d30 */  return;
    }
    // 800b4dd0-800b4dec
    void dpcs() {
        n+=7;
        /* 800b4dd0 */ mtc2(6,lw(r[A0]));
        /* 800b4dd4 */ mtc2(8,r[A1]);
        /* 800b4ddc */ cop2(0x780010u);
        /* 800b4de0 */ sw(r[A2]+0x0u,mfc2(22));
        /* 800b4de4 */  return;
    }
    // 800b41dc-800b42e8
    void mul0() {
        n+=67;
        /* 800b41dc */ r[T0]=lw(r[A0]);
        /* 800b41e0 */ r[T1]=lw(r[A0]+0x4u);
        /* 800b41e4 */ r[T2]=lw(r[A0]+0x8u);
        /* 800b41e8 */ r[T3]=lw(r[A0]+0xcu);
        /* 800b41ec */ r[T4]=lw(r[A0]+0x10u);
        /* 800b41f0 */ ctc2(0,r[T0]);
        /* 800b41f4 */ ctc2(1,r[T1]);
        /* 800b41f8 */ ctc2(2,r[T2]);
        /* 800b41fc */ ctc2(3,r[T3]);
        /* 800b4200 */ ctc2(4,r[T4]);
        /* 800b4204 */ r[T0]=lhu(r[A1]);
        /* 800b4208 */ r[T1]=lw(r[A1]+0x4u);
        /* 800b420c */ r[T2]=lw(r[A1]+0xcu);
        /* 800b4210 */ r[AT]=0xffff0000u;
        /* 800b4214 */ r[T1]=r[T1]&r[AT];
        /* 800b4218 */ r[T0]=r[T0]|r[T1];
        /* 800b421c */ mtc2(0,r[T0]);
        /* 800b4220 */ mtc2(1,r[T2]);
        /* 800b4228 */ cop2(0x486012u);
        /* 800b422c */ r[T0]=lhu(r[A1]+0x2u);
        /* 800b4230 */ r[T1]=lw(r[A1]+0x8u);
        /* 800b4234 */ r[T2]=lh(r[A1]+0xeu);
        /* 800b4238 */ r[T1]=r[T1]<<16;
        /* 800b423c */ r[T0]=r[T0]|r[T1];
        /* 800b4240 */ r[T3]=mfc2(9);
        /* 800b4244 */ r[T4]=mfc2(10);
        /* 800b4248 */ r[T5]=mfc2(11);
        /* 800b424c */ mtc2(0,r[T0]);
        /* 800b4250 */ mtc2(1,r[T2]);
        /* 800b4258 */ cop2(0x486012u);
        /* 800b425c */ r[T0]=lhu(r[A1]+0x4u);
        /* 800b4260 */ r[T1]=lw(r[A1]+0x8u);
        /* 800b4264 */ r[T2]=lw(r[A1]+0x10u);
        /* 800b4268 */ r[AT]=0xffff0000u;
        /* 800b426c */ r[T1]=r[T1]&r[AT];
        /* 800b4270 */ r[T0]=r[T0]|r[T1];
        /* 800b4274 */ r[T6]=mfc2(9);
        /* 800b4278 */ r[T7]=mfc2(10);
        /* 800b427c */ r[T8]=mfc2(11);
        /* 800b4280 */ mtc2(0,r[T0]);
        /* 800b4284 */ mtc2(1,r[T2]);
        /* 800b428c */ cop2(0x486012u);
        /* 800b4290 */ r[T3]=r[T3]&0xffffu;
        /* 800b4294 */ r[T6]=r[T6]<<16;
        /* 800b4298 */ r[T6]=r[T6]|r[T3];
        /* 800b429c */ sw(r[A2]+0x0u,r[T6]);
        /* 800b42a0 */ r[T5]=r[T5]&0xffffu;
        /* 800b42a4 */ r[T8]=r[T8]<<16;
        /* 800b42a8 */ r[T8]=r[T8]|r[T5];
        /* 800b42ac */ sw(r[A2]+0xcu,r[T8]);
        /* 800b42b0 */ r[T0]=mfc2(9);
        /* 800b42b4 */ r[T1]=mfc2(10);
        /* 800b42b8 */ r[T0]=r[T0]&0xffffu;
        /* 800b42bc */ r[T4]=r[T4]<<16;
        /* 800b42c0 */ r[T0]=r[T0]|r[T4];
        /* 800b42c4 */ sw(r[A2]+0x4u,r[T0]);
        /* 800b42c8 */ r[T7]=r[T7]&0xffffu;
        /* 800b42cc */ r[T1]=r[T1]<<16;
        /* 800b42d0 */ r[T1]=r[T1]|r[T7];
        /* 800b42d4 */ sw(r[A2]+0x8u,r[T1]);
        /* 800b42d8 */ sw(r[A2]+0x10u,mfc2(11));
        /* 800b42dc */ r[V0]=r[A2];
        /* 800b42e0 */  return;
    }
    // 800b444c-800b45ac
    void alv() {
        n+=15;
        /* 800b444c */ r[T0]=lw(r[A0]);
        /* 800b4450 */ r[T1]=lw(r[A0]+0x4u);
        /* 800b4454 */ r[T2]=lw(r[A0]+0x8u);
        /* 800b4458 */ r[T3]=lw(r[A0]+0xcu);
        /* 800b445c */ r[T4]=lw(r[A0]+0x10u);
        /* 800b4460 */ ctc2(0,r[T0]);
        /* 800b4464 */ ctc2(1,r[T1]);
        /* 800b4468 */ ctc2(2,r[T2]);
        /* 800b446c */ ctc2(3,r[T3]);
        /* 800b4470 */ ctc2(4,r[T4]);
        /* 800b4474 */ r[T0]=lw(r[A1]);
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
    // 80010d60-80010dc0
    void tcopy() {
        n+=24;
        /* 80010d60 */ r[V1]=0xffff0000u;
        /* 80010d64 */ r[T0]=lw(r[A0]);
        /* 80010d68 */ r[T1]=lw(r[A0]+0x4u);
        /* 80010d6c */ r[T2]=lw(r[A0]+0x8u);
        /* 80010d70 */ r[T3]=lw(r[A0]+0xcu);
        /* 80010d74 */ r[V0]=lw(r[A0]+0x10u);
        /* 80010d78 */ r[T4]=r[T0]&r[V1];
        /* 80010d7c */ r[T0]=r[T0]&0xffffu;
        /* 80010d80 */ r[T5]=r[T2]&r[V1];
        /* 80010d84 */ r[T6]=r[T2]&0xffffu;
        /* 80010d88 */ r[A0]=r[T3]&r[V1];
        /* 80010d8c */ r[A0]=r[A0]|r[T6];
        /* 80010d90 */ r[T3]=r[T3]&0xffffu;
        /* 80010d94 */ r[T4]=r[T3]|r[T4];
        /* 80010d98 */ r[T6]=r[T1]&r[V1];
        /* 80010d9c */ r[T1]=r[T1]&0xffffu;
        /* 80010da0 */ r[T0]=r[T0]|r[T6];
        /* 80010da4 */ r[T1]=r[T5]|r[T1];
        /* 80010da8 */ sw(r[A1]+0x0u,r[T0]);
        /* 80010dac */ sw(r[A1]+0x4u,r[T4]);
        /* 80010db0 */ sw(r[A1]+0x8u,r[A0]);
        /* 80010db4 */ sw(r[A1]+0xcu,r[T1]);
        /* 80010db8 */ sw(r[A1]+0x10u,r[V0]); return;
    }
};

// Every routine the draw native replaces, and the hit test's and pose's
// leaves it reuses (0x8002afe4, 0x800b4c9c, 0x800b4ccc).
constexpr u32 draw_replaced[]={0x80032e78u,0x800292a0u,0x80031584u,0x80033dd8u,0x800b4d2cu,0x800b4dd0u,
                               0x800b41dcu,0x800b444cu,0x80010d60u,0x8002afe4u,0x800b4c9cu,0x800b4cccu};
bool draw_text_ok() {
    for(u32 a:draw_replaced) if(!psx_game_text_native_ok(a)) return false;
    return text_ok();
}
int64_t draw_charge_of(const DrawCtx& x) {
    return (int64_t)draw_cyc_base+(int64_t)draw_cyc_insn_m*x.n/1000;
}
void draw_charge(const DrawCtx& x) {
    const int64_t k=draw_charge_of(x)+x.nested;
    if(k>0) {psx_cyc_batch_flush();psx_advance_cycles((u32)k);}
}

void draw_report() {
    // y = B + I*n (normal equations, 2 x 2)
    const double det=draw_ls[0][0]*draw_ls[1][1]-draw_ls[0][1]*draw_ls[1][0];
    if(std::fabs(det)>1e-9) {
        const double b=(draw_ls[0][2]*draw_ls[1][1]-draw_ls[0][1]*draw_ls[1][2])/det;
        const double i=(draw_ls[0][0]*draw_ls[1][2]-draw_ls[1][0]*draw_ls[0][2])/det;
        std::fprintf(stderr,"[native draw] cycle fit (original less nested calls): %.1f per call + %.3f per instruction\n",b,i);
    }
    if(draw_sum_n>0) std::fprintf(stderr,"[native draw] proportional fit: %.4f cycles per instruction (DNTTK_NATIVE_DRAW_CYC=0,%d)\n",draw_sum_y/draw_sum_n,(int)(1000.0*draw_sum_y/draw_sum_n+0.5));
    if(draw_samples) {
        std::fprintf(stderr,"[native draw] host time per call (check): original %.2f us, native %.2f us\n",draw_ns_orig/1e3/draw_samples,draw_ns_native/1e3/draw_samples);
        std::fprintf(stderr,"[native draw] cycles a call less nested calls: original %.1f, charged %.1f (%+.2f%%)\n",
                     draw_sum_y/draw_samples,draw_sum_charge/draw_samples,draw_sum_y?100.0*(draw_sum_charge-draw_sum_y)/draw_sum_y:0.0);
    }
    std::fprintf(stderr,"[native draw] calls %llu (declined on a wrapped CPU %llu, nested guest calls %llu), checks %llu: exact %llu, diverged %llu, skipped (interrupt) %llu, cycle outliers %llu\n",
                 (unsigned long long)draw_calls,(unsigned long long)draw_wrapped,(unsigned long long)draw_guest_calls,(unsigned long long)draw_checks,
                 (unsigned long long)draw_exact,(unsigned long long)draw_diverged,(unsigned long long)draw_skipped,(unsigned long long)draw_outliers);
    std::fprintf(stderr,"[native draw] GPU packet words compared %llu\n",(unsigned long long)draw_packet_words);
    std::fprintf(stderr,"[native draw] stand-in rest poses: %llu reused, %llu built\n",(unsigned long long)stand_in_pose_hits,(unsigned long long)stand_in_pose_builds);
}

// Cycles the nested guest calls charged inside one native call (they charge
// themselves; the fit subtracts them through the clock read around the call).
// Run the original, then the native from the same state; compare; keep the original.
int draw_checked(CPUState* c) {
    ++draw_checks;
    const u32 ret=c->gpr[RA];
    const CPUState c0=*c;
    static Image before,orig,mine;
    take(before);
    // The near clip's host packet cursor is host state the image does not
    // hold: both runs must place their packets at the same addresses.
    const u32 cursor=near_clip_packet_cursor();
    const uint64_t e0=exceptions(),k0=cycles_now();
    const auto h0=std::chrono::steady_clock::now();
    draw_in_check=true;
    psx_mod_host_call_begin();
    psx_dispatch_call(c,0x80032e78u,ret);
    psx_mod_host_call_end();
    draw_in_check=false;
    const auto h1=std::chrono::steady_clock::now();
    const uint64_t k1=cycles_now();
    if(exceptions()!=e0) {++draw_skipped;c->pc=ret;return 1;}
    const CPUState c1=*c;
    take(orig);
    static std::vector<u32> pk_orig,pk_mine;
    const u32 cursor_orig=near_clip_packet_cursor();
    near_clip_packet_words(cursor,cursor_orig,pk_orig);
    put(before);
    near_clip_set_packet_cursor(cursor);
    std::memcpy(c->gpr,c0.gpr,sizeof c->gpr);c->hi=c0.hi;c->lo=c0.lo;
    std::memcpy(c->gte_data,c0.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c0.gte_ctrl,sizeof c->gte_ctrl);
    const uint64_t k2=cycles_now();
    const auto h2=std::chrono::steady_clock::now();
    DrawCtx x;x.c=c;x.r=c->gpr;
    const uint64_t kg0=cycles_now();
    x.entry(0x80032e78u);
    x.draw();
    const uint64_t kg1=cycles_now();   // the native's own nested guest calls and hooks advanced the clock
    const auto h3=std::chrono::steady_clock::now();
    const uint64_t k3=cycles_now();
    if(draw_fault) {const u32 a=c0.gpr[A1]+0x240u;sw(a,lw(a)^1u);}
    const uint64_t e1=exceptions();
    take(mine);
    char what[200];
    hit_diff(c,c1,mine,orig,c0.gpr[SP],what,sizeof what);
    // The GPU packets the near clip wrote for this draw, word for word.
    if(!*what) {
        const u32 cursor_mine=near_clip_packet_cursor();
        near_clip_packet_words(cursor,cursor_mine,pk_mine);
        if(cursor_mine!=cursor_orig) std::snprintf(what,sizeof what,"packet bytes %u vs %u",cursor_mine-cursor,cursor_orig-cursor);
        else for(size_t i=0;i<pk_mine.size() && !*what;++i) if(pk_mine[i]!=pk_orig[i]) std::snprintf(what,sizeof what,"packet word %zu %08X vs %08X",i,pk_mine[i],pk_orig[i]);
        draw_packet_words+=pk_mine.size();
    }
    if(e1!=e0) ++draw_skipped;
    else if(*what) {
        ++draw_diverged;
        if(draw_diverged<=20) std::fprintf(stderr,"[native draw] divergence (actor %08X, ra %08X, %u instructions): %s\n",c0.gpr[A1],ret,x.n,what);
    } else {
        ++draw_exact;
        const int64_t d0=(int64_t)(k1-k0),d1=(int64_t)(k3-k2),nested_guest=(int64_t)(kg1-kg0);
        if(d0<0 || d1<0 || d0>4000000 || d1>4000000) ++draw_outliers;
        else {
            draw_ns_orig+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(h1-h0).count();
            draw_ns_native+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(h3-h2).count();
            ++draw_samples;
            // The original's own cycles: its whole call less what the native's
            // nested guest calls and the pose charged for the same work.
            const double f[2]={1.0,(double)x.n},y=(double)d0-(double)nested_guest-(double)x.nested;
            for(int a=0;a<2;++a) {for(int k=0;k<2;++k) draw_ls[a][k]+=f[a]*f[k];draw_ls[a][2]+=f[a]*y;}
            draw_sum_y+=y;draw_sum_n+=(double)x.n;draw_sum_charge+=(double)draw_charge_of(x);
        }
    }
    put(orig);
    std::memcpy(c->gpr,c1.gpr,sizeof c->gpr);c->hi=c1.hi;c->lo=c1.lo;
    std::memcpy(c->gte_data,c1.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c1.gte_ctrl,sizeof c->gte_ctrl);
    c->pc=ret;
    if(draw_checks%2000==0) draw_report();
    return 1;
}

int native_draw(CPUState* c,u32) {
    if(draw_in_check || hit_in_check || in_check) return 0;
    if(c->write_word!=psx_write_word || c->write_half!=psx_write_half || c->write_byte!=psx_write_byte) {++draw_wrapped;return 0;}
    if(!draw_text_ok()) return 0;
    ++draw_calls;
    if(draw_check_on && draw_calls%draw_check_every==0) return draw_checked(c);
    const auto t0=draw_time_on ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    const u32 ret=c->gpr[RA];
    if(draw_run_orig) {   // DNTTK_NATIVE_DRAW=orig: the original through this entry (timing A/B)
        draw_in_check=true;psx_mod_host_call_begin();psx_dispatch_call(c,0x80032e78u,ret);psx_mod_host_call_end();draw_in_check=false;
    } else {
        DrawCtx x;x.c=c;x.r=c->gpr;
        x.entry(0x80032e78u);
        x.draw();
        draw_charge(x);
    }
    c->pc=ret;
    if(draw_time_on) {
        draw_t_ns+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count();
        if(++draw_t_calls%5000==0) std::fprintf(stderr,"[native draw] %s: %.2f us a call over %llu calls\n",draw_run_orig?"original":"native",draw_t_ns/1e3/draw_t_calls,(unsigned long long)draw_t_calls);
    }
    return 1;
}
