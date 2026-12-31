// D45: MINER 69ER's drill pit, the events (documentation/666-d45-drill-pit.md;
// the lamps: drill_pit.inc; the glows: prop_lights.cpp drill_glows).
// Included by modern_controls.cpp after
// blast_audio.inc (kick_call). Modernized only; the game's state is not
// changed (its own effects and sounds are started, as its routines start them).
//
// - Arrival: as Duke comes out onto the ledge, a charge goes off high on the
//   pit's east wall: the game's explosion fire and sparks, its blast sounds
//   pitched down, the level's own boom D007 under them, a flash lighting the pit,
//   grit shaking down; the column's red beacon comes on and the cutter
//   flares. Once a level (and again after a load).
// - Surges: every 20-32 s while Duke is in the pit, the cutter bites harder:
//   its light flares, sparks fly at the cutter lobes, the level's mechanical
//   loop 1013 grinds at the cutter (stopped with the game's own stop when the
//   surge ends), the beacon turns for a few seconds.
// Every sound is the game's own, from the level's bank, started with its
// positional sound routine (the effects volume, Duke's distance).
// - Always while Duke is near: the game's sparks at the lobes' contact with
//   the rock, a burst every few tics.
// "drill blast" and "drill surge" start them by hand.
static constexpr uint32_t drill_fx_spawn=0x8009cd74u,drill_fx_fire_timing=0x800c57b4u;   // effect type 5: the dynamite's fire
static constexpr uint32_t drill_spark_burst=0x8006d594u,drill_sound_pitched=0x8006b73cu;
static constexpr uint32_t drill_sound_stop=0x8006af44u;   // stops a sound by its handle (as the Gatling's loop, D08Z8)
static constexpr uint32_t drill_boom_id=0xd007u,drill_grind_id=0x1013u;
static constexpr double drill_hz=30;   // player updates a second
static PSX_RL_OBJ struct DrillRun {
    uint32_t loads=~0u,level=~0u,setups=~0u,tick=0;
    uint32_t blast_at=0,surge_at=0,next_surge=0,next_spark=0;bool blasted=false,surging=false,blasting=false;
    float alarm_until=0;uint32_t alarm_end=0;
    uint32_t scratch=0;uint32_t rng=0x9e3779b9u;
    uint32_t grind=0;   // the surge's 1013 loop: the game's sound handle while it plays
    unsigned blasts=0,surges=0,sparks=0,calls_failed=0;
    int request=0;   // console: 1 blast, 2 surge
} drill_run;
PSX_RL_COPY(drill_run)
static float drill_rand() {drill_run.rng=drill_run.rng*1664525u+1013904223u;return (float)(drill_run.rng>>8)/16777216.0f;}
static bool drill_events_on() {return input_modernized() && drill_part("events") && drill_fx.on.load(std::memory_order_relaxed) && drill_fx.found.load(std::memory_order_relaxed) && drill.pit>=0;}
// A guest call with a world point (and a color) in our scratch block.
static bool drill_call_at(CPUState* cpu,uint32_t routine,uint32_t a0,const double p[3],uint32_t a2,uint32_t a3,uint32_t* result=nullptr) {
    if(!drill_run.scratch) drill_run.scratch=psx_mod_alloc_guest_memory(32,16);
    if(!drill_run.scratch) return false;
    const uint32_t pos=drill_run.scratch,rgb=drill_run.scratch+16;
    for(int k=0;k<3;++k) psx_mod_write_word(pos+4*k,(uint32_t)(int32_t)std::lround(p[k]));
    psx_mod_write_word(pos+12,0);
    psx_mod_write_word(rgb,0x0000ffffu);   // the dynamite fire's color (r ff, g ff, b 0)
    bool ok=false;
    if(routine==drill_fx_spawn) ok=kick_call(cpu,routine,{a0,drill_fx_fire_timing,pos,rgb,0,0});
    else if(routine==drill_spark_burst) ok=kick_call(cpu,routine,{a0,pos,a2,0,0,0});
    else ok=kick_call(cpu,routine,{a0,pos,a2,a3,0,0},nullptr,result);
    if(!ok) ++drill_run.calls_failed;
    return ok;
}
static double drill_duke_dist2(const double p[3]) {
    double d=0;for(int k=0;k<3;++k) {const double v=(int32_t)psx_mod_read_word(player+4+4*k)-p[k];d+=v*v;}
    return d;
}
// Duke on the ledge or the pit's floor: in the pit room, or just outside its
// north wall (the ledge's approach) within the room's width.
static bool drill_duke_at_pit(bool approach) {
    if((int)psx_mod_read_byte(player+0x2e)==drill.pit) return true;
    if(!approach) return false;
    const double x=(int32_t)psx_mod_read_word(player+4),z=(int32_t)psx_mod_read_word(player+12);
    return x>drill.room_lo[0] && x<drill.room_hi[0] && z>=drill.room_hi[2] && z<drill.room_hi[2]+1536;
}
static void drill_blast(CPUState* cpu) {
    ++drill_run.blasts;drill_run.blasting=true;drill_run.blast_at=drill_run.tick;
    const double* b=drill.blast;
    // The fire: three of the game's explosions along the charge, a few tics apart (below).
    drill_call_at(cpu,drill_fx_spawn,5,b,0,0);
    for(int i=0;i<4;++i) {const double s[3]={b[0]-200,b[1]+(drill_rand()-0.5)*900,b[2]+(drill_rand()-0.5)*1400};drill_call_at(cpu,drill_spark_burst,6,s,0xff,0);}
    // The game's blasts, pitched down, then the boom under them.
    drill_call_at(cpu,drill_sound_pitched,0x6001,b,0x800,(uint32_t)-5);
    drill_call_at(cpu,drill_sound_pitched,0x6002,b,0x800,(uint32_t)-3);
    drill_call_at(cpu,drill_sound_pitched,drill_boom_id,b,0x800,0);
    if(earthquake_enabled()) earthquake_start(40,"drill blast");
    drill_run.alarm_end=drill_run.tick+(uint32_t)(11*drill_hz);
    if(std::getenv("DNTTK_DRILL_TRACE")) std::fprintf(stderr,"[TTK drill] blast %u at %.0f %.0f %.0f (tick %u, duke room %u)\n",drill_run.blasts,b[0],b[1],b[2],drill_run.tick,psx_mod_read_byte(player+0x2e));
}
// The surge's loop: stopped only while the game still holds it (its node in
// the sound list with our id; a level change or a load frees it on its own).
static void drill_grind_stop(CPUState* cpu) {
    const uint32_t h=drill_run.grind;drill_run.grind=0;
    if(!h) return;
    const uint32_t node=0x80000000u|(h&0xffffffu);
    if(node<0x80010000u || node>0x801fff80u || psx_mod_read_word(node+0x5c)!=drill_grind_id || !psx_mod_read_half(node+8)) return;
    if(!kick_call(cpu,drill_sound_stop,{h,0,0,0,0,0})) ++drill_run.calls_failed;
}
static void drill_surge(CPUState* cpu) {
    ++drill_run.surges;drill_run.surging=true;drill_run.surge_at=drill_run.tick;
    const double* h=drill.head_p;
    drill_grind_stop(cpu);
    uint32_t handle=0;
    if(drill_call_at(cpu,drill_sound_pitched,drill_grind_id,h,0x800,0,&handle)) drill_run.grind=handle;
    drill_run.alarm_end=std::max(drill_run.alarm_end,drill_run.tick+(uint32_t)(4.5*drill_hz));
    if(std::getenv("DNTTK_DRILL_TRACE")) std::fprintf(stderr,"[TTK drill] surge %u (tick %u)\n",drill_run.surges,drill_run.tick);
}
// The approach ambience (drill_ambience.cpp, the user's mix). Its sounds come
// from the owned disc's banks (the SOUND TEST's reader), decoded once, at
// their default pitch (note + 4) * 23 as the mixer page plays them.
static bool drill_ambience_load() {
    static bool tried=false;
    if(tried) return drill_ambience_ready();
    tried=true;
    const uint64_t t0=SDL_GetTicksNS();
    const auto& bank=ttk::sound_test::disc_bank_sounds();
    unsigned found=0;
    for(const ttk::DrillAmbienceSource& src:ttk::drill_ambience_sources()) {
        const ttk::sound_test::BankSound* pick=nullptr;
        for(const auto& b:bank) if(b.id==src.id && (b.levels>>src.level&1u)) {pick=&b;break;}
        if(!pick) for(const auto& b:bank) if(b.id==src.id) {pick=&b;break;}
        if(!pick) {std::fprintf(stderr,"[TTK drill] ambience: sound 0x%x not on the disc\n",src.id);continue;}
        size_t loop_start=0;bool loops=false;
        std::vector<float> pcm=ttk::drill_ambience_decode(pick->blocks.data(),pick->blocks.size(),loop_start,loops);
        ttk::drill_ambience_sound(src.id,std::move(pcm),loop_start,loops,(pick->note+4)*23/4096.0);
        ++found;
    }
    std::fprintf(stderr,"[TTK drill] ambience: %u of %zu sounds from the disc in %.0f ms\n",found,ttk::drill_ambience_sources().size(),(SDL_GetTicksNS()-t0)/1e6);
    return drill_ambience_ready();
}
// The scenes by where Duke is: the landmark scene grows over the last 4500
// units to the user's landmark in room 34; the corridor (35), the ledge room
// (36) and the pit (38) hold theirs; after the chute (room 11, the secret room
// 64 and the tunnel 28) the last scene fades along the tunnel to nothing at z
// 3072, before the tremor ends at z 2048 (earthquake.inc). The mixer crossfades.
static void drill_ambience_weights(float (&w)[ttk::drill_scenes]) {
    for(float& x:w) x=0;
    const double x=(int32_t)psx_mod_read_word(player+4),z=(int32_t)psx_mod_read_word(player+12);
    switch((int8_t)psx_mod_read_byte(player+0x2e)) {
    case 34: {
        const double d=std::hypot(x-(-32234),z-35375);
        const float t=(float)std::clamp((5500-d)/4500,0.0,1.0);
        w[ttk::drill_scene_landmark]=t*t*(3-2*t);break;
    }
    case 35: w[ttk::drill_scene_corridor]=1;break;
    case 36: w[ttk::drill_scene_ledge]=1;break;
    case 38: w[ttk::drill_scene_pit]=1;break;
    case 11: case 64: w[ttk::drill_scene_after]=1;break;
    case 28: w[ttk::drill_scene_after]=(float)std::clamp((z-3072)/(13312.0-3072),0.0,1.0);break;
    }
}
// The game's own drill hum (0xD000, the level's positional sound at the
// drill, heard faintly across the whole level) gives way to the mix, whose
// scenes carry the drill: silenced in the level while the ambience runs, so
// the drill fades in on the approach and is gone after the tunnel. Its node's
// volume (+0x6a, what the sound update ramps the voice to) is scaled by 1 - k
// and given back when the ambience is off (lamp drill off, Vanilla). A value
// the game rewrote becomes the new base; a load or a new level forgets the node.
static struct DrillHum {uint32_t node=0,loads=~0u,level=~0u;uint16_t base=0,written=0;} drill_hum;
static void drill_hum_duck(float k) {
    DrillHum& h=drill_hum;
    if(h.loads!=psx_mod_savestate_loads() || h.level!=level_lamps_level) {h=DrillHum{};h.loads=psx_mod_savestate_loads();h.level=level_lamps_level;}
    auto live=[](uint32_t n){return n>=0x80010000u && n<=0x801fff80u && psx_mod_read_word(n+0x5c)==0xd000u && psx_mod_read_half(n+8);};
    if(h.node && !live(h.node)) h.node=0;
    if(k<=0) {
        if(h.node && psx_mod_read_half(h.node+0x6a)==h.written) psx_mod_write_half(h.node+0x6a,h.base);
        h.node=0;return;
    }
    if(!h.node) {
        for(uint32_t node=psx_mod_read_word(0x800da5b8),n=0;node && n<64;++n) {
            if(node<0x80010000u || node>0x801fff80u) break;
            if(live(node)) {h.node=node;h.base=psx_mod_read_half(node+0x6a);h.written=h.base;break;}
            const uint32_t next=psx_mod_read_word(node);
            if(next==node) break;
            node=next;
        }
        if(!h.node) return;
    }
    const uint16_t now=psx_mod_read_half(h.node+0x6a);
    if(now!=h.written) h.base=now;
    h.written=(uint16_t)std::lround(h.base*(1.0f-std::min(k,1.0f)));
    psx_mod_write_half(h.node+0x6a,h.written);
}
static void drill_ambience_tick() {
    float w[ttk::drill_scenes]={};
    const bool on=input_modernized() && drill_part("ambience") && drill_fx.on.load(std::memory_order_relaxed) && drill_fx.found.load(std::memory_order_relaxed) && drill.pit>=0;
    if(on && drill_ambience_load()) drill_ambience_weights(w);
    ttk::drill_ambience_target(w);
    drill_hum_duck(on && drill_ambience_ready()?1.0f:0.0f);
    static const bool trace=std::getenv("DNTTK_DRILL_TRACE")!=nullptr;static unsigned n=0;
    if(trace && on && ++n%30==0) std::fprintf(stderr,"[TTK drill] ambience room %d targets %.2f %.2f %.2f %.2f %.2f level %.2f\n",(int8_t)psx_mod_read_byte(player+0x2e),w[0],w[1],w[2],w[3],w[4],ttk::drill_ambience_level());
}
// The player update (Duke's call), game thread.
static void drill_tick(CPUState* cpu) {
    drill_ambience_tick();
    if(!drill_events_on()) {
        if(drill_run.grind) drill_grind_stop(cpu);
        drill_fx.heat.store(1);drill_fx.surge.store(0);drill_fx.alarm.store(0);drill_fx.flash.store(0);drill_fx.grit.store(0);
        return;
    }
    DrillRun& r=drill_run;
    if(r.loads!=psx_mod_savestate_loads() || r.level!=level_lamps_level || r.setups!=level_setups) {
        // A load, a new level or the same one restarted (D45C): the arrival may play again; nothing in flight.
        r.loads=psx_mod_savestate_loads();r.level=level_lamps_level;r.setups=level_setups;
        r.blasted=r.surging=r.blasting=false;r.alarm_end=0;r.next_surge=0;r.grind=0;
    }
    ++r.tick;
    const bool here=drill_duke_at_pit(false);
    // Arrival.
    static const bool no_arrival=std::getenv("DNTTK_DRILL_NO_ARRIVAL")!=nullptr;   // developer A/B
    if(r.request==1 || (!r.blasted && !no_arrival && drill_duke_at_pit(true))) {
        r.blasted=true;r.request=0;
        drill_blast(cpu);
        r.next_surge=r.tick+(uint32_t)(24*drill_hz);
    }
    if(r.request==2) {r.request=0;drill_surge(cpu);}
    else if(here && r.next_surge && r.tick>=r.next_surge && !r.surging) {
        drill_surge(cpu);
        r.next_surge=r.tick+(uint32_t)((20+12*drill_rand())*drill_hz);
    }
    if(here && !r.next_surge) r.next_surge=r.tick+(uint32_t)(20*drill_hz);
    // The blast's follow-up fire (two more explosions along the charge).
    float flash=0;
    if(r.blasting) {
        const uint32_t t=r.tick-r.blast_at;
        if(t==3 || t==7) {const double s[3]={drill.blast[0],drill.blast[1]+(t==3?-500:600),drill.blast[2]+(t==3?900:-1100)};drill_call_at(cpu,drill_fx_spawn,5,s,0,0);}
        flash=t<2?1.0f:std::exp(-(float)(t-2)/(0.55f*(float)drill_hz))*(0.85f+0.15f*drill_rand());
        if(t>4*drill_hz) {r.blasting=false;flash=0;}
    }
    // The surge's swell (2.7 s), sparks flying at the lobes meanwhile.
    float surge=0;
    if(r.surging) {
        const float u=(float)(r.tick-r.surge_at)/(2.7f*(float)drill_hz);
        surge=u<1?std::pow(std::sin(3.14159f*u),1.2f):0;
        if(u>=1) {r.surging=false;drill_grind_stop(cpu);}
    }
    if(r.blasting) {const float u=(float)(r.tick-r.blast_at)/(float)drill_hz;if(u>0.4f && u<3.4f) surge=std::max(surge,std::sin(3.14159f*(u-0.4f)/3.0f)*0.8f);}
    // The contact sparks: a burst at one lobe every few tics while Duke is near
    // (faster in a surge).
    if(!drill.lobes.empty() && drill_duke_dist2(drill.head_p)<16000.0*16000.0 && r.tick>=r.next_spark) {
        const uint32_t o=drill.lobes[(size_t)(drill_rand()*drill.lobes.size())%drill.lobes.size()];
        double p[3];for(int k=0;k<3;++k) p[k]=(int32_t)psx_mod_read_word(o+4+4*k);
        // Out from the head on the floor, at the lobe's outer edge.
        double dx=p[0]-drill.head_p[0],dz=p[2]-drill.head_p[2];const double l=std::sqrt(dx*dx+dz*dz);
        if(l>1) {dx/=l;dz/=l;}
        const double edge=900+700*drill_rand();
        const double s[3]={p[0]+dx*edge,p[1]+950,p[2]+dz*edge};
        if(drill_call_at(cpu,drill_spark_burst,6,s,0xff,0)) ++r.sparks;
        r.next_spark=r.tick+(surge>0.3f?1:3+(uint32_t)(drill_rand()*4));
    }
    // The live levels the lamps and glows read.
    const bool alarm_on=r.tick<r.alarm_end;
    const float a_was=drill_fx.alarm.load(std::memory_order_relaxed);
    drill_fx.alarm.store(alarm_on?std::min(1.0f,a_was+0.15f):std::max(0.0f,a_was-0.05f));
    drill_fx.alarm_phase.store(std::fmod(drill_fx.alarm_phase.load(std::memory_order_relaxed)+(float)(2*3.14159265/(1.1*drill_hz)),6.2831853f));
    drill_fx.flash.store(flash);drill_fx.surge.store(surge);
    drill_fx.heat.store(1.0f+0.8f*surge+0.4f*flash);
    float grit=std::max(surge*0.7f,r.blasting?std::exp(-(float)(r.tick-r.blast_at)/(2.5f*(float)drill_hz)):0.0f);
    drill_fx.grit.store(grit);
    if(static const bool trace=std::getenv("DNTTK_DRILL_TRACE")!=nullptr;trace && (alarm_on || surge>0 || flash>0) && r.tick%15==0)
        std::fprintf(stderr,"[TTK drill] %.2f s tick %u alarm %.2f surge %.2f flash %.2f heat %.2f grit %.2f\n",SDL_GetTicks()/1000.0,r.tick,drill_fx.alarm.load(),surge,flash,drill_fx.heat.load(),grit);
}
// "lamp drill" (state), "lamp drill off|on", "lamp drill blast|surge" (game
// thread; the next player update starts an event).
static void drill_console(const char* rest) {
    while(*rest==' ') ++rest;
    if(std::strcmp(rest,"blast") && std::strcmp(rest,"surge")) {drill_console_lamps(rest);return;}
    auto say=[](const char* t){level_lamp_notice("%s",t);};
    if(!drill_events_on()) {say("Drill pit: none in this level (or off)");return;}
    drill_run.request=rest[0]=='b'?1:2;
    char b[160];std::snprintf(b,sizeof b,"Drill pit: %s queued (blasts %u, surges %u, spark bursts %u, failed calls %u)",rest,drill_run.blasts,drill_run.surges,drill_run.sparks,drill_run.calls_failed);
    say(b);
}
