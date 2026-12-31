// D08AH6, D08AH9 - the mantle without the stop at the top (Modernized).
// DNTTK_MANTLE=calm|quick|flow|nopause (live); unset or anything else keeps the original
// and nothing here acts. Measured (note 690): Duke stands at full height about
// 26 fields before the pull-up 140 ends; the rest is a crouch and a stand-up
// that covers about 200 units, with input refused until the clip is over.
//  * nopause: the original climb plays to the key that puts Duke on top. With
//    a direction held toward the ledge the step that is left is then moved at
//    the pace he leaves with, while the pose turns into the gait, and he is
//    handed to the floor as the original's own clip end does it (0x8004c728,
//    0x8004c7a4). Nothing held: the whole original clip.
//  * quick: up to the wall, hands up, then up and over in one pull: no hang and
//    no crouch. The forward part comes in the second half of the pull and leaves
//    at his pace (the demo's Quick: 0.48 s, a low ledge 0.33 s).
//  * calm: quick, slowed to half way between it and the original: 0.95 s, a
//    low ledge 0.58 s, out of a hang 0.66 s. Every calm climb plants the hands
//    before it pulls (D08AH13). What is left to climb sets the time without a
//    step in it: a jump at one ledge used to rise at once or after 0.29 s, by
//    how high he met it. The speed he comes with runs out into his arms while
//    they plant, up or down, instead of stopping in one update.
//  * flow: one move from where Duke is to his stride on top. It enters at his
//    speed and leaves at his walk or run pace; the rise takes the first part
//    of it. Running at a ledge with E held it starts up to flow_ahead before
//    the wall; from the wall, a jump catch or a hang it has no run-up.
// The host owns the root in both. The pose is the original clip's own (140,
// or the height mantle 134..138), sampled by how far Duke still has to rise
// and not by time, so his hands are at the lip whatever the pace.
// The lower and free upper channels are kept on the same key, so a savestate
// taken in the middle goes on as the original climb from that height.
// The landing is asked of the original first: its pull-up test 0x8007d240 for
// a full climb, and room to stand at the end of the move for every one. Where
// that fails (a hang under a low ceiling, a ledge too narrow) the original
// climb plays. The water exit 142 is never touched.
enum class MantleStyle {original,nopause,flow,quick,calm};
static constexpr double quick_reach=0.14,quick_reach_air=0.155,quick_pull=0.34,quick_low=0.33,quick_low_rise=700,quick_close=0.15;
static constexpr double calm_reach=0.29,calm_pull=0.66,calm_low=0.58,calm_low_reach=0.18;
static constexpr double calm_low_rise=500,calm_full_rise=900,calm_sink=110,calm_lift=60;
static constexpr double flow_ahead=560,flow_run_speed=1000,flow_ticks_per_s=330;
static constexpr double flow_rise_share=0.74,flow_blend_in=0.09;
// The pose leaves the climb for the stride over this part of the move. Past
// it the pull-up's own next keys throw both arms over the head.
static constexpr double flow_out_from=0.50,flow_out_to=0.86,flow_arms_early=0.12,flow_gait_key_s=0.09;
static constexpr int32_t flow_headroom=0x370;
static constexpr double flow_overhang=50;
struct MantleKey {double below,key;};   // root below standing height on the ledge -> clip key
struct MantleClip {unsigned anim;double net;unsigned leave;unsigned n;MantleKey keys[7];};
// net: the clip's own rise (0: true heights). leave: the first key not needed
// once Duke is up. Keys from the clips' root tracks (sums of the ROT root).
static constexpr MantleClip mflow_clips[]={
    {134,334,7,5,{{334,2},{273,4},{129,5},{32,6},{0,6.8}}},
    {135,466,7,5,{{466,3},{266,4},{135,5},{28,6},{0,6.8}}},
    {136,558,8,5,{{558,5},{201,6},{140,7},{70,9},{0,10}}},
    {137,694,6,4,{{694,2},{350,3},{53,4},{0,5}}},
    {138,850,7,6,{{850,2},{381,3},{257,5},{199,6},{99,7},{0,8}}},
    {140,0,6,5,{{943,0},{782,3},{468,4},{30,4.9},{0,5}}},
};
struct MantlePose {std::array<CrouchQuat,32> q;uint32_t mask;};
static PSX_RL_OBJ struct {
    bool active,tail,quick,grunted,landed;const MantleClip* clip;
    double t,T,wait,rise,D,near,m0,m1,pace,settle;double ux,uz,sx,sz;int32_t x,y,z,top;double from_yaw,to_yaw;
    uint32_t object;unsigned type;bool lost;std::array<int32_t,3> origin,carry;uint64_t loads;MantlePose start;
} mflow;
PSX_RL_COPY(mflow)
static PSX_RL_OBJ struct {bool valid;unsigned anim,mode;int32_t x,y,z;uint16_t yaw;double vx,vy,vz;uint64_t loads;MantlePose pose;} mflow_last;
PSX_RL_COPY(mflow_last)
// The camera's own pivot still trails the climb for some updates after the
// handover (it lifted the first-person eye about 75 at once): the eye takes its
// height from the root until it has settled (first_person_anchor).
static constexpr uint64_t flow_eye_frames=40;
static PSX_RL uint64_t mflow_eye_until;
PSX_RL_COPY(mflow_eye_until)
static bool mantle_flow_eye_root() {return input_host_frame()<mflow_eye_until && psx_mod_read_byte(player+0x22c)==0;}
// The camera's look point (+0x7bc) carries an offset of the clip key shown:
// about 60 over the root on the ground, up to 200 in the pull-up. The original
// takes 0.7 s over those keys; the flow move's 0.4 s made it a jolt, enough to
// put the camera's line over a low ceiling's edge and back. It keeps the ground
// offset through the move and hands back to the game's own after it.
static constexpr double flow_look_above=62,flow_look_in=0.10,flow_look_out=0.15;
static PSX_RL double mflow_look;
PSX_RL_COPY(mflow_look)
static double mantle_flow_look(double y) {
    return mflow_look<=0?y:y+((int32_t)psx_mod_read_word(player+8)-flow_look_above-y)*mflow_look*mflow_look*(3-2*mflow_look);
}
// Seconds in the ledge hang (mode 6) so far.
static PSX_RL double mflow_hung;
PSX_RL_COPY(mflow_hung)
static MantleStyle mantle_style() {
    const char* v=ttk_live_env("DNTTK_MANTLE");
    if(!v || psx_mod_replay_active() || !input_modern_controls())return MantleStyle::original;
    return !std::strcmp(v,"calm")?MantleStyle::calm:!std::strcmp(v,"quick")?MantleStyle::quick:!std::strcmp(v,"flow")?MantleStyle::flow:!std::strcmp(v,"nopause")?MantleStyle::nopause:MantleStyle::original;
}
static const MantleClip* mflow_clip(unsigned anim) {
    for(const auto& c:mflow_clips)if(c.anim==anim)return &c;
    return nullptr;
}
static void mflow_trace(const char* what) {
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
        std::fprintf(stderr,"ttk-mantle %s anim=%u t=%.3f/%.3f D=%.0f wait=%.2f settle=%.0f v=%.0f>%.0f xyz=%d %d %d top=%d\n",what,mflow.clip?mflow.clip->anim:0,
            mflow.t,mflow.T,mflow.D,mflow.wait,mflow.settle,mflow.T>0?mflow.m0/mflow.T:0,mflow.T>0?mflow.m1/mflow.T:0,(int32_t)psx_mod_read_word(player+4),
            (int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12),mflow.top);
}
// A support under the move: a crate, a lift. It may be destroyed, and its
// record used again, before the move is over. It counts only while it is the
// same type at a readable address, listed near Duke, and moves no farther in an
// update than any lift does; after that the last good carry stays and Duke is
// not left standing on it.
static constexpr int32_t flow_carry_step=200;
static bool mflow_object_ok(uint32_t object) {
    if(!guest_actor_ok(object))return false;
    uint32_t node=psx_mod_read_word(player+0x220);
    for(int guard=0;node && guard<256;++guard) {
        if(node<0x80010000u || node>=0x801ffff0u || (node&3))return false;
        if(psx_mod_read_word(node+8)==object)return true;
        node=psx_mod_read_word(node+4);
    }
    return false;
}
static std::array<int32_t,3> mflow_object_at(uint32_t object) {
    return {(int32_t)psx_mod_read_word(object+4),(int32_t)psx_mod_read_word(object+8),(int32_t)psx_mod_read_word(object+12)};
}
static void mflow_support_begin(uint32_t object) {
    auto& m=mflow;
    m.object=guest_actor_ok(object)?object:0;m.lost=false;m.carry={0,0,0};
    if(m.object) {m.type=psx_mod_read_half(object+0x2c);m.origin=mflow_object_at(object);}
}
static std::array<int32_t,3> mflow_carry() {
    auto& m=mflow;
    if(!m.object || m.lost)return m.carry;
    std::array<int32_t,3> now=m.carry;
    bool ok=mflow_object_ok(m.object) && psx_mod_read_half(m.object+0x2c)==m.type;
    if(ok) {
        const auto at=mflow_object_at(m.object);
        for(int i=0;i<3;++i) {
            now[i]=int32_t(uint32_t(at[i])-uint32_t(m.origin[i]));
            ok=ok && std::abs(int64_t(now[i])-m.carry[i])<=flow_carry_step;
        }
    }
    if(ok)return m.carry=now;
    m.lost=true;mflow_trace("support lost");
    for(uint32_t v:{0x174u,0x17cu})if(psx_mod_read_word(player+v)==m.object) {psx_mod_write_word(player+v,0);psx_mod_write_half(player+v+4,0xffff);}
    return m.carry;
}
// The pace asked for along the ledge direction, 0 with nothing held that way.
static double mflow_pace(double ux,double uz) {
    const auto& f=input_snapshot(Context::Gameplay);
    if(!f.active || (!f.move_x && !f.move_y) || f.held[original_aim] || f.held[crouch])return 0;
    const auto d=movement(view_yaw(),f.move_x,f.move_y);
    return d.x*ux+d.z*uz>0.3?modern_pace(input_running(false))*flow_ticks_per_s/1024.0:0;
}
static bool mflow_frame_pose(unsigned anim,double key,MantlePose& out) {
    out.mask=0;
    for(unsigned ch=0;ch<4;++ch) {
        uint32_t first,count;
        if(!climb_exit_clip(anim,ch,first,count)) {if(!ch)return false;continue;}
        const double k=std::clamp(key,0.0,double(count-1));
        const uint32_t a=uint32_t(k),b=std::min(a+1,count-1);
        std::array<std::array<int32_t,4>,32> qa{},qb{};uint32_t ma=0,mb=0;
        if(!crouch_frame_quats(first+a,qa,ma) || !crouch_frame_quats(first+b,qb,mb))return false;
        for(unsigned j=0;j<32;++j) {
            if(!((ma|mb)>>j&1) || (out.mask>>j&1))continue;
            const auto& va=(ma>>j&1)?qa[j]:qb[j];const auto& vb=(mb>>j&1)?qb[j]:qa[j];
            out.q[j]=crouch_slerp(crouch_qnorm({double(va[0]),double(va[1]),double(va[2]),double(va[3])}),
                                  crouch_qnorm({double(vb[0]),double(vb[1]),double(vb[2]),double(vb[3])}),k-a);
            out.mask|=1u<<j;
        }
    }
    return true;
}
static void mflow_read_pose(MantlePose& out) {
    out.mask=0;
    const uint32_t desc=duke_model();
    if(!desc)return;
    for(unsigned j=0;j<24;++j)if(const uint32_t r=crouch_joint_record(desc,j)) {out.q[j]=crouch_record_q(r);out.mask|=1u<<j;}
}
// Joints a weapon pose owns stay with it: channel 1 the gun arm, 2 the off
// arm, 3 the chest and head (crouch_channel_joints).
static uint32_t mflow_free_joints(unsigned anim) {
    uint32_t held=0;
    for(unsigned ch=1;ch<4;++ch)if(psx_mod_read_half(player+0x60+0x14*ch)!=anim)held|=crouch_channel_joints[ch];
    if(psx_mod_read_word(player+0x224)&0x100)held|=1u<<9|1u<<16;   // the original aim owns the chest
    return ~held;
}
// Put every channel that plays the climb on a key; at: the time left there.
static void mflow_channels(unsigned from_anim,unsigned anim,double key,bool arrived) {
    for(unsigned ch=0;ch<4;++ch) {
        const uint32_t c=player+0x60+0x14*ch;
        if(psx_mod_read_half(c)!=from_anim)continue;
        uint32_t first,count;
        if(!climb_exit_clip(anim,ch,first,count))continue;
        const unsigned k=std::min(unsigned(std::max(key,0.0)),count-1),next=std::min(k+1,count-1);
        if(arrived) {psx_mod_write_half(c+4,uint16_t(first+k));psx_mod_write_half(c+6,uint16_t(first+k));continue;}
        const uint32_t ticks=climb_exit_ticks(first+next);
        psx_mod_write_half(c+4,uint16_t(first+k));psx_mod_write_half(c+6,uint16_t(first+next));
        psx_mod_write_half(c+2,uint16_t(std::max(24.0,ticks*(1-(key-k)))));
    }
}
static unsigned mflow_gait(double pace) {
    return pace<=0?63:pace>flow_run_speed?76:72;
}
static double mflow_key(const MantleClip& c,double below) {
    const double scale=c.net>0?c.net/std::max(1.0,mflow.y+mflow.settle-(mflow.top-stand_offset)):1;
    const double d=below*scale;
    if(d>=c.keys[0].below)return c.keys[0].key;
    for(unsigned i=1;i<c.n;++i)if(d>=c.keys[i].below) {
        const auto &a=c.keys[i-1],&b=c.keys[i];
        return a.key+(b.key-a.key)*(a.below-d)/(a.below-b.below);
    }
    return c.keys[c.n-1].key;
}
static double mflow_smooth(double u) {u=std::clamp(u,0.0,1.0);return u*u*(3-2*u);}
static int mflow_turn(double from,double to) {return ((int(std::lround(to-from))+2048)&4095)-2048;}
// The pull-up's two sounds are frame events, played when the runner changes to
// their keys (0x800491ac grunt at key 4, 0x800491cc footfall at key 7; 134..138
// have none). The host sets the keys itself, so it plays them, once a move.
static void mflow_sound(CPUState* cpu,bool& done,uint32_t id) {
    if(done || mflow.clip->anim!=140)return;
    done=true;original_call(cpu,0x8006b270,player+4,nullptr,0x800,id);   // the event's own call, at Duke
}
// Over: the original end of the clip (0x8004c728 for 134..138, 0x8004c7a4 for
// 140), with the gait asked for in place of the idle and its pace carried on.
static void mflow_finish(CPUState* cpu) {
    const unsigned anim=mflow.clip->anim,gait=mflow_gait(mflow.pace);
    if(anim==140 && psx_mod_read_word(player+0x174)) {
        psx_mod_write_word(player+0x17c,psx_mod_read_word(player+0x174));
        psx_mod_write_half(player+0x180,psx_mod_read_half(player+0x178));
    }
    psx_mod_write_word(player+0x1c8,uint32_t(mflow.top+mflow.carry[1]));
    uint32_t first,count;
    // The gait blends in from the frame before its first one: the pose shown.
    if(climb_exit_clip(gait,0,first,count))mflow_channels(anim,gait,count-1,true);
    psx_mod_write_byte(player+0x22c,0);
    psx_mod_write_half(player+0x60,uint16_t(gait));psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    if(mflow.pace>0) {
        const auto& f=input_snapshot(Context::Gameplay);
        fall_speed=mflow.pace*1024.0/flow_ticks_per_s;landing_epoch=f.epoch;landing_until=f.sequence+8;
    }
    mflow.active=false;mflow_eye_until=input_host_frame()+flow_eye_frames;mflow_trace("end");
    if(mflow.lost) {
        // The crate went from under him: his idle does not look for the floor.
        // The original's own start of a fall (108), unless there is one.
        HullScratch scratch(cpu->gpr[29]);
        uint32_t keep[(0x1c8-0x174)/4+1];
        for(unsigned i=0;i<std::size(keep);++i)keep[i]=psx_mod_read_word(player+0x174+4*i);
        int32_t step=0,room=0;
        const bool falls=crouch_floor(cpu,scratch,0,0,step,room)==hull_clear && step>64;
        for(unsigned i=0;i<std::size(keep);++i)psx_mod_write_word(player+0x174+4*i,keep[i]);
        if(falls) {landing_until=0;original_call(cpu,0x8003f060,1);}
    }
}
// The way along the ledge direction at a share q of the move: the entry speed
// fades out over it, the rest is a power curve that leaves at the pace asked for.
// Quick: up to the wall while his hands go up, the rest in the pull's second half.
static double mflow_rise(double t) {return mflow_smooth((t-mflow.wait)/mflow.rise);}
// Root height at t: the settle into the grip first (settle: down is more), then the rise.
static double mflow_height(double t) {
    const auto& m=mflow;
    const double left=m.wait>0?1-std::clamp(t/m.wait,0.0,1.0):0,from=m.y+m.settle*(1-left*left*left);
    return from+(m.top-stand_offset-from)*mflow_rise(t);
}
static double mflow_along(double q) {
    const auto& m=mflow;
    if(m.quick) {
        const double t=q*m.T,over=m.D-m.near,u=std::clamp(((t-m.wait)/m.rise-0.5)*2,0.0,1.0),a=std::clamp(m.m1/over,0.0,2.6);
        return m.near*std::min(1.0,t/quick_close)+over*(a>=1.5?std::pow(u,a):(1-a/1.5)*mflow_smooth(u)+a/1.5*std::pow(u,1.5));
    }
    const double a=std::clamp(m.m1/m.D,0.0,2.6);
    const double rest=a>=1.5?std::pow(q,a):(1-a/1.5)*mflow_smooth(q)+a/1.5*std::pow(q,1.5);
    return m.m0*q*(1-q)*(1-q)+m.D*rest;
}
static void mflow_step(CPUState* cpu,double dt) {
    auto& m=mflow;
    m.t+=dt;
    m.pace=mflow_pace(m.ux,m.uz);
    const double q=std::min(1.0,m.t/m.T);
    // Released or changed on the way: the leaving speed eases to the new one.
    const double want=m.quick?std::min(m.pace*m.rise/2,2.6*(m.D-m.near)):std::min(m.pace*m.T,2.6*m.D);
    m.m1+=(want-m.m1)*std::min(1.0,dt/0.06);
    // The part of this update after the end goes on at the leaving pace.
    const double along=mflow_along(q)+std::max(0.0,m.t-m.T)*m.pace;
    const auto carry=mflow_carry();   // a moving support takes the whole move with it
    const double stand=m.top-stand_offset,h=mflow_rise(m.t),across=m.quick?mflow_smooth(m.t/quick_close):h;
    const double y=mflow_height(m.t);
    psx_mod_write_word(player+4,uint32_t(m.x+carry[0]+(int32_t)std::lround(m.ux*along+m.sx*across)));
    psx_mod_write_word(player+8,uint32_t(carry[1]+(int32_t)std::lround(y)));
    psx_mod_write_word(player+12,uint32_t(m.z+carry[2]+(int32_t)std::lround(m.uz*along+m.sz*across)));
    const int turn=mflow_turn(m.from_yaw,m.to_yaw);
    const uint16_t yaw=uint16_t(int(std::lround(m.from_yaw+turn*mflow_smooth(m.t/0.12)))&4095);
    psx_mod_write_half(player+0x1c,yaw);psx_mod_write_half(player+0x24,yaw);
    for(uint32_t v:{0x1f4u,0x1f8u,0x1fcu})psx_mod_write_word(player+v,0);
    // The pose.
    const unsigned anim=m.clip->anim;
    const double key=m.tail?double(m.clip->leave):mflow_key(*m.clip,m.t<m.wait?m.y+m.settle-stand:y-stand);
    mflow_channels(anim,anim,key,false);
    MantlePose climb,gait;
    const double in=m.tail?1:mflow_smooth(m.t/std::max(flow_blend_in,m.wait));
    // Quick is up only at its end: the stride comes in over the last of the pull.
    const double from=m.quick?(m.wait+0.7*m.rise)/m.T:flow_out_from,to=m.quick?1.0:flow_out_to;
    const double out=m.tail?mflow_smooth(q):mflow_smooth((m.t/m.T-from)/(to-from));
    const double arms=m.tail?out:mflow_smooth((m.t/m.T-from+flow_arms_early)/(to-from));
    uint32_t first,count;
    const unsigned next=mflow_gait(m.pace);
    if(const uint32_t desc=duke_model();desc && mflow_frame_pose(anim,key,climb) &&
       climb_exit_clip(next,0,first,count) && mflow_frame_pose(next,count-1-std::min(double(count-1),std::max(0.0,m.T-m.t)/flow_gait_key_s),gait)) {
        const uint32_t free=mflow_free_joints(anim);
        for(unsigned j=0;j<24;++j) {
            const uint32_t r=crouch_joint_record(desc,j);
            if(!r || !(free>>j&1))continue;
            CrouchQuat p=(climb.mask>>j&1)?climb.q[j]:crouch_record_q(r);
            if(m.tail && (m.start.mask>>j&1))p=m.start.q[j];
            else if(in<1 && (m.start.mask>>j&1))p=crouch_slerp(m.start.q[j],p,in);
            const double w=j>=10 && j<=15?arms:out;
            if(w>0 && (gait.mask>>j&1))p=crouch_slerp(p,gait.q[j],w);
            crouch_record_write(r,p);
        }
    }
    if(!m.tail && key>=3)mflow_sound(cpu,m.grunted,0x200c);
    if(m.tail?q>=1:m.t>=m.wait+m.rise || q>=1)mflow_sound(cpu,m.landed,0x2007);   // the foot on top
    if(q>=1)mflow_finish(cpu);
}
// For the camera (clear_lens.inc): where the move takes Duke from here by a
// share q of it (over 1: on at his pace). False with no flow move on.
static bool mantle_flow_ahead(double q,double* step,double& now,double& seconds) {
    const auto& m=mflow;
    if(!m.active || m.tail)return false;
    now=std::min(1.0,m.t/m.T);seconds=m.T;
    const double e=std::min(q,1.0),along=mflow_along(e)-mflow_along(now)+std::max(0.0,q-1)*m.T*m.pace;
    step[0]=m.ux*along;step[2]=m.uz*along;
    step[1]=mflow_height(e*m.T)-mflow_height(m.t);
    return true;
}
static double mflow_dt() {
    // The pull-up 140 runs at 1.6 times the update's time (D08J7B); this move
    // has its own pace.
    double ticks=int16_t(psx_mod_read_half(player+0xba));
    if(pullup_boosted[0])ticks=ticks*pullup_scale_den/pullup_scale_num;
    return std::clamp(ticks,1.0,40.0)/flow_ticks_per_s;
}
static bool mflow_ray(CPUState* cpu,HullScratch& s,double x,double y,double z,double ux,double uz,double length,double& hit) {
    int32_t r=0;
    const uint32_t from=s.point(0,int32_t(x),int32_t(y),int32_t(z)),to=s.point(1,int32_t(std::lround(x+ux*length)),int32_t(y),int32_t(std::lround(z+uz*length)));
    if(!original_call(cpu,0x800774cc,from,&r,to) || !(r&0xffff))return false;
    hit=((int32_t)psx_mod_read_word(player+0x184)-x)*ux+((int32_t)psx_mod_read_word(player+0x18c)-z)*uz;
    return hit>=0 && hit<=length+1;
}
// Whether (x,z) is over an object's top. The game holds Duke on an object
// (+0x17c) a little past its edge, so a thin barrier is enough to step on.
static bool mflow_over(uint32_t object,double x,double z) {
    int16_t b[8];
    if(!object_box(object,b))return false;
    const double yaw=psx_mod_read_half(object+0x1c)*tau/4096,dx=x-(int32_t)psx_mod_read_word(object+4),dz=z-(int32_t)psx_mod_read_word(object+12);
    const double lx=dx*std::cos(yaw)-dz*std::sin(yaw),lz=dx*std::sin(yaw)+dz*std::cos(yaw);
    return lx>=b[0]-flow_overhang && lx<=b[4]+flow_overhang && lz>=b[2]-flow_overhang && lz<=b[6]+flow_overhang;
}
// Room to stand on the ledge at `past` beyond its face, Duke put there.
static bool mflow_room(CPUState* cpu,HullScratch& s,double fx,double fz,double ux,double uz,double past,int32_t top,uint32_t object) {
    const double x=fx+ux*past,z=fz+uz*past;
    psx_mod_write_word(player+4,uint32_t(std::lround(x)));psx_mod_write_word(player+12,uint32_t(std::lround(z)));
    psx_mod_write_word(player+8,uint32_t(top-stand_offset));psx_mod_write_word(player+0x1c8,uint32_t(top));
    int32_t step=0,room=0;
    if(crouch_floor(cpu,s,0,0,step,room)!=hull_clear)return false;
    // On an object the probe tells the room's floor below it.
    if(object && step>64)return room-step>=flow_headroom && mflow_over(object,x,z) && !object_covered(object,top);
    return std::abs(step)<=64 && room>=flow_headroom;
}
struct PlayerKeep {
    uint32_t w[0x8a4/4];
    PlayerKeep() {for(unsigned i=0;i<std::size(w);++i)w[i]=psx_mod_read_word(player+4*i);}
    void restore() const {for(unsigned i=0;i<std::size(w);++i)if(psx_mod_read_word(player+4*i)!=w[i])psx_mod_write_word(player+4*i,w[i]);}
};
// D08AH12: the same for a ledge a jump met, before its climb begins (ledge_reach.inc).
static bool ledge_standing_room(CPUState* cpu,double fx,double fz,double ux,double uz,int32_t top) {
    const PlayerKeep keep;
    HullScratch scratch(cpu->gpr[29]);
    bool room=false;
    for(double p:{200.0,140.0,90.0})if((room=mflow_room(cpu,scratch,fx,fz,ux,uz,p,top,0)))break;
    keep.restore();
    return room;
}
// Plan the move from the last pose shown to the face the original lined Duke
// up with (0x8007eaf0, 0x8007ec4c: 275 off it, on an object also across it; a
// jump mantle glides there). From a hang the face is looked for. Duke is put
// back as he was; false when the ledge does not take it.
static PSX_RL uint32_t mflow_support[2];
PSX_RL_COPY(mflow_support)
static bool mflow_plan(CPUState* cpu,unsigned anim,int32_t top,double ux,double uz,double line_x,double line_z,uint32_t object) {
    const unsigned play=anim==139?140:anim;
    const MantleClip* clip=mflow_clip(play);
    const auto& l=mflow_last;
    if(!clip || !l.valid)return false;
    const PlayerKeep keep;
    HullScratch scratch(cpu->gpr[29]);
    double at=(line_x-l.x)*ux+(line_z-l.z)*uz+275;
    double sx=line_x+ux*275-(l.x+ux*at),sz=line_z+uz*275-(l.z+uz*at);
    if(anim==140) {
        sx=sz=0;
        if(!mflow_ray(cpu,scratch,l.x,top+40,l.z,ux,uz,1000,at))at=(line_x-l.x)*ux+(line_z-l.z)*uz+107;
    }
    const double fx=l.x+sx+ux*at,fz=l.z+sz+uz*at;
    const uint16_t yaw=uint16_t(int(std::lround(std::atan2(ux,uz)*4096/tau))&4095);
    uint32_t support[2]={psx_mod_read_word(player+0x174),psx_mod_read_half(player+0x178)};
    if(anim==139 || (anim==140 && psx_mod_read_byte(player+0x22c)==6 && psx_mod_read_half(player+0x60)!=140)) {
        // The original pull-up test, from the hang it would be made from.
        psx_mod_write_half(player+0x1c,yaw);psx_mod_write_half(player+0x24,yaw);
        psx_mod_write_word(player+4,uint32_t(std::lround(fx-ux*107)));psx_mod_write_word(player+12,uint32_t(std::lround(fz-uz*107)));
        psx_mod_write_word(player+8,uint32_t(top+k_hang_drop));psx_mod_write_word(player+0x1c8,uint32_t(top));
        if(anim==139) {psx_mod_write_word(player+0x174,0);psx_mod_write_half(player+0x178,0);psx_mod_write_word(player+0x17c,0);psx_mod_write_half(player+0x180,0);}
        int32_t ok=0;
        if(!original_call(cpu,0x8007d240,0,&ok) || !(ok&0xffff)) {keep.restore();return false;}
        top=(int32_t)psx_mod_read_word(player+0x1c8);
        support[0]=psx_mod_read_word(player+0x174);support[1]=psx_mod_read_half(player+0x178);
    }
    const double pace=mflow_pace(ux,uz);
    const uint32_t on=object?object:support[0];
    double past=0;
    for(double p:{260.0,200.0,140.0,90.0,45.0}) {
        if((p>200 && pace<flow_run_speed) || (p<90 && !on))continue;
        if(mflow_room(cpu,scratch,fx,fz,ux,uz,p,top,on)) {past=p;break;}
    }
    keep.restore();
    const double D=at+past,rise=l.y-(top-stand_offset);
    if(past<=0 || D<40 || rise<60) {
        if(std::getenv("DNTTK_TRAVERSAL_TRACE"))std::fprintf(stderr,"ttk-mantle refused anim=%u at=%.0f past=%.0f rise=%.0f top=%d object=%08x\n",anim,at,past,rise,top,support[0]);
        return false;
    }
    auto& m=mflow;
    m.clip=clip;m.tail=false;m.t=0;m.top=top;m.ux=ux;m.uz=uz;m.sx=sx;m.sz=sz;m.x=l.x;m.y=l.y;m.z=l.z;
    m.T=0.30+0.12*std::clamp(rise/1024,0.0,1.2);m.rise=m.T*flow_rise_share;m.D=D;m.pace=pace;
    m.m0=std::clamp((l.vx*ux+l.vz*uz)*m.T,0.0,2.2*std::max(at,60.0));m.m1=std::min(pace*m.T,2.6*D);
    const bool calm=mantle_style()==MantleStyle::calm;
    m.quick=calm || mantle_style()==MantleStyle::quick;m.wait=m.near=m.settle=0;
    if(m.quick) {
        // His hands are on the lip already in a hang.
        const bool low=rise<=quick_low_rise,hung=l.mode==6;
        m.wait=low || hung?0:l.mode==9?quick_reach_air:quick_reach;m.rise=low?quick_low:quick_pull;m.T=m.wait+m.rise;
        if(calm) {
            const double tall=std::clamp((rise-calm_low_rise)/(calm_full_rise-calm_low_rise),0.0,1.0);
            m.T=calm_low+(calm_reach+calm_pull-calm_low)*tall;m.wait=calm_low_reach+(calm_reach-calm_low_reach)*tall;
            m.rise=m.T-m.wait;
            // Out of a hang only what is left of the reach: with a direction held he hangs
            // for one update after the catch, or none, and his hands are not there yet.
            if(hung) {m.wait*=1-std::clamp(mflow_hung/calm_reach,0.0,1.0);m.T=m.wait+m.rise;}
            if(l.mode==9 || (hung && m.wait>0)) {
                // Not through the ground under him, and never up to the top by it.
                const double ground=std::max(0.0,(int32_t)psx_mod_read_word(player+0x204)-(l.y+double(stand_offset)));
                m.settle=std::clamp(l.vy*m.wait/3,-std::min(0.35*rise,calm_lift),std::min(calm_sink,ground));
            }
        }
        m.near=std::max(0.0,at-(play==140?107.0:150.0));m.m0=0;m.m1=std::min(pace*m.rise/2,2.6*(D-m.near));
    }
    m.from_yaw=l.yaw;m.to_yaw=yaw;m.loads=psx_mod_savestate_loads();m.start=l.pose;
    mflow_support_begin(object?object:support[0]);
    mflow_support[0]=support[0];mflow_support[1]=support[1];
    return true;
}
// Start the planned move: every channel on the mantle anim (or still on the
// legs' clip before it) takes the clip that is played.
static void mflow_start(unsigned anim) {
    const unsigned play=mflow.clip->anim,was=psx_mod_read_half(player+0x60);
    psx_mod_write_word(player+0x174,mflow_support[0]);psx_mod_write_half(player+0x178,uint16_t(mflow_support[1]));
    if(play==140)psx_mod_write_word(player+0x1c8,uint32_t(mflow.top));   // as the hang leaves it
    for(unsigned ch=0;ch<4;++ch) {
        const uint32_t c=player+0x60+0x14*ch;
        const unsigned p=psx_mod_read_half(c);
        if(ch && p!=was && p!=anim && p<280 && (psx_mod_read_word(0x800c2824+4*p)&8))continue;   // a weapon pose
        if(ch>1 && p!=was && p!=anim)continue;
        psx_mod_write_half(c,uint16_t(play));psx_mod_write_half(c+8,0);psx_mod_write_half(c+0xa,0);
    }
    mantle_gliding=false;hang_settling=false;
    mflow.active=true;mflow.grunted=mflow.landed=false;mflow_trace(mflow.quick?"quick":"flow");
}
static bool mflow_begin(CPUState* cpu,unsigned anim,int32_t top,double ux,double uz,uint32_t object) {
    const bool glide=mantle_gliding && anim!=140;
    if(!mflow_plan(cpu,anim,top,ux,uz,glide?glide_x:(int32_t)psx_mod_read_word(player+4),glide?glide_z:(int32_t)psx_mod_read_word(player+12),object))return false;
    mflow_start(anim);
    return true;
}
// The start of a run-up: what the ground obstacle action 0x80051cf0 leaves
// (floor, ledge height, contact, the mantle on the legs), before contact. An
// armed Duke goes through the same loan as at the wall (D08Z8).
static bool mflow_ground_start(CPUState* cpu,int32_t top,double ux,double uz,double line_x,double line_z,uint32_t object) {
    const int32_t rel=top-(int32_t)psx_mod_read_word(player+0x1c8);
    const unsigned anim=rel<=-0x3ff?139:mantle_animation(rel);
    if(!mflow_plan(cpu,anim,top,ux,uz,line_x,line_z,object))return false;
    psx_mod_write_word(player+0x1c4,uint32_t(rel));
    psx_mod_write_word(player+0x174,object);psx_mod_write_half(player+0x178,0);
    const bool armed=psx_mod_read_byte(player+0x3b8)==2;
    if(armed) {
        sidearm_loan_equip=2;sidearm_loan_upper=psx_mod_read_half(player+0x74);sidearm_loan_lower=psx_mod_read_half(player+0x60);
        for(unsigned i=0;i<std::size(sidearm_loan_block);++i)sidearm_loan_block[i]=psx_mod_read_word(player+0x74+4*i);
        sidearm_loan_word=0;sidearm_loan=true;psx_mod_host_call_begin();
        psx_mod_write_half(player+0x74,sidearm_loan_lower);
    }
    psx_mod_write_half(player+0x60,uint16_t(anim));psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    if(armed)sidearm_loan_close();
    mflow_start(anim);
    return true;
}
// Running at a ledge with E held: is there one within flow_ahead to climb?
static bool mflow_runup(CPUState* cpu) {
    const auto& l=mflow_last;
    const unsigned a=psx_mod_read_half(player+0x60),upper=psx_mod_read_half(player+0x74);
    const auto& f=input_snapshot(Context::Gameplay);
    if(psx_mod_read_byte(player+0x22c)!=0 || a<76 || a>79 || !l.valid || !f.active || !f.held[interact] || !input_interact_owns_cross() ||
       (psx_mod_read_word(player+0x224)&0x202003c1u))return false;   // 0x100: firing or aiming, refused at the wall too
    const unsigned equipment=psx_mod_read_byte(player+0x3b8);
    if(equipment==0?upper>=280 || (psx_mod_read_word(0x800c2824+4*upper)&8):equipment!=2 || !sidearm_owner())return false;
    const double speed=std::hypot(l.vx,l.vz);
    if(speed<flow_run_speed)return false;
    const double ux=l.vx/speed,uz=l.vz/speed;
    if(mflow_pace(ux,uz)<flow_run_speed)return false;
    const PlayerKeep keep;
    HullScratch scratch(cpu->gpr[29]);
    const int32_t floor=(int32_t)psx_mod_read_word(player+0x1c8);
    double face=0;
    if(mflow_ray(cpu,scratch,l.x,floor-200,l.z,ux,uz,flow_ahead,face)) {
        // Squared to the wall as the original line-up does, within 45 degrees.
        double nx=-(int32_t)psx_mod_read_word(player+0x194),nz=-(int32_t)psx_mod_read_word(player+0x19c);
        const double n=std::hypot(nx,nz);
        if(n<1) {keep.restore();return false;}
        nx/=n;nz/=n;
        if(nx*ux+nz*uz<0.75) {keep.restore();return false;}
        // Level heights stand on a 128 grid: the first clear step is the top.
        int32_t top=0;double hit=0;
        for(int k=2;k<=8;++k)if(!mflow_ray(cpu,scratch,l.x,floor-128*k-64,l.z,nx,nz,flow_ahead+150,hit)) {top=floor-128*k;break;}
        double square=0;
        const bool found=top && mflow_ray(cpu,scratch,l.x,floor-200,l.z,nx,nz,flow_ahead,square) && square>120;
        keep.restore();
        if(!found)return false;
        return mflow_ground_start(cpu,top,nx,nz,l.x+nx*(square-275),l.z+nz*(square-275),0);
    }
    keep.restore();
    uint32_t node=psx_mod_read_word(player+0x220);
    for(int guard=0;node>=0x80010000u && node<0x80200000u && !(node&3) && guard<64;++guard) {
        const uint32_t object=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
        int16_t b[8];
        const uint32_t type=object_type_flags(object);
        if((type&object_mantle)!=object_mantle || (type&0x700u) || !object_box(object,b))continue;
        const int32_t top=(int32_t)psx_mod_read_word(object+8)+std::min(b[1],b[5]),rel=top-floor;
        if(rel>-0x101 || rel<-1088 || object_covered(object,top))continue;
        const double r=(psx_mod_read_half(object+0x1c)&4095)*tau/4096,c=std::cos(r),s=std::sin(r);
        const double wx=l.x-(int32_t)psx_mod_read_word(object+4),wz=l.z-(int32_t)psx_mod_read_word(object+12);
        const double lx=c*wx-s*wz,lz=s*wx+c*wz;
        const bool in_x=lx>b[0] && lx<b[4],in_z=lz>b[2] && lz<b[6];
        if(in_x==in_z)continue;   // in front of one face only
        const double ex=in_z?(lx<b[0]?lx-b[0]:lx-b[4]):0,ez=in_x?(lz<b[2]?lz-b[2]:lz-b[6]):0,d=std::abs(ex)+std::abs(ez);
        const double tx=-(c*ex+s*ez)/d,tz=-(-s*ex+c*ez)/d;
        if(d<120 || d>flow_ahead || tx*ux+tz*uz<0.75)continue;
        // The original's line-up decides the angle and the place across it.
        const uint16_t heading=uint16_t(int(std::lround(std::atan2(tx,tz)*4096/tau))&4095);
        psx_mod_write_half(player+0x1c,heading);psx_mod_write_half(player+0x24,heading);
        psx_mod_write_word(player+0x174,object);psx_mod_write_half(player+0x178,0);
        int32_t lined=0;
        const bool ok=original_call(cpu,0x8007ec4c,0x113,&lined) && (lined&0xffff);
        const double lx2=(int32_t)psx_mod_read_word(player+4),lz2=(int32_t)psx_mod_read_word(player+12);
        keep.restore();
        if(ok && std::hypot(lx2-l.x,lz2-l.z)<flow_ahead && mflow_ground_start(cpu,top,tx,tz,lx2,lz2,object))return true;
    }
    return false;
}
static void mflow_tail(CPUState* cpu) {
    auto& m=mflow;
    const unsigned a=psx_mod_read_half(player+0x60);
    const MantleClip* clip=mflow_clip(a);
    uint32_t first,count;
    if(!clip || psx_mod_read_half(player+0x6a) || !climb_exit_clip(a,0,first,count))return;
    const uint32_t cur=psx_mod_read_half(player+0x66);
    if(cur<first+clip->leave || cur>=first+count)return;
    const double yaw=((psx_mod_read_half(player+0x1c)+psx_mod_read_half(player+0x2b4))&4095)*tau/4096,ux=std::sin(yaw),uz=std::cos(yaw);
    const double pace=mflow_pace(ux,uz);
    if(pace<=0)return;
    const auto& l=mflow_last;
    // What the clip still gives him: the rest of this key and the keys after.
    double left[2]={0,0};
    for(uint32_t k=cur;k<first+count;++k) {
        double r[3];if(!climb_exit_world_root(k,r))return;
        const double part=k==cur && climb_exit_ticks(k)?double(psx_mod_read_half(player+0x62))/climb_exit_ticks(k):1;
        left[0]+=r[0]*part;left[1]+=r[2]*part;
    }
    const double D=std::clamp(left[0]*ux+left[1]*uz,20.0,300.0);
    const double v0=std::clamp(l.vx*ux+l.vz*uz,0.0,3300.0);
    int32_t top=(int32_t)psx_mod_read_word(player+0x1c8);
    if(a!=140)top+=(int32_t)psx_mod_read_word(player+0x1c4);
    {   // Room to stand where the step ends; if not, the clip's own crouched end.
        const PlayerKeep keep;
        HullScratch scratch(cpu->gpr[29]);
        const bool room=mflow_room(cpu,scratch,(int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+12),ux,uz,D,top,psx_mod_read_word(player+(a==140?0x174:0x17c)));
        keep.restore();
        if(!room)return;
    }
    m.clip=clip;m.active=m.tail=true;m.quick=false;m.wait=m.near=m.settle=0;m.grunted=true;m.landed=false;m.t=0;m.top=top;m.ux=ux;m.uz=uz;m.sx=m.sz=0;
    m.x=(int32_t)psx_mod_read_word(player+4);m.y=(int32_t)psx_mod_read_word(player+8);m.z=(int32_t)psx_mod_read_word(player+12);
    m.T=std::clamp(2*D/(v0+pace+1),0.066,0.16);m.rise=m.T;m.D=D;m.pace=pace;
    m.m0=0;m.m1=std::min(pace*m.T,2.6*D);
    m.from_yaw=m.to_yaw=psx_mod_read_half(player+0x24);m.loads=psx_mod_savestate_loads();mflow_read_pose(m.start);
    const uint32_t object=psx_mod_read_word(player+0x174);
    mflow_support_begin(a==140?object:0);
    mflow_trace("tail");
}
// At 0x800411b8, after the animation runner and before the model build; ahead
// of the one-handed pull-up pose, which takes its arms from channel 0's key.
static void mantle_flow_late(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634)return;
    auto& m=mflow;auto& l=mflow_last;
    const MantleStyle style=mantle_style();
    if((style==MantleStyle::original && !m.active) || !player_identity_ready()) {m.active=false;l.valid=false;mflow_look=0;return;}
    const uint64_t loads=psx_mod_savestate_loads();
    if(l.loads!=loads) {l.valid=false;mflow_look=0;}
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c);
    const double dt=mflow_dt();
    if(l.loads!=loads)mflow_hung=mode==6?1:0;   // loaded in a hang: his hands are there
    if(m.active) {
        if(m.loads!=loads || a!=m.clip->anim || (mode!=8 && mode!=0) || (psx_mod_read_word(player)&0x20002)) {
            m.active=false;mflow_trace("abort");
        } else mflow_step(cpu,dt);
    } else if(l.valid && !(psx_mod_read_word(player)&0x20002)) {
        const bool climbing=(a>=134 && a<=140) && (mode==0 || mode==8 || mode==6),was=l.anim>=134 && l.anim<=140;
        const double yaw=psx_mod_read_half(player+0x24)*tau/4096,ux=std::sin(yaw),uz=std::cos(yaw);
        if(style==MantleStyle::nopause) {if(climbing && mode==8)mflow_tail(cpu);}
        else if(climbing && !was && !psx_mod_read_half(player+0x6a)) {
            const int32_t base=(int32_t)psx_mod_read_word(player+0x1c8);
            const uint32_t object=psx_mod_read_word(player+0x174);
            if(mflow_begin(cpu,a,a==140?base:base+(int32_t)psx_mod_read_word(player+0x1c4),ux,uz,a==140?0:object))mflow_step(cpu,dt);
        } else if(mode==6 && (a==147 || a==148) && mflow_pace(ux,uz)>0 && input_snapshot(Context::Gameplay).held[move_forward]) {
            const unsigned upper=psx_mod_read_half(player+0x74);
            if(psx_mod_read_byte(player+0x3b8)==0 && upper<280 && !(psx_mod_read_word(0x800c2824+4*upper)&8) &&
               mflow_begin(cpu,140,(int32_t)psx_mod_read_word(player+0x1c8),ux,uz,0))mflow_step(cpu,dt);
        } else if(style==MantleStyle::flow && mflow_runup(cpu))mflow_step(cpu,dt);
    }
    mflow_hung=mode==6 && !m.active?mflow_hung+dt:0;
    mflow_look=std::clamp(mflow_look+(m.active && !m.tail?dt/flow_look_in:-dt/flow_look_out),0.0,1.0);
    const int32_t x=(int32_t)psx_mod_read_word(player+4),z=(int32_t)psx_mod_read_word(player+12);
    const bool near=l.valid && std::hypot(double(x-l.x),double(z-l.z))<600;
    l={true,psx_mod_read_half(player+0x60),psx_mod_read_byte(player+0x22c),x,(int32_t)psx_mod_read_word(player+8),z,psx_mod_read_half(player+0x24),
       near?(x-l.x)/dt:0,near?((int32_t)psx_mod_read_word(player+8)-l.y)/dt:0,near?(z-l.z)/dt:0,loads,l.pose};
    mflow_read_pose(l.pose);
}
