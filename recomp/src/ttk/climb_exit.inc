// D35I5 - off a climb without the wait (Modernized, LADDER CLIMBING MODERN;
// Classic and Vanilla keep the original). Measured offscreen (note 627),
// fields at 60 a second from the exit clip to Duke walking:
//  * the bottom step-offs are the floor mounts played backward: pole and chain
//    191 89-90 (feet down at about 46, then about 44 standing up with the
//    hands still out), wall 197 74 (46 + 28), ladder 185 64 (a slow climb
//    down, about 300 units a second);
//  * the ladder and wall top exits share one clip (190 / 206): 100, the first
//    five keys (about 48 fields) a still hang; the pole top 196 73, three.
// The user chose B for both (the D35I3 recipe backward):
//  * an exit clip is entered at its first key that carries weight (the drop
//    onto the feet at the bottom, the pull-up at the top): just after the
//    animation runner has started it (0x800411b8), every body channel jumps
//    to that key, still blending from the climb pose on screen; the root
//    motion of the keys it skips is given over the kept key, so Duke lands
//    where the original puts him;
//  * once the feet are down (the bottom) or on the top, Duke is handed to the
//    floor as the original's own end of the clip does (0x8004cb68: mode 0,
//    the idle 63, the channel restarted), with the height still to come
//    added at once (the top's step onto the floor eased over climb_exit_step
//    updates, the bottom's stand-up step left out); the mode-0 handler then
//    walks on with whatever direction is held, and the game blends the pose
//    from the crouch.
// No clip plays faster: keys are skipped and handed over, never sped up.
// Developer: DNTTK_CLIMB_EXIT=original keeps the original exits.
static constexpr unsigned climb_exit_step=4;   // updates
struct ClimbExitKind {unsigned anim;unsigned surface;bool reverse;unsigned keys,enter,leave;};
// surface: 1 ladder, 2 wall, 3 pole or chain. Keys count in play order from
// the clip's start (a backward clip plays its last frame first). enter: the
// first key kept; leave: the first key not shown (the hand-over).
static constexpr ClimbExitKind climb_exit_kinds[]={
    {191,3,true,8,3,5},     // keep the drop (+265) and the bounce: feet down
    {185,1,true,7,3,6},     // keep the last rungs (+143, +13, +30)
    {197,2,true,8,3,6},     // keep the drop (+157, +200) and the bounce
    {190,1,false,11,5,8},   // keep the pull-up (5..7)
    {206,2,false,11,5,8},
    {196,3,false,8,3,6},
};
// stage 1: the clip has had one update (its first key's rate is measured
// there); stage 2: entered, the skipped motion eased in over the kept key.
static PSX_RL_OBJ struct {bool active;const ClimbExitKind* kind;unsigned stage,u,n;int32_t x,y,z;double add[3],done[3];} climb_exit;
PSX_RL_COPY(climb_exit)
static PSX_RL_OBJ struct {uint32_t flags;unsigned mode;} climb_exit_last;
PSX_RL_COPY(climb_exit_last)
static PSX_RL unsigned climb_exit_entries,climb_exit_handovers;
PSX_RL_COPY(climb_exit_entries) PSX_RL_COPY(climb_exit_handovers)
static bool climb_exit_wanted() {
    const char* v=std::getenv("DNTTK_CLIMB_EXIT");
    if(v && !std::strcmp(v,"original"))return false;
    return ladder_climbing_modern() && !psx_mod_replay_active() && player_identity_ready();
}
static unsigned climb_exit_surface(uint32_t flags) {
    if(plain_ladder(flags))return 1;
    if(climb_wall_object(flags))return 2;
    if(pole_object(flags))return 3;
    return 0;
}
static void climb_exit_trace(const char* what) {
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
        std::fprintf(stderr,"ttk-climb-exit %s anim=%u xyz=%d %d %d cur=%u\n",what,psx_mod_read_half(player+0x60),
                     (int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12),psx_mod_read_half(player+0x66));
}
// The clip record of animation a's channel: first frame, count.
static bool climb_exit_clip(unsigned a,unsigned channel,uint32_t& first,uint32_t& count) {
    const int clip=int16_t(psx_mod_read_half(0x800c2d64+8*a+2*channel));
    if(clip<0 || clip>=2048)return false;
    first=psx_mod_read_half(0x800d8328+4*clip);count=psx_mod_read_half(0x800d8328+4*clip+2);
    return count && first!=0xffff;
}
static uint32_t climb_exit_ticks(uint32_t frame) {
    const uint32_t frames=psx_mod_read_word(0x800d8324);
    return frames?psx_mod_read_word(frames+8*frame)>>16:0;
}
static int32_t climb_exit_s14(uint32_t v) {v&=0x3fff;return int32_t(v^0x2000)-0x2000;}
// A frame's root translation (the ROT command of joint 0 with bit 29).
static bool climb_exit_root(uint32_t frame,int32_t r[3]) {
    const uint32_t frames=psx_mod_read_word(0x800d8324),cmds=psx_mod_read_word(0x800d8320);
    if(!frames || !cmds)return false;
    const uint32_t first=psx_mod_read_half(frames+8*frame+4),n=psx_mod_read_half(frames+8*frame+6);
    for(uint32_t j=first;j<first+n && j<first+64;++j) {
        const uint32_t w0=psx_mod_read_word(cmds+8*j),w1=psx_mod_read_word(cmds+8*j+4);
        if((w1>>27)!=0 || !(w0>>29&1))continue;
        r[0]=climb_exit_s14(w0);r[1]=climb_exit_s14(w0>>14);r[2]=climb_exit_s14(w1);
        return true;
    }
    r[0]=r[1]=r[2]=0;return true;
}
// The world motion of play keys [from, to) after the first: forward, the key's
// own root; backward, minus the root of the frame after it; turned by Duke's
// heading as the mode-8 handler turns it (0x80066e34, yaw +0x1c plus +0x2b4).
static bool climb_exit_motion(const ClimbExitKind& k,unsigned from,unsigned to,double out[3]) {
    out[0]=out[1]=out[2]=0;
    uint32_t first,count;
    if(!climb_exit_clip(k.anim,0,first,count) || count!=k.keys)return false;
    double l[3]={0,0,0};
    for(unsigned p=std::max(from,1u);p<to && p<count;++p) {
        int32_t r[3];
        if(k.reverse){if(!climb_exit_root(first+count-p,r))return false;for(int i=0;i<3;++i)l[i]-=r[i];}
        else {if(!climb_exit_root(first+p,r))return false;for(int i=0;i<3;++i)l[i]+=r[i];}
    }
    const double yaw=double((psx_mod_read_half(player+0x1c)+psx_mod_read_half(player+0x2b4))&4095)*(2*M_PI/4096);
    const double c=std::cos(yaw),s=std::sin(yaw);
    out[0]=c*l[0]+s*l[2];out[1]=l[1];out[2]=-s*l[0]+c*l[2];
    return true;
}
// A frame's root, turned into the world as climb_exit_motion turns it.
static bool climb_exit_world_root(uint32_t frame,double out[3]) {
    int32_t r[3];
    if(!climb_exit_root(frame,r))return false;
    const double yaw=double((psx_mod_read_half(player+0x1c)+psx_mod_read_half(player+0x2b4))&4095)*(2*M_PI/4096);
    const double c=std::cos(yaw),s=std::sin(yaw);
    out[0]=c*r[0]+s*r[2];out[1]=r[1];out[2]=-s*r[0]+c*r[2];
    return true;
}
// Once per player update at 0x8005a210: remember the surface while climbing.
static void climb_exit_update() {
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    if(mode==3)climb_exit_last={object_type_flags(psx_mod_read_word(player+0x17c)),3};
    else if(mode!=8)climb_exit_last={0,mode};
    if(climb_exit.active && (mode!=8 || psx_mod_read_half(player+0x60)!=climb_exit.kind->anim))climb_exit.active=false;
}
// The play key channel 0 is blending into.
static int climb_exit_key(const ClimbExitKind& k) {
    uint32_t first,count;
    if(!climb_exit_clip(k.anim,0,first,count) || count!=k.keys)return -1;
    const uint32_t cur=psx_mod_read_half(player+0x66);
    if(cur<first || cur>=first+count)return -1;
    const unsigned i=cur-first;
    return int(k.reverse?count-1-i:i);
}
static void climb_exit_seek(const ClimbExitKind& k,unsigned key) {
    for(unsigned c=0;c<4;++c) {
        const uint32_t ch=player+0x60+0x14*c;
        if(psx_mod_read_half(ch)!=k.anim)continue;
        uint32_t first,count;
        if(!climb_exit_clip(k.anim,c,first,count) || key>=count)continue;
        const uint32_t frame=first+(k.reverse?count-1-key:key);
        psx_mod_write_half(ch+6,frame);
        psx_mod_write_half(ch+2,climb_exit_ticks(frame));
    }
}
static void climb_exit_move(const double d[3]) {
    for(int i=0;i<3;++i) {
        const int32_t v=int32_t(std::lround(d[i]));
        if(v)psx_mod_write_word(player+4+4*i,(int32_t)psx_mod_read_word(player+4+4*i)+v);
    }
}
static void climb_exit_ease() {
    auto& m=climb_exit;
    if(m.stage!=2 || m.u>=m.n)return;
    ++m.u;
    const double t=double(m.u)/m.n,e=t*t*(3-2*t);
    double d[3];
    for(int i=0;i<3;++i){d[i]=std::lround(m.add[i]*e)-m.done[i];m.done[i]+=d[i];}
    climb_exit_move(d);
}
// The original's end of a step-off (0x8004cb68), early: the idle 63 in mode 0,
// with the root motion of the keys not shown given at once.
static PSX_RL_OBJ struct {unsigned u,n;double add[2],done[2];} climb_exit_after;
PSX_RL_COPY(climb_exit_after)
static void climb_exit_hand_over(const ClimbExitKind& k,int key) {
    double rest[3];
    if(climb_exit.u<climb_exit.n){for(int i=0;i<3;++i)rest[i]=climb_exit.add[i]-climb_exit.done[i];climb_exit_move(rest);climb_exit.u=climb_exit.n;}
    // The keys not shown: their height at once, so Duke stands at the floor
    // the original brings him to. Their step (the stand-up's step back or to
    // the side at the bottom) is left out there: he stands where he landed.
    // At the top it is the step onto the floor, eased over climb_exit_step.
    if(climb_exit_motion(k,unsigned(key),k.keys,rest)) {
        const double up[3]={0,rest[1],0};climb_exit_move(up);
        if(!k.reverse)climb_exit_after={0,climb_exit_step,{rest[0],rest[2]},{0,0}};
    }
    psx_mod_write_byte(player+0x22c,0);
    psx_mod_write_half(player+0x60,63);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    ++climb_exit_handovers;climb_exit_trace("hand-over");
}
// At 0x800411b8, after the animation runner and before the model build.
static void climb_exit_late(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634)return;
    auto& m=climb_exit;
    if(!climb_exit_wanted() || !identity()){m.active=false;climb_exit_after.n=0;return;}
    const unsigned a=psx_mod_read_half(player+0x60),mode=psx_mod_read_byte(player+0x22c);
    if(auto& f=climb_exit_after;f.u<f.n) {
        if(mode!=0)f.n=0;
        else {
            ++f.u;const double t=double(f.u)/f.n,e=t*t*(3-2*t);
            double d[3]={std::lround(f.add[0]*e)-f.done[0],0,std::lround(f.add[1]*e)-f.done[1]};
            f.done[0]+=d[0];f.done[1]+=d[2];climb_exit_move(d);
        }
    }
    if(mode!=8){m.active=false;return;}
    if(m.active) {
        const ClimbExitKind& k=*m.kind;
        const int key=climb_exit_key(k);
        if(m.stage==1) {
            // One update of the first key has moved Duke: its whole motion is
            // that rate over the key's ticks (it holds the change of pelvis
            // offset from the climb clip, which only the game knows).
            uint32_t first,count;
            if(key!=0 || !climb_exit_clip(k.anim,0,first,count)){m.active=false;return;}
            const uint32_t frame=psx_mod_read_half(player+0x66),ticks=climb_exit_ticks(frame),left=psx_mod_read_half(player+0x62);
            if(!ticks || left>=ticks){m.active=false;return;}
            const double done=double(ticks-left),whole=double(ticks)/done;
            const int32_t now[3]={(int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12)};
            const int32_t then[3]={m.x,m.y,m.z};
            double skip[3];
            climb_exit_motion(k,1,k.enter,skip);
            for(int i=0;i<3;++i){m.add[i]=(now[i]-then[i])*(whole-1)+skip[i];m.done[i]=0;}
            if(std::getenv("DNTTK_CLIMB_EXIT_NOSEEK")){m.active=false;return;}
            // A backward clip moves Duke by minus the root of the channel's
            // previous frame (0x800451a0), which after the jump is still the
            // climb clip's: the difference to the kept key's own motion
            // (minus the root of the frame after it) is added too.
            if(k.reverse) {
                const uint32_t prev=psx_mod_read_half(player+0x64),kept=first+count-1-k.enter;
                double a[3],b[3];
                if(prev!=kept+1 && climb_exit_world_root(prev,a) && climb_exit_world_root(kept+1,b))
                    for(int i=0;i<3;++i)m.add[i]+=a[i]-b[i];
            }
            climb_exit_seek(k,k.enter);
            m.n=std::max(1u,unsigned(std::lround(climb_exit_ticks(psx_mod_read_half(player+0x66))/done)));
            m.u=0;m.stage=2;
            ++climb_exit_entries;climb_exit_trace("enter");
            if(std::getenv("DNTTK_TRAVERSAL_TRACE"))std::fprintf(stderr,"ttk-climb-exit add=%.0f %.0f %.0f skip=%.0f %.0f %.0f n=%u ba=%d yaw=%u\n",m.add[0],m.add[1],m.add[2],skip[0],skip[1],skip[2],m.n,int16_t(psx_mod_read_half(player+0xba)),psx_mod_read_half(player+0x1c));
            return;
        }
        climb_exit_ease();
        if(key>=int(k.leave)){climb_exit_hand_over(k,key);m.active=false;}
        return;
    }
    if(climb_exit_last.mode!=3)return;
    const unsigned surface=climb_exit_surface(climb_exit_last.flags);
    for(const auto& k:climb_exit_kinds) {
        if(k.anim!=a || k.surface!=surface || psx_mod_read_half(player+0x6a)!=(k.reverse?1:0))continue;
        climb_exit_last.mode=8;
        if(climb_exit_key(k)!=0)return;
        m={true,&k,1,0,0,(int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12),{0,0,0},{0,0,0}};
        climb_exit_trace("start");
        return;
    }
}
static const char* climb_exit_debug_json() {
    static char buffer[192];
    std::snprintf(buffer,sizeof buffer,"{\"active\":%s,\"stage\":%u,\"entries\":%u,\"handovers\":%u,\"anim\":%u}",
        climb_exit.active?"true":"false",climb_exit.stage,climb_exit_entries,climb_exit_handovers,climb_exit.active?climb_exit.kind->anim:0);
    return buffer;
}
