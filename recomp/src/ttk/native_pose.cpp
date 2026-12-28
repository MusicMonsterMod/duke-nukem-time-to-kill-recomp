// D17BF10 (Modernized): native skeleton pose 0x80098204.
//
// The game's skeleton pose (callers: the actor renderer 0x80032e78 and the
// model-box hit test 0x80075f0c) builds every joint of an actor's skeleton
// through a cascade of tiny calls: angles to matrix 0x8002ae14 (sin/cos
// 0x800b3a9c/0x800b3b6c), the joint quaternion 0x8002a5ac, the matrix
// normalize 0x800b3e5c (vector normalize core 0x800b3d9c), compose 0x800b42ec,
// the table copy 0x80010d60 and the joint offset 0x80097b90 (ApplyMatrixLV
// 0x800b444c). Each call and return goes through the dispatcher (note 580).
//
// This file ports those ten routines instruction by instruction onto the live
// CPUState: every general register, HI/LO, every store (in program order,
// including the dead stack frames) and every COP2 transfer and command, done
// through the framework's own GTE functions (gte_write_data, gte_execute, ...).
// The architectural state after a call is therefore the original's. What
// differs is timing only: the emulated cycles (charged as one figure, below),
// the instruction cache model and the GTE/load stall bookkeeping.
//
// The rarer aim branches (0x80097a44, 0x800978f8, the head's 0x8002b328 and
// 0x80066f88) run the game's own code as nested guest calls from the native,
// with the registers the original call would have. The error paths (no table,
// too many joints) decline, and the compiled body runs. The one entry hook on
// a ported routine (0x800b42ec, D08O2A swim/climb arm aim) is called at the
// same point with the same registers.
//
// The native is used only while the live text of all ten routines is
// native-safe (psx_game_text_native_ok; 0x800b3d9c passes through the D17BF9
// equivalence). Vanilla never registers it.
//
// Developer switches:
//   DNTTK_NATIVE_POSE=0       off (the compiled body, A/B)
//   DNTTK_NATIVE_POSE_CHECK=N every Nth call: run the original from the same
//                             state, then the native, compare all main RAM,
//                             the scratchpad, the enemy pool, every register
//                             and the GTE; keep the original's result; report
//                             (stderr) and measure the original's cycles
//   DNTTK_NATIVE_POSE_CYC=B,J,A  cycle charge: B per call, J per joint, A per
//                             joint taking an aim branch (whose guest calls
//                             charge their own cycles as well)

#include "psx_replay_local.h"
#include "cpu_state.h"
#include "mod_plugins.h"
#include "dirty_ram_interp.h"
#include "psx_cycles.h"
#include "fntrace.h"
#include "enemy_pool.h"
#include "near_clip.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <utility>
#include <chrono>
#include <thread>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <map>
#include <set>
#include <string>
extern "C" PSX_RL uint64_t g_psx_overclock_rewound;   // D17BF8C: the controller profile's uncompressed clock

extern "C" {
uint32_t psx_read_word(uint32_t addr);
uint16_t psx_read_half(uint32_t addr);
uint8_t  psx_read_byte(uint32_t addr);
void     psx_write_word(uint32_t addr, uint32_t val);
void     psx_write_half(uint32_t addr, uint16_t val);
void     psx_get_freeze_diag(uint64_t*, uint32_t*, int*, int*, uint64_t*, uint64_t*);
extern PSX_RL uint8_t *g_psx_ram;
}

namespace ttk {
void view_check_quake_hold(int slot,bool save);   // D23BA (frame_replay.cpp), the view check
namespace {

using u32=uint32_t;
using s32=int32_t;

enum : int {ZR=0,AT,V0,V1,A0,A1,A2,A3,T0,T1,T2,T3,T4,T5,T6,T7,S0,S1,S2,S3,S4,S5,S6,S7,T8,T9,K0,K1,GP,SP,FP,RA};

// Cycle charge (see the header): by default the original's, from the check
// mode's least-squares fit over 9,114 exact calls (level 9, 13 enemies, CPU
// SPEED 150%): 924 a joint plus 78 an aim joint, less 119 a call (the head's
// two guest calls charge their own on top). Emulated timing is the original's
// on average.
s32 cyc_base=-119, cyc_joint=924, cyc_aim=78;
bool check_on=false;
uint64_t check_every=0, calls=0;
PSX_RL bool in_check=false;
PSX_RL_COPY(in_check)
uint64_t checks=0, check_exact=0, check_diverged=0, check_skipped=0;
uint64_t orig_cycles=0, orig_joints=0, orig_aims=0;
PSX_RL u32 joints_this=0, aims_this=0;
PSX_RL_COPY(joints_this) PSX_RL_COPY(aims_this)
PSX_RL uint64_t exact_draw=0, exact_other=0, kind[3]={}, kind_this[3]={};   // kinds: 0x80097a44, 0x800978f8, head
PSX_RL_COPY(exact_draw) PSX_RL_COPY(exact_other) PSX_RL_COPY(kind) PSX_RL_COPY(kind_this)
uint64_t cycle_samples=0, cycle_outliers=0;
PSX_RL uint64_t ns_orig=0, ns_native=0, ns_guest=0, n_guest=0;
PSX_RL_COPY(ns_orig) PSX_RL_COPY(ns_native) PSX_RL_COPY(ns_guest) PSX_RL_COPY(n_guest)
PSX_RL bool gte_ref=false, in_timing=false, aims_guest=false, time_on=false, run_orig=false;
PSX_RL_COPY(gte_ref) PSX_RL_COPY(in_timing) PSX_RL_COPY(aims_guest) PSX_RL_COPY(time_on) PSX_RL_COPY(run_orig)
uint64_t t_calls=0, t_ns=0;
int fault=0;   // DNTTK_NATIVE_POSE_FAULT=1: the check's negative control (one wrong table half)
// Least squares of the original's cycles (less what the native's own guest
// aim calls charge) against joints and aim joints: sums of 1, j, a, y and
// their products.
double ls[9]={};

// These take constants nearly everywhere: inline they shrink to a few moves,
// and compilers disagree about it (GCC 12 kept the calls, GCC 13 did not).
#if defined(__GNUC__) || defined(__clang__)
#define TTK_POSE_INLINE __attribute__((always_inline)) inline
#else
#define TTK_POSE_INLINE inline
#endif
TTK_POSE_INLINE u32 lw(u32 a) {
    const u32 p=a&0x1FFFFFFFu;
    if(p<0x200000u && !(p&3u)) {u32 v;std::memcpy(&v,g_psx_ram+p,4);return v;}
    return psx_read_word(a);
}
TTK_POSE_INLINE u32 lhu(u32 a) {
    const u32 p=a&0x1FFFFFFFu;
    if(p<0x200000u && !(p&1u)) {uint16_t v;std::memcpy(&v,g_psx_ram+p,2);return v;}
    return psx_read_half(a);
}
inline u32 lh(u32 a) {return (u32)(s32)(int16_t)lhu(a);}
inline u32 lbu(u32 a) {
    const u32 p=a&0x1FFFFFFFu;
    if(p<0x200000u) return g_psx_ram[p];
    return psx_read_byte(a);
}
inline void sw(u32 a,u32 v) {psx_write_word(a,v);}
inline void sh(u32 a,u32 v) {psx_write_half(a,(uint16_t)v);}
inline u32 sra(u32 v,u32 n) {return (u32)((s32)v>>(n&31u));}
inline u32 slt(u32 a,u32 b) {return (s32)a<(s32)b;}
inline u32 slti(u32 a,s32 i) {return (s32)a<i;}

struct Ctx {
    CPUState* c; u32* r;
    void mult(u32 a,u32 b) {const int64_t p=(int64_t)(s32)a*(int64_t)(s32)b;c->lo=(u32)p;c->hi=(u32)((uint64_t)p>>32);}
    u32 mflo() {return c->lo;}
    // COP2. The fast path works on the register file the way gte_write_data /
    // gte_read_data and gte_execute (import, command, export) leave it, for
    // the registers and the four commands the pose uses; the backing is made
    // canonical once at entry, as the original's first GTE write does.
    // DNTTK_NATIVE_POSE_GTE=ref uses the framework's functions instead.
    static u32 sx16(u32 v) {return (u32)(s32)(int16_t)(v&0xffffu);}
    static u32 lzcr(u32 v) {const u32 b=(v&0x80000000u)?~v:v;return b?(u32)__builtin_clz(b):32u;}
    static u32 irgb(u32 v) {const s32 ir=(int16_t)(v&0xffffu);if(ir<=0) return 0;const u32 q=(u32)ir>>7;return q>0x1fu?0x1fu:q;}
    void pack_irgb() {c->gte_data[28]=c->gte_data[29]=(irgb(c->gte_data[11])<<10)|(irgb(c->gte_data[10])<<5)|irgb(c->gte_data[9]);}
    void canon() {
        u32* d=c->gte_data;u32* k=c->gte_ctrl;
        for(int i:{7,16,17,18,19}) d[i]&=0xffffu;
        for(int i:{1,3,5,8,9,10,11}) d[i]=sx16(d[i]);
        d[15]=d[14];pack_irgb();d[31]=lzcr(d[30]);
        for(int i:{4,12,20,26,27,29,30}) k[i]=sx16(k[i]);
    }
    TTK_POSE_INLINE void mtc2(int reg,u32 v) {
        if(gte_ref) {gte_write_data(c,(uint8_t)reg,v);return;}
        u32* d=c->gte_data;
        switch(reg) {
        case 0: case 2: d[reg]=v;break;
        case 1: case 8: d[reg]=sx16(v);break;
        case 9: case 10: case 11: d[reg]=sx16(v);pack_irgb();break;
        case 30: d[30]=v;d[31]=lzcr(v);break;
        default: gte_write_data(c,(uint8_t)reg,v);
        }
    }
    TTK_POSE_INLINE u32 mfc2(int reg) {
        if(gte_ref) return gte_read_data(c,(uint8_t)reg);
        switch(reg) {
        case 0: case 1: case 2: case 9: case 10: case 11: case 25: case 26: case 27: case 31: return c->gte_data[reg];
        default: return gte_read_data(c,(uint8_t)reg);
        }
    }
    void ctc2(int reg,u32 v) {
        if(gte_ref || reg>4) {gte_write_ctrl(c,(uint8_t)reg,v);return;}
        c->gte_ctrl[reg]=reg==4?sx16(v):v;
    }
    u32 cfc2(int reg) {return (gte_ref || reg>4) ? gte_read_ctrl(c,(uint8_t)reg) : c->gte_ctrl[reg];}
    u32 flag=0;
    int64_t mac44(int64_t v,int n) {
        if(v>0x7FFFFFFFFFFLL) flag|=1u<<(31-n);
        if(v<-0x80000000000LL) flag|=1u<<(28-n);
        uint64_t w=(uint64_t)v&((1ull<<44)-1ull);if(w&(1ull<<43)) w|=~((1ull<<44)-1ull);
        return (int64_t)w;
    }
    s32 sat_ir(s32 v,int n,bool lm) {
        const s32 lo=lm?0:-0x8000;
        if(v<lo) {flag|=1u<<(25-n);return lo;}
        if(v>0x7fff) {flag|=1u<<(25-n);return 0x7fff;}
        return v;
    }
    void put_mac_ir(const int64_t m[3],bool lm) {
        u32* d=c->gte_data;
        for(int i=0;i<3;++i) {const s32 v=(s32)m[i];d[25+i]=(u32)v;d[9+i]=(u32)sat_ir(v,i+1,lm);}
        pack_irgb();
    }
    void end_flag() {if(flag&0x7F87E000u) flag|=0x80000000u;c->gte_ctrl[31]=flag;}
    s32 ir(int i) {return (int16_t)(c->gte_data[8+i]&0xffffu);}
    TTK_POSE_INLINE void cop2(u32 cmd) {
        if(gte_ref) {gte_execute(c,cmd);return;}
        const u32* k=c->gte_ctrl;
        const bool sf=(cmd>>19)&1u,lm=(cmd>>10)&1u;
        const int sh=sf?12:0;
        flag=0;
        int64_t m[3];
        switch(cmd&0x3fu) {
        case 0x28:   // SQR
            for(int i=0;i<3;++i) {m[i]=(int64_t)ir(i+1)*ir(i+1);if(sf) m[i]>>=12;}
            put_mac_ir(m,lm);break;
        case 0x3d: { // GPF
            for(int i=0;i<3;++i) {m[i]=(int64_t)ir(0)*ir(i+1);if(sf) m[i]>>=12;}
            put_mac_ir(m,lm);
            u32* d=c->gte_data;u32 col[3];
            for(int i=0;i<3;++i) {const s32 v=(s32)d[25+i]>>4;
                if(v<0) {flag|=1u<<(21-i);col[i]=0;} else if(v>255) {flag|=1u<<(21-i);col[i]=255;} else col[i]=(u32)v;}
            d[20]=d[21];d[21]=d[22];d[22]=(d[6]&0xff000000u)|(col[2]<<16)|(col[1]<<8)|col[0];
            break;
        }
        case 0x0c: { // OP
            const int64_t d1=(int16_t)(k[0]&0xffffu),d2=(int16_t)(k[2]&0xffffu),d3=(int16_t)(k[4]&0xffffu);
            m[0]=d2*ir(3)-d3*ir(2);m[1]=d3*ir(1)-d1*ir(3);m[2]=d1*ir(2)-d2*ir(1);
            if(sf) for(auto& v:m) v>>=12;
            put_mac_ir(m,lm);break;
        }
        case 0x12: { // MVMVA, rotation matrix, no translation (the pose's forms)
            if(((cmd>>17)&3u)!=0 || ((cmd>>13)&3u)!=3) {gte_execute(c,cmd);return;}
            const u32 vv=(cmd>>15)&3u;
            int64_t V[3];
            if(vv==0) {V[0]=(int16_t)(c->gte_data[0]&0xffffu);V[1]=(int16_t)(c->gte_data[0]>>16);V[2]=(int16_t)(c->gte_data[1]&0xffffu);}
            else if(vv==3) {V[0]=ir(1);V[1]=ir(2);V[2]=ir(3);}
            else {gte_execute(c,cmd);return;}
            int64_t M[3][3];
            M[0][0]=(int16_t)(k[0]&0xffffu);M[0][1]=(int16_t)(k[0]>>16);M[0][2]=(int16_t)(k[1]&0xffffu);
            M[1][0]=(int16_t)(k[1]>>16);M[1][1]=(int16_t)(k[2]&0xffffu);M[1][2]=(int16_t)(k[2]>>16);
            M[2][0]=(int16_t)(k[3]&0xffffu);M[2][1]=(int16_t)(k[3]>>16);M[2][2]=(int16_t)(k[4]&0xffffu);
            for(int row=0;row<3;++row) {
                int64_t acc=mac44(M[row][0]*V[0],row+1);
                acc=mac44(acc+M[row][1]*V[1],row+1);
                m[row]=mac44(acc+M[row][2]*V[2],row+1)>>sh;
            }
            put_mac_ir(m,lm);break;
        }
        default: gte_execute(c,cmd);return;
        }
        end_flag();
    }

    // 0x800b3ad8: sine of a0 in [0, 0xfff] (leaf; v0, at).
    void sin_core() {
        r[V0]=slti(r[A0],0x801);
        if(!r[V0]) goto b20;
        r[V0]=slti(r[A0],0x401);
        if(!r[V0]) goto b00;
        r[V0]=r[A0]<<1;
        r[AT]=0x800d0000u+r[V0];r[V0]=lh(r[AT]-0x78a8u);return;
    b00:
        r[V0]=r[A0]<<1;
        r[V0]=0x800u;r[V0]=r[V0]-r[A0];r[V0]<<=1;
        r[AT]=0x800d0000u+r[V0];r[V0]=lh(r[AT]-0x78a8u);return;
    b20:
        r[V0]=slti(r[A0],0xc01);
        {const u32 taken=r[V0];r[V0]=r[A0]<<1;if(taken) goto b4c;}
        r[V0]=0x1000u;r[V0]=r[V0]-r[A0];r[V0]<<=1;
        r[AT]=0x800d0000u+r[V0];r[V0]=lh(r[AT]-0x78a8u);
        r[V0]=0u-r[V0];return;
    b4c:
        r[AT]=0x800c0000u+r[V0];r[V0]=lh(r[AT]+0x7758u);
        r[V0]=0u-r[V0];
    }
    // 0x800b3a9c: sine (frame 0x18, ra at +0x10).
    void sin_() {
        r[SP]-=0x18u;
        const bool neg=(s32)r[A0]<0;
        sw(r[SP]+0x10u,r[RA]);
        if(!neg) {r[RA]=0x800b3ab0u;r[A0]&=0xfffu;sin_core();}
        else {r[A0]=0u-r[A0];r[RA]=0x800b3ac4u;r[A0]&=0xfffu;sin_core();r[V0]=0u-r[V0];}
        r[RA]=lw(r[SP]+0x10u);r[SP]+=0x18u;
    }
    // 0x800b3b6c: cosine (leaf; v0, at, a0).
    void cos_() {
        if((s32)r[A0]<0) r[A0]=0u-r[A0];
        r[A0]&=0xfffu;
        r[V0]=slti(r[A0],0x801);
        if(!r[V0]) {r[V0]=slti(r[A0],0x401);goto bc4;}
        r[V0]=slti(r[A0],0x401);
        {const u32 taken=!r[V0];r[V0]=0x400u;if(taken) goto bac;}
        r[V0]=r[V0]-r[A0];r[V0]<<=1;
        r[AT]=0x800d0000u+r[V0];r[V0]=lh(r[AT]-0x78a8u);return;
    bac:
        r[V0]=r[A0]<<1;
        r[AT]=0x800c0000u+r[V0];r[V0]=lh(r[AT]+0x7f58u);
        r[V0]=0u-r[V0];return;
    bc4:
        r[V0]=slti(r[A0],0xc01);
        {const u32 taken=r[V0];r[V0]=0xc00u;if(taken) goto be8;}
        r[V0]=r[A0]<<1;
        r[AT]=0x800c0000u+r[V0];r[V0]=lh(r[AT]+0x6f58u);return;
    be8:
        r[V0]=r[V0]-r[A0];r[V0]<<=1;
        r[AT]=0x800d0000u+r[V0];r[V0]=lh(r[AT]-0x78a8u);
        r[V0]=0u-r[V0];
    }
    // 0x800b3d9c: normalize (t0, t1, t2) (leaf; t0-t6, v0, v1, at).
    void vnorm_core() {
        mtc2(9,r[T0]);mtc2(10,r[T1]);mtc2(11,r[T2]);
        cop2(0x0A00428u);
        r[T3]=mfc2(25);r[T4]=mfc2(26);r[T5]=mfc2(27);
        r[T3]=r[T3]+r[T4];r[V0]=r[T3]+r[T5];
        mtc2(30,r[V0]);
        r[V1]=mfc2(31);
        r[AT]=0xfffffffeu;r[V1]&=r[AT];
        r[T6]=0x1fu;r[T6]=r[T6]-r[V1];r[T6]=sra(r[T6],1);
        r[T3]=r[V1]-0x18u;
        if((s32)r[T3]<0) {r[T3]=0x18u;r[T3]=r[T3]-r[V1];r[T4]=sra(r[V0],r[T3]);}
        else r[T4]=r[V0]<<(r[T3]&31u);
        r[T4]=r[T4]-0x40u;r[T4]<<=1;
        r[T5]=0x800d0000u;r[T5]=r[T5]+r[T4];r[T5]=lh(r[T5]-0x7074u);
        mtc2(8,r[T5]);mtc2(9,r[T0]);mtc2(10,r[T1]);mtc2(11,r[T2]);
        cop2(0x190003Du);
        r[T0]=mfc2(25);r[T1]=mfc2(26);r[T2]=mfc2(27);
        r[T0]=sra(r[T0],r[T6]);r[T1]=sra(r[T1],r[T6]);r[T2]=sra(r[T2],r[T6]);
    }
    // 0x800b3e5c: normalize the matrix at a0 into a1 (no frame; ra kept in a3).
    void mnorm() {
        r[T0]=lh(r[A0]);r[T1]=lh(r[A0]+2u);r[T2]=lh(r[A0]+4u);
        r[T3]=lh(r[A0]+6u);r[T4]=lh(r[A0]+8u);r[T5]=lh(r[A0]+0xau);
        r[V0]=cfc2(0);r[V1]=cfc2(2);r[A2]=cfc2(4);
        ctc2(0,r[T0]);ctc2(2,r[T1]);ctc2(4,r[T2]);
        mtc2(11,r[T5]);mtc2(9,r[T3]);mtc2(10,r[T4]);
        cop2(0x178000Cu);
        r[T7]=mfc2(25);r[T8]=mfc2(26);r[T9]=mfc2(27);
        ctc2(0,r[T3]);ctc2(2,r[T4]);ctc2(4,r[T5]);
        cop2(0x178000Cu);
        mtc2(0,r[T3]);mtc2(1,r[T4]);mtc2(2,r[T5]);
        r[T0]=mfc2(25);r[T1]=mfc2(26);r[T2]=mfc2(27);
        ctc2(0,r[V0]);ctc2(2,r[V1]);ctc2(4,r[A2]);
        r[A3]=r[RA];
        r[RA]=0x800b3ef0u;vnorm_core();
        sh(r[A1],r[T0]);sh(r[A1]+2u,r[T1]);sh(r[A1]+4u,r[T2]);
        r[T0]=mfc2(0);r[T1]=mfc2(1);r[T2]=mfc2(2);
        r[RA]=0x800b3f10u;vnorm_core();
        sh(r[A1]+6u,r[T0]);sh(r[A1]+8u,r[T1]);sh(r[A1]+0xau,r[T2]);
        r[T0]=r[T7];r[T1]=r[T8];
        r[T2]=r[T9];r[RA]=0x800b3f28u;vnorm_core();
        sh(r[A1]+0xcu,r[T0]);sh(r[A1]+0xeu,r[T1]);sh(r[A1]+0x10u,r[T2]);
        r[RA]=r[A3];
    }
    // x = lo; if x < 0 x += 0xfff  (the rounding the game's /4096 uses)
    u32 lo_round() {u32 x=mflo();if((s32)x<0) x+=0xfffu;return x;}
    // 0x8002ae14: angles at a0 (3 halves) to the matrix at a1, normalized.
    void rotmat() {
        r[SP]-=0x30u;
        sw(r[SP]+0x10u,r[S0]);r[S0]=r[A0];sw(r[SP]+0x28u,r[RA]);sw(r[SP]+0x24u,r[S5]);
        sw(r[SP]+0x20u,r[S4]);sw(r[SP]+0x1cu,r[S3]);sw(r[SP]+0x18u,r[S2]);sw(r[SP]+0x14u,r[S1]);
        r[A0]=lh(r[S0]);r[RA]=0x8002ae44u;r[S1]=r[A1];sin_();
        r[A0]=lh(r[S0]+2u);r[RA]=0x8002ae50u;r[S2]=r[V0];sin_();
        r[A0]=lh(r[S0]+4u);r[RA]=0x8002ae5cu;r[S3]=r[V0];sin_();
        r[A0]=lh(r[S0]);r[RA]=0x8002ae68u;r[S4]=r[V0];cos_();
        r[A0]=lh(r[S0]+2u);r[RA]=0x8002ae74u;r[S5]=r[V0];cos_();
        r[A0]=lh(r[S0]+4u);r[RA]=0x8002ae80u;r[S0]=r[V0];cos_();
        // 0x8002ae80
        mult(r[S4],r[S2]);r[V1]=mflo();r[A2]=r[V0];if((s32)r[V1]<0) r[V1]+=0xfffu;
        mult(r[S4],r[S5]);r[V0]=mflo();r[T2]=sra(r[V1],12);if((s32)r[V0]<0) r[V0]+=0xfffu;
        mult(r[A2],r[S2]);r[V1]=mflo();r[A3]=sra(r[V0],12);if((s32)r[V1]<0) r[V1]+=0xfffu;
        mult(r[A2],r[S5]);r[V0]=mflo();r[T1]=sra(r[V1],12);if((s32)r[V0]<0) r[V0]+=0xfffu;
        mult(r[T2],r[S3]);r[V1]=mflo();r[T0]=sra(r[V0],12);if((s32)r[V1]<0) r[V1]+=0xfffu;
        mult(r[T1],r[S3]);r[V0]=sra(r[V1],12);r[V0]=r[T0]+r[V0];sh(r[S1],r[V0]);
        r[A1]=mflo();r[V1]=0u-r[A3];if((s32)r[A1]<0) r[A1]+=0xfffu;
        mult(r[S0],r[S2]);r[V0]=sra(r[A1],12);r[V0]=r[V1]+r[V0];
        r[A0]=mflo();sh(r[S1]+2u,r[V0]);if((s32)r[A0]<0) r[A0]+=0xfffu;
        mult(r[S4],r[S0]);r[V0]=sra(r[A0],12);
        r[V1]=mflo();sh(r[S1]+4u,r[V0]);if((s32)r[V1]<0) r[V1]+=0xfffu;
        mult(r[A2],r[S0]);r[V0]=sra(r[V1],12);
        r[A0]=mflo();sh(r[S1]+6u,r[V0]);if((s32)r[A0]<0) r[A0]+=0xfffu;
        mult(r[A3],r[S3]);r[V0]=sra(r[A0],12);sh(r[S1]+8u,r[V0]);
        r[V0]=0u-r[S3];r[A1]=0u-r[T1];
        r[V1]=mflo();sh(r[S1]+0xau,r[V0]);if((s32)r[V1]<0) r[V1]+=0xfffu;
        mult(r[T0],r[S3]);r[V0]=sra(r[V1],12);r[V0]=r[A1]+r[V0];
        r[A0]=mflo();sh(r[S1]+0xcu,r[V0]);if((s32)r[A0]<0) r[A0]+=0xfffu;
        mult(r[S0],r[S5]);r[V0]=sra(r[A0],12);r[V0]=r[T2]+r[V0];
        r[V1]=mflo();sh(r[S1]+0xeu,r[V0]);if((s32)r[V1]<0) r[V1]+=0xfffu;
        r[V0]=sra(r[V1],12);r[A0]=r[S1];r[A1]=r[A0];
        sh(r[S1]+0x10u,r[V0]);r[RA]=0x8002afc0u;mnorm();
        r[RA]=lw(r[SP]+0x28u);r[S5]=lw(r[SP]+0x24u);r[S4]=lw(r[SP]+0x20u);r[S3]=lw(r[SP]+0x1cu);
        r[S2]=lw(r[SP]+0x18u);r[S1]=lw(r[SP]+0x14u);r[S0]=lw(r[SP]+0x10u);
        r[SP]+=0x30u;
    }
    // 0x8002a5ac: the quaternion at a0 (4 words) to the matrix at a1, normalized.
    void quatmat() {
        r[SP]-=0x18u;sw(r[SP]+0x14u,r[RA]);sw(r[SP]+0x10u,r[S0]);
        r[V0]=lw(r[A0]+0xcu);mult(r[V0],r[V0]);r[A3]=mflo();
        r[V0]=lw(r[A0]);mult(r[V0],r[V0]);r[A2]=mflo();
        r[V0]=lw(r[A0]+4u);mult(r[V0],r[V0]);r[V1]=mflo();
        r[V0]=lw(r[A0]+8u);mult(r[V0],r[V0]);
        r[V0]=r[A3]+r[A2];r[V0]=r[V0]+r[V1];r[T0]=mflo();r[V0]=r[V0]+r[T0];
        r[V1]=sra(r[V0],12);
        if((s32)r[V0]<0) {r[V0]+=0xfffu;r[V1]=sra(r[V0],12);}
        {
            const bool le=(s32)r[V1]<=0;
            r[V0]=0x01000000u;
            if(le) r[A3]=0u;
            else {
                const s32 n=(s32)r[V0],d=(s32)r[V1];
                c->lo=(u32)(n/d);c->hi=(u32)(n%d);
                r[AT]=0xffffffffu;
                r[AT]=0x80000000u;   // delay slot of the d == -1 test (d > 0 here)
                r[A3]=mflo();
            }
        }
        r[T2]=lw(r[A0]);mult(r[T2],r[A3]);r[V0]=lo_round();
        r[T3]=lw(r[A0]+4u);mult(r[T3],r[A3]);r[A2]=mflo();r[T4]=sra(r[V0],12);if((s32)r[A2]<0) r[A2]+=0xfffu;
        r[V1]=lw(r[A0]+8u);mult(r[V1],r[A3]);r[V0]=mflo();r[T1]=sra(r[A2],12);if((s32)r[V0]<0) r[V0]+=0xfffu;
        r[A0]=lw(r[A0]+0xcu);mult(r[A0],r[T4]);r[A2]=mflo();r[T0]=sra(r[V0],12);if((s32)r[A2]<0) r[A2]+=0xfffu;
        mult(r[A0],r[T1]);r[A3]=mflo();r[T9]=sra(r[A2],12);if((s32)r[A3]<0) r[A3]+=0xfffu;
        mult(r[A0],r[T0]);r[V0]=mflo();r[T8]=sra(r[A3],12);if((s32)r[V0]<0) r[V0]+=0xfffu;
        mult(r[T2],r[T4]);r[A0]=mflo();r[T5]=sra(r[V0],12);if((s32)r[A0]<0) r[A0]+=0xfffu;
        mult(r[T3],r[T1]);r[V0]=mflo();r[T7]=sra(r[A0],12);if((s32)r[V0]<0) r[V0]+=0xfffu;
        mult(r[V1],r[T0]);r[A0]=mflo();r[T6]=sra(r[V0],12);if((s32)r[A0]<0) r[A0]+=0xfffu;
        mult(r[T2],r[T1]);r[V0]=mflo();r[A3]=sra(r[A0],12);if((s32)r[V0]<0) r[V0]+=0xfffu;
        mult(r[T3],r[T0]);r[A0]=mflo();r[A2]=sra(r[V0],12);if((s32)r[A0]<0) r[A0]+=0xfffu;
        mult(r[V1],r[T4]);r[V1]=mflo();r[T0]=sra(r[A0],12);if((s32)r[V1]<0) r[V1]+=0xfffu;
        r[V0]=r[T6]+r[A3];r[V0]<<=1;r[A0]=0x1000u;r[V0]=r[A0]-r[V0];sh(r[A1],r[V0]);
        r[V0]=r[A2]-r[T5];r[V0]<<=1;r[V1]=sra(r[V1],12);sh(r[A1]+6u,r[V0]);
        r[V0]=r[V1]+r[T8];r[V0]<<=1;sh(r[A1]+0xcu,r[V0]);
        r[V0]=r[A2]+r[T5];r[V0]<<=1;sh(r[A1]+2u,r[V0]);
        r[V0]=r[A3]+r[T7];r[V0]<<=1;r[V0]=r[A0]-r[V0];sh(r[A1]+8u,r[V0]);
        r[V0]=r[T0]-r[T9];r[V0]<<=1;r[V1]=r[V1]-r[T8];r[V1]<<=1;sh(r[A1]+0xeu,r[V0]);
        r[V0]=r[T0]+r[T9];r[V0]<<=1;sh(r[A1]+0xau,r[V0]);
        r[V0]=r[T7]+r[T6];r[V0]<<=1;r[A0]=r[A0]-r[V0];sh(r[A1]+0x10u,r[A0]);
        r[A0]=r[A1];sh(r[A1]+4u,r[V1]);r[RA]=0x8002a7ecu;mnorm();
        r[RA]=lw(r[SP]+0x14u);r[S0]=lw(r[SP]+0x10u);r[SP]+=0x18u;
    }
    // 0x800b42ec: compose: a2 = a0 * a1 (rotation and translation; leaf).
    void compose() {
        psx_mod_function_entry(c,0x800B42ECu);
        r[T0]=lw(r[A0]);r[T1]=lw(r[A0]+4u);r[T2]=lw(r[A0]+8u);r[T3]=lw(r[A0]+0xcu);r[T4]=lw(r[A0]+0x10u);
        ctc2(0,r[T0]);ctc2(1,r[T1]);ctc2(2,r[T2]);ctc2(3,r[T3]);ctc2(4,r[T4]);
        r[T0]=lhu(r[A1]);r[T1]=lw(r[A1]+4u);r[T2]=lw(r[A1]+0xcu);r[AT]=0xffff0000u;r[T1]&=r[AT];r[T0]|=r[T1];
        mtc2(0,r[T0]);mtc2(1,r[T2]);
        cop2(0x0486012u);
        r[T0]=lhu(r[A1]+2u);r[T1]=lw(r[A1]+8u);r[T2]=lh(r[A1]+0xeu);r[T1]<<=16;r[T0]|=r[T1];
        r[T3]=mfc2(9);r[T4]=mfc2(10);r[T5]=mfc2(11);
        mtc2(0,r[T0]);mtc2(1,r[T2]);
        cop2(0x0486012u);
        r[T0]=lhu(r[A1]+4u);r[T1]=lw(r[A1]+8u);r[T2]=lw(r[A1]+0x10u);r[AT]=0xffff0000u;r[T1]&=r[AT];r[T0]|=r[T1];
        r[T6]=mfc2(9);r[T7]=mfc2(10);r[T8]=mfc2(11);
        mtc2(0,r[T0]);mtc2(1,r[T2]);
        cop2(0x0486012u);
        r[T3]&=0xffffu;r[T6]<<=16;r[T6]|=r[T3];sw(r[A2],r[T6]);
        r[T5]&=0xffffu;r[T8]<<=16;r[T8]|=r[T5];sw(r[A2]+0xcu,r[T8]);
        r[T0]=mfc2(9);r[T1]=mfc2(10);sw(r[A2]+0x10u,mfc2(11));
        r[T5]=lhu(r[A1]+0x14u);r[T6]=lw(r[A1]+0x18u);r[T2]=lw(r[A1]+0x1cu);r[T6]<<=16;r[T5]|=r[T6];
        mtc2(0,r[T5]);mtc2(1,r[T2]);
        cop2(0x0486012u);
        r[T4]<<=16;r[T0]&=0xffffu;r[T0]|=r[T4];sw(r[A2]+4u,r[T0]);
        r[T7]&=0xffffu;r[T1]<<=16;r[T1]|=r[T7];sw(r[A2]+8u,r[T1]);
        r[T0]=mfc2(25);r[T1]=mfc2(26);r[T2]=mfc2(27);
        r[T3]=lw(r[A0]+0x14u);r[T4]=lw(r[A0]+0x18u);r[T5]=lw(r[A0]+0x1cu);
        r[T0]+=r[T3];r[T1]+=r[T4];r[T2]+=r[T5];
        sw(r[A2]+0x14u,r[T0]);sw(r[A2]+0x18u,r[T1]);sw(r[A2]+0x1cu,r[T2]);
        r[V0]=r[A2];
    }
    // Split a long into a high part (>>15) and a low 15 bits, sign kept.
    void split(int v,int hi) {
        if((s32)r[v]<0) {r[v]=0u-r[v];r[hi]=sra(r[v],15);r[hi]=0u-r[hi];r[v]&=0x7fffu;r[v]=0u-r[v];}
        else {r[hi]=sra(r[v],15);r[v]&=0x7fffu;}
    }
    void times8(int v) {
        if((s32)r[v]<0) {r[v]=0u-r[v];r[v]<<=3;r[v]=0u-r[v];}
        else r[v]<<=3;
    }
    // 0x800b444c: ApplyMatrixLV: a2 = a0 * a1 (long vector; leaf).
    void apply_lv() {
        r[T0]=lw(r[A0]);r[T1]=lw(r[A0]+4u);r[T2]=lw(r[A0]+8u);r[T3]=lw(r[A0]+0xcu);r[T4]=lw(r[A0]+0x10u);
        ctc2(0,r[T0]);ctc2(1,r[T1]);ctc2(2,r[T2]);ctc2(3,r[T3]);ctc2(4,r[T4]);
        r[T0]=lw(r[A1]);r[T1]=lw(r[A1]+4u);r[T2]=lw(r[A1]+8u);
        split(T0,T3);split(T1,T4);split(T2,T5);
        mtc2(9,r[T3]);mtc2(10,r[T4]);mtc2(11,r[T5]);
        cop2(0x041E012u);
        r[T3]=mfc2(25);r[T4]=mfc2(26);r[T5]=mfc2(27);
        mtc2(9,r[T0]);mtc2(10,r[T1]);mtc2(11,r[T2]);
        cop2(0x049E012u);
        times8(T3);times8(T4);times8(T5);
        r[T0]=mfc2(25);r[T1]=mfc2(26);r[T2]=mfc2(27);
        r[T0]+=r[T3];r[T1]+=r[T4];r[T2]+=r[T5];
        sw(r[A2],r[T0]);sw(r[A2]+4u,r[T1]);sw(r[A2]+8u,r[T2]);
        r[V0]=r[A2];
    }
    // 0x80097b90: the child's translation: a1.t = a0.t + a0 * (vector a2).
    void joint_offset() {
        r[SP]-=0x30u;sw(r[SP]+0x20u,r[S0]);r[S0]=r[A0];sw(r[SP]+0x24u,r[S1]);r[S1]=r[A1];r[A1]=r[A2];
        sw(r[SP]+0x28u,r[RA]);
        r[A2]=r[SP]+0x10u;r[RA]=0x80097bb4u;apply_lv();
        r[V0]=lw(r[S0]+0x14u);r[V1]=lw(r[SP]+0x10u);r[V0]+=r[V1];sw(r[S1]+0x14u,r[V0]);
        r[V0]=lw(r[S0]+0x18u);r[V1]=lw(r[SP]+0x14u);r[V0]+=r[V1];sw(r[S1]+0x18u,r[V0]);
        r[V0]=lw(r[S0]+0x1cu);r[V1]=lw(r[SP]+0x18u);r[V0]+=r[V1];sw(r[S1]+0x1cu,r[V0]);
        r[RA]=lw(r[SP]+0x28u);r[S1]=lw(r[SP]+0x24u);r[S0]=lw(r[SP]+0x20u);r[SP]+=0x30u;
    }
    // 0x80010d60: the matrix at a0 into the table entry a1 (transposed packing).
    void table_copy() {
        r[V1]=0xffff0000u;
        r[T0]=lw(r[A0]);r[T1]=lw(r[A0]+4u);r[T2]=lw(r[A0]+8u);r[T3]=lw(r[A0]+0xcu);r[V0]=lw(r[A0]+0x10u);
        r[T4]=r[T0]&r[V1];r[T0]&=0xffffu;r[T5]=r[T2]&r[V1];r[T6]=r[T2]&0xffffu;
        r[A0]=r[T3]&r[V1];r[A0]|=r[T6];r[T3]&=0xffffu;r[T4]=r[T3]|r[T4];
        r[T6]=r[T1]&r[V1];r[T1]&=0xffffu;r[T0]|=r[T6];r[T1]=r[T5]|r[T1];
        sw(r[A1],r[T0]);sw(r[A1]+4u,r[T4]);sw(r[A1]+8u,r[A0]);sw(r[A1]+0xcu,r[T1]);
        sw(r[A1]+0x10u,r[V0]);
    }
    // 0x800b3d3c: normalize the long vector at a0 into a1 (ra kept in a3).
    void vnorm() {
        r[T0]=lw(r[A0]);r[T1]=lw(r[A0]+4u);r[T2]=lw(r[A0]+8u);
        r[A3]=r[RA];r[RA]=0x800b3d54u;vnorm_core();
        sw(r[A1],r[T0]);sw(r[A1]+4u,r[T1]);sw(r[A1]+8u,r[T2]);
        r[RA]=r[A3];
    }
    // 0x80067344: scale the long vector at a0 by its leading-zero count, then
    // normalize it into a1.
    void vscale_norm() {
        r[SP]-=0x30u;sw(r[SP]+0x28u,r[RA]);
        r[V0]=lw(r[A0]);sw(r[SP]+0x10u,r[V0]);r[V1]=lw(r[A0]+4u);
        if((s32)r[V0]<0) r[V0]=0u-r[V0];
        sw(r[SP]+0x14u,r[V1]);r[A0]=lw(r[A0]+8u);
        if((s32)r[V1]<0) r[V1]=0u-r[V1];
        sw(r[SP]+0x20u,r[V0]);r[V0]=slt(r[V0],r[V1]);
        {const bool z=!r[V0];sw(r[SP]+0x18u,r[A0]);if(!z) sw(r[SP]+0x20u,r[V1]);}
        r[V0]=lw(r[SP]+0x20u);
        if((s32)r[A0]<0) r[A0]=0u-r[A0];
        r[V1]=r[V0];r[V0]=slt(r[A0],r[V1]);
        {const bool nz=r[V0]!=0;r[V0]=sra(r[V1],12);if(!nz) {r[V1]=r[A0];r[V0]=sra(r[V1],12);}}
        sw(r[SP]+0x20u,r[V0]);
        mtc2(30,r[V0]);
        r[V0]=r[SP]+0x20u;sw(r[V0],mfc2(31));
        r[A0]=0x20u;r[V1]=lw(r[SP]+0x20u);r[V0]=lw(r[SP]+0x10u);r[A0]=r[A0]-r[V1];
        r[V0]=sra(r[V0],r[A0]);sw(r[SP]+0x10u,r[V0]);
        r[V0]=lw(r[SP]+0x14u);r[V1]=lw(r[SP]+0x18u);sw(r[SP]+0x20u,r[A0]);
        r[V0]=sra(r[V0],r[A0]);r[V1]=sra(r[V1],r[A0]);r[A0]=r[SP]+0x10u;sw(r[SP]+0x14u,r[V0]);
        sw(r[SP]+0x18u,r[V1]);r[RA]=0x8006740cu;vnorm();
        r[RA]=lw(r[SP]+0x28u);r[SP]+=0x30u;
    }
    // The shared head of 0x80097a44 / 0x800978f8: the frame, the normalized
    // (dir.z, 0, -dir.x) at sp+0x20.
    void aim_head(u32 ret) {
        r[SP]-=0x40u;sw(r[SP]+0x34u,r[S1]);r[S1]=r[A0];sw(r[SP]+0x30u,r[S0]);r[S0]=r[A1];sw(r[SP]+0x38u,r[RA]);
        r[V0]=lw(r[S0]+8u);r[A0]=r[SP]+0x20u;sw(r[SP]+0x24u,0u);sw(r[SP]+0x20u,r[V0]);
        r[V0]=lw(r[S0]);r[A1]=r[A0];r[V0]=0u-r[V0];
        sw(r[SP]+0x28u,r[V0]);r[RA]=ret;vnorm();
    }
    void aim_tail() {r[RA]=lw(r[SP]+0x38u);r[S1]=lw(r[SP]+0x34u);r[S0]=lw(r[SP]+0x30u);r[SP]+=0x40u;}
    // 0x80097a44: the matrix at a0 looking along the vector a1 (rows r, u, d).
    void aim_a() {
        psx_mod_function_entry(c,0x80097A44u);
        aim_head(0x80097a80u);
        r[V0]=lw(r[S0]+4u);r[A0]=lw(r[SP]+0x28u);mult(r[V0],r[A0]);r[A1]=lw(r[SP]+0x24u);r[V1]=mflo();
        r[V0]=lw(r[S0]+8u);mult(r[V0],r[A1]);r[A2]=mflo();r[V0]=r[V1]-r[A2];sw(r[SP]+0x10u,r[V0]);
        r[V0]=lw(r[S0]+8u);r[V1]=lw(r[SP]+0x20u);mult(r[V0],r[V1]);r[A2]=mflo();
        r[V0]=lw(r[S0]);mult(r[V0],r[A0]);r[T0]=mflo();r[V0]=r[A2]-r[T0];sw(r[SP]+0x14u,r[V0]);
        r[V0]=lw(r[S0]);mult(r[V0],r[A1]);r[A2]=mflo();
        r[V0]=lw(r[S0]+4u);mult(r[V0],r[V1]);r[A0]=r[SP]+0x10u;r[A1]=r[A0];r[V1]=mflo();r[V0]=r[A2]-r[V1];
        sw(r[SP]+0x18u,r[V0]);r[RA]=0x80097b10u;vscale_norm();
        r[V0]=lhu(r[SP]+0x20u);sh(r[S1],r[V0]);r[V0]=lhu(r[SP]+0x24u);sh(r[S1]+6u,r[V0]);
        r[V0]=lhu(r[SP]+0x28u);sh(r[S1]+0xcu,r[V0]);r[V0]=lhu(r[SP]+0x10u);sh(r[S1]+2u,r[V0]);
        r[V0]=lhu(r[SP]+0x14u);sh(r[S1]+8u,r[V0]);r[V0]=lhu(r[SP]+0x18u);sh(r[S1]+0xeu,r[V0]);
        r[V0]=lhu(r[S0]);sh(r[S1]+4u,r[V0]);r[V0]=lhu(r[S0]+4u);sh(r[S1]+0xau,r[V0]);
        r[V0]=lhu(r[S0]+8u);sh(r[S1]+0x10u,r[V0]);
        aim_tail();
    }
    // 0x800978f8: the one-arm variant (rows r, d, u).
    void aim_b() {
        aim_head(0x80097934u);
        r[A0]=lw(r[SP]+0x24u);r[V0]=lw(r[S0]+8u);mult(r[A0],r[V0]);r[V1]=lw(r[SP]+0x28u);r[A1]=mflo();
        r[V0]=lw(r[S0]+4u);mult(r[V1],r[V0]);r[A3]=mflo();r[V0]=r[A1]-r[A3];sw(r[SP]+0x10u,r[V0]);
        r[V0]=lw(r[S0]);mult(r[V1],r[V0]);r[V1]=lw(r[SP]+0x20u);r[A1]=mflo();
        r[V0]=lw(r[S0]+8u);mult(r[V1],r[V0]);r[A3]=mflo();r[V0]=r[A1]-r[A3];sw(r[SP]+0x14u,r[V0]);
        r[V0]=lw(r[S0]+4u);mult(r[V1],r[V0]);r[V1]=mflo();
        r[V0]=lw(r[S0]);mult(r[A0],r[V0]);r[A0]=r[SP]+0x10u;r[A1]=r[A0];r[A3]=mflo();r[V0]=r[V1]-r[A3];
        sw(r[SP]+0x18u,r[V0]);r[RA]=0x800979c4u;vscale_norm();
        r[V0]=lhu(r[SP]+0x20u);sh(r[S1],r[V0]);r[V0]=lhu(r[SP]+0x24u);sh(r[S1]+6u,r[V0]);
        r[V0]=lhu(r[SP]+0x28u);sh(r[S1]+0xcu,r[V0]);r[V0]=lhu(r[S0]);sh(r[S1]+2u,r[V0]);
        r[V0]=lhu(r[S0]+4u);sh(r[S1]+8u,r[V0]);r[V0]=lhu(r[S0]+8u);sh(r[S1]+0xeu,r[V0]);
        r[V0]=lhu(r[SP]+0x10u);sh(r[S1]+4u,r[V0]);r[V0]=lhu(r[SP]+0x14u);sh(r[S1]+0xau,r[V0]);
        r[V0]=lhu(r[SP]+0x18u);sh(r[S1]+0x10u,r[V0]);
        aim_tail();
    }
    // An aim helper: the native port, or (DNTTK_NATIVE_POSE_AIMS=guest) the game's code.
    void aim(u32 target,u32 ret) {
        if(aims_guest) {guest(target,ret);return;}
        r[RA]=ret;
        if(target==0x80097a44u) aim_a(); else aim_b();
    }
    // A guest call from the native: the game's own routine, returning to ret.
    void guest(u32 target,u32 ret) {
        r[RA]=ret;
        const auto g0=std::chrono::steady_clock::now();
        psx_mod_host_call_begin();
        psx_dispatch_call(c,target,ret);
        psx_mod_host_call_end();
        if(in_timing) {ns_guest+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-g0).count();++n_guest;}
        c->pc=0;
    }
    // The world translation of the joint just built (0x80098320 / 0x8009870c).
    void table_translation() {
        r[V0]=lbu(r[S0]+2u);r[V1]=lw(r[S4]+4u);r[V0]<<=5;r[V0]+=r[S3];r[V0]=lw(r[V0]+0x14u);r[V0]+=r[V1];sw(r[S6]+0x14u,r[V0]);
        r[V0]=lbu(r[S0]+2u);r[V1]=lw(r[S4]+8u);r[V0]<<=5;r[V0]+=r[S3];r[V0]=lw(r[V0]+0x18u);
    }
    // 0x80098204: the skeleton pose of actor a0 into the joint table a1.
    void pose() {
        if(!gte_ref) canon();
        r[SP]-=0x68u;
        sw(r[SP]+0x50u,r[S4]);r[S4]=r[A0];sw(r[SP]+0x58u,r[S6]);r[S6]=r[A1];sw(r[SP]+0x60u,r[RA]);
        sw(r[SP]+0x5cu,r[S7]);sw(r[SP]+0x54u,r[S5]);sw(r[SP]+0x4cu,r[S3]);sw(r[SP]+0x48u,r[S2]);
        sw(r[SP]+0x44u,r[S1]);sw(r[SP]+0x40u,r[S0]);
        r[V0]=lw(r[S4]+0x40u);r[S0]=r[V0]+0x44u;r[S7]=lbu(r[V0]);r[V0]=lbu(r[V0]+1u);
        r[S1]=r[S4];                                   // (a1 != 0: checked by the caller)
        r[V0]=r[S7]+r[V0];r[V0]=slti(r[V0],0x23);       // (< 0x23: checked)
        r[A0]=r[S4]+0x1cu;
        r[A1]=0x1f800000u;
        r[S3]=r[A1];r[V0]=r[S7]<<5;r[V0]+=0x20u;
        r[S5]=r[V0]+r[S3];r[RA]=0x800982d0u;rotmat();
        r[A0]=r[S0]+4u;r[A1]=r[S5];sw(r[S3]+0x14u,0u);sw(r[S3]+0x18u,0u);
        sw(r[S3]+0x1cu,0u);r[RA]=0x800982e8u;quatmat();
        r[A0]=0x1f800000u;sw(r[S5]+0x14u,0u);sw(r[S5]+0x18u,0u);sw(r[S5]+0x1cu,0u);
        r[A2]=lbu(r[S0]+2u);r[A1]=r[S5];r[A2]<<=5;
        r[A2]|=r[S3];r[RA]=0x8009830cu;compose();
        r[A0]=lbu(r[S0]+2u);r[A1]=r[S6];r[A0]<<=5;
        r[A0]|=r[S3];r[RA]=0x80098320u;table_copy();
        table_translation();
        r[S2]=1u;r[V0]+=r[V1];sw(r[S6]+0x18u,r[V0]);
        r[V0]=lbu(r[S0]+2u);r[V1]=lw(r[S4]+0xcu);r[V0]<<=5;r[V0]+=r[S3];r[V0]=lw(r[V0]+0x1cu);
        r[A0]=lw(r[S6]+0x18u);r[V0]+=r[V1];sw(r[S6]+0x1cu,r[V0]);
        r[V0]=slt(r[S2],r[S7]);
        sw(r[S4]+0x10u,r[A0]);
        ++joints_this;
        if(!r[V0]) goto done;
        r[S6]+=0x20u;r[S0]+=0x28u;
        for(;;) {
            ++joints_this;
            // 0x80098394: which aim joint, by actor type
            r[V1]=lhu(r[S4]+0x2cu);
            r[V0]=slti(r[V1],0x3f);r[A0]=1u;
            if(!r[V0]) {
                r[V0]=0x350u;
                if(r[V1]==r[V0]) {r[V0]=slti(r[V1],0x351);goto t83f4;}
                r[V0]=slti(r[V1],0x351);
                {const u32 taken=!r[V0];r[V0]=0x74u;
                 if(taken) {r[V0]=0x421u;if(r[V1]!=r[V0]) goto t84c4;goto t83f4;}}
                if(r[V1]==r[V0]) goto t83f4;
                goto t84c4;
            }
            r[V0]=slti(r[V1],0x3d);
            {const u32 taken=!r[V0];r[V0]=0x32u;if(taken) goto t8438;}
            if(r[V1]==r[V0]) goto t83f4;
            goto t84c4;
        t83f4:
            r[V0]=lw(r[S4]+0x40u);r[V0]=lbu(r[V0]+0x34u);
            {const bool ne=r[S2]!=r[V0];r[V0]=r[A0]&0xffffu;if(ne) goto t8580;}
            r[V0]=lw(r[S1]+0x140u);
            {const bool z=!r[V0];r[A1]=r[S1]+0x144u;if(z) goto t857c;}
            r[A0]=lbu(r[S0]+2u);r[A0]<<=5;r[A0]|=r[S3];++aims_this;++kind_this[0];aim(0x80097a44u,0x80098430u);
            r[A0]=0u;goto t857c;
        t8438:
            r[V0]=lw(r[S4]+0x40u);r[V0]=lbu(r[V0]+0x34u);
            if(r[S2]!=r[V0]) goto t847c;
            r[V0]=lw(r[S1]+0x120u);
            {const bool z=!r[V0];r[A1]=r[S1]+0x124u;if(z) goto t847c;}
            r[A0]=lbu(r[S0]+2u);r[A0]<<=5;r[A0]|=r[S3];++aims_this;++kind_this[0];aim(0x80097a44u,0x80098474u);
            r[A0]=0u;goto t857c;
        t847c:
            r[V0]=lw(r[S4]+0x40u);r[V0]=lbu(r[V0]+0x2fu);
            if(r[S2]!=r[V0]) goto t84b0;
            r[V0]=lw(r[S1]+0x160u);
            {const bool z=!r[V0];r[A1]=r[S1]+0x164u;if(z) goto t84b0;}
            r[A0]=lbu(r[S0]+2u);r[A0]<<=5;goto t8570;
        t84b0:
            r[V0]=lw(r[S4]+0x40u);r[V0]=lbu(r[V0]+0x32u);goto t8548;
        t84c4:
            r[V0]=lw(r[S4]+0x40u);r[V0]=lbu(r[V0]+0x34u);
            if(r[S2]!=r[V0]) goto t8508;
            r[V0]=lw(r[S1]+0x120u);
            {const bool z=!r[V0];r[A1]=r[S1]+0x124u;if(z) goto t8508;}
            r[A0]=lbu(r[S0]+2u);r[A0]<<=5;r[A0]|=r[S3];++aims_this;++kind_this[0];aim(0x80097a44u,0x80098500u);
            r[A0]=0u;goto t857c;
        t8508:
            r[V0]=lw(r[S4]+0x40u);r[V0]=lbu(r[V0]+0x2eu);
            if(r[S2]!=r[V0]) goto t853c;
            r[V0]=lw(r[S1]+0x160u);
            {const bool z=!r[V0];r[A1]=r[S1]+0x164u;if(z) goto t853c;}
            r[A0]=lbu(r[S0]+2u);r[A0]<<=5;goto t8570;
        t853c:
            r[V0]=lw(r[S4]+0x40u);r[V0]=lbu(r[V0]+0x31u);
        t8548:
            {const bool ne=r[S2]!=r[V0];r[V0]=r[A0]&0xffffu;if(ne) goto t8580;}
            r[V0]=lw(r[S1]+0x140u);
            {const bool z=!r[V0];r[A1]=r[S1]+0x144u;if(z) goto t857c;}
            r[A0]=lbu(r[S0]+2u);r[A0]<<=5;
        t8570:
            r[A0]=r[S3]|r[A0];++aims_this;++kind_this[1];aim(0x800978f8u,0x80098578u);
            r[A0]=0u;
        t857c:
            r[V0]=r[A0]&0xffffu;
        t8580:
            if(!r[V0]) {
                // 0x800986dc: an aim helper built the rotation; the offset only
                r[A1]=lbu(r[S0]+2u);r[A2]=r[S0]+0x14u;r[A1]<<=5;r[A0]=r[A1]-0x20u;r[A0]=r[S3]+r[A0];
                r[A1]=r[S3]|r[A1];r[RA]=0x800986f8u;joint_offset();
            } else {
                r[A0]=r[S0]+4u;r[A1]=r[S5];r[RA]=0x80098594u;quatmat();
                r[V0]=lw(r[S0]+0x14u);sw(r[S5]+0x14u,r[V0]);
                r[V0]=lw(r[S0]+0x18u);sw(r[S5]+0x18u,r[V0]);
                r[V0]=lw(r[S0]+0x1cu);sw(r[S5]+0x1cu,r[V0]);
                r[A2]=lbu(r[S0]+2u);r[A1]=r[S5];r[A2]<<=5;r[A0]=r[A2]-0x20u;r[A0]=r[S3]+r[A0];
                r[A2]=r[S3]|r[A2];r[RA]=0x800985d4u;compose();
                r[V0]=lw(r[S4]+0x40u);r[V0]=lbu(r[V0]+0x2du);
                if(r[S2]==r[V0]) {
                    r[V0]=lw(r[S1]+0x140u);
                    const bool z=!r[V0];r[A1]=r[SP]+0x30u;
                    if(!z) head_aim();
                }
            }
            // 0x800986f8
            r[A0]=lbu(r[S0]+2u);r[A1]=r[S6];r[A0]<<=5;
            r[A0]=r[S3]|r[A0];r[RA]=0x8009870cu;table_copy();
            table_translation();
            r[V0]+=r[V1];sw(r[S6]+0x18u,r[V0]);
            r[V0]=lbu(r[S0]+2u);r[V1]=lw(r[S4]+0xcu);r[V0]<<=5;r[V0]+=r[S3];r[V0]=lw(r[V0]+0x1cu);
            r[V0]+=r[V1];r[V1]=lw(r[S6]+0x18u);sw(r[S6]+0x1cu,r[V0]);
            r[V0]=lw(r[S4]+0x10u);r[V0]=slt(r[V0],r[V1]);
            if(r[V0]) sw(r[S4]+0x10u,r[V1]);
            r[S6]+=0x20u;r[S2]+=1u;r[V0]=slt(r[S2],r[S7]);
            r[S0]+=0x28u;
            if(!r[V0]) break;
        }
    done:
        r[V0]=0u;
        r[RA]=lw(r[SP]+0x60u);r[S7]=lw(r[SP]+0x5cu);r[S6]=lw(r[SP]+0x58u);r[S5]=lw(r[SP]+0x54u);
        r[S4]=lw(r[SP]+0x50u);r[S3]=lw(r[SP]+0x4cu);r[S2]=lw(r[SP]+0x48u);r[S1]=lw(r[SP]+0x44u);
        r[S0]=lw(r[SP]+0x40u);
        r[SP]+=0x68u;
    }
    // Wrap a half to (-0x800, 0x800] as the pose does at 0x8009862c / 0x80098694.
    void wrap_half(u32 off) {
        r[V0]=r[V1]<<16;r[A0]=sra(r[V0],16);r[V0]=slti(r[A0],-0x7ff);
        const bool lo=r[V0]!=0;
        sh(r[SP]+off,r[V1]);
        if(lo) {r[V0]=r[V1]+0x1000u;sh(r[SP]+off,r[V0]);return;}
        r[V0]=slti(r[A0],0x801);
        const bool ok=r[V0]!=0;
        r[V0]=r[V1]-0x1000u;
        if(!ok) sh(r[SP]+off,r[V0]);
    }
    // 0x800985fc: the head turns towards the actor's target (+0x144).
    void head_aim() {
        ++aims_this;++kind_this[2];
        r[A0]=lbu(r[S0]+2u);r[A0]<<=5;r[A0]=r[S3]|r[A0];guest(0x8002b328u,0x80098610u);
        r[A0]=r[S1]+0x144u;r[A1]=r[SP]+0x38u;guest(0x80066f88u,0x8009861cu);
        r[V1]=lhu(r[SP]+0x38u);r[V0]=lhu(r[S4]+0x1cu);r[V1]=r[V1]-r[V0];
        wrap_half(0x38u);
        r[V1]=lh(r[SP]+0x38u);
        r[V0]=r[V1]<<1;r[V0]+=r[V1];r[V0]<<=4;r[V0]-=r[V1];r[V0]<<=3;r[V0]-=r[V1];r[V0]<<=3;
        if((s32)r[V0]<0) r[V0]+=0xfffu;
        r[V1]=lhu(r[SP]+0x30u);r[V0]=sra(r[V0],12);r[V1]+=r[V0];
        wrap_half(0x30u);
        r[A1]=lbu(r[S0]+2u);r[A0]=r[SP]+0x30u;r[A1]<<=5;
        r[A1]=r[S3]|r[A1];r[RA]=0x800986d4u;rotmat();
    }
};

// Every routine the native replaces, and the entries whose text must be the
// compiled image's (0x800b3ad8 is the sine core inside 0x800b3a9c's range).
constexpr u32 replaced[]={0x80098204u,0x8002ae14u,0x800b3a9cu,0x800b3b6cu,0x8002a5acu,0x800b3e5cu,
                          0x800b3d9cu,0x800b42ecu,0x80010d60u,0x80097b90u,0x800b444cu,
                          0x80097a44u,0x800978f8u,0x80067344u,0x800b3d3cu};

bool text_ok() {
    for(u32 a:replaced) if(!psx_game_text_native_ok(a)) return false;
    return true;
}

void charge() {
    const int64_t n=(int64_t)cyc_base+(int64_t)cyc_joint*joints_this+(int64_t)cyc_aim*aims_this;
    if(n>0) {psx_cyc_batch_flush();psx_advance_cycles((u32)n);}
}

uint64_t exceptions() {uint64_t e=0;psx_get_freeze_diag(nullptr,nullptr,nullptr,nullptr,&e,nullptr);return e;}
uint64_t cycles_now() {psx_cyc_batch_flush();return psx_get_cycle_count();}

struct Image {std::vector<uint8_t> ram;std::vector<u32> pad,pool;};
void take(Image& m) {
    m.ram.assign(g_psx_ram,g_psx_ram+0x200000);
    m.pad.resize(256);for(u32 i=0;i<256;++i) m.pad[i]=psx_read_word(0x1f800000u+4u*i);
    const u32 n=enemy_pool_hi>enemy_pool_lo ? (enemy_pool_hi-enemy_pool_lo)/4u : 0u;
    m.pool.resize(n);for(u32 i=0;i<n;++i) m.pool[i]=psx_read_word(enemy_pool_lo+4u*i);
}
void put(const Image& m) {
    std::memcpy(g_psx_ram,m.ram.data(),0x200000);
    for(u32 i=0;i<256;++i) psx_write_word(0x1f800000u+4u*i,m.pad[i]);
    for(u32 i=0;i<(u32)m.pool.size();++i) psx_write_word(enemy_pool_lo+4u*i,m.pool[i]);
}

// Solve the 3x3 normal equations for y = B + J*j + A*a.
bool fit(double& b,double& jj,double& aa) {
    double m[3][4]={{ls[0],ls[1],ls[2],ls[6]},{ls[1],ls[3],ls[4],ls[7]},{ls[2],ls[4],ls[5],ls[8]}};
    for(int i=0;i<3;++i) {
        int p=i;for(int k=i+1;k<3;++k) if(std::fabs(m[k][i])>std::fabs(m[p][i])) p=k;
        if(std::fabs(m[p][i])<1e-9) return false;
        for(int k=0;k<4;++k) std::swap(m[i][k],m[p][k]);
        for(int k=0;k<3;++k) if(k!=i) {const double f=m[k][i]/m[i][i];for(int q=0;q<4;++q) m[k][q]-=f*m[i][q];}
    }
    b=m[0][3]/m[0][0];jj=m[1][3]/m[1][1];aa=m[2][3]/m[2][2];return true;
}

void report() {
    double b=0,jj=0,aa=0;
    if(fit(b,jj,aa)) std::fprintf(stderr,"[native pose] cycle fit (original less nested guest calls): %.1f per call + %.1f per joint + %.1f per aim joint\n",b,jj,aa);
    if(cycle_samples) std::fprintf(stderr,"[native pose] host time per call: original %.1f us, native %.1f us (of which nested guest calls %.1f us, %.2f a call)\n",ns_orig/1e3/cycle_samples,ns_native/1e3/cycle_samples,ns_guest/1e3/checks,(double)n_guest/checks);
    std::fprintf(stderr,"[native pose] exact by caller: drawing (ra 80033000) %llu, other %llu; aim joints exact: 80097A44 %llu, 800978F8 %llu, head %llu\n",
                 (unsigned long long)exact_draw,(unsigned long long)exact_other,(unsigned long long)kind[0],(unsigned long long)kind[1],(unsigned long long)kind[2]);
    std::fprintf(stderr,"[native pose] calls %llu, checks %llu: exact %llu, diverged %llu, skipped (interrupt) %llu;"
                 " original cycles %llu over %llu joints, %llu aim joints (%.1f per call, %.1f per joint; %llu outliers)\n",
                 (unsigned long long)calls,(unsigned long long)checks,(unsigned long long)check_exact,
                 (unsigned long long)check_diverged,(unsigned long long)check_skipped,
                 (unsigned long long)orig_cycles,(unsigned long long)orig_joints,(unsigned long long)orig_aims,
                 cycle_samples?(double)orig_cycles/(double)cycle_samples:0.0,
                 orig_joints?(double)orig_cycles/(double)orig_joints:0.0,(unsigned long long)cycle_outliers);
}

// Run the original, then the native from the same state; compare; keep the original.
int checked(CPUState* c) {
    ++checks;
    const u32 ret=c->gpr[RA];
    const CPUState c0=*c;
    static Image before,orig,mine;
    take(before);
    const uint64_t e0=exceptions(),k0=cycles_now();
    const auto h0=std::chrono::steady_clock::now();
    in_check=true;
    psx_mod_host_call_begin();
    psx_dispatch_call(c,0x80098204u,ret);
    psx_mod_host_call_end();
    in_check=false;
    const auto h1=std::chrono::steady_clock::now();
    const uint64_t k1=cycles_now();
    if(exceptions()!=e0) {++check_skipped;c->pc=ret;return 1;}
    const CPUState c1=*c;
    take(orig);
    put(before);
    std::memcpy(c->gpr,c0.gpr,sizeof c->gpr);c->hi=c0.hi;c->lo=c0.lo;
    std::memcpy(c->gte_data,c0.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c0.gte_ctrl,sizeof c->gte_ctrl);
    joints_this=aims_this=0;kind_this[0]=kind_this[1]=kind_this[2]=0;
    const uint64_t k2=cycles_now();
    const auto h2=std::chrono::steady_clock::now();
    in_timing=true;
    Ctx x{c,c->gpr};x.pose();
    in_timing=false;
    const auto h3=std::chrono::steady_clock::now();
    const uint64_t k3=cycles_now();
    if(fault) sw(c0.gpr[A1]+2u,lw(c0.gpr[A1]+2u)^1u);
    const uint64_t e1=exceptions();
    take(mine);
    char what[200]="";
    for(int i=1;i<32 && !*what;++i) if(c->gpr[i]!=c1.gpr[i]) std::snprintf(what,sizeof what,"gpr %d %08X vs %08X",i,c->gpr[i],c1.gpr[i]);
    if(!*what && (c->hi!=c1.hi || c->lo!=c1.lo)) std::snprintf(what,sizeof what,"hi/lo %08X/%08X vs %08X/%08X",c->hi,c->lo,c1.hi,c1.lo);
    for(int i=0;i<32 && !*what;++i) if(c->gte_data[i]!=c1.gte_data[i]) std::snprintf(what,sizeof what,"gte data %d %08X vs %08X",i,c->gte_data[i],c1.gte_data[i]);
    for(int i=0;i<32 && !*what;++i) if(c->gte_ctrl[i]!=c1.gte_ctrl[i]) std::snprintf(what,sizeof what,"gte ctrl %d %08X vs %08X",i,c->gte_ctrl[i],c1.gte_ctrl[i]);
    for(u32 i=0;i<0x200000u && !*what;i+=4) if(std::memcmp(&mine.ram[i],&orig.ram[i],4)) {
        u32 a,b;std::memcpy(&a,&mine.ram[i],4);std::memcpy(&b,&orig.ram[i],4);
        std::snprintf(what,sizeof what,"ram %08X %08X vs %08X (sp %08X)",0x80000000u+i,a,b,c0.gpr[SP]);
    }
    for(u32 i=0;i<256 && !*what;++i) if(mine.pad[i]!=orig.pad[i]) std::snprintf(what,sizeof what,"scratch %08X %08X vs %08X",0x1f800000u+4*i,mine.pad[i],orig.pad[i]);
    for(u32 i=0;i<(u32)mine.pool.size() && !*what;++i) if(mine.pool[i]!=orig.pool[i]) std::snprintf(what,sizeof what,"pool %08X %08X vs %08X",enemy_pool_lo+4*i,mine.pool[i],orig.pool[i]);
    if(e1!=e0) {++check_skipped;}
    else if(*what) {
        ++check_diverged;
        if(check_diverged<=20) std::fprintf(stderr,"[native pose] divergence (actor %08X, ra %08X, %u joints, %u aims): %s\n",c0.gpr[A0],ret,joints_this,aims_this,what);
    } else {
        ++check_exact;(ret==0x80033000u?exact_draw:exact_other)++;for(int i=0;i<3;++i) kind[i]+=kind_this[i];
        // The overclock can move the counter back at a service: signed deltas,
        // implausible samples left out of the cycle figures.
        const int64_t d0=(int64_t)(k1-k0),d1=(int64_t)(k3-k2);
        if(d0<0 || d1<0 || d0>4000000 || d1>4000000) ++cycle_outliers;
        else {
        ns_orig+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(h1-h0).count();
        ns_native+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(h3-h2).count();
        orig_cycles+=(uint64_t)d0;orig_joints+=joints_this;orig_aims+=aims_this;++cycle_samples;
        const double j=joints_this,a=aims_this,y=(double)d0-(double)d1;
        ls[0]+=1;ls[1]+=j;ls[2]+=a;ls[3]+=j*j;ls[4]+=j*a;ls[5]+=a*a;ls[6]+=y;ls[7]+=j*y;ls[8]+=a*y;
        }
    }
    // Keep the original's result.
    put(orig);
    std::memcpy(c->gpr,c1.gpr,sizeof c->gpr);c->hi=c1.hi;c->lo=c1.lo;
    std::memcpy(c->gte_data,c1.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c1.gte_ctrl,sizeof c->gte_ctrl);
    c->pc=ret;
    if(checks%2000==0) report();
    return 1;
}

int native_pose(CPUState* c,u32) {
    if(in_check) return 0;
    const u32 actor=c->gpr[A0];
    if(!c->gpr[A1]) return 0;                         // no table: the game's report path
    const u32 model=lw(actor+0x40u);
    if((s32)(lbu(model)+lbu(model+1u))>=0x23) return 0;  // too many joints: the report path
    if(!text_ok()) return 0;
    ++calls;
    if(check_on && calls%check_every==0) return checked(c);
    const auto t0=time_on ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    if(run_orig) {   // DNTTK_NATIVE_POSE=orig: the original through this entry (timing A/B)
        const u32 ret=c->gpr[RA];
        in_check=true;psx_mod_host_call_begin();psx_dispatch_call(c,0x80098204u,ret);psx_mod_host_call_end();in_check=false;
        c->pc=ret;
    } else {
        joints_this=aims_this=0;
        Ctx x{c,c->gpr};
        x.pose();
        c->pc=c->gpr[RA];
        charge();
    }
    if(time_on) {
        t_ns+=(uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count();
        if(++t_calls%2000==0) std::fprintf(stderr,"[native pose] %s: %.2f us a call over %llu calls\n",run_orig?"original":"native",t_ns/1e3/t_calls,(unsigned long long)t_calls);
    }
    return 1;
}

#include "native_hit.inc"   // D17BF12: the actor hit test, on this file's Ctx
#include "native_draw.inc"  // D17BF8A: the actor renderer, on the hit test's HitCtx
#include "native_ctl.inc"   // D17BF8C: the class 6 controller shell
#include "debris_clock.inc"  // D23AS: cosmetic debris off the emulated clock
#include "view_clock.inc"  // D23AW: the view composition off the emulated clock

} // namespace

void native_pose_activate() {
    const char* t=std::getenv("DNTTK_NATIVE_POSE");
    if(t && t[0]=='0' && !t[1]) return;
    run_orig=t && !std::strcmp(t,"orig");
    if(const char* k=std::getenv("DNTTK_NATIVE_POSE_TIME")) time_on=k[0]=='1';
    if(const char* k=std::getenv("DNTTK_NATIVE_POSE_CHECK")) {
        check_every=std::strtoull(k,nullptr,10);check_on=check_every>0;
    }
    if(const char* k=std::getenv("DNTTK_NATIVE_POSE_FAULT")) fault=std::atoi(k);
    if(const char* k=std::getenv("DNTTK_NATIVE_POSE_GTE")) gte_ref=!std::strcmp(k,"ref");
    if(const char* k=std::getenv("DNTTK_NATIVE_POSE_AIMS")) aims_guest=!std::strcmp(k,"guest");
    if(const char* k=std::getenv("DNTTK_NATIVE_POSE_CYC")) {
        int b=0,j=0,a=0;if(std::sscanf(k,"%d,%d,%d",&b,&j,&a)>=1) {cyc_base=b;cyc_joint=j;cyc_aim=a;}
    }
    if(!dirty_ram_register_native_function(0x80098204u,native_pose))
        std::fprintf(stderr,"ttk: native pose refused\n");
    else if((pose_registered=true)) std::fprintf(stderr,"ttk: native skeleton pose 0x80098204 (cycle charge %d + %d a joint + %d an aim joint%s)\n",
                      cyc_base,cyc_joint,cyc_aim,run_orig?"; developer: the original through the entry":"");
    std::atexit([]{if(check_on) report();});
}

// D17BF12: the native actor hit test 0x80076330 (native_hit.inc). After
// native_pose_activate, whose pose it calls directly.
void native_hit_activate() {
    const char* t=std::getenv("DNTTK_NATIVE_HIT");
    if(t && t[0]=='0' && !t[1]) return;
    hit_run_orig=t && !std::strcmp(t,"orig");
    if(const char* k=std::getenv("DNTTK_NATIVE_HIT_TIME")) hit_time_on=k[0]=='1';
    if(const char* k=std::getenv("DNTTK_NATIVE_HIT_CHECK")) {
        hit_check_every=std::strtoull(k,nullptr,10);hit_check_on=hit_check_every>0;
    }
    if(const char* k=std::getenv("DNTTK_NATIVE_HIT_FAULT")) hit_fault=std::atoi(k);
    if(const char* k=std::getenv("DNTTK_NATIVE_HIT_CYC")) {
        int b=0,i=0,d=0;if(std::sscanf(k,"%d,%d,%d",&b,&i,&d)>=1) {hit_cyc_base=b;hit_cyc_insn_m=i;hit_cyc_div=d;}
    }
    if(!dirty_ram_register_native_function(0x80076330u,native_hit))
        std::fprintf(stderr,"ttk: native hit test refused\n");
    else std::fprintf(stderr,"ttk: native actor hit test 0x80076330 (cycle charge %d + %d.%03d an instruction + %d a divide%s%s)\n",
                      hit_cyc_base,hit_cyc_insn_m/1000,hit_cyc_insn_m%1000,hit_cyc_div,pose_registered?"":"; the pose as a guest call",
                      hit_run_orig?"; developer: the original through the entry":"");
    std::atexit([]{if(hit_check_on || hit_time_on) hit_report();});
}


// D17BF8A: the native actor renderer 0x80032e78 (native_draw.inc). After
// native_hit_activate: it reuses the hit test's and pose's leaves.
void native_draw_activate() {
    const char* t=std::getenv("DNTTK_NATIVE_DRAW");
    if(t && t[0]=='0' && !t[1]) return;
    // The developer cost bound (DNTTK_CROWD_DRAW_BOUND, enemy_reach.inc) holds the same entry.
    if(const char* b=std::getenv("DNTTK_CROWD_DRAW_BOUND"); b && !std::strcmp(b,"1")) return;
    draw_run_orig=t && !std::strcmp(t,"orig");
    if(const char* k=std::getenv("DNTTK_NATIVE_DRAW_TIME")) draw_time_on=k[0]=='1';
    if(const char* k=std::getenv("DNTTK_NATIVE_DRAW_CHECK")) {
        draw_check_every=std::strtoull(k,nullptr,10);draw_check_on=draw_check_every>0;
    }
    if(const char* k=std::getenv("DNTTK_NATIVE_DRAW_FAULT")) draw_fault=std::atoi(k);
    if(const char* k=std::getenv("DNTTK_NATIVE_DRAW_CYC")) {
        int b=0,i=0;if(std::sscanf(k,"%d,%d",&b,&i)>=1) {draw_cyc_base=b;draw_cyc_insn_m=i;}
    }
    if(!dirty_ram_register_native_function(0x80032e78u,native_draw))
        std::fprintf(stderr,"ttk: native actor renderer refused\n");
    else std::fprintf(stderr,"ttk: native actor renderer 0x80032e78 (cycle charge %d + %d.%03d an instruction%s)\n",
                      draw_cyc_base,draw_cyc_insn_m/1000,draw_cyc_insn_m%1000,draw_run_orig?"; developer: the original through the entry":"");
    std::atexit([]{if(draw_check_on || draw_time_on) draw_report();});
}

// D17BF8C: the class 6 controller shell 0x80065040 (native_ctl.inc).
void native_ctl_activate() {
    // Developer only until the medium brain uses it: by itself the exact shell
    // changes nothing (DNTTK_NATIVE_CTL=1, or the profile).
    const char* t=std::getenv("DNTTK_NATIVE_CTL");
    if(!(t && t[0]=='1') && !std::getenv("DNTTK_NATIVE_CTL_PROFILE")) return;
    if(const char* k=std::getenv("DNTTK_NATIVE_CTL_PROFILE")) ctl_profile_on=k[0]=='1';
    if(const char* k=std::getenv("DNTTK_NATIVE_CTL_CHECK")) ctl_check_every=std::strtoull(k,nullptr,10);
    if(const char* k=std::getenv("DNTTK_NATIVE_CTL_FAULT")) ctl_fault=std::atoi(k);
    if(ctl_profile_on) dirty_ram_register_native_function(0x8005a210u,native_anim);
    if(!dirty_ram_register_native_function(0x80065040u,native_ctl))
        std::fprintf(stderr,"ttk: native class 6 controller refused\n");
    else std::fprintf(stderr,"ttk: native class 6 controller shell 0x80065040%s\n",ctl_profile_on?" (developer profile)":"");
}

uint64_t replay_blended_parts();
// D23AS: redraws blend the particles (frame_replay.cpp) while the feature is on.
bool debris_blend_on() {
    static const bool off=[]{const char* t=std::getenv("DNTTK_PARTICLE_BLEND");return t && t[0]=='0' && !t[1];}();
    return debris::on && !off;
}
uint32_t debris_particle_generation(uint32_t rec) {
    const auto it=debris::generation.find(rec);
    return it==debris::generation.end() ? 0u : it->second;
}

// D23AX: sprite rounds blended in the redraws (frame_replay.cpp). The pool
// allocator 0x8006cd34 (from the launchers 0x800718ac and 0x8007177c; pool
// 0x800da978, 96 records of 0x60) runs through its entry exactly as before,
// billed, and stamps the record it returns with a new generation, so a
// reused record is never blended from the projectile it held before.
namespace rounds {
PSX_RL u32 gen[96]; PSX_RL_COPY(gen)
u32 made=0;PSX_RL uint32_t loads_seen=0; PSX_RL_COPY(loads_seen)
bool in_alloc=false;
int alloc(CPUState* c,u32) {
    if(c->write_word!=psx_write_word || in_alloc) return 0;
    const u32 ret=c->gpr[RA];
    in_alloc=true;psx_mod_host_call_begin();
    psx_dispatch_call(c,0x8006cd34u,ret);
    psx_mod_host_call_end();in_alloc=false;
    c->pc=ret;
    const u32 r=c->gpr[V0];
    if(r>=0x800da978u && r<0x800da978u+96u*0x60u && !((r-0x800da978u)%0x60u)) gen[(r-0x800da978u)/0x60u]=++made;
    return 1;
}
}
uint32_t round_generation(uint32_t rec) {
    const uint32_t l=psx_mod_savestate_loads();
    if(l!=rounds::loads_seen) {rounds::loads_seen=l;std::memset(rounds::gen,0,sizeof rounds::gen);}
    if(rec<0x800da978u || rec>=0x800da978u+96u*0x60u) return 0;
    return rounds::gen[(rec-0x800da978u)/0x60u];
}
// DNTTK_ROUND_BLEND=0 keeps sprite rounds at the game rate (A/B).
bool round_blend_activate() {
    const char* t=std::getenv("DNTTK_ROUND_BLEND");
    if(t && t[0]=='0' && !t[1]) return false;
    if(!dirty_ram_register_native_function(0x8006cd34u,rounds::alloc)) {std::fprintf(stderr,"ttk: projectile pool allocator refused\n");return false;}
    std::fprintf(stderr,"ttk: sprite rounds blended in the redraws (pool allocator 0x8006cd34)\n");
    return true;
}

// D23AS: the particle walk 0x8008ee34 (debris_clock.inc). DNTTK_DEBRIS_CLOCK=0
// leaves the original walk; DNTTK_DEBRIS_CENSUS=1 adds the developer census.
void debris_clock_activate() {
    const char* t=std::getenv("DNTTK_DEBRIS_CLOCK");
    if(t && t[0]=='0' && !t[1]) return;
    debris::census=std::getenv("DNTTK_DEBRIS_CENSUS")!=nullptr;
    if(const char* k=std::getenv("DNTTK_DEBRIS_CHECK")) debris::check_every=std::max(1,std::atoi(k));
    if(const char* k=std::getenv("DNTTK_CASING_CLOCK")) debris::trails=!(k[0]=='0' && !k[1]);   // D23AV A/B
    if(!dirty_ram_register_native_function(0x8008ee34u,debris::walk)) {std::fprintf(stderr,"ttk: particle walk refused\n");return;}
    if(!dirty_ram_register_native_function(0x8008f150u,debris::create)) {
        dirty_ram_register_native_function(0x8008ee34u,nullptr);std::fprintf(stderr,"ttk: particle creator refused\n");return;
    }
    for(u32 a:debris::effect_draws)
        if(!dirty_ram_register_native_function(a,debris::effect_draw)) std::fprintf(stderr,"ttk: effect draw %08x refused\n",a);
    static const bool shatter_off=[]{const char* t=std::getenv("DNTTK_SHATTER_CLOCK");return t && t[0]=='0' && !t[1];}();
    if(!shatter_off) for(u32 a:debris::shatter_work)   // D23AT (DNTTK_SHATTER_CLOCK=0: billed, A/B)
        if(!dirty_ram_register_native_function(a,debris::shatter_call)) std::fprintf(stderr,"ttk: shatter %08x refused\n",a);
    if(const char* f=std::getenv("DNTTK_CYCLE_FUNCS"))   // developer meter
        for(const char* q=f;*q;) {char* e=nullptr;const u32 a=(u32)std::strtoul(q,&e,16);if(e==q) break;
            if(!dirty_ram_register_native_function(a,debris::cycle_fn)) std::fprintf(stderr,"ttk: cycle meter %08x refused\n",a);
            q=*e?e+1:e;}
    debris::on=true;
    std::fprintf(stderr,"ttk: cosmetic debris off the emulated clock (particle walk 0x8008ee34, creator 0x8008f150)%s\n",debris::census?" (developer census)":"");
    std::atexit([]{debris::report();std::fprintf(stderr,"[debris] particle in-betweens sent to redraws %llu\n",(unsigned long long)replay_blended_parts());});
}

// D23AW: the view composition 0x80026164 off the emulated clock
// (view_clock.inc). DNTTK_VIEW_CLOCK=0 keeps it billed (A/B);
// DNTTK_VIEW_AUDIT=N audits N updates of the composition, or of the routine
// DNTTK_VIEW_AUDIT_FN names (developer).
void view_clock_activate() {
    if(const char* k=std::getenv("DNTTK_VIEW_AUDIT")) viewclk::audit_left=std::max(0,std::atoi(k));
    if(const char* k=std::getenv("DNTTK_VIEW_AUDIT_FN")) viewclk::audit_fn=(u32)std::strtoul(k,nullptr,16);
    viewclk::audit_file=std::getenv("DNTTK_VIEW_AUDIT_FILE");
    if(const char* k=std::getenv("DNTTK_VIEW_CHECK")) viewclk::check_every=std::max(0,std::atoi(k));
    viewclk::check_trace=viewclk::check_every && std::getenv("DNTTK_VIEW_CHECK_TRACE");
    viewclk::check_same=viewclk::check_every && std::getenv("DNTTK_VIEW_CHECK_SAME");
    const char* t=std::getenv("DNTTK_VIEW_CLOCK");
    viewclk::on=!(t && t[0]=='0' && !t[1]);
    if(viewclk::audit_left && viewclk::audit_fn!=0x80026164u
       && !dirty_ram_register_native_function(viewclk::audit_fn,viewclk::audited))
        std::fprintf(stderr,"ttk: view audit routine %08x refused\n",viewclk::audit_fn);
    if(!viewclk::on && !viewclk::audit_left) return;
    if(!dirty_ram_register_native_function(0x80026164u,viewclk::comp)) {
        std::fprintf(stderr,"ttk: view composition entry refused\n");viewclk::on=false;return;
    }
    if(viewclk::on) for(u32 a:viewclk::bill_calls)
        if(!dirty_ram_register_native_function(a,viewclk::billed)) {
            // Without the carve-out the composition stays billed.
            std::fprintf(stderr,"ttk: view carve-out %08x refused; composition stays billed\n",a);viewclk::on=false;
        }
    if(viewclk::on) std::fprintf(stderr,"ttk: view composition 0x80026164 off the emulated clock\n");
    if(viewclk::audit_left) std::fprintf(stderr,"ttk: developer view audit of %08x for %d updates\n",viewclk::audit_fn,viewclk::audit_left);
    std::atexit([]{viewclk::report();});
}

} // namespace ttk
