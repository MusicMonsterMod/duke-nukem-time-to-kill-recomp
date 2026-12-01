// D17BF8C: the class 6 enemy controller 0x80065040 (EXE; ground shooters 26,
// 57, 95, 634, 635, 1044), ported instruction by instruction
// (analysis/d17bf12/xlate.py) with every callee kept as a nested guest call.
// Included by native_pose.cpp after native_draw.inc, on the hit test's HitCtx.
//
// Step 1 (this file): the exact shell, the measuring tool for the horde brain.
// A fight is limited by the emulated CPU budget at CPU SPEED 150% (note 589
// section 5): the controller is about 69,000 emulated cycles per awake enemy
// per update. The shell runs the controller's own glue natively and each part
// as the game's code, so it is exact by construction; it charges the glue's
// instructions at the actor renderer's measured rate, and each nested call
// charges itself. Modernized only; Vanilla never registers it.
//   DNTTK_NATIVE_CTL=1           on (developer; off by default)
//   DNTTK_NATIVE_CTL_PROFILE=1   emulated cycles per callee, logged every 120 flips
struct CtlCtx : HitCtx {
    // Emulated cycles of each nested call (by its return address), for the profile.
    void guest(u32 target,u32 ret);
    void ctl() {
        n+=22;
        /* 80065040 */ r[SP]=r[SP]-0x40u;
        /* 80065044 */ sw(r[SP]+0x28u,r[S2]);
        /* 80065048 */ r[S2]=r[A0];
        /* 8006504c */ r[V0]=0x800d0000u;
        /* 80065050 */ sw(r[SP]+0x24u,r[S1]);
        /* 80065054 */ r[S1]=r[V0]+0x719cu;
        /* 80065058 */ sw(r[SP]+0x38u,r[RA]);
        /* 8006505c */ sw(r[SP]+0x34u,r[S5]);
        /* 80065060 */ sw(r[SP]+0x30u,r[S4]);
        /* 80065064 */ sw(r[SP]+0x2cu,r[S3]);
        /* 80065068 */ sw(r[SP]+0x20u,r[S0]);
        /* 8006506c */ r[A0]=lh(r[S2]+0x4u);
        /* 80065070 */ r[A1]=lh(r[S2]+0xcu);
        /* 80065074 */ r[A2]=lh(r[V0]+0x719cu);
        /* 80065078 */ r[A3]=lh(r[S1]+0x8u);
        /* 8006507c */ r[RA]=0x80065084u;r[S5]=r[S2]; guest(0x80029c74u,0x80065084u);
        /* 80065084 */ r[V1]=lhu(r[S2]+0x2cu);
        /* 80065088 */ sw(r[S2]+0x1f0u,r[V0]);
        /* 8006508c */ r[V0]=0x414u;
        /* 80065090 */ if(r[V1]!=r[V0]) goto L800650ac;
        n+=5;
        /* 80065098 */ r[RA]=0x800650a0u;r[A0]=r[S2]; guest(0x80064fa8u,0x800650a0u);
        /* 800650a0 */ r[V0]=r[V0]&0xffffu;
        /* 800650a4 */ if(r[V0]!=0u) goto L800653fc;
    L800650ac:
        n+=11;
        /* 800650ac */ r[RA]=0x800650b4u;r[A0]=r[S2]; guest(0x80099ab4u,0x800650b4u);
        /* 800650b4 */ r[RA]=0x800650bcu;r[A0]=r[S2]; guest(0x80077c00u,0x800650bcu);
        /* 800650bc */ r[V1]=0x800c0000u;
        /* 800650c0 */ r[V0]=lw(r[V1]+0x27bcu);
        /* 800650c4 */ r[S0]=0u;
        /* 800650c8 */ sw(r[S2]+0x120u,0u);
        /* 800650cc */ sw(r[S2]+0x140u,0u);
        /* 800650d0 */ {const bool t=(s32)r[V0]<=0;sw(r[S2]+0x160u,0u); if(t) goto L80065100;}
        n+=2;
        /* 800650d8 */ r[S3]=r[V1];
        /* 800650dc */ r[S1]=r[S1]-0x4u;
    L800650e0:
        n+=8;
        /* 800650e0 */ r[A0]=r[S2];
        /* 800650e4 */ r[RA]=0x800650ecu;r[A1]=r[S1]; guest(0x80058640u,0x800650ecu);
        /* 800650ec */ r[V0]=lw(r[S3]+0x27bcu);
        /* 800650f0 */ r[S0]=r[S0]+0x1u;
        /* 800650f4 */ r[V0]=slt(r[S0],r[V0]);
        /* 800650f8 */ {const bool t=r[V0]!=0u;r[S1]=r[S1]+0x8a4u; if(t) goto L800650e0;}
    L80065100:
        n+=5;
        /* 80065100 */ r[V0]=lw(r[S5]);
        /* 80065104 */ r[V1]=0x20000000u;
        /* 80065108 */ r[V0]=r[V0]&r[V1];
        /* 8006510c */ {const bool t=r[V0]==0u;r[V1]=0x800c0000u; if(t) goto L80065134;}
        n+=7;
        /* 80065114 */ r[RA]=0x8006511cu;r[A0]=r[S5]; guest(0x800996f4u,0x8006511cu);
        /* 8006511c */ r[V0]=lbu(r[S5]+0x35u);
        /* 80065124 */ r[V0]=(u32)(r[V0]<0x3u);
        /* 80065128 */ {const bool t=r[V0]!=0u;r[A0]=r[S2]; if(t) goto L8006539c;}
        n+=1;
        /* 80065130 */ r[V1]=0x800c0000u;
    L80065134:
        n+=12;
        /* 80065134 */ r[V0]=lhu(r[S2]+0x254u);
        /* 80065138 */ r[V1]=lhu(r[V1]+0x3d14u);
        /* 8006513c */ r[A0]=r[S2];
        /* 80065140 */ r[V0]=r[V0]+r[V1];
        /* 80065144 */ sh(r[S2]+0xb2u,r[V0]);
        /* 80065148 */ r[RA]=0x80065150u;sh(r[S2]+0xb0u,r[V0]); guest(0x80064e4cu,0x80065150u);
        /* 80065150 */ r[V0]=lw(r[S5]);
        /* 80065154 */ r[V1]=0x20000u;
        /* 80065158 */ r[V0]=r[V0]&r[V1];
        /* 8006515c */ {const bool t=r[V0]==0u;r[V0]=0x800d0000u; if(t) goto L800651f8;}
        n+=17;
        /* 80065164 */ r[V1]=lw(r[V0]+0x21fcu);
        /* 8006516c */ r[V0]=r[V1]<<1;
        /* 80065170 */ r[V0]=r[V0]+r[V1];
        /* 80065174 */ r[V0]=r[V0]<<5;
        /* 80065178 */ r[V0]=r[V0]-r[V1];
        /* 8006517c */ r[V0]=r[V0]<<2;
        /* 80065180 */ r[V0]=r[V0]-r[V1];
        /* 80065184 */ r[V0]=r[V0]<<2;
        /* 80065188 */ r[V0]=r[V0]+r[V1];
        /* 8006518c */ r[V1]=r[V0]<<3;
        /* 80065190 */ r[V0]=r[V0]+r[V1];
        /* 80065194 */ r[V1]=lw(r[S2]+0x214u);
        /* 80065198 */ r[S0]=sra(r[V0],12);
        /* 8006519c */ r[V0]=slt(r[S0],r[V1]);
        /* 800651a0 */ {const bool t=r[V0]!=0u;r[V0]=r[V1]-r[S0]; if(t) goto L800651cc;}
        n+=9;
        /* 800651a8 */ r[V0]=0xfffd0000u;
        /* 800651ac */ r[V0]=r[V0]|0xffffu;
        /* 800651b0 */ sw(r[S2]+0x214u,0u);
        /* 800651b4 */ r[V1]=lw(r[S5]);
        /* 800651b8 */ r[A0]=0u-0x2001u;
        /* 800651bc */ r[V1]=r[V1]&r[A0];
        /* 800651c0 */ r[V1]=r[V1]&r[V0];
        /* 800651c4 */ sw(r[S5]+0x0u,r[V1]); goto L80065398;
    L800651cc:
        n+=6;
        /* 800651cc */ sw(r[S2]+0x214u,r[V0]);
        /* 800651d0 */ r[V1]=lw(r[S5]);
        /* 800651d8 */ r[V0]=r[V1]&0x2000u;
        /* 800651dc */ {const bool t=r[V0]!=0u;r[A0]=r[S2]; if(t) goto L8006539c;}
        n+=5;
        /* 800651e4 */ r[V0]=r[V1]|0x2000u;
        /* 800651e8 */ sw(r[S5]+0x0u,r[V0]);
        /* 800651ec */ r[V0]=0xffu;
        /* 800651f0 */ sb(r[S5]+0x1bu,r[V0]); goto L8006539c;
    L800651f8:
        n+=19;
        /* 800651f8 */ r[A0]=0x1b4e0000u;
        /* 800651fc */ r[V0]=0x800c0000u;
        /* 80065200 */ r[V1]=lw(r[V0]+0x4f0cu);
        /* 80065204 */ r[A0]=r[A0]|0x81b5u;
        /* 80065208 */ r[V1]=r[V1]<<12;
        /* 8006520c */ mult(r[V1],r[A0]);
        /* 80065210 */ r[V0]=0x800d0000u;
        /* 80065214 */ r[V0]=lw(r[V0]+0x21fcu);
        /* 80065218 */ r[V1]=sra(r[V1],31);
        /* 8006521c */ r[T0]=c->hi;
        /* 80065220 */ r[A0]=sra(r[T0],5);
        /* 80065224 */ r[A0]=r[A0]-r[V1];
        /* 80065228 */ mult(r[A0],r[V0]);
        /* 8006522c */ r[V1]=lw(r[S2]+0x218u);
        /* 80065230 */ r[T0]=c->lo;
        /* 80065234 */ r[V0]=sra(r[T0],12);
        /* 80065238 */ r[V1]=r[V1]-r[V0];
        /* 8006523c */ if((s32)r[V1]>=0) goto L80065248;
        n+=1;
        /* 80065244 */ r[V1]=0u;
    L80065248:
        n+=30;
        /* 80065248 */ r[A0]=r[S2];
        /* 8006524c */ r[RA]=0x80065254u;sw(r[S2]+0x218u,r[V1]); guest(0x80073ab4u,0x80065254u);
        /* 80065254 */ r[RA]=0x8006525cu;r[A0]=r[S2]; guest(0x80066130u,0x8006525cu);
        /* 8006525c */ r[A0]=r[S2];
        /* 80065260 */ r[A1]=0x800c0000u;
        /* 80065264 */ r[V0]=lw(r[S2]+0x4u);
        /* 80065268 */ r[V1]=lw(r[S2]+0x8u);
        /* 8006526c */ r[A2]=lw(r[S2]+0xcu);
        /* 80065270 */ r[A1]=r[A1]+0x38fcu;
        /* 80065274 */ sw(r[S2]+0x248u,r[V0]);
        /* 80065278 */ sw(r[S2]+0x24cu,r[V1]);
        /* 8006527c */ r[RA]=0x80065284u;sw(r[S2]+0x250u,r[A2]); guest(0x8005a210u,0x80065284u);
        /* 80065284 */ r[RA]=0x8006528cu;r[A0]=r[S2]; guest(0x80064f58u,0x8006528cu);
        /* 8006528c */ r[S3]=r[S2]+0x4u;
        /* 80065290 */ r[A0]=r[S3];
        /* 80065294 */ r[S1]=r[S2]+0x208u;
        /* 80065298 */ r[A1]=r[S1];
        /* 8006529c */ r[S0]=r[S2]+0x204u;
        /* 800652a0 */ r[A2]=r[S0];
        /* 800652a4 */ r[S4]=r[S2]+0x48u;
        /* 800652a8 */ r[RA]=0x800652b0u;r[A3]=r[S4]; guest(0x8005d358u,0x800652b0u);
        /* 800652b0 */ r[V0]=lw(r[S2]+0x48u);
        /* 800652b8 */ {const bool t=r[V0]!=0u;r[A0]=r[S3]; if(t) goto L800652e8;}
        n+=10;
        /* 800652c0 */ r[A1]=r[S1];
        /* 800652c4 */ r[A2]=r[S0];
        /* 800652c8 */ r[V0]=lw(r[S2]+0x248u);
        /* 800652cc */ r[V1]=lw(r[S2]+0x24cu);
        /* 800652d0 */ r[T0]=lw(r[S2]+0x250u);
        /* 800652d4 */ r[A3]=r[S4];
        /* 800652d8 */ sw(r[S2]+0x4u,r[V0]);
        /* 800652dc */ sw(r[S2]+0x8u,r[V1]);
        /* 800652e0 */ r[RA]=0x800652e8u;sw(r[S2]+0xcu,r[T0]); guest(0x8005d358u,0x800652e8u);
    L800652e8:
        n+=5;
        /* 800652e8 */ r[V0]=lw(r[S2]);
        /* 800652f0 */ r[V0]=r[V0]&0x80u;
        /* 800652f4 */ if(r[V0]==0u) goto L8006530c;
        n+=4;
        /* 800652fc */ r[RA]=0x80065304u;r[A0]=r[S2]; guest(0x8007f6f4u,0x80065304u);
        /* 80065304 */  goto L80065318;
    L8006530c:
        n+=3;
        /* 8006530c */ r[V0]=lw(r[S2]+0x204u);
        /* 80065314 */ sw(r[S2]+0x1c8u,r[V0]);
    L80065318:
        n+=15;
        /* 80065318 */ r[V1]=(u32)(s32)(int8_t)lbu(r[S2]+0x2eu);
        /* 8006531c */ r[A0]=0x800e0000u;
        /* 80065320 */ r[V0]=r[V1]<<1;
        /* 80065324 */ r[V0]=r[V0]+r[V1];
        /* 80065328 */ r[V0]=r[V0]<<2;
        /* 8006532c */ r[V0]=r[V0]-r[V1];
        /* 80065330 */ r[V0]=r[V0]<<3;
        /* 80065334 */ r[V1]=lw(r[A0]-0x5bacu);
        /* 80065338 */ r[A0]=lw(r[S2]+0x208u);
        /* 8006533c */ r[A1]=r[V0]+r[V1];
        /* 80065340 */ r[V1]=lw(r[A1]+0x14u);
        /* 80065348 */ r[V0]=slt(r[A0],r[V1]);
        /* 8006534c */ if(r[V0]!=0u) goto L80065370;
        n+=6;
        /* 80065354 */ r[V0]=lw(r[A1]+0x24u);
        /* 8006535c */ r[V1]=r[V0];
        /* 80065360 */ r[V0]=slt(r[V1],r[A0]);
        /* 80065364 */ if(r[V0]!=0u) goto L80065370;
        n+=1;
        /* 8006536c */ r[V1]=r[A0];
    L80065370:
        n+=10;
        /* 80065370 */ r[A0]=r[S5];
        /* 80065374 */ sw(r[S2]+0x208u,r[V1]);
        /* 80065378 */ r[V0]=lw(r[A0]+0x48u);
        /* 8006537c */ r[V1]=lbu(r[A0]+0x1bu);
        /* 80065380 */ r[V0]=lbu(r[V0]+0x5u);
        /* 80065384 */ r[A1]=r[A0]+0x4u;
        /* 80065388 */ r[V1]=r[V1]+r[V0];
        /* 8006538c */ r[V1]=sra(r[V1],1);
        /* 80065390 */ r[RA]=0x80065398u;sb(r[A0]+0x1bu,r[V1]); guest(0x80095d9cu,0x80065398u);
    L80065398:
        n+=1;
        /* 80065398 */ r[A0]=r[S2];
    L8006539c:
        n+=8;
        /* 8006539c */ r[A1]=0x800c0000u;
        /* 800653a0 */ r[RA]=0x800653a8u;r[A1]=r[A1]+0x6060u; guest(0x800a87ccu,0x800653a8u);
        /* 800653a8 */ r[V1]=lbu(r[S2]+0x2a6u);
        /* 800653ac */ r[V0]=lbu(r[S2]+0x2a7u);
        /* 800653b4 */ {const bool t=r[V1]==r[V0];r[A0]=0u; if(t) goto L800653c8;}
        n+=3;
        /* 800653bc */ r[RA]=0x800653c4u;r[A0]=r[S2]; guest(0x80064d08u,0x800653c4u);
        /* 800653c4 */ r[A0]=0u;
    L800653c8:
        n+=13;
        /* 800653c8 */ r[A1]=r[S2]+0x4u;
        /* 800653cc */ r[A3]=r[SP]+0x18u;
        /* 800653d0 */ r[A2]=(u32)(s32)(int8_t)lbu(r[S2]+0x2eu);
        /* 800653d4 */ r[V0]=r[SP]+0x1cu;
        /* 800653d8 */ r[RA]=0x800653e0u;sw(r[SP]+0x10u,r[V0]); guest(0x8005b85cu,0x800653e0u);
        /* 800653e0 */ r[A0]=r[S2];
        /* 800653e4 */ r[RA]=0x800653ecu;sw(r[S2]+0x244u,r[V0]); guest(0x80077c9cu,0x800653ecu);
        /* 800653ec */ r[V0]=lhu(r[S2]+0x224u);
        /* 800653f4 */ r[V0]=r[V0]&0xfffdu;
        /* 800653f8 */ sh(r[S2]+0x224u,r[V0]);
    L800653fc:
        n+=9;
        /* 800653fc */ r[RA]=lw(r[SP]+0x38u);
        /* 80065400 */ r[S5]=lw(r[SP]+0x34u);
        /* 80065404 */ r[S4]=lw(r[SP]+0x30u);
        /* 80065408 */ r[S3]=lw(r[SP]+0x2cu);
        /* 8006540c */ r[S2]=lw(r[SP]+0x28u);
        /* 80065410 */ r[S1]=lw(r[SP]+0x24u);
        /* 80065414 */ r[S0]=lw(r[SP]+0x20u);
        /* 80065418 */ r[SP]=r[SP]+0x40u; return;
    }
};
bool ctl_profile_on=false;uint64_t ctl_calls=0,ctl_wrapped=0;
struct CtlPart {u32 target=0;double cycles=0;uint64_t calls=0;};
std::unordered_map<u32,CtlPart> ctl_parts;double ctl_glue_n=0;
inline uint64_t ctl_clock() {psx_cyc_batch_flush();return psx_cycle_count+g_psx_overclock_rewound;}
void CtlCtx::guest(u32 target,u32 ret) {
    if(!ctl_profile_on) {Ctx::guest(target,ret);return;}
    const uint64_t t0=ctl_clock();Ctx::guest(target,ret);
    CtlPart& p=ctl_parts[ret];p.target=target;p.cycles+=(double)(ctl_clock()-t0);++p.calls;
}

// The animation runner 0x8005a210 when the controller shell calls it (return
// 0x80065284), ported the same way, for the profile only
// (DNTTK_NATIVE_CTL_PROFILE=1): its parts, the clip handlers called through
// the per-frame table included, by call site and target.
std::map<std::pair<u32,u32>,CtlPart> anim_parts;uint64_t anim_calls=0;
struct AnimCtx : HitCtx {
    void guest(u32 target,u32 ret) {
        const uint64_t t0=ctl_clock();Ctx::guest(target,ret);
        CtlPart& p=anim_parts[{ret,target}];p.target=target;p.cycles+=(double)(ctl_clock()-t0);++p.calls;
    }
    void anim() {
        n+=21;
        /* 8005a210 */ r[SP]=r[SP]-0x40u;
        /* 8005a214 */ sw(r[SP]+0x1cu,r[S1]);
        /* 8005a218 */ r[S1]=r[A0];
        /* 8005a21c */ sw(r[SP]+0x34u,r[S7]);
        /* 8005a220 */ r[S7]=r[A1];
        /* 8005a224 */ sw(r[SP]+0x38u,r[FP]);
        /* 8005a228 */ r[FP]=0u;
        /* 8005a22c */ sw(r[SP]+0x20u,r[S2]);
        /* 8005a230 */ r[S2]=r[S1]+0x60u;
        /* 8005a234 */ sw(r[SP]+0x24u,r[S3]);
        /* 8005a238 */ r[S3]=r[S1]+0x74u;
        /* 8005a23c */ sw(r[SP]+0x2cu,r[S5]);
        /* 8005a240 */ r[S5]=r[S1]+0x88u;
        /* 8005a244 */ sw(r[SP]+0x30u,r[S6]);
        /* 8005a248 */ sw(r[SP]+0x3cu,r[RA]);
        /* 8005a24c */ sw(r[SP]+0x28u,r[S4]);
        /* 8005a250 */ sw(r[SP]+0x18u,r[S0]);
        /* 8005a254 */ r[V1]=lhu(r[S1]+0x2cu);
        /* 8005a258 */ r[V0]=0x20u;
        /* 8005a25c */ {const bool t=r[V1]==r[V0];r[S6]=r[S1]+0x9cu; if(t) goto L8005a274;}
        n+=4;
        /* 8005a264 */ r[RA]=0x8005a26cu; guest(0x80098a6cu,0x8005a26cu);
        /* 8005a26c */ if(r[V0]==0u) goto L8005a278;
    L8005a274:
        n+=1;
        /* 8005a274 */ r[FP]=0x1u;
    L8005a278:
        n+=4;
        /* 8005a278 */ r[V1]=lh(r[S2]);
        /* 8005a27c */ r[V0]=0xffffffffu;
        /* 8005a280 */ {const bool t=r[V1]!=r[V0];r[V0]=0x800d0000u; if(t) goto L8005a290;}
        n+=2;
        /* 8005a288 */ sh(r[SP]+0x10u,0u); goto L8005a2b8;
    L8005a290:
        n+=7;
        /* 8005a290 */ r[V1]=lhu(r[S1]+0xb0u);
        /* 8005a294 */ r[V0]=lw(r[V0]+0x21fcu);
        /* 8005a29c */ mult(r[V0],r[V1]);
        /* 8005a2a0 */ r[V0]=c->lo;
        /* 8005a2a4 */ if((s32)r[V0]>=0) goto L8005a2b0;
        n+=1;
        /* 8005a2ac */ r[V0]=r[V0]+0xfffu;
    L8005a2b0:
        n+=2;
        /* 8005a2b0 */ r[V0]=sra(r[V0],12);
        /* 8005a2b4 */ sh(r[SP]+0x10u,r[V0]);
    L8005a2b8:
        n+=4;
        /* 8005a2b8 */ r[V1]=lh(r[S3]);
        /* 8005a2bc */ r[V0]=0xffffffffu;
        /* 8005a2c0 */ {const bool t=r[V1]!=r[V0];r[V0]=0x800d0000u; if(t) goto L8005a2d0;}
        n+=2;
        /* 8005a2c8 */ sh(r[SP]+0x12u,0u); goto L8005a2f8;
    L8005a2d0:
        n+=7;
        /* 8005a2d0 */ r[V1]=lhu(r[S1]+0xb0u);
        /* 8005a2d4 */ r[V0]=lw(r[V0]+0x21fcu);
        /* 8005a2dc */ mult(r[V0],r[V1]);
        /* 8005a2e0 */ r[V0]=c->lo;
        /* 8005a2e4 */ if((s32)r[V0]>=0) goto L8005a2f0;
        n+=1;
        /* 8005a2ec */ r[V0]=r[V0]+0xfffu;
    L8005a2f0:
        n+=2;
        /* 8005a2f0 */ r[V0]=sra(r[V0],12);
        /* 8005a2f4 */ sh(r[SP]+0x12u,r[V0]);
    L8005a2f8:
        n+=4;
        /* 8005a2f8 */ r[V1]=lh(r[S5]);
        /* 8005a2fc */ r[V0]=0xffffffffu;
        /* 8005a300 */ {const bool t=r[V1]!=r[V0];r[V0]=0x800d0000u; if(t) goto L8005a310;}
        n+=2;
        /* 8005a308 */ sh(r[SP]+0x14u,0u); goto L8005a338;
    L8005a310:
        n+=7;
        /* 8005a310 */ r[V1]=lhu(r[S1]+0xb0u);
        /* 8005a314 */ r[V0]=lw(r[V0]+0x21fcu);
        /* 8005a31c */ mult(r[V0],r[V1]);
        /* 8005a320 */ r[V0]=c->lo;
        /* 8005a324 */ if((s32)r[V0]>=0) goto L8005a330;
        n+=1;
        /* 8005a32c */ r[V0]=r[V0]+0xfffu;
    L8005a330:
        n+=2;
        /* 8005a330 */ r[V0]=sra(r[V0],12);
        /* 8005a334 */ sh(r[SP]+0x14u,r[V0]);
    L8005a338:
        n+=4;
        /* 8005a338 */ r[V1]=lh(r[S6]);
        /* 8005a33c */ r[V0]=0xffffffffu;
        /* 8005a340 */ {const bool t=r[V1]!=r[V0];r[V0]=0x800d0000u; if(t) goto L8005a350;}
        n+=2;
        /* 8005a348 */ sh(r[SP]+0x16u,0u); goto L8005a7fc;
    L8005a350:
        n+=7;
        /* 8005a350 */ r[V1]=lhu(r[S1]+0xb0u);
        /* 8005a354 */ r[V0]=lw(r[V0]+0x21fcu);
        /* 8005a35c */ mult(r[V0],r[V1]);
        /* 8005a360 */ r[V0]=c->lo;
        /* 8005a364 */ if((s32)r[V0]>=0) goto L8005a370;
        n+=1;
        /* 8005a36c */ r[V0]=r[V0]+0xfffu;
    L8005a370:
        n+=3;
        /* 8005a370 */ r[V0]=sra(r[V0],12);
        /* 8005a374 */ sh(r[SP]+0x16u,r[V0]); goto L8005a7fc;
    L8005a37c:
        n+=5;
        /* 8005a37c */ sh(r[S1]+0xb8u,0u);
        /* 8005a380 */ r[V0]=lh(r[S2]+0x8u);
        /* 8005a388 */ if(r[V0]!=0u) goto L8005a3b0;
        n+=8;
        /* 8005a390 */ r[V0]=lw(r[S7]);
        /* 8005a398 */ {const u32 t=r[V0];r[RA]=0x8005a3a0u;r[A0]=r[S1]; guest(t,0x8005a3a0u);}
        /* 8005a3a0 */ r[A0]=r[S2];
        /* 8005a3a4 */ r[A1]=r[S1];
        /* 8005a3a8 */ r[RA]=0x8005a3b0u;r[A2]=0u; guest(0x800593b4u,0x8005a3b0u);
    L8005a3b0:
        n+=4;
        /* 8005a3b0 */ r[V0]=lh(r[SP]+0x10u);
        /* 8005a3b8 */ {const bool t=r[V0]==0u;r[A0]=r[S2]; if(t) goto L8005a528;}
        n+=14;
        /* 8005a3c0 */ r[A1]=r[S1];
        /* 8005a3c4 */ r[A2]=r[SP]+0x10u;
        /* 8005a3c8 */ r[S0]=lhu(r[S2]+0x2u);
        /* 8005a3cc */ r[RA]=0x8005a3d4u;r[A3]=0u; guest(0x80059db0u,0x8005a3d4u);
        /* 8005a3d4 */ r[A0]=r[S2];
        /* 8005a3d8 */ r[A1]=r[S1];
        /* 8005a3dc */ r[A2]=r[S0]<<16;
        /* 8005a3e0 */ r[RA]=0x8005a3e8u;r[A2]=sra(r[A2],16); guest(0x800598f0u,0x8005a3e8u);
        /* 8005a3e8 */ r[V1]=lh(r[S2]+0x8u);
        /* 8005a3ec */ r[V0]=0x3u;
        /* 8005a3f0 */ {const bool t=r[V1]!=r[V0];r[V0]=0x800d0000u; if(t) goto L8005a404;}
        n+=3;
        /* 8005a3f8 */ r[V0]=lhu(r[V0]+0x21fcu);
        /* 8005a3fc */ sh(r[S1]+0xbau,r[V0]); goto L8005a414;
    L8005a404:
        n+=4;
        /* 8005a404 */ r[V0]=lhu(r[S2]+0x2u);
        /* 8005a40c */ r[V0]=r[S0]-r[V0];
        /* 8005a410 */ sh(r[S1]+0xbau,r[V0]);
    L8005a414:
        n+=4;
        /* 8005a414 */ r[V1]=lh(r[S2]+0x8u);
        /* 8005a418 */ r[V0]=0x1u;
        /* 8005a41c */ if(r[V1]!=r[V0]) goto L8005a4a0;
        n+=4;
        /* 8005a424 */ r[V0]=lh(r[S2]+0x2u);
        /* 8005a42c */ {const bool t=r[V0]!=0u;r[A0]=r[S2]; if(t) goto L8005a4a0;}
        n+=11;
        /* 8005a434 */ r[A1]=r[S1];
        /* 8005a438 */ r[RA]=0x8005a440u;r[A2]=0u; guest(0x80059568u,0x8005a440u);
        /* 8005a440 */ r[A0]=r[S2];
        /* 8005a444 */ r[A1]=r[S1];
        /* 8005a448 */ r[RA]=0x8005a450u;r[A2]=0u; guest(0x80058e00u,0x8005a450u);
        /* 8005a450 */ r[V1]=lh(r[S2]+0x8u);
        /* 8005a454 */ r[V0]=0x2u;
        /* 8005a458 */ if(r[V1]!=r[V0]) goto L8005a4a0;
        n+=8;
        /* 8005a460 */ r[V0]=lw(r[S7]+0x8u);
        /* 8005a468 */ {const u32 t=r[V0];r[RA]=0x8005a470u;r[A0]=r[S1]; guest(t,0x8005a470u);}
        /* 8005a470 */ r[V0]=lh(r[S2]+0x8u);
        /* 8005a478 */ if(r[V0]!=0u) goto L8005a4a0;
        n+=8;
        /* 8005a480 */ r[V0]=lw(r[S7]);
        /* 8005a488 */ {const u32 t=r[V0];r[RA]=0x8005a490u;r[A0]=r[S1]; guest(t,0x8005a490u);}
        /* 8005a490 */ r[A0]=r[S2];
        /* 8005a494 */ r[A1]=r[S1];
        /* 8005a498 */ r[RA]=0x8005a4a0u;r[A2]=0u; guest(0x800593b4u,0x8005a4a0u);
    L8005a4a0:
        n+=8;
        /* 8005a4a0 */ r[V0]=lw(r[S7]+0x4u);
        /* 8005a4a8 */ {const u32 t=r[V0];r[RA]=0x8005a4b0u;r[A0]=r[S1]; guest(t,0x8005a4b0u);}
        /* 8005a4b0 */ r[V0]=lh(r[S2]+0x8u);
        /* 8005a4b8 */ if(r[V0]!=0u) goto L8005a4e0;
        n+=8;
        /* 8005a4c0 */ r[V0]=lw(r[S7]);
        /* 8005a4c8 */ {const u32 t=r[V0];r[RA]=0x8005a4d0u;r[A0]=r[S1]; guest(t,0x8005a4d0u);}
        /* 8005a4d0 */ r[A0]=r[S2];
        /* 8005a4d4 */ r[A1]=r[S1];
        /* 8005a4d8 */ r[RA]=0x8005a4e0u;r[A2]=0u; guest(0x800593b4u,0x8005a4e0u);
    L8005a4e0:
        n+=4;
        /* 8005a4e0 */ r[V0]=lw(r[S7]+0xcu);
        /* 8005a4e8 */ if(r[V0]==0u) goto L8005a528;
        n+=6;
        /* 8005a4f0 */ {const u32 t=r[V0];r[RA]=0x8005a4f8u;r[A0]=r[S1]; guest(t,0x8005a4f8u);}
        /* 8005a4f8 */ r[V0]=lh(r[S2]+0x8u);
        /* 8005a500 */ if(r[V0]!=0u) goto L8005a558;
        n+=8;
        /* 8005a508 */ r[V0]=lw(r[S7]);
        /* 8005a510 */ {const u32 t=r[V0];r[RA]=0x8005a518u;r[A0]=r[S1]; guest(t,0x8005a518u);}
        /* 8005a518 */ r[A0]=r[S2];
        /* 8005a51c */ r[A1]=r[S1];
        /* 8005a520 */ r[RA]=0x8005a528u;r[A2]=0u; guest(0x800593b4u,0x8005a528u);
    L8005a528:
        n+=4;
        /* 8005a528 */ r[V0]=lh(r[S2]+0x8u);
        /* 8005a530 */ if(r[V0]!=0u) goto L8005a558;
        n+=8;
        /* 8005a538 */ r[V0]=lw(r[S7]);
        /* 8005a540 */ {const u32 t=r[V0];r[RA]=0x8005a548u;r[A0]=r[S1]; guest(t,0x8005a548u);}
        /* 8005a548 */ r[A0]=r[S2];
        /* 8005a54c */ r[A1]=r[S1];
        /* 8005a550 */ r[RA]=0x8005a558u;r[A2]=0u; guest(0x800593b4u,0x8005a558u);
    L8005a558:
        n+=4;
        /* 8005a558 */ r[V0]=lh(r[S3]+0x8u);
        /* 8005a560 */ if(r[V0]!=0u) goto L8005a588;
        n+=8;
        /* 8005a568 */ r[V0]=lw(r[S7]+0x10u);
        /* 8005a570 */ {const u32 t=r[V0];r[RA]=0x8005a578u;r[A0]=r[S1]; guest(t,0x8005a578u);}
        /* 8005a578 */ r[A0]=r[S3];
        /* 8005a57c */ r[A1]=r[S1];
        /* 8005a580 */ r[RA]=0x8005a588u;r[A2]=0x1u; guest(0x800593b4u,0x8005a588u);
    L8005a588:
        n+=4;
        /* 8005a588 */ r[V0]=lh(r[SP]+0x12u);
        /* 8005a590 */ {const bool t=r[V0]==0u;r[A0]=r[S3]; if(t) goto L8005a70c;}
        n+=8;
        /* 8005a598 */ r[A1]=r[S1];
        /* 8005a59c */ r[A2]=r[SP]+0x12u;
        /* 8005a5a0 */ r[RA]=0x8005a5a8u;r[A3]=0x1u; guest(0x80059db0u,0x8005a5a8u);
        /* 8005a5a8 */ r[S4]=lh(r[S3]+0x8u);
        /* 8005a5ac */ r[V0]=0x1u;
        /* 8005a5b0 */ if(r[S4]!=r[V0]) goto L8005a6a0;
        n+=4;
        /* 8005a5b8 */ r[V0]=lh(r[S3]+0x2u);
        /* 8005a5c0 */ {const bool t=r[V0]!=0u;r[A0]=r[S3]; if(t) goto L8005a6a0;}
        n+=11;
        /* 8005a5c8 */ r[A1]=r[S1];
        /* 8005a5cc */ r[RA]=0x8005a5d4u;r[A2]=0x1u; guest(0x80059568u,0x8005a5d4u);
        /* 8005a5d4 */ r[A0]=r[S3];
        /* 8005a5d8 */ r[A1]=r[S1];
        /* 8005a5dc */ r[RA]=0x8005a5e4u;r[A2]=0x1u; guest(0x80058e00u,0x8005a5e4u);
        /* 8005a5e4 */ r[S0]=lh(r[S3]+0x8u);
        /* 8005a5e8 */ r[V0]=0x2u;
        /* 8005a5ec */ if(r[S0]!=r[V0]) goto L8005a6a0;
        n+=7;
        /* 8005a5f4 */ r[V0]=lw(r[S7]+0x18u);
        /* 8005a5fc */ {const u32 t=r[V0];r[RA]=0x8005a604u;r[A0]=r[S1]; guest(t,0x8005a604u);}
        /* 8005a604 */ r[V1]=r[V0];
        /* 8005a608 */ if(r[V1]==r[S4]) goto L8005a628;
        n+=2;
        /* 8005a610 */ if(r[V1]==0u) goto L8005a670;
        n+=2;
        /* 8005a618 */ {const bool t=r[V1]==r[S0];r[A0]=r[S3]; if(t) goto L8005a660;}
        n+=2;
        /* 8005a620 */  goto L8005a670;
    L8005a628:
        n+=5;
        /* 8005a628 */ r[V1]=lh(r[S3]);
        /* 8005a62c */ r[V0]=lh(r[S2]);
        /* 8005a634 */ {const bool t=r[V1]!=r[V0];r[A0]=r[S1]+0x60u; if(t) goto L8005a650;}
        n+=4;
        /* 8005a63c */ r[V1]=lh(r[S2]+0x8u);
        /* 8005a640 */ r[V0]=0x3u;
        /* 8005a644 */ if(r[V1]!=r[V0]) goto L8005a650;
        n+=1;
        /* 8005a64c */ sh(r[S3]+0x8u,r[V1]);
    L8005a650:
        n+=4;
        /* 8005a650 */ r[RA]=0x8005a658u;r[A1]=0x1u; guest(0x8005a11cu,0x8005a658u);
        /* 8005a658 */  goto L8005a670;
    L8005a660:
        n+=4;
        /* 8005a660 */ r[A1]=0x1u;
        /* 8005a664 */ r[A2]=r[S3];
        /* 8005a668 */ r[RA]=0x8005a670u;r[A3]=0u; guest(0x8005a00cu,0x8005a670u);
    L8005a670:
        n+=4;
        /* 8005a670 */ r[V0]=lh(r[S3]+0x8u);
        /* 8005a678 */ if(r[V0]!=0u) goto L8005a6a0;
        n+=8;
        /* 8005a680 */ r[V0]=lw(r[S7]+0x10u);
        /* 8005a688 */ {const u32 t=r[V0];r[RA]=0x8005a690u;r[A0]=r[S1]; guest(t,0x8005a690u);}
        /* 8005a690 */ r[A0]=r[S3];
        /* 8005a694 */ r[A1]=r[S1];
        /* 8005a698 */ r[RA]=0x8005a6a0u;r[A2]=0x1u; guest(0x800593b4u,0x8005a6a0u);
    L8005a6a0:
        n+=8;
        /* 8005a6a0 */ r[V0]=lw(r[S7]+0x14u);
        /* 8005a6a8 */ {const u32 t=r[V0];r[RA]=0x8005a6b0u;r[A0]=r[S1]; guest(t,0x8005a6b0u);}
        /* 8005a6b0 */ r[V1]=r[V0];
        /* 8005a6b4 */ r[V0]=0x1u;
        /* 8005a6b8 */ if(r[V1]==r[V0]) goto L8005a6d8;
        n+=2;
        /* 8005a6c0 */ {const bool t=r[V1]==0u;r[V0]=0x2u; if(t) goto L8005a70c;}
        n+=2;
        /* 8005a6c8 */ {const bool t=r[V1]==r[V0];r[A0]=r[S3]; if(t) goto L8005a6fc;}
        n+=2;
        /* 8005a6d0 */  goto L8005a70c;
    L8005a6d8:
        n+=5;
        /* 8005a6d8 */ r[V1]=lh(r[S3]);
        /* 8005a6dc */ r[V0]=lh(r[S2]);
        /* 8005a6e4 */ {const bool t=r[V1]==r[V0];r[A0]=r[S1]+0x60u; if(t) goto L8005a70c;}
        n+=4;
        /* 8005a6ec */ r[RA]=0x8005a6f4u;r[A1]=0x1u; guest(0x8005a11cu,0x8005a6f4u);
        /* 8005a6f4 */  goto L8005a70c;
    L8005a6fc:
        n+=4;
        /* 8005a6fc */ r[A1]=0x1u;
        /* 8005a700 */ r[A2]=r[S2];
        /* 8005a704 */ r[RA]=0x8005a70cu;r[A3]=0u; guest(0x8005a00cu,0x8005a70cu);
    L8005a70c:
        n+=4;
        /* 8005a70c */ r[V0]=lh(r[S3]+0x8u);
        /* 8005a714 */ if(r[V0]!=0u) goto L8005a73c;
        n+=8;
        /* 8005a71c */ r[V0]=lw(r[S7]+0x10u);
        /* 8005a724 */ {const u32 t=r[V0];r[RA]=0x8005a72cu;r[A0]=r[S1]; guest(t,0x8005a72cu);}
        /* 8005a72c */ r[A0]=r[S3];
        /* 8005a730 */ r[A1]=r[S1];
        /* 8005a734 */ r[RA]=0x8005a73cu;r[A2]=0x1u; guest(0x800593b4u,0x8005a73cu);
    L8005a73c:
        n+=4;
        /* 8005a73c */ r[V0]=lh(r[SP]+0x14u);
        /* 8005a744 */ {const bool t=r[V0]==0u;r[A0]=r[S5]; if(t) goto L8005a79c;}
        n+=8;
        /* 8005a74c */ r[A1]=r[S1];
        /* 8005a750 */ r[A2]=r[SP]+0x14u;
        /* 8005a754 */ r[RA]=0x8005a75cu;r[A3]=0x2u; guest(0x80059db0u,0x8005a75cu);
        /* 8005a75c */ r[V1]=lh(r[S5]+0x8u);
        /* 8005a760 */ r[V0]=0x1u;
        /* 8005a764 */ {const bool t=r[V1]!=r[V0];r[A0]=r[S1]+0x60u; if(t) goto L8005a794;}
        n+=4;
        /* 8005a76c */ r[V0]=lh(r[S5]+0x2u);
        /* 8005a774 */ {const bool t=r[V0]!=0u;r[A1]=r[S1]; if(t) goto L8005a794;}
        n+=6;
        /* 8005a77c */ r[A0]=r[S5];
        /* 8005a780 */ r[V0]=lhu(r[S5]+0x6u);
        /* 8005a784 */ r[A2]=0x2u;
        /* 8005a788 */ r[RA]=0x8005a790u;sh(r[S5]+0x4u,r[V0]); guest(0x80058e00u,0x8005a790u);
        /* 8005a790 */ r[A0]=r[S1]+0x60u;
    L8005a794:
        n+=2;
        /* 8005a794 */ r[RA]=0x8005a79cu;r[A1]=0x2u; guest(0x8005a11cu,0x8005a79cu);
    L8005a79c:
        n+=4;
        /* 8005a79c */ r[V0]=lh(r[SP]+0x16u);
        /* 8005a7a4 */ {const bool t=r[V0]==0u;r[A0]=r[S6]; if(t) goto L8005a7fc;}
        n+=8;
        /* 8005a7ac */ r[A1]=r[S1];
        /* 8005a7b0 */ r[A2]=r[SP]+0x16u;
        /* 8005a7b4 */ r[RA]=0x8005a7bcu;r[A3]=0x3u; guest(0x80059db0u,0x8005a7bcu);
        /* 8005a7bc */ r[V1]=lh(r[S6]+0x8u);
        /* 8005a7c0 */ r[V0]=0x1u;
        /* 8005a7c4 */ {const bool t=r[V1]!=r[V0];r[A0]=r[S1]+0x60u; if(t) goto L8005a7f4;}
        n+=4;
        /* 8005a7cc */ r[V0]=lh(r[S6]+0x2u);
        /* 8005a7d4 */ {const bool t=r[V0]!=0u;r[A1]=r[S1]; if(t) goto L8005a7f4;}
        n+=6;
        /* 8005a7dc */ r[A0]=r[S6];
        /* 8005a7e0 */ r[V0]=lhu(r[S6]+0x6u);
        /* 8005a7e4 */ r[A2]=0x3u;
        /* 8005a7e8 */ r[RA]=0x8005a7f0u;sh(r[S6]+0x4u,r[V0]); guest(0x80058e00u,0x8005a7f0u);
        /* 8005a7f0 */ r[A0]=r[S1]+0x60u;
    L8005a7f4:
        n+=2;
        /* 8005a7f4 */ r[RA]=0x8005a7fcu;r[A1]=0x3u; guest(0x8005a11cu,0x8005a7fcu);
    L8005a7fc:
        n+=4;
        /* 8005a7fc */ r[V0]=lh(r[SP]+0x10u);
        /* 8005a804 */ if(r[V0]!=0u) goto L8005a37c;
        n+=4;
        /* 8005a80c */ r[V0]=lh(r[SP]+0x12u);
        /* 8005a814 */ if(r[V0]!=0u) goto L8005a37c;
        n+=4;
        /* 8005a81c */ r[V0]=lh(r[SP]+0x14u);
        /* 8005a824 */ if(r[V0]!=0u) goto L8005a37c;
        n+=4;
        /* 8005a82c */ r[V0]=lh(r[SP]+0x16u);
        /* 8005a834 */ if(r[V0]!=0u) goto L8005a37c;
        n+=2;
        /* 8005a83c */ {const bool t=r[FP]==0u;r[A0]=r[S2]; if(t) goto L8005a894;}
        n+=6;
        /* 8005a844 */ r[RA]=0x8005a84cu;r[A1]=r[S1]; guest(0x80059004u,0x8005a84cu);
        /* 8005a84c */ r[V0]=lh(r[S3]);
        /* 8005a850 */ r[S0]=0xffffffffu;
        /* 8005a854 */ {const bool t=r[V0]==r[S0];r[A0]=r[S3]; if(t) goto L8005a864;}
        n+=2;
        /* 8005a85c */ r[RA]=0x8005a864u;r[A1]=r[S1]; guest(0x80059004u,0x8005a864u);
    L8005a864:
        n+=4;
        /* 8005a864 */ r[V0]=lh(r[S5]);
        /* 8005a86c */ {const bool t=r[V0]==r[S0];r[A0]=r[S5]; if(t) goto L8005a87c;}
        n+=2;
        /* 8005a874 */ r[RA]=0x8005a87cu;r[A1]=r[S1]; guest(0x80059004u,0x8005a87cu);
    L8005a87c:
        n+=4;
        /* 8005a87c */ r[V0]=lh(r[S6]);
        /* 8005a884 */ {const bool t=r[V0]==r[S0];r[A0]=r[S6]; if(t) goto L8005a894;}
        n+=2;
        /* 8005a88c */ r[RA]=0x8005a894u;r[A1]=r[S1]; guest(0x80059004u,0x8005a894u);
    L8005a894:
        n+=12;
        /* 8005a894 */ r[RA]=lw(r[SP]+0x3cu);
        /* 8005a898 */ r[FP]=lw(r[SP]+0x38u);
        /* 8005a89c */ r[S7]=lw(r[SP]+0x34u);
        /* 8005a8a0 */ r[S6]=lw(r[SP]+0x30u);
        /* 8005a8a4 */ r[S5]=lw(r[SP]+0x2cu);
        /* 8005a8a8 */ r[S4]=lw(r[SP]+0x28u);
        /* 8005a8ac */ r[S3]=lw(r[SP]+0x24u);
        /* 8005a8b0 */ r[S2]=lw(r[SP]+0x20u);
        /* 8005a8b4 */ r[S1]=lw(r[SP]+0x1cu);
        /* 8005a8b8 */ r[S0]=lw(r[SP]+0x18u);
        /* 8005a8bc */ r[SP]=r[SP]+0x40u; return;
    }
};
bool anim_in=false;
void anim_report() {
    if(!anim_calls) return;
    std::vector<std::pair<double,std::pair<u32,u32>>> v;double tot=0;
    for(const auto& [k,p]:anim_parts) {v.push_back({p.cycles,k});tot+=p.cycles;}
    std::sort(v.rbegin(),v.rend());
    std::fprintf(stderr,"[native anim] %llu calls: nested %.0f cycles a call;",(unsigned long long)anim_calls,tot/anim_calls);
    for(size_t i=0;i<v.size() && i<16;++i) std::fprintf(stderr," %08x@%08x %.0f",v[i].second.second,v[i].second.first,v[i].first/anim_calls);
    std::fprintf(stderr,"\n");
    anim_parts.clear();anim_calls=0;
}
int native_anim(CPUState* c,u32) {
    if(!ctl_profile_on || anim_in || c->gpr[RA]!=0x80065284u) return 0;
    if(c->write_word!=psx_write_word || c->write_half!=psx_write_half || c->write_byte!=psx_write_byte) return 0;
    const u32 ret=c->gpr[RA];
    anim_in=true;AnimCtx x;x.c=c;x.r=c->gpr;x.anim();anim_in=false;
    const int64_t k=(int64_t)draw_cyc_insn_m*x.n/1000;
    if(k>0) {psx_cyc_batch_flush();psx_advance_cycles((u32)k);}
    c->pc=ret;
    if(++anim_calls>=1500) anim_report();
    return 1;
}
constexpr u32 ctl_replaced[]={0x80065040u};
bool ctl_text_ok() {for(u32 a:ctl_replaced) if(!psx_game_text_native_ok(a)) return false;return text_ok();}
void ctl_report() {
    if(!ctl_calls) return;
    std::vector<std::pair<double,u32>> v;double tot=0;
    for(const auto& [ret,p]:ctl_parts) {v.push_back({p.cycles,ret});tot+=p.cycles;}
    std::sort(v.rbegin(),v.rend());
    std::fprintf(stderr,"[native ctl] %llu calls: nested %.0f cycles a call, glue %.1f instructions a call;",(unsigned long long)ctl_calls,tot/ctl_calls,ctl_glue_n/ctl_calls);
    for(const auto& [cy,ret]:v) {const CtlPart& p=ctl_parts[ret];std::fprintf(stderr," %08x@%08x %.0f (%.2f/call)",p.target,ret,cy/ctl_calls,(double)p.calls/ctl_calls);}
    std::fprintf(stderr,"\n");
    ctl_parts.clear();ctl_calls=0;ctl_glue_n=0;
}
// DNTTK_NATIVE_CTL_CHECK=N: every Nth call runs the original, then the shell
// from the same state, compares registers, GTE, main RAM, scratchpad and the
// enemy pool, and keeps the original. DNTTK_NATIVE_CTL_FAULT=1: the negative
// control (one word of the actor flipped after the shell).
bool ctl_in_check=false;uint64_t ctl_check_every=0,ctl_checks=0,ctl_exact=0,ctl_diverged=0,ctl_skipped=0;int ctl_fault=0;
int ctl_checked(CPUState* c) {
    ++ctl_checks;
    const u32 ret=c->gpr[RA];
    const CPUState c0=*c;
    static Image before,orig,mine;
    take(before);
    const uint64_t e0=exceptions();
    ctl_in_check=true;psx_mod_host_call_begin();psx_dispatch_call(c,0x80065040u,ret);psx_mod_host_call_end();ctl_in_check=false;
    if(exceptions()!=e0) {++ctl_skipped;c->pc=ret;return 1;}
    const CPUState c1=*c;
    take(orig);
    put(before);
    std::memcpy(c->gpr,c0.gpr,sizeof c->gpr);c->hi=c0.hi;c->lo=c0.lo;
    std::memcpy(c->gte_data,c0.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c0.gte_ctrl,sizeof c->gte_ctrl);
    CtlCtx x;x.c=c;x.r=c->gpr;
    ctl_in_check=true;x.ctl();ctl_in_check=false;
    if(ctl_fault) {const u32 a=c0.gpr[A0]+0x1f0u;sw(a,lw(a)^1u);}
    const uint64_t e1=exceptions();
    take(mine);
    char what[200];
    hit_diff(c,c1,mine,orig,c0.gpr[SP],what,sizeof what);
    if(e1!=e0) ++ctl_skipped;
    else if(*what) {++ctl_diverged;if(ctl_diverged<=20) std::fprintf(stderr,"[native ctl] divergence (actor %08X, %u instructions): %s\n",c0.gpr[A0],x.n,what);}
    else ++ctl_exact;
    put(orig);
    std::memcpy(c->gpr,c1.gpr,sizeof c->gpr);c->hi=c1.hi;c->lo=c1.lo;
    std::memcpy(c->gte_data,c1.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c1.gte_ctrl,sizeof c->gte_ctrl);
    c->pc=ret;
    if(ctl_checks%500==0) std::fprintf(stderr,"[native ctl] check: %llu exact, %llu diverged, %llu skipped (interrupt)\n",(unsigned long long)ctl_exact,(unsigned long long)ctl_diverged,(unsigned long long)ctl_skipped);
    return 1;
}
int native_ctl(CPUState* c,u32) {
    if(draw_in_check || hit_in_check || in_check || ctl_in_check) return 0;
    if(c->write_word!=psx_write_word || c->write_half!=psx_write_half || c->write_byte!=psx_write_byte) {++ctl_wrapped;return 0;}
    if(!ctl_text_ok()) return 0;
    if(ctl_check_every && ++ctl_calls%ctl_check_every==0) return ctl_checked(c);
    const u32 ret=c->gpr[RA];
    CtlCtx x;x.c=c;x.r=c->gpr;
    x.ctl();
    if(!ctl_check_every) ++ctl_calls;
    ctl_glue_n+=x.n;
    // The glue's own cycles at the actor renderer's measured rate (1.034 a
    // counted instruction, note 586 section 6); nested calls charged themselves.
    const int64_t k=(int64_t)draw_cyc_insn_m*x.n/1000;
    if(k>0) {psx_cyc_batch_flush();psx_advance_cycles((u32)k);}
    c->pc=ret;
    if(ctl_profile_on && ctl_calls>=1500) ctl_report();
    return 1;
}
