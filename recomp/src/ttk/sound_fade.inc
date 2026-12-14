// D73: fading game sounds out (Modernized). A sound fades by the game's own
// volume: the sound system keeps its playing sounds in a list (head
// 0x800da5b8, node +0 next; D41U note 473): +8 state (0 free), +0x5c id
// (bank << 12 | index), +0x6a the volume the sound update ramps the SPU
// voice to (a copy of the sound table's, which nothing else rewrites while
// the sound plays but our D41U blast merge). A fade scales each node's
// volume down from the value it had (its base) to silence over the fade's
// time, in game time (the frame step 0x800d21fc, 300 a second, so pause
// holds a fade), and keeps it at 0 until the sound ends or the fade is
// cleared. A volume something else rewrote meanwhile becomes the new base.
// Music (the CD stream) and Duke's spoken lines (streamed) are not sounds of
// this list and never fade.
//
// Two kinds, usable from any feature (level design included):
// - sound_fade_all(delay, length): every sound, those playing and those that
//   start later, after delay ms at full volume. Held until sound_fade_clear
//   or the next level (a level change or a savestate load clears it).
//   The level-end vista (D20L) uses it: the level's sounds (an elevator's
//   crank, gunfire) carry on a moment, then fade.
// - sound_fade_id(id, length): the sounds of one id playing now (a looping
//   machine whose job is done), over length ms; new ones of that id play.
// Console (developer): sfx list (the sounds playing, with their ids),
// sfx fade all|ID [MS], sfx fade off.
// The SPU voices themselves (second D20L playtest): DUKE HILL's lift runs a
// looping voice keyed outside the list, which the list fade never reached.
// A whole fade also takes the voices sounding when it starts (envelope
// 0x1F801C0C above 0): their fixed volumes (0x1F801C00/02, bit 15 clear) are
// scaled with the same gain, a value the game rewrote becoming the new base.
// A voice the game reuses for another sound (its start address 0x1F801C06
// changes) leaves the fade; voices keyed later are left alone (the list fade
// takes the game's own later sounds). Cleared, they stay silent: the game
// sets a voice's volume whenever it keys a sound, and a loop still keyed
// must not come back over the loading screen.
struct SoundFadeVoice {bool on=false;uint16_t start=0,base[2]={},written[2]={};};
static SoundFadeVoice sound_fade_voices[24];
static bool sound_fade_voices_taken=false;
static constexpr uint32_t spu_voice=0x1F801C00u;
static void sound_fade_voices_reset(bool restore) {
    for(int v=0;v<24;++v) {
        SoundFadeVoice& x=sound_fade_voices[v];
        if(restore && x.on && psx_mod_read_half(spu_voice+16u*v+6)==x.start)
            for(int c=0;c<2;++c) if(psx_mod_read_half(spu_voice+16u*v+2u*c)==x.written[c]) psx_mod_write_half(spu_voice+16u*v+2u*c,x.base[c]);
        x=SoundFadeVoice{};
    }
    sound_fade_voices_taken=false;
}
static void sound_fade_voices_tick(double gain) {
    if(!sound_fade_voices_taken) {
        sound_fade_voices_taken=true;
        for(int v=0;v<24;++v) {
            SoundFadeVoice& x=sound_fade_voices[v];x=SoundFadeVoice{};
            if(!psx_mod_read_half(spu_voice+16u*v+0xc)) continue;   // silent envelope
            x.on=true;x.start=psx_mod_read_half(spu_voice+16u*v+6);
            for(int c=0;c<2;++c) x.base[c]=x.written[c]=psx_mod_read_half(spu_voice+16u*v+2u*c);
        }
    }
    for(int v=0;v<24;++v) {
        SoundFadeVoice& x=sound_fade_voices[v];
        if(!x.on) continue;
        if(psx_mod_read_half(spu_voice+16u*v+6)!=x.start) {x.on=false;continue;}   // another sound now
        for(int c=0;c<2;++c) {
            const uint32_t reg=spu_voice+16u*v+2u*c;
            const uint16_t now=psx_mod_read_half(reg);
            if(now!=x.written[c]) x.base[c]=now;
            if(x.base[c]&0x8000) continue;   // a sweep: the game's own ramp
            const int level=int(int16_t(uint16_t(x.base[c]<<1)))>>1;   // 15-bit signed
            const uint16_t want=uint16_t(int(std::lround(level*gain))&0x7fff);
            if(want!=now) psx_mod_write_half(reg,want);
            x.written[c]=want;
        }
    }
}
struct SoundFadeNode {uint32_t node,id;uint16_t base,written;bool by_id;double id_left,id_len;};
static std::mutex sound_fade_mutex;
static std::vector<SoundFadeNode> sound_fade_nodes;
struct SoundFadeAll {bool on=false;double delay=0,left=0,len=0;int level=-1;uint32_t loads=0;};
static SoundFadeAll sound_fade_whole;
struct SoundFadeAsk {uint32_t id;double len;};
static std::vector<SoundFadeAsk> sound_fade_asks;
static uint64_t sound_fade_scaled=0,sound_fade_started=0;
static constexpr uint32_t sound_fade_list=0x800da5b8;
static bool sound_fade_running() {return psx_mod_read_word(0x800c39b4)==7;}   // the sound system is up (D41U)
template<class F> static void sound_fade_walk(F f) {
    if(!sound_fade_running()) return;
    for(uint32_t node=psx_mod_read_word(sound_fade_list),n=0;node && n<64;++n) {
        if(node<0x80010000u || node>0x801fff80u || (node&3)) break;
        if(psx_mod_read_half(node+8)) f(node);
        const uint32_t next=psx_mod_read_word(node);
        if(next==node) break;
        node=next;
    }
}
void sound_fade_all(double delay_ms,double length_ms) {
    std::lock_guard<std::mutex> lock(sound_fade_mutex);
    sound_fade_whole.on=true;sound_fade_voices_taken=false;sound_fade_whole.delay=std::max(0.0,delay_ms);
    sound_fade_whole.len=sound_fade_whole.left=std::max(1.0,length_ms);
    sound_fade_whole.level=-1;sound_fade_whole.loads=psx_mod_savestate_loads();
    ++sound_fade_started;
}
void sound_fade_id(uint32_t id,double length_ms) {
    std::lock_guard<std::mutex> lock(sound_fade_mutex);
    sound_fade_asks.push_back({id,std::max(1.0,length_ms)});++sound_fade_started;
}
// Every fade ends; the sounds still playing go back to their own volumes.
static void sound_fade_restore() {
    for(const SoundFadeNode& s:sound_fade_nodes)
        if(psx_mod_read_half(s.node+8) && psx_mod_read_word(s.node+0x5c)==s.id && psx_mod_read_half(s.node+0x6a)==s.written)
            psx_mod_write_half(s.node+0x6a,s.base);
    sound_fade_nodes.clear();
}
// restore_voices: the SPU voices faded go back too (vista mode leaving, the
// level going on); otherwise they stay silent.
void sound_fade_clear(bool restore_voices) {
    std::lock_guard<std::mutex> lock(sound_fade_mutex);
    if(sound_fade_running()) sound_fade_restore(); else sound_fade_nodes.clear();
    sound_fade_voices_reset(restore_voices && sound_fade_running());   // otherwise left silent: a loop still keyed would blare over the loading (the game sets a voice's volume as it keys a sound)
    sound_fade_whole=SoundFadeAll{};sound_fade_asks.clear();
}
// Each gameplay composition (game_menu_frame, game thread): the player
// update does not run during a level's exit.
void sound_fade_tick() {
    std::lock_guard<std::mutex> lock(sound_fade_mutex);
    if(!input_modernized()) {sound_fade_nodes.clear();sound_fade_whole=SoundFadeAll{};sound_fade_asks.clear();return;}
    const int level=(int)psx_mod_read_word(0x800be570u);
    if(sound_fade_whole.on) {
        if(sound_fade_whole.level<0) sound_fade_whole.level=level;
        if(level!=sound_fade_whole.level || psx_mod_savestate_loads()!=sound_fade_whole.loads) {
            sound_fade_whole=SoundFadeAll{};sound_fade_nodes.clear();   // the next level: its own sounds
            sound_fade_voices_reset(false);
        }
    }
    const double step=psx_mod_read_word(0x800d21fc)/0.3;   // ms of game time
    if(step<=0 && sound_fade_asks.empty()) return;
    // New id fades take the nodes of that id playing now.
    for(const SoundFadeAsk& a:sound_fade_asks) sound_fade_walk([&](uint32_t node) {
        if(psx_mod_read_word(node+0x5c)!=a.id) return;
        for(SoundFadeNode& s:sound_fade_nodes) if(s.node==node) {s.by_id=true;s.id_left=s.id_len=a.len;return;}
        const uint16_t v=psx_mod_read_half(node+0x6a);
        sound_fade_nodes.push_back({node,a.id,v,v,true,a.len,a.len});
    });
    sound_fade_asks.clear();
    double whole=1.0;
    if(sound_fade_whole.on) {
        if(sound_fade_whole.delay>0) sound_fade_whole.delay=std::max(0.0,sound_fade_whole.delay-step);
        else sound_fade_whole.left=std::max(0.0,sound_fade_whole.left-step);
        whole=sound_fade_whole.left/sound_fade_whole.len;
        whole*=whole;   // a gentle start, quiet sooner (loudness is not linear)
    }
    // The nodes still playing as we left them; the rest are gone.
    std::vector<SoundFadeNode> kept;
    sound_fade_walk([&](uint32_t node) {
        const uint32_t id=psx_mod_read_word(node+0x5c);
        const uint16_t now=psx_mod_read_half(node+0x6a);
        SoundFadeNode* s=nullptr;
        for(SoundFadeNode& o:sound_fade_nodes) if(o.node==node && o.id==id) {s=&o;break;}
        SoundFadeNode n=s ? *s : SoundFadeNode{node,id,now,now,false,0,0};
        if(!s && !sound_fade_whole.on) return;
        if(now!=n.written) n.base=now;   // rewritten (a new sound in the node, D41U's merge)
        double g=whole;
        if(n.by_id) {n.id_left=std::max(0.0,n.id_left-step);const double k=n.id_left/n.id_len;g*=k*k;}
        n.written=(uint16_t)std::lround(n.base*g);
        if(n.written!=now) {psx_mod_write_half(node+0x6a,n.written);++sound_fade_scaled;}
        kept.push_back(n);
    });
    sound_fade_nodes.swap(kept);
    if(sound_fade_whole.on && sound_fade_running() && sound_fade_whole.delay<=0) sound_fade_voices_tick(whole);
}
static bool sound_fade_console(const char* line,void (*say)(const char*),bool& close) {
    close=false;
    if(!std::strcmp(line,"sfx list")) {
        int n=0;char text[96];
        sound_fade_walk([&](uint32_t node) {
            std::snprintf(text,sizeof text,"sound 0x%x  volume %u  at %d %d %d",psx_mod_read_word(node+0x5c),psx_mod_read_half(node+0x6a),
                          (int32_t)psx_mod_read_word(node+0x1c),(int32_t)psx_mod_read_word(node+0x20),(int32_t)psx_mod_read_word(node+0x24));
            say(text);++n;
        });
        if(!n) say("No sounds playing");
        return true;
    }
    if(std::strncmp(line,"sfx fade",8) || (line[8] && line[8]!=' ')) return false;
    if(!input_modernized()) {say("sfx fade: Modernized profile only");return true;}
    std::istringstream in(line+8);std::string what;double ms=2000;
    in>>what;
    if(what=="off") {sound_fade_clear();say("Sound fades off");return true;}
    if(!(in>>ms)) ms=2000;
    if(what=="all") {sound_fade_all(0,ms);say("Fading every sound");close=true;return true;}
    char* end=nullptr;const unsigned long id=std::strtoul(what.c_str(),&end,0);
    if(what.empty() || *end || id>0xfffff) {say("sfx fade all|ID [MS] | sfx fade off | sfx list");return true;}
    sound_fade_id((uint32_t)id,ms);
    char text[64];std::snprintf(text,sizeof text,"Fading sound 0x%lx over %.0f ms",id,ms);say(text);close=true;
    return true;
}
[[maybe_unused]] static const char* sound_fade_debug_json() {
    static char buffer[160];
    std::lock_guard<std::mutex> lock(sound_fade_mutex);
    std::snprintf(buffer,sizeof buffer,"{\"all\":%s,\"delay\":%.0f,\"left\":%.0f,\"nodes\":%u,\"scaled\":%llu,\"started\":%llu}",
                  sound_fade_whole.on?"true":"false",sound_fade_whole.delay,sound_fade_whole.left,(unsigned)sound_fade_nodes.size(),
                  (unsigned long long)sound_fade_scaled,(unsigned long long)sound_fade_started);
    return buffer;
}
