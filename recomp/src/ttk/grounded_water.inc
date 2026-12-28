// D08AC: use the existing land gaits and takeoffs in grounded water.
// No water-mask, surface, volume, position or velocity writes. The original
// water transition/effect routines still run, including deep-water handoff.
static void grounded_water_gait() {
    const auto& f=input_snapshot(Context::Gameplay);
    if(!grounded_water_modern() || !f.active || f.held[original_aim] || f.held[crouch] ||
       !independent_camera() || !player_identity_ready() ||
       (psx_mod_read_word(player)&0x20002) ||
       (psx_mod_read_word(player+0x224)&0x202002c1))return;
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    const unsigned previous=psx_mod_read_byte(player+0x22d);
    const unsigned a=psx_mod_read_half(player+0x60);
    if(mode>1 || (previous>1 && previous!=9) ||
       !((a==63 || (a>=72 && a<=79)) || a==70 || a==71 || a==80 || a==81 || a==96 || a==105))return;
    // Mode 1 only selects the mid-wade gait. Native depth/head checks still
    // choose 4/5 when actually swimming; do not convert those states.
    if(mode==1)psx_mod_write_byte(player+0x22c,0);
    if(previous==1)psx_mod_write_byte(player+0x22d,0);
    if(a==80 || a==81) {
        const unsigned next=!(f.move_x || f.move_y)?63:input_running()?76:72;
        psx_mod_write_half(player+0x60,next);
        psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    }
}
// Native dispatcher post-processing replaces even a just-selected run jump
// with wade 80/81 at depth 512..640. Bypass only those four rewrites, plus
// preparation's depth-only directional veto. Collision and effects still run.
// All words are inside existing resident guards. Restore before controls hooks'
// identity checks and reapply only while this authenticated dispatcher frame
// is on the stack. Never hold a patch across a player update or load.
struct GroundWaterPatch { uint32_t address,original,replacement; };
static constexpr GroundWaterPatch ground_water_patches[]={
    {0x800485e4,0x10400354,0x10000354},
    {0x80048628,0x10400343,0x10000343},
    {0x8004866c,0x10400332,0x10000332},
    {0x800486b0,0x10400321,0x10000321},
    {0x80054964,0x10400060,0x00000000},
    {0x80056240,0x1040005c,0x1000005c},
    {0x80054cbc,0x1440000a,0x1000000a},
    // D08AD: end-of-segment selection must alternate the land stride halves,
    // not select 80/81 and restart the same land segment in the initializer.
    {0x8004b874,0x1040000a,0x1000000a},
    {0x8004b8fc,0x1040000a,0x1000000a},
    {0x8004ba00,0x1040000a,0x1000000a},
    {0x8004bb04,0x1040000a,0x1000000a},
    // D08Q10: Duke's update spends air (+0x236 -= dt, drowning at 0) only in
    // swim state 5 and otherwise refills it at 8 * dt. Host flight with the
    // head under water takes the state-5 branch (80041fd8 bne -> nop).
    {0x80041fd8,0x14620028,0x00000000},
    // D08Q10: Duke's update closes an open pack whose root is under the
    // water level (8004260c -> 8003ff6c(player,1)). Host flight under water.
    {0x8004260c,0x10400003,0x10000003},
};
static constexpr unsigned k_jet_air_patch=std::size(ground_water_patches)-2;
static constexpr unsigned k_jet_close_patch=std::size(ground_water_patches)-1;
static constexpr uint32_t k_jet_patches=(1u<<k_jet_air_patch)|(1u<<k_jet_close_patch);
static PSX_RL uint32_t ground_water_dispatch_sp;
PSX_RL_COPY(ground_water_dispatch_sp)
static PSX_RL uint64_t ground_water_dispatch_epoch;
PSX_RL_COPY(ground_water_dispatch_epoch)
static PSX_RL uint32_t ground_water_patch_mask;
PSX_RL_COPY(ground_water_patch_mask)
static PSX_RL unsigned ground_water_kind;
PSX_RL_COPY(ground_water_kind)
static PSX_RL uint32_t jet_close_sp,jet_close_ra,jet_close_armed;
PSX_RL_COPY(jet_close_sp) PSX_RL_COPY(jet_close_ra) PSX_RL_COPY(jet_close_armed)
static PSX_RL uint64_t jet_close_epoch;
PSX_RL_COPY(jet_close_epoch)
static void grounded_water_restore() {
    if(!ground_water_patch_mask)return;
    for(unsigned i=0;i<std::size(ground_water_patches);++i) {
        const auto& p=ground_water_patches[i];
        if((ground_water_patch_mask&(1u<<i)) && psx_mod_read_word(p.address)==p.replacement)
            psx_mod_write_code_word(p.address,p.original);
    }
    ground_water_patch_mask=0;
}
// D08AE: airborne support can be the water surface, not solid ground.
// The native water query clips the volume against level geometry.
// Only protect flight in its shallow band; otherwise leave the native
// descending body/neck entry and splash path in charge. Grounded gaits keep
// their support-based policy, including shelves inside a deeper water volume.
static bool grounded_water_flight() {
    return grounded_water_modern() &&
        (int32_t)psx_mod_read_word(player+0x838)<=0x280;
}
static void grounded_water_dispatch(CPUState* cpu,uint32_t ra) {
    ground_water_dispatch_sp=0;
    const auto& f=input_snapshot(Context::Gameplay);
    if(cpu->gpr[4]!=player || ra!=0x8004b634 || !grounded_water_modern() ||
       !f.active || f.held[original_aim] || !independent_camera() ||
       (psx_mod_read_word(player)&0x20002) ||
       (psx_mod_read_word(player+0x224)&0x202002c1) || !player_identity_ready())return;
    const unsigned a=psx_mod_read_half(player+0x60);
    const bool flight=psx_mod_read_byte(player+0x22c)==9 && a>=97 && a<=108;
    if(flight && !grounded_water_flight())return;
    if(!((a>=72 && a<=79) || (a==96 && takeoff_owned()) || flight))return;
    ground_water_dispatch_sp=cpu->gpr[29];ground_water_dispatch_epoch=f.epoch;
    ground_water_kind=flight?3:1;
}
// Keep descending flights in the grounded band on the normal landing path.
// The native transition otherwise treats a dipped neck as surface swimming.
// Patch before function entry so the runtime selects its guarded interpreter;
// recheck the refreshed water depth at the final neck lookup. Deep entry and
// existing surface/underwater modes retain native physics and effects.
static bool grounded_water_jet_transition(CPUState* cpu,uint32_t ra);
// D08AG: one line between wading and swimming, the swim handler's own. The
// surface swim hands Duke to the wade when the depth is under 0x281 (idle
// 0x800456e4, strokes 0x80045cb4/0x80045fc4/0x80046230). The land handler
// (0x80055e80) puts a standing or wading Duke back into the surface swim
// (0x80056370: mode 4, anim 122) as soon as the depth is 0x200 or more and
// his chest is under the surface: on a ramp or shelf between 0x200 and 0x281
// deep the two pass him back and forth every update. Walking or swimming he
// still drifts out (the "something off" on leaving water); stopped at the
// foot of PIG FACTORY's flooded-room ramp (66905, 47690; support 603 deep)
// nothing moves him and he floats there for good, in Vanilla too. While
// Duke stands or wades with support under 0x281, veto that one entry (the
// same 0x80056240 skip as D08AE's shallow landings), through the same
// authenticated pre-state frame. Deeper support, falls (D08AE's kind 2),
// dives and every other entry stay native. Modernized, both SWIMMING
// options; DNTTK_WADE_BAND=0 turns it off.
static bool grounded_water_wade_band() {
    static const bool on=[]{const char* v=std::getenv("DNTTK_WADE_BAND");return !(v && v[0]=='0');}();
    if(!on || !input_modernized() || !water_present() || !psx_mod_read_word(player+0x20c))return false;
    if(psx_mod_read_byte(player+0x22c)>1 || airborne_jump_anim(psx_mod_read_half(player+0x60)))return false;
    const int32_t support=(int32_t)psx_mod_read_word(player+0x1c8)-water_surface_y();
    return support>0 && support<0x281;
}
static PSX_RL uint64_t wade_band_vetoes;
PSX_RL_COPY(wade_band_vetoes)
static void grounded_water_transition(CPUState* cpu,uint32_t ra) {
    ground_water_dispatch_sp=0;
    if(grounded_water_jet_transition(cpu,ra))return;
    if(cpu->gpr[4]==player && ra==0x8005a4f8 && grounded_water_wade_band() &&
       input_snapshot(Context::Gameplay).active && player_identity_ready()) {
        ground_water_dispatch_sp=cpu->gpr[29];
        ground_water_dispatch_epoch=input_snapshot(Context::Gameplay).epoch;ground_water_kind=6;
        ++wade_band_vetoes;
        return;
    }
    if(cpu->gpr[4]!=player || ra!=0x8005a4f8 || !grounded_water_flight() ||
       psx_mod_read_byte(player+0x22c)!=9 || !input_snapshot(Context::Gameplay).active ||
       !independent_camera() || !player_identity_ready())return;
    ground_water_dispatch_sp=cpu->gpr[29];
    ground_water_dispatch_epoch=input_snapshot(Context::Gameplay).epoch;ground_water_kind=2;
}
// D08Q10: host-owned jetpack flight (EDuke32) treats the water
// surface as a floor and may hover under it after a water start. The same native swim
// entry (its head/root band test, any mode but 4/5/8) would otherwise turn
// mode 10 into surface swimming and close the pack. Veto only that entry,
// at any depth, through the same authenticated pre-state frame. Classic
// flight and every other state keep the native water entry.
static bool grounded_water_jetpack() {
    return input_modernized() && !jetpack_classic() && jetpack_flying_early() &&
        jetpack_input_ready();
}
static bool grounded_water_jet_transition(CPUState* cpu,uint32_t ra) {
    if(cpu->gpr[4]!=player || ra!=0x8005a4f8 || !grounded_water_jetpack() ||
       !player_identity_ready())return false;
    ground_water_dispatch_sp=cpu->gpr[29];
    ground_water_dispatch_epoch=input_snapshot(Context::Gameplay).epoch;ground_water_kind=5;
    return true;
}
static void grounded_water_complete(CPUState* cpu) {
    ground_water_dispatch_sp=0;
    const auto& f=input_snapshot(Context::Gameplay);
    const unsigned a=psx_mod_read_half(player+0x60);
    if(cpu->gpr[4]!=player || cpu->gpr[31]!=0x8005a470 ||
       !grounded_water_modern() || !f.active || f.held[original_aim] || f.held[crouch] ||
       !independent_camera() || !player_identity_ready() ||
       (psx_mod_read_word(player)&0x20002) ||
       (psx_mod_read_word(player+0x224)&0x202002c1) ||
       psx_mod_read_byte(player+0x22c)>1 || a<72 || a>79)return;
    ground_water_dispatch_sp=cpu->gpr[29];ground_water_dispatch_epoch=f.epoch;
    ground_water_kind=4;
}
// D08Q10: Duke's update (800412a4) under host flight (EDuke32) in
// water. With the root under the water level the pack stays open; with the
// head under it Duke holds his breath as in swim state 5 (air drains, native
// drowning at 0, god mode unchanged). Patch at the update's entry so the
// runtime selects the guarded interpreter; every hook restores the words and
// grounded_water_query reapplies them only while this authenticated frame
// (0x58, ra at -4) is on the stack and their condition still holds. The model
// build (800411b8, called right after the pack test) ends it. Fuel, damage
// and every other close remain native.
static bool jet_head_under_water() {
    const uint32_t layout=psx_mod_read_word(player+0x40),matrices=psx_mod_read_word(player+0x3c);
    if(layout<0x80010000u || layout>=0x801ffff0u || matrices<0x80010000u || matrices>=0x801fe000u)return false;
    const unsigned head=psx_mod_read_byte(layout+0x34);
    return head<64 && (int32_t)psx_mod_read_word(matrices+32*head+0x18)>water_surface_y();
}
static uint32_t grounded_water_jet_wanted() {
    if(!grounded_water_jetpack() || !water_present() || g_precise_mode || g_ls_mode ||
       g_psx_call_bail || !identity())return 0;
    uint32_t mask=0;
    if((int32_t)psx_mod_read_word(player+8)>water_surface_y())mask|=1u<<k_jet_close_patch;
    if(jet_head_under_water())mask|=1u<<k_jet_air_patch;
    return mask;
}
static void grounded_water_jet_apply(uint32_t mask) {
    for(unsigned i:{k_jet_air_patch,k_jet_close_patch}) {
        if(!(mask&(1u<<i)))continue;
        const auto& p=ground_water_patches[i];
        if(psx_mod_read_word(p.address)!=p.original)continue;
        psx_mod_write_code_word(p.address,p.replacement);
        ground_water_patch_mask|=1u<<i;
    }
}
static void grounded_water_jet_close_arm(CPUState* cpu) {
    jet_close_sp=0;
    const uint32_t sp=cpu->gpr[29];
    if(cpu->gpr[4]!=player || sp<0x80010100 || sp>0x801ffff0 || (sp&3) ||
       !input_snapshot(Context::Gameplay).active)return;
    jet_close_armed=grounded_water_jet_wanted();
    if(!jet_close_armed)return;
    jet_close_sp=sp;jet_close_ra=cpu->gpr[31];
    jet_close_epoch=input_snapshot(Context::Gameplay).epoch;
    grounded_water_jet_apply(jet_close_armed);
}
static void grounded_water_jet_close_query(CPUState* cpu,uint32_t address) {
    if(!jet_close_sp)return;
    const uint32_t sp=cpu->gpr[29];
    const uint32_t mask=jet_close_armed&grounded_water_jet_wanted();
    if((address==0x800411b8 && cpu->gpr[31]==0x80042634) || !input_modernized() ||
       input_snapshot(Context::Gameplay).epoch!=jet_close_epoch ||
       sp<0x80010100 || sp>jet_close_sp-0x58 ||
       psx_mod_read_word(jet_close_sp-4)!=jet_close_ra || !mask) {
        jet_close_sp=0;return;
    }
    grounded_water_jet_apply(mask);
}
static void grounded_water_query(CPUState* cpu,uint32_t address) {
    grounded_water_jet_close_query(cpu,address);
    // Arm after hook_body: walking's terrain probe calls guest functions
    // before the dispatcher has pushed its frame. Arming before that probe
    // made its nested hooks reject the not-yet-existing dispatcher stack.
    if(address==0x80048410)grounded_water_dispatch(cpu,cpu->gpr[31]);
    if(address==0x8004b644)grounded_water_complete(cpu);
    if(!ground_water_dispatch_sp)return;
    const uint32_t sp=cpu->gpr[29];
    const bool transition=ground_water_kind==2 || ground_water_kind==5 || ground_water_kind==6;
    const uint32_t target=ground_water_kind==4?0x8004b644:transition?0x80055e80:0x80048410;
    const uint32_t caller=ground_water_kind==4?0x8005a470:transition?0x8005a4f8:0x8004b634;
    const unsigned frame_size=ground_water_kind==4?0x20:transition?0x50:0x28;
    const unsigned ra_offset=ground_water_kind==4?8:4;
    const bool entry=address==target && sp==ground_water_dispatch_sp;
    if(!input_modernized() || input_snapshot(Context::Gameplay).epoch!=ground_water_dispatch_epoch ||
       sp<0x80010100 || sp>0x801ffff0 ||
       (!entry && (sp>ground_water_dispatch_sp-frame_size ||
                    psx_mod_read_word(ground_water_dispatch_sp-ra_offset)!=caller)) ||
       g_precise_mode || g_ls_mode || g_psx_call_bail || !identity() ||
       (ground_water_kind>=2 && ground_water_kind<=4 && !grounded_water_modern()) ||
       ((ground_water_kind==2 || ground_water_kind==3) && !grounded_water_flight()) ||
       (ground_water_kind==5 && !grounded_water_jetpack()) ||
       (ground_water_kind==6 && !grounded_water_wade_band())) {
        ground_water_dispatch_sp=0;return;
    }
    for(const auto& p:ground_water_patches)
        if(!(k_jet_patches&(1u<<(&p-ground_water_patches))) && psx_mod_read_word(p.address)!=p.original) {ground_water_dispatch_sp=0;return;}
    for(unsigned i=0;i<std::size(ground_water_patches);++i) {
        const auto& p=ground_water_patches[i];
        if((ground_water_kind==1 && i<5) ||
           (transition && p.address==0x80056240) ||
           (ground_water_kind==3 && p.address==0x80054cbc) ||
           (ground_water_kind==4 && i>=7 && !(k_jet_patches&(1u<<i)))) {
            psx_mod_write_code_word(p.address,p.replacement);
            ground_water_patch_mask|=1u<<i;
        }
    }
}

// Other registered plugins (wall collision, aiming, sound) can check identity
// inside the native dispatch. Recognize only our exact owned substitutions;
// every other byte and every unowned patch still has to match the disc guard.
static uint32_t grounded_water_identity_word(uint32_t address) {
    const uint32_t word=psx_mod_read_word(address);
    if(ground_water_patch_mask)for(unsigned i=0;i<std::size(ground_water_patches);++i) {
        const auto& p=ground_water_patches[i];
        if((ground_water_patch_mask&(1u<<i)) && address==p.address && word==p.replacement)return p.original;
    }
    return word;
}
