// D08X hold-E airborne ledge grab (Modernized). Original rules
// (documentation/73-d08x-ledge-grab.md):
//  * The running/standing-directional airborne handler 0x80055904 first calls
//    the reach 0x800557f8. An animation event (+0xb8 & 0x2000) arms the reach
//    once per jump (+0x224 |= 0x800000); while armed, a held Cross with the
//    weapon stowed (upper-table bit 8 clear) switches to reach 109, and every
//    reach update runs the surface acquisition 0x80055208 BEFORE the flight's
//    own collision. It catches a ladder (mode 3), a climbable object (mode 7)
//    or a ledge with headroom (mode 6, grab 147/148 -> hang 149 -> pull-up 140).
//  * The event comes late in the jump. A standing or short running jump at a
//    wall with a ledge in reach hits it first (impact 107) and bounces off, in
//    Vanilla as well; Up + Cross only grab when the wall is far enough away.
// Modernized contract: while E asks for a reach (held, pending or already
// reaching) through an owned jump (98/103/104 in mode 9), arm the original
// reach at once instead of waiting for the event. The original then enters 109
// on the held Cross and its own acquisition decides whether there is anything
// to catch; with nothing in reach Duke flies, lands or bounces exactly as
// before. Jumps without E, Vanilla and precision aim are unchanged.
static constexpr uint32_t reach_armed=0x800000u;
static PSX_RL unsigned ledge_reach_arms;
PSX_RL_COPY(ledge_reach_arms)
// Called from the owned-jump ballistic hook (0x8003ebf4 from 0x80055934), whose
// guards already require Duke, mode 9, an original jump animation and identity.
static void ledge_reach_arm(const InputFrame& f) {
    const unsigned animation=psx_mod_read_half(player+0x60);
    if(animation!=98 && animation!=103 && animation!=104)return;
    // The hook's guards already prove Duke, mode 9, identity and the normal
    // camera; the first-person eye jump owns no flight lease, so none is required.
    if(!f.active || f.held[original_aim] || !input_airborne_reach_held())return;
    const uint32_t flags=psx_mod_read_word(player+0x224);
    if(flags&(reach_armed|0x241u))return;
    psx_mod_write_word(player+0x224,flags|reach_armed);
    ++ledge_reach_arms;
}
// D08X follow-up (boxes room): a running jump with E held into a climbable
// object (a crate, flags 0xc0) hits it before the reach's acquisition can see
// it: the contact (+0x174) is only set by the flight collision, after the
// acquisition ran, and the next update is already the bounce 107. The ground
// obstacle action (0x80051cf0) mantles the same object with 134..139, chosen
// by the ledge height +0x1c4 above the floor +0x1c8; those mantles end by
// raising the floor by +0x1c4 (0x8004c728). So on the first updates of an E
// bounce off a climbable object whose top is within that range above Duke's
// feet, start the matching original mantle from where he is in the air.
static constexpr uint32_t object_mantle=0xc0u;
static PSX_RL int32_t stand_offset=507;   // floor (+0x1c8) minus root Y while standing
PSX_RL_COPY(stand_offset)
static PSX_RL unsigned air_mantles, bounce_updates, armed_air_mantles, armed_stow_cuts;
PSX_RL_COPY(air_mantles) PSX_RL_COPY(bounce_updates) PSX_RL_COPY(armed_air_mantles) PSX_RL_COPY(armed_stow_cuts)
// An armed sidearm climb (a walked or jump mantle, a jump grab) in progress,
// until it reaches the ledge hang (then trav_hang: the one-handed pull-up)
// or the ground. D08J8's trav_drawn does not last through every one: a jump
// mantle starts in mode 0, where trav_weapon_ready refuses 139.
static PSX_RL bool sidearm_climb_live;
PSX_RL_COPY(sidearm_climb_live)
// D08Z8: the climb sidearm (climb_fire.inc) drawn, which may mantle armed.
static bool sidearm_drawn() {
    return psx_mod_read_byte(player+0x3b8)==2 && base_weapon(psx_mod_read_byte(player+0x3b9))==climb_sidearm;
}
// D08Z8 revision 5: another weapon drawn and firing, which a jump climb swaps
// for the sidearm (as D08J8 does on climbs). D08AK9: an automatic grab too: from
// one truck to the next he is on the ground again before a big gun is away, and
// the climb draws the sidearm anyway.
static bool sidearm_swap_ready() {
    const auto& f=input_snapshot(Context::Gameplay);
    return input_modernized() && f.active && (f.held[fire] || air_grab_wanted()) && psx_mod_read_byte(player+0x3b8)==2 &&
        base_weapon(psx_mod_read_byte(player+0x3b9))!=climb_sidearm && usable_weapon(climb_sidearm);
}
// The swap itself, the D08J8 way: the weapon kept for SIDEARM RETURN, its
// loop stopped at the next update (weapon_loop_stop), the sidearm drawn in
// the hand (upper 6, the 2x draw), this climb marked as the sidearm's.
static void sidearm_swap_in() {
    const unsigned selected=psx_mod_read_byte(player+0x3ba);
    if(climb_swap_from==climb_no_swap)climb_swap_from=selected;
    weapon_loop_stop_from=psx_mod_read_byte(player+0x3b9);
    psx_mod_write_byte(player+0x3ba,climb_sidearm);psx_mod_write_byte(player+0x3b9,climb_sidearm);
    psx_mod_write_byte(player+0x3b8,2);
    psx_mod_write_half(player+0x74,6);psx_mod_write_half(player+0x7c,0);psx_mod_write_half(player+0x7e,0);
    weapon_feel_draw_press();++selections;
    sidearm_climb_live=true;
}
// D08AK9: an automatic grab without fire: the climb starts at once and the weapon
// goes down inside it, its own holster (the draw track backwards, 0x7e = 1), before
// the sidearm comes up. A stow already begun in the air goes on from where it is.
static constexpr unsigned sidearm_lower_updates=14;
static PSX_RL unsigned sidearm_lowering;   // updates left, 0 = none
PSX_RL_COPY(sidearm_lowering)
static PSX_RL unsigned sidearm_lowers;
PSX_RL_COPY(sidearm_lowers)
static PSX_RL uint64_t sidearm_lower_loads;
PSX_RL_COPY(sidearm_lower_loads)
static bool sidearm_lower_live() {return sidearm_lowering!=0;}
static bool sidearm_lower_begin(const uint32_t* block) {
    const unsigned w=base_weapon(psx_mod_read_byte(player+0x3b9)),upper=block[0]&0xffff;
    if(w<5 || w>11 || input_snapshot(Context::Gameplay).held[fire])return false;
    const bool stow=upper==21 || upper==22 || upper==30 || upper==31 || upper==36;
    if(stow && (block[2]>>16)==1) {
        for(unsigned i=0;i<0x14/4;++i)psx_mod_write_word(player+0x74+4*i,block[i]);
    } else {
        const unsigned track=stow?upper:upper==20?21:upper==29?30:upper==35?36:weapon_draw_track[w];
        if(!track)return false;
        psx_mod_write_half(player+0x74,uint16_t(track));psx_mod_write_half(player+0x7c,0);psx_mod_write_half(player+0x7e,1);
    }
    sidearm_lowering=sidearm_lower_updates;sidearm_lower_loads=psx_mod_savestate_loads();
    sidearm_climb_live=true;++sidearm_lowers;
    return true;
}
// Once per player update: down, or fire pressed: the sidearm.
static void sidearm_lower_update() {
    if(!sidearm_lowering)return;
    const unsigned a=psx_mod_read_half(player+0x60),equipment=psx_mod_read_byte(player+0x3b8);
    if(sidearm_lower_loads!=psx_mod_savestate_loads() || !player_identity_ready() || a<134 || a>140 ||
       !usable_weapon(climb_sidearm) || sidearm_drawn()) {sidearm_lowering=0;return;}
    if(--sidearm_lowering && equipment==2 && !input_snapshot(Context::Gameplay).held[fire])return;
    sidearm_lowering=0;sidearm_swap_in();trav_drawn=true;
}
// 0x80073ae8 for box index 0, for every object kind: the object's box list
// (+0x44), a multi-box model (type flag 0x2000: model +0x68 -> +8) or the
// model's single box (+0x40, +4). Eight halfwords: x, y, z, pad min and max.
static bool object_box(uint32_t object,int16_t* box) {
    auto valid=[](uint32_t a){return (a>=0x80010000u && a<0x80200000u) || enemy_pool_has(a);};   // D17BF6: skeletons in the pool
    uint32_t base=0;
    const uint32_t list=psx_mod_read_word(object+0x44);
    if(list) {
        if(!valid(list) || (list&3))return false;
        base=psx_mod_read_word(list+8);
    } else {
        const uint32_t model=psx_mod_read_word(object+0x40);
        if(!valid(model) || (model&3))return false;
        if(object_type_flags(object)&0x2000u) {
            const uint32_t entry=psx_mod_read_word(model+0x68);
            if(!valid(entry) || (entry&3))return false;
            base=psx_mod_read_word(entry+8);
        } else base=model+4;
    }
    if(!valid(base) || (base&1))return false;
    for(int i=0;i<8;++i)box[i]=(int16_t)psx_mod_read_half(base+2*i);
    return box[4]>box[0] && box[6]>box[2] && box[5]>box[1];
}
static bool object_top(uint32_t object,int32_t& top) {
    int16_t b[8];
    if(!object_box(object,b))return false;
    top=(int32_t)psx_mod_read_word(object+8)+std::min(b[1],b[5]);
    return true;
}
// Another object sitting on top of this one (a crate stack): no room to stand.
static bool object_covered(uint32_t object,int32_t top) {
    const double ox=(int32_t)psx_mod_read_word(object+4),oz=(int32_t)psx_mod_read_word(object+12);
    uint32_t node=psx_mod_read_word(player+0x220);
    for(int guard=0;node && guard<64;++guard) {
        if(node<0x80010000u || node>=0x80200000u || (node&3))break;
        const uint32_t next=psx_mod_read_word(node+4),other=psx_mod_read_word(node+8);
        node=next;
        int16_t b[8];
        if(other==object || !object_box(other,b))continue;
        const int32_t bottom=(int32_t)psx_mod_read_word(other+8)+std::max(b[1],b[5]);
        const double half=std::max(b[4]-b[0],b[6]-b[2])/2.0;
        if(std::abs(bottom-top)<=96 &&
           std::hypot((int32_t)psx_mod_read_word(other+4)-ox,(int32_t)psx_mod_read_word(other+12)-oz)<half)return true;
    }
    return false;
}
static unsigned mantle_animation(int32_t rel) {
    // Jump mantles only (the ground action keeps the original table).
    // 0x80051e7c: +0x1c4 (negative = above the feet) picks the mantle height;
    // taller climbable objects take the full climb 139.
    if(rel<-0x33f)return 139;   // mid-air, 138's band only completes as the full climb
    if(rel>=-0x1bf)return 134;
    if(rel>=-0x23f)return 135;
    if(rel>=-0x2bf)return 136;
    if(rel>=-0x33f)return 137;
    return 138;
}
// Start an original height mantle (134..139) from flight as the ground
// obstacle action (0x80051cf0) does: floor +0x1c8 at the feet, ledge height
// +0x1c4, motion stopped, ground mode, the lower animation restarted.
// D08Z2: that action refuses while the upper body plays a weapon-owned pose
// (upper table 0x800c2824 bit 8, e.g. 20 = weapon ready), so the original
// never mantles armed and only ever sets the lower animation. The D08Y low-lip
// step-up can start armed (and since D08Z1 from every wall slide): the upper
// track kept the static weapon pose while only the legs climbed. The upper
// track is restarted on the same mantle, as a holstered mantle plays it. The
// weapon pose is the upper animation itself (after a plain mantle the upper
// would follow the legs with the weapon lowered and unable to fire), so the
// upper block (+0x74, 0x14 bytes) is kept and put back when the mantle ends.
static PSX_RL unsigned mantle_upper_handoffs,mantle_upper_restores;
PSX_RL_COPY(mantle_upper_handoffs) PSX_RL_COPY(mantle_upper_restores)
static PSX_RL uint32_t mantle_upper_block[0x14/4];
PSX_RL_COPY(mantle_upper_block)
static PSX_RL bool mantle_upper_pending;
PSX_RL_COPY(mantle_upper_pending)
static PSX_RL uint8_t mantle_upper_equip;
PSX_RL_COPY(mantle_upper_equip)
static PSX_RL uint64_t mantle_upper_loads;
PSX_RL_COPY(mantle_upper_loads)
// The upper track takes the mantle (D08Z2), its weapon block kept for the end
// (jump mantles here, the D08Z8 sidearm mantle).
static void mantle_upper_handoff(unsigned climb) {
    const unsigned upper=psx_mod_read_half(player+0x74);
    if(upper==climb || (upper<280 && !(psx_mod_read_word(0x800c2824+4*upper)&8)))return;
    for(unsigned i=0;i<std::size(mantle_upper_block);++i)mantle_upper_block[i]=psx_mod_read_word(player+0x74+4*i);
    mantle_upper_pending=upper<280;mantle_upper_equip=psx_mod_read_byte(player+0x3b8);
    mantle_upper_loads=psx_mod_savestate_loads();
    psx_mod_write_half(player+0x74,climb);
    psx_mod_write_half(player+0x7c,0);psx_mod_write_half(player+0x7e,0);
    ++mantle_upper_handoffs;
}
static void jump_mantle_start(unsigned climb,int32_t feet,int32_t rel) {
    psx_mod_write_word(player+0x1c8,feet);psx_mod_write_word(player+0x1c4,rel);
    for(uint32_t v:{0x1f4u,0x1f8u,0x1fcu})psx_mod_write_word(player+v,0);
    psx_mod_write_byte(player+0x22c,0);psx_mod_write_byte(player+0x22d,0);
    psx_mod_write_half(player+0x60,climb);
    psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    mantle_upper_handoff(climb);
}
// Once per player update: the mantle (134..140, 139 chains into 140) is over.
// Back to the kept weapon pose, unless the weapon changed or a pose of its own
// already took the upper track.
static void mantle_upper_restore() {
    if(!mantle_upper_pending)return;
    const unsigned animation=psx_mod_read_half(player+0x60);
    if(animation>=134 && animation<=140)return;
    mantle_upper_pending=false;
    if(psx_mod_savestate_loads()!=mantle_upper_loads || !player_identity_ready() ||
       psx_mod_read_byte(player+0x3b8)!=mantle_upper_equip)return;
    const unsigned upper=psx_mod_read_half(player+0x74);
    if(upper>=280 || (psx_mod_read_word(0x800c2824+4*upper)&8))return;
    for(unsigned i=0;i<std::size(mantle_upper_block);++i)psx_mod_write_word(player+0x74+4*i,mantle_upper_block[i]);
    ++mantle_upper_restores;
}
// A climb from the air begun with a weapon out: the sidearm climbs along (D08Z8,
// the comment above), any other weapon gives way to it.
static void jump_mantle_armed() {
    const bool swap=!sidearm_drawn();
    if(swap) {
        // Revision 5: the other weapon gives way to the sidearm; its pose is
        // not the one to bring back after the climb.
        const bool kept=mantle_upper_pending;
        mantle_upper_pending=false;++armed_air_mantles;
        if(!kept || !sidearm_lower_begin(mantle_upper_block))sidearm_swap_in();
    } else {
        trav_drawn=true;sidearm_climb_live=true;++armed_air_mantles;
        // A mid-air E stow (upper 6) the mantle interrupted: the gun comes back
        // ready (5) at the top, not the rest of the stow.
        if(mantle_upper_pending && (mantle_upper_block[0]&0xffff)==6) {
            mantle_upper_block[0]=(mantle_upper_block[0]&0xffff0000u)|5u;mantle_upper_block[2]=0;++armed_stow_cuts;
        }
    }
}
static void ledge_reach_mantle(CPUState* cpu) {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    const int32_t y=(int32_t)psx_mod_read_word(player+8);
    // Learn the standing hip height from ordinary settled ground.
    if(mode==0 && psx_mod_read_byte(player+0x22d)==0 && land_gait_anim(animation)) {
        const int32_t offset=(int32_t)psx_mod_read_word(player+0x1c8)-y;
        if(offset>=400 && offset<=640)stand_offset=offset;
    }
    if(animation==107 && mode==9) ++bounce_updates; else bounce_updates=0;
    // Any original jump or fall in flight, the reach, or the start of a bounce
    // (D08Z1: or of a wall slide, which replaces the bounce).
    const bool slid=jump_wall_recent(1,4);
    const bool airborne=mode==9 && (animation==97 || animation==98 || animation==103 || animation==104 ||
        animation==108 || animation==109 || (animation==107 && bounce_updates<=4));
    if(!airborne)return;
    const auto& f=input_snapshot(Context::Gameplay);
    if(!f.active || f.held[original_aim] || !input_airborne_reach_held() || !player_identity_ready() ||
       !(psx_mod_read_byte(player+0x3b8)==0 || sidearm_drawn() || sidearm_swap_ready()) || (psx_mod_read_word(player)&0x20002) ||
       (psx_mod_read_word(player+0x224)&0x241u))return;
    const double px=(int32_t)psx_mod_read_word(player+4),pz=(int32_t)psx_mod_read_word(player+12);
    // Direction of travel (the flight velocity), else the body heading.
    double mx=(int32_t)psx_mod_read_word(player+0x1f4),mz=(int32_t)psx_mod_read_word(player+0x1fc);
    // A bounce (107) has already reversed the velocity: use the heading there.
    // A wall slide (D08Z1) has turned it along the wall: use the way he was going.
    if(slid && animation!=107) {mx=jump_wall_vx;mz=jump_wall_vz;}
    if(animation==107 || std::hypot(mx,mz)<200) {
        const double heading=(psx_mod_read_half(player+0x1c)&4095)*tau/4096;
        mx=std::sin(heading);mz=std::cos(heading);
    }
    const double ml=std::hypot(mx,mz);mx/=ml;mz/=ml;
    const int32_t feet=y+stand_offset;
    // A climbable object (0xc0) whose rotated box Duke is within reach of,
    // heading toward it (up to ~75 degrees off), its top in mantle range.
    double face_x=0,face_z=0;
    auto candidate=[&](uint32_t object,int32_t& rel) {
        if(!(object_type_flags(object)&object_mantle))return false;
        int16_t b[8];
        if(!object_box(object,b))return false;
        rel=(int32_t)psx_mod_read_word(object+8)+std::min(b[1],b[5])-feet;
        // Below 0x100 he lands anyway; 0x100..0x3ff are the height mantles; a
        // little more (a crate next to the one he stands on, hit just after
        // takeoff) is the original full climb 139 after the ground line-up.
        if(rel>-0x100 || rel<-0x4c0)return false;
        if(object_covered(object,rel+feet))return false;
        const double a=(psx_mod_read_half(object+0x1c)&4095)*tau/4096,c=std::cos(a),s=std::sin(a);
        const double wx=px-(int32_t)psx_mod_read_word(object+4),wz=pz-(int32_t)psx_mod_read_word(object+12);
        const double lx=c*wx-s*wz,lz=s*wx+c*wz;   // inverse of RotMatrixY
        const double nx=std::clamp(lx,double(b[0]),double(b[4])),nz=std::clamp(lz,double(b[2]),double(b[6]));
        const double ex=lx-nx,ez=lz-nz,d=std::hypot(ex,ez);
        if(std::getenv("DNTTK_MANTLE_DEBUG"))std::fprintf(stderr,"mantle-cand %08x anim=%u rel=%d local=%.0f,%.0f box=%d..%d,%d..%d d=%.0f\n",object,animation,rel,lx,lz,b[0],b[4],b[2],b[6],d);
        // Duke's own collision radius keeps his center ~370 off a face he touches.
        if(d<1 || d>450)return false;   // inside its footprint (on top) or out of reach
        // Nearest face point back in world space; Duke must be moving toward it.
        const double tx=-(c*ex+s*ez)/d,tz=-(-s*ex+c*ez)/d;
        if(tx*mx+tz*mz<0.25)return false;
        face_x=tx;face_z=tz;
        return true;
    };
    int32_t rel=0;
    uint32_t object=psx_mod_read_word(player+0x174);
    if(std::getenv("DNTTK_MANTLE_DEBUG"))std::fprintf(stderr,"mantle-air anim=%u feet=%d 174=%08x 220=%08x\n",animation,feet,object,psx_mod_read_word(player+0x220));
    if(!candidate(object,rel)) {
        object=0;
        uint32_t node=psx_mod_read_word(player+0x220);
        for(int guard=0;node && guard<64;++guard) {
            if(node<0x80010000u || node>=0x80200000u || (node&3))break;
            const uint32_t next=psx_mod_read_word(node+4),o=psx_mod_read_word(node+8);
            if(candidate(o,rel)) {object=o;break;}
            node=next;
        }
        if(!object)return;
    }
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
        std::fprintf(stderr,"ttk-air-mantle object=%08x anim=%u feet=%d rel=%d mantle=%u\n",object,animation,feet,rel,mantle_animation(rel));
    const unsigned climb=mantle_animation(rel);
    // The ground obstacle action lines Duke up against the touched box before
    // every mantle (0x80051dc8 / 0x80051fb4: 0x8007ec4c with 0x113): it places
    // him at the face, squares him to it and checks the angle. Do the same with
    // the box found here (index 0); if the original refuses, no mantle.
    const uint32_t keep174=psx_mod_read_word(player+0x174);
    const uint16_t keep178=psx_mod_read_half(player+0x178);
    const uint16_t keep1c=psx_mod_read_half(player+0x1c),keep24=psx_mod_read_half(player+0x24);
    const uint32_t keepx=psx_mod_read_word(player+4),keepz=psx_mod_read_word(player+12);
    // Face the box first, as the run that touches it would.
    const int heading=int(std::lround(std::atan2(face_x,face_z)*4096/tau))&4095;
    psx_mod_write_half(player+0x1c,uint16_t(heading));psx_mod_write_half(player+0x24,uint16_t(heading));
    psx_mod_write_word(player+0x174,object);psx_mod_write_half(player+0x178,0);
    int32_t lined=0;
    if(!original_call(cpu,0x8007ec4c,0x113,&lined) || !(lined&0xffff)) {
        psx_mod_write_word(player+0x174,keep174);psx_mod_write_half(player+0x178,keep178);
        psx_mod_write_half(player+0x1c,keep1c);psx_mod_write_half(player+0x24,keep24);
        psx_mod_write_word(player+4,keepx);psx_mod_write_word(player+12,keepz);
        return;
    }
    psx_mod_write_half(player+0x1c,psx_mod_read_half(player+0x24));
    // D08Z8: the climb sidearm stays out (D08Z2 hand-off, D08J8 fire through
    // the climb, the one-handed pull-up after a 139 that ends in a hang).
    const bool armed=psx_mod_read_byte(player+0x3b8)==2;
    jump_mantle_start(climb,feet,rel);
    if(armed)jump_mantle_armed();
    bounce_updates=5;++air_mantles;
}

// D08T8: mode-6 hangs release through original Down, not Square. Restrict
// this to the settled ledge pose; ladders, ceilings and committed climbs own
// their own buttons. The original handler retains its action/clearance checks.
bool ledge_hang_ready() {
    return traversal_input_ready() && psx_mod_read_byte(player+0x22c)==6 &&
        psx_mod_read_byte(player+0x22d)==6 && psx_mod_read_half(player+0x60)==149;
}
// A climb from an object onto a higher world ledge can keep +0x17c attached
// to the old object. 0x8007d240 then probes at the object's top instead of the
// new hang's +0x1c8. Retry only that mismatched support with the original world
// pull-up test. It must find a landing within 63 of the hang and full standing
// headroom; no position, collision result or floor permission is invented.
static void ledge_pullup_retry(CPUState* cpu) {
    const auto& f=input_snapshot(Context::Gameplay);
    // D08J7C: also the update an armed hang hands the hang pose to the pull-up.
    if(!(ledge_hang_ready() || hang_pullup_handoff()) || !f.held[move_forward] || f.held[move_back] ||
       f.held[jump] || f.held[original_aim] || !((~input_last_pad())&16) || guest_busy ||
       (psx_mod_read_word(player+0x224)&0x200241u))return;
    const unsigned upper=psx_mod_read_half(player+0x74);
    if(upper>=256 || (psx_mod_read_word(0x800c2824+4*upper)&8))return;
    const uint32_t object=psx_mod_read_word(player+0x17c);
    const uint32_t flags=object_type_flags(object);
    if((flags&object_mantle)!=object_mantle || (flags&0x700) ||
       psx_mod_read_half(player+0x180)!=0)return;
    int32_t top=0;
    const uint32_t ledge=psx_mod_read_word(player+0x1c8);
    if(!object_top(object,top) || int64_t(int32_t(ledge))>=int64_t(top)-64)return;
    const HullState before=hull_save();
    psx_mod_write_word(player+0x174,0);psx_mod_write_half(player+0x178,0);
    psx_mod_write_word(player+0x17c,0);psx_mod_write_half(player+0x180,0);
    int32_t passed=0;
    if(!original_call(cpu,0x8007d240,0,&passed) || !passed) {
        hull_restore(before);psx_mod_write_word(player+0x1c8,ledge);return;
    }
    // Match 0x80047348..50 / 0x800476c4..c8. The normal animation dispatcher
    // enters mode 8 and performs the pull-up, including weapon restoration.
    psx_mod_write_half(player+0x60,140);
    psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
        std::fprintf(stderr,"ttk-ledge pull-up: old support=%08x top=%d ledge=%d\n",object,top,int32_t(ledge));
}

// D08X: the original object hang (mode 7, 149..151 after the reach catches a
// climbable object). On a crate-type climbable (0xc0: a crate, the dumpster)
// it is a dead end: hung from the side of a crate stack, Up finds no pull-up
// and Left/Right only turn him in circles, so in Modernized he lets go at once
// (original Square); the bounce and fall play as without the reach.
// D08J4: every other mode-7 hang is a climbable ceiling with its own controls
// (ceiling_hang.inc); the earlier stall and S releases dropped Duke there in
// mid-travel, so they are gone.
static PSX_RL unsigned hang_releases;
PSX_RL_COPY(hang_releases)
static PSX_RL bool hang_release;
PSX_RL_COPY(hang_release)
static void object_hang_update() {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const bool was=hang_release;
    hang_release=psx_mod_read_byte(player+0x22c)==7 && animation>=149 && animation<=151 && traversal_input_ready() &&
        (object_type_flags(psx_mod_read_word(player+0x17c))&object_mantle)==object_mantle;
    if(hang_release && !was)++hang_releases;
}
bool object_hang_release_ready() {return hang_release;}
// D08X confidence: the reach's acquisition (0x80055208) probes for a ledge at a
// fixed point 425 above Duke's root (0x8007b2f4), so a ledge a little above the
// jump's apex is missed. While E asks for a reach (109, or the first updates of
// a bounce 107), retry that same original acquisition with Duke raised 160,
// 320 and 480 (about an arm's length); the original decides the catch, its type and hang. A miss restores
// everything. Vanilla and jumps without E never see it.
static PSX_RL unsigned lift_catches,turn_catches,ladder_lift_placements;
PSX_RL_COPY(lift_catches) PSX_RL_COPY(turn_catches) PSX_RL_COPY(ladder_lift_placements)
static int32_t last_lift;
// D08Y gap jumps (documentation/77-d08y-gap-jump-research.md): a jump that
// meets a level-geometry ledge with the feet a little below its top (the far
// side of a slightly-too-long gap) has no original outcome but the bounce 107:
// the ledge is too low for the hang acquisition (its probe point is ~930 above
// the feet) and the flight collision leaves the ledge height (+0x1c4) at 0, so
// the object jump mantle above cannot see it either. Retrying the same original
// acquisition with Duke lowered finds it: a lowered ledge catch (mode 6) proves
// a ledge with headroom in front of him and leaves its top in +0x1c8, and is
// turned into the original height mantle (134..137, 139) from where he is,
// exactly as the jump mantle does for crates.
static PSX_RL unsigned drop_mantles;
PSX_RL_COPY(drop_mantles)
static PSX_RL int32_t last_drop_rel;
PSX_RL_COPY(last_drop_rel)
// A jump mantle starts where the catch placed Duke (at the face, up to ~400
// units ahead of where he flies). Jumping him there in one update read as a
// pop, so the mantle starts where he is and glides him to that point over its
// first updates (the original mantle's own root motion still runs).
static PSX_RL bool mantle_gliding;
PSX_RL_COPY(mantle_gliding)
static PSX_RL int32_t glide_x,glide_z;
PSX_RL_COPY(glide_x) PSX_RL_COPY(glide_z)
static PSX_RL unsigned glide_updates,glides;
PSX_RL_COPY(glide_updates) PSX_RL_COPY(glides)
static void mantle_glide_start(uint32_t x,uint32_t z) {
    glide_x=(int32_t)x;glide_z=(int32_t)z;glide_updates=0;mantle_gliding=true;++glides;
}
static void mantle_glide() {
    if(!mantle_gliding)return;
    const unsigned animation=psx_mod_read_half(player+0x60);
    if(animation<134 || animation>139 || ++glide_updates>8) {mantle_gliding=false;return;}
    const int32_t x=(int32_t)psx_mod_read_word(player+4),z=(int32_t)psx_mod_read_word(player+12);
    const double dx=glide_x-x,dz=glide_z-z,d=std::hypot(dx,dz);
    if(d<=8) {mantle_gliding=false;return;}
    const double step=std::min(d,std::max(d/3,60.0));
    psx_mod_write_word(player+4,uint32_t(x+(int32_t)std::lround(dx*step/d)));
    psx_mod_write_word(player+12,uint32_t(z+(int32_t)std::lround(dz*step/d)));
}
// One retry of the original acquisition: Duke lifted (dy < 0, D08X: a ledge a
// little above the probe point) or lowered (dy > 0, D08Y: a ledge below it),
// heading turned by `turn`.
struct ReachTry {int16_t dy,turn;};
// Each isolated acquisition costs about a quarter of a millisecond, so one
// player update tries at most a few of these (all of them every update froze
// frames). The core tries cover every catch seen in testing and come round
// every three updates; the lifted turned tries come round every twelve.
static constexpr ReachTry core_rising[]={{0,290},{0,-290},{-160,0},{-320,0},{-480,0},{0,580},{0,-580}};
static constexpr ReachTry core_falling[]={{0,290},{0,-290},{-160,0},{240,0},{-320,0},{360,0},{-480,0},{120,0},{0,580},{0,-580},{480,0}};
static constexpr ReachTry core_pushed[]={{0,0},{240,0},{-160,0},{360,0},{-320,0},{480,0},{-480,0},{120,0}};   // D08AH5
static constexpr ReachTry reach_extra[]={{-160,290},{-160,-290},{-320,290},{-320,-290},{-480,290},{-480,-290},
    {-160,580},{-160,-580},{-320,580},{-320,-580},{-480,580},{-480,-580}};
static constexpr unsigned reach_core_budget=4,reach_extra_budget=1;
static PSX_RL unsigned reach_core_cursor,reach_extra_cursor;
PSX_RL_COPY(reach_core_cursor) PSX_RL_COPY(reach_extra_cursor)
static PSX_RL bool reach_session;
PSX_RL_COPY(reach_session)
static bool grab_reach_long();   // D08AH5 (air_grab.inc)
static void grab_end_stow();     // D08AK9 (air_grab.inc)
static bool grab_stow_tail();
static double stand_gravity();   // standing_jump.inc
static bool ledge_standing_room(CPUState*,double fx,double fz,double ux,double uz,int32_t top);   // mantle_flow.inc
// D08AH12: a ledge less than 1024 over the ground below him is refused by the
// original's acquisition (+0x204, the ground's height): too low to hang from. A run
// jump at one slid down its face and he climbed only after landing. The ground is
// taken as far down for the try, and such a ledge is climbed from the air instead.
// Against its face that is tried on the way up as well, unless the jump will take his
// feet over the top by itself. Never without room to stand on it (a window's sill).
static constexpr int32_t hang_ground=0x400;
static PSX_RL unsigned low_ledge_mantles;
PSX_RL_COPY(low_ledge_mantles)
static void ledge_reach_retry(CPUState* cpu) {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const auto& f=input_snapshot(Context::Gameplay);
    const unsigned upper=psx_mod_read_half(player+0x74);
    // With a weapon out he only climbs, as he does at a crate (ledge_reach_mantle).
    const bool armed=psx_mod_read_byte(player+0x3b8)==2;
    const bool eligible=psx_mod_read_byte(player+0x22c)==9 &&
        (animation==109 || (animation==97 && grab_reach_long()) || (animation==107 && bounce_updates>=1 && bounce_updates<=4) ||
         ((animation==98 || animation==103 || animation==104 || animation==108) && jump_wall_recent(1,4))) &&
        f.active && !f.held[original_aim] && input_airborne_reach_held() && player_identity_ready() &&
        !(psx_mod_read_word(player)&0x20002) && !(psx_mod_read_word(player+0x224)&0x241u) &&
        (armed ? sidearm_drawn() || sidearm_swap_ready() :
         psx_mod_read_byte(player+0x3b8)==0 && ((upper<280 && !(psx_mod_read_word(0x800c2824+4*upper)&8)) || grab_stow_tail()));
    if(!eligible) {reach_session=false;return;}
    const bool first=!reach_session;
    if(first) {reach_session=true;reach_core_cursor=reach_extra_cursor=0;}
    // The lowered tries only on the way down: the band they cover (feet below
    // a ledge top the rising arc already passed) is only met descending.
    const bool falling=(animation!=109 && animation!=97) || (int32_t)psx_mod_read_word(player+0x1f8)>0;
    // D08AH5: the standing jump pushed at a ledge meets it rising too: its top
    // is past his hands before the weapon is away. Over it at once, instead of
    // a float in front of it until he comes down.
    const bool rising_push=animation==97 && !falling && (f.move_x || f.move_y);
    const bool pressed=!falling && !rising_push && animation!=107 && jump_wall_recent(1,4);
    const double vy=(int32_t)psx_mod_read_word(player+0x1f8),rise=falling?0:vy*vy/(2*stand_gravity()*1024);
    const ReachTry* core=rising_push || pressed?core_pushed:falling?core_falling:core_rising;
    const unsigned core_n=rising_push || pressed?std::size(core_pushed):falling?std::size(core_falling):std::size(core_rising);
    // D08AK9: rising past the top with his hands just free, every height at once
    // that one time: the next update would be a frame late.
    ReachTry plan[std::size(core_pushed)+reach_extra_budget];unsigned n=0;
    const unsigned budget=first && rising_push?unsigned(std::size(core_pushed)):reach_core_budget;
    for(unsigned k=0;k<budget;++k)plan[n++]=core[(reach_core_cursor+k)%core_n];
    for(unsigned k=0;k<reach_extra_budget;++k)plan[n++]=reach_extra[(reach_extra_cursor+k)%std::size(reach_extra)];
    reach_core_cursor+=budget;reach_extra_cursor+=reach_extra_budget;
    static uint32_t saved[0x8a4/4];
    for(unsigned i=0;i<0x8a4/4;++i)saved[i]=psx_mod_read_word(player+4*i);
    auto restore=[&]{for(unsigned i=0;i<0x8a4/4;++i)if(psx_mod_read_word(player+4*i)!=saved[i])psx_mod_write_word(player+4*i,saved[i]);};
    const int32_t y=(int32_t)psx_mod_read_word(player+8);
    const int32_t ground=(int32_t)psx_mod_read_word(player+0x204);
    const uint16_t keep1c=psx_mod_read_half(player+0x1c),keep24=psx_mod_read_half(player+0x24);
    for(unsigned t=0;t<n;++t) {
        const ReachTry r=plan[t];
        if(animation==97 && r.turn)continue;   // D08AH5: within 45 degrees; air_grab.inc turns him
        psx_mod_write_word(player+8,uint32_t(y+r.dy));
        // Angle forgiveness (D08X): the facing test (0x8007eaf0) wants the body
        // heading (+0x24) within 45 degrees of the wall normal and the probe
        // points along +0x1c; in Modernized the body follows the camera in
        // flight, so try it turned up to about 51 degrees either way.
        psx_mod_write_half(player+0x1c,uint16_t((keep1c+r.turn)&4095));
        psx_mod_write_half(player+0x24,uint16_t((keep24+r.turn)&4095));
        // D08AH5: 97's own probe is straight overhead and refuses while rising.
        if(animation==97)psx_mod_write_half(player+0x60,109);
        if(armed || grab_stow_tail())psx_mod_write_half(player+0x74,109);   // D08AK9
        psx_mod_write_word(player+0x204,uint32_t(y+0x4000));   // D08AH12
        int32_t caught=0;
        if(!original_call(cpu,0x80055208,0,&caught)) {restore();return;}
        const unsigned mode=psx_mod_read_byte(player+0x22c);
        if(!caught || mode==9) {restore();continue;}
        const bool low=mode==6 && ground-(int32_t)psx_mod_read_word(player+0x1c8)<hang_ground;
        if(!low)psx_mod_write_word(player+0x204,uint32_t(ground));
        if(armed && mode!=6) {restore();continue;}
        if(r.dy<=0 && !low) {
            if(armed) {restore();continue;}
            // D08X: the original catch, its type and hang stand.
            const int32_t lift=-r.dy;
            ++lift_catches;last_lift=lift;if(r.turn)++turn_catches;
            // The facing test squared +0x24 to the wall; the probe yaw follows.
            psx_mod_write_half(player+0x1c,psx_mod_read_half(player+0x24));
            // Back to his real height; ledge_hang_settle() brings him flush.
            // D22H4: a ladder catch (mode 3) keeps the original's placement
            // (0x80055040: the hand joint 128 inside the ladder's box). That
            // joint is the cached one at his real height (the trial raised
            // only the root), so the correction the original wrote applies
            // from there. Dropping it left Duke hanging with his hands below
            // the bottom rung (a catch at takeoff under a low ladder), and the
            // climb's up test (0x8007d65c), finding no ladder above the
            // hands, took the top exit 190 onto the platform.
            const int32_t placed=(int32_t)psx_mod_read_word(player+8)-(y+r.dy);
            psx_mod_write_word(player+8,uint32_t(y+(mode==3?placed:0)));
            if(mode==3 && placed)++ladder_lift_placements;
            if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
                std::fprintf(stderr,"ttk-lift-catch lift=%d turn=%d anim=%u mode=%u y=%d\n",lift,r.turn,psx_mod_read_half(player+0x60),
                    mode,(int32_t)psx_mod_read_word(player+8));
            return;
        }
        const int32_t top=(int32_t)psx_mod_read_word(player+0x1c8);
        const int32_t feet=y+stand_offset,rel=top-feet;
        if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
            std::fprintf(stderr,"ttk-drop-catch drop=%d turn=%d mode=%u anim=%u top=%d feet=%d rel=%d\n",r.dy,r.turn,mode,
                psx_mod_read_half(player+0x60),top,feet,rel);
        // D08Y: only a ledge (mode 6) whose top is 0x60..0x4c0 above the feet;
        // a lower lip is left to the flight's own landing (and, should he bounce
        // off it, to ledge_step_up). Anything else is left exactly as it was.
        // Rising, only the tops the raised tries no longer reach.
        if(mode!=6 || rel>-0x60 || rel<(!low && (rising_push || pressed)?-0x240:-0x4c0) ||
           (pressed && rise>=64-rel)) {restore();continue;}
        // Squared to the wall by the facing test; keep the catch's X/Z (at the
        // face), the real height, and start the mantle as the ground does.
        const uint16_t heading=psx_mod_read_half(player+0x24);
        const uint32_t x=psx_mod_read_word(player+4),z=psx_mod_read_word(player+12);
        restore();
        if(low) {
            // The catch stands him 0x1e5 off the face.
            const double a=heading*tau/4096,ux=std::sin(a),uz=std::cos(a);
            if(!ledge_standing_room(cpu,(int32_t)x+0x1e5*ux,(int32_t)z+0x1e5*uz,ux,uz,top))continue;
        }
        grab_end_stow();
        mantle_glide_start(x,z);
        psx_mod_write_half(player+0x1c,heading);psx_mod_write_half(player+0x24,heading);
        jump_mantle_start(mantle_animation(rel),feet,rel);
        if(armed)jump_mantle_armed();
        bounce_updates=5;++drop_mantles;last_drop_rel=rel;if(low)++low_ledge_mantles;
        return;
    }
}

// D08Y ledge forgiveness, with or without E, armed or not: a running or
// directional jump (98/103/104, or its E reach 109) that meets a geometry ledge with the feet just
// under its top (a lip of up to 0x100) has only the original bounce 107, even
// though the jump nearly made it. On the first updates of that bounce, if the
// original acquisition (lowered, with the reach's held bit presented for the
// isolated call) finds a ledge with headroom in front of him and its top at
// most 0x100 above his feet, start the smallest original mantle 134 instead.
// Lifting him in flight does not help: the bounce is already decided in the
// update the ledge first comes in reach. Taller ledges are left to the E jump
// mantle (ledge_reach_retry) or the original bounce. An E jump whose lowered
// catch found a lip under 0x60 (left to the landing) is covered here too.
static PSX_RL unsigned step_ups,flight_updates;
PSX_RL_COPY(step_ups) PSX_RL_COPY(flight_updates)
static PSX_RL int32_t last_step_rel;
PSX_RL_COPY(last_step_rel)
static PSX_RL unsigned last_flight_anim;
PSX_RL_COPY(last_flight_anim)
static void ledge_step_up(CPUState* cpu) {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    const bool flight=mode==9 && (animation==98 || animation==103 || animation==104 || animation==109);
    // D08Z1: a wall slide keeps the flight animation; its first updates stand
    // in for the bounce's.
    const bool slid=flight && jump_wall_recent(1,3);
    if(flight && !slid) {last_flight_anim=animation;flight_updates=0;return;}
    if(!slid) {
        if(mode!=9 || animation!=107 || !last_flight_anim) {last_flight_anim=0;return;}
        if(++flight_updates>3) {last_flight_anim=0;return;}
    }
    const unsigned contact_update=slid?jump_wall_age:flight_updates;
    const auto& f=input_snapshot(Context::Gameplay);
    if(!f.active || f.held[original_aim] || !player_identity_ready() || (psx_mod_read_word(player)&0x20002) ||
       (psx_mod_read_word(player+0x224)&0x241u))return;
    const uint32_t held=psx_mod_read_word(0x800d1b50+4*psx_mod_read_byte(player+0x233));
    if(held<0x80010000u || held>=0x80200000u || (held&3))return;
    const uint32_t buttons=psx_mod_read_word(held);
    static uint32_t saved[0x8a4/4];
    for(unsigned i=0;i<0x8a4/4;++i)saved[i]=psx_mod_read_word(player+4*i);
    auto restore=[&]{for(unsigned i=0;i<0x8a4/4;++i)if(psx_mod_read_word(player+4*i)!=saved[i])psx_mod_write_word(player+4*i,saved[i]);};
    const int32_t y=(int32_t)psx_mod_read_word(player+8),feet=y+stand_offset;
    const uint16_t keep1c=psx_mod_read_half(player+0x1c);
    // Two isolated acquisitions per update (see ledge_reach_retry): the five
    // heights come round over the three bounce updates checked.
    static constexpr int32_t step_drops[]={400,560,720,480,640,400};
    for(unsigned k=0;k<2;++k) {
        const int32_t drop=step_drops[(2*(contact_update-1)+k)%std::size(step_drops)];
        psx_mod_write_word(player+8,uint32_t(y+drop));
        // During the bounce +0x1c may already be turned; probe along the body.
        psx_mod_write_half(player+0x1c,psx_mod_read_half(player+0x24));
        int32_t caught=0;
        psx_mod_write_word(held,buttons|1u);
        const bool called=original_call(cpu,0x80055208,0,&caught);
        psx_mod_write_word(held,buttons);
        if(!called) {restore();return;}
        const bool ledge=caught && psx_mod_read_byte(player+0x22c)==6;
        const int32_t rel=ledge?(int32_t)psx_mod_read_word(player+0x1c8)-feet:1;
        const uint16_t heading=psx_mod_read_half(player+0x24);
        const uint32_t x=psx_mod_read_word(player+4),z=psx_mod_read_word(player+12);
        restore();
        if(std::getenv("DNTTK_TRAVERSAL_TRACE") && caught)
            std::fprintf(stderr,"ttk-step-try drop=%d ledge=%d rel=%d\n",drop,ledge,rel);
        if(!ledge || rel>0x40 || rel<-0x100)continue;
        mantle_glide_start(x,z);
        psx_mod_write_half(player+0x1c,heading);psx_mod_write_half(player+0x24,heading);
        jump_mantle_start(134,feet,std::min(rel,-1));
        ++step_ups;last_step_rel=rel;last_flight_anim=0;
        if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
            std::fprintf(stderr,"ttk-step-up drop=%d rel=%d equip=%u\n",drop,rel,psx_mod_read_byte(player+0x3b8));
        return;
    }
    psx_mod_write_half(player+0x1c,keep1c);
}

// D08X: settle a jump catch flush on the ledge. The original catch keeps the
// height at which the probe found the ledge (higher still after a lifted or
// turned retry), so the hands can hang in the air above the ledge until a
// shimmy (0x8004c8e4..) re-aligns Duke. Measured on the slot-12 sewer wall and
// the boxes-room ledge, the shimmy settles his root 454..463 below the ledge
// top (+0x1c8 in the hang). So when an E jump has just caught a ledge (mode 6
// entered from flight), ease the root to that height over a few updates.
static constexpr int32_t k_hang_drop=456;
static PSX_RL bool hang_settling;
PSX_RL_COPY(hang_settling)
static PSX_RL unsigned hang_settles;
PSX_RL_COPY(hang_settles)
static void ledge_hang_settle() {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    if(mode!=6 || animation<147 || animation>149) {hang_settling=false;return;}
    if(!hang_settling) {
        // Only the catch itself: from flight, during an E reach, Modernized.
        if(psx_mod_read_byte(player+0x22d)!=9 || !input_airborne_reach_held() || !player_identity_ready())return;
        hang_settling=true;++hang_settles;
    }
    const int32_t y=(int32_t)psx_mod_read_word(player+8);
    const int32_t target=(int32_t)psx_mod_read_word(player+0x1c8)+k_hang_drop;
    const int32_t d=target-y;
    if(std::abs(d)<=4 || std::abs(d)>900)return;   // settled, or not this ledge
    const int32_t step=std::abs(d)<=24?d:(d>0?std::max(d/3,24):std::min(d/3,-24));
    psx_mod_write_word(player+8,uint32_t(y+step));
}
