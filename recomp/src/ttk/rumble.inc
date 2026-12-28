// D09C: which game events rumble (Modernized). The effects and the mixer are
// in rumble.h; documentation/694-d09c-controller-rumble.md.
//
// The original marks its own vibration moments with three small functions:
// 0x8001e840(port, pattern) the light motor's on/off bits, 0x8001e8a4(port,
// from, to, time) a ramp of the heavy motor and 0x8001e97c(port, level) a
// one-update level. Their return addresses say what happened, so a moment the
// original chose keeps its exact timing and gets an effect made for a modern
// pad. What the original leaves silent (blasts near Duke, kicks that land,
// pickups, teleports, low health) is added from this port's own hooks.
// Silent on purpose: steps, jumps, a kick or a throw that touches nothing,
// weapon changes, other characters' shots, menus.
static bool rumble_two_players() {return psx_mod_read_word(0x800c27bc)==2;}
static unsigned rumble_seat(unsigned port) {return rumble_two_players() ? port&1 : 0;}
static bool rumble_ready() {return input_modernized() && gameplay_context();}
static unsigned rumble_duke() {return rumble_seat(psx_mod_read_byte(player+0x233));}

static void rumble_shot(unsigned seat,unsigned weapon) {
    switch(weapon) {
    case 3: rumble_play(Rumble::crossbow,seat);break;
    case 4: rumble_play(Rumble::pistol,seat);break;
    case 5: rumble_play(Rumble::shotgun,seat);break;
    case 6: rumble_play(Rumble::rifle,seat);break;
    case 7: rumble_play(Rumble::gatling,seat);break;
    case 28: rumble_play(Rumble::laser_gatling,seat);break;
    case 11: rumble_play(Rumble::freezer,seat);break;
    case 8: case 29: rumble_play(Rumble::rocket,seat);break;
    }
}
// Entry of the three functions above (a0 the pad's port).
static void rumble_native(CPUState* cpu,uint32_t fn) {
    if(guest_busy || !rumble_ready()) return;
    const uint32_t ra=cpu->gpr[31],a1=cpu->gpr[5];
    const unsigned seat=rumble_seat(cpu->gpr[4]);
    const bool second=rumble_two_players() && seat!=rumble_duke();   // not the Duke this port's own hooks follow
    if(fn==0x8001e840u) switch(ra) {
    case 0x8004f844u: case 0x8004fb7cu: case 0x8004fbd8u: case 0x8004fc3cu: case 0x8004fc64u: case 0x8004fc78u: {
        const uint32_t shooter=cpu->gpr[17];   // s1, the character firing
        if(shooter<0x80010000u || shooter>0x801ff000u) return;
        // The Gatling's one address (0x3b9) becomes 27-29 when upgraded: s2.
        const unsigned held=psx_mod_read_byte(shooter+0x3b9),used=cpu->gpr[18];
        rumble_shot(seat,ra!=0x8004f844u && used>=27 && used<=29 ? used : held);
        return;
    }
    case 0x80058b8cu: if(second) rumble_bed(RumbleBed::beam,seat);return;   // Duke's own: rumble_tick
    case 0x80053820u: case 0x8005387cu: case 0x800538a0u: rumble_play(Rumble::bump,seat);return;
    case 0x80054d7cu: rumble_play(Rumble::land_hard,seat);return;
    case 0x80054e1cu: rumble_play(a1>3 ? Rumble::land_firm : Rumble::land_soft,seat);return;
    case 0x80054e38u: case 0x80054e54u: rumble_play(Rumble::roll,seat);return;
    case 0x800a42c4u: if(second) rumble_play(Rumble::hurt,seat,.7f);return; // Duke's own: rumble_hit
    case 0x800a43bcu: if(second) rumble_play(Rumble::hurt_blast,seat,.8f);return;
    default: rumble_play(Rumble::grab,seat);return;   // catches, ledges and wall contacts in the air
    }
    if(fn==0x8001e97cu) {
        if(ra==0x80028d20u) {   // the camera's shake; Duke's own blasts: rumble_blast
            if(second) rumble_bed(RumbleBed::quake,seat,std::min(1.0f,(a1&0xff)/160.0f));
            return;
        }
        if(second && ra==0x800a43e4u) {rumble_play(Rumble::freeze,seat);return;}
        if(second && (ra==0x800a4440u || ra==0x800a44e8u)) {rumble_play(Rumble::hurt,seat,.6f);return;}
        // A level's own rumble (MINER 69ER's tremor rooms), unless EARTHQUAKES has it.
        if(ra>=0x800ca968u && quake_left<=0) rumble_bed(RumbleBed::tremor,seat,std::min(1.0f,(a1&0xff)/100.0f));
    }
}
// A blast at a guest position. Nearer is stronger and longer.
static void rumble_blast(uint32_t at,float size,double reach=8000) {
    if(!rumble_ready() || at<0x80000000u || at>0x801ffff0u) return;
    double d2=0;
    for(int i=0;i<3;++i) {const double d=(double)(int32_t)psx_mod_read_word(at+4*i)-(int32_t)psx_mod_read_word(player+4+4*i);d2+=d*d;}
    const float k=size*rumble_falloff(std::sqrt(d2),1000,reach);
    if(k>.06f) rumble_play(Rumble::explosion,rumble_duke(),k,.6f+.4f*k);
}
// The blasts' sound calls (note 370 D39F) and shake requests.
static void rumble_sound(CPUState* cpu) {
    switch(cpu->gpr[31]) {
    case 0x80070418u: rumble_blast(cpu->gpr[5],.90f);break;                    // rockets, grenades
    case 0x800708e4u: case 0x80070858u: rumble_blast(cpu->gpr[5],.95f);break;   // pipe bombs, Holy Hand Grenade
    case 0x80071044u: case 0x80070ff8u: rumble_blast(cpu->gpr[5],1);break;      // dynamite
    case 0x8006413cu: rumble_blast(cpu->gpr[5],.35f,3000);break;               // a body bursts
    }
}
static void rumble_shake(CPUState* cpu) {
    const uint32_t ra=cpu->gpr[31];
    if(ra==0x800973e0u || ra==0x80064170u) {rumble_blast(cpu->gpr[5],1);return;}   // barrel, explosive vest
    if(ra>=0x800ca968u && rumble_ready()) if(const QuakeOverlaySource* s=earthquake_overlay_source(ra)) {
        if(s->boss) rumble_play(Rumble::stomp,rumble_duke());
        else rumble_blast(cpu->gpr[5],1);
    }
}
// A hit on Duke, judged by what it took, as the damage flash is. The answer is
// read at the first frame that shows it, so the pad does not wait for the next
// player update (33-50 ms).
struct RumbleHurt {bool on=false,gate=false,frozen=false,played=false;unsigned type=0;int health=0,armour=0,taken=0;uint64_t loads=0;};
static PSX_RL_OBJ RumbleHurt rumble_hurt_now;
PSX_RL_COPY(rumble_hurt_now)
static void rumble_hurt_check(bool done) {
    RumbleHurt& h=rumble_hurt_now;
    if(!h.on) return;
    if(h.loads!=psx_mod_savestate_loads()) {h={};return;}
    const int health=(int16_t)psx_mod_read_half(player+0x32),armour=(int16_t)psx_mod_read_half(player+0x234);
    const int lost=std::max(0,h.health-health)+(h.gate?std::max(0,h.armour-armour):0);
    const unsigned seat=rumble_duke();
    if(h.type==7) {
        if(h.gate && !h.frozen && (psx_mod_read_word(player)&0x20000)) {rumble_play(Rumble::freeze,seat);h={};}
    } else if(lost>h.taken && health>0) {   // the death effect takes a fatal one
        h.taken=lost;
        if(h.type==12) rumble_play(Rumble::gas,seat);
        else {
            const RumbleHit size=rumble_hit_size(lost);
            const bool blast=h.type==4 || h.type==13 || h.type==16;
            rumble_play(blast?Rumble::hurt_blast:Rumble::hurt,seat,size.gain,size.stretch);
        }
    }
    if(done) h={};
}
static void rumble_damage_entry(CPUState* cpu) {
    if(cpu->gpr[4]!=player || !input_modernized()) return;
    rumble_hurt_check(true);
    if(!player_identity_ready()) return;
    RumbleHurt& h=rumble_hurt_now;
    h.on=true;h.taken=0;h.type=cpu->gpr[7];h.gate=damage_gate_open();h.loads=psx_mod_savestate_loads();
    h.health=(int16_t)psx_mod_read_half(player+0x32);h.armour=(int16_t)psx_mod_read_half(player+0x234);
    h.frozen=(psx_mod_read_word(player)&0x20000)!=0;
}
// Pickups that were taken (the same calls pickup_flash.inc reads).
static void rumble_pickup(CPUState* cpu,bool power_up) {
    static uint64_t last=~0ull;
    const uint32_t object=cpu->gpr[19];
    if(cpu->gpr[17]!=player || cpu->gpr[16]!=1 || object<0x80010000u || object>0x801fffa0u || last==pickup_calls || !rumble_ready()) return;
    last=pickup_calls;
    rumble_play(power_up?Rumble::power_up:pickup_is_weapon(psx_mod_read_half(object+0x2c))?Rumble::weapon_item:Rumble::item,rumble_duke());
}
// Every game update of Duke (0x800412a4).
static constexpr int rumble_low_health=2000;   // of 10000
static double rumble_beat_at;static int rumble_beats,rumble_beat_health;
static void rumble_tick() {
    if(!rumble_ready()) return;
    rumble_hurt_check(true);
    const unsigned seat=rumble_duke();const double now=input_clock_ms();
    // The Flamethrower and the Energy Weapon: a hum while the stream runs (0x800).
    static bool streamed=false;
    const unsigned weapon=psx_mod_read_byte(player+0x3b9);
    const bool stream=(psx_mod_read_word(player+0x224)&0x800) && psx_mod_read_byte(player+0x3b8)==2 && (weapon==9 || weapon==10 || weapon==27);
    if(stream) {if(!streamed) rumble_play(Rumble::ignite,seat);rumble_bed(weapon==10?RumbleBed::beam:RumbleBed::flame,seat);}
    streamed=stream;
    // The jetpack: a kick as it lights, then as little as tells hover from climb.
    static bool flew=false;
    const bool flying=jetpack_flying_early();
    if(flying) {
        const auto& f=input_snapshot(Context::Gameplay);
        if(!flew) rumble_play(Rumble::jet_start,seat);
        const bool climb=f.held[jump] && !f.held[crouch],move=f.move_x || f.move_y;
        rumble_bed(climb?RumbleBed::jet_climb:move?RumbleBed::jet_move:RumbleBed::jet_hover,seat);
    }
    flew=flying;
    static bool frozen=false;
    const bool ice=(psx_mod_read_word(player)&0x20000)!=0;
    if(frozen && !ice) rumble_play(Rumble::thaw,seat);
    frozen=ice;
    // Earthquakes: map-wide, in surges. A tremor room is a longer, lower one.
    if(quake_left>0) rumble_bed(earthquake_tremor_held()?RumbleBed::tremor:RumbleBed::quake,seat);
    // Low health: a heartbeat, only when nothing else is going on, and only
    // for a while: ten beats after each hit, then it leaves the hand alone.
    const int health=(int16_t)psx_mod_read_half(player+0x32);
    if(health<=0 || health>rumble_low_health) {rumble_beats=0;rumble_beat_health=0;}
    else {
        if(health<rumble_beat_health || !rumble_beat_health) rumble_beats=10;
        rumble_beat_health=health;
        const double period=health<=rumble_low_health/2 ? 850 : 1100;
        if(rumble_beats>0 && now-rumble_beat_at>=period && rumble_quiet_ms(seat)>1500) {--rumble_beats;rumble_beat_at=now;rumble_play(Rumble::heartbeat,seat);}
    }
}
// Asked once a frame before the motors are set (rumble.cpp).
bool rumble_context(unsigned seat) {
    static uint64_t loads=~0ull;static int health=0;
    const bool play=gameplay_context();
    if(loads!=psx_mod_savestate_loads()) {   // a load starts silent
        loads=psx_mod_savestate_loads();health=0;rumble_hurt_now={};rumble_beats=0;rumble_beat_health=0;rumble_stop();
    }
    if(!play || !player_identity_ready()) {health=0;return play;}
    if(seat!=rumble_duke()) return play;
    rumble_hurt_check(false);
    const int now=(int16_t)psx_mod_read_half(player+0x32);
    if(health>0 && now<=0) rumble_play(Rumble::death,seat);
    health=now;
    return play;
}
