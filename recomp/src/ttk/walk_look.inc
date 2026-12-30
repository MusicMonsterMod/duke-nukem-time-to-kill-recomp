// D08AL: what Duke looks like in the faster walks (WALK) and in the SOURCE
// jump (JUMP ANIMATION). documentation/726-d08al-walks-and-jump-look.md.
//
// Presentation only: the original keeps its animation, its events, position,
// probes and catches (look_body_keep), and this writes the joints of the model about to be
// built (0x800411b8, after the crouch walk's and before the kick's, so a kick
// lies on top) and moves the drawn pelvis (hop_root). Clips: ttk_walks.py.
//  - walk: while the pair 72/74 walks him at WALK's pace. The clip goes by the
//    distance he really covered. It faces the way he goes, one of four, and
//    the hips turn the rest while chest and head stay with the view.
//  - jump: over the flights 97/98/103/104 and the fall 108 they end in, by the
//    vertical speed over the takeoff's. A reach (109), a climb, water, the
//    jetpack, a wall's backflip and a fall without a jump stay the original's.
//  - landing: over the poses after such a flight, by time, until the original
//    is done with its own. A direction held goes on in the walk or the run.
// Every change starts from the pose last drawn. An arm that holds a weapon
// keeps the weapon's pose, upright as it was made; while he aims or fires the
// whole upper body is the original's. First person draws the walk's legs under
// the original's hips, and nothing of the jump: eye and hands do not move.
enum class LookKind {none,walk,jump,land};
static constexpr unsigned look_joints=17;            // 0 pelvis, 1-8 legs, 9 chest, 10-15 arms, 16 head
static constexpr double look_blend_walk=36,look_blend_jump=30,look_blend_land=15,look_turn_rate=2.6;   // ticks; share a tenth of a second
struct LookPose {CrouchQuat q[look_joints];double x,dy;};   // dy: the drawn pelvis under his position, down
static PSX_RL_OBJ struct {
    LookKind kind;unsigned clip;
    bool drawn,mine,eye;                  // last holds a pose; the records may hold ours
    unsigned arms;                        // which arms a weapon holds: 1 right, 2 left
    LookPose last,from,live;
    double t,span;                        // the change under way, in ticks
    std::array<uint32_t,4> wrote[look_joints],raw[look_joints];   // our last words in the records, and the game's
    int32_t px,py,pz,py_drawn;bool seen;
    double floor,turn;                    // eased
    double v0,vy,s;int lead;double along;    // the jump: takeoff speed, place, leading leg, 0 stand to 1 run
    double at,fast,dip;                   // the landing: ticks since, speed; the dip in a gait, ticks since
    uint64_t loads;
} gait_look;
PSX_RL_COPY(gait_look)
static PSX_RL unsigned look_walks,look_jumps,look_lands,look_writes;
PSX_RL_COPY(look_walks) PSX_RL_COPY(look_jumps) PSX_RL_COPY(look_lands) PSX_RL_COPY(look_writes)
static bool jump_look_source() {return stand_setting("DNTTK_JUMP_LOOK","source");}
static const char* walk_debug_json() {
    static char out[300];
    static constexpr const char* names[]={"none","walk","jump","land"};
    std::snprintf(out,sizeof out,"{\"walk\":%.0f,\"pace\":%.0f,\"phase\":%.3f,\"way\":%d,\"steps\":%u,\"seeks\":%u,\"look\":\"%s\",\"s\":%.2f,\"walks\":%u,\"jumps\":%u,\"lands\":%u,\"writes\":%u}",
        walk_gait()==WalkGait::original?0:land_walk_speed(),walk_state.pace,walk_state.phase,walk_state.way,walk_steps,walk_seeks,names[(int)gait_look.kind],gait_look.s,look_walks,look_jumps,look_lands,look_writes);
    return out;
}
static CrouchQuat look_yaw(double a) {return {0,-std::sin(a/2),0,std::cos(a/2)};}   // positive to his right
static double look_ease(double u) {u=std::clamp(u,0.0,1.0);return u*u*(3-2*u);}
static CrouchQuat look_quat(const HostKey& k,unsigned j) {return {k.q[j][0],k.q[j][1],k.q[j][2],k.q[j][3]};}
// A clip at key x (looped or held at its ends): the pose, and the pelvis over the floor.
static bool look_clip(unsigned id,double x,bool loop,CrouchQuat (&q)[look_joints],double& side,double& height) {
    const HostClip* c=anim_host_clip(id);
    if(!c)return false;
    const int n=(int)c->keys.size();
    x=loop?walk_wrap(x)*n:std::clamp(x,0.0,double(n-1));
    const int i=std::min((int)x,n-1),k=loop?(i+1)%n:std::min(i+1,n-1);
    const double u=x-i;const HostKey &a=c->keys[i],&b=c->keys[k];
    for(unsigned j=0;j<look_joints;++j)q[j]=crouch_slerp(look_quat(a,j),look_quat(b,j),u);
    side=(a.root[0]+(b.root[0]-a.root[0])*u)/8;height=(a.root[1]+(b.root[1]-a.root[1])*u)/8;
    return true;
}
// Two clips in one: a walking jump, a landing between two speeds.
static bool look_mix(unsigned one,unsigned two,double share,double x,CrouchQuat (&q)[look_joints],double& height) {
    CrouchQuat other[look_joints];double side,h=0;
    if(!look_clip(one,x,false,q,side,height))return false;
    if(share<=0)return true;
    if(!look_clip(two,x,false,other,side,h))return false;
    for(unsigned j=0;j<look_joints;++j)q[j]=crouch_slerp(q[j],other[j],share);
    height+=(h-height)*share;
    return true;
}
// Which leg is ahead in a pose: 1 the right. Bends about the side axis only.
static int look_lead(const LookPose& p) {
    auto ahead=[&](unsigned hip) {
        const double a=2*std::asin(std::clamp(-p.q[hip][0],-1.0,1.0)),k=2*std::asin(std::clamp(p.q[hip+1][0],-1.0,1.0));
        return std::sin(a)+std::sin(a-k);
    };
    return ahead(5)>ahead(1)+0.25?1:0;
}
static bool look_flight(unsigned a) {return a==97 || a==98 || a==103 || a==104;}
static LookKind look_wanted(unsigned a,unsigned mode) {
    if((a==72 || a==74 || a==76 || a==78) && walk_state.live && walk_state.rated && walk_ours() && anim_host_clip(walk_clip(walk_gait(),walk_ahead)))return LookKind::walk;
    if(!jump_look_source() || gait_look.eye || !anim_host_clip(120) || jetpack_flying_early())return LookKind::none;
    if(mode==9 && (look_flight(a) || (a==108 && gait_look.kind==LookKind::jump)))return LookKind::jump;
    if(mode==0 && (gait_look.kind==LookKind::jump || gait_look.kind==LookKind::land)) {
        const bool pose=a==105 || a==106 || a==94 || a==95;
        if(pose || (a==63 && gait_look.at<90))return LookKind::land;
    }
    return LookKind::none;
}
// The distance covered since the last model, onto the walk's phase.
static void look_travel(double ticks) {
    auto& w=walk_state;
    const int32_t x=(int32_t)psx_mod_read_word(player+4),y=(int32_t)psx_mod_read_word(player+8),z=(int32_t)psx_mod_read_word(player+12);
    const double dx=gait_look.seen?double(x)-gait_look.px:0,dz=gait_look.seen?double(z)-gait_look.pz:0,step=std::hypot(dx,dz);
    gait_look.px=x;gait_look.py=y;gait_look.pz=z;gait_look.seen=true;
    if(!w.live || !w.rated || step>=400)return;
    const WalkGait g=walk_gait();
    if(step>=1) {
        const double yaw=(psx_mod_read_half(player+0x1c)&4095)*6.283185307179586/4096;
        const double f=dx*std::sin(yaw)+dz*std::cos(yaw),r=dx*std::cos(yaw)-dz*std::sin(yaw);
        const WalkWay way=walk_way(std::atan2(r,f),w.way);
        if(way!=w.way) {
            // Backward the clip runs its boots the other way round.
            if((way==walk_back)!=(w.way==walk_back))w.phase=walk_wrap(-w.phase);
            w.way=way;gait_look.turn=walk_turn(std::atan2(r,f),way);
        } else {
            const double want=walk_turn(std::atan2(r,f),way);
            gait_look.turn+=walk_near(want-gait_look.turn,6.283185307179586)*std::min(1.0,ticks/30*look_turn_rate);
        }
        w.phase=walk_wrap(w.phase+step/walk_cycle(g,w.way));
    }
}
static void look_upper(LookPose& p,const CrouchQuat& hips,bool aiming) {
    // hips: the pelvis the weapon arms and the chest hang from in the end.
    CrouchQuat chest{0,0,0,1};
    std::array<CrouchQuat,32> q{};uint32_t m=0;
    if(crouch_channel_pose(3,q,m) && (m>>9&1))chest=q[9];
    if(aiming) {
        if(m>>9&1)p.q[9]=q[9];
        if(m>>16&1)p.q[16]=q[16];
    } else if(gait_look.arms==3)p.q[9]=crouch_qnorm(crouch_qmul(chest,crouch_qinv(hips)));   // both hands: their grip needs the chest they were made on
    const CrouchQuat fix=crouch_qmul(crouch_qmul(chest,crouch_qinv(hips)),crouch_qinv(p.q[9]));
    for(unsigned ch:{1u,2u}) {
        if(!aiming && !(gait_look.arms&ch))continue;
        std::array<CrouchQuat,32> a{};uint32_t am=0;
        if(!crouch_channel_pose(ch,a,am))continue;
        const unsigned first=ch==1?13:10;
        for(unsigned j=first;j<first+3;++j) if(am>>j&1)p.q[j]=j==first && !aiming?crouch_qnorm(crouch_qmul(a[j],fix)):a[j];
    }
}
// The game measures itself on the model it built: the lowest joint decides when
// a fall has reached the floor (0x8007a98c, player+0x10), the hands where a
// ledge is. So the model is built once more from the original's own pose, kept
// here, and put back before the next update looks at it. What is drawn in
// between is ours; what he can do is the original's to the last unit.
static PSX_RL_OBJ struct {
    bool held;uint32_t at,low;std::array<uint32_t,8*duke_joints> joints;uint64_t loads;
} look_body;
PSX_RL_COPY(look_body)
static void look_body_keep(CPUState* cpu) {
    look_body.held=false;
    const uint32_t at=psx_mod_read_word(player+0x3c);
    if(at<0x80010000u || at>0x801ff000u || (at&3))return;
    const bool aimed=(psx_mod_read_word(player+0x224)&0x200100) || psx_mod_read_half(player+0x2b8) || psx_mod_read_half(player+0x2b4) ||
        (psx_mod_read_half(player+0x358)&3)==3;          // the game's own choice of the two builds, 0x800426f0
    const HopV shift=look_shift,kick=hop.shift;const double height=hop.height;
    look_shift={};hop.shift={};hop.height=0;             // hop_root runs in this build too
    const bool built=original_call(cpu,aimed?0x80097c04:0x800987cc,at);
    look_shift=shift;hop.shift=kick;hop.height=height;
    if(!built)return;
    for(unsigned i=0;i<look_body.joints.size();++i)look_body.joints[i]=psx_mod_read_word(at+4*i);
    look_body.low=psx_mod_read_word(player+0x10);look_body.at=at;look_body.loads=psx_mod_savestate_loads();look_body.held=true;
}
// First of the player update's helpers.
static void walk_look_restore() {
    if(!look_body.held)return;
    look_body.held=false;
    if(look_body.loads!=psx_mod_savestate_loads() || look_body.at!=psx_mod_read_word(player+0x3c))return;
    for(unsigned i=0;i<look_body.joints.size();++i)psx_mod_write_word(look_body.at+4*i,look_body.joints[i]);
    psx_mod_write_word(player+0x10,look_body.low);
}
// 0x800411b8 (player update, last call before the model build).
static void walk_look_pose(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634)return;
    const double ticks=source_ticks();
    if(psx_mod_savestate_loads()!=gait_look.loads) {gait_look={};gait_look.loads=psx_mod_savestate_loads();}
    const bool on=input_modernized() && independent_camera() && (walk_gait()!=WalkGait::original || jump_look_source());
    const uint32_t desc=on || gait_look.mine?duke_model():0;
    if(!desc) {gait_look.kind=LookKind::none;gait_look.drawn=gait_look.mine=gait_look.seen=false;return;}
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c);
    const bool eye=fp_blend>0;
    if(eye!=gait_look.eye) {gait_look.eye=eye;gait_look.drawn=false;}
    look_travel(ticks);
    uint32_t rec[look_joints];
    for(unsigned j=0;j<look_joints;++j) {
        rec[j]=crouch_joint_record(desc,j);
        if(!rec[j])return;
        std::array<uint32_t,4> now;for(int i=0;i<4;++i)now[i]=psx_mod_read_word(rec[j]+4*i);
        // A record the game did not write again still holds ours, not its own pose.
        if(!gait_look.mine || now!=gait_look.wrote[j]) {gait_look.raw[j]=now;gait_look.live.q[j]=crouch_record_q(rec[j]);}
    }
    gait_look.live.x=gait_look.live.dy=0;
    const LookKind before=gait_look.kind;
    const LookKind kind=look_wanted(a,mode);
    const double at=(int32_t)psx_mod_read_word(player+8),floor=(int32_t)psx_mod_read_word(player+0x1c8);
    const double vy=(int32_t)psx_mod_read_word(player+0x1f8);
    gait_look.floor=kind==LookKind::jump || !gait_look.drawn || std::abs(floor-gait_look.floor)>300?floor:gait_look.floor+(floor-gait_look.floor)*std::min(1.0,ticks*0.035);
    unsigned arms=0;
    for(unsigned ch:{1u,2u}) {const unsigned u=psx_mod_read_half(player+0x60+0x14*ch);if(u<63 || u==109)arms|=ch;}
    const bool aiming=psx_mod_read_word(player+0x224)&0x100;
    unsigned clip=0;bool again=false;
    if(kind==LookKind::walk)clip=walk_clip(walk_gait(),walk_state.way);
    if(kind==LookKind::jump) {
        again=before==LookKind::jump && vy<gait_look.vy-64;      // up again: a hop out of the landing
        if(before!=LookKind::jump || again) {
            gait_look.v0=std::max(1.0,-vy);gait_look.s=1;gait_look.lead=gait_look.drawn?look_lead(gait_look.last):0;
            gait_look.along=a==97?0:a==98?0.5:1;++look_jumps;
        }
        gait_look.v0=std::max(gait_look.v0,-vy);gait_look.vy=vy;
        gait_look.s=std::clamp(-vy/gait_look.v0,std::max(-2.0,gait_look.s-0.35),std::min(1.0,gait_look.s+0.35));
        gait_look.at=0;gait_look.fast=std::clamp(-gait_look.s,1.0,2.0);clip=120;
    }
    if(kind==LookKind::land) {
        if(before==LookKind::jump)++look_lands;
        clip=126;
    }
    if(before==LookKind::jump && mode==0)gait_look.dip=kind==LookKind::land?1000:0;
    if(kind!=before || clip!=gait_look.clip || arms!=gait_look.arms || again) {
        gait_look.from=gait_look.last;gait_look.t=0;
        gait_look.span=!gait_look.drawn?0:kind==LookKind::jump?look_blend_jump:kind==LookKind::land || a==96?look_blend_land:look_blend_walk;   // 96, the wind-up, drops him at once
        // Between two poses on the floor the drawn height goes on from where it was.
        if(kind!=LookKind::jump && before!=LookKind::jump && gait_look.drawn)gait_look.from.dy+=double(gait_look.py_drawn)-at;
        if(kind==LookKind::walk && before!=LookKind::walk)++look_walks;
    }
    gait_look.kind=kind;gait_look.clip=clip;gait_look.arms=arms;
    gait_look.t+=ticks;
    const double u=gait_look.span>0?look_ease(gait_look.t/gait_look.span):1;
    LookPose p=gait_look.live;double height=0,side=0;bool shown=kind!=LookKind::none;
    if(kind==LookKind::walk) {
        shown=look_clip(clip,walk_state.phase,true,p.q,side,height);
        const CrouchQuat hips=p.q[0];
        p.q[0]=crouch_qmul(hips,look_yaw(gait_look.turn));
        p.q[9]=crouch_qnorm(crouch_qmul(crouch_qmul(crouch_qmul(p.q[9],hips),look_yaw(gait_look.turn*0.3)),crouch_qinv(p.q[0])));
        p.q[16]=crouch_qnorm(crouch_qmul(p.q[16],look_yaw(-gait_look.turn*0.3)));
        p.x=side;p.dy=gait_look.floor-height-at;
    } else if(kind==LookKind::jump) {
        shown=look_mix(120+gait_look.lead,122+gait_look.lead,gait_look.along,(1-gait_look.s)*20,p.q,height);
    } else if(kind==LookKind::land) {
        gait_look.at+=ticks;
        shown=look_mix(126+gait_look.lead,128+gait_look.lead,gait_look.fast-1,gait_look.at/5,p.q,height);
        p.dy=gait_look.floor-height-at;
    }
    if(kind!=LookKind::land && mode==0 && gait_look.dip<51) {
        // Landing in the walk or the run: a short give, gone after 0.17 s.
        gait_look.dip+=ticks;
        const double x=gait_look.dip/15;
        p.dy+=26*std::pow(gait_look.fast,0.9)*x*std::exp(1-x)*(1-look_ease((gait_look.dip/51-0.35)/0.65));
    }
    if(!gait_look.drawn || u>=1)gait_look.from=p;
    LookPose out;
    for(unsigned j=0;j<look_joints;++j)out.q[j]=u<1?crouch_slerp(gait_look.from.q[j],p.q[j],u):crouch_qnorm(p.q[j]);
    out.x=gait_look.from.x+(p.x-gait_look.from.x)*u;out.dy=gait_look.from.dy+(p.dy-gait_look.from.dy)*u;
    if(tp_active)out.dy*=0.5;                        // the kick's own boot stands on the floor
    const bool write=shown || u<1 || gait_look.mine;
    if(write && eye) {
        // Only the legs, turned as if they hung from the clip's pelvis.
        const CrouchQuat under=crouch_qmul(out.q[0],crouch_qinv(gait_look.live.q[0]));
        for(unsigned j:{1u,5u})out.q[j]=crouch_qnorm(crouch_qmul(out.q[j],under));
        for(unsigned j=0;j<look_joints;++j) if(j<1 || j>8)out.q[j]=gait_look.live.q[j];
        out.x=out.dy=0;
    } else if(write && (shown || u<1))look_upper(out,out.q[0],aiming);
    if(write) {
        for(unsigned j=0;j<look_joints;++j)for(int i=0;i<4;++i)psx_mod_write_word(rec[j]+4*i,gait_look.raw[j][i]);
        if(shown || u<1) {
            look_body_keep(cpu);
            for(unsigned j=0;j<look_joints;++j) if(!eye || (j>=1 && j<=8))crouch_record_write(rec[j],out.q[j]);
        }
        for(unsigned j=0;j<look_joints;++j) {
            for(int i=0;i<4;++i)gait_look.wrote[j][i]=psx_mod_read_word(rec[j]+4*i);
        }
        ++look_writes;
    }
    gait_look.mine=shown || u<1;
    gait_look.last=out;gait_look.drawn=true;gait_look.py_drawn=(int32_t)at;
    // For hop_root, in the world.
    const double yaw=(psx_mod_read_half(player+0x1c)&4095)*6.283185307179586/4096;
    look_shift={std::cos(yaw)*out.x,out.dy,-std::sin(yaw)*out.x};
}
