// D71: wall humping as in Duke 3D (Modernized). Included after
// sidearm_mantle.inc.
//
// Duke 3D (EDuke32 P_CheckSectors): one action per press of use; with nothing
// usable near and a wall closer than 512 by a hitscan along the facing, Duke
// says DUKE_SEARCH. Speed, weapon and hands never change for that press.
//
// Here E with a weapon out used to stow it on every press (the native Circle,
// one unarmed Cross, the redraw: about 1.3 s of the gun down and empty hands),
// plain wall or not. With the climb sidearm out the press also opened the
// D08Z8 mantle question and its holstered loan. (A stop seen in the research
// runs down the DUKE HILL shelf corridor was a crate in Duke's lane, the same
// without E.)
//
// Now each fresh E on settled ground asks here first, and the stow waits for
// the answer (one player update, as D08J9 and D08Z8 do):
// - The game's own finder (0x80077f28) sees no object in front, no placed
//   object (Duke's cell list and every room's list: ladders, wall panels,
//   pushables, crates, switches) is near, and no ladder top or ladder leap is
//   there. Fail safe: any doubt is "something there".
// - Then rays along Duke's heading (0x800774cc, the move probe's own head ray)
//   decide: a wall within reach even above the highest grounded climb
//   (0x4c0 over the feet, or just under a lower ceiling) is a plain wall: the
//   grunt plays. Nothing within reach at any height is open floor: silence.
//   A low hit with the top clear may be a ledge: the press goes on as before.
// - Plain wall or open floor: no stow, no Cross, the sidearm question is
//   canceled before its loan; Duke keeps running with the gun up.
// - Anything else (an object, a ledge, a door answer, a use started): E does
//   exactly what it did, hands and all.
// Unarmed, Cross still reaches the game as before (no stow to skip); the
// press only adds the grunt. Holding E never repeats it (Duke 3D's
// toggle_key_flag); a grunt still playing is not restarted. While E stays
// held after a plain or open answer the input thread asks again quietly every
// few frames: once something is in reach (a ledge Duke walks up to with E
// held, a ladder, an object), E starts over as a fresh press would, so held-E
// mantles keep working.
// The grunt is 0x200c at Duke (bank 2, the user's pick by ear among the
// bank's samples). Reach: Duke 3D's 512 scaled by eye height (608 there, 880
// here) is about 740. DNTTK_WALL_PRESS=0 turns this off (lab A/B only).
// D71A: the grunt plays at twice its table volume (8000 to 16000, under the
// SPU's 0x3fff), as D12C does for the kick thud: only this call's copy (+0x6a)
// is scaled, never the table entry the original plays elsewhere. Measured
// (documentation/643-d71a-wall-grunt-level.md): at the same voice volume its
// sample is 9.7 dB (A-weighted) under the pistol's, where EDuke32's DUKE_SEARCH
// (PAIN87.VOC) is 3.8 dB under PISTOL.VOC; +6 dB closes the gap.
// DNTTK_WALL_GRUNT_GAIN=1..4 (lab A/B only).
static std::atomic<int> wall_press_request_state{0};   // 0 idle, 1 asked, 2 plain wall, 3 something there, 4 open
static PSX_RL unsigned wall_press_asks,wall_press_plain,wall_press_open,wall_press_objects,wall_press_ledges,wall_press_grunts,wall_press_failed;
PSX_RL_COPY(wall_press_asks) PSX_RL_COPY(wall_press_plain) PSX_RL_COPY(wall_press_open)
PSX_RL_COPY(wall_press_objects) PSX_RL_COPY(wall_press_ledges) PSX_RL_COPY(wall_press_grunts)
PSX_RL_COPY(wall_press_failed)
static constexpr unsigned wall_press_grunt=0x200c;
static constexpr uint32_t wall_press_grunt_default_gain=2;
static uint32_t wall_press_grunt_gain() {
    static const uint32_t value=[]{
        const char* text=std::getenv("DNTTK_WALL_GRUNT_GAIN");char* end=nullptr;
        const long v=text?std::strtol(text,&end,10):wall_press_grunt_default_gain;
        return text && end && !*end && v>=1 && v<=4 ? (uint32_t)v : wall_press_grunt_default_gain;
    }();
    return value;
}
static PSX_RL unsigned wall_press_grunt_volume;   // the last grunt's volume after the gain (debug)
PSX_RL_COPY(wall_press_grunt_volume)
// The grunt at Duke, louder (D71A). False if the call was refused.
static bool wall_press_play_grunt(CPUState* cpu) {
    uint32_t handle=0;
    if(!duke_sound(cpu,wall_press_grunt,true,&handle)) return false;
    const uint32_t sound=0x80000000u|(handle&0xffffffu);
    if(!handle || sound<0x80010000u || sound>0x801fff80u || psx_mod_read_word(sound+0x5c)!=wall_press_grunt) return true;
    wall_press_grunt_volume=std::min<uint32_t>(0x3fff,psx_mod_read_half(sound+0x6a)*wall_press_grunt_gain());
    psx_mod_write_half(sound+0x6a,(uint16_t)wall_press_grunt_volume);
    return true;
}
static constexpr int32_t wall_press_reach=740,wall_press_top=0x4e0;   // above the 0x4c0 climb limit
static constexpr double wall_press_lane=256;   // half Duke's path width for objects in front
static PSX_RL uint64_t wall_press_last_grunt_ms;
PSX_RL_COPY(wall_press_last_grunt_ms)
static std::atomic<bool> wall_press_fresh{true};   // a new press (may grunt); false: a recheck while E is held
static unsigned wall_press_rechecks;
static bool wall_press_enabled() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_WALL_PRESS");return !(t && t[0]=='0');}();
    return on;
}
static bool wall_press_owner() {
    return wall_press_enabled() && input_modernized() && gameplay_context() &&
        psx_mod_read_byte(player+0x22c)==0 && psx_mod_read_byte(player+0x22d)==0 &&
        !(psx_mod_read_word(player)&0x20002) && psx_mod_read_byte(player+0x27d)==0 &&
        !(psx_mod_read_word(player+0x224)&0x241) && player_identity_ready();
}
// Input thread: a fresh E on the ground.
bool wall_press_ready() {
    return wall_press_request_state.load()==0 && wall_press_owner() && (movement_ready() || locomotion_input_ready());
}
void wall_press_request(bool fresh) {wall_press_fresh.store(fresh);wall_press_request_state.store(1);++(fresh?wall_press_asks:wall_press_rechecks);}
int wall_press_state() {return wall_press_request_state.load();}
void wall_press_end() {int s=wall_press_request_state.load();if(s>=2)wall_press_request_state.store(0);}
// Any placed object near Duke, from his cell list and every room's complete
// list (the cell list is culled for his body). Fail safe: an object counts as
// "something there" unless it is clearly out of reach. Every collision box is
// tried (push_bounds also reads the zero-depth ladder panels); an object with
// no readable box counts by its position alone. Behind Duke only an object he
// touches counts. Mounts (ladders, poles, wall panels: type flags 0x700) reach
// farther, as the ladder leap does.
static PSX_RL uint32_t wall_press_object_seen;
PSX_RL_COPY(wall_press_object_seen)
static bool wall_press_object_near(double px,double pz,double fx,double fz,int32_t feet) {
    auto near=[&](uint32_t object)->bool {
        if(object==player || object<0x80010000u || object>=0x80200000u || (object&3))return false;
        const uint32_t flags=object_type_flags(object);
        const double reach=wall_press_reach+((flags&0x700u)?600:0);
        bool any=false;
        for(unsigned i=0,n=object_box_count(object);i<n;++i) {
            PushBounds q;if(!push_bounds(object,q,i))continue;
            any=true;
            if(q.y0>feet+0x100 || q.y1<feet-wall_press_top-0x200)continue;   // above his reach or below the floor he stands on
            const double cx=std::clamp(px,double(q.x0),double(q.x1)),cz=std::clamp(pz,double(q.z0),double(q.z1));
            const double wx=cx-px,wz=cz-pz,d=std::hypot(wx,wz);
            if(d>reach)continue;
            if(d>wall_press_lane && wx*fx+wz*fz<-128)continue;   // well behind him
            return true;
        }
        if(any)return false;
        // No readable box: by its position, generously.
        const double wx=(int32_t)psx_mod_read_word(object+4)-px,wz=(int32_t)psx_mod_read_word(object+12)-pz;
        return std::hypot(wx,wz)<=reach+600;
    };
    auto list=[&](uint32_t node)->bool {
        for(unsigned n=0;node && n<1024;++n) {
            if(node<0x80010000u || node>0x801ffff0u || (node&3))return true;   // unreadable: fail safe
            const uint32_t object=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            if(near(object)) {wall_press_object_seen=object;return true;}
        }
        return node!=0;
    };
    if(list(psx_mod_read_word(player+0x220)))return true;
    const uint32_t rooms=psx_mod_read_word(0x800da454),count=psx_mod_read_word(0x800da47c);
    if(count>128 || (count && (rooms<0x80010000u || rooms>0x80200000u-count*88 || (rooms&3))))return true;
    for(unsigned room=0;room<count;++room)
        if(list(psx_mod_read_word(rooms+88*room+0x48)))return true;
    return false;
}
static void wall_press_answer(CPUState* cpu) {
    if(wall_press_request_state.load()!=1)return;
    auto answer=[](int s){wall_press_request_state.store(s);};
    if(!wall_press_owner() || door_request.load()==2) {answer(3);return;}
    if(ladder_top_available() || ladder_leap_geometry()) {answer(3);++wall_press_objects;return;}
    const HullState saved=hull_save();
    const bool found=door_call(cpu,0x80077f28);
    const uint32_t contact=psx_mod_read_word(player+0x174);
    hull_restore(saved);
    if(!found) {answer(3);++wall_press_failed;return;}
    if(contact>=0x80010000u && contact<0x80200000u) {answer(3);++wall_press_objects;return;}
    const double px=(int32_t)psx_mod_read_word(player+4),pz=(int32_t)psx_mod_read_word(player+12);
    const int32_t feet=(int32_t)psx_mod_read_word(player+0x1c8);
    const double heading=(psx_mod_read_half(player+0x1c)&4095)*tau/4096;
    const double fx=std::sin(heading),fz=std::cos(heading);
    if(wall_press_object_near(px,pz,fx,fz,feet)) {
        if(std::getenv("DNTTK_WALL_PRESS_TRACE"))std::fprintf(stderr,"[TTK wall] object %08x type %u flags %08x\n",wall_press_object_seen,
            (unsigned)psx_mod_read_half(wall_press_object_seen+0x2c),object_type_flags(wall_press_object_seen));
        answer(3);++wall_press_objects;return;
    }
    HullScratch scratch(cpu->gpr[29]);
    int32_t clearance=0;
    const bool clear_ok=original_call(cpu,0x8007765c,scratch.point(0,int32_t(px),feet-64,int32_t(pz)),&clearance);
    hull_restore(saved);
    int32_t top=wall_press_top;
    if(clear_ok && clearance>0x100 && clearance!=0xffff && clearance-0x20<top)top=clearance-0x20;
    const int32_t ex=int32_t(std::lround(px+fx*wall_press_reach)),ez=int32_t(std::lround(pz+fz*wall_press_reach));
    auto ray=[&](int32_t height,bool& hit)->bool {
        int32_t r=0;
        const uint32_t from=scratch.point(0,int32_t(px),feet-height,int32_t(pz)),to=scratch.point(1,ex,feet-height,ez);
        const bool ok=original_call(cpu,0x800774cc,from,&r,to);
        hull_restore(saved);
        hit=r!=0;return ok;
    };
    bool high=false,head=false,knee=false;
    if(!ray(top,high) || !ray(0x370<top?0x370:top-0x40,head) || !ray(0x100,knee)) {answer(3);++wall_press_failed;return;}
    if(high) {
        answer(2);++wall_press_plain;
        const uint64_t now=(uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        if(wall_press_fresh.load() && now-wall_press_last_grunt_ms>=400 && wall_press_play_grunt(cpu)) {wall_press_last_grunt_ms=now;++wall_press_grunts;}
    } else if(!head && !knee) {answer(4);++wall_press_open;}
    else {answer(3);++wall_press_ledges;}
}
// Once per player update, after the door answer (0x8005a210 entry).
static void wall_press_update(CPUState* cpu) {
    wall_press_answer(cpu);
    // Plain or open, not yet taken by the input thread: no sidearm loan.
    const int s=wall_press_request_state.load();
    if((s==2 || s==4) && psx_mod_read_byte(player+0x3b8)==2 && sidearm_request.load()==1) {sidearm_request.store(0);}
}
static const char* wall_press_debug_json() {
    static char buffer[200];
    std::snprintf(buffer,sizeof buffer,"{\"state\":%d,\"asks\":%u,\"plain\":%u,\"open\":%u,\"objects\":%u,\"ledges\":%u,\"grunts\":%u,\"failed\":%u,\"rechecks\":%u,\"grunt_volume\":%u}",
        wall_press_request_state.load(),wall_press_asks,wall_press_plain,wall_press_open,wall_press_objects,wall_press_ledges,wall_press_grunts,wall_press_failed,wall_press_rechecks,wall_press_grunt_volume);
    return buffer;
}
