// D35I: continuous wall-plane WASD, with the native per-axis attachment,
// clearance and transfer queries. Presentation choice does not own movement.
static bool wall_climb_state() {
    const unsigned a=psx_mod_read_half(player+0x60);
    return psx_mod_read_byte(player+0x22c)==3 && a>=198 && a<=205 &&
        (object_type_flags(psx_mod_read_word(player+0x17c))&0x700u)==0x100u;
}
// D36S: a catch at a wall's corner settles into the ladder family's hang
// (207, then 208/209/211 from it; note 227). On a wall those clips have no
// climb to hand off to and Duke hung in place. Once the catch's transfer (210)
// is done, hand the hang to the wall's own idle so the wall climb owns it.
static unsigned wall_corner_handoffs;
static bool wall_corner_hang() {
    const unsigned a=psx_mod_read_half(player+0x60);
    return psx_mod_read_byte(player+0x22c)==3 && (a==207 || a==208 || a==209 || a==211) &&
        (object_type_flags(psx_mod_read_word(player+0x17c))&0x700u)==0x100u;
}
static PSX_RL double wall_climb_w;   // the new climb's pose weight (wall_climb_pose.inc)
PSX_RL_COPY(wall_climb_w)
static constexpr double wall_rest_lateral=225,wall_rest_up=250;   // the wall rest 198's hands (about +-204/240, 251 up)
static PSX_RL int wall_last_direction;
PSX_RL_COPY(wall_last_direction)
// D35I2: the climb's phase, in units climbed along the up cycle (positive up),
// advanced by the distance Duke actually moves (wall_climb_pose.inc).
static PSX_RL double wall_climb_phase,wall_climb_side_phase;   // side: units moved right along the wall
PSX_RL_COPY(wall_climb_phase) PSX_RL_COPY(wall_climb_side_phase)
static PSX_RL int wall_climb_last_axis;   // 1 vertical, 2 sideways only (the shimmy)
PSX_RL_COPY(wall_climb_last_axis)
static uint64_t wall_climb_moved_frames;
static PSX_RL uint64_t wall_epoch;
PSX_RL_COPY(wall_epoch)
static unsigned wall_moves,wall_blocks;
// Native queries use world-space hand matrices evaluated before this handler.
// Translate their query-only copies after a successful axis, so a diagonal's
// second query starts at the new position. Never leave changed render matrices.
struct WallQueryPose {
    uint32_t matrices=0;unsigned count=0;uint32_t saved[64][3]{};
    WallQueryPose() {
        const uint32_t model=psx_mod_read_word(player+0x40);
        matrices=psx_mod_read_word(player+0x3c);
        if(model<0x80010000 || model>0x801fff00 || matrices<0x80010000 || matrices>0x801ff800)return;
        count=psx_mod_read_byte(model);
        if(count>64){count=0;return;}
        for(unsigned j=0;j<count;++j)for(unsigned k=0;k<3;++k)
            saved[j][k]=psx_mod_read_word(matrices+32*j+0x14+4*k);
    }
    // D35I2: the new climb's pose can have a hand reaching off the frame when
    // Duke stops mid-stroke, and the native query then refuses a sideways
    // step. For the queries the hands (records 4 and 7) take the wall rest's
    // hold instead, as the game's own idle has them: lateral_mag out along
    // the wall, rest_up above the pelvis, depth unchanged. Restored with the rest.
    void rest_hands(double yaw) {
        if(count<8)return;
        const double lx=std::cos(yaw),lz=-std::sin(yaw);
        const int32_t px=int32_t(saved[0][0]),py=int32_t(saved[0][1]),pz=int32_t(saved[0][2]);
        for(unsigned r:{4u,7u}) {
            const double side=r==4?-1.0:1.0;
            const double hx=int32_t(saved[r][0])-px,hz=int32_t(saved[r][2])-pz;
            const double along=hx*lx+hz*lz,want=side*wall_rest_lateral;
            const uint32_t a=matrices+32*r+0x14;
            psx_mod_write_word(a,uint32_t(int32_t(saved[r][0])+int32_t(std::lround((want-along)*lx))));
            psx_mod_write_word(a+4,uint32_t(py-int32_t(wall_rest_up)));
            psx_mod_write_word(a+8,uint32_t(int32_t(saved[r][2])+int32_t(std::lround((want-along)*lz))));
        }
    }
    void shift(int dx,int dy,int dz) {
        const int delta[]={dx,dy,dz};
        for(unsigned j=0;j<count;++j)for(unsigned k=0;k<3;++k) {
            const uint32_t a=matrices+32*j+0x14+4*k;
            psx_mod_write_word(a,psx_mod_read_word(a)+delta[k]);
        }
    }
    ~WallQueryPose() {
        for(unsigned j=0;j<count;++j)for(unsigned k=0;k<3;++k)
            psx_mod_write_word(matrices+32*j+0x14+4*k,saved[j][k]);
    }
};
static void wall_climb_dispatch(CPUState* cpu,uint32_t ra) {
    const char* compare=std::getenv("DNTTK_WALL_MOTION");
    if(compare && !std::strcmp(compare,"original"))return;
    if(cpu->gpr[4]!=player || ra!=0x8004b60c || psx_mod_replay_active() ||
       !input_modern_controls() || !traversal_input_ready())return;
    if(wall_corner_hang()) {
        psx_mod_write_half(player+0x60,198);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
        wall_last_direction=99;++wall_corner_handoffs;
        if(std::getenv("DNTTK_WALL_TRACE"))std::fprintf(stderr,"ttk-wall corner hang handed to the wall idle (%u)\n",wall_corner_handoffs);
    }
    if(!wall_climb_state())return;
    const auto& f=input_snapshot(Context::Gameplay);
    // A Space still down from the jump that caught the wall never reaches the game (pc_input.cpp).
    if((f.held[jump] && !(input_last_pad()&32768)) || f.held[crouch] || (psx_mod_read_word(player+0x224)&0x20200241u))return;
    const unsigned upper=psx_mod_read_half(player+0x74);
    if(upper>=278 || (psx_mod_read_word(0x800c2824+4*upper)&8))return;
    WallQueryPose pose;if(!pose.count)return;
    // D08J6A: held fire with a sidearm to draw stops the climb like zero input.
    const bool firing=f.held[fire] && !f.held[holster] && !f.held[interact] && climb_fire_hold_ready();
    const int horizontal=firing?0:(f.move_x>0)-(f.move_x<0),vertical=firing?0:(f.move_y>0)-(f.move_y<0);
    // D09E: the clip goes by the held directions, the step by the exact angle.
    const int direction=firing?0:int(f.held[move_right])-int(f.held[move_left])+3*(int(f.held[move_forward])-int(f.held[move_back]));
    const double reach=std::hypot(f.move_x,f.move_y);
    const double share_x=horizontal?std::fabs(f.move_x)/reach:0,share_y=vertical?std::fabs(f.move_y)/reach:0;
    if(wall_epoch!=f.epoch || direction!=wall_last_direction) {
        // Native idle dispatch chooses the proper animation, without waiting
        // for the old directional stroke to finish. Zero input stops at once.
        psx_mod_write_half(player+0x60,198);
        psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
        wall_last_direction=direction;wall_epoch=f.epoch;
    }
    // D36S: as fast as a ladder. Ladder steps 188/189 climb 219-299 units in
    // 0.37 s, about 700 a second (note 562); the wall's native step gave about
    // 350. The wall strokes keep their own tempo (no sped-up clip).
    // Developer: DNTTK_WALL_PACE overrides the multiplier (1 = the D35I pace).
    static const double wall_ladder_pace=[]{const char* t=std::getenv("DNTTK_WALL_PACE");const double v=t?std::atof(t):0;return v>0?v:2.0;}();
    const double base=std::min(32u,psx_mod_read_word(0x800d21fc));
    // Up, down and sideways at ladder pace with the new climb and shimmy (D35I2).
    // Developer: DNTTK_WALL_SIDE_PACE overrides the sideways multiplier.
    static const double wall_side_pace=[]{const char* t=std::getenv("DNTTK_WALL_SIDE_PACE");const double v=t?std::atof(t):0;return v>0?v:2.0;}();
    const double step=wall_ladder_pace*base*share_y,side_step=wall_side_pace*base*share_x;
    const double yaw=(psx_mod_read_half(player+0x1c)&4095)*tau/4096;
    if(wall_climb_w>0)pose.rest_hands(yaw);
    const int dx=int(std::lround(std::cos(yaw)*horizontal*side_step));
    const int dz=int(std::lround(-std::sin(yaw)*horizontal*side_step));
    const int dy=int(std::lround(-vertical*step));
    auto axis=[&](unsigned dir,int x,int y,int z) {
        const auto state=hull_save();const uint32_t floor=psx_mod_read_word(player+0x1c8);
        psx_mod_write_half(player+0xfc,x);psx_mod_write_half(player+0xfe,y);psx_mod_write_half(player+0x100,z);
        int32_t result=-1;
        const bool called=original_call(cpu,0x8007d65c,dir,&result,0);
        if(!called || result!=0 || (object_type_flags(psx_mod_read_word(player+0x17c))&0x700u)!=0x100u) {
            hull_restore(state);psx_mod_write_word(player+0x1c8,floor);++wall_blocks;return false;
        }
        psx_mod_write_word(player+4,psx_mod_read_word(player+4)+x);
        psx_mod_write_word(player+8,psx_mod_read_word(player+8)+y);
        wall_climb_phase-=y;   // up is -y
        psx_mod_write_word(player+12,psx_mod_read_word(player+12)+z);
        pose.shift(x,y,z);++wall_moves;return true;
    };
    // A refused ladder-pace step retries at the native size, so the climb
    // still reaches as far as the original near a top or a side boundary.
    const auto half=[](int v){return v/2;};
    bool moved_v=false,moved_h=false;
    if(dy)moved_v=axis(vertical>0?0:1,0,dy,0) || (half(dy) && axis(vertical>0?0:1,0,half(dy),0));
    if(dx || dz) {
        if(axis(horizontal>0?3:2,dx,0,dz)) {moved_h=true;wall_climb_side_phase+=horizontal*std::hypot(double(dx),double(dz));}
        else if((half(dx) || half(dz)) && axis(horizontal>0?3:2,half(dx),0,half(dz))) {moved_h=true;wall_climb_side_phase+=horizontal*std::hypot(double(half(dx)),double(half(dz)));}
    }
    if(moved_v && (!moved_h || share_y>=share_x-1e-3))wall_climb_last_axis=1;
    else if(moved_h)wall_climb_last_axis=2;
    // The original dispatcher still owns strokes, sounds, top/bottom exits
    // and release. Its animation-root motion must not add a second step.
    for(unsigned a:{0xfcu,0xfeu,0x100u})psx_mod_write_half(player+a,0);
    if(std::getenv("DNTTK_WALL_TRACE"))std::fprintf(stderr,"ttk-wall dir=%d ticks=%u moves=%u blocks=%u anim=%u\n",direction,psx_mod_read_word(0x800d21fc),wall_moves,wall_blocks,psx_mod_read_half(player+0x60));
}
