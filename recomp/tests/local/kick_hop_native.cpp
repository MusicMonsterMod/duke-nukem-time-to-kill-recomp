// D12F: tp_kick_hop.inc on a made-up leg: the running kick's planted boot.
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
struct CPUState {uint32_t gpr[32];};
static uint8_t ram[0x2000];
static uint32_t root_word;
static uint8_t* at(uint32_t a) {return ram+(a&0x1fff);}
static uint32_t psx_mod_read_word(uint32_t a) {uint32_t v;std::memcpy(&v,at(a),4);return v;}
static uint16_t psx_mod_read_half(uint32_t a) {uint16_t v;std::memcpy(&v,at(a),2);return v;}
static void psx_mod_write_word(uint32_t a,uint32_t v) {if(a==0x1f800018u) root_word=v;else std::memcpy(at(a),&v,4);}
static void half(uint32_t a,uint16_t v) {std::memcpy(at(a),&v,2);}
using CrouchQuat=std::array<double,4>;
static CrouchQuat crouch_qnorm(CrouchQuat a) {double n=0;for(double v:a)n+=v*v;n=std::sqrt(n);for(double& v:a)v/=n;return a;}
static constexpr uint32_t player=0x80000000u,desc=0x80001000u;
static bool gait_running=true;
static constexpr unsigned duke_joints=19;
static uint32_t duke_model() {return 0;}
static uint8_t psx_mod_read_byte(uint32_t a) {return *at(a);}
static uint32_t crouch_joint_record(uint32_t d,unsigned id) {return d+0x44+0x28*id+4;}
static uint32_t lamp_bake_floor_height(float,float,float,float*,float*,bool) {return 0;}
static constexpr unsigned tp_kick_angled=51;
static bool tp_kick_key(unsigned,unsigned,std::array<std::array<int32_t,4>,32>& q,uint32_t& mask) {for(auto& v:q)v={0,0,0,4096};mask=~0u;return true;}
#include "psx_replay_local.h"   // PSX_RL in the .inc below
void psx_rl_register(PsxRlVar*) {}   // no redraw threads here
#include "tp_kick_hop.inc"

static const HopLeg leg{{33,47,-13},{0,224,37},{0,257,-25},{0,30,90}};
static HopV toe_of(const CrouchQuat& pelvis,const CrouchQuat (&q)[3],double yaw,const HopV& hips) {
    HopM m{{{std::cos(yaw),0,std::sin(yaw)},{0,1,0},{-std::sin(yaw),0,std::cos(yaw)}}};
    m=hop_mm(m,hop_matrix(pelvis));
    HopV p=hop_add(hips,hop_mv(m,leg.hip));
    m=hop_mm(m,hop_matrix(q[0]));p=hop_add(p,hop_mv(m,leg.thigh));
    m=hop_mm(m,hop_matrix(q[1]));p=hop_add(p,hop_mv(m,leg.shin));
    m=hop_mm(m,hop_matrix(q[2]));return hop_add(p,hop_mv(m,leg.toe));
}
int main() {
    const HopV* offsets[4]={&leg.hip,&leg.thigh,&leg.shin,&leg.toe};
    for(int i=0;i<4;++i)for(int k=0;k<3;++k)psx_mod_write_word(crouch_joint_record(desc,5+i)+0x10+4*k,uint32_t(int32_t((*offsets[i])[k])));
    for(double angle=0;angle<6.2;angle+=0.4) {   // the matrix and quaternion agree
        const CrouchQuat q=crouch_qnorm({std::sin(angle),0.3,-0.5,std::cos(angle)}),r=hop_quat(hop_matrix(q));
        double d=0;for(int i=0;i<4;++i)d+=q[i]*r[i];
        assert(std::abs(std::abs(d)-1)<1e-9);
    }
    for(int fields:{2,3}) for(int heading:{0,1024,700}) for(double offset:{0.0,13.0,27.0}) {
        const double yaw=heading*6.283185307179586/4096,ms=fields*1000/60.0,dt=fields*5;
        const double step=9520*dt/1024;
        const CrouchQuat pelvis=crouch_qnorm({0.12,0.34,0.045,0.93});   // hips turned as at the strike
        half(player+0x1c,uint16_t(heading));half(player+0xba,uint16_t(dt));psx_mod_write_word(player+0x1c8,1000);
        hop={};hop_reset();
        double now=0,start=-1,travelled=0,worst=0,lowest=1e9,highest=0;int planted=0,strikes=0;
        HopV last{};bool was=false;unsigned kicks=0;
        for(int n=0;n<120;++n,now+=ms) {
            travelled+=step;
            const double hips=520+30*std::sin(now*0.02+offset);
            psx_mod_write_word(player+4,uint32_t(int32_t(std::lround(5000+travelled*std::sin(yaw)))));
            psx_mod_write_word(player+8,uint32_t(int32_t(std::lround(1000-hips))));
            psx_mod_write_word(player+12,uint32_t(int32_t(std::lround(7000+travelled*std::cos(yaw)))));
            hop_travel(true);
            if(n<4) continue;
            assert(hop.running && hop.facing);
            if(start<0 || now-start>=350) {hop_start(start<0?0:1,now-start);start=now;++kicks;}
            CrouchQuat q[3];
            const double w=hop_pose(desc,now-start,now,1,pelvis,q);
            assert(w>=0 && w<=1);
            if(w<=0) continue;   // no leg written yet
            for(const auto& v:q)for(double x:v)assert(std::isfinite(x));
            const HopV body{hop.last[0],hop.last[1]+hop.height,hop.last[2]};
            const HopV toe=toe_of(pelvis,q,yaw,body);
            if(kicks>1) {
                lowest=std::min(lowest,1000-body[1]);highest=std::max(highest,1000-body[1]);
                if(now-start>=133 && now-start<=333) {++strikes;planted+=hop.planted;}
            }
            if(hop.planted) {assert(hop.slip<0.5);if(was) worst=std::max(worst,hop_len(hop_add(toe,last,-1)));}
            assert(toe[1]<=1000+8);
            was=hop.planted;last=toe;
        }
        assert(worst<0.5);                                  // the toe never slides
        assert(planted*10>=strikes*6);                      // the boot is down for most of the strike
        assert(lowest>465 && lowest<480 && highest>515 && highest<530);
        CPUState cpu{};cpu.gpr[31]=0x800988c8u;cpu.gpr[21]=player;cpu.gpr[4]=0x1f800000u;
        hop.height=20;root_word=0;hop_root(&cpu);assert(root_word==20);
        cpu.gpr[21]=player+4;root_word=0;hop_root(&cpu);assert(root_word==0);   // another actor
        cpu.gpr[21]=player;cpu.gpr[31]=0x8009899cu;hop_root(&cpu);assert(root_word==0);   // another joint
        // Against a wall the hop fades out; sideways it never starts.
        for(int n=0;n<8;++n) hop_travel(true);
        assert(!hop.running && hop.run==0 && hop.face==0);
        hop.valid=true;hop.last[0]+=std::cos(yaw)*step;hop.last[2]-=std::sin(yaw)*step;hop_travel(true);
        assert(hop.running && !hop.facing);hop_start(0,0);
        CrouchQuat q[3];assert(hop_pose(desc,200,now,1,pelvis,q)==0 && hop.height==0);
    }
    // D12G: crouched, walking and running, ahead, sideways and backward.
    hop_crouched=true;gait_running=false;
    for(int fields:{2,3}) for(double units:{640.0,2960.0}) for(double way:{0.0,1.5708,3.1416,-0.785}) {
        const double yaw=0.6,ms=fields*1000/60.0,step=units*ms/1000;
        const CrouchQuat pelvis=crouch_qnorm({0.05,0.2,0.0,0.97});
        half(player+0x1c,uint16_t(std::lround(yaw*4096/6.283185307179586)));half(player+0xba,uint16_t(fields*10));psx_mod_write_word(player+0x1c8,1000);
        hop={};hop_reset();
        double now=0,start=-1,worst=0,x=0,z=0;int planted=0,strikes=0;HopV last{};bool was=false;
        for(int n=0;n<90;++n,now+=ms) {
            x+=step*std::sin(yaw+way);z+=step*std::cos(yaw+way);
            psx_mod_write_word(player+4,uint32_t(int32_t(std::lround(5000+x))));psx_mod_write_word(player+8,1000-(units>2000?365:321));
            psx_mod_write_word(player+12,uint32_t(int32_t(std::lround(7000+z))));
            hop_travel(true);
            if(n<4) continue;
            assert(hop.running && hop.facing);
            if(start<0 || now-start>=350) {hop_start(start<0?0:1,now-start);start=now;}
            CrouchQuat q[3];hop.shift={6,-2,4};
            assert(hop_pose(desc,now-start,now,1,pelvis,q)==1 && hop.height==0);
            const HopV toe=toe_of(pelvis,q,yaw,hop_add(hop.last,hop.shift));
            if(now-start>=133 && now-start<=333) {++strikes;planted+=hop.planted;}
            if(hop.planted) {assert(hop.slip<1);if(was) worst=std::max(worst,hop_len(hop_add(toe,last,-1)));}
            assert(toe[1]<=1000+12);
            was=hop.planted;last=toe;
        }
        if(worst>=1 || planted*10<strikes*6) std::printf("low %d %.0f way %.2f slide %.2f planted %d/%d\n",fields,units,way,worst,planted,strikes);
        assert(worst<1.5 && planted*10>=strikes*6);
    }
    std::puts("kick hop ok");
}
