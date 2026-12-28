// D19AM: the title's vistas (included by game_menu.cpp, namespace ttk).
//
// The original frontend (mode 0, tick 0x80022324) plays the attract demo
// behind PRESS START and the title menu: four scenes (table 0x800bde80, eight
// bytes a row as signed halfwords: level, demo input file, enemy and object
// file, 28-byte record file; current row 0x800bdea0, wrapping at 4). From
// state 4 on, after a first wait 0x800d24d6 (600 fields), the tick's demo
// branch loads a scene in sub-state 0x800d24e2: 0 the level through the
// gameplay loader 0x80024fdc(level, things, records) and the input file into
// a buffer [0x800d24dc]; 1 the spinner until the CD is done, then the level's
// init, the demo start 0x8001e6d4(buffer) and sub-state 2; 2 each tick
// 0x8001e6f4 (++0x800d1420, the scene over at 599), the world 0x80025ac8 and
// the view composition. While the demo flag 0x800bda76 is set the main loop's
// pad read takes the recorded word ~[buffer + 4 * 0x800d1420] for the pad
// history, and Duke's own update plays it.
//
// The recorded demos are third-person play from the original controls; with
// our movement and camera code Duke came out wrong in them. In Modernized the
// title shows vistas instead, as Half-Life's menu background maps and Quake's
// intermission: the same frontend load (the spinner, the menu kept up, D19L),
// but of one of the demo's own four levels, at the title's shots
// (assets/atlas/title_vistas.txt: wide, level views, not the level-end
// spots), with its
// own enemies and objects (-1 files, as gameplay's own load), no input (the
// buffer neutral: no button), the scene clock held by us, and the vista
// camera (D20L) at each of the level's spots in turn, a fade through black
// between them and into the next level's load. Duke is left out of the
// picture (the redraws' flag 256), unseen by enemies (+0x89c), invulnerable
// (the frontend's own 0x10000) and kept from idling (+0x240); the enemies live
// around the shot (enemy_reach.inc vista_spawner_center). Only the guest's
// data is changed, and only while a scene loads or runs; Vanilla, and
// DNTTK_TITLE_VISTA=0 (developer), keep the original demos.
constexpr uint32_t tv_rows=0x800bde80, tv_row=0x800bdea0, tv_first_wait=0x800d24d6, tv_buffer=0x800d24dc;
constexpr uint32_t tv_clock=0x800d1420, tv_demo_on=0x800bda76;
constexpr uint32_t tv_demo_start=0x8001e6d4, tv_input_bytes=0x95c;
constexpr int16_t tv_clock_end=599;
// The original rows (owned SLUS-00583), put back once a load has read ours.
constexpr int16_t tv_original[4][4]={{0,4,5,6},{2,7,8,9},{6,10,11,12},{10,13,14,15}};
PSX_RL std::atomic<bool> title_vista_flag{false};
PSX_RL_COPY(title_vista_flag)
struct TitleVista {
    bool live=false;            // a scene of ours runs (sub-state 2)
    bool row_written=false;     // a row of ours waits for the load to read it
    int level=-1, start=0, shown=0;
    std::vector<VistaPose> spots;
    uint64_t since=0;           // SDL ticks the current spot came up
    enum class Fade {None,Switch,End} fade=Fade::None;
    uint32_t loads=0;
    std::vector<int> bag;       // levels still to show in this round
    int last=-1;
    uint64_t scenes=0, switches=0, neutral=0;
    bool muted=false;           // the voices faded for the scene's end (back once it is torn down)
};
PSX_RL_OBJ TitleVista tv;
PSX_RL_COPY(tv)
bool title_vista_wanted() {
    static const bool off=[]{const char* t=std::getenv("DNTTK_TITLE_VISTA");return t && *t=='0';}();
    return !off && input_modernized();
}
double title_vista_dwell_ms() {
    static const double v=[]{const char* t=std::getenv("DNTTK_TITLE_VISTA_SECONDS");const double s=t?std::atof(t):0;return s>=3 && s<=600 ? s*1000 : 20000.0;}();
    return v;
}
uint64_t tv_seed() {
    static uint64_t seed=(uint64_t)std::chrono::steady_clock::now().time_since_epoch().count()|1;
    seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;
    return seed;
}
// The next level: the original attract demo's four levels (TIME TO KILL,
// MINER 69ER, FAMILY JEWELS, HOG HEAVEN; the rest of the game stays unseen),
// each with title shots once a round, in a shuffled order, never the last one
// twice running. DNTTK_TITLE_VISTA_LEVEL=N or
// N,M,... (developer) those levels in turn.
int title_vista_next_level() {
    if(const char* e=std::getenv("DNTTK_TITLE_VISTA_LEVEL"); e && *e) {   // N, or N,M,... in turn
        static std::vector<int> list;static size_t at=0;
        if(list.empty()) for(const char* p=e;*p;) {list.push_back(std::clamp(std::atoi(p),0,31));while(*p && *p!=',') ++p;if(*p) ++p;}
        return list[at++%list.size()];
    }
    if(tv.bag.empty()) {
        for(const auto& row:tv_original) if(!title_spot_list(row[0]).empty()) tv.bag.push_back(row[0]);
        for(size_t i=tv.bag.size();i>1;--i) std::swap(tv.bag[i-1],tv.bag[tv_seed()%i]);
        if(tv.bag.size()>1 && tv.bag.back()==tv.last) std::swap(tv.bag.front(),tv.bag.back());
    }
    if(tv.bag.empty()) return -1;
    const int lv=tv.bag.back();tv.bag.pop_back();
    return lv;
}
void title_vista_off(const char* why) {
    if(tv.muted) {spu_set_voice_gain(1.0f,0);tv.muted=false;}
    if(tv.live || title_vista_flag.load()) {
        if(vista_end==VistaEnd::None && !vista_mode_flag.load()) {VistaPose off;vista_set(off);}
        std::fprintf(stderr,"[TTK title vista] off (%s)\n",why);
    }
    tv.live=false;tv.fade=TitleVista::Fade::None;title_vista_flag.store(false);
}
void title_rows_restore() {
    if(!tv.row_written) return;
    for(int r=0;r<4;++r) for(int k=0;k<4;++k) psx_mod_write_half(tv_rows+8u*r+2u*k,(uint16_t)tv_original[r][k]);
    tv.row_written=false;
}
// The demo start (0x8001e6d4, a0 the input buffer): no button in any frame,
// before the main loop's pad read takes the first one.
void title_vista_neutral(uint32_t buffer) {
    if(buffer<0x80010000u || buffer+tv_input_bytes>0x80200000u) return;
    for(uint32_t i=0;i<tv_input_bytes;i+=4) psx_mod_write_word(buffer+i,0xffffffffu);
    ++tv.neutral;
}
void title_vista_demo_start(CPUState* cpu) {
    if(!enabled() || psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail) return;
    if(psx_mod_read_half(game_mode)!=0 || !title_vista_wanted()) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    title_vista_neutral(cpu->gpr[4]);
}
void title_vista_show(int k) {
    VistaPose v=tv.spots[(size_t)k%tv.spots.size()];
    v.on=true;v.sway=true;
    vista_set(v);tv.since=SDL_GetTicks();
    std::fprintf(stderr,"[TTK title vista] level %d spot %d at %.0f %.0f %.0f %.1f %.1f room %d\n",
                 tv.level,k%(int)tv.spots.size(),v.eye[0],v.eye[1],v.eye[2],v.yaw,v.pitch,v.room);
}
// The pace. The frontend's flip 0x8001fcbc measures the fields since the last
// flip (VSync(-1) minus 0x800bdbd8) and, below its minimum (6 in mode 0, 2 in
// play), waits with VSync(minimum), which libetc times from its own stamp of
// the last blocking call (0x800c68ac, in the field counter 0x800c79d8's
// units: VSync(n) returns once the counter reaches the stamp + n). So a title
// scene ran its world 10 times a second: the sky's clouds and the actors
// stepped three times coarser than in play. The world is timed by the flip's
// step (0x800d21fc = 5 per elapsed field, at most 8 fields; 0x800d2200 the
// same in 4096ths of a second; the history 0x800d2218[0x800bdbc0]), so it may
// tick faster: D17T refused 30 Hz only because the recorded demo desynced, and
// a vista plays no recording. While a scene of ours runs, the flip's entry
// moves libetc's stamp 4 fields back, so the flip's VSync(6) ends 2 fields
// after the last flip, as in play; the flip still computes its step for 6 and
// stores the true field at its end (0x800bdbd8), and the next tick's entry,
// before anything reads the step, writes the step for the true elapsed fields
// with the flip's own arithmetic. The game mode is never touched (host readers
// on other threads see the title throughout). A flip every field (the
// VSync(0) branch) was measured too: 2.3 times the host CPU of 10 Hz.
// DNTTK_TITLE_VISTA_PACE=10 (developer) keeps the frontend's 10 Hz.
constexpr uint32_t tv_flip_last=0x800bdbd8, tv_step=0x800d21fc, tv_step_secs=0x800d2200;
constexpr uint32_t tv_step_index=0x800bdbc0, tv_step_history=0x800d2218;
constexpr uint32_t tv_vsync_stamp=0x800c68ac, tv_pace_shift=4;
struct TitlePace {bool pending=false;uint32_t old_last=0,loads=0;uint64_t flips=0,fixes=0;} tvp;
bool title_vista_pace_wanted() {
    static const bool off=[]{const char* t=std::getenv("DNTTK_TITLE_VISTA_PACE");return t && !std::strcmp(t,"10");}();
    return !off;
}
// The flip's entry (game_menu's flip plugin).
void title_vista_flip(CPUState* cpu) {
    (void)cpu;
    if(!enabled() || psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail) return;
    tvp.pending=false;   // a fix the next tick never made (the title left): it lapses
    if(!title_vista_pace_wanted() || !title_vista_wanted() || !tv.live) return;
    if(psx_mod_read_half(game_mode)!=0 || psx_mod_read_half(demo_load)!=2) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    tvp.old_last=psx_mod_read_word(tv_flip_last);
    psx_mod_write_word(tv_vsync_stamp,psx_mod_read_word(tv_vsync_stamp)-tv_pace_shift);
    tvp.loads=psx_mod_savestate_loads();tvp.pending=true;++tvp.flips;
}
// The step for the true elapsed fields (the flip's own: 5 a field, at most 8
// fields, seconds by its multiply by 0x1b4e81b5).
void title_vista_pace_fix() {
    if(!tvp.pending) return;
    tvp.pending=false;
    if(psx_mod_savestate_loads()!=tvp.loads) return;
    const uint32_t elapsed=psx_mod_read_word(tv_flip_last)-tvp.old_last;
    if(elapsed==0 || elapsed>600) return;
    const int32_t step=5*(int32_t)std::min<uint32_t>(elapsed,8);
    const int32_t a0=step<<12;
    const int32_t hi=(int32_t)(((int64_t)a0*(int64_t)(int32_t)0x1b4e81b5)>>32);
    psx_mod_write_word(tv_step,(uint32_t)step);
    psx_mod_write_word(tv_step_secs,(uint32_t)((hi>>5)-(a0>>31)));
    const int16_t i=(int16_t)psx_mod_read_half(tv_step_index);
    if(i>=0 && i<32) psx_mod_write_word(tv_step_history+4u*(uint32_t)i,(uint32_t)step);
    ++tvp.fixes;
}
// Each frontend tick (title_entry), before the tick's own work.
void title_vista_tick() {
    title_vista_pace_fix();
    if(!title_vista_wanted()) return;
    const uint16_t state=psx_mod_read_half(fe_state), sub=psx_mod_read_half(demo_load);
    const uint32_t loads=psx_mod_savestate_loads();
    if(loads!=tv.loads) {tv.loads=loads;if(tv.live) title_vista_off("a savestate load");}
    if(sub!=0) title_rows_restore();
    if(state<4) {if(tv.live) title_vista_off("intro");return;}
    // The load's own loading screen fades up at its first image (D17U1),
    // under the title and the menu, as soon as the blocking load (sub-state
    // 0) draws it; its picture is kept through the spinner (frame_replay's
    // title loads: the spinner's first images have no backdrop yet).
    if(sub==0) {
        if(tv.live) title_vista_off("the next scene loads");
        // The load runs in this tick once the first wait is over: our level
        // in the row it reads, with the level's own files.
        // The original's first wait (600 fields of its tiled backdrop before
        // the first scene) is not kept: the first vista loads at once.
        if((int16_t)psx_mod_read_half(tv_first_wait)>0) psx_mod_write_half(tv_first_wait,0);
        if(tv.row_written) return;
        const int lv=title_vista_next_level();
        if(lv<0) return;
        const uint32_t row=tv_rows+8u*(psx_mod_read_half(tv_row)&3u);
        psx_mod_write_half(row,(uint16_t)lv);
        psx_mod_write_half(row+4,0xffffu);psx_mod_write_half(row+6,0xffffu);
        tv.row_written=true;tv.last=lv;
        // The first load (after the intro) fades the backdrop out; after a
        // scene the screen is already black.
        if(!screen_fade_phase()) screen_fade_cut_live("title vista load");
        std::fprintf(stderr,"[TTK title vista] loading level %d\n",lv);
        return;
    }
    if(sub!=2) {if(tv.live) title_vista_off("loading");return;}
    if(!psx_mod_read_half(tv_demo_on)) return;
    if(!tv.live) {
        // A scene starts (or a savestate brought one, maybe a recorded demo).
        tv.level=level();tv.spots=title_spot_list(tv.level);
        title_vista_neutral(psx_mod_read_word(tv_buffer));
        if(tv.spots.empty()) {
            // No spot (a demo level saved earlier): end it at once.
            psx_mod_write_half(tv_clock,(uint16_t)(tv_clock_end-1));
            std::fprintf(stderr,"[TTK title vista] level %d has no spots: the scene ends\n",tv.level);
            return;
        }
        tv.live=true;tv.fade=TitleVista::Fade::None;tv.shown=0;tv.start=(int)(tv_seed()%tv.spots.size());
        if(const char* e=std::getenv("DNTTK_VISTA_SPOT"); e && *e) tv.start=std::clamp(std::atoi(e),0,(int)tv.spots.size()-1);
        title_vista_flag.store(true);++tv.scenes;
        title_vista_show(tv.start);
        // Out of the spinner: its last picture held and faded out under the
        // menu, then the vista up (D17U1 catches this cut only when the
        // spinner's last image is within 250 ms, and its ticks can be 45
        // fields apart).
        if(!screen_fade_phase()) screen_fade_cut("title vista in");
        screen_fade_ready();
    }
    // Duke: unseen, never idle (no fidgets or lines), invulnerable already.
    vista_unseen();
    if((int16_t)psx_mod_read_half(player+0x240)<3000) psx_mod_write_half(player+0x240,3000);
    const uint64_t now=SDL_GetTicks();
    switch(tv.fade) {
    case TitleVista::Fade::None:
        psx_mod_write_half(tv_clock,0);   // the scene runs on
        if((double)(now-tv.since)<title_vista_dwell_ms()) break;
        tv.fade=tv.shown+1<(int)tv.spots.size() ? TitleVista::Fade::Switch : TitleVista::Fade::End;
        // Live, under the menu: the shot keeps moving as it darkens; the
        // title and the menu stay. Leaving the level, its sounds fade with
        // the picture (the scene's teardown would cut them).
        screen_fade_cut_live(tv.fade==TitleVista::Fade::Switch ? "title vista spot" : "title vista level");
        if(tv.fade==TitleVista::Fade::End) {spu_set_voice_gain(0.0f,(int)screen_fade_out_ms);tv.muted=true;}
        break;
    case TitleVista::Fade::Switch:
        psx_mod_write_half(tv_clock,0);
        if(screen_fade_phase()==1) break;   // still fading out
        ++tv.shown;++tv.switches;
        title_vista_show(tv.start+tv.shown);
        screen_fade_ready();
        tv.fade=TitleVista::Fade::None;
        break;
    case TitleVista::Fade::End:
        if(screen_fade_phase()==1) {psx_mod_write_half(tv_clock,0);break;}
        // In the black: the scene's clock runs out in this tick; the next
        // level's loading screen fades up at its first image.
        psx_mod_write_half(tv_clock,(uint16_t)(tv_clock_end-1));
        break;
    }
}
// Every composition (game_menu_frame): the vista is the title's only.
void title_vista_frame() {
    if(psx_mod_read_half(game_mode)==0) return;
    if(!tv.live && !title_vista_flag.load() && !tv.row_written) return;
    title_vista_off("the title left");title_rows_restore();
}
// For other files (vista_camera.h): a title vista scene is up.
bool title_vista_owned() {return title_vista_wanted();}
bool title_vista_live() {return title_vista_flag.load(std::memory_order_relaxed);}
