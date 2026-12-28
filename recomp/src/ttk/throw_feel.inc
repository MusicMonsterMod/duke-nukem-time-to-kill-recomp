// D08A58 quick throws (Modernized; Vanilla and DNTTK_THROW_FEEL=original keep
// the original timing). documentation/631-d08a58-quick-throws.md.
//
// Original: the pipe bomb, Dynamite and the Holy Hand Grenade charge while
// fire is held (0x8004dc74: +0x24c up to 700) with the arm at rest, and on
// release start throw animation 42 (charge up to 400), 41 (a longer hold) or
// 43 (jetpack). All three arm tracks (channels 1-3, player +0x74 / +0x88 /
// +0x9c, 0x14 bytes: animation, ticks left, previous frame, current frame,
// state, reverse) then play the whole clip from its first frame: 42 is 13
// frames of 40 ticks and lets go of the bomb as frame 8 ends (event 0x8 of
// that frame, 0x8004e6a0), 41 is 12 frames of 30 ticks (frame 7), 43 is 8 of
// 60 (frame 5). About 300 ticks a second: 1.2 s from the release to the bomb
// leaving the hand after a tap (Duke 3D: 0.37 s from the press).
//
// Modern: at the throw's first update, before the arm channel runs, the
// three channels' current frame moves on to the first frame that still
// leaves throw_lead ticks before the release frame ends. The previous frame
// stays the pose the arm is in, so the arm blends from the rest pose straight
// into that wind-up frame at the clip's own rate: native frames re-routed,
// nothing played faster. 42 starts at frame 7, 41 at 6, 43 at 5: the bomb
// leaves 200-270 ms after the release (a tap: about 340 ms after the press,
// Duke 3D 0.4 s). The skipped frames carry no events;
// the release event, the follow-through and the end are the original's.
// Ammo, the hold's charge and the thrown object are the original's.
//
// A tap: the charge (0x8004dc74, +0x24c, 0-700; 4.67 per tick of the timer
// 0x800d2650, so 700 after about 0.58 s) was 0 or 93 by timer phase, and the
// bomb dropped 365-1379 units away (Duke is about 1040 tall). Duke 3D's tap
// goes 41% as far as its longest throw (2378 of 5834 Build units, measured);
// Modern lifts a smaller charge to that share of the full 700 at the throw's
// start (the event reads +0x24c later), so a tap lands about 3 Duke heights
// out and a hold still builds to the full distance (developer tuning:
// DNTTK_THROW_TAP, 0-700).
static int throw_tap_floor() {
    const char* v=ttk_live_env("DNTTK_THROW_TAP");
    if(!v) return 280;
    const int n=std::atoi(v);
    return n<0 ? 0 : n>700 ? 700 : n;
}
static PSX_RL unsigned throw_quick_skips,throw_quick_refusals,throw_tap_lifts,throw_clip_swaps;
PSX_RL_COPY(throw_quick_skips) PSX_RL_COPY(throw_quick_refusals) PSX_RL_COPY(throw_tap_lifts)
PSX_RL_COPY(throw_clip_swaps)
static PSX_RL unsigned throw_quick_last_anim,throw_quick_last_frame;
PSX_RL_COPY(throw_quick_last_anim) PSX_RL_COPY(throw_quick_last_frame)
static bool throw_quick_on() {
    if(!input_modernized()) return false;
    const char* v=ttk_live_env("DNTTK_THROW_FEEL");
    return !(v && !std::strcmp(v,"original"));
}
// Ticks kept between the arm's new frame and the release (developer tuning:
// DNTTK_THROW_LEAD, 1-1000; default 60, 200 ms).
static int throw_lead() {
    const char* v=ttk_live_env("DNTTK_THROW_LEAD");
    const int n=v?std::atoi(v):0;
    return n>0 && n<=1000 ? n : 60;
}
// Upper channel runner 0x80059db0 (a0 the channel, a3 its number) from the
// player update; channel 1 (ra 0x8005a5a8) runs before 2 and 3.
static void throw_quick(CPUState* cpu,uint32_t ra) {
    if(ra!=0x8005a5a8u || cpu->gpr[4]!=player+0x74 || cpu->gpr[5]!=player || cpu->gpr[7]!=1) return;
    const unsigned anim=psx_mod_read_half(player+0x74);
    {   // Developer trace DNTTK_THROW_TRACE: the release (the hand empties during the throw).
        static const bool trace=std::getenv("DNTTK_THROW_TRACE")!=nullptr;
        static unsigned held_before=0;
        const unsigned eqw=psx_mod_read_half(player+0x3b8);
        if(trace && anim>=41 && anim<=43 && (held_before&0xff)==2 && (eqw&0xff)!=2)
            std::fprintf(stderr,"[throw-release] ms=%.1f anim=%u weapon=%u charge=%d\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(),anim,held_before>>8,(int)psx_mod_read_word(player+0x24c));
        held_before=eqw;
    }
    if(anim<41 || anim>43) return;
    static const bool trace=std::getenv("DNTTK_THROW_TRACE")!=nullptr;   // developer trace (D08A58 lab timing)
    if(trace && psx_mod_read_half(player+0x7a)==psx_mod_read_half(0x800d8328+4*(int16_t)psx_mod_read_half(0x800c2d64+8*anim+2)))
        std::fprintf(stderr,"[throw-start] ms=%.1f anim=%u charge=%d\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(),anim,(int)psx_mod_read_word(player+0x24c));
    const unsigned weapon=psx_mod_read_byte(player+0x3b9);
    if(psx_mod_read_byte(player+0x3b8)!=2 || weapon<12 || weapon>14 || !throw_quick_on() || !identity()) return;
    // FRM, 8 bytes a frame. With the D08K animation pack loaded it lives in
    // mod memory above main RAM (0x80faf3c0 measured), so only its form is checked.
    const uint32_t frames=psx_mod_read_word(0x800d8324);
    if(frames<0x80010000u || (frames&3)) return;
    // Only a throw that has just begun: on its first frame, coming from a
    // pose outside the clip, playing forwards.
    for(unsigned c=0;c<3;++c) {
        const uint32_t ch=player+0x74+0x14*c;
        const int clip=(int16_t)psx_mod_read_half(0x800c2d64+8*anim+2*(c+1));
        if(psx_mod_read_half(ch)!=anim || clip<0 || clip>=2048) return;
        const unsigned f0=psx_mod_read_half(0x800d8328+4*clip),n=psx_mod_read_half(0x800d8328+4*clip+2);
        const unsigned cur=psx_mod_read_half(ch+6),prev=psx_mod_read_half(ch+4);
        if(!n || n>64 || cur!=f0 || (prev>=f0 && prev<f0+n) || psx_mod_read_half(ch+0xa)) return;
    }
    // The short throw 42 is an underhand bowl: its bomb leaves at knee height
    // (about 110 units up) and, with the back-swing skipped, the follow-through
    // that lifts the arm overhead is most of what shows. Modern plays the
    // overarm throw 41 (the bomb leaves at about 375) for every throw on foot;
    // the distance is the charge's, not the clip's. Developer: DNTTK_THROW_TAP_CLIP=original.
    const char* tc=ttk_live_env("DNTTK_THROW_TAP_CLIP");
    const unsigned play=(anim==42 && !(tc && !std::strcmp(tc,"original"))) ? 41u : anim;
    unsigned first[3],count[3],target=0;
    for(unsigned c=0;c<3;++c) {
        const int clip=(int16_t)psx_mod_read_half(0x800c2d64+8*play+2*(c+1));
        if(clip<0 || clip>=2048) return;
        first[c]=psx_mod_read_half(0x800d8328+4*clip);count[c]=psx_mod_read_half(0x800d8328+4*clip+2);
        if(!count[c] || count[c]>64) return;
    }
    // The release frame: channel 1's first frame with event 0x8.
    unsigned release=count[0];
    for(unsigned i=0;i<count[0];++i) if(psx_mod_read_half(frames+8*(first[0]+i))&8) {release=i;break;}
    if(release>=count[0]) {++throw_quick_refusals;return;}
    int left=0;
    for(target=release+1;target>0;--target) {
        left+=psx_mod_read_half(frames+8*(first[0]+target-1)+2);
        if(left>=throw_lead()) {--target;break;}
    }
    if(!target) return;
    // The other channels must have the same frames and ticks to the release.
    for(unsigned c=1;c<3;++c) {
        if(count[c]!=count[0]) {++throw_quick_refusals;return;}
        for(unsigned i=0;i<=release;++i)
            if(psx_mod_read_half(frames+8*(first[c]+i)+2)!=psx_mod_read_half(frames+8*(first[0]+i)+2)) {++throw_quick_refusals;return;}
    }
    // No event of a skipped frame is lost.
    for(unsigned c=0;c<3;++c) for(unsigned i=0;i<target;++i)
        if(psx_mod_read_half(frames+8*(first[c]+i))) {++throw_quick_refusals;return;}
    for(unsigned c=0;c<3;++c) {
        const uint32_t ch=player+0x74+0x14*c;
        if(play!=anim) {
            psx_mod_write_half(ch,(uint16_t)play);
            psx_mod_write_half(ch+2,psx_mod_read_half(frames+8*(first[c]+target)+2));
            ++throw_clip_swaps;
        }
        psx_mod_write_half(ch+6,(uint16_t)(first[c]+target));
    }
    ++throw_quick_skips;throw_quick_last_anim=play;throw_quick_last_frame=target;
    const int charge=(int)psx_mod_read_word(player+0x24c),floor=throw_tap_floor();
    if(charge>=0 && charge<floor) {psx_mod_write_word(player+0x24c,(uint32_t)floor);++throw_tap_lifts;}
}
static const char* throw_quick_debug_json() {
    static char buffer[200];
    std::snprintf(buffer,sizeof buffer,"{\"on\":%s,\"skips\":%u,\"refusals\":%u,\"anim\":%u,\"frame\":%u,\"lead\":%d,\"tap\":%d,\"tap_lifts\":%u,\"clip_swaps\":%u}",
        throw_quick_on()?"true":"false",throw_quick_skips,throw_quick_refusals,throw_quick_last_anim,throw_quick_last_frame,throw_lead(),throw_tap_floor(),throw_tap_lifts,throw_clip_swaps);
    return buffer;
}
