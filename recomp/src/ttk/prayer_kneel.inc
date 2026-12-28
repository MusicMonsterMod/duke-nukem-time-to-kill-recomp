// D22H10: Duke genuflects at a prayer bench (HOLY TERROR, type 368).
//
// The original gives the bench interaction class 12, and the shared use
// selector 0x800513e4 plays the crouch transition 176 for it (note 238): E
// dips Duke into the crouch 178 and straight back up in about half a second,
// and a held E keeps the crouch until it is released. Modernized replaces the
// look with an authored genuflect (tools/local/ttk_prayer_kneel.py, host clip
// prayer_clip in ttk-anim.pack, chosen by the user): the left knee goes down
// as the left foot steps back, the right foot stays planted, the right hand
// rests on the bench's cap, the left on the raised knee, the head bows; one
// slow breath; then up the same way. Every joint is written here at
// 0x800411b8 after every channel blend (as monitor_use_pose), so third
// person, first person, reflections and redraws show one pose; the clip's
// root command gives the pelvis height (player +8 from the floor +0x1c8) and
// the pelvis offset in Duke's frame.
//
// Timing is the host's and fixed (no hold on E): from the moment the use
// installs 176, the prayer runs prayer_total_ms. pc_input holds the original's
// Cross for that long (prayer_pad_request), which is the original's own
// held-E path: the use completes into the crouch 178 and the crouch stays.
// Then Cross is released (and kept up until E is let go) and the original
// stands Duke up; the clip is already standing, so the stand-up does not
// show, and the pose hands back to the live idle over prayer_ramp_out_ms. No
// D-pad or jump reaches the game meanwhile, and the crouch walk stands down
// (crouch_walk_eligible). Duke is squared to the bench over prayer_align_ms
// at the start: faced into its near face, prayer_face_distance from it, and
// within prayer_lateral of its middle. The use's object, callback, weapon
// stow and redraw stay the original's. Vanilla, and DNTTK_PRAYER=original,
// keep the dip.
static constexpr unsigned prayer_clip=81,prayer_class=12,prayer_anim=176;
static constexpr double prayer_key_ms=50;                      // ttk_prayer_kneel.py KEY_STEP_MS
static constexpr double prayer_down_ms=750,prayer_pray_ms=1600,prayer_rise_ms=900;   // DOWN_MS, PRAY_MS, RISE_MS
static constexpr double prayer_total_ms=prayer_down_ms+prayer_pray_ms+prayer_rise_ms;
static constexpr double prayer_ramp_in_ms=80,prayer_ramp_out_ms=150,prayer_align_ms=450;
static constexpr double prayer_face_distance=85;               // ttk_prayer_kneel.py GEN_FACE
static constexpr double prayer_lateral=80;
enum class PrayerPhase {idle,playing,standing};
static PSX_RL_OBJ PrayerPhase prayer_phase=PrayerPhase::idle;
PSX_RL_COPY(prayer_phase)
static PSX_RL double prayer_start_ms,prayer_weight,prayer_last_ms=-1;
PSX_RL_COPY(prayer_start_ms) PSX_RL_COPY(prayer_weight) PSX_RL_COPY(prayer_last_ms)
static PSX_RL int prayer_heading=-1;   // the yaw last written (4096ths), -1 = none
PSX_RL_COPY(prayer_heading)
static PSX_RL double prayer_from[3],prayer_to[3],prayer_yaw_from,prayer_yaw_to;   // [0] x, [2] z; yaw in 4096ths
PSX_RL_COPY(prayer_from) PSX_RL_COPY(prayer_to) PSX_RL_COPY(prayer_yaw_from) PSX_RL_COPY(prayer_yaw_to)
static PSX_RL bool prayer_aligned;
PSX_RL_COPY(prayer_aligned)
static PSX_RL uint32_t prayer_object;
PSX_RL_COPY(prayer_object)
static PSX_RL uint64_t prayer_uses,prayer_writes,prayer_missing,prayer_releases;
PSX_RL_COPY(prayer_uses) PSX_RL_COPY(prayer_writes) PSX_RL_COPY(prayer_missing) PSX_RL_COPY(prayer_releases)
static bool prayer_wanted() {
    if(!input_modernized() || psx_mod_replay_active())return false;
    static const bool original=[]{const char* v=std::getenv("DNTTK_PRAYER");return v && !std::strcmp(v,"original");}();
    return !original;
}
static unsigned prayer_object_class(uint32_t object) {
    if((object&3) || object<0x80010000u || object>=0x80200000u)return 0;
    const uint32_t table=psx_mod_read_word(0x800d2660);
    const unsigned type=psx_mod_read_half(object+0x2c);
    if(table<0x80010000u || table>=0x80200000u || (table&3) || type>=object_type_count)return 0;
    return psx_mod_read_byte(table+28*type+4);
}
// The original's use of a class-12 object in progress (committed, stage set).
static bool prayer_use_running(uint32_t& object) {
    if(!(psx_mod_read_word(player+0x224)&0x40))return false;
    const unsigned stage=psx_mod_read_byte(player+0x27d);
    if(stage<1 || stage>8)return false;
    object=psx_mod_read_word(player+0x290);
    return prayer_object_class(object)==prayer_class;
}
// Square Duke to the bench: the bench's depth is its box's shorter horizontal
// axis; Duke kneels at the near face, facing in.
static void prayer_plan_alignment() {
    prayer_aligned=false;
    prayer_from[0]=prayer_to[0]=(int32_t)psx_mod_read_word(player+4);
    prayer_from[2]=prayer_to[2]=(int32_t)psx_mod_read_word(player+12);
    int16_t b[8];
    if(!prayer_object || !ladder_box(prayer_object,b))return;
    const double a=(psx_mod_read_half(prayer_object+0x1c)&4095)*tau/4096;
    const double ux=std::cos(a),uz=-std::sin(a),vx=std::sin(a),vz=std::cos(a);   // local x, local z in world
    const double lx=(b[0]+b[4])/2.0,lz=(b[2]+b[6])/2.0;
    const double cx=(int32_t)psx_mod_read_word(prayer_object+4)+lx*ux+lz*vx;
    const double cz=(int32_t)psx_mod_read_word(prayer_object+12)+lx*uz+lz*vz;
    const double wx=std::abs(b[4]-b[0])/2.0,wz=std::abs(b[6]-b[2])/2.0;
    const bool depth_z=wz<=wx;
    double nx=depth_z?vx:ux,nz=depth_z?vz:uz,tx=depth_z?ux:vx,tz=depth_z?uz:vz;
    const double half_depth=depth_z?wz:wx,half_width=depth_z?wx:wz;
    const double px=(int32_t)psx_mod_read_word(player+4),pz=(int32_t)psx_mod_read_word(player+12);
    const double side=(px-cx)*nx+(pz-cz)*nz;                      // Duke's side of the bench
    if(side<0){nx=-nx;nz=-nz;}
    const double lateral=std::clamp((px-cx)*tx+(pz-cz)*tz,-std::min(prayer_lateral,half_width),std::min(prayer_lateral,half_width));
    const double out=half_depth+prayer_face_distance;
    prayer_to[0]=cx+nx*out+tx*lateral;prayer_to[2]=cz+nz*out+tz*lateral;
    // Facing into the bench: forward (sin a, cos a) = -n.
    prayer_yaw_from=psx_mod_read_half(player+0x1c)&4095;
    double yaw=std::atan2(-nx,-nz)*4096/tau;
    double d=std::fmod(yaw-prayer_yaw_from+6144.0,4096.0)-2048.0;
    prayer_yaw_to=prayer_yaw_from+d;
    // A use from much further away than the bench's own reach is not lined up.
    prayer_aligned=std::hypot(prayer_to[0]-px,prayer_to[2]-pz)<400;
    if(!prayer_aligned){prayer_to[0]=px;prayer_to[2]=pz;}
}
// One key of the clip: joint quaternions (ROT id order) and the root command.
static bool prayer_key(unsigned k,std::array<std::array<int32_t,4>,32>& q,uint32_t& mask,double root[3]) {
    uint32_t first,count;
    if(!ttk::anim_extra_clip(prayer_clip,first,count) || count<3)return false;
    k=std::min(k,count-2);
    if(!crouch_frame_quats(first+1+k,q,mask))return false;
    const uint32_t frm=psx_mod_read_word(0x800d8324),rot=psx_mod_read_word(0x800d8320);
    const uint32_t w1=psx_mod_read_word(frm+8*(first+1+k)+4),begin=w1&0xffff,n=w1>>16;
    auto sx=[](uint32_t v){v&=0x3fff;return double(int32_t(v&0x2000?v-0x4000:v));};
    for(uint32_t c=begin;c<begin+n && c<begin+32;++c) {
        const uint32_t a=psx_mod_read_word(rot+8*c),b=psx_mod_read_word(rot+8*c+4);
        if((a>>29)&1) {root[0]=sx(a);root[1]=sx(a>>14);root[2]=sx(b);return true;}
    }
    return false;
}
static bool prayer_sample(double ms,std::array<CrouchQuat,32>& out,uint32_t& mask,double root[3]) {
    const double at=std::clamp(ms,0.0,prayer_total_ms)/prayer_key_ms;
    const unsigned k0=unsigned(at);
    const double f=at-k0;
    std::array<std::array<int32_t,4>,32> a{},b{};uint32_t ma=0,mb=0;double ra[3],rb[3];
    if(!prayer_key(k0,a,ma,ra) || !prayer_key(k0+1,b,mb,rb))return false;
    mask=ma&mb;
    for(unsigned j=0;j<32;++j) if(mask>>j&1)
        out[j]=crouch_slerp(crouch_qnorm({double(a[j][0]),double(a[j][1]),double(a[j][2]),double(a[j][3])}),
                            crouch_qnorm({double(b[j][0]),double(b[j][1]),double(b[j][2]),double(b[j][3])}),f);
    for(int i=0;i<3;++i)root[i]=ra[i]+(rb[i]-ra[i])*f;
    return true;
}
// The prayer owns Duke (the crouch walk stands down) until the hand-back ends;
// it holds the original crouch only while playing: then the Modernized crouch
// (crouch.inc) adopts the kneel with no crouch held and stands Duke up, as it
// does after an original use's crouch when E is let go.
static bool prayer_owns() {return prayer_phase!=PrayerPhase::idle;}
static bool prayer_holds_crouch() {return prayer_phase==PrayerPhase::playing;}
// pc_input: 1 while the prayer holds the original's crouch (Cross held, no
// D-pad or jump), 0 otherwise.
int prayer_pad_request() {return prayer_phase==PrayerPhase::playing ? 1 : 0;}
// Duke's heading while he kneels: kept after the original's heading update
// (0x80058120) and at the pose, so nothing turns him with the view.
static void prayer_face() {
    if(prayer_phase==PrayerPhase::idle || prayer_heading<0)return;
    psx_mod_write_half(player+0x1c,uint16_t(prayer_heading));psx_mod_write_half(player+0x24,uint16_t(prayer_heading));
}
static void prayer_update(CPUState* cpu) {
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x80042634)return;
    const double now=input_clock_ms();
    const double dt=prayer_last_ms<0 ? 0 : std::clamp(now-prayer_last_ms,0.0,100.0);
    prayer_last_ms=now;
    const unsigned anim=psx_mod_read_half(player+0x60);
    uint32_t object=0;
    const bool use=prayer_use_running(object);
    if(prayer_phase==PrayerPhase::idle) {
        if(!prayer_wanted() || !use || anim!=prayer_anim || !duke_model())return;
        uint32_t f,n;
        if(!ttk::anim_extra_clip(prayer_clip,f,n)){++prayer_missing;return;}
        prayer_phase=PrayerPhase::playing;prayer_start_ms=now;prayer_weight=0;prayer_object=object;
        prayer_plan_alignment();
        prayer_heading=psx_mod_read_half(player+0x1c)&4095;
        ++prayer_uses;
    }
    // Leaving the crouch for anything but the stand-up (a hit, a fall, a
    // savestate) ends the prayer at once.
    const bool crouching=anim==176 || anim==178;
    if(prayer_phase==PrayerPhase::playing && (!crouching || !prayer_wanted())) {prayer_phase=PrayerPhase::standing;}
    const double t=now-prayer_start_ms;
    if(prayer_phase==PrayerPhase::playing && t>=prayer_total_ms) {prayer_phase=PrayerPhase::standing;++prayer_releases;}
    // Standing: the clip's last key (standing) until the original is back on
    // its idle, then hand back to the live pose.
    const bool back=prayer_phase==PrayerPhase::standing && !crouching;
    prayer_weight=std::clamp(prayer_weight+(back ? -dt/prayer_ramp_out_ms : dt/prayer_ramp_in_ms),0.0,1.0);
    if(prayer_phase==PrayerPhase::playing && dt==0)prayer_weight=std::max(prayer_weight,1e-3);
    if(back && prayer_weight<=0) {prayer_phase=PrayerPhase::idle;prayer_object=0;prayer_heading=-1;return;}
    const uint32_t desc=duke_model();
    std::array<CrouchQuat,32> q{};uint32_t mask=0;double root[3];
    if(!desc || !prayer_sample(prayer_phase==PrayerPhase::playing ? t : prayer_total_ms,q,mask,root)) {++prayer_missing;return;}
    const double w=prayer_weight*prayer_weight*(3-2*prayer_weight);
    for(unsigned j=0;j<=16;++j) {
        if(!(mask>>j&1))continue;
        const uint32_t r=crouch_joint_record(desc,j);
        if(r)crouch_record_write(r,crouch_slerp(crouch_record_q(r),q[j],w));
    }
    // Position: squared to the bench over prayer_align_ms, plus the pelvis
    // offset in Duke's frame; height from the floor while the original crouches.
    if(crouching) {
        const double u=prayer_aligned ? std::clamp(t/prayer_align_ms,0.0,1.0) : 0.0,e=u*u*(3-2*u);
        const double yaw_units=prayer_aligned ? prayer_yaw_from+(prayer_yaw_to-prayer_yaw_from)*e : psx_mod_read_half(player+0x1c)&4095;
        const double a=yaw_units*tau/4096;
        const double base_x=prayer_from[0]+(prayer_to[0]-prayer_from[0])*e,base_z=prayer_from[2]+(prayer_to[2]-prayer_from[2])*e;
        // Duke's frame: right (cos a, -sin a), forward (sin a, cos a).
        const double ox=root[0]*std::cos(a)+root[2]*std::sin(a),oz=-root[0]*std::sin(a)+root[2]*std::cos(a);
        prayer_heading=int(std::lround(yaw_units))&4095;
        prayer_face();
        psx_mod_write_word(player+4,uint32_t(int32_t(std::lround(base_x+ox))));
        psx_mod_write_word(player+12,uint32_t(int32_t(std::lround(base_z+oz))));
        psx_mod_write_word(player+8,uint32_t(int32_t(psx_mod_read_word(player+0x1c8))-int32_t(std::lround(root[1]))));
    }
    ++prayer_writes;
}
static const char* prayer_debug_json() {
    static char buffer[256];
    std::snprintf(buffer,sizeof buffer,"{\"phase\":%d,\"weight\":%.3f,\"t\":%.0f,\"aligned\":%s,\"object\":\"0x%08x\",\"uses\":%llu,\"releases\":%llu,\"writes\":%llu,\"missing\":%llu}",
        int(prayer_phase),prayer_weight,prayer_phase==PrayerPhase::idle?0.0:input_clock_ms()-prayer_start_ms,prayer_aligned?"true":"false",prayer_object,
        (unsigned long long)prayer_uses,(unsigned long long)prayer_releases,(unsigned long long)prayer_writes,(unsigned long long)prayer_missing);
    return buffer;
}
