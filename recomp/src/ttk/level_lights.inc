// D41D: level light sources (documentation/428-d41d-level-lights.md).
//
// Time to Kill paints its lamps, signs and neon into vertex colors and has no
// light entities. Here each level can have a list of real lights ("lamps"),
// kept in a text file we author (recomp/assets/lights/levelNN.lights, like
// Duke-RT's LIGHTOVR or DarkPlaces' .rtlights) and drawn by the D41A per-pixel
// path on top of the painted light, so walls, props, enemies and Duke pick up
// the color of the neon they pass. Included by modern_controls.cpp after
// dynamic_lights.inc; Modernized Polymorph with DYNAMIC LIGHTS only.
//
// - Lamps: position, color, radius, strength and a style (steady, flicker,
//   pulse, candle, strobe, broken), animated at the game tick.
// - Per image: the nearest lamps to Duke (up to level_lamp_max) among those
//   whose rooms are shown (room gate below), so a lamp lights its walls seen
//   from the far end of a corridor too (D41E). A lamp fades only when nearer
//   lamps push it out of the budget: over level_lamp_fade before the first
//   lamp left out (level_lamp_cut_fade), so the swap never pops; and past
//   level_lamp_far, a safety limit beyond any view in the game.
// - Scan: the painted-light peaks of the level's rooms (room table
//   0x800da454, 88-byte rooms, origin +0, pieces +0x40 / count +0x32; piece =
//   world mesh: +0x14 vertex count, +0x1c 8-byte vertices, x/z grid byte <<
//   10, y byte << 7, RGB word) clustered into colored lamp candidates.
// - Editor: backtick console "lamp ..." (lamp_console_command). Edits apply at
//   once; "lamp save" writes the level's file.
// - D41D1 wave style: the game's own animated light. A world vertex whose
//   color-index byte has bit 4 is darkened by the light table entry its
//   color word's top byte (0-31, a phase) selects from the pointer at
//   ctx+0x68 (0x800d67a8), which steps one entry a game tick through a
//   64-entry wave (level 0: 3072 * |sin(pi k / 32)|, 0x800da350). A wave lamp
//   follows that same entry live: "wave:P:D" is phase P, depth D (1 = as
//   deep as the original vertex light), normalized so its average stays its
//   strength. The scan gives it to clusters whose phases agree.
// - D41D1 sign scan: static props (object kind 1, mesh +0x44 in the object
//   renderer layout) whose textures are bright and strongly colored (EXIT
//   signs, neon, lit panels; texels read from VRAM through their CLUT) get a
//   lamp just in front of the glowing faces, in the glow's color.
//
// File format, one lamp per line ('#' starts a comment):
//   x y z  r g b  radius  strength  style  [# note]
// style: steady flicker pulse candle strobe broken signal, wave:P:D, or
// duke:H:ON:OFF
// D41AB: duke is Duke Nukem 3D's random light (SE 4, duke_flicker.h): hitag
// H (lamps with other hitags flash apart), lit shade ON (+0..15 a flash),
// unlit shade OFF; "duke" alone is duke:0:0:20, the EDuke32 tutorial's.
// D55: signal follows the animated texture of the lamp's prop (traffic
// lights): the color and brightness of the frame the game shows now.
// D54: the note's "prop TYPE x y z" entries name the props the lamp belongs
// to; it goes out when they break (prop_state.h).
// (Standard headers are included at the top of modern_controls.cpp.)
#ifndef TTK_LIGHTS_DIR
#define TTK_LIGHTS_DIR ""
#endif
// room: the room the lamp belongs to (-2 not yet known, -1 none): from its
// note ("... room N", written by the scans) or else the smallest room whose
// piece bounds hold it.
// D54 (documentation/437-d54-broken-lights.md): props, from the note's
// "prop TYPE x y z" entries, are the props whose light this is (a stack of
// props can share one lamp). The lamp lights while any of them stands
// (prop_state.h); when the last breaks it sputters out and stays dark.
// standing: 1 yes, 0 broken (since broke_tick), -1 not yet known.
struct LevelLamp {double p[3];float rgb[3];double radius;float k;int style;std::string note;int phase=0;float depth=1;int room=-2;
                  std::vector<PropRef> props;int standing=-1;uint32_t broke_tick=0;bool wall_checked=false;int monitor=-1;
                  int duke_hitag=0,duke_on=duke_default_on_shade,duke_off=duke_default_off_shade;   // D41AB
                  int club=0;float file_rgb[3]={0,0,0};double file_radius=0;   // D57J: 1 reshaped (the file's values kept), 2 added by the club rule
                  int drill=0;};   // D45: a drill pit lamp's role (drill_pit.inc), its level drill_lamp_value
enum {lamp_steady,lamp_flicker,lamp_pulse,lamp_candle,lamp_strobe,lamp_broken,lamp_wave,lamp_signal,lamp_duke,lamp_styles};
static const char* const lamp_style_names[lamp_styles]={"steady","flicker","pulse","candle","strobe","broken","wave","signal","duke"};
static constexpr unsigned level_lamp_max=12;          // of PSX_MOD_MAX_LIGHTS per image
static constexpr double level_lamp_far=32000,level_lamp_fade=4000;
static double level_lamp_cut_fade(double d,double cut,double width) {return std::clamp((cut-d)/width,0.0,1.0);}
static PSX_RL_OBJ std::vector<LevelLamp> level_lamps;           // game thread
PSX_RL_COPY(level_lamps)
static PSX_RL unsigned level_lamps_level=~0u;
PSX_RL_COPY(level_lamps_level)
static bool level_lamps_dirty;                        // edited since load or save
static PSX_RL int level_lamp_selected=-1;
PSX_RL_COPY(level_lamp_selected)
static PSX_RL uint32_t level_lamp_flash_until;               // light_ticks: the selected lamp blinks
PSX_RL_COPY(level_lamp_flash_until)
static std::atomic<int> level_lamps_shown{1};         // console "lamp off|on" (session)
// D41D1 room gate: a lamp lights only while Polymorph shows its room (the
// host visibility walk, host_visibility.inc), fading over level_lamp_gate_fade
// ticks, so a sign behind a wall does not light the room in front of it.
static std::atomic<int> level_lamps_gate{1};          // console "lamp gate off|on" (session)
static constexpr float level_lamp_gate_fade=8;
static PSX_RL_OBJ std::vector<float> level_lamp_vis;             // per lamp, 0-1
PSX_RL_COPY(level_lamp_vis)
// D41E: the rooms whose lamps may light. The rooms shown face the camera,
// so with only them a quick turn switched lamps on and off around Duke. With
// shadows on (walls stop the light, D41F) the rooms within level_lamp_hops
// portals of the camera's room count too, whichever way it faces; a lamp
// whose room comes in turns on at once (no fade-in) and only fades out.
// Without shadows the gate stays the rooms shown, so no sign lights the room
// in front of its wall.
static constexpr unsigned level_lamp_hops=3;
static PSX_RL_OBJ std::vector<bool> level_lamp_rooms;
PSX_RL_COPY(level_lamp_rooms)
static void level_lamp_rooms_update() {
    if(!host_vis_shown_valid) return;   // mid-walk: hold
    level_lamp_rooms=host_vis_shown;
    if(!shadows_on() || !shadow_mesh_tris || !host_vis_last_order_n) return;
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(!rooms || rooms>256 || rooms!=level_lamp_rooms.size() || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) return;
    const uint32_t source=host_vis_last_order[0]&0xffu;
    if(source>=rooms) return;
    std::vector<uint8_t> hop(rooms,0xff);hop[source]=0;level_lamp_rooms[source]=true;
    std::vector<uint32_t> queue{source};
    for(size_t q=0;q<queue.size();++q) {
        const uint32_t room=queue[q];
        if(hop[room]>=level_lamp_hops) continue;
        const uint32_t a=table+room*88;
        const unsigned count=psx_mod_read_byte(a+0x30);
        const uint32_t portals=psx_mod_read_word(a+0x38);
        if(!count || count>64 || portals<0x80010000u || portals>0x80200000u-count*36 || (portals&3)) continue;
        for(unsigned i=0;i<count;++i) {
            const int32_t t=(int16_t)psx_mod_read_half(portals+i*36+14);
            if(t<0 || (uint32_t)t>=rooms || hop[t]!=0xff) continue;
            hop[t]=(uint8_t)(hop[room]+1);level_lamp_rooms[t]=true;queue.push_back((uint32_t)t);
        }
    }
}
static bool level_lamp_room_lit(int room) {
    return room<0 || ((size_t)room<level_lamp_rooms.size() && level_lamp_rooms[room]);
}
static PSX_RL uint32_t level_lamp_vis_tick;
PSX_RL_COPY(level_lamp_vis_tick)
static PSX_RL_OBJ std::string level_lamps_path_used;
PSX_RL_COPY(level_lamps_path_used)
// D54: lamps out with their props (console "lamp breaks off" compares).
static std::atomic<int> level_lamps_breaks{1};
static PSX_RL uint32_t level_lamp_prop_loads=~0u;            // savestate loads when the lamps' prop states were last known
PSX_RL_COPY(level_lamp_prop_loads)
static PSX_RL uint64_t level_lamp_prop_sig;                  // the level the lamps' props were seen on (prop_state.h)
PSX_RL_COPY(level_lamp_prop_sig)
// The "prop TYPE x y z" entries of a lamp's note.
static void level_lamp_parse_props(LevelLamp& l) {
    l.props.clear();l.standing=-1;
    for(size_t at=l.note.find("prop ");at!=std::string::npos;at=l.note.find("prop ",at+5)) {
        PropRef r;unsigned type=0;
        if(std::sscanf(l.note.c_str()+at+5,"%u %d %d %d",&type,&r.p[0],&r.p[1],&r.p[2])==4 && type<0x10000u) {r.type=(uint16_t)type;l.props.push_back(r);}
    }
}
// The note without its prop entries, then the props written back.
static void level_lamp_set_props(LevelLamp& l,const std::vector<PropRef>& props) {
    if(auto at=l.note.find(" prop ");at!=std::string::npos) l.note.resize(at);
    else if(!l.note.compare(0,5,"prop ")) l.note.clear();
    char b[48];
    for(const PropRef& r:props) {std::snprintf(b,sizeof b,"%sprop %u %d %d %d",l.note.empty()?"":" ",r.type,r.p[0],r.p[1],r.p[2]);l.note+=b;}
    level_lamp_parse_props(l);
}
// Console thread -> game thread.
static std::mutex level_lamp_mutex;
static std::deque<std::string> level_lamp_queue;
static std::vector<std::string> level_lamp_listing;   // last "lamp list" snapshot (game thread writes)
static unsigned level_lamp_listing_level=~0u;

static inline double lamp_ss(double a,double b,double x) {const double t=std::clamp((x-a)/(b-a),0.0,1.0);return t*t*(3-2*t);}
static void signal_cache_clear();
static PSX_RL_OBJ std::vector<std::array<float,3>> signal_last;   // D55: per lamp, the color last shown (held while it dies)
PSX_RL_COPY(signal_last)
// D55A: per lamp, this tick's signal color and brightness (every signal
// lamp, near Duke or not: the bake lights them all); -1 not read yet.
static PSX_RL_OBJ std::vector<std::array<float,4>> signal_state;
PSX_RL_COPY(signal_state)
static std::string level_lamps_dir() {
    if(const char* e=std::getenv("DNTTK_LIGHTS_DIR"); e && *e) return e;
    std::error_code ec;
    if(*TTK_LIGHTS_DIR && std::filesystem::is_directory(TTK_LIGHTS_DIR,ec)) return TTK_LIGHTS_DIR;
    std::string dir="lights";
    if(auto base=ttk_base_path()) {
        dir=std::string(base)+"lights";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    }
    return dir;
}
static std::string level_lamps_path(unsigned level) {
    char name[32];std::snprintf(name,sizeof name,"/level%02u.lights",level);
    return level_lamps_dir()+name;
}
static int lamp_style_from(const char* s) {
    for(int i=0;i<lamp_styles;++i) if(!std::strcmp(s,lamp_style_names[i])) return i;
    return -1;
}
// A style token: a name, or "wave[:P[:D]]" / "wave [P [D]]" (phase 0-31, depth 0-1).
static bool lamp_style_parse(const char* s,LevelLamp& l) {
    char name[16]={0};int used=0;
    if(std::sscanf(s,"%15[a-z]%n",name,&used)!=1) return false;
    const int st=lamp_style_from(name);
    if(st<0) return false;
    l.style=st;
    if(st==lamp_wave) {
        int ph=0;float dp=1;const char* r=s+used;
        while(*r==':' || *r==' ') ++r;
        if(std::sscanf(r,"%d",&ph)==1) {
            while(*r && *r!=':' && *r!=' ') ++r;
            while(*r==':' || *r==' ') ++r;
            std::sscanf(r,"%f",&dp);
        }
        l.phase=((ph%32)+32)%32;l.depth=std::clamp(dp,0.0f,1.0f);
    }
    if(st==lamp_duke) {   // D41AB: duke[:H[:ON[:OFF]]]
        int v[3]={0,duke_default_on_shade,duke_default_off_shade};const char* r=s+used;
        for(int i=0;i<3;++i) {
            while(*r==':' || *r==' ') ++r;
            if(std::sscanf(r,"%d",&v[i])!=1) break;
            while(*r && *r!=':' && *r!=' ') ++r;
        }
        l.duke_hitag=std::clamp(v[0],0,32767);l.duke_on=std::clamp(v[1],-128,127);l.duke_off=std::clamp(v[2],-128,127);
    }
    return true;
}
static std::string lamp_style_text(const LevelLamp& l) {
    char b[40];
    if(l.style==lamp_duke) {std::snprintf(b,sizeof b,"duke:%d:%d:%d",l.duke_hitag,l.duke_on,l.duke_off);return b;}
    if(l.style!=lamp_wave) return lamp_style_names[l.style];
std::snprintf(b,sizeof b,"wave:%d:%.2f",l.phase,l.depth);return b;
}
// D57J (club_lights.inc): nightclub rooms.
static void club_reset();
static float drill_lamp_value(const LevelLamp& l);   // D45 (drill_pit.inc)
static bool drill_room(int room);static float drill_ambient_now();static float drill_lamp_mean(int role);static float drill_approach_ambient(int room,float ambient);
static void club_update();
static void club_file_values(LevelLamp& l);
static void club_write_dropped(std::ostream& f);
static void club_console(const char* rest);
static bool club_room(int room);
static float club_ambient_now();
static bool apt_room(int room);          // D57L
static float apt_ambient_now();
static bool show_room(int room);         // D57B rev 2
static float show_ambient_now();
static float show_lamps_now();
static void apt_console(const char* rest);
static bool nave_room(int room);         // D57X
static float nave_ambient_now();
static void nave_console(const char* rest);
static void drill_console(const char* rest);   // D45 (drill_events.inc)
// D41E (relit.inc): ambient directives in the lamp file.
static bool relit_parse_line(const char* line);
static void relit_reset();
static void relit_save_lines(std::ostream& f);
static void relit_console(const char* rest);
static void level_lamps_load(unsigned level) {
    relit_reset();club_reset();
    level_lamps.clear();level_lamp_selected=-1;level_lamps_dirty=false;level_lamps_level=level;level_lamp_prop_sig=0;signal_cache_clear();
    level_lamps_path_used=level_lamps_path(level);
    std::ifstream f(level_lamps_path_used);
    if(!f) return;
    std::string line;unsigned bad=0;
    while(std::getline(f,line) && level_lamps.size()<512) {
        std::string note;
        if(auto h=line.find('#');h!=std::string::npos) {note=line.substr(h+1);line.resize(h);}
        while(!note.empty() && note[0]==' ') note.erase(0,1);
        if(relit_parse_line(line.c_str())) continue;   // D41E
        LevelLamp l{};char style[24]={0};
        const int n=std::sscanf(line.c_str(),"%lf %lf %lf %f %f %f %lf %f %23s",&l.p[0],&l.p[1],&l.p[2],&l.rgb[0],&l.rgb[1],&l.rgb[2],&l.radius,&l.k,style);
        if(n<=0) continue;
        if(n<7 || l.radius<300 || l.radius>30000) {++bad;continue;}
        if(n<8) l.k=1;
        l.style=lamp_steady;
        if(n>=9 && !lamp_style_parse(style,l)) {++bad;continue;}
        for(float& c:l.rgb) c=std::clamp(c,0.0f,4.0f);
        l.k=std::clamp(l.k,0.0f,4.0f);l.note=note;level_lamp_parse_props(l);
        level_lamps.push_back(l);
    }
    std::fprintf(stderr,"[TTK lamp] level %u: %zu lamps from %s%s\n",level,level_lamps.size(),level_lamps_path_used.c_str(),bad?" (some lines skipped)":"");
}
static bool level_lamps_save(std::string& error) {
    std::error_code ec;
    const std::filesystem::path path(level_lamps_path(level_lamps_level));
    std::filesystem::create_directories(path.parent_path(),ec);
    const std::filesystem::path tmp=path.string()+".tmp";
    {
        std::ofstream f(tmp);
        if(!f) {error="cannot write "+path.string();return false;}
        f<<"# D41D level "<<level_lamps_level<<" lamps (documentation/428-d41d-level-lights.md, 429-d41d1-signs-waves-levels.md)\n";
        f<<"# x y z  r g b  radius  strength  style  # note\n";
        relit_save_lines(f);   // D41E: ambient lines (Relit)
        char row[200];
        for(const LevelLamp& lamp:level_lamps) {
            if(lamp.club==2) continue;   // D57J: added by the club rule at every load
            LevelLamp l=lamp;club_file_values(l);
            std::snprintf(row,sizeof row,"%.0f %.0f %.0f  %.2f %.2f %.2f  %.0f  %.2f  %s",
                          l.p[0],l.p[1],l.p[2],l.rgb[0],l.rgb[1],l.rgb[2],l.radius,l.k,lamp_style_text(l).c_str());
            f<<row;if(!l.note.empty()) f<<"  # "<<l.note;f<<'\n';
        }
        club_write_dropped(f);   // D57J: the scan lamps the club rule took out
        if(!f) {error="write failed";return false;}
    }
    std::filesystem::rename(tmp,path,ec);
    if(ec) {error=ec.message();return false;}
    level_lamps_path_used=path.string();level_lamps_dirty=false;
    return true;
}
// Brightness of a style at game tic t (30 Hz); seed spreads lamps' phases.
static float lamp_style_value(int style,uint32_t t,uint32_t seed) {
    const uint32_t h=(t+seed*7919u)*2654435761u;
    const float r=(float)((h>>8)&0xffff)/65535.0f;
    switch(style) {
    case lamp_flicker: {  // neon buzz: steady, now and then a quick dip
        const uint32_t slot=(t/3+seed)*2246822519u;
        return ((slot>>27)==0) ? 0.35f+0.3f*r : 0.92f+0.08f*r;
    }
    case lamp_pulse: return 0.7f+0.3f*std::sin((t+seed*13u)*(2*3.14159265f/60.0f));
    case lamp_candle: return 0.78f+0.22f*r;
    case lamp_strobe: return ((t+seed)%15u)<2 ? 1.0f : 0.0f;
    case lamp_broken: {   // mostly dark, bursts of flicker
        const uint32_t phase=(t+seed*37u)%90u;
        return phase<14 ? (r>0.45f?1.0f:0.1f) : 0.05f;
    }
    default: return 1.0f;
    }
}
// A lamp's level now: its style, the wave lamps' live table entry, or
// (D41AB) Duke 3D's random light on the draw clock.
struct LampWave;
static float lamp_wave_value(const LampWave& w,int phase,float depth);
static float lamp_level_value(const LevelLamp& l,const LampWave& wave,uint32_t seed) {
    if(l.drill) return drill_lamp_value(l);   // D45
    if(l.style==lamp_wave) return lamp_wave_value(wave,l.phase,l.depth);
    if(l.style==lamp_duke) return duke_random_light_level(ttk_draw_clock_ms(),l.duke_hitag,l.duke_on,l.duke_off);
    return lamp_style_value(l.style,light_ticks,seed);
}
// D41D1: the lamp's room (see LevelLamp::room).
static int level_lamp_room(const LevelLamp& l) {
    if(auto at=l.note.find("room ");at!=std::string::npos) {
        const int r=std::atoi(l.note.c_str()+at+5);
        if(r>=0 && r<256) return r;
    }
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(!rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) return -1;
    int best=-1;double best_volume=1e300;
    for(uint32_t r=0;r<rooms;++r) {
        const uint32_t a=table+88*r;
        const unsigned n=psx_mod_read_byte(a+0x32);const uint32_t list=psx_mod_read_word(a+0x40);
        if(!n || list<0x80010000u || list>0x80200000u-n*4 || (list&3)) continue;
        double lo[3]={1e300,1e300,1e300},hi[3]={-1e300,-1e300,-1e300};
        for(unsigned i=0;i<n;++i) {
            const uint32_t piece=psx_mod_read_word(list+4*i);
            if(piece<0x80010000u || piece>0x801f0000u || (piece&3)) continue;
            for(int k=0;k<3;++k) {
                const double o=(int32_t)psx_mod_read_word(a+4*k);
                lo[k]=std::min(lo[k],o+(int16_t)psx_mod_read_half(piece+4+2*k));
                hi[k]=std::max(hi[k],o+(int16_t)psx_mod_read_half(piece+12+2*k));
            }
        }
        bool in=true;double volume=1;
        for(int k=0;k<3;++k) {in&=l.p[k]>=lo[k]-64 && l.p[k]<=hi[k]+64;volume*=std::max(1.0,hi[k]-lo[k]);}
        if(in && volume<best_volume) {best_volume=volume;best=(int)r;}
    }
    return best;
}
// D41D1: the original animated light table, read live. Per image: the
// pointer (ctx+0x68, which the game steps a tick at a time) and the table's
// mean over one period, so a wave lamp keeps its average brightness.
struct LampWave {uint32_t ptr=0;float mean=0;bool ok=false;};
static LampWave lamp_wave_now() {
    LampWave w;w.ptr=psx_mod_read_word(0x800d67a8u+0x68);
    if(w.ptr<0x80010000u || w.ptr>0x801fff00u || (w.ptr&3)) return w;
    double sum=0;
    for(unsigned i=0;i<32;++i) {
        const int v=(int16_t)psx_mod_read_word(w.ptr+4*i);
        if(v<-4096 || v>4096) return w;
        sum+=v;
    }
    w.mean=(float)(sum/32);w.ok=true;
    return w;
}
static float lamp_wave_value(const LampWave& w,int phase,float depth) {
    if(!w.ok) return 1.0f;
    const float v=(float)(int16_t)psx_mod_read_word(w.ptr+4*(unsigned)(phase&31));
    const float base=1.0f-depth*w.mean/4096.0f;
    return base>0.05f ? std::clamp((1.0f-depth*v/4096.0f)/base,0.0f,2.0f) : 1.0f;
}
// D55 signal lamps (documentation/438-d55-traffic-lights.md). TTK flashes a
// traffic light by texture animation (CONFIRMED, level 5 types 216 and 217):
// an animated face (flag 0x20 in its second texture word) takes its frame
// from the mesh's animation table (mesh +0x0c, 16-byte entries (t1 >> 16) *
// 16), whose +8 points at the running animation's current frame words s1,
// s2 (the game copies each new frame there). The running animation (frame
// pointer - 12) keeps its script at +28: word 0 = (frames - 1) << 24 | ms
// per frame, word 1 = a list of 16-bit frame indices into the frame table
// (pointer at 0x800c5780, 12 bytes a frame). The traffic lights: 2 frames of
// 600 ms, one dark and one lit (217 amber, 216 red, in opposite phase).
// A signal lamp reads its standing prop's animated faces each game tick:
// color from the lit texels of the frame shown now, brightness against the
// animation's brightest frame, so a dark frame is a dark lamp. Any prop
// whose frames flash gets this from the sign scan, whatever its type.
struct SignalFace {uint32_t t1,t2,t3;unsigned nc;double area;};
struct SignalGlow {double e=0;float rgb[3]={0,0,0};};   // e: emitter fraction (times the face area for its glow)
static PSX_RL_OBJ std::map<uint32_t,std::vector<SignalFace>> signal_faces;              // mesh -> its animated faces
PSX_RL_COPY(signal_faces)
static PSX_RL_OBJ std::map<std::array<uint32_t,5>,SignalGlow> signal_glows;             // face + frame -> glow
PSX_RL_COPY(signal_glows)
static PSX_RL_OBJ std::map<std::array<uint32_t,4>,double> signal_peaks;                  // animation entry + face -> brightest frame
PSX_RL_COPY(signal_peaks)
static void signal_cache_clear() {signal_faces.clear();signal_glows.clear();signal_peaks.clear();signal_last.clear();signal_state.clear();}
static inline bool signal_ram_ok(uint32_t a,uint32_t n=4) {return a>=0x80010000u && a<=0x80200000u-n && !(a&3);}
static const std::vector<SignalFace>& signal_mesh_faces(uint32_t mesh) {
    if(auto it=signal_faces.find(mesh);it!=signal_faces.end()) return it->second;
    std::vector<SignalFace>& out=signal_faces[mesh];
    const unsigned nv=psx_mod_read_byte(mesh+6);
    const uint32_t vp=psx_mod_read_word(mesh+0x10);uint32_t cur=psx_mod_read_word(mesh+0x14);
    if(!nv || !signal_ram_ok(vp,8*nv)) return out;
    for(unsigned guard=0;guard<256;++guard) {
        if(!signal_ram_ok(cur)) break;
        const uint32_t header=psx_mod_read_word(cur);cur+=4;
        const uint32_t type=header&0xffff,n=header>>16;
        if(type==0xff) break;
        unsigned size=0;
        switch(type) {case 0x20: case 0x28: size=8;break;case 0x30: case 0x38: size=12;break;case 0x24: case 0x2c: size=16;break;case 0x34: case 0x3c: size=20;break;}
        if(!size || !n || n>4096 || cur>0x80200000u-n*size) break;
        for(uint32_t k=0;k<n;++k,cur+=size) {
            if(type!=0x24 && type!=0x2c && type!=0x34 && type!=0x3c) continue;
            const uint32_t word=psx_mod_read_word(cur),t1=psx_mod_read_word(cur+4),t2=psx_mod_read_word(cur+8),t3=psx_mod_read_word(cur+12);
            if(!((t2>>25)&0x20)) continue;
            const unsigned nc=(type&8)?4:3;
            double P[4][3];bool bad=false;
            for(unsigned j=0;j<nc;++j) {
                const unsigned i=(word>>(8*j))&0xff;if(i>=nv) {bad=true;break;}
                for(int a=0;a<3;++a) P[j][a]=(int16_t)psx_mod_read_half(vp+8*i+2*a);
            }
            if(bad) continue;
            double nn[3]={0,0,0};
            auto cross=[&](const double* a,const double* b,const double* c) {
                const double u[3]={b[0]-a[0],b[1]-a[1],b[2]-a[2]},v[3]={c[0]-a[0],c[1]-a[1],c[2]-a[2]};
                nn[0]+=u[1]*v[2]-u[2]*v[1];nn[1]+=u[2]*v[0]-u[0]*v[2];nn[2]+=u[0]*v[1]-u[1]*v[0];
            };
            cross(P[0],P[1],P[2]);if(nc==4) cross(P[1],P[3],P[2]);
            const double len=std::sqrt(nn[0]*nn[0]+nn[1]*nn[1]+nn[2]*nn[2]);
            if(len>=1) out.push_back({t1,t2,t3,nc,len/2});
        }
    }
    return out;
}
// The glow of one face in one frame (s1, s2): the sign scan's emitter rule
// (bright, strongly colored texels) and its dominant hue, texels read from
// VRAM through the frame's CLUT. Cached: frames repeat.
static const SignalGlow& signal_face_glow(const SignalFace& f,uint32_t s1,uint32_t s2) {
    const std::array<uint32_t,5> key{f.t1,f.t2,f.t3,s1,s2};
    if(auto it=signal_glows.find(key);it!=signal_glows.end()) return it->second;
    SignalGlow& g=signal_glows[key];
    const uint32_t s4=s1&0xffff;
    const uint32_t t1=(f.t1&0xffff)+s1,t2=(f.t2&0xffff)+((s2&0xffff0000u)|s4),t3=f.t3+((s4<<16)|s4);
    const uint32_t clut=t1>>16,tp=(t2>>16)&0x1ff;
    const uint32_t uv[4]={t1&0xffff,t2&0xffff,t3&0xffff,t3>>16};
    int u0=255,u1=0,v0=255,v1=0;
    for(unsigned i=0;i<f.nc;++i) {u0=std::min<int>(u0,uv[i]&0xff);u1=std::max<int>(u1,uv[i]&0xff);v0=std::min<int>(v0,uv[i]>>8);v1=std::max<int>(v1,uv[i]>>8);}
    if((u1-u0+1)*(v1-v0+1)>256*64) return g;
    const int tx=(tp&0xf)*64,ty=((tp>>4)&1)*256,depth=(tp>>7)&3,cx=(clut&0x3f)*16,cy=(clut>>6)&0x1ff;
    auto texel=[](int x,int y){return gpu_vram_peek(x&1023,y&511);};
    double n=0,dark=0,w=0,hw[12]={},hrgb[12][3]={};
    for(int v=v0;v<=v1;++v) for(int u=u0;u<=u1;++u) {
        uint16_t c;
        if(depth==0) c=texel(cx+((texel(tx+u/4,ty+v)>>(4*(u&3)))&0xf),cy);
        else if(depth==1) c=texel(cx+((texel(tx+u/2,ty+v)>>(8*(u&1)))&0xff),cy);
        else c=texel(tx+u,ty+v);
        n+=1;
        const double r=(c&31)/31.0,gg=((c>>5)&31)/31.0,b=((c>>10)&31)/31.0,mx=std::max({r,gg,b}),mn=std::min({r,gg,b});
        if(mx<0.2) dark+=1;
        if(!c) continue;
        const double sat=mx>0?(mx-mn)/mx:0;
        w+=lamp_ss(0.75,0.95,mx)*lamp_ss(0.6,0.9,sat);
        if(const double h=lamp_ss(0.6,0.9,mx)*lamp_ss(0.3,0.6,sat);h>0) {
            const double d=mx-mn;
            const double hue=mx==r?std::fmod((gg-b)/d+6,6.0):mx==gg?(b-r)/d+2:(r-gg)/d+4;
            const int bin=std::clamp((int)(hue*2),0,11);
            hw[bin]+=h;hrgb[bin][0]+=h*r;hrgb[bin][1]+=h*gg;hrgb[bin][2]+=h*b;
        }
    }
    double frac=n>0?w/n:0;
    if(frac>=0.01 && dark>=0.4*n) frac=std::min(1.0,frac*3);
    if(frac<0.02) return g;
    int top=0;for(int b=1;b<12;++b) if(hw[b]>hw[top]) top=b;
    if(hw[top]<=0) return g;
    double sw=0,c[3]={0,0,0};
    for(int b:{(top+11)%12,top,(top+1)%12}) {sw+=hw[b];for(int a=0;a<3;++a) c[a]+=hrgb[b][a];}
    const double m=std::max({c[0],c[1],c[2],1e-9});
    g.e=frac;for(int a=0;a<3;++a) g.rgb[a]=(float)(c[a]/m);
    return g;
}
// The animation entry of an animated face (0: none).
static uint32_t signal_entry(uint32_t mesh,const SignalFace& f) {
    const uint32_t anim=psx_mod_read_word(mesh+0x0c);
    if(!signal_ram_ok(anim,16)) return 0;
    const uint32_t entry=anim+(f.t1>>16)*16;
    return signal_ram_ok(entry,16) && signal_ram_ok(psx_mod_read_word(entry+8),8) ? entry : 0;
}
// Every frame (s1, s2) of the animation an entry runs (empty if unknown);
// ms: its time per frame.
static std::vector<std::array<uint32_t,2>> signal_frames(uint32_t entry,unsigned* ms=nullptr) {
    std::vector<std::array<uint32_t,2>> out;if(ms) *ms=0;
    const uint32_t cur=psx_mod_read_word(entry+8),table=psx_mod_read_word(0x800c5780);
    const uint32_t script=signal_ram_ok(cur-12,32)?psx_mod_read_word(cur-12+28):0;
    if(!signal_ram_ok(script,8) || !signal_ram_ok(table,12)) return out;
    const unsigned count=(psx_mod_read_word(script)>>24)+1;
    if(ms) *ms=psx_mod_read_word(script)&0xffff;
    const uint32_t list=psx_mod_read_word(script+4);
    if(count>64 || list<0x80010000u || list>0x80200000u-2*count || (list&1)) return out;
    for(unsigned i=0;i<count;++i) {
        const uint32_t fr=table+12*psx_mod_read_half(list+2*i);
        if(!signal_ram_ok(fr,8)) return {};
        out.push_back({psx_mod_read_word(fr),psx_mod_read_word(fr+4)});
    }
    return out;
}
// The brightest frame of a face's animation (the frame shown now if the
// script cannot be read).
static double signal_face_peak(uint32_t entry,const SignalFace& f) {
    const std::array<uint32_t,4> key{entry,f.t1,f.t2,f.t3};   // meshes can share face words
    if(auto it=signal_peaks.find(key);it!=signal_peaks.end()) return it->second;
    double peak=0;
    for(const auto& fr:signal_frames(entry)) peak=std::max(peak,f.area*signal_face_glow(f,fr[0],fr[1]).e);
    if(peak<=0) {
        const uint32_t cur=psx_mod_read_word(entry+8);
        peak=f.area*signal_face_glow(f,psx_mod_read_word(cur),psx_mod_read_word(cur+4)).e;
        if(peak<=0) return 0;   // not cached: may be lit later
    }
    return signal_peaks[key]=peak;
}
// Now: level 0-1 against the brightest frame, and the lit color.
static bool signal_now(uint32_t mesh,float& level,float rgb[3]) {
    double e=0,peak=0,c[3]={0,0,0};
    for(const SignalFace& f:signal_mesh_faces(mesh)) {
        const uint32_t entry=signal_entry(mesh,f);
        if(!entry) continue;
        const uint32_t cur=psx_mod_read_word(entry+8);
        const SignalGlow& g=signal_face_glow(f,psx_mod_read_word(cur),psx_mod_read_word(cur+4));
        peak+=signal_face_peak(entry,f);e+=f.area*g.e;
        for(int a=0;a<3;++a) c[a]+=f.area*g.e*g.rgb[a];
    }
    if(peak<=0) return false;
    level=(float)std::clamp(e/peak,0.0,1.0);
    if(e>0) for(int a=0;a<3;++a) rgb[a]=(float)(c[a]/e);
    return true;
}
// Whether a mesh's animated faces flash: an animation of 100 ms frames or
// slower with a frame at most a tenth as bright as its brightest (traffic
// lights 600 ms, on and off; level 29's pulsing neon 142 ms). Flames run
// faster (40-66 ms) and are left to their candle style, though some frames
// of a sputtering fire are dark (level 7, type 372). The sign scan gives
// such props a signal lamp.
static bool signal_mesh_flashes(uint32_t mesh) {
    double lo=0,hi=0;bool any=false;
    for(const SignalFace& f:signal_mesh_faces(mesh)) {
        const uint32_t entry=signal_entry(mesh,f);
        if(!entry) continue;
        unsigned ms=0;const auto frames=signal_frames(entry,&ms);
        if(frames.size()<2 || ms<100) continue;   // flames run 40-66 ms frames
        double mn=1e300,mx=0;
        for(const auto& fr:frames) {const double e=signal_face_glow(f,fr[0],fr[1]).e;mn=std::min(mn,e);mx=std::max(mx,e);}
        lo+=mn*f.area;hi+=mx*f.area;any=true;
    }
    return any && hi>0 && lo<=hi/10;
}
static PSX_RL uint32_t signal_cache_loads=~0u;
PSX_RL_COPY(signal_cache_loads)
// D55A: a signal lamp's color and brightness this tick (signal_state),
// applied to the color and level of a lamp being published.
static void signal_lamp_now(unsigned i,float rgb[3],float& e) {
    if(i>=signal_state.size() || signal_state[i][3]<0) return;
    const auto& st=signal_state[i];
    for(int a=0;a<3;++a) rgb[a]=st[a];
    e*=st[3];
}

// D53F: the TTK look's security monitors light their room through their
// sign lamps (D41D1, pure red, strength 1): three side by side flood a pale
// room red (note 528). While the TTK look is on those lamps are scaled by
// DNTTK_TTK_MONITOR_LAMP (developer, 0-1; default 0.6), live and baked. The
// Duke 3D look keeps them as they are.
static float level_lamp_monitor_scale(const LevelLamp& l) {
    static const float scale=[]{const char* t=std::getenv("DNTTK_TTK_MONITOR_LAMP");return t?std::clamp((float)std::atof(t),0.0f,1.0f):0.6f;}();
    return l.monitor==1 && security_monitors_ttk && security_monitors_ttk() ? scale : 1.0f;
}
// Called from lights_publish (game tick): the nearest lamps for this image.
static unsigned level_lamps_publish(PSXModLight* out,unsigned room) {
    level_lamp_rooms_update();   // before any return: the prop lamps use it too
    if(!level_lamps_shown.load(std::memory_order_relaxed) || level_lamps.empty() || !room) return 0;
    const double duke[3]={(double)(int32_t)psx_mod_read_word(player+4),(double)(int32_t)psx_mod_read_word(player+8),(double)(int32_t)psx_mod_read_word(player+12)};
    // Room gate: every lamp fades toward whether its room is shown.
    if(level_lamp_vis.size()!=level_lamps.size()) level_lamp_vis.assign(level_lamps.size(),1.0f);
    const float step=std::min(1.0f,(float)(light_ticks-level_lamp_vis_tick)/level_lamp_gate_fade);
    level_lamp_vis_tick=light_ticks;
    const bool gate=level_lamps_gate.load(std::memory_order_relaxed)!=0;
    struct Near {double d;unsigned i;};
    static std::vector<Near> near;near.clear();
    for(unsigned i=0;i<level_lamps.size();++i) {
        LevelLamp& l=level_lamps[i];
        if(l.room==-2) l.room=level_lamp_room(l);
        float target=1;
        if(gate && host_vis_shown_valid && l.room>=0) target=level_lamp_room_lit(l.room) ? 1.0f : 0.0f;
        else if(gate && !host_vis_shown_valid) target=level_lamp_vis[i];  // mid-walk: hold
        float& v=level_lamp_vis[i];
        v=v<target?target:std::max(target,v-step);   // on at once, out over level_lamp_gate_fade
        const double dx=l.p[0]-duke[0],dy=l.p[1]-duke[1],dz=l.p[2]-duke[2];
        double d=std::sqrt(dx*dx+dy*dy+dz*dz)-l.radius;
        // D45: a drill pit's event lamps take no place while dark; its cutter
        // lights (what the pit is about) come before the rest of the room's.
        if(l.drill) {
            if(drill_lamp_mean(l.drill)<0.1f && drill_lamp_value(l)<0.01f) continue;
            if(l.drill<=3) d-=6000;   // key, churn, crown
        }
        // Out of sight, beyond the limit, or broken and out (D54): no place in the budget.
        const bool out=l.standing==0 && level_lamps_breaks.load(std::memory_order_relaxed) && light_ticks-l.broke_tick>prop_dying_ticks;
        if((int)i!=level_lamp_selected && (d>level_lamp_far || v<=0.01f || out)) continue;
        near.push_back({d,i});
    }
    std::sort(near.begin(),near.end(),[](const Near& a,const Near& b){return a.d<b.d;});
    const unsigned n=(unsigned)near.size();
    const LampWave wave=lamp_wave_now();
    if(static const bool trace=std::getenv("DNTTK_LAMP_TRACE")!=nullptr;trace && light_ticks%10==0)
        for(unsigned j=0;j<n;++j) if(const LevelLamp& l=level_lamps[near[j].i];l.style==lamp_wave) {
            std::fprintf(stderr,"[TTK lamp] wave tick %u ptr %08x lamp %u phase %d depth %.2f entry %d value %.3f\n",light_ticks,wave.ptr,near[j].i,l.phase,l.depth,
                         wave.ok?(int)(int16_t)psx_mod_read_word(wave.ptr+4*(unsigned)l.phase):0,lamp_wave_value(wave,l.phase,l.depth));
            break;
        }
    // D54: a lamp whose props have all broken sputters out. After a load
    // (level or savestate) the state is taken as found, without the sputter.
    const bool breaks=level_lamps_breaks.load(std::memory_order_relaxed)!=0;
    if(const uint32_t loads=psx_mod_savestate_loads();loads!=level_lamp_prop_loads) {
        level_lamp_prop_loads=loads;level_lamp_prop_sig=0;for(LevelLamp& l:level_lamps) l.standing=-1;
    }
    if(const uint32_t loads=psx_mod_savestate_loads();loads!=signal_cache_loads) {signal_cache_loads=loads;signal_cache_clear();}
    // Every bound lamp, near or not, so one broken out of sight does not
    // sputter when Duke comes back.
    // Not this level's props (loading): kept as they are. A fingerprint that
    // stays different for 2 s is taken anew.
    const PropSnapshot& props=prop_snapshot_take();
    static uint32_t mismatch_since;
    const bool usable=prop_snapshot_usable(props,level_lamp_prop_sig);
    if(usable) mismatch_since=0;
    else if(props.valid) {
        if(!mismatch_since) mismatch_since=light_ticks|1;
        else if(light_ticks-mismatch_since>60) {level_lamp_prop_sig=0;mismatch_since=0;}
    }
    for(unsigned i=0;usable && i<level_lamps.size();++i) {
        LevelLamp& l=level_lamps[i];
        if(l.props.empty()) continue;
        bool stands=false;
        for(const PropRef& r:l.props) stands|=prop_standing_at(props,r.type,r.p);
        // D53F: a security monitor's sign lamp (found by the prop's model).
        if(l.monitor<0 && security_monitor_object) for(const PropRef& r:l.props)
            if(const uint32_t o=prop_standing_object(props,r.type,r.p)) {l.monitor=security_monitor_object(o)?1:0;break;}
        if(stands) l.standing=1;
        else if(l.standing!=0) {
            l.broke_tick=l.standing<0 ? light_ticks-prop_dying_ticks : light_ticks;
            l.standing=0;
            if(l.broke_tick==light_ticks) std::fprintf(stderr,"[TTK lamp] lamp %u goes out: its prop broke (%s)\n",i,l.note.c_str());
        }
    }
    // D55A: every signal lamp's frame, read here once a tick for the live
    // lamps below and for the bake's lamp levels (lamp_bake_levels), which
    // light every lamp, not only the nearest. Before, the bake took the lit
    // color without the brightness: baked traffic lights never went dark.
    if(signal_state.size()!=level_lamps.size()) signal_state.assign(level_lamps.size(),{-1,-1,-1,-1});
    if(signal_last.size()!=level_lamps.size()) signal_last.assign(level_lamps.size(),{-1,-1,-1});
    for(unsigned i=0;i<level_lamps.size();++i) {
        const LevelLamp& l=level_lamps[i];
        if(l.style!=lamp_signal) continue;
        auto& st=signal_state[i];
        if(usable && l.standing!=0) {
            float rgb[3]={l.rgb[0],l.rgb[1],l.rgb[2]},level=1;
            uint32_t o=0;for(const PropRef& r:l.props) if((o=prop_standing_object(props,r.type,r.p))) break;
            const uint32_t mesh=o?psx_mod_read_word(o+0x44):0;
            if(!(signal_ram_ok(mesh,0x18) && signal_now(mesh,level,rgb))) level=1;
            if(static const bool trace=std::getenv("DNTTK_SIGNAL_TRACE")!=nullptr;trace)
                std::fprintf(stderr,"[TTK signal] tick %u lamp %u level %.2f rgb %.2f %.2f %.2f\n",light_ticks,i,level,rgb[0],rgb[1],rgb[2]);
            if(level>0.05f) signal_last[i]={rgb[0],rgb[1],rgb[2]};
            st={rgb[0],rgb[1],rgb[2],level};
        } else if(l.standing==0) {
            // Broken: the color last shown, sputtering out (D54).
            const auto& c=signal_last[i][0]>=0 ? signal_last[i] : std::array<float,3>{l.rgb[0],l.rgb[1],l.rgb[2]};
            st={c[0],c[1],c[2],1.0f};
        }   // props not readable this tick: hold the last state
    }
    unsigned k=0;const unsigned cap=std::min(room,level_lamp_max);
    // The first lamp left out: the last ones in fade toward it.
    const double cut=n>cap ? near[cap].d : level_lamp_far;
    for(unsigned j=0;j<n && k<cap;++j) {
        const LevelLamp& l=level_lamps[near[j].i];
        float rgb[3]={l.rgb[0],l.rgb[1],l.rgb[2]};
        float e=l.k*lamp_level_value(l,wave,near[j].i);
        // D55: a signal lamp shows its prop's frame (color and brightness).
        if(l.style==lamp_signal) signal_lamp_now(near[j].i,rgb,e);
        e*=(float)level_lamp_cut_fade(near[j].d,cut,level_lamp_fade);
        e*=level_lamp_monitor_scale(l);   // D53F
        if(l.standing==0 && breaks) e*=prop_dying_level(light_ticks-l.broke_tick,near[j].i);
        if((int)near[j].i!=level_lamp_selected) e*=level_lamp_vis[near[j].i];
        if((int)near[j].i==level_lamp_selected && light_ticks<level_lamp_flash_until)
            e=(light_ticks/6)&1 ? std::max(e,1.2f) : 0.0f;  // editor: the selected lamp blinks
        if(e<=0.01f) continue;
        level_lamps_out_index[k]=near[j].i;   // D41M: which lamp each published light is
        PSXModLight& o=out[k++];
        o.x=(float)l.p[0];o.y=(float)l.p[1];o.z=(float)l.p[2];o.radius=(float)l.radius;
        o.r=rgb[0]*e;o.g=rgb[1]*e;o.b=rgb[2]*e;o.flags=0;
    }
    return k;
}

// Painted-light scan: vertices at or above the brightness threshold are
// clustered (2560 on the floor plane, 4096 in height), clusters of the same
// room and a similar color within 6000 merge, and each room keeps its three
// largest. A candidate sits at the cluster's weighted center on the floor
// plane, 65% of the way up its room column, colored by the cluster's mean.
struct ScanVert {double p[3];int c[3];int lum;unsigned room;bool wave;int phase;};
// wx/wy: the summed unit phasors of the cluster's wave vertices (nw of them).
struct ScanCand {double p[3];double rgb[3];double radius;unsigned room,n;double wx=0,wy=0;unsigned nw=0;};
static bool level_lamps_scan_verts(std::vector<ScanVert>& v) {
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(!rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) return false;
    for(uint32_t r=0;r<rooms;++r) {
        const uint32_t a=table+88*r;
        const double org[3]={(double)(int32_t)psx_mod_read_word(a),(double)(int32_t)psx_mod_read_word(a+4),(double)(int32_t)psx_mod_read_word(a+8)};
        const unsigned n=psx_mod_read_byte(a+0x32);const uint32_t list=psx_mod_read_word(a+0x40);
        if(!n || list<0x80010000u || list>0x80200000u-n*4 || (list&3)) continue;
        for(unsigned i=0;i<n;++i) {
            const uint32_t piece=psx_mod_read_word(list+4*i);
            if(piece<0x80010000u || piece>0x801f0000u || (piece&3)) continue;
            const unsigned count=psx_mod_read_half(piece+0x14);
            if(!count || count>2048 || piece+0x1c+8*count>0x80200000u) continue;
            for(unsigned j=0;j<count;++j) {
                const uint32_t w0=psx_mod_read_word(piece+0x1c+8*j),w1=psx_mod_read_word(piece+0x20+8*j);
                ScanVert s;
                s.p[0]=org[0]+(int16_t)(((w0&0xff)<<10)&0xffff);
                s.p[1]=org[1]+(int16_t)((((w0>>8)&0xff)<<7)&0xffff);
                s.p[2]=org[2]+(int16_t)((((w0>>16)&0xff)<<10)&0xffff);
                s.c[0]=w1&0xff;s.c[1]=(w1>>8)&0xff;s.c[2]=(w1>>16)&0xff;
                s.lum=std::max({s.c[0],s.c[1],s.c[2]});s.room=r;
                s.wave=(w0>>24)&0x10;s.phase=(w1>>24)&31;
                v.push_back(s);
            }
        }
    }
    return true;
}
static std::vector<ScanCand> level_lamps_scan(int threshold) {
    std::vector<ScanVert> all;std::vector<ScanCand> c;
    if(!level_lamps_scan_verts(all)) return c;
    std::vector<const ScanVert*> hot;
    for(const ScanVert& s:all) if(s.lum>=threshold) hot.push_back(&s);
    std::stable_sort(hot.begin(),hot.end(),[](const ScanVert* a,const ScanVert* b){return a->lum>b->lum;});
    std::vector<bool> used(hot.size());
    for(size_t i=0;i<hot.size();++i) {
        if(used[i]) continue;
        const ScanVert& v=*hot[i];
        double wsum=0,cx=0,cz=0,col[3]={0,0,0};unsigned n=0;std::vector<const ScanVert*> pts;
        for(size_t j=0;j<hot.size();++j) {
            if(used[j]) continue;
            const ScanVert& u=*hot[j];
            if(std::fabs(u.p[0]-v.p[0])>2560 || std::fabs(u.p[2]-v.p[2])>2560 || std::fabs(u.p[1]-v.p[1])>4096) continue;
            used[j]=true;pts.push_back(&u);
        }
        if(pts.size()<3) continue;
        for(const ScanVert* p:pts) {
            const double wt=p->lum-threshold+10;wsum+=wt;cx+=p->p[0]*wt;cz+=p->p[2]*wt;
            for(int k=0;k<3;++k) col[k]+=p->c[k];++n;
        }
        cx/=wsum;cz/=wsum;
        const double m=std::max({col[0],col[1],col[2],1.0});
        double lo=1e18,hi=-1e18;
        for(const ScanVert& u:all)
            if(u.room==v.room && std::fabs(u.p[0]-v.p[0])<=1024 && std::fabs(u.p[2]-v.p[2])<=1024) {lo=std::min(lo,u.p[1]);hi=std::max(hi,u.p[1]);}
        double ext=0;for(const ScanVert* p:pts) ext=std::max(ext,std::hypot(p->p[0]-cx,p->p[2]-cz));
        ScanCand s{{cx,hi-0.65*(hi-lo),cz},{col[0]/m,col[1]/m,col[2]/m},std::min(6000.0,std::max(2500.0,ext*1.3+1500)),v.room,n};
        for(const ScanVert* p:pts) if(p->wave) {
            const double a=p->phase*(2*3.14159265358979/32);s.wx+=std::cos(a);s.wy+=std::sin(a);++s.nw;
        }
        c.push_back(s);
    }
    for(bool merged=true;merged;) {
        merged=false;
        for(size_t a=0;a<c.size() && !merged;++a) for(size_t b=0;b<c.size() && !merged;++b) {
            if(a==b || c[a].room!=c[b].room) continue;
            if(std::fabs(c[a].rgb[0]-c[b].rgb[0])+std::fabs(c[a].rgb[1]-c[b].rgb[1])+std::fabs(c[a].rgb[2]-c[b].rgb[2])>0.35) continue;
            const double sep=std::hypot(c[a].p[0]-c[b].p[0],c[a].p[2]-c[b].p[2]);
            if(sep>6000) continue;
            const double na=c[a].n,nb=c[b].n,t=na+nb;
            for(int k=0;k<3;++k) {c[a].p[k]=(c[a].p[k]*na+c[b].p[k]*nb)/t;c[a].rgb[k]=(c[a].rgb[k]*na+c[b].rgb[k]*nb)/t;}
            c[a].radius=std::min(6000.0,std::max(c[a].radius,c[b].radius)+sep/2);c[a].n+=c[b].n;
            c[a].wx+=c[b].wx;c[a].wy+=c[b].wy;c[a].nw+=c[b].nw;
            c.erase(c.begin()+b);merged=true;
        }
    }
    std::stable_sort(c.begin(),c.end(),[](const ScanCand& a,const ScanCand& b){return a.n>b.n;});
    std::vector<ScanCand> keep;std::map<unsigned,unsigned> per_room;
    for(const ScanCand& s:c) if(s.n>=6 && per_room[s.room]++<3) keep.push_back(s);
    return keep;
}

// D41D1 sign scan. Static props (kind 1) and their meshes (+0x44; object
// renderer layout: +6 vertex count, +0x10 8-byte vertices, +0x14 polygon
// groups) are walked from the room object lists (+0x48, +0x4c). Each
// textured face's texels (UV box, through its CLUT) are scored as emitters:
// bright (max 0.75-0.95) and strongly colored (saturation 0.6-0.9), stricter
// than the shader rule that keeps them crisp, so sand, wood and first-aid
// boxes are left out. Line art on a dark ground (neon outlines: at least 40%
// of the face's texels darker than 0.2) counts three times its emitter
// fraction, as the tubes light the whole panel. The lamp's color is the
// sign's dominant hue: lit texels (max 0.6-0.9, saturation 0.3-0.6, looser
// than the test) in 12 hue bins weighted by face area, the strongest bin and
// its two neighbors averaged (the club's pink neon over its yellow bulbs).
// A prop whose glowing area (face area x emitter
// fraction) reaches sign_min_glow gets one lamp sign_offset in front of its
// glowing faces (outward = minus the corner cross product: TTK's faces wind
// that way, 3104 of 3462 closed-model faces on level 0), in their color.
// Neon signs are never lit: a face of neon on a dark ground (40% of texels
// darker than 0.2, 10% at max 0.7 or more and saturation 0.5 or more, flame
// hues 12-70 degrees left out) is left out of dynamic light (near_clip
// lit_frame, near_clip_set_glow_faces). D41K: only that face; the rest of
// the prop (a control panel beside its screen, the bar's shelves)
// takes light like any prop. Its lamp still lights the room around it; no
// light falls on its letters, which the D41D per-texel rule cannot hold when
// the neon is stored dim and brightened by the corner color (the club's
// inner Bootylicious sign, type 51; user report, UI slot 7). Lanterns,
// torches and lit panels still take light (animated faces never count).
// Pickups (type flag 0x20000000) are skipped. Animated faces (neon that
// changes frame) are scored on their current frame from the object
// animation table (near_clip_object_animation; the same step as the object
// renderer's 0x800105d0), and a prop that glows mostly through them gets the
// candle style when warm (lantern and torch flames) or flicker (neon).
// gpu_vram_peek: gpu.h (through the backend, which syncs its copy first).
// D41E: a lamp placed for a prop must be on the prop's open side of the
// wall. D41D1's outward guess (face winding) points into the wall for some
// wall-mounted props (level 3's mine lanterns: lamps 150 units behind the
// planks), which D41F's shadows then hide completely. When the segment from
// the prop to its lamp crosses the room mesh, the lamp is mirrored through
// the prop, or, if that side is closed too, pulled back to just before the
// wall. Needs the shadow mesh (light_shadows.inc); false: left as it is.
static bool lamp_off_wall(const double prop[3],double p[3]) {
    if(shadow_mesh_copy.empty()) return false;
    double t;
    if(shadow_ray(prop,p,t)==~size_t(0) || t>=1) return false;
    const double m[3]={2*prop[0]-p[0],2*prop[1]-p[1],2*prop[2]-p[2]};
    double tm;
    if(shadow_ray(prop,m,tm)==~size_t(0) || tm>=1) {for(int k=0;k<3;++k) p[k]=m[k];return true;}
    const double f=std::max(0.0,t-0.1);
    for(int k=0;k<3;++k) p[k]=prop[k]+(p[k]-prop[k])*f;
    return true;
}
static constexpr double sign_min_glow=3000,sign_offset=300;
// D57V: painted props the scan takes for lights but that do not glow, by
// object type (user review of the D57 list). They never get a sign lamp, so
// a "lamp signs" rescan does not bring their lamps back; their faces still
// count for the neon list. 213 propane canisters (level 0 rooms 23, 79);
// 399 gray box with a yellow panel (level 11 room 12); 406 rubber duck
// (level 10 room 18); 881 wooden table (level 8 room 61); 949, 950 colored
// fabric over a beam (HOG HEAVEN room 41).
static constexpr unsigned sign_never_types[]={213,399,406,881,949,950};
static bool sign_never(unsigned type) {
    for(unsigned t:sign_never_types) if(t==type) return true;
    return false;
}
struct SignCand {double p[3];double rgb[3];double radius,glow;unsigned type,room;bool animated,signal=false;std::vector<PropRef> props;};
static std::vector<SignCand> level_lamps_signs(std::vector<uint32_t>* neon=nullptr) {
    std::vector<SignCand> out;
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c),types=psx_mod_read_word(0x800d2660);
    if(!rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) return out;
    const bool types_ok=types>=0x80010000u && types<0x80200000u-0x7428u && !(types&3);
    std::vector<uint16_t> vram(1024*512);
    for(int y=0;y<512;++y) for(int x=0;x<1024;++x) vram[y*1024+x]=gpu_vram_peek(x,y);
    auto texel=[&](int x,int y){return vram[(y&511)*1024+(x&1023)];};
    struct Tex {double w=0,n=0,dark=0,neon=0,col[3]={0,0,0},hw[12]={},hrgb[12][3]={};};
    std::map<std::array<uint32_t,3>,Tex> texes;
    auto tex_score=[&](uint32_t t1,uint32_t t2,uint32_t t3,unsigned nc)->const Tex& {
        const std::array<uint32_t,3> key{t1,t2&0x1ffffffu,nc==4?t3:t3&0xffffu};
        if(auto it=texes.find(key);it!=texes.end()) return it->second;
        Tex& t=texes[key];
        const uint32_t clut=t1>>16,tp=(t2>>16)&0x1ff;
        const uint32_t uv[4]={t1&0xffff,t2&0xffff,t3&0xffff,t3>>16};
        int u0=255,u1=0,v0=255,v1=0;
        for(unsigned i=0;i<nc;++i) {u0=std::min<int>(u0,uv[i]&0xff);u1=std::max<int>(u1,uv[i]&0xff);v0=std::min<int>(v0,uv[i]>>8);v1=std::max<int>(v1,uv[i]>>8);}
        const int tx=(tp&0xf)*64,ty=((tp>>4)&1)*256,depth=(tp>>7)&3,cx=(clut&0x3f)*16,cy=(clut>>6)&0x1ff;
        for(int v=v0;v<=v1;++v) for(int u=u0;u<=u1;++u) {
            uint16_t c;
            if(depth==0) c=texel(cx+((texel(tx+u/4,ty+v)>>(4*(u&3)))&0xf),cy);
            else if(depth==1) c=texel(cx+((texel(tx+u/2,ty+v)>>(8*(u&1)))&0xff),cy);
            else c=texel(tx+u,ty+v);
            t.n+=1;
            const double r=(c&31)/31.0,g=((c>>5)&31)/31.0,b=((c>>10)&31)/31.0,mx=std::max({r,g,b}),mn=std::min({r,g,b});
            if(mx<0.2) t.dark+=1;
            if(!c) continue;
            if(mx>=0.7 && (mx-mn)/mx>=0.5) {
                // Flame colors (orange to yellow, hue 12-70 degrees) are lanterns
                // and torches, not neon.
                const double d=mx-mn,hue=mx==r?std::fmod(60*(g-b)/d+360,360.0):mx==g?60*(b-r)/d+120:60*(r-g)/d+240;
                if(hue<12 || hue>70) t.neon+=1;
            }
            const double sat=mx>0?(mx-mn)/mx:0;
            const double k=lamp_ss(0.75,0.95,mx)*lamp_ss(0.6,0.9,sat);
            t.w+=k;t.col[0]+=k*r;t.col[1]+=k*g;t.col[2]+=k*b;
            if(const double h=lamp_ss(0.6,0.9,mx)*lamp_ss(0.3,0.6,sat);h>0) {
                const double d=mx-mn;
                double hue=mx==r?std::fmod((g-b)/d+6,6.0):mx==g?(b-r)/d+2:(r-g)/d+4;  // 0-6
                const int bin=std::clamp((int)(hue*2),0,11);
                t.hw[bin]+=h;t.hrgb[bin][0]+=h*r;t.hrgb[bin][1]+=h*g;t.hrgb[bin][2]+=h*b;
            }
        }
        return t;
    };
    // Per mesh, in model space: glowing area, its weighted center, outward
    // direction and color.
    struct Glow {std::vector<uint32_t> neon;double e=0,animated=0,c[3]={0,0,0},out[3]={0,0,0},col[3]={0,0,0},hw[12]={},hrgb[12][3]={};};
    std::map<uint32_t,Glow> meshes;
    auto mesh_glow=[&](uint32_t mesh)->const Glow& {
        if(auto it=meshes.find(mesh);it!=meshes.end()) return it->second;
        Glow& g=meshes[mesh];
        const unsigned nv=psx_mod_read_byte(mesh+6);
        const uint32_t vp=psx_mod_read_word(mesh+0x10);uint32_t cur=psx_mod_read_word(mesh+0x14);
        if(!nv || vp<0x80010000u || vp>0x80200000u-8*nv || (vp&3)) return g;
        for(unsigned guard=0;guard<256;++guard) {
            if(cur<0x80010000u || cur>0x801ffffcu || (cur&3)) break;
            const uint32_t header=psx_mod_read_word(cur);cur+=4;
            const uint32_t type=header&0xffff,n=header>>16;
            if(type==0xff) break;
            unsigned size=0;
            switch(type) {case 0x20: case 0x28: size=8;break;case 0x30: case 0x38: size=12;break;case 0x24: case 0x2c: size=16;break;case 0x34: case 0x3c: size=20;break;}
            if(!size || !n || n>4096 || cur>0x80200000u-n*size) break;
            for(uint32_t k=0;k<n;++k,cur+=size) {
                if(type!=0x24 && type!=0x2c && type!=0x34 && type!=0x3c) continue;
                const uint32_t word=psx_mod_read_word(cur);
                uint32_t t1=psx_mod_read_word(cur+4),t2=psx_mod_read_word(cur+8),t3=psx_mod_read_word(cur+12);
                const bool animated=(t2>>25)&0x20;
                if(animated) {
                    // D55: the mesh's own animation table (+0x0c, the one the
                    // object renderer puts at ctx+0x60), else the last drawn.
                    uint32_t anim=psx_mod_read_word(mesh+0x0c);
                    if(!signal_ram_ok(anim,16)) anim=near_clip_object_animation();
                    if(!anim) continue;
                    const uint32_t frame=psx_mod_read_word(anim+(t1>>16)*16+8);
                    if(frame<0x80010000u || frame>0x801ffff8u || (frame&3)) continue;
                    uint32_t s1=psx_mod_read_word(frame),s2=psx_mod_read_word(frame+4);
                    // D55: scored on the animation's brightest frame, so a
                    // flashing light is found whichever frame shows now.
                    if(anim==psx_mod_read_word(mesh+0x0c)) {
                        const SignalFace sf{t1,t2,t3,(type&8)?4u:3u,1.0};double best=-1;
                        for(const auto& fr:signal_frames(anim+(t1>>16)*16))
                            if(const double e=signal_face_glow(sf,fr[0],fr[1]).e;e>best) {best=e;s1=fr[0];s2=fr[1];}
                    }
                    const uint32_t s4=s1&0xffff;
                    t2=(t2&0xffff)+((s2&0xffff0000u)|s4);t1=(t1&0xffff)+s1;t3=t3+((s4<<16)|s4);
                }
                const unsigned nc=(type&8)?4:3;
                double P[4][3];bool bad=false;
                for(unsigned j=0;j<nc;++j) {
                    const unsigned i=(word>>(8*j))&0xff;if(i>=nv) {bad=true;break;}
                    for(int a=0;a<3;++a) P[j][a]=(int16_t)psx_mod_read_half(vp+8*i+2*a);
                }
                if(bad) continue;
                auto cross=[&](const double* a,const double* b,const double* c,double* o) {
                    const double u[3]={b[0]-a[0],b[1]-a[1],b[2]-a[2]},v[3]={c[0]-a[0],c[1]-a[1],c[2]-a[2]};
                    o[0]+=u[1]*v[2]-u[2]*v[1];o[1]+=u[2]*v[0]-u[0]*v[2];o[2]+=u[0]*v[1]-u[1]*v[0];
                };
                double nn[3]={0,0,0};cross(P[0],P[1],P[2],nn);if(nc==4) cross(P[1],P[3],P[2],nn);
                const double len=std::sqrt(nn[0]*nn[0]+nn[1]*nn[1]+nn[2]*nn[2]);
                if(len<1) continue;
                const Tex& t=tex_score(t1,t2,t3,nc);
                // Hue votes come from every textured face of the prop.
                const double per=t.n>0?len/2/t.n:0;
                for(int b=0;b<12;++b) {g.hw[b]+=per*t.hw[b];for(int a=0;a<3;++a) g.hrgb[b][a]+=per*t.hrgb[b][a];}
                // Neon on a dark ground (40% of texels below 0.2, 10% at
                // max 0.7 and saturation 0.5): a neon sign (see below).
                if(!animated && t.n>=64 && t.dark>=0.4*t.n && t.neon>=0.1*t.n) g.neon.push_back(cur); // flames (animated) are not signs
                double frac=t.n>0?t.w/t.n:0;
                if(frac>=0.01 && t.dark>=0.4*t.n) frac=std::min(1.0,frac*3);
                if(frac<0.05) continue;
                const double e=len/2*frac;
                for(int a=0;a<3;++a) {
                    double c=0;for(unsigned j=0;j<nc;++j) c+=P[j][a];
                    g.c[a]+=e*c/nc;g.out[a]-=e*nn[a]/len;g.col[a]+=e*t.col[a]/t.w;
                }
                g.e+=e;if(animated) g.animated+=e;
            }
        }
        if(g.e>0) for(int a=0;a<3;++a) {g.c[a]/=g.e;g.out[a]/=g.e;g.col[a]/=g.e;}
        int top=0;for(int b=1;b<12;++b) if(g.hw[b]>g.hw[top]) top=b;
        if(g.hw[top]>0) {
            double w=0,c[3]={0,0,0};
            for(int b:{(top+11)%12,top,(top+1)%12}) {w+=g.hw[b];for(int a=0;a<3;++a) c[a]+=g.hrgb[b][a];}
            for(int a=0;a<3;++a) g.col[a]=c[a]/w;
        }
        return g;
    };
    std::set<uint32_t> seen;
    for(uint32_t r=0;r<rooms;++r) for(uint32_t head_at:{0x48u,0x4cu}) {
        uint32_t node=psx_mod_read_word(table+88*r+head_at);
        for(unsigned guard=0;node && guard<1024;++guard) {
            if(node<0x80010000u || node>0x801ffff0u || (node&3)) break;
            const uint32_t o=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            if(o<0x80010000u || o>0x801fff00u || (o&3) || !seen.insert(o).second) continue;
            if(psx_mod_read_byte(o+0x14)!=1) continue;               // static props only
            const unsigned type=psx_mod_read_half(o+0x2c);
            if(types_ok && type<0x7428u/28 && (psx_mod_read_word(types+28*type)&0x20000000u)) continue; // pickups
            const uint32_t mesh=psx_mod_read_word(o+0x44);
            if(mesh<0x80010000u || mesh>0x801ffff0u || (mesh&3)) continue;
            if(prop_light_lit_mesh && prop_light_lit_mesh(mesh)) continue;   // D41X: lit by prop_lights.cpp (the fire barrel)
            const Glow& g=mesh_glow(mesh);
            if(neon) neon->insert(neon->end(),g.neon.begin(),g.neon.end());
            if(std::getenv("DNTTK_LAMP_TRACE") && !g.neon.empty())
                std::fprintf(stderr,"[TTK lamp]   prop %08x type %u mesh %08x: %zu neon faces (first %08x)\n",o,type,mesh,g.neon.size(),g.neon[0]);
            if(std::getenv("DNTTK_LAMP_TRACE") && g.e>0)
                std::fprintf(stderr,"[TTK lamp]   prop %08x type %u room %u glow %.0f animated %.0f (table %08x)\n",o,type,r,g.e,g.animated,near_clip_object_animation());
            // D55: a light that flashes on and off (the red over-road
            // traffic lights, 2339) is a light at half the glow.
            if(sign_never(type)) continue;   // D57V
            const bool flashes=g.animated*2>g.e && signal_mesh_flashes(mesh);
            if(g.e<(flashes?sign_min_glow/2:sign_min_glow)) continue;
            // Model to world: yaw +0x1c (4096 a turn, 0 = +Z, 1024 = +X).
            const double a=(int16_t)psx_mod_read_half(o+0x1c)*(2*3.14159265358979/4096),ca=std::cos(a),sa=std::sin(a);
            auto rot=[&](const double* v,double* w){w[0]=v[0]*ca+v[2]*sa;w[1]=v[1];w[2]=-v[0]*sa+v[2]*ca;};
            double c[3],dir[3];rot(g.c,c);rot(g.out,dir);
            const double dl=std::sqrt(dir[0]*dir[0]+dir[1]*dir[1]+dir[2]*dir[2]);
            SignCand s{};s.type=type;s.room=r;s.glow=g.e;s.animated=g.animated*2>g.e;s.props.push_back(prop_ref(o));
            s.signal=flashes;   // D55: a traffic light
            for(int k=0;k<3;++k) s.p[k]=(int32_t)psx_mod_read_word(o+4+4*k)+c[k]+(dl>0.3?dir[k]/dl*sign_offset:0);
            {const double org[3]={(double)(int32_t)psx_mod_read_word(o+4),(double)(int32_t)psx_mod_read_word(o+8),(double)(int32_t)psx_mod_read_word(o+12)};
             lamp_off_wall(org,s.p);}   // D41E
            const double m=std::max({g.col[0],g.col[1],g.col[2],1e-6});
            for(int k=0;k<3;++k) s.rgb[k]=g.col[k]/m;
            s.radius=std::clamp(1200+6*std::sqrt(g.e),1500.0,5000.0);
            out.push_back(s);
        }
    }
    // Props stacked in one place (a tube light drawn twice) give one lamp.
    for(size_t i=0;i<out.size();++i) for(size_t j=i+1;j<out.size();) {
        double d=0,dc=0;for(int k=0;k<3;++k) {d+=(out[i].p[k]-out[j].p[k])*(out[i].p[k]-out[j].p[k]);dc+=std::fabs(out[i].rgb[k]-out[j].rgb[k]);}
        if(d<600.0*600.0 && dc<0.35) {
            const double t=out[i].glow+out[j].glow;
            for(int k=0;k<3;++k) {out[i].p[k]=(out[i].p[k]*out[i].glow+out[j].p[k]*out[j].glow)/t;out[i].rgb[k]=(out[i].rgb[k]*out[i].glow+out[j].rgb[k]*out[j].glow)/t;}
            out[i].radius=std::max(out[i].radius,out[j].radius);out[i].glow=t;
            out[i].props.insert(out[i].props.end(),out[j].props.begin(),out[j].props.end());out.erase(out.begin()+j);
        } else ++j;
    }
    return out;
}
// D50A: the neon sign set, built off the game thread. The level-start pass
// above (level_lamps_signs with a neon list) also finds lamps, casts rays and
// read every VRAM texel and RAM word through the emulator on the game thread:
// 20-70 ms once per level start. This scanner only finds the neon faces
// (the same rule: static props, textured non-animated faces, 64+ texels, 40%
// dark and 10% neon) from a copy of main RAM and VRAM taken in one step, and
// runs on its own thread; the game thread polls for the result.
struct NeonSnapshot {std::vector<uint8_t> ram;std::vector<uint16_t> vram;};
// D41AC: glow, the meshes of static props whose glowing area reaches
// sign_min_glow by the sign-lamp weights above (non-animated faces): signs
// and lit panels such as an EXIT box, which keep the shader's emitter rule
// as light fixtures do (near_clip_set_glow_meshes).
struct NeonResult {std::vector<uint32_t> faces,glow;};
static NeonResult neon_scan(const NeonSnapshot& s) {
    NeonResult res;std::vector<uint32_t>& neon=res.faces;
    auto ok=[](uint32_t a,uint32_t n){return a>=0x80010000u && a<=0x80200000u-n;};
    auto rb=[&](uint32_t a)->uint32_t{return s.ram[a&0x1fffff];};
    auto rh=[&](uint32_t a)->uint32_t{a&=0x1ffffe;return s.ram[a]|s.ram[a+1]<<8;};
    auto rw=[&](uint32_t a)->uint32_t{a&=0x1ffffc;return s.ram[a]|s.ram[a+1]<<8|s.ram[a+2]<<16|(uint32_t)s.ram[a+3]<<24;};
    auto texel=[&](int x,int y){return s.vram[(y&511)*1024+(x&1023)];};
    const uint32_t table=rw(0x800da454),rooms=rw(0x800da47c),types=rw(0x800d2660);
    if(!rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) return res;
    const bool types_ok=types>=0x80010000u && types<0x80200000u-0x7428u && !(types&3);
    // Per texture window: is it neon on a dark ground, and its glowing
    // fraction by the sign-lamp weights (D41AC)?
    struct TexN {bool neon=false;double frac=0;};
    std::map<std::array<uint32_t,3>,TexN> texes;
    auto tex_neon=[&](uint32_t t1,uint32_t t2,uint32_t t3,unsigned nc)->TexN {
        const std::array<uint32_t,3> key{t1,t2&0x1ffffffu,nc==4?t3:t3&0xffffu};
        if(auto it=texes.find(key);it!=texes.end()) return it->second;
        const uint32_t clut=t1>>16,tp=(t2>>16)&0x1ff;
        const uint32_t uv[4]={t1&0xffff,t2&0xffff,t3&0xffff,t3>>16};
        int u0=255,u1=0,v0=255,v1=0;
        for(unsigned i=0;i<nc;++i) {u0=std::min<int>(u0,uv[i]&0xff);u1=std::max<int>(u1,uv[i]&0xff);v0=std::min<int>(v0,uv[i]>>8);v1=std::max<int>(v1,uv[i]>>8);}
        const int tx=(tp&0xf)*64,ty=((tp>>4)&1)*256,depth=(tp>>7)&3,cx=(clut&0x3f)*16,cy=(clut>>6)&0x1ff;
        double n=0,dark=0,ne=0,w=0;
        for(int v=v0;v<=v1;++v) for(int u=u0;u<=u1;++u) {
            uint16_t c;
            if(depth==0) c=texel(cx+((texel(tx+u/4,ty+v)>>(4*(u&3)))&0xf),cy);
            else if(depth==1) c=texel(cx+((texel(tx+u/2,ty+v)>>(8*(u&1)))&0xff),cy);
            else c=texel(tx+u,ty+v);
            n+=1;
            const double r=(c&31)/31.0,g=((c>>5)&31)/31.0,b=((c>>10)&31)/31.0,mx=std::max({r,g,b}),mn=std::min({r,g,b});
            if(mx<0.2) dark+=1;
            if(!c) continue;
            if(mx>=0.7 && (mx-mn)/mx>=0.5) {
                const double d=mx-mn,hue=mx==r?std::fmod(60*(g-b)/d+360,360.0):mx==g?60*(b-r)/d+120:60*(r-g)/d+240;
                if(hue<12 || hue>70) ne+=1;
            }
            const double sat=mx>0?(mx-mn)/mx:0;
            w+=lamp_ss(0.75,0.95,mx)*lamp_ss(0.6,0.9,sat);
        }
        TexN t;t.neon=n>=64 && dark>=0.4*n && ne>=0.1*n;
        t.frac=n>0?w/n:0;if(t.frac>=0.01 && dark>=0.4*n) t.frac=std::min(1.0,t.frac*3);
        return texes[key]=t;
    };
    struct MeshN {std::vector<uint32_t> faces;double e=0;};
    std::map<uint32_t,MeshN> meshes;
    auto mesh_neon=[&](uint32_t mesh)->const MeshN& {
        if(auto it=meshes.find(mesh);it!=meshes.end()) return it->second;
        MeshN& mn=meshes[mesh];std::vector<uint32_t>& out=mn.faces;
        const unsigned nv=rb(mesh+6);
        const uint32_t vp=rw(mesh+0x10);uint32_t cur=rw(mesh+0x14);
        if(!nv || vp<0x80010000u || vp>0x80200000u-8*nv || (vp&3)) return mn;
        for(unsigned guard=0;guard<256;++guard) {
            if(cur<0x80010000u || cur>0x801ffffcu || (cur&3)) break;
            const uint32_t header=rw(cur);cur+=4;
            const uint32_t type=header&0xffff,n=header>>16;
            if(type==0xff) break;
            unsigned size=0;
            switch(type) {case 0x20: case 0x28: size=8;break;case 0x30: case 0x38: size=12;break;case 0x24: case 0x2c: size=16;break;case 0x34: case 0x3c: size=20;break;}
            if(!size || !n || n>4096 || cur>0x80200000u-n*size) break;
            for(uint32_t k=0;k<n;++k,cur+=size) {
                if(type!=0x24 && type!=0x2c && type!=0x34 && type!=0x3c) continue;
                const uint32_t word=rw(cur),t1=rw(cur+4),t2=rw(cur+8),t3=rw(cur+12);
                if((t2>>25)&0x20) continue;                      // animated: flames, not signs
                const unsigned nc=(type&8)?4:3;
                double P[4][3];bool bad=false;
                for(unsigned j=0;j<nc;++j) {
                    const unsigned i=(word>>(8*j))&0xff;if(i>=nv) {bad=true;break;}
                    for(int a=0;a<3;++a) P[j][a]=(int16_t)rh(vp+8*i+2*a);
                }
                if(bad) continue;
                double nn[3]={0,0,0};
                auto cross=[&](const double* a,const double* b,const double* c) {
                    const double u[3]={b[0]-a[0],b[1]-a[1],b[2]-a[2]},v[3]={c[0]-a[0],c[1]-a[1],c[2]-a[2]};
                    nn[0]+=u[1]*v[2]-u[2]*v[1];nn[1]+=u[2]*v[0]-u[0]*v[2];nn[2]+=u[0]*v[1]-u[1]*v[0];
                };
                cross(P[0],P[1],P[2]);if(nc==4) cross(P[1],P[3],P[2]);
                const double len=std::sqrt(nn[0]*nn[0]+nn[1]*nn[1]+nn[2]*nn[2]);
                if(len<1) continue;
                const TexN t=tex_neon(t1,t2,t3,nc);
                if(t.neon) out.push_back(cur);
                if(t.frac>=0.05) mn.e+=len/2*t.frac;   // D41AC: as mesh_glow
            }
        }
        return mn;
    };
    std::set<uint32_t> seen;
    for(uint32_t r=0;r<rooms;++r) for(uint32_t head_at:{0x48u,0x4cu}) {
        uint32_t node=rw(table+88*r+head_at);
        for(unsigned guard=0;node && guard<1024;++guard) {
            if(node<0x80010000u || node>0x801ffff0u || (node&3)) break;
            const uint32_t o=rw(node+8);node=rw(node+4);
            if(o<0x80010000u || o>0x801fff00u || (o&3) || !seen.insert(o).second) continue;
            if(rb(o+0x14)!=1) continue;                         // static props only
            const unsigned type=rh(o+0x2c);
            if(types_ok && type<0x7428u/28 && (rw(types+28*type)&0x20000000u)) continue; // pickups
            const uint32_t mesh=rw(o+0x44);
            if(mesh<0x80010000u || mesh>0x801ffff0u || (mesh&3)) continue;
            const MeshN& f=mesh_neon(mesh);
            neon.insert(neon.end(),f.faces.begin(),f.faces.end());
            if(f.e>=sign_min_glow) res.glow.push_back(mesh);
            if(std::getenv("DNTTK_NEON_TRACE") && (f.e>0 || !f.faces.empty()))
                std::fprintf(stderr,"[TTK neon] prop %08x type %u room %u mesh %08x at %d %d %d: neon faces %zu, glow %.0f%s\n",o,type,r,mesh,
                             (int)rw(o+4),(int)rw(o+8),(int)rw(o+12),f.faces.size(),f.e,f.e>=sign_min_glow?" (glowing prop)":"");
        }
    }
    (void)ok;
    return res;
}
// Removes lamps whose note starts with prefix; returns how many are left.
static size_t level_lamps_drop_notes(const char* prefix) {
    const size_t n=std::strlen(prefix);
    level_lamps.erase(std::remove_if(level_lamps.begin(),level_lamps.end(),[&](const LevelLamp& l){return !l.note.compare(0,n,prefix);}),level_lamps.end());
    level_lamp_selected=-1;
    return level_lamps.size();
}

// D54 "lamp bind all": gives each lamp that names its prop type ("sign type
// N", "type N") and has no props yet the props it belongs to, on a level as
// loaded (every prop standing). The scans put a lamp at the same place in
// the model of every prop of one type, so per type: the median model-space
// offset from each lamp to its nearest prop, then each lamp takes every prop
// of that type that would put its lamp within 700 of it (a stack). Returns
// lamps bound; unbound counts lamps of a type with no fit.
static size_t level_lamps_bind_all(unsigned& unbound) {
    unbound=0;
    const PropSnapshot& snap=prop_snapshot_take(true);
    if(!snap.valid) return 0;
    auto yaw_of=[](const PropRef& r){return (int16_t)psx_mod_read_half(r.o+0x1c)*(2*3.14159265358979/4096);};
    std::map<unsigned,std::vector<unsigned>> by_type;
    for(unsigned i=0;i<level_lamps.size();++i) {
        const LevelLamp& l=level_lamps[i];
        if(!l.props.empty()) continue;
        const size_t at=l.note.find("type ");
        if(at==std::string::npos) continue;
        by_type[(unsigned)std::atoi(l.note.c_str()+at+5)].push_back(i);
    }
    size_t bound=0;
    for(const auto& [type,lamps]:by_type) {
        std::vector<const PropRef*> cands;
        for(const PropRef& r:snap.standing) if(r.type==type) cands.push_back(&r);
        if(cands.empty()) {unbound+=lamps.size();continue;}
        std::vector<double> off[3];
        for(unsigned i:lamps) {
            const LevelLamp& l=level_lamps[i];const PropRef* best=nullptr;double bd=1e300;
            for(const PropRef* r:cands) {double d=0;for(int k=0;k<3;++k) d+=(l.p[k]-r->p[k])*(l.p[k]-r->p[k]);if(d<bd) {bd=d;best=r;}}
            const double a=yaw_of(*best),ca=std::cos(a),sa=std::sin(a),w[3]={l.p[0]-best->p[0],l.p[1]-best->p[1],l.p[2]-best->p[2]};
            off[0].push_back(w[0]*ca-w[2]*sa);off[1].push_back(w[1]);off[2].push_back(w[0]*sa+w[2]*ca);
        }
        double m[3];
        for(int k=0;k<3;++k) {std::sort(off[k].begin(),off[k].end());m[k]=off[k][off[k].size()/2];}
        for(unsigned i:lamps) {
            LevelLamp& l=level_lamps[i];std::vector<PropRef> mine;
            for(const PropRef* r:cands) {
                const double a=yaw_of(*r),ca=std::cos(a),sa=std::sin(a);
                const double e[3]={r->p[0]+m[0]*ca+m[2]*sa,r->p[1]+m[1],r->p[2]-m[0]*sa+m[2]*ca};
                double d=0;for(int k=0;k<3;++k) d+=(l.p[k]-e[k])*(l.p[k]-e[k]);
                if(d<700.0*700.0) mine.push_back(*r);
            }
            if(mine.empty()) {++unbound;std::fprintf(stderr,"[TTK lamp]   bind: lamp %u (%s) fits no prop of type %u\n",i,l.note.c_str(),type);continue;}
            level_lamp_set_props(l,mine);++bound;
        }
    }
    return bound;
}

// The aim point: where the view meets the world within 12000, backed off 250
// toward the eye; 1500 ahead when nothing is hit.
static void level_lamp_aim(CPUState* cpu,double out[3]) {
    double eye[3],fwd[3],end[3],hit[3];
    for(int i=0;i<3;++i) {
        eye[i]=(int32_t)psx_mod_read_word(camera+0x14+4*i);
        fwd[i]=(int16_t)psx_mod_read_half(camera+0x20+2*(6+i))/4096.0;
        end[i]=eye[i]+fwd[i]*12000;
    }
    int kind=0;
    if(view_segment_query(cpu,eye,end,hit,kind) && kind) {for(int i=0;i<3;++i) out[i]=hit[i]-fwd[i]*250;}
    else for(int i=0;i<3;++i) out[i]=eye[i]+fwd[i]*1500;
}
static void level_lamp_select(int i) {level_lamp_selected=i;level_lamp_flash_until=light_ticks+75;}
static void level_lamp_notice(const char* fmt,...) {
    char b[160];va_list ap;va_start(ap,fmt);std::vsnprintf(b,sizeof b,fmt,ap);va_end(ap);
    input_notice(b);
}
static void level_lamp_describe(char* b,size_t n,unsigned i) {
    const LevelLamp& l=level_lamps[i];
    std::snprintf(b,n,"lamp %u: %.2f %.2f %.2f r %.0f x%.2f %s at %.0f %.0f %.0f%s%s",i,l.rgb[0],l.rgb[1],l.rgb[2],l.radius,l.k,
                  lamp_style_text(l).c_str(),l.p[0],l.p[1],l.p[2],l.note.empty()?"":" - ",l.note.c_str());
}
static void level_lamp_snapshot() {
    std::vector<std::string> rows;char b[200];
    for(unsigned i=0;i<level_lamps.size();++i) {level_lamp_describe(b,sizeof b,i);rows.push_back(b);}
    std::lock_guard<std::mutex> g(level_lamp_mutex);level_lamp_listing.swap(rows);level_lamp_listing_level=level_lamps_level;
}
// One queued editor command on the game thread.
static void level_lamp_run(CPUState* cpu,const std::string& cmd) {
    char verb[16]={0};const char* rest=cmd.c_str();
    int used=0;std::sscanf(rest,"%15s%n",verb,&used);rest+=used;while(*rest==' ')++rest;
    const bool sel=level_lamp_selected>=0 && level_lamp_selected<(int)level_lamps.size();
    LevelLamp* s=sel?&level_lamps[level_lamp_selected]:nullptr;
    char b[200];
    auto need_sel=[&]{if(!s) level_lamp_notice("Lamp: none selected (lamp pick / lamp add)");return s!=nullptr;};
    if(!std::strcmp(verb,"ambient")) relit_console(rest);   // D41E
    else if(!std::strcmp(verb,"club")) club_console(rest);   // D57J
    else if(!std::strcmp(verb,"apartment")) apt_console(rest);   // D57L
    else if(!std::strcmp(verb,"nave")) nave_console(rest);   // D57X
    else if(!std::strcmp(verb,"drill")) drill_console(rest);   // D45
    else if(!std::strcmp(verb,"add") || !std::strcmp(verb,"here")) {
        LevelLamp l{};l.rgb[0]=1.0f;l.rgb[1]=0.85f;l.rgb[2]=0.6f;l.radius=4000;l.k=1;l.style=lamp_steady;
        if(s) {for(int i=0;i<3;++i) l.rgb[i]=s->rgb[i];l.radius=s->radius;l.k=s->k;l.style=s->style;}
        float r,g,bl;double rad;const int n=std::sscanf(rest,"%f %f %f %lf",&r,&g,&bl,&rad);
        if(n>=3) {l.rgb[0]=r;l.rgb[1]=g;l.rgb[2]=bl;}
        if(n>=4) l.radius=std::clamp(rad,300.0,30000.0);
        if(verb[0]=='h') {for(int i=0;i<3;++i) l.p[i]=(int32_t)psx_mod_read_word(player+4+4*i);l.p[1]-=900;}
        else level_lamp_aim(cpu,l.p);
        l.room=-2;level_lamps.push_back(l);level_lamp_select((int)level_lamps.size()-1);level_lamps_dirty=true;
        level_lamp_describe(b,sizeof b,level_lamp_selected);level_lamp_notice("Lamp added: %s",b);
    } else if(!std::strcmp(verb,"pick")) {
        int want=-1;
        if(*rest) want=std::atoi(rest);
        else {
            double aim[3];level_lamp_aim(cpu,aim);double best=1e18;
            for(unsigned i=0;i<level_lamps.size();++i) {
                double d=0;for(int k=0;k<3;++k) d+=(level_lamps[i].p[k]-aim[k])*(level_lamps[i].p[k]-aim[k]);
                if(d<best) {best=d;want=(int)i;}
            }
        }
        if(want<0 || want>=(int)level_lamps.size()) {level_lamp_notice("Lamp: no lamp to pick");return;}
        level_lamp_select(want);level_lamp_describe(b,sizeof b,want);level_lamp_notice("Lamp picked: %s",b);
    } else if(!std::strcmp(verb,"move")) {
        if(!need_sel()) return;
        level_lamp_aim(cpu,s->p);s->room=-2;level_lamps_dirty=true;level_lamp_select(level_lamp_selected);
        level_lamp_describe(b,sizeof b,level_lamp_selected);level_lamp_notice("Lamp moved: %s",b);
    } else if(!std::strcmp(verb,"nudge")) {
        if(!need_sel()) return;
        double d[3]={0,0,0};std::sscanf(rest,"%lf %lf %lf",&d[0],&d[1],&d[2]);
        for(int i=0;i<3;++i) s->p[i]+=std::clamp(d[i],-8000.0,8000.0);
        s->room=-2;
        level_lamps_dirty=true;level_lamp_select(level_lamp_selected);
        level_lamp_describe(b,sizeof b,level_lamp_selected);level_lamp_notice("Lamp: %s",b);
    } else if(!std::strcmp(verb,"color") || !std::strcmp(verb,"colour")) {
        if(!need_sel()) return;
        float r,g,bl;if(std::sscanf(rest,"%f %f %f",&r,&g,&bl)!=3) {level_lamp_notice("Lamp: lamp color <r> <g> <b> (0-4)");return;}
        s->rgb[0]=std::clamp(r,0.0f,4.0f);s->rgb[1]=std::clamp(g,0.0f,4.0f);s->rgb[2]=std::clamp(bl,0.0f,4.0f);level_lamps_dirty=true;
        level_lamp_describe(b,sizeof b,level_lamp_selected);level_lamp_notice("Lamp: %s",b);
    } else if(!std::strcmp(verb,"radius")) {
        if(!need_sel()) return;
        s->radius=std::clamp(std::atof(rest),300.0,30000.0);level_lamps_dirty=true;level_lamp_select(level_lamp_selected);
        level_lamp_describe(b,sizeof b,level_lamp_selected);level_lamp_notice("Lamp: %s",b);
    } else if(!std::strcmp(verb,"power")) {
        if(!need_sel()) return;
        s->k=(float)std::clamp(std::atof(rest),0.0,4.0);level_lamps_dirty=true;
        level_lamp_describe(b,sizeof b,level_lamp_selected);level_lamp_notice("Lamp: %s",b);
    } else if(!std::strcmp(verb,"style")) {
        if(!need_sel()) return;
        LevelLamp t=*s;
        if(!lamp_style_parse(rest,t)) {level_lamp_notice("Lamp: styles steady flicker pulse candle strobe broken signal wave [phase 0-31] [depth 0-1] duke [hitag] [lit shade] [unlit shade]");return;}
        s->style=t.style;s->phase=t.phase;s->depth=t.depth;s->duke_hitag=t.duke_hitag;s->duke_on=t.duke_on;s->duke_off=t.duke_off;level_lamps_dirty=true;level_lamp_flash_until=0;
        level_lamp_describe(b,sizeof b,level_lamp_selected);level_lamp_notice("Lamp: %s",b);
    } else if(!std::strcmp(verb,"note")) {
        if(!need_sel()) return;
        const std::vector<PropRef> keep=s->props;
        s->note=rest;level_lamp_set_props(*s,keep);level_lamps_dirty=true;level_lamp_notice("Lamp %d note: %s",level_lamp_selected,s->note.c_str());
    } else if(!std::strcmp(verb,"bind") && !std::strcmp(rest,"all")) {
        unsigned unbound=0;const size_t n=level_lamps_bind_all(unbound);
        if(n) level_lamps_dirty=true;
        level_lamp_notice("Lamp bind: %zu lamps now go out with their props, %u fit none (lamp save keeps them)",n,unbound);
        std::fprintf(stderr,"[TTK lamp] bind level %u: %zu bound, %u unbound\n",level_lamps_level,n,unbound);
    } else if(!std::strcmp(verb,"bind")) {
        // The selected lamp goes out with the standing prop nearest the crosshair.
        if(!need_sel()) return;
        double aim[3];level_lamp_aim(cpu,aim);
        const PropSnapshot& snap=prop_snapshot_take(true);
        const PropRef* best=nullptr;double bd=3000.0*3000.0;
        for(const PropRef& r:snap.standing) {double d=0;for(int k=0;k<3;++k) d+=(aim[k]-r.p[k])*(aim[k]-r.p[k]);if(d<bd) {bd=d;best=&r;}}
        if(!best) {level_lamp_notice("Lamp: no standing prop near the crosshair");return;}
        std::vector<PropRef> v=s->props;v.push_back(*best);level_lamp_set_props(*s,v);level_lamps_dirty=true;
        level_lamp_describe(b,sizeof b,level_lamp_selected);level_lamp_notice("Lamp bound: %s",b);
    } else if(!std::strcmp(verb,"unbind")) {
        if(!need_sel()) return;
        level_lamp_set_props(*s,{});level_lamps_dirty=true;
        level_lamp_describe(b,sizeof b,level_lamp_selected);level_lamp_notice("Lamp unbound: %s",b);
    } else if(!std::strcmp(verb,"del")) {
        if(!need_sel()) return;
        level_lamps.erase(level_lamps.begin()+level_lamp_selected);level_lamps_dirty=true;
        level_lamp_notice("Lamp %d deleted (%zu left)",level_lamp_selected,level_lamps.size());level_lamp_selected=-1;
    } else if(!std::strcmp(verb,"save")) {
        std::string error;
        if(level_lamps_save(error)) level_lamp_notice("Lamps saved: %zu to level%02u.lights",level_lamps.size(),level_lamps_level);
        else level_lamp_notice("Lamp save failed: %s",error.c_str());
        std::fprintf(stderr,"[TTK lamp] save level %u: %zu lamps to %s %s\n",level_lamps_level,level_lamps.size(),level_lamps_path_used.c_str(),error.c_str());
    } else if(!std::strcmp(verb,"reload")) {
        level_lamps_load(level_lamps_level);level_lamp_notice("Lamps reloaded: %zu",level_lamps.size());
    } else if(!std::strcmp(verb,"clear")) {
        level_lamps.clear();level_lamp_selected=-1;level_lamps_dirty=true;level_lamp_notice("Lamps cleared (lamp reload undoes, lamp save keeps)");
    } else if(!std::strcmp(verb,"signs")) {
        const std::vector<SignCand> c=level_lamps_signs();
        const size_t kept=level_lamps_drop_notes("sign ");
        // A placed lamp (not from a scan) of a similar color within 2500 of
        // a sign already lights it: placed lamps win.
        const std::vector<LevelLamp> placed=[&]{std::vector<LevelLamp> v;for(const LevelLamp& l:level_lamps) if(l.note.compare(0,9,"scan room")) v.push_back(l);return v;}();
        size_t skipped=0;
        for(const SignCand& k:c) {
            bool covered=false;
            for(const LevelLamp& q:placed) {
                double d=0,dc=0;for(int i=0;i<3;++i) {d+=(q.p[i]-k.p[i])*(q.p[i]-k.p[i]);dc+=std::fabs(q.rgb[i]/std::max({q.rgb[0],q.rgb[1],q.rgb[2],0.01f})-k.rgb[i]);}
                covered|=d<2500.0*2500.0 && dc<0.6;
            }
            if(covered) {++skipped;std::fprintf(stderr,"[TTK lamp]   sign type %u room %u: a placed lamp already lights it\n",k.type,k.room);continue;}
            LevelLamp l{};for(int i=0;i<3;++i) {l.p[i]=std::round(k.p[i]);l.rgb[i]=(float)(std::round(k.rgb[i]*100)/100);}
            // Animated glow: a warm one is a flame (lanterns, torches), the rest neon.
            const bool warm=k.rgb[0]>=0.99 && k.rgb[1]>=0.4 && k.rgb[2]<0.5;
            // D55: a traffic light reaches the street (the over-road ones hang
            // 2000 above it).
            l.radius=std::round(k.signal?std::max(k.radius,3000.0):k.radius);l.k=1.0f;l.style=k.signal?lamp_signal:k.animated?(warm?lamp_candle:lamp_flicker):lamp_steady;
            char note[48];std::snprintf(note,sizeof note,"sign type %u room %u%s",k.type,k.room,k.animated?" animated":"");l.note=note;
            level_lamp_set_props(l,k.props);   // D54: out when they break
            level_lamps.push_back(l);
        }
        level_lamps_dirty=true;
        level_lamp_notice("Lamp signs: %zu glowing props, %zu lamps (%zu lit by placed lamps; %zu other lamps kept; lamp save keeps them)",c.size(),c.size()-skipped,skipped,kept);
        std::fprintf(stderr,"[TTK lamp] signs level %u: %zu lamps, %zu kept\n",level_lamps_level,c.size(),kept);
        for(const SignCand& k:c) std::fprintf(stderr,"[TTK lamp]   sign type %u room %u at %.0f %.0f %.0f rgb %.2f %.2f %.2f glow %.0f r %.0f\n",
                                               k.type,k.room,k.p[0],k.p[1],k.p[2],k.rgb[0],k.rgb[1],k.rgb[2],k.glow,k.radius);
    } else if(!std::strcmp(verb,"scan")) {
        int threshold=170;if(*rest) threshold=std::clamp(std::atoi(rest),96,250);
        const std::vector<ScanCand> c=level_lamps_scan(threshold);
        // D41D1: earlier scan lamps are replaced; placed lamps and sign lamps stay.
        const size_t kept=level_lamps_drop_notes("scan room");
        unsigned waves=0;
        for(const ScanCand& k:c) {
            LevelLamp l{};for(int i=0;i<3;++i) {l.p[i]=std::round(k.p[i]);l.rgb[i]=(float)(std::round(k.rgb[i]*100)/100);}
            l.radius=std::round(k.radius);l.k=0.6f;l.style=lamp_steady;
            // The original light ripples here: follow it where the phases agree.
            const double coherence=k.nw?std::hypot(k.wx,k.wy)/k.nw:0;
            if(k.nw>=6 && k.nw*2>=k.n && coherence>=0.3) {
                l.style=lamp_wave;l.depth=(float)(std::round(std::min(1.0,coherence)*20)/20);
                l.phase=((int)std::lround(std::atan2(k.wy,k.wx)/(2*3.14159265358979)*32)%32+32)%32;++waves;
            }
            char note[32];std::snprintf(note,sizeof note,"scan room %u",k.room);l.note=note;
            level_lamps.push_back(l);
        }
        level_lamps_dirty=true;
        level_lamp_notice("Lamp scan: %zu lamps from the painted light, %u follow its wave (%zu others kept; lamp save keeps them)",c.size(),waves,kept);
        std::fprintf(stderr,"[TTK lamp] scan level %u threshold %d: %zu candidates, %u wave, %zu kept\n",level_lamps_level,threshold,c.size(),waves,kept);
    }
    level_lamp_snapshot();
}
// D57F (prop_lights.h level_lamp_bound): is a lamp bound to this prop here,
// and else what does the level's lamp for this prop type look like.
static int level_lamp_bound_to(uint16_t type,const int32_t p[3],BoundLamp* like) {
    if(level_lamps_level!=psx_mod_read_word(0x800be570)) return -1;
    int found=0;
    for(const LevelLamp& l:level_lamps) for(const PropRef& r:l.props) {
        if(r.type!=type) continue;
        if(r.p[0]==p[0] && r.p[1]==p[1] && r.p[2]==p[2]) return 2;
        if(!found && like) {
            for(int c=0;c<3;++c) {like->rgb[c]=l.rgb[c];like->off[c]=(float)(l.p[c]-r.p[c]);}
            like->radius=(float)l.radius;like->k=l.k;
        }
        found=1;
    }
    return found;
}
static bool lamp_bake_is_active();   // lamp_bake.inc
// D57F: with LIGHTING ORIGINAL the neon scan (and its VRAM snapshot) never
// runs, so its async snapshot slot is free: one of our own a level, for the
// renderer's palette checks (near_clip_set_vram). Game thread.
static void level_vram_share_update() {
    static std::shared_ptr<std::vector<uint16_t>> pending;static uint32_t pending_level=~0u,seen_level=~0u,seen_loads=~0u,since=0,ticks=0;
    ++ticks;
    if(lights_enabled() || !world_lit_context()) {pending.reset();return;}
    const unsigned level=psx_mod_read_word(0x800be570),loads=psx_mod_savestate_loads();
    if(level!=seen_level || loads!=seen_loads) {seen_level=level;seen_loads=loads;since=ticks;pending.reset();}
    if(!pending) {
        if(near_clip_has_vram(level) || ticks-since<45) return;   // a moment after the load, as the neon scan
        pending=std::make_shared<std::vector<uint16_t>>(1024*512);pending_level=level;
        if(!gpu_vram_copy_async(pending->data(),1)) return;
    } else if(!gpu_vram_copy_async(pending->data(),0)) return;
    near_clip_set_vram(std::move(pending),level);pending.reset();
}
// Game thread, beside spawn_update (same guards for the aim query).
static void level_lamps_update(CPUState* cpu) {
    if(!lights_enabled() || !world_lit_context()) return;
    const unsigned level=psx_mod_read_word(0x800be570);
    if(level!=level_lamps_level) {level_lamps_load(level);level_lamp_snapshot();}
    // D41E: lamps from the file on the far side of their prop's wall (see
    // lamp_off_wall), a few a tick once the level's room mesh is built.
    // D41W: while no bake is shown (after a load the bake waits for these; 8
    // a tick held it back 110-250 ms) as many as fit in 8 ms a tick (25-40
    // lamps took 7-10 ms on the desktop).
    club_update();   // D57J: before the wall checks (the bake waits for those)
    if(shadow_mesh_tris && !shadow_mesh_copy.empty()) {
        unsigned budget=lamp_bake_is_active()?8:~0u,moved=0,checked=0;
        const auto wall_t0=std::chrono::steady_clock::now();
        for(unsigned i=0;i<level_lamps.size() && budget;++i) {
            LevelLamp& l=level_lamps[i];
            if(l.wall_checked) continue;
            if(checked>=8 && std::chrono::steady_clock::now()-wall_t0>std::chrono::milliseconds(8)) break;
            l.wall_checked=true;
            if(l.props.empty()) continue;
            --budget;++checked;
            const double prop[3]={(double)l.props[0].p[0],(double)l.props[0].p[1],(double)l.props[0].p[2]};
            const double was[3]={l.p[0],l.p[1],l.p[2]};
            if(!lamp_off_wall(prop,l.p)) continue;
            for(double& c:l.p) c=std::round(c);
            l.room=-2;++moved;
            std::fprintf(stderr,"[TTK lamp] level %u lamp %u was behind its prop's wall: %.0f %.0f %.0f -> %.0f %.0f %.0f (%s)\n",level,i,was[0],was[1],was[2],l.p[0],l.p[1],l.p[2],l.note.c_str());
        }
        if(moved) level_lamp_snapshot();
        if(checked>8 && std::getenv("DNTTK_LAMP_TRACE")) std::fprintf(stderr,"[TTK lamp] level %u: %u lamps checked against their props' walls in %.1f ms\n",level,checked,
            std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-wall_t0).count());
    }
    // D41D1: the neon sign set, 45 ticks after a level or savestate load
    // (the level's textures in place), and once more when the object
    // animation table first shows up (animated signs).
    static unsigned neon_level=~0u,neon_loads=~0u;static uint32_t neon_due;static bool neon_had_table;
    static std::future<NeonResult> neon_job;static unsigned neon_gen,neon_job_gen,neon_job_level;static bool neon_job_table;
    static double neon_snap_ms;static std::chrono::steady_clock::time_point neon_job_t0;
    static std::shared_ptr<NeonSnapshot> neon_pending;static unsigned neon_pending_gen,neon_vram_polls;static bool neon_vram_wait;
    static bool neon_live;static std::vector<uint32_t> neon_faces,neon_glow;   // D50F: the set in use, and that it is
    if(const unsigned loads=psx_mod_savestate_loads();level!=neon_level || loads!=neon_loads) {
        // D50F: a savestate brings the level's textures with it, so its scan runs at
        // once instead of 45 ticks later in play; and a load within the level
        // keeps the set it has (static props: the scan finds the same one and
        // the workers, which hold it already, are not forked again: that held the
        // picture 15-22 ms, 1.6 s after every load).
        const bool state_load=loads!=neon_loads && neon_loads!=~0u;
        neon_live=neon_live && state_load && level==neon_level;
        if(!neon_live) {near_clip_set_glow_faces({});near_clip_set_glow_meshes({});}
        neon_level=level;neon_loads=loads;neon_due=light_ticks+(state_load?1:45);neon_had_table=false;++neon_gen;
    }
    if((neon_due && light_ticks>=neon_due) || (!neon_due && !neon_had_table && near_clip_object_animation())) {
        neon_due=0;neon_had_table=near_clip_object_animation()!=0;
        // D50A: snapshot here (the same moment the pass ran before), scan on
        // a worker thread; the result is applied on the game thread below.
        // D23Z: RAM is copied here; VRAM is read back without waiting for
        // the GPU (gpu_vram_copy_async: VRAM as of this tick, delivered a
        // tick or two later), so the 8-24 ms GPU wait at a level start is
        // gone. DNTTK_NEON_CHECK keeps the synchronous copy beside the old pass.
        const auto t0=std::chrono::steady_clock::now();
        const bool check=std::getenv("DNTTK_NEON_CHECK")!=nullptr;
        neon_pending=std::make_shared<NeonSnapshot>();
        neon_pending->ram.assign(g_psx_ram,g_psx_ram+0x200000);
        neon_pending->vram.resize(1024*512);
        bool ready=check;
        if(check) gpu_vram_copy(neon_pending->vram.data());
        else ready=gpu_vram_copy_async(neon_pending->vram.data(),1)!=0;
        neon_snap_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
        if(check) {   // developer: the old pass beside it, for comparison
            std::vector<uint32_t> old;level_lamps_signs(&old);std::sort(old.begin(),old.end());old.erase(std::unique(old.begin(),old.end()),old.end());
            std::vector<uint32_t> fresh=neon_scan(*neon_pending).faces;std::sort(fresh.begin(),fresh.end());fresh.erase(std::unique(fresh.begin(),fresh.end()),fresh.end());
            std::fprintf(stderr,"[TTK lamp] neon check level %u: old %zu new %zu faces, %s\n",level,old.size(),fresh.size(),old==fresh?"identical":"DIFFERENT");
        }
        neon_job_gen=++neon_gen;neon_job_level=level;neon_job_table=neon_had_table;neon_job_t0=t0;neon_pending_gen=neon_job_gen;
        if(!ready) neon_vram_wait=true;
    } else if(neon_vram_wait && neon_pending && neon_pending_gen==neon_gen) {
        const auto t1=std::chrono::steady_clock::now();
        if(gpu_vram_copy_async(neon_pending->vram.data(),0)) neon_vram_wait=false;
        neon_snap_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t1).count();
        ++neon_vram_polls;
    }
    if(neon_pending && (neon_pending_gen!=neon_gen || neon_job_level!=level)) {neon_pending.reset();neon_vram_wait=false;}
    if(neon_pending && !neon_vram_wait) {
        auto snap=std::move(neon_pending);neon_pending.reset();
        near_clip_set_vram(std::shared_ptr<const std::vector<uint16_t>>(snap,&snap->vram),level);   // D57F
        neon_job=std::async(std::launch::async,[snap]{return neon_scan(*snap);});
    }
    if(neon_job.valid() && neon_job.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        NeonResult got=neon_job.get();std::vector<uint32_t>& neon=got.faces;
        const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-neon_job_t0).count();
        if(neon_job_gen==neon_gen && neon_job_level==level) {
            std::fprintf(stderr,"[TTK lamp] level %u: %zu neon sign faces take no dynamic light (snapshot %.1f ms on the game thread over %u polls, scan %.1f ms off it%s)\n",
                         level,neon.size(),neon_snap_ms,neon_vram_polls,ms,neon_job_table?"":", animated faces not yet known");
            neon_vram_polls=0;
            const size_t glowing=got.glow.size();
            for(auto* v:{&neon,&got.glow}) {std::sort(v->begin(),v->end());v->erase(std::unique(v->begin(),v->end()),v->end());}
            const bool same=neon_live && neon==neon_faces && got.glow==neon_glow;   // D50F
            neon_live=true;neon_faces=neon;neon_glow=got.glow;
            uint32_t set=2166136261u;for(auto* v:{&neon_faces,&neon_glow}) for(uint32_t a:*v) set=(set^a)*16777619u;
            near_clip_set_glow_faces(std::move(neon));
            near_clip_set_glow_meshes(std::move(got.glow));   // D41AC
            // D41AC: the redraw workers are forked copies taken at the level
            // load, before this result: refresh them so redraws hold the same
            // neon faces and glowing props as the live image (developer
            // DNTTK_NEON_REFORK=0 skips it, to compare).
            static const bool refork=[]{const char* e=std::getenv("DNTTK_NEON_REFORK");return !(e && e[0]=='0');}();
            if(refork && !same) psx_mod_replay_workers_refresh();
            std::fprintf(stderr,"[TTK lamp] level %u: %zu glowing props keep their emitter glow (set %08x)%s\n",level,glowing,set,
                         same?"; unchanged":refork?"; redraw workers refreshed":"");
        }
    }
    std::deque<std::string> todo;
    {std::lock_guard<std::mutex> g(level_lamp_mutex);todo.swap(level_lamp_queue);}
    if(todo.empty()) return;
    if(!player_identity_ready() || psx_mod_read_word(0x800c27bc)!=1 || guest_busy ||
       cpu->gpr[29]<0x801f4000 || g_precise_mode || g_ls_mode || g_psx_call_bail) {
        std::lock_guard<std::mutex> g(level_lamp_mutex);
        for(auto it=todo.rbegin();it!=todo.rend();++it) level_lamp_queue.push_front(*it);
        return;
    }
    for(const std::string& c:todo) level_lamp_run(cpu,c);
}
// Backtick console: "lamp ..." (help with "lamp").
bool lamp_console_command(const char* line,void (*say)(const char*),bool& close) {
    close=false;
    if(std::strncmp(line,"lamp",4) || (line[4] && line[4]!=' ')) return false;
    if(!input_modernized()) {say("Lamp: Modernized profile only (Vanilla is unchanged)");return true;}
    if(ttk_world_classic()) {say("Lamp: level lights need the Polymorph renderer");return true;}
    const char* arg=line+4;while(*arg==' ')++arg;
    if(!*arg || !std::strcmp(arg,"help")) {
        // D26L4: sections of aligned rows (the console's elastic tab stops).
        say("Lamp edits this level's lights. Edits show at once; lamp save writes the level file.");
        static const char* const rows[]={
            "FIND\tlamp list\tthe level's lamps",
            "\tlamp scan [threshold]\tlamps from the painted light (replaces its own)",
            "\tlamp signs\tlamps at glowing props: EXIT, neon (replaces its own)",
            "\tlamp pick [n]\tselect lamp n, or the one nearest the crosshair",
            "ADD, MOVE\tlamp add [r g b [radius]]\ta lamp where the crosshair meets",
            "\tlamp here [r g b [radius]]\ta lamp above Duke",
            "\tlamp move\tthe selected lamp to the crosshair",
            "\tlamp nudge dx dy dz\tthe selected lamp by world units",
            "\tlamp del\tdelete the selected lamp",
            "LOOK\tlamp color r g b\tits color (also colour)",
            "\tlamp radius R\tits reach",
            "\tlamp power K\tits strength",
            "\tlamp style S\tsteady flicker pulse candle strobe broken signal, wave [phase] [depth]",
            "\tlamp note text\ta note saved with it",
            "PROPS\tlamp bind\tthe selected lamp goes out with the prop at the crosshair",
            "\tlamp bind all\tbind the lamps that name a prop type",
            "\tlamp unbind\tunbind the selected lamp",
            "\tlamp breaks on|off\ta lamp goes out when its prop breaks",
            "FILE\tlamp save\twrite the level file",
            "\tlamp reload\tread it again",
            "\tlamp clear\tremove every lamp (lamp reload undoes)",
            "SWITCHES\tlamp on|off\tshow or hide the level lights (session)",
            "\tlamp gate on|off\ta lamp lights only while its room is shown",
            "\tlamp props on|off\tthe lit props: woodburners, chandeliers, fire barrels ...",
            "\tlamp crystals on|off\tthe moved crystals' light",
            "\tlamp pickups on|off\tglowing pickups",
            "\tlamp coins on|off\tthe power-up coins' soft glow (off: their own spinning halo)",
            "\tlamp emitters fixtures|all\tonly light fixtures glow as emitters, or any model",
            "\tlamp club [on|off]\tthe nightclub rule (D57J): dark club rooms lit by their fixtures",
            "\tlamp drill [on|off|blast|surge]\tthe drill pit rule (D45): the drill lit hot, its events",
            "AMBIENT\tlamp ambient\tthis room's target and why",
            "\tlamp ambient P [where]\thow far RELIT dims the painted light (P 20-100; where: unlit, outdoor, room N, here)",
            "\tlamp ambient clear [room N|here]\tthe level's defaults, or that room follows the level",
            "\tlamp ambient lamps G | reach R\tRELIT lamp strength and reach",
        };
        for(const char* r:rows)say(r);
        return true;
    }
    if(!std::strcmp(arg,"off")) {level_lamps_shown.store(0);say("Lamp: level lights hidden (session)");return true;}
    if(!std::strcmp(arg,"on")) {level_lamps_shown.store(1);say("Lamp: level lights shown");return true;}
    if(!std::strcmp(arg,"crystals off")) {prop_crystals_enabled.store(false);say("Lamp: moved crystals dark (session)");return true;}   // D57F
    if(!std::strcmp(arg,"crystals on") || !std::strcmp(arg,"crystals")) {prop_crystals_enabled.store(true);say("Lamp: moved crystals lit");return true;}
    if(!std::strcmp(arg,"pickups off")) {prop_pickups_enabled.store(false);say("Lamp: glowing pickups dark (session)");return true;}
    if(!std::strcmp(arg,"pickups on") || !std::strcmp(arg,"pickups")) {prop_pickups_enabled.store(true);say("Lamp: glowing pickups lit");return true;}
    if(!std::strcmp(arg,"coins off")) {powerup_glow_enabled.store(false);say("Lamp: power-up coins keep their own halo (session)");return true;}   // D56B
    if(!std::strcmp(arg,"coins on") || !std::strcmp(arg,"coins")) {powerup_glow_enabled.store(true);say("Lamp: power-up coins glow");return true;}
    if(!std::strcmp(arg,"lava off")) {lava_lights_enabled.store(false);say("Lamp: lava gives no light (session)");return true;}   // D57A
    if(!std::strcmp(arg,"lava on") || !std::strcmp(arg,"lava")) {lava_lights_enabled.store(true);say("Lamp: lava gives light");return true;}
    if(!std::strcmp(arg,"props off")) {prop_lights_enabled.store(false);say("Lamp: woodburners, chandeliers, fire barrels, barricade, caged and round wall lamps, the subway globes and train dark (session)");return true;}
    if(!std::strcmp(arg,"props on") || !std::strcmp(arg,"props")) {prop_lights_enabled.store(true);say("Lamp: woodburners, chandeliers, fire barrels, barricade, caged and round wall lamps, the subway globes and train lit");return true;}
    if(!std::strcmp(arg,"breaks off")) {level_lamps_breaks.store(0);say("Lamp: lamps stay lit when their props break (session, to compare)");return true;}
    if(!std::strcmp(arg,"breaks on") || !std::strcmp(arg,"breaks")) {level_lamps_breaks.store(1);say("Lamp: a lamp goes out when its prop breaks");return true;}
    if(!std::strcmp(arg,"gate off")) {level_lamps_gate.store(0);say("Lamp: lamps light through walls from unseen rooms (session)");return true;}
    if(!std::strcmp(arg,"gate on") || !std::strcmp(arg,"gate")) {level_lamps_gate.store(1);say("Lamp: a lamp lights only while its room is shown");return true;}
    if(!std::strcmp(arg,"emitters all")) {model_emitters_fixtures_only.store(false);say("Lamp: any model may glow as an emitter, the old rule (session)");return true;}   // D41AC
    if(!std::strcmp(arg,"emitters fixtures") || !std::strcmp(arg,"emitters")) {model_emitters_fixtures_only.store(true);say("Lamp: only light fixtures glow as emitters; other models dim with the room");return true;}
    if(!std::strcmp(arg,"list")) {
        std::lock_guard<std::mutex> g(level_lamp_mutex);
        char label[16];ttk::level_label(level_lamp_listing_level,label,sizeof label);
        char head[96];std::snprintf(head,sizeof head,"Level %s: %zu lamps",label,level_lamp_listing.size());say(head);
        for(const std::string& r:level_lamp_listing) say(r.c_str());
        return true;
    }
    static const char* const verbs[]={"ambient","add","here","pick","move","nudge","color","colour","radius","power","style","note","del","save","reload","clear","scan","signs","bind","unbind","club","apartment","nave","drill"};
    bool known=false;for(const char* v:verbs) {const size_t n=std::strlen(v);if(!std::strncmp(arg,v,n) && (!arg[n] || arg[n]==' ')) known=true;}
    if(!known) {say("Lamp: unknown command (type lamp for help)");return true;}
    {std::lock_guard<std::mutex> g(level_lamp_mutex);if(level_lamp_queue.size()<64) level_lamp_queue.emplace_back(arg);}
    // Placement commands close the console so the result is visible.
    close=!std::strncmp(arg,"add",3) || !std::strncmp(arg,"here",4) || !std::strncmp(arg,"move",4) || !std::strncmp(arg,"pick",4);
    if(!close) say("Lamp: done (see the notice)");
    return true;
}

// D41L (prop_lights.cpp): woodburners and chandeliers, with the room gate.
static unsigned prop_lamps_publish(PSXModLight* out,unsigned room) {
    if(!prop_light_publish || !level_lamps_shown.load(std::memory_order_relaxed)) return 0;
    return prop_light_publish(out,room,[](uint32_t r) {
        return !level_lamps_gate.load(std::memory_order_relaxed) || !host_vis_shown_valid || level_lamp_room_lit((int)r);
    });
}
