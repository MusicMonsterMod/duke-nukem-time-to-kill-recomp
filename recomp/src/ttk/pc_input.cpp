#include "psx_replay_local.h"
#include "pc_input.h"
#include "control_math.h"
#include "menu_latency.h"
#include "modern_controls.h"
#include "host_osd.h"
#include "inventory_hud.h"
#include "weapon_aim.h"
#include "mod_plugins.h"
#include "game_menu.h"
#include "lamp_bake.h"
#include "live_env.h"
#include "screen_flash.h"
#include "stick_spring.h"
#include "menu_stick.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "driver_notice.h"
#include "power_saver.h"
#include "switch_back.h"
extern "C" PSX_RL uint64_t s_frame_count;
extern "C" int mdec_recently_active(uint32_t within_frames); // mdec.c (D19Z12)

namespace ttk {
static SDL_Window* window;
static CheatTyping cheat_typing;
static Cheat cheat_pending=Cheat::None;
static uint64_t cheat_deadline;
void input_notice(const char* message,int ms) {host_osd_push_centered(message,ms);std::fprintf(stderr,"[TTK cheat] %s\n",message);}
// D26N: a cheat from the console has its own slot: the typed code's slot is
// for keys and is cleared whenever capture or the console changes.
static Cheat console_cheat=Cheat::None;
static int cheat_warp=-1;   // D26D: the dnscotty number with Cheat::Scotty
int input_cheat_warp() {return cheat_warp;}
Cheat input_take_cheat(bool* from_console) {
    if(from_console)*from_console=console_cheat!=Cheat::None;
    if(console_cheat!=Cheat::None) {auto result=console_cheat;console_cheat=Cheat::None;return result;}
    auto result=cheat_pending;cheat_pending=Cheat::None;
    return result;
}
// Two bits per press, oldest at the high end. No lock or allocation is
// inherited by forked replay workers; enqueue/dequeue preserve press order.
static std::atomic<uint64_t> hud_steps{0};
int input_take_hud_step() {
    uint64_t pending=hud_steps.load();
    while(pending) {
        unsigned shift=0;
        for(uint64_t rest=pending;rest>>2;rest>>=2) shift+=2;
        const int step=(pending>>shift)==1 ? -1 : 1;
        const uint64_t remaining=pending&~(uint64_t(3)<<shift);
        if(hud_steps.compare_exchange_weak(pending,remaining)) return step;
    }
    return 0;
}
static bool modern, captured, focused, autorun;
static bool console_open, console_hold; // D26J: console open (over captured gameplay)
// D26J: the window lost focus while the console held input; the hold goes on
// (it already gives gameplay no input) and closing it then releases capture.
static bool hold_focus_lost;
// Keep ownership through clear()/focus/strip expiry until the physical release.
static bool inventory_enter_down;
static bool allow_capture = true;
static std::atomic<bool> capture_offer{false};
static std::atomic<uint64_t> capture_offer_at{0};
static constexpr uint64_t capture_offer_window=8;
static bool initial_capture, interaction_pending, interaction_started;
// D08Z8: E pressed while fire was already held. E wins: fire stays off the
// pad until the original stow and the climb have begun (then D08J8 mantle
// fire takes over), so held fire no longer cancels the E or blocks its stow.
// A fresh fire press after E still cancels as before.
static bool interaction_over_fire, interaction_pending_seen, fire_down_seen;
static unsigned interaction_over_fire_count;
static bool sidearm_flight_seen;   // this E met a jump with the sidearm out
static uint64_t jump_deadline,menu_select_deadline,jump_pressed_at;
// Escape keeps the mouse free until the original pause has actually stopped
// gameplay offers: a quick tap that raced the pad poll used to recapture while
// the game kept running. The Start pulse makes a tap reach the pad poll.
static bool escape_hold;
// D19D: uncaptured mouse-wheel notches waiting to move a menu cursor.
static std::atomic<int> menu_wheel{0};
// D19H: menu key-down events (up, down, left, right, confirm, back, square,
// D19S delete) since the menu last read them; taken (and dropped when no menu
// screen owns the keys) on every pad read.
static std::atomic<int> menu_downs[16]; // D19AI: 8-13 SOUND TEST's Space, S, PgUp, PgDn, Home, End; D19AI1: 14-15 Tab, Shift+Tab
static std::atomic<int> menu_reps[4]; // D19AJ: arrow key repeats (up, down, left, right)
// D19Z: the uncaptured mouse pointer for our menus (input_event, the window's
// thread; taken by menu_owns_keys at the menu's read). Hover arms only after
// real travel (8 window points since a menu key, a pad press or a capture
// change): the warp motion SDL sends when capture ends, or a hand resting on
// the mouse, never moves the selection. A press always counts.
static std::mutex pointer_mutex;
static MenuKeys::Pointer pointer_state;
// D19Z7: the thread that delivers SDL events (input_event); see live_pointer.
static std::atomic<unsigned long long> event_thread{0};
static unsigned long long this_thread() {
#if defined(PSX_SDL3)
    return (unsigned long long)SDL_GetCurrentThreadID();
#else
    return (unsigned long long)SDL_ThreadID();
#endif
}
static double pointer_travel;
static std::atomic<bool> feet_planted{false};   // D36Q (input_plant_feet)
static float test_pointer_x=-1,test_pointer_y=-1; // D19Z6: DNTTK_TEST_INPUT's last ptr= (console_pointer)
static bool pointer_armed;
static float captured_key_x=-1, captured_key_y=-1;   // where a captured mouse button was pressed
static bool cursor_menu, os_cursor_hidden; // D19Z3 (cursor_show)
static bool cursor_intro; // D19Z5: the intro and splash screens: no cursor of either kind
static void cursor_sync();
static void pointer_disarm() {std::lock_guard<std::mutex> lock(pointer_mutex);pointer_travel=0;pointer_armed=false;pointer_state.moved=false;}
static void note_menu_down(int code,int mods) {
    int k=-1;
    switch(code) {
    case SDL_SCANCODE_UP: k=0;break; case SDL_SCANCODE_DOWN: k=1;break;
    case SDL_SCANCODE_LEFT: k=2;break; case SDL_SCANCODE_RIGHT: k=3;break;
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_X: k=4;break;
    case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_BACKSPACE: case SDL_SCANCODE_Z: k=5;break;
    case SDL_SCANCODE_V: k=6;break;
    case SDL_SCANCODE_DELETE: k=7;break;
    case SDL_SCANCODE_SPACE: k=8;break; case SDL_SCANCODE_S: k=9;break;
    case SDL_SCANCODE_PAGEUP: k=10;break; case SDL_SCANCODE_PAGEDOWN: k=11;break;
    case SDL_SCANCODE_HOME: k=12;break; case SDL_SCANCODE_END: k=13;break;
    case SDL_SCANCODE_TAB: if(mods&(KMOD_CTRL|KMOD_ALT|KMOD_GUI)) return; k=(mods&KMOD_SHIFT) ? 15 : 14;break;
    default: return;
    }
    if(menu_downs[k].load()<6)++menu_downs[k];
    pointer_disarm(); // D19Z: the keys have the selection now
    ttk_menu_press(0); // D19B diagnostics: event receipt
    static const bool trace=std::getenv("DNTTK_MENU_TRACE")!=nullptr;
    if(trace) std::fprintf(stderr,"[TTK menu trace] field %llu key down %d (menu key %d, %d waiting)\n",(unsigned long long)s_frame_count,code,k,menu_downs[k].load());
}
// D19AJ: a system key repeat of a held arrow key is one more menu step, as
// EDuke32 takes them (its menus step on every key-down event the system sends).
// D19AI2: a held Page Up / Page Down repeats the same way, one more page a
// repeat (SOUND TEST is the one page that takes them).
static void note_menu_repeat(int code) {
    int k=-1;
    switch(code) {
    case SDL_SCANCODE_UP: k=0;break; case SDL_SCANCODE_DOWN: k=1;break;
    case SDL_SCANCODE_LEFT: k=2;break; case SDL_SCANCODE_RIGHT: k=3;break;
    case SDL_SCANCODE_PAGEUP: case SDL_SCANCODE_PAGEDOWN:
        if(menu_downs[code==SDL_SCANCODE_PAGEUP ? 10 : 11].load()<6) ++menu_downs[code==SDL_SCANCODE_PAGEUP ? 10 : 11];
        pointer_disarm();
        return;
    default: return;
    }
    if(menu_reps[k].load()<6)++menu_reps[k];
    pointer_disarm();
    static const bool trace=std::getenv("DNTTK_MENU_TRACE")!=nullptr;
    if(trace) std::fprintf(stderr,"[TTK menu trace] field %llu key repeat %d (%d waiting)\n",(unsigned long long)s_frame_count,code,menu_reps[k].load());
}
static uint64_t escape_start_deadline,escape_at;
static bool quick_press(int code,int mods); // D20
static bool airborne_interact;
static bool ledge_dropping;
// D22H9: E held through a ladder, pole or wall exit (top or bottom) is spent:
// it sends no Cross on the floor until released, so a still-held E cannot
// mount the ladder again from the step-off spot (the original's Up + Cross
// ground mount, while the turn to walk away has not been applied yet).
static bool climb_exit_e_spent;
static bool prayer_e_spent;   // D22H10: E held through a prayer stays spent until released
static uint64_t interaction_deadline, interaction_pulse, capture_after, holster_pulse;
static uint64_t swim_redraw; // D08O3: E redraw in water pending until this frame
// Ownership belongs only to an E-triggered holster. Focus/pause clear held
// buttons but retain this intent; manual holster/selection and death cancel it.
static bool restore_owned;
static uint64_t restore_pulse, restore_settle;
static void cancel_restore() { restore_owned=false;restore_pulse=restore_settle=0; }
// D08T/D08T1 pushable objects (push.inc). Holding Grab / Manipulate while
// touching a pushable object requests the original grab: automatic holster if
// needed, no movement, and Cross only once Duke idles with the weapon stowed
// after at least two released ticks, so 0x80051890 sees a fresh press. While
// Grab stays held the grab latches: Cross stays held while the original
// grab/push/pull runs and W/S become original Up/Down along Duke's facing.
// Releasing Grab lets go. E is never a grab: push.inc masks E's Cross at the
// original idle grab, so E mantles a pushable object like any other.
static bool push_request, push_latched, push_released, push_letting_go;
// D08T14: a grab that could not start or was lost asks again by itself, Grab
// still held: a refused one once Duke has moved (push_refused).
static bool push_refused;
static uint64_t push_request_at, push_deadline, push_holster_pulse;
static unsigned push_lost, push_idle_fields, push_air_fields;
static bool grab_stow;   // see the automatic grab's stow below
static bool push_touching;
// D08U: ladder-top hint once per arrival, twice per session.
static bool ladder_top_seen;
// D08J1: one host jump per E hold at an overhead ladder.
static bool ladder_leap_used;
static void push_reset() {push_request=push_latched=push_refused=false;push_holster_pulse=0;push_lost=0;}
// Any end of a grab needs a fresh Grab press before the next one, and E's
// Cross waits until the original has actually let go.
static void push_let_go() {push_latched=push_request=push_refused=false;push_released=push_letting_go=true;}
static void push_give_up() {push_latched=push_request=false;push_letting_go=push_refused=true;push_spot_note();}
static bool keys[512], mouse[6];
static float dx, dy;
static bool controller_held[action_count];
static uint32_t controller_buttons, controller_previous, controller_blocked;
static unsigned controller_trigger_blocked;
static int16_t controller_axes[6];
static bool controller_connected;
static std::atomic<unsigned> controller_connections{0};
static float controller_x, controller_y, controller_push;
static bool action_down(int action);
// D09D: STICK RUN (DNTTK_CONTROLLER_RUN). always (default): the left stick
// past run_at runs, a gentler push walks, and the WALK / RUN button switches
// walking on until pressed again. toggle: that button starts a run, which ends
// on a second press or with the stick at rest. hold: the button acts as
// the key does (reverses Caps Lock's `autorun` while held), as before D09D.
enum class PadRun {Always,Toggle,Hold};
static PadRun pad_run_mode() {
    const char* s=ttk_live_env("DNTTK_CONTROLLER_RUN");
    return s && !std::strcmp(s,"toggle") ? PadRun::Toggle : s && !std::strcmp(s,"hold") ? PadRun::Hold : PadRun::Always;
}
static bool pad_running,pad_run_latch,pad_walk_on;
static double pad_run_ms;   // the last input frame that asked for the current run
static bool pad_run_owns();
// D09G: whether Duke runs on the keys alone; the WALK / RUN key reverses it
// while held. ALWAYS RUN (DNTTK_ALWAYS_RUN, saved, on unless set to 0) decides
// it at launch and whenever its value changes, Caps Lock for this session only.
// `autorun` is Caps Lock alone: STICK RUN HOLD walks whatever ALWAYS RUN says.
static bool key_run=true,key_run_option=true;
static bool always_run() {const char* s=ttk_live_env("DNTTK_ALWAYS_RUN");return !s || std::strcmp(s,"0");}
static void key_run_follow() {if(const bool on=always_run();on!=key_run_option) key_run=key_run_option=on;}
static double wheel_fraction, distance_total;
// D10 camera: recenter presses are counted per epoch (clear() resets them);
// the shoulder side survives capture changes and starts from the profile.
static uint64_t recenter_total,look_press_total;
static int shoulder;
static bool first_person;
static bool independent_camera() {
    const char* mode=ttk_live_env("DNTTK_CAMERA_MODE");
    return !mode || !std::strcmp(mode,"independent");
}
static void camera_action(int action) {
    if(!independent_camera())return;
    if(action==camera_recenter) {++recenter_total;return;}
    if(action==look_up || action==look_down) {++look_press_total;return;}
    if(action==camera_view) {
        first_person=!first_person;
        const char* text=first_person?"CAMERA: FIRST PERSON":"CAMERA: THIRD PERSON";
        host_osd_push_centered(text,1500);
        std::fprintf(stderr,"[TTK input] %s\n",text);
        return;
    }
    // D10I2: above, classic, left, right.
    shoulder=shoulder==0?camera_classic:shoulder==camera_classic?-1:shoulder<0?1:0;
    const char* text=shoulder==0?"CAMERA: ABOVE":shoulder==camera_classic?"CAMERA: CLASSIC":shoulder<0?"CAMERA: LEFT SHOULDER":"CAMERA: RIGHT SHOULDER";
    host_osd_push_centered(text,1500);
    std::fprintf(stderr,"[TTK input] %s\n",text);
}
static int commands[32];
static unsigned command_count;
static uint64_t command_serial,command_deadline;
static PSX_RL uint64_t sequence, epoch;
PSX_RL_COPY(sequence) PSX_RL_COPY(epoch)
// D08T2: hints follow every fresh contact or grab, at most once per cooldown
// (about five seconds), instead of only the first few of a session.
static constexpr uint64_t hint_cooldown=300;
static uint64_t push_notice_at, push_hint_at, ladder_hint_at;
static bool hint_due(uint64_t& at) {
    if(at && sequence-at<hint_cooldown)return false;
    at=sequence;return true;
}
static void command(int action) {
    // D08A5: the mission inventory is host-side, never a guest command.
    if(action==mission_previous || action==mission_next) {mission_browse_press(action==mission_next?1:-1);return;}
    if(command_count<32) {
        if(!command_count)command_deadline=sequence+8;
        commands[command_count++]=action;++command_serial;
    }
    if(action>=weapon_previous && action<=weapon_last || action>=weapon_group_1 && action<=weapon_group_0)cancel_restore();
}
static PSX_RL_OBJ InputFrame frame, empty;
PSX_RL_COPY(frame)
// CROUCH TOGGLE (KEY BINDINGS; HELD CROUCH before D19AE) is a press-to-toggle
// stance, distinct from the momentary key.
static bool crouch_latched, crouch_cancel_held, crouch_jump_consumed;
static double total_x, total_y;
// D17B: consumed mouse motion with its event time (presenter clock, ms), so a
// late camera can take the look as it was at a fixed time before each
// present: sampling "now" at irregular submission times made even turning
// uneven (2026-10-03, about half the presents at 180 Hz).
struct LookSample {double ms,x,y;};
static LookSample look_ring[512];
static unsigned look_n;
static double look_cx, look_cy;
// D09D: the right stick is a turn rate, not a series of moves: the rate read
// at each input frame holds until the next one, so the look is known at any
// time in between and a present draws its own share of the turn. As moves in
// the ring above, a whole field's turn showed within 8 ms and the view stood
// still between them (three of four images at 240 Hz).
struct PadLook {double ms=0,x=0,y=0,rate_x=0,rate_y=0;};   // totals at ms, then counts per ms
static PadLook pad_look[64];
static unsigned pad_look_n;
static constexpr double pad_look_hold_ms=50;   // a longer gap between input frames turns no further
static void pad_look_at(double ms,double& x,double& y) {
    x=y=0;
    if(!pad_look_n) return;
    const unsigned first=pad_look_n>64?pad_look_n-64:0;
    unsigned i=pad_look_n-1;
    while(i>first && pad_look[i%64].ms>ms) --i;
    const PadLook& p=pad_look[i%64];
    const double held=std::clamp(ms-p.ms,0.0,pad_look_hold_ms);
    x=p.x+p.rate_x*held;y=p.y+p.rate_y*held;
}
// SDL's event times are on its tick clock: what to add for the performance clock.
static double event_clock() {
    const double perf_ms=(double)SDL_GetPerformanceCounter()*1000.0/(double)SDL_GetPerformanceFrequency();
#if defined(PSX_SDL3)
    return perf_ms-(double)SDL_GetTicksNS()/1e6;
#else
    return perf_ms-(double)SDL_GetTicks();
#endif
}
static double event_ticks(const SDL_Event& e) {
#if defined(PSX_SDL3)
    return (double)e.motion.timestamp/1e6;
#else
    return (double)e.motion.timestamp;
#endif
}
static double event_ms(const SDL_Event& e) {return event_clock()+event_ticks(e);}
// D24W8: every mouse report still queued for our window, oldest first; they
// stay queued. The queue is walked in place (under SDL's lock: keep `each`
// short). A copy of the first 128 reports missed the newest movement as soon as
// more were waiting (8000 a second and one 60 Hz field, or fewer and a late
// field), and the view stood still, then jumped.
#if defined(PSX_SDL3)
using QueueKeeps=bool;
#else
using QueueKeeps=int;
#endif
template<class Each> struct QueueWalk {
    Each& each;decltype(SDL_GetWindowID(nullptr)) id;
    static QueueKeeps SDLCALL visit(void* self,SDL_Event* e) {
        auto& walk=*static_cast<QueueWalk*>(self);
        if(e->type==SDL_MOUSEMOTION && e->motion.windowID==walk.id) walk.each(*e);
        return 1;
    }
};
template<class Each> static void walk_queue(Each& each) {
    QueueWalk<Each> walk{each,SDL_GetWindowID(window)};
    SDL_FilterEvents(QueueWalk<Each>::visit,&walk);
}
template<class Each> static void queued_motion(Each each) {
    bool pump=true;
#if defined(_WIN32)
    // SDL reads a captured mouse there on a thread of its own, so its reports
    // are queued without a pump. While they flow (one under a millisecond old),
    // do not ask Windows for messages at every picture too: with thousands of
    // reports a second that slowed the game. Other systems deliver in the pump.
    if(captured) {
        double newest=-1;
        auto time=[&](const SDL_Event& e) {newest=event_ticks(e);};
        walk_queue(time);
        pump=!(input_clock_ms()-event_clock()-newest<1.0);
    }
#endif
    if(pump) SDL_PumpEvents();
    walk_queue(each);
}
// D24W8: the most mouse reports in a quarter of a second, for the end of the session log.
static unsigned mouse_reports,mouse_reports_most;
static void count_mouse_report(double ms) {
    static double since;
    if(ms-since>=250 || ms<since) {since=ms;mouse_reports=0;}
    mouse_reports_most=std::max(mouse_reports_most,++mouse_reports);
}
unsigned input_mouse_rate() {return mouse_reports_most*4;}
static Device device;
static int binds[action_count] = {
#define TTK_ACTION(name, token, code, pad) code,
#include "input_bindings.def"
#undef TTK_ACTION
};
static const uint16_t pads[action_count] = {
#define TTK_ACTION(name, token, code, pad) pad,
#include "input_bindings.def"
#undef TTK_ACTION
};
// D19G: KEY BINDINGS waits for a key (scancode, mouse button -n).
static std::atomic<bool> key_capture{false};
static std::atomic<int> captured_key{0};
static constexpr int no_key=0x7fffffff;
// ---- D19AG: the gamepad's bindings (pad codes, pc_input.h) ----
namespace pad_token {enum {South=1,East,West,North,Back,Guide,Start,LStick,RStick,LShoulder,RShoulder,DUp,DDown,DLeft,DRight,LTrigger,RTrigger};}
static const int* pad_defaults() {
    static int codes[action_count];
    static bool built=false;
    if(!built) {
#define TTK_PAD(action, token) codes[action]=pad_token::token;
#include "pad_bindings.def"
#undef TTK_PAD
        built=true;
    }
    return codes;
}
static int pad_binds[action_count];
bool input_pad_fixed(Action a) {
    return a==move_forward || a==move_back || a==move_left || a==move_right ||
        a==turn_left || a==turn_right || a==look_up || a==look_down;
}
bool input_pad_code_bindable(int code) {return code>0 && code<pad_code_count && code!=pad_token::Guide && code!=pad_token::Start;}
int input_pad_binding(Action a) {return a>=0 && a<action_count ? pad_binds[a] : 0;}
int input_pad_default(Action a) {return a>=0 && a<action_count ? pad_defaults()[a] : 0;}
void input_set_pad_bindings(const int* codes) {
    for(int i=0;i<action_count;++i) pad_binds[i]=input_pad_fixed(Action(i)) || !input_pad_code_bindable(codes[i]) ? 0 : codes[i];
}
// "1:" and one code per action; fixed actions 0, no button twice.
static bool parse_pad_bindings(const char* spec,int* out) {
    if(!spec || std::strncmp(spec,"1:",2)) return false;
    const char* cursor=spec+2;
    for(int i=0;i<action_count;++i) {
        char* end;
        const long v=std::strtol(cursor,&end,10);
        if(end==cursor || v<0 || v>=pad_code_count || (v && (!input_pad_code_bindable((int)v) || input_pad_fixed(Action(i))))) return false;
        if(*end!=(i+1==action_count ? '\0' : ',')) return false;
        for(int j=0;j<i;++j) if(v && out[j]==v) return false;
        out[i]=(int)v;
        cursor=end+(*end ? 1 : 0);
    }
    return true;
}
static std::atomic<bool> pad_capture{false};
static std::atomic<int> captured_pad{no_key};
void input_capture_pad(bool on) {captured_pad.store(no_key);pad_capture.store(on);}
int input_take_captured_pad() {return captured_pad.exchange(no_key);}
static void hud_step(int step) {
    if(!step) return;
    uint64_t pending=hud_steps.load();
    while(!(pending>>62))
        if(hud_steps.compare_exchange_weak(pending,(pending<<2)|(step<0?1u:2u))) break;
}
// D70: the level map's mode (automap.cpp draws it). Tab cycles off -> lines ->
// full -> off; Escape with a map up closes it and remembers it for the next Tab
// (EDuke32's ud.last_overhead); the HUD keys held zoom it (EDuke32's -/=).
static std::atomic<int> automap_mode{0},automap_resume{0},automap_zoom{0};
int input_automap_mode() {return modern ? automap_mode.load() : 0;}
void input_automap_set_mode(int mode) {automap_mode.store(mode<0||mode>2?0:mode);}
int input_automap_zoom() {return automap_zoom.load();}
static std::atomic<bool> automap_reveal{false};
bool input_automap_toggle_reveal() {const bool v=!automap_reveal.load();automap_reveal.store(v);return v;}
bool input_automap_reveal() {return automap_reveal.load();}
bool automap_visible() {return input_automap_mode()!=0;}
bool automap_input_tab() {
    if(!modern) return false;
    int m=automap_mode.load();
    if(!m) {const int r=automap_resume.exchange(0);m=r?r:1;}
    else m=m==1?2:0;
    automap_mode.store(m);
    std::fprintf(stderr,"[TTK automap] Tab: %s\n",m==0?"off":m==1?"lines":"full");
    return true;
}
// D70A: follow mode (EDuke32 game.cpp, gamefunc_Map_Follow_Mode). F with a
// map up toggles ud.scrollmode and shows quote 83 + scrollmode: FOLLOW MODE ON
// when the map comes loose from Duke (the scroll mode), FOLLOW MODE OFF when
// it follows him again. Escape turns it off; Tab keeps it (the next map opens
// where the free map was), as EDuke32 does.
static std::atomic<bool> automap_scroll{false};
static std::atomic<uint32_t> automap_scroll_on{0};
static std::mutex automap_scroll_lock;
static AutomapScrollInput automap_scroll_now;
static double automap_turn_counts=0;
bool input_automap_scroll() {return modern && automap_scroll.load() && automap_mode.load()!=0;}
uint32_t input_automap_scroll_serial() {return automap_scroll_on.load();}
AutomapScrollInput input_automap_scroll_input() {std::lock_guard<std::mutex> l(automap_scroll_lock);return automap_scroll_now;}
double input_automap_take_turn_counts() {std::lock_guard<std::mutex> l(automap_scroll_lock);const double c=automap_turn_counts;automap_turn_counts=0;return c;}
bool automap_input_follow() {
    if(!modern || !automap_visible()) return false;
    const bool on=!automap_scroll.load();
    if(on) {std::lock_guard<std::mutex> l(automap_scroll_lock);automap_turn_counts=0;automap_scroll_on.fetch_add(1);}
    automap_scroll.store(on);
    input_notice(on?"FOLLOW MODE ON":"FOLLOW MODE OFF");
    std::fprintf(stderr,"[TTK automap] F: %s\n",on?"scroll mode (the map moves, Duke stands)":"the map follows Duke");
    return true;
}
bool automap_input_escape() {
    if(!automap_visible()) return false;
    automap_resume.store(automap_mode.exchange(0));automap_zoom.store(0);automap_scroll.store(false);
    std::fprintf(stderr,"[TTK automap] Escape: closed (Tab reopens it)\n");
    return true;
}
static void automap_zoom_keys() {
    auto down=[](int code){return code>0 && code<512 && keys[code];};
    automap_zoom.store(captured && automap_visible() ? (down(binds[hud_more])?1:0)-(down(binds[hud_less])?1:0) : 0);
}
static void hud_press(int code) {hud_step(code==binds[hud_less] ? -1 : code==binds[hud_more] ? 1 : 0);}
static void clear() {
    hud_steps.store(0);
    automap_zoom.store(0);
    controller_blocked|=controller_buttons;
    controller_trigger_blocked|=(controller_axes[4]>8192?1u:0u)|(controller_axes[5]>8192?2u:0u);
    std::fill(controller_held,controller_held+action_count,false);controller_x=controller_y=0;
    cheat_typing.reset();cheat_pending=Cheat::None;menu_select_deadline=0;
    std::memset(keys, 0, sizeof keys);
    std::memset(mouse, 0, sizeof mouse);
    dx = dy = 0;wheel_fraction=distance_total=0;recenter_total=look_press_total=0;command_count=0;
    frame = {};frame.first_person=first_person;frame.shoulder=shoulder;
    frame.sequence=sequence;frame.epoch=epoch+1;
    jump_deadline=jump_pressed_at=0;airborne_interact=false;ledge_dropping=false;climb_exit_e_spent=false;prayer_e_spent=false;
    interaction_pending=false;interaction_pulse=0;interaction_started=false;holster_pulse=0;swim_redraw=0;
    push_reset();
    ++epoch; total_x = total_y = 0; look_n=0; look_cx=look_cy=0; pad_look_n=0;
    device = Device::None;
}
// Cheat typing stops held movement keys without touching mouse look (D08G5).
static void release_keys() {
    std::memset(keys, 0, sizeof keys);
    jump_deadline=jump_pressed_at=0;
}
static bool relative(bool enabled) {
#if defined(PSX_SDL3)
    return SDL_SetWindowRelativeMouseMode(window, enabled);
#else
    return SDL_SetRelativeMouseMode(enabled ? SDL_TRUE : SDL_FALSE) == 0;
#endif
}
// clear() forgets every key. A modifier or movement key that is physically
// held across F7 load, Escape/resume or inventory recapture used to stay dead
// until re-pressed (Shift held: Duke walked; Shift looked broken). Take the
// bound gameplay actions from SDL's live device state instead. Fixed menu keys
// (Escape/Enter/arrows/F-keys) are edge-driven and stay cleared on purpose.
static void resync_held() {
    if(!window)return;
    int count=0;
#if defined(PSX_SDL3)
    const auto* state=SDL_GetKeyboardState(&count);
    const auto buttons=SDL_GetMouseState(nullptr,nullptr);
#if defined(SDL_BUTTON_MASK)
#define TTK_BUTTON_MASK(b) SDL_BUTTON_MASK(b)
#else
#define TTK_BUTTON_MASK(b) SDL_BUTTON(b)
#endif
#else
    const auto* state=SDL_GetKeyboardState(&count);
    const Uint32 buttons=SDL_GetMouseState(nullptr,nullptr);
#define TTK_BUTTON_MASK(b) SDL_BUTTON(b)
#endif
    for(int i=0;i<action_count;++i) {
        const int code=binds[i];
        if(code>0 && code<512 && code<count && state) keys[code]=state[code]!=0;
        if(code==SDL_SCANCODE_LALT && SDL_SCANCODE_RALT<count && state) keys[SDL_SCANCODE_RALT]=state[SDL_SCANCODE_RALT]!=0;
        else if(code<0 && -code<6) mouse[-code]=(buttons & TTK_BUTTON_MASK(-code))!=0;
    }
#undef TTK_BUTTON_MASK
}
static bool capture_now() {
    clear();escape_hold=false;
    captured=relative(true);
    // D19Z6: a capture that failed keeps the pointer (the dart stays in
    // uncaptured play); only a real capture forgets it.
    if(captured) {std::lock_guard<std::mutex> lock(pointer_mutex);pointer_state=MenuKeys::Pointer{};pointer_travel=0;pointer_armed=false;}
    if(captured)resync_held();
    // D20L: a mouse button takes a fresh press after a capture. The device
    // state can still read a button down that went up while the window was
    // away, or the click that brought it back; read as held, the next level
    // opened with one shot (a rocket, with the RPG up).
    if(captured)std::memset(mouse,0,sizeof mouse);
    return captured;
}
// A savestate load replaced the guest state: host requests that described
// the old state (stow, weapon restore, push, queued jumps) must not act on it.
void input_state_loaded() {
    hud_steps.store(0);
    crouch_latched=false;crouch_cancel_held=false;crouch_jump_consumed=false;
    interaction_pending=false;interaction_pulse=0;interaction_started=false;holster_pulse=0;swim_redraw=0;
    airborne_interact=false;cancel_restore();push_reset();jump_deadline=0;jump_pressed_at=0;
}
void input_release() {
    if (window && captured) relative(false);
    captured = false;
    console_hold = false;
    if(hold_focus_lost) {hold_focus_lost=false;focused=false;}
    capture_after=sequence+12;
    clear();
    pointer_disarm(); // D19Z
}
// D26J: the backtick console is an overlay with its own keyboard focus, not
// a capture loss. Gameplay keeps its active frame, epoch and toggles (C crouch
// latch, jetpack flight and altitude hold) and sees no new input: held keys,
// buttons, look and queued presses are dropped (their key-ups go to the
// console), the mouse is freed. Closing recaptures and takes still-held
// gameplay keys from the device state, as Escape/resume does.
bool input_console_holding() { return console_hold; }
static uint64_t activity_serial;
static double activity_ms;
static bool activity_was_active;
uint64_t input_activity_serial() { return activity_serial; }
double input_idle_ms() { return input_clock_ms()-activity_ms; }
static void console_change(bool open);
void input_console(bool open) {
    console_change(open);
    cursor_sync(); // D19Z6: the dart over the console
}
static void console_change(bool open) {
    console_open=open;
    if(!open) {
        if(!console_hold)return;
        if(hold_focus_lost) {input_release();return;}
        console_hold=false;
        controller_blocked|=controller_buttons;
        if(!(window && relative(true))) {input_release();return;}
        resync_held();
        return;
    }
    if(!(modern && focused && captured)) {input_release();return;}
    if(window)relative(false);
    console_hold=true;
    release_keys();
    std::memset(mouse,0,sizeof mouse);
    dx=dy=0;command_count=0;hud_steps.store(0);
    cheat_typing.reset();cheat_pending=Cheat::None;
    controller_blocked|=controller_buttons;
    controller_trigger_blocked|=(controller_axes[4]>8192?1u:0u)|(controller_axes[5]>8192?2u:0u);
    std::fill(controller_held,controller_held+action_count,false);controller_x=controller_y=0;
    interaction_pending=false;interaction_pulse=0;airborne_interact=false;
}
void input_release_for_menu() {
    if(captured)input_release();
    // The guest acknowledged the pause. Do not infer that acknowledgment
    // from a gap in host frames: a load/resume can finish before that gap.
    escape_hold=false;capture_offer=false;
}
void input_allow_capture(bool allow) {
    allow_capture = allow;
    if (!allow) input_release();
    cursor_sync(); // D19Z6: every host frame, and on entering F7 / settings / rewind
}
void input_pad_context(uint16_t pad) {
    if (captured && (pad & 9) != 9) {
        input_release();
        // Capture release clears held gameplay keys. Preserve the Select request
        // for six input frames so the original menu update can receive it.
        // Focus/other resets clear this pulse; it cannot repeat after expiry.
        if(!(pad&1))menu_select_deadline=sequence+6;
    }
}
bool input_wants_initial_capture() { return initial_capture && modern && !captured; }
// D20L: never while the level-end page is up over the running level (the
// game is in unpaused gameplay under it): the capture took the mouse and the
// menu keys from our page (OBEY OR DIE, second playtest).
// D20L4: nor under a stage's REPLAY LEVEL / GIVE UP list over the live level.
void input_offer_gameplay_capture() {
    // Nor while the level's exit runs (exit state 6-7: the time slip, the
    // page's CONTINUE before the next level loads): clicks on the loading
    // screen became captured presses and fired at the next level's start.
    if(ttk::level_end_vista_on() || ttk::death_list_live() || psx_mod_read_byte(0x800c5684)>=6) {capture_offer.store(false);return;}
    capture_offer_at.store(sequence); capture_offer.store(true);
}
static bool allowed(int code) {
    return code == 0 || code == 45 || code == 46 || code == 86 || code == 87
        || (code >= 4 && code <= 39 && code != 9)
        || code == 71 || code == 224 || code == 226 || code == 47 || code == 48 || code == 51 || code == 52 || code == 44 || code == 54 || code == 55 || code == 225 || code == 74 || code == 75 || code == 77 || code == 78 || code == 79 || code == 80 || (code >= -5 && code <= -1)
        // D20: F4, F5, F6, F9 and F12 (F2 / F3 are SAVE / LOAD GAME; the rest are the framework's).
        || code == 61 || code == 62 || code == 63 || code == 66 || code == 69;
}
void input_init(SDL_Window* w) {
    window = w;inventory_enter_down=false;crouch_latched=false;crouch_cancel_held=false;crouch_jump_consumed=false;
    cancel_restore();
    autorun = false;pad_running=pad_run_latch=pad_walk_on=false;
    key_run=key_run_option=always_run();
    initial_capture = !std::getenv("DNTTK_AUTO_CAPTURE") || std::strcmp(std::getenv("DNTTK_AUTO_CAPTURE"),"0");
    capture_offer=false;
    power_saver_start();   // D24W6
    const char* mode = std::getenv("DNTTK_INPUT_MODE");
    modern = mode && std::strcmp(mode, "modernized") == 0;
    shoulder = input_shoulder_value(std::getenv("DNTTK_CAMERA_SHOULDER"));
    const char* view = std::getenv("DNTTK_CAMERA_VIEW");
    first_person = view && !std::strcmp(view,"first");
    focused = w && (SDL_GetWindowFlags(w) & SDL_WINDOW_INPUT_FOCUS);
    clear();
    static const int defaults[action_count] = {
#define TTK_ACTION(name, token, code, pad) code,
#include "input_bindings.def"
#undef TTK_ACTION
    };
    std::copy(defaults, defaults + action_count, binds);
    std::copy(pad_defaults(), pad_defaults() + action_count, pad_binds);
    if (!modern) return;
    if (const char* pad_spec = std::getenv("DNTTK_PAD_BINDINGS")) {
        int parsed[action_count]{};
        if (parse_pad_bindings(pad_spec, parsed)) std::copy(parsed, parsed + action_count, pad_binds);
        else std::fprintf(stderr, "[TTK input] Invalid pad binding payload; using the default pad buttons.\n");
    }
    const char* spec = std::getenv("DNTTK_INPUT_BINDINGS");
    if (spec) {
        bool valid = std::strncmp(spec, "1:", 2) == 0;
        const char* cursor = spec + (valid ? 2 : 0);
        int parsed[action_count]{};
        for (int i = 0; valid && i < action_count; ++i) {
            char* end;
            long value = std::strtol(cursor, &end, 10);
            valid = end != cursor && value >= -5 && value <= 226 && allowed((int)value)
                && (value != 6 || i == holster || i == crouch || i == crouch_alt)
                && *end == (i + 1 == action_count ? '\0' : ',');
            for (int j = 0; j < i; ++j) if (parsed[j] == value && value != 0) valid = false;
            parsed[i] = (int)value;
            cursor = end + (*end ? 1 : 0);
        }
        if (valid) std::copy(parsed, parsed + action_count, binds);
        else std::fprintf(stderr, "[TTK input] Invalid binding payload; using defaults.\n");
    }
    std::fprintf(stderr, "[TTK input] Modernized controls: automatic gameplay capture; Escape pauses and frees the mouse; resume captures automatically. OPTIONS selects Modern or Legacy controls; F10 has no action.\n");
}
bool input_modernized() { return modern; }
long level_current();   // level_select.cpp
// D26N: a cheat code typed or pasted in the console works as typing it in play
// does (Modernized): the console closes and Duke's next update takes it (or
// the death scene's, for dnkroz), with the same refusals and confirmation.
bool cheat_console_command(const char* line,void (*say)(const char*),bool& close) {
    // D26D: dnscotty### (Duke 3D's level warp).
    if(!std::strncmp(line,scotty_code,std::strlen(scotty_code))) {
        const int warp=scotty_number(line);
        if(warp<0) {say("Usage: dnscotty103 - episode 1, level 3 (E1L3); 106 and 107 are episode 1's challenge stages");return true;}
        if(!modern) {say("Cheat codes are Modernized only");return true;}
        if(level_current()<0) {say("Start or load a game first");return true;}
        console_cheat=Cheat::Scotty;cheat_warp=warp;
        close=true;
        return true;
    }
    for(auto code:cheat_codes) {
        if(std::strcmp(line,code.text))continue;
        if(!modern) {say("Cheat codes are Modernized only");return true;}
        // D08G10: LEVEL SELECT is a menu switch: it needs no game.
        if(code.action==Cheat::Levels) {
            say(level_select_toggle() ? "LEVEL SELECT: ON - in the title, pause and death menus until you close the game" : "LEVEL SELECT: OFF");
            return true;
        }
        if(level_current()<0) {say("Start or load a game first");return true;}
        console_cheat=code.action;
        close=true;
        return true;
    }
    return false;
}
bool input_modern_controls() {
    if(psx_mod_read_word(0x800c27bc)==2 && psx_mod_read_half(0x800bcbb0)!=0) return false;
    const char* scheme=ttk_live_env("DNTTK_CONTROL_SCHEME");
    return modern && (!scheme || std::strcmp(scheme,"legacy"));
}
// D19G: bindings changed in the KEY BINDINGS page.
int input_binding_code(Action action) {return action>=0 && action<action_count ? binds[action] : 0;}
int input_default_code(Action action) {
    static const int defaults[action_count] = {
#define TTK_ACTION(name, token, code, pad) code,
#include "input_bindings.def"
#undef TTK_ACTION
    };
    return action>=0 && action<action_count ? defaults[action] : 0;
}
bool input_code_bindable(int code, Action action) {
    return allowed(code) && (code != SDL_SCANCODE_C || action == holster || action == crouch || action == crouch_alt);
}
// Bindings change in the menu, which owns the keys meanwhile; held keys are
// read through binds[] on the next gameplay frame.
void input_set_binding_codes(const int* codes) {
    if(codes[jump]!=binds[jump]) crouch_jump_consumed=false;
    if(codes[crouch]!=binds[crouch] || codes[crouch_alt]!=binds[crouch_alt]) {crouch_latched=false;crouch_cancel_held=false;crouch_jump_consumed=false;}
    for (int i = 0; i < action_count; ++i) binds[i] = codes[i];
}
void input_capture_key(bool on) {captured_key.store(no_key);key_capture.store(on);}
int input_take_captured_key() {return captured_key.exchange(no_key);}
bool input_captured_key_at(float& x,float& y) {
    std::lock_guard<std::mutex> lock(pointer_mutex);
    x=captured_key_x;y=captured_key_y;captured_key_x=captured_key_y=-1;
    return x>=0 && y>=0;
}
int input_no_key() {return no_key;}
// D19G: the view and shoulder the menu sets (P and H change them in game).
bool input_first_person() {return first_person;}
int input_shoulder() {return shoulder;}
void input_set_view(bool first) {first_person=first;}
void input_set_shoulder(int side) {shoulder=side==camera_classic?camera_classic:side>0?1:side<0?-1:0;}
int input_shoulder_value(const char* name) {
    if(!name) return 0;
    return !std::strcmp(name,"right") ? 1 : !std::strcmp(name,"left") ? -1 : !std::strcmp(name,"classic") ? camera_classic : 0;
}
const char* input_shoulder_name(int side) {return side==camera_classic ? "classic" : side>0 ? "right" : side<0 ? "left" : "center";}
const char* input_binding_name(Action action) {
    if(action<0 || action>=action_count)return "";
    const int code=binds[action];
    if(code==0)return "Unbound";
    static const char* mouse_names[]={"","Mouse1","Mouse3","Mouse2","Mouse4","Mouse5"};
    return code<0?mouse_names[-code]:SDL_GetScancodeName(SDL_Scancode(code));
}
// An Alt binding means either Alt key.
// Either Alt / either Shift satisfies a left-modifier binding.
static bool down(int code) { return code < 0 ? mouse[-code] : code==SDL_SCANCODE_LALT ? keys[code] || keys[SDL_SCANCODE_RALT] :
    code==SDL_SCANCODE_LSHIFT ? keys[code] || keys[SDL_SCANCODE_RSHIFT] : keys[code]; }
static bool raw_action_down(int action) {
    return (binds[action] && down(binds[action])) || controller_held[action];
}
// D70A: the map's scroll mode takes Duke's movement and turning (every path
// that reads them: walking, ladders, swimming, the jetpack, the pad bits).
static bool scroll_taken(int action) {
    return (action==move_forward || action==move_back || action==move_left || action==move_right ||
        action==turn_left || action==turn_right) && input_automap_scroll();
}
static bool action_down(int action) {
    return !scroll_taken(action) && raw_action_down(action);
}
// Ctrl remains momentary. The separate C action keeps a stance until toggled.
static bool crouch_down() {
    return (!crouch_cancel_held && action_down(crouch)) || crouch_latched;
}
static bool jump_down() { return !crouch_jump_consumed && action_down(jump); }
// How long a press waits for the ground: 0.13 s, with SOURCE ground 0.2 s, so one
// made in the last of a flight or a climb still jumps (D08AK3).
static uint64_t jump_window() {return source_takeoffs()?12:8;}
static void crouch_jump_press();
static void test_controllers();
// D08AK3: the jump key or button as late as it can be read. Events come in with the
// runtime's pump once a field; at a player update this looks at what the OS has
// delivered since (as the late camera does for the mouse). The event stays queued
// for the next pump, which then does everything but count it a second time.
static double jump_seen_ms=-1;
static bool pad_jump_seen;   // a pad's press the next field must not count again
static bool jump_event(const SDL_Event& e) {
#if defined(PSX_SDL3)
    if(e.type==SDL_EVENT_KEY_DOWN)return !e.key.repeat && (int)e.key.scancode==binds[jump];
#else
    if(e.type==SDL_KEYDOWN)return !e.key.repeat && (int)e.key.keysym.scancode==binds[jump];
#endif
    return e.type==SDL_MOUSEBUTTONDOWN && binds[jump]==-int(e.button.button);
}
static bool jump_button(const SDL_Event& e) {
#if defined(PSX_SDL3)
    return e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN && pad_binds[jump]==e.gbutton.button+1;
#else
    return e.type==SDL_CONTROLLERBUTTONDOWN && pad_binds[jump]==e.cbutton.button+1;
#endif
}
static bool jump_counted(const SDL_Event& e) {return jump_seen_ms>=0 && event_ms(e)<=jump_seen_ms+0.5;}
void input_jump_late() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_LATE_PEEK");return !(t && t[0]=='0' && !t[1]);}();
    if(!on || !modern || !focused || !captured || push_latched || crouch_latched || crouch_jump_consumed || console_hold ||
       event_thread.load(std::memory_order_relaxed)!=this_thread())return;
    test_controllers();
    SDL_PumpEvents();
    SDL_Event events[64];
#if defined(PSX_SDL3)
    constexpr auto button_type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;
#else
    constexpr auto button_type=SDL_CONTROLLERBUTTONDOWN;
#endif
    for(int kind=0;kind<3;++kind) {
        if(kind==2 && (!controller_connected || !input_controller_owns_gameplay()))continue;
        const auto type=kind==0?SDL_KEYDOWN:kind==1?SDL_MOUSEBUTTONDOWN:button_type;
        const int n=SDL_PeepEvents(events,64,SDL_PEEKEVENT,type,type);
        for(int i=0;i<n;++i)if((kind==2?jump_button(events[i]):jump_event(events[i])) && !jump_counted(events[i])) {
            jump_seen_ms=event_ms(events[i]);
            if(kind==2)pad_jump_seen=true;
            jump_deadline=sequence+jump_window();jump_pressed_at=sequence;
        }
    }
}
static void crouch_jump_press() {
    if(!crouch_latched) return;
    crouch_latched=false;
    if(source_takeoffs()) return;   // up and off at once
    crouch_jump_consumed=true;
    crouch_cancel_held=binds[crouch] && action_down(crouch);
    jump_deadline=jump_pressed_at=0;
}
// D08Q11: a ground jetpack start stands Duke up into the lift, as a crouch
// jump does: the C stance ends and a crouch key already held stays ignored
// until released, so neither reads as Descend on the first flight update
// (this update's published frame included).
void input_jetpack_started(bool ground) {
    const bool latched=crouch_latched;
    crouch_latched=false;
    if(ground && action_down(crouch)) crouch_cancel_held=true;
    if(latched || ground) frame.held[crouch]=crouch_down();
}
static bool crouch_binding_event(int code) {
    return code==binds[crouch] ||
        (binds[crouch]==SDL_SCANCODE_LSHIFT && code==SDL_SCANCODE_RSHIFT) ||
        (binds[crouch]==SDL_SCANCODE_LALT && code==SDL_SCANCODE_RALT);
}
static void momentary_crouch_press() {
    // Take over a latched stance without standing: this physical hold now
    // owns crouch, and releasing it requests standing through normal clearance.
    if(crouch_latched) {crouch_latched=false;crouch_cancel_held=false;}
}
static bool crouch_toggle_context() {
    return input_modern_controls() && interaction_alive() &&
        !swim_input_ready() && !swim_thrust_input_ready() && !jetpack_input_ready() &&
        !traversal_input_ready() && !traversal_camera_ready();
}
static void toggle_crouch() {
    if(crouch_latched) {crouch_latched=false;return;}
    if(crouch_toggle_context() && (movement_ready() || locomotion_input_ready() ||
       crouch_walk_input_ready() || airborne_input_ready())) crouch_latched=true;
}
// D08T1: primary Grab also provides original precision aim when selected.
static bool legacy_aim() {
    const char* mode=ttk_live_env("DNTTK_WEAPON_AIM");
    return !independent_camera() || !mode || std::strcmp(mode,"view");
}
static bool grab_down() {
    return (!legacy_aim() && action_down(grab)) || action_down(grab_alt);
}
static bool aim_down() {
    return (binds[original_aim] && action_down(original_aim)) || (binds[grab] && legacy_aim() && action_down(grab));
}
// D19Z11: the hints name the pad's button while a pad was used last (the
// menu prompts' device, input_prompt_device), the key otherwise or when the
// pad has no button for the action.
static bool hint_pad() {return input_prompt_device()!=PromptDevice::Keyboard;}
static const char* hint_pad_label(int code) {return hint_pad() && code ? input_pad_name(code,input_pad_type()) : nullptr;}
// The live input that grabs, for prompts: RMB, ALT, or the bound key's name.
static const char* grab_label() {
    if(const char* pad=hint_pad_label(pad_binds[grab] && !legacy_aim() ? pad_binds[grab] : pad_binds[grab_alt])) return pad;
    const int code=binds[grab] && !legacy_aim() ? binds[grab] : binds[grab_alt];
    static char text[32];
    if(!code)return "GRAB";
    if(code<0) {static const char* names[]={"","LMB","MMB","RMB","MOUSE4","MOUSE5"};return names[-code];}
    if(code==SDL_SCANCODE_LALT)return "ALT";
    std::snprintf(text,sizeof text,"%s",SDL_GetScancodeName(SDL_Scancode(code)));
    for(char* c=text;*c;++c)*c=char(std::toupper((unsigned char)*c));
    return text;
}
static bool pad_run_owns() {
    if(!controller_connected) return false;
    if(controller_x || controller_y) return true;
    // At rest (rising in water, hovering) the pad still decides while it is
    // the device in use, unless a key moves Duke.
    return device==Device::Controller && !action_down(move_forward) && !action_down(move_back) && !action_down(move_left) && !action_down(move_right);
}
// D08AA: Shift (or Caps Lock) decides walk/run in water as on land; shallow
// water no longer forces the run (D08AB: unless SWIMMING is original).
// D09D: while the pad moves Duke its STICK RUN rule decides (controller_run_step), else ALWAYS RUN (D09G).
bool input_running(bool allow_wade_override) {
    if(allow_wade_override && wade_full_speed_ready())return true;
    if(pad_run_owns()) return pad_run_mode()==PadRun::Hold ? autorun != action_down(walk) : pad_running;
    return key_run != action_down(walk);
}
bool input_grab_stow() {return grab_stow && !action_down(interact);}
bool input_auto_stow_pending() {
    return modern && focused && captured && restore_owned &&
        (push_request || ((interaction_pending || airborne_interact) && interaction_started && sequence<=interaction_deadline));
}
// D08X: E is held (or its press is still pending, or the airborne reach it
// started is live) during a jump: the host may arm the original reach early.
bool input_airborne_reach_held() {
    return modern && focused && captured && !push_latched && !push_request &&
        !ledge_dropping && ((action_down(interact) && !climb_exit_e_spent) || airborne_interact || interaction_pending || ladder_leap_active() || air_grab_wanted());
}
bool input_ledge_dropping() {return ledge_dropping;}
bool input_jump_pending() {
    return modern && focused && captured && jump_deadline && sequence<=jump_deadline;
}
// D66E A/B: DNTTK_MANTLE_RESTORE=0 leaves an E-stowed weapon to the landing restore.
bool input_restore_owned() {
    static const bool on=[]{const char* t=std::getenv("DNTTK_MANTLE_RESTORE");return !(t && t[0]=='0');}();
    return on && modern && restore_owned && !push_request && !push_latched;
}
void input_restore_served() {cancel_restore();}
bool input_push_grab_owns_cross() {
    return modern && focused && captured && (push_request || push_latched);
}
bool input_interact_owns_cross() {
    return modern && focused && captured && !push_latched && !push_request &&
        (action_down(interact) || airborne_interact || interaction_pending || ladder_leap_active() ||
         (interaction_pulse && sequence<=interaction_pulse));
}
bool input_take_swim_redraw() {
    if(!modern || !focused || !captured || !swim_redraw || sequence>swim_redraw) {swim_redraw=0;return false;}
    swim_redraw=0;return true;
}
bool input_take_jump() {
    if(!input_jump_pending())return false;
    jump_deadline=jump_pressed_at=0;return true;
}
// D08Z11: a jump still held at a landing counts as a fresh press (the run
// continuation 78 hands over to the stride, which takes only buffered presses).
void input_keep_jump() {if(input_jump_pending())jump_deadline=std::max(jump_deadline,sequence+4);}   // D08AK3
bool input_rejump_held() {
    if(!modern || !focused || !captured || push_latched || !jump_down())return false;
    if(!input_jump_pending()){jump_deadline=sequence+jump_window();jump_pressed_at=sequence;}
    return true;
}

// ---- D19F1: the prompts' device ----
static PSX_RL std::atomic<int> prompt_device{(int)PromptDevice::Keyboard};
PSX_RL_COPY(prompt_device)
static double prompt_mouse_travel;static uint64_t prompt_mouse_at;
PromptDevice input_prompt_device() {return (PromptDevice)prompt_device.load(std::memory_order_relaxed);}
static void prompt_keyboard_event(const SDL_Event& e) {
    if((e.type==SDL_KEYDOWN && !e.key.repeat) || e.type==SDL_MOUSEBUTTONDOWN || e.type==SDL_MOUSEWHEEL) {
        prompt_device.store((int)PromptDevice::Keyboard,std::memory_order_relaxed);prompt_mouse_travel=0;return;
    }
    if(e.type==SDL_MOUSEMOTION) {
        // a resting hand's twitch never switches: 24 px within 300 ms does
        const uint64_t now=SDL_GetTicks();
        if(now-prompt_mouse_at>300) prompt_mouse_travel=0;
        prompt_mouse_at=now;
        prompt_mouse_travel+=std::fabs((double)e.motion.xrel)+std::fabs((double)e.motion.yrel);
        if(prompt_mouse_travel>24) prompt_device.store((int)PromptDevice::Keyboard,std::memory_order_relaxed);
    }
}
// D19AG: SDL's pad type as a glyph family: PS3 / PS4 / PS5 pads PlayStation,
// a Switch Pro pad or Joy-Cons Switch, any other pad (Xbox pads, Steam
// Input's virtual Xbox pad) Xbox.
static std::atomic<int> pad_type{(int)PromptDevice::Xbox};
PromptDevice input_pad_type() {return (PromptDevice)pad_type.load(std::memory_order_relaxed);}
static PromptDevice pad_kind(SDL_GameController* handle) {
    const auto type=SDL_GameControllerGetType(handle);
    if(type==SDL_CONTROLLER_TYPE_PS3 || type==SDL_CONTROLLER_TYPE_PS4 || type==SDL_CONTROLLER_TYPE_PS5) return PromptDevice::PlayStation;
    if(type==SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO || type==SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR ||
       type==SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT || type==SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT) return PromptDevice::Switch;
    return PromptDevice::Xbox;
}
// What the pad prints for a pad code (KEY BINDINGS' messages, D19AG; the
// gameplay hints, D19Z11).
const char* input_pad_name(int code,PromptDevice type) {
    static const char* const ps[]={"NONE","CROSS","CIRCLE","SQUARE","TRIANGLE","SELECT","","START","L3","R3","L1","R1",
        "D-PAD UP","D-PAD DOWN","D-PAD LEFT","D-PAD RIGHT","L2","R2"};
    static const char* const xb[]={"NONE","A","B","X","Y","VIEW","","MENU","LS","RS","LB","RB",
        "D-PAD UP","D-PAD DOWN","D-PAD LEFT","D-PAD RIGHT","LT","RT"};
    static const char* const nx[]={"NONE","B","A","Y","X","MINUS","","PLUS","LS","RS","L","R",
        "D-PAD UP","D-PAD DOWN","D-PAD LEFT","D-PAD RIGHT","ZL","ZR"};
    if(code<0 || code>=pad_code_count) return "";
    return type==PromptDevice::PlayStation ? ps[code] : type==PromptDevice::Switch ? nx[code] : xb[code];
}
static void prompt_pad_sample(unsigned seat,SDL_GameController* handle,uint32_t buttons,const int16_t* axes) {
    static uint32_t previous[2];static uint8_t pushed[2];
    uint8_t now=0;
    for(int a=0;a<4;++a) if(axes[a]>16384 || axes[a]<-16384) now|=1u<<a;
    for(int a=4;a<6;++a) if(axes[a]>16384) now|=1u<<a;
    const bool fresh=(buttons&~previous[seat]) || (now&~pushed[seat]);
    previous[seat]=buttons;pushed[seat]=now;
    if(!fresh || !handle) return;
    pointer_disarm(); // D19Z: the pad has the selection now
    const PromptDevice kind=pad_kind(handle);
    const int next=(int)kind;
    static const bool trace=std::getenv("DNTTK_PROMPT_TRACE")!=nullptr;
    static const char* const names[]={"keyboard","playstation","xbox","switch"};
    if(trace && prompt_device.load()!=next) std::fprintf(stderr,"[TTK prompts] seat %u type %d: %s\n",seat,(int)SDL_GameControllerGetType(handle),names[next]);
    prompt_device.store(next,std::memory_order_relaxed);
    pad_type.store(next,std::memory_order_relaxed);
    prompt_mouse_travel=0;
}

// D19Z: pointer motion and buttons while uncaptured, for our menus.
static void pointer_event(const SDL_Event& e) {
    if(captured || console_hold) return;
#if defined(PSX_SDL3)
    if(e.type==SDL_EVENT_WINDOW_MOUSE_LEAVE && e.window.windowID==SDL_GetWindowID(window)) {
        // Off the window: over nothing (a lit prompt goes dark).
        std::lock_guard<std::mutex> lock(pointer_mutex);
        if(pointer_state.valid && pointer_armed) {pointer_state.x=pointer_state.y=-1;pointer_state.moved=true;}
        return;
    }
#endif
    const bool motion=e.type==SDL_MOUSEMOTION && e.motion.windowID==SDL_GetWindowID(window);
    const bool button=(e.type==SDL_MOUSEBUTTONDOWN || e.type==SDL_MOUSEBUTTONUP) && e.button.windowID==SDL_GetWindowID(window);
    if(!motion && !button) return;
    int w=0,h=0;SDL_GetWindowSize(window,&w,&h);
    if(w<=0 || h<=0) return;
    const float x=(float)(motion ? e.motion.x : e.button.x)/(float)w, y=(float)(motion ? e.motion.y : e.button.y)/(float)h;
    std::lock_guard<std::mutex> lock(pointer_mutex);
    MenuKeys::Pointer& p=pointer_state;
    p.valid=true;p.x=x;p.y=y;
    if(motion) {
        pointer_travel+=std::fabs((double)e.motion.xrel)+std::fabs((double)e.motion.yrel);
        if(pointer_travel>=8) pointer_armed=true;
        if(pointer_armed) p.moved=true;
        return;
    }
    if(e.button.button==SDL_BUTTON_RIGHT) {
        // Right click: Back, as Escape (not while KEY BINDINGS waits: it binds).
        if(e.type==SDL_MOUSEBUTTONDOWN && !key_capture.load() && menu_downs[5].load()<6) {++menu_downs[5];ttk_menu_press(0);}
        return;
    }
    if(e.button.button!=SDL_BUTTON_LEFT) return;
    if(e.type==SDL_MOUSEBUTTONDOWN) {
        if(key_capture.load()) {captured_key_x=x;captured_key_y=y;return;} // the capture takes it
        if(!p.presses) {p.press_x=x;p.press_y=y;}
        if(p.presses<6) ++p.presses;
        p.held=true;pointer_armed=true;
        ttk_menu_press(0);
    } else {
        if(!p.held) return; // its press went to the capture, or came before
        if(p.releases<6) ++p.releases;
        p.held=false;
    }
}

// D18F: the movie player's skip keys (movie_player.cpp registers them).
static void (*skip_press_fn)()=nullptr;
static void (*skip_held_fn)(bool)=nullptr;
void input_set_skip_handlers(void (*press)(),void (*held)(bool)) {skip_press_fn=press;skip_held_fn=held;}
static WindowEvent window_event_of(const SDL_Event& e) {
#if defined(PSX_SDL3)
    if(e.type<SDL_EVENT_WINDOW_FIRST || e.type>SDL_EVENT_WINDOW_LAST || e.window.windowID!=SDL_GetWindowID(window)) return WindowEvent::None;
    switch(e.type) {
    case SDL_EVENT_WINDOW_FOCUS_GAINED: return WindowEvent::Front;
    case SDL_EVENT_WINDOW_FOCUS_LOST: return WindowEvent::NotFront;
    case SDL_EVENT_WINDOW_MINIMIZED: case SDL_EVENT_WINDOW_HIDDEN: case SDL_EVENT_WINDOW_OCCLUDED: return WindowEvent::Hidden;
    case SDL_EVENT_WINDOW_SHOWN: case SDL_EVENT_WINDOW_EXPOSED: case SDL_EVENT_WINDOW_RESTORED: return WindowEvent::Shown;
    default: return WindowEvent::None;
    }
#else
    if(e.type!=SDL_WINDOWEVENT || e.window.windowID!=SDL_GetWindowID(window)) return WindowEvent::None;
    switch(e.window.event) {
    case SDL_WINDOWEVENT_FOCUS_GAINED: return WindowEvent::Front;
    case SDL_WINDOWEVENT_FOCUS_LOST: return WindowEvent::NotFront;
    case SDL_WINDOWEVENT_MINIMIZED: case SDL_WINDOWEVENT_HIDDEN: return WindowEvent::Hidden;
    case SDL_WINDOWEVENT_SHOWN: case SDL_WINDOWEVENT_EXPOSED: case SDL_WINDOWEVENT_RESTORED: return WindowEvent::Shown;
    default: return WindowEvent::None;
    }
#endif
}
void input_event(const SDL_Event& e) {
    if (!window) return;
    event_thread.store(this_thread(),std::memory_order_relaxed); // D19Z7
    if(e.type==SDL_MOUSEMOTION && e.motion.windowID==SDL_GetWindowID(window)) count_mouse_report(event_ticks(e)); // D24W8
    prompt_keyboard_event(e);driver_notice_event(e); // D19F1, D24L
    if(modern) window_event(window_event_of(e),SDL_GetTicks()/1000.0);   // D24W4
#if defined(PSX_SDL3)
    if ((e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WINDOW_MINIMIZED)
        && e.window.windowID == SDL_GetWindowID(window)) {
        if(console_hold) {hold_focus_lost=true;return;}
        focused = false; input_release(); cursor_sync(); return;
    }
    if (e.type == SDL_EVENT_WINDOW_FOCUS_GAINED && e.window.windowID == SDL_GetWindowID(window)) {
        if(console_hold) {hold_focus_lost=false;return;}
        focused = true; clear(); cursor_sync(); return;
    }
#else
    if (e.type == SDL_WINDOWEVENT && e.window.windowID == SDL_GetWindowID(window)) {
        if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST || e.window.event == SDL_WINDOWEVENT_MINIMIZED) {
            if(console_hold) {hold_focus_lost=true;return;}
            focused = false; input_release(); cursor_sync(); return;
        }
        if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
            if(console_hold) {hold_focus_lost=false;return;}
            focused = true; clear(); cursor_sync(); return;
        }
    }
#endif
    if (e.type == SDL_QUIT) {   // the window closes, or QUIT GAME
        if(modern && mouse_reports_most) {std::fprintf(stderr,"[TTK input] fastest mouse movement: about %u reports a second\n",input_mouse_rate());mouse_reports_most=0;}
        lamp_bake_give_up(); input_release(); return;
    }
    // D18F: a key, button or click that skips a movie or a card (note 657).
#if defined(PSX_SDL3)
    if((e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && (e.key.scancode==SDL_SCANCODE_ESCAPE || e.key.scancode==SDL_SCANCODE_RETURN
        || e.key.scancode==SDL_SCANCODE_KP_ENTER || e.key.scancode==SDL_SCANCODE_SPACE))
       || e.type==SDL_EVENT_MOUSE_BUTTON_DOWN
       || (e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN && (e.gbutton.button==SDL_GAMEPAD_BUTTON_START || e.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH
        || e.gbutton.button==SDL_GAMEPAD_BUTTON_EAST))) {if(skip_press_fn) skip_press_fn();}
#else
    if((e.type==SDL_KEYDOWN && !e.key.repeat && (e.key.keysym.scancode==SDL_SCANCODE_ESCAPE || e.key.keysym.scancode==SDL_SCANCODE_RETURN
        || e.key.keysym.scancode==SDL_SCANCODE_KP_ENTER || e.key.keysym.scancode==SDL_SCANCODE_SPACE))
       || e.type==SDL_MOUSEBUTTONDOWN
       || (e.type==SDL_CONTROLLERBUTTONDOWN && (e.cbutton.button==SDL_CONTROLLER_BUTTON_START || e.cbutton.button==SDL_CONTROLLER_BUTTON_A
        || e.cbutton.button==SDL_CONTROLLER_BUTTON_B))) {if(skip_press_fn) skip_press_fn();}
#endif
    // SDL can deliver the owned key release after focus has been lost.
    if(e.type==SDL_KEYUP && e.key.windowID==SDL_GetWindowID(window)) {
#if defined(PSX_SDL3)
        if(e.key.scancode==SDL_SCANCODE_RETURN)inventory_enter_down=false;
#else
        if(e.key.keysym.scancode==SDL_SCANCODE_RETURN)inventory_enter_down=false;
#endif
    }
    if (!modern || !focused) return;
    pointer_event(e); // D19Z
    // D19G: the KEY BINDINGS page waits for one key or mouse button; it goes
    // to the menu alone (no menu taps, cheats, capture or gameplay action).
    if (key_capture.load()) {
        if (e.type == SDL_KEYDOWN && e.key.windowID == SDL_GetWindowID(window) && !e.key.repeat) {
#if defined(PSX_SDL3)
            captured_key.store((int)e.key.scancode);
#else
            captured_key.store((int)e.key.keysym.scancode);
#endif
            return;
        }
        if (e.type == SDL_MOUSEBUTTONDOWN && e.button.windowID == SDL_GetWindowID(window)) {
            if (e.button.button >= 1 && e.button.button < 6) captured_key.store(-int(e.button.button));
            return;
        }
        if (e.type == SDL_KEYDOWN || e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEWHEEL) return;
    }
    if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
        if (e.key.windowID != SDL_GetWindowID(window)) return;
#if defined(PSX_SDL3)
        int code = e.key.scancode;
        int mods = e.key.mod;
#else
        int code = e.key.keysym.scancode;
        int mods = e.key.keysym.mod;
#endif
        bool pressed = e.type == SDL_KEYDOWN;
        if (pressed && e.key.repeat) {note_menu_repeat(code);return;}
        if(pressed)note_menu_down(code,mods);
        // Enter uses the selected gadget while captured (EDuke Inventory). Escape pauses.
        if(code==SDL_SCANCODE_RETURN && pressed) {
            if(inventory_enter_down)return;
            if(captured && input_modern_controls() && !(mods&(KMOD_CTRL|KMOD_ALT|KMOD_GUI))) {
                inventory_enter_down=true;command(item_use);return;
            }
        }
        // Scheme selection belongs to OPTIONS. F10 cannot disable recovery.
        if (code == SDL_SCANCODE_F10) return;
        // D08G5: typing only owns the keyboard. Mouse look stays live, and a key
        // that breaks the sequence acts at once as its normal gameplay key.
        if(captured && input_modern_controls() && !(mods&(KMOD_CTRL|KMOD_ALT|KMOD_GUI))) {
            const bool typing=cheat_typing.active();
            // D26D: digits too while a code is being typed (dnscotty103).
            const bool digit=typing && code>=SDL_SCANCODE_1 && code<=SDL_SCANCODE_0;
            if(pressed && ((code>=SDL_SCANCODE_A && code<=SDL_SCANCODE_Z) || digit)) {
                const char ch=digit ? (code==SDL_SCANCODE_0 ? '0' : char('1'+code-SDL_SCANCODE_1)) : char('a'+code-SDL_SCANCODE_A);
                auto result=cheat_typing.feed(ch,sequence);
                if(result==Cheat::Scotty)cheat_warp=cheat_typing.warp;
                if(cheat_typing.active() || result!=Cheat::None) {
                    if(!typing)release_keys();
                    if(result!=Cheat::None) {cheat_pending=result;cheat_deadline=sequence+120;}
                    return;
                }
            } else if(typing && pressed) {
                cheat_typing.reset();
            } else if(typing) {
                return;
            }
        }
        if(pressed && code!=0 && quick_press(code,mods)) return;
        // D70: Tab cycles the level map; Escape with a map up only closes it
        // (EDuke32: the next Tab brings the same map back), never pausing.
        if(pressed && captured && modern && !(mods&(KMOD_CTRL|KMOD_ALT|KMOD_GUI))) {
            if(code==SDL_SCANCODE_TAB && automap_input_tab()) return;
            if(code==SDL_SCANCODE_ESCAPE && automap_input_escape()) return;
            if(code==SDL_SCANCODE_F && automap_input_follow()) return;   // D70A
        }
        // Escape, F7 savestate and other host overlays return to menu input.
        // F7 requests recapture even if the
        // mouse is already free: otherwise loading slot 2 leaves WASD/mouse
        // dead. Enter never pauses.
        if (pressed && (code == SDL_SCANCODE_ESCAPE
            || (code >= SDL_SCANCODE_F1 && code <= SDL_SCANCODE_F12)
            || (mods & KMOD_GUI) || (code==SDL_SCANCODE_TAB && (mods & KMOD_ALT)))) {
            initial_capture=true;
            const bool was_captured=captured;
            input_release();
            // Only an Escape from running gameplay (captured, or offers still
            // arriving) holds recapture. Escape in the pause menu resumes and
            // must let the resumed offers recapture at once.
            if(code==SDL_SCANCODE_ESCAPE && allow_capture) {
                escape_start_deadline=sequence+6;
                if(was_captured || sequence-capture_offer_at.load()<=capture_offer_window) {
                    escape_hold=true;escape_at=sequence;
                }
                if(was_captured)std::fprintf(stderr,"[TTK input] Mouse released (Escape)\n");
            }
        }
        if (pressed && captured && code == SDL_SCANCODE_CAPSLOCK) {
            autorun = !autorun;key_run = !key_run;
            // The notice is about the device in use: a pad on STICK RUN HOLD has its own state.
            const bool on = pad_run_owns() && pad_run_mode()==PadRun::Hold ? autorun : key_run;
            input_notice(on ? "RUN MODE ON" : "RUN MODE OFF");
            std::fprintf(stderr, "[TTK input] Autorun %s\n", on ? "on" : "off");
        }
        if(pressed && captured && !(mods&(KMOD_CTRL|KMOD_ALT|KMOD_GUI)) && !automap_visible()) hud_press(code);
        if(pressed && captured && code==binds[jump]) crouch_jump_press();
        if(pressed && captured && crouch_binding_event(code)) momentary_crouch_press();
        if(pressed && captured && code==binds[crouch_alt]) toggle_crouch();
        // Inventory sits before weapon_previous in Action order, so it is not in the
        // edge-command loop below. I toggles the crosshair; RShift still opens Select.
        if(pressed && captured && code==binds[inventory] &&
           !(mods&(KMOD_CTRL|KMOD_ALT|KMOD_GUI))) {
            ttk_aim_toggle_crosshair();
            input_notice(ttk_aim_crosshair_enabled()?"CROSSHAIR ON":"CROSSHAIR OFF");
        }
        // D10C look keys (after mission_next) are held, never commands.
        if(pressed && captured)for(int i=weapon_previous;i<=mission_next;++i)
            if(code==binds[i])command(i);
        if(pressed && captured)for(int i:{camera_recenter,camera_shoulder,camera_view,look_up,look_down})
            if(code==binds[i])camera_action(i);
        if(code==SDL_SCANCODE_LALT || code==SDL_SCANCODE_RALT)wheel_fraction=0;
        if (code >= 0 && code < 512) keys[code] = pressed;
        if(code>0 && (code==binds[hud_less] || code==binds[hud_more])) automap_zoom_keys();
        if(!pressed && crouch_binding_event(code) && !action_down(crouch)) crouch_cancel_held=false;
        if(!pressed && code==binds[jump]) crouch_jump_consumed=false;
        if (pressed) device = Device::Keyboard;
        // Space is always jump; while Duke holds an object it is ignored.
        if(pressed && captured && code==binds[jump] && !push_latched && !crouch_jump_consumed) {
            if(!jump_counted(e)) {jump_deadline=sequence+jump_window();jump_pressed_at=sequence;}
            // Armed run-jumps often press E during flight. If E is already held
            // at takeoff, keep/refresh the stow lease so the weapon clears early.
            if(action_down(interact) || interaction_pending) {
                interaction_pending=true;interaction_deadline=sequence+120;
            }
        }
        // E is always the normal interaction/mantle; during a grab it lets go first.
        if(pressed && captured && code==binds[interact]) {
            if(push_latched || push_request)push_let_go();
            interaction_pending=true;interaction_deadline=sequence+120;interaction_pulse=0;interaction_started=false;holster_pulse=0;
            // D08J9: weapon out on the ground, the game's finder decides at
            // once whether a door is there (door_use.inc), firing or not.
            if(!push_latched && !push_request && door_use_ready()) door_use_request();
            // D71: and whether only plain wall (or nothing) is in front.
            if(!push_latched && !push_request && !input_jump_pending() && wall_press_ready()) wall_press_request();
        }
        if(pressed && captured && code==binds[holster]) {
            cancel_restore();airborne_interact=false;interaction_pending=false;interaction_pulse=0;interaction_started=false;holster_pulse=0;swim_redraw=0;
            // Deliberate holster key only — E auto-stow never publishes these quotes.
            if(weapon_drawn())input_notice("WEAPON LOWERED");
            else if(weapon_holstered() || fire_draw_ready())input_notice("WEAPON RAISED");
        }
    } else if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) {
        if (e.button.windowID != SDL_GetWindowID(window)) return;
        if(e.type==SDL_MOUSEBUTTONDOWN)cheat_typing.reset();
        if(e.type==SDL_MOUSEBUTTONDOWN && e.button.button<6 && quick_press(-int(e.button.button),(int)SDL_GetModState())) return;
        // Classic split-screen has no mouse-look capture, but its keyboard
        // seat still owns bound mouse buttons. Do not run campaign commands.
        if(input_split_keyboard() && !captured && e.button.button<6) {
            mouse[e.button.button]=e.type==SDL_MOUSEBUTTONDOWN;
            device=Device::Mouse;
            return;
        }
        if (captured && e.button.button < 6) {
            if(e.type==SDL_MOUSEBUTTONDOWN && !mouse[e.button.button] && binds[jump]==-int(e.button.button)) crouch_jump_press();
            if(e.type==SDL_MOUSEBUTTONUP && binds[jump]==-int(e.button.button)) crouch_jump_consumed=false;
            if(e.type==SDL_MOUSEBUTTONDOWN && !mouse[e.button.button] && binds[crouch]==-int(e.button.button)) momentary_crouch_press();
            if(e.type==SDL_MOUSEBUTTONDOWN && !mouse[e.button.button] && binds[crouch_alt]==-int(e.button.button)) toggle_crouch();
            mouse[e.button.button] = e.type == SDL_MOUSEBUTTONDOWN;
            if(e.type==SDL_MOUSEBUTTONUP && binds[crouch]==-int(e.button.button)) crouch_cancel_held=false;
            if(e.type==SDL_MOUSEBUTTONDOWN && binds[inventory]==-int(e.button.button)) {
                ttk_aim_toggle_crosshair();
                input_notice(ttk_aim_crosshair_enabled()?"CROSSHAIR ON":"CROSSHAIR OFF");
            }
            if(e.type==SDL_MOUSEBUTTONDOWN) hud_press(-int(e.button.button));
            if(e.type==SDL_MOUSEBUTTONDOWN)for(int i=weapon_previous;i<=mission_next;++i)
                if(binds[i]==-int(e.button.button))command(i);
            if(e.type==SDL_MOUSEBUTTONDOWN)for(int i:{camera_recenter,camera_shoulder,camera_view,look_up,look_down})
                if(binds[i]==-int(e.button.button))camera_action(i);
            device = Device::Mouse;
            if(e.type==SDL_MOUSEBUTTONDOWN && binds[jump]==-int(e.button.button) && !push_latched && !crouch_jump_consumed) {
                if(!jump_counted(e))jump_deadline=sequence+jump_window();
                if(action_down(interact) || interaction_pending) {
                    interaction_pending=true;interaction_deadline=sequence+120;
                }
            }
            if(e.type==SDL_MOUSEBUTTONDOWN && binds[interact]==-int(e.button.button)) {
                if(push_latched || push_request)push_let_go();
                interaction_pending=true;interaction_deadline=sequence+120;interaction_pulse=0;interaction_started=false;holster_pulse=0;
                if(!push_latched && !push_request && !input_jump_pending() && wall_press_ready()) wall_press_request();   // D71
            }
            if(e.type==SDL_MOUSEBUTTONDOWN && binds[holster]==-int(e.button.button)) {
                cancel_restore();airborne_interact=false;
                interaction_pending=false;interaction_pulse=0;interaction_started=false;holster_pulse=0;swim_redraw=0;
                if(weapon_drawn())input_notice("WEAPON LOWERED");
                else if(weapon_holstered() || fire_draw_ready())input_notice("WEAPON RAISED");
            }
        }
    } else if (e.type == SDL_MOUSEWHEEL && !captured && e.wheel.windowID == SDL_GetWindowID(window)) {
        // D19D: uncaptured, the wheel moves a menu cursor (input_pad()).
        double amount=e.wheel.y;
        if(e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED)amount=-amount;
        if(!std::isfinite(amount) || !amount)return;
        const int step=amount>0?1:-1, pending=menu_wheel.load();
        ttk_menu_press(0); // D19B diagnostics
        if(pending*step<0)menu_wheel.store(step);
        else if(std::abs(pending)<6)menu_wheel.store(pending+step);
    } else if (e.type == SDL_MOUSEWHEEL && captured && e.wheel.windowID == SDL_GetWindowID(window)) {
        double amount=e.wheel.y;
        if(e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED)amount=-amount;
        if(!std::isfinite(amount))return;
        amount=std::clamp(amount,-32.0,32.0);
        if(keys[SDL_SCANCODE_LALT] || keys[SDL_SCANCODE_RALT]) {
            wheel_fraction=0;distance_total+=amount;
        } else {
            wheel_fraction+=amount;
            int steps=std::clamp(int(wheel_fraction),-32,32);wheel_fraction-=steps;
            for(int i=0;i<std::abs(steps);++i)command(steps>0?weapon_next:weapon_previous);
        }
    } else if (e.type == SDL_MOUSEMOTION && captured && e.motion.windowID == SDL_GetWindowID(window)) {
        // D23X developer trace (DNTTK_LAT_TRACE): a large motion's arrival.
        static const bool lat_trace=std::getenv("DNTTK_LAT_TRACE")!=nullptr;
        if(lat_trace && std::abs(e.motion.xrel)>=100)
            std::fprintf(stderr,"[lat] motion %.2f event %.2f xrel %d\n",input_clock_ms(),event_ms(e),(int)e.motion.xrel);
        dx = std::clamp(dx + (float)e.motion.xrel, -32768.f, 32768.f);
        look_cx+=e.motion.xrel; look_cy+=e.motion.yrel;
        look_ring[look_n++%512]={event_ms(e),look_cx,look_cy};
        dy = std::clamp(dy + (float)e.motion.yrel, -32768.f, 32768.f);
        device = Device::Mouse;
    }
}
uint64_t input_host_frame() { return sequence; }
static std::atomic<bool> test_no_water{false};
bool input_test_no_water() { return test_no_water.load(); }
static std::atomic<bool> interaction_request{false};
void input_request_interaction() {interaction_request.store(true);}
static std::atomic<int> open_presses{0};
int input_take_open_presses() {return open_presses.exchange(0);}
// D34B diagnostic only: exercise real SDL routing/hotplug with two independent
// virtual pads. The file contains two decimal SDL button masks. Never enabled
// by player profiles; no guest RAM injection or player-save access.
static void test_controllers() {
#if defined(PSX_SDL3)
    static const char* path=std::getenv("DNTTK_TEST_CONTROLLERS");
    static SDL_Joystick* pads[2]={};
    if(!path || !*path || !SDL_WasInit(SDL_INIT_GAMEPAD)) return;
    unsigned masks[2]={};int axes[12]={0,0,0,0,-32768,-32768,0,0,0,0,-32768,-32768};
    if(FILE* f=std::fopen(path,"r")) {if(std::fscanf(f,"%u %u",&masks[0],&masks[1])!=2)masks[0]=masks[1]=0;
        for(int& axis:axes) {int value;if(std::fscanf(f,"%d",&value)==1)axis=value;}std::fclose(f);}
    // UINT32_MAX means unplug this diagnostic device, including while held.
    for(int i=0;i<2;++i) {
        if(masks[i]==UINT32_MAX) {
            if(pads[i]) {const auto id=SDL_GetJoystickID(pads[i]);SDL_CloseJoystick(pads[i]);pads[i]=nullptr;SDL_DetachVirtualJoystick(id);}
        } else if(!pads[i]) {
            SDL_VirtualJoystickDesc d{};SDL_INIT_INTERFACE(&d);
            d.type=SDL_JOYSTICK_TYPE_GAMEPAD;d.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
            d.naxes=6;d.axis_mask=63;d.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1u;
            d.name=i ? "TTK diagnostic pad 2" : "TTK diagnostic pad 1";
            pads[i]=SDL_OpenJoystick(SDL_AttachVirtualJoystick(&d));
        }
    }
    for(int i=0;i<2;++i) if(pads[i]) for(int b=0;b<SDL_GAMEPAD_BUTTON_COUNT;++b)
        SDL_SetJoystickVirtualButton(pads[i],b,(masks[i]&(1u<<b))!=0);
    // D09F: PATH.flick holds a serial number and lines of `ms x y` (axis
    // values): each new serial plays once on pad 1's left stick at the recorded
    // times, so a real flick can be replayed. Steps that fell between two input
    // frames are all delivered in order, as a real pad's queue does.
    {
        struct Point {double ms;int x,y;};
        static std::vector<Point> flick;static long played=0;static double from=0;static size_t next=0;
        if(FILE* f=std::fopen((std::string(path)+".flick").c_str(),"r")) {
            long serial=0;
            if(std::fscanf(f,"%ld",&serial)==1 && serial!=played) {
                played=serial;from=input_clock_ms();flick.clear();next=0;
                Point p{};while(std::fscanf(f,"%lf %d %d",&p.ms,&p.x,&p.y)==3)flick.push_back(p);
            }
            std::fclose(f);
        }
        const double t=input_clock_ms()-from;
        if(next<flick.size() && pads[0]) {
            for(;next<flick.size() && flick[next].ms<=t;++next) {
                SDL_SetJoystickVirtualAxis(pads[0],0,(Sint16)std::clamp(flick[next].x,-32768,32767));
                SDL_SetJoystickVirtualAxis(pads[0],1,(Sint16)std::clamp(flick[next].y,-32768,32767));
                SDL_UpdateJoysticks();
            }
            if(next) {axes[0]=flick[next-1].x;axes[1]=flick[next-1].y;}
        }
    }
    for(int i=0;i<2;++i) if(pads[i]) for(int a=0;a<6;++a)
        SDL_SetJoystickVirtualAxis(pads[i],a,(Sint16)std::clamp(axes[i*6+a],-32768,32767));
#endif
}
// D09: native stick/action input, independent of keyboard bindings.
unsigned input_controller_connections() {return controller_connections.load();}
// D09F: every report of the gameplay pad's left stick, at its own time, so a
// flick shorter than an input frame still explains the rebound that follows.
struct StickReport {double ms;int16_t x,y;};
static std::mutex stick_reports_lock;
static std::vector<StickReport> stick_reports;
// D19AO: the same reports for the menus, of each seat's pad (the gameplay pad's first).
struct MenuPad {
    std::atomic<SDL_JoystickID> pad{0};
    std::vector<StickReport> reports;
    MenuStick stick;
    MenuStickUse use=MenuStickUse::Closed;
    uint64_t open_field=0;   // the last field a menu read it
};
static MenuPad menu_pads[2];
static double stick_deadzone();
static StickSpring stick_spring;
#if defined(PSX_SDL3)
static bool SDLCALL stick_report(void*,SDL_Event* e) {
    if(e->type!=SDL_EVENT_GAMEPAD_AXIS_MOTION || e->gaxis.axis>SDL_GAMEPAD_AXIS_LEFTY) return true;
    const double ms=event_ms(*e);
    std::lock_guard<std::mutex> l(stick_reports_lock);
    // One report moves both axes in two events with one time.
    struct Seen {int16_t x=0,y=0;Uint64 last=0;SDL_JoystickID which=0;};
    static Seen seen[2];
    for(int i=0;i<2;++i) {
        if(menu_pads[i].pad.load()!=e->gaxis.which) continue;
        Seen& s=seen[i];
        if(s.which!=e->gaxis.which) {s={};s.which=e->gaxis.which;}
        (e->gaxis.axis==SDL_GAMEPAD_AXIS_LEFTX ? s.x : s.y)=e->gaxis.value;
        auto note=[&](std::vector<StickReport>& to) {
            if(e->gaxis.timestamp==s.last && !to.empty()) to.back()={to.back().ms,s.x,s.y};
            else if(to.size()<512) to.push_back({ms,s.x,s.y});
        };
        if(i==0) note(stick_reports);
        note(menu_pads[i].reports);
        s.last=e->gaxis.timestamp;
    }
    return true;
}
#endif
// The left stick without its rebound, for this input frame.
static void stick_take(double now,double& x,double& y) {
    static std::vector<StickReport> taken;
    {std::lock_guard<std::mutex> l(stick_reports_lock);taken.swap(stick_reports);stick_reports.clear();}
    const double dz=stick_deadzone();
    for(const auto& r:taken) stick_spring.feed(std::min(r.ms,now),r.x/32768.0,r.y/32768.0,dz);
    // The sample repeats the last report, or is older than it; it only counts
    // by itself (no reports: a pad just connected, or SDL2). Fed at `now` it
    // also says that a stick held still was held until now.
    static StickReport last{};
    if(!taken.empty()) last=taken.back();
    else last={now,controller_axes[0],controller_axes[1]};
    stick_spring.feed(now,last.x/32768.0,last.y/32768.0,dz);
    stick_spring.read(now,x,y);
}
int input_menu_stick(SDL_GameController* pad,MenuStickUse use) {
    if(use==MenuStickUse::SavestatePanel) test_controllers();   // its loop runs no input frames
    const SDL_JoystickID id=pad ? SDL_GetJoystickID(SDL_GameControllerGetJoystick(pad)) : 0;
    MenuPad* m=nullptr;
    for(auto& p:menu_pads) if(id && p.pad.load()==id) m=&p;
    if(!m) return 0;
    static std::vector<StickReport> taken;
    {std::lock_guard<std::mutex> l(stick_reports_lock);taken.swap(m->reports);m->reports.clear();}
    const double now=input_clock_ms();
    for(const auto& r:taken) m->stick.feed(std::min(r.ms,now),r.x/32768.0,r.y/32768.0);
    // The title gives its page up for a few fields between two scenes (title_gap,
    // game_menu.cpp); a held stick goes on after it, as the d-pad does.
    if(use!=MenuStickUse::Closed) m->open_field=s_frame_count;
    else if(m->use==MenuStickUse::Menu && s_frame_count-m->open_field<=12) use=m->use;
    if(use!=m->use || use==MenuStickUse::Closed || use==MenuStickUse::Capture) m->stick.wait_for_rest();
    m->use=use;
    // A stick held still reports nothing: where it is now, which also ends the wait.
    m->stick.feed(now,SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTX)/32768.0,SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTY)/32768.0);
    return use==MenuStickUse::Closed || use==MenuStickUse::Capture ? 0 : m->stick.take();
}
static ControllerSample controller_samples[2];
static uint64_t controller_samples_generation0=~0ull;
static SDL_JoystickID controller_ids[2]{};
const ControllerSample& input_controller_sample_at(unsigned host) {
    static const ControllerSample neutral{};
    return host<2 ? controller_samples[host] : neutral;
}
void input_controller_sample(SDL_GameController* pad, SDL_GameController* second) {
    SDL_GameController* handles[]={pad,second};
    unsigned connections=0;
    for(unsigned seat=0;seat<2;++seat) {
        auto& sample=controller_samples[seat];
        auto* handle=handles[seat];
        const bool attached=handle && SDL_GameControllerGetAttached(handle);
        const auto id=attached ? SDL_GetJoystickID(SDL_GameControllerGetJoystick(handle)) : 0;
        const uint64_t generation=sample.generation+(sample.connected!=attached || id!=controller_ids[seat]);
        controller_ids[seat]=id;
        sample={};sample.connected=attached;sample.generation=generation;
        if(!attached)continue;
        connections|=1u<<seat;
        for(int b=0;b<SDL_CONTROLLER_BUTTON_MAX;++b)
            if(SDL_GameControllerGetButton(handle,(SDL_GameControllerButton)b))sample.buttons|=1u<<b;
        for(int a=0;a<6;++a)sample.axes[a]=SDL_GameControllerGetAxis(handle,(SDL_GameControllerAxis)a);
        // D19AG: a pad plugged in names the gamepad's icon and glyphs at once.
        if(seat==0 && generation!=controller_samples_generation0) pad_type.store((int)pad_kind(handle),std::memory_order_relaxed);
        prompt_pad_sample(seat,handle,sample.buttons,sample.axes); // D19F1
    }
    controller_samples_generation0=controller_samples[0].generation;
    const auto& sample=controller_samples[0];
    {   // D19AG: KEY BINDINGS waits for a button: the first new press of the
        // gameplay pad (a trigger past half travel counts), never one already
        // held when the wait began (the CONFIRM that started it).
        static bool was=false;static uint32_t blocked=0;
        const bool on=pad_capture.load();
        uint32_t now=sample.connected ? sample.buttons&0x7fffu : 0;
        if(sample.connected && sample.axes[4]>16384) now|=1u<<20;
        if(sample.connected && sample.axes[5]>16384) now|=1u<<21;
        if(on && !was) blocked=now;
        was=on;
        if(on) {
            blocked&=now;
            const uint32_t fresh=now&~blocked;
            for(int b=0;b<22 && fresh;++b) if(fresh&(1u<<b)) {
                const int code=b<15 ? b+1 : b==20 ? pad_code_lt : b==21 ? pad_code_rt : 0;
                if(code==pad_code_start || input_pad_code_bindable(code)) {captured_pad.store(code);break;}
            }
            blocked|=fresh;
        }
    }
    controller_connections.store(connections);
    if(controller_connected && !sample.connected && device==Device::Controller) {
        input_release();input_state_loaded();initial_capture=true;
    }
    for(int i=0;i<2;++i) if(menu_pads[i].pad.exchange(controller_ids[i])!=controller_ids[i]) {
        std::lock_guard<std::mutex> l(stick_reports_lock);menu_pads[i].reports.clear();menu_pads[i].stick=MenuStick{};
        if(i==0) {stick_reports.clear();stick_spring.reset();}
    }
#if defined(PSX_SDL3)
    static const bool watched=SDL_AddEventWatch(stick_report,nullptr);(void)watched;
#endif
    controller_connected=sample.connected;controller_buttons=sample.buttons;
    std::copy(sample.axes,sample.axes+6,controller_axes);
    if(!sample.connected)controller_previous=0;
}

bool input_split_keyboard() {
    const char* choice=ttk_live_env("DNTTK_SPLIT_DEVICES");
    return modern && choice && !std::strcmp(choice,"keyboard-pad") &&
        (psx_mod_read_half(0x800bcbb0)==0 ? psx_mod_read_half(0x800bdea4)==2 : psx_mod_read_word(0x800c27bc)==2);
}
bool input_controller_owns_gameplay() {
    return input_modern_controls() && psx_mod_read_half(0x800bcbb0)==1 &&
        psx_mod_read_word(0x800c27bc)!=2 && !psx_mod_read_half(0x800be568) &&
        !psx_mod_read_half(0x800d2540);
}
static double controller_setting(const char* key,double fallback,double lo,double hi) {
    const char* s=ttk_live_env(key);char* end=nullptr;
    const double v=s?std::strtod(s,&end):fallback;
    return !std::isfinite(v) || v<lo || v>hi || (s && (end==s || *end)) ? fallback : v;
}
static double stick_deadzone() {return controller_setting("DNTTK_CONTROLLER_DEADZONE",15,5,50)/100;}
static void controller_stick(double nx,double ny,float& ox,float& oy,double deadzone) {
    const double length=std::hypot(nx,ny);
    const double scale=length>deadzone ? std::min(1.0,(length-deadzone)/(1-deadzone))/length : 0;
    ox=float(nx*scale);oy=float(ny*scale);
}
static bool controller_lt_down,controller_rt_down,controller_jump_down,controller_crouch_down; // D19AG: press edges
static void controller_run_step(double push,double dz,bool pressed,double now) {
    const PadRun mode=pad_run_mode();
    const bool moving=push>dz;
    if(mode!=PadRun::Always) pad_walk_on=false;
    if(mode!=PadRun::Toggle) pad_run_latch=false;
    if(mode==PadRun::Always) {
        if(pressed) {pad_walk_on=!pad_walk_on;input_notice(pad_walk_on ? "WALK ON" : "WALK OFF");}
        // Two thresholds, so a thumb resting on the line does not flicker; both
        // stay above a large dead zone. The run outlasts the stick's spring
        // back to rest, or every stop would end in a step of walking.
        const double run_at=std::max(0.55,dz+0.10),run_off=std::max(0.45,dz+0.03);
        static bool going=false;   // apart from pad_running, which is on at rest: a gentle push starts as a walk
        if(!moving) going=false;
        else if(push>(going ? run_off : run_at)) {going=true;pad_run_ms=now;}
        else if(now-pad_run_ms>=80) going=false;
        pad_running=!pad_walk_on && (going || !moving);
    } else if(mode==PadRun::Toggle) {
        if(pressed && moving) pad_run_latch=!pad_run_latch;
        // A change of direction crosses the center: only a rest ends the run.
        if(moving) pad_run_ms=now;
        else if(now-pad_run_ms>150) pad_run_latch=false;
        pad_running=pad_run_latch;
    } else pad_running=false;
}
// D09D: TURN FEEL (DNTTK_CONTROLLER_FEEL): the right stick's curve, its share
// of STICK LOOK, the extra turn at the rim and the vertical share. STICK LOOK
// scales all of it; the extra rates are for its default, 200 degrees a second.
struct PadFeel {const char* name;double share,power,boost,pitch;};
static const PadFeel& pad_feel() {
    static const PadFeel feels[]={{"balanced",1.0,1.8,120,0.6},{"steady",0.9,2.0,0,0.6},{"quick",1.2,1.6,200,0.65},{"linear",0.9,1.0,0,1.0}};
    const char* s=ttk_live_env("DNTTK_CONTROLLER_FEEL");
    if(s) for(const auto& f:feels) if(!std::strcmp(s,f.name)) return f;
    return feels[0];
}
// Degrees per second for the right stick, x right and y down.
static void controller_turn(double dz,double speed,double dt,double& x,double& y) {
    static double boost=0;   // 0..1, ramps in at the rim and drops at once
    const PadFeel& f=pad_feel();
    const double nx=controller_axes[2]/32768.0,ny=controller_axes[3]/32768.0,length=std::hypot(nx,ny);
    x=y=0;
    if(length<=dz) {boost=0;return;}
    const double travel=std::min(1.0,(length-dz)/(1-dz-0.03)),out=std::pow(travel,f.power)/length;
    const bool rim=f.boost>0 && travel>=0.97 && std::abs(nx*out)>0.7;
    boost=rim ? std::min(1.0,boost+dt/0.25) : 0;
    x=nx*out*speed*f.share+std::copysign(boost*f.boost*speed/200,nx);
    y=ny*out*speed*f.share*f.pitch;
}
static void controller_frame() {
    const bool jump_seen=pad_jump_seen;pad_jump_seen=false;   // D08AK3
    const double now=input_clock_ms();
    static double last_ms=0;
    const double dt=last_ms ? std::clamp((now-last_ms)/1000,0.0,0.05) : 0;last_ms=now;
    double stick_x=0,stick_y=0;stick_take(now,stick_x,stick_y);   // D09F: read in every frame, so no old report waits
    // D09D: the turn since the last input frame, at the rate held through it.
    double turned_x=0,turned_y=0;pad_look_at(now,turned_x,turned_y);
    const PadLook before=pad_look_n ? pad_look[(pad_look_n-1)%64] : PadLook{};
    if(before.rate_x || before.rate_y) pad_look[pad_look_n++%64]={now,turned_x,turned_y,0,0};
    if(focused && captured) {dx+=float(turned_x-before.x);dy+=float(turned_y-before.y);}   // drawn already, so counted even as a menu opens
    std::fill(controller_held,controller_held+action_count,false);controller_x=controller_y=controller_push=0;
    controller_blocked&=controller_buttons;
    controller_trigger_blocked&=(controller_axes[4]>8192?1u:0u)|(controller_axes[5]>8192?2u:0u);
    const uint32_t buttons=controller_buttons&~controller_blocked;
    const uint32_t pressed=buttons&~controller_previous;
    controller_previous=buttons;
    if(!controller_connected || !focused || !captured || console_hold || !input_controller_owns_gameplay())return;
    auto button=[&](int b){return (buttons&(1u<<b))!=0;};
    auto edge=[&](int b){return (pressed&(1u<<b))!=0;};
    const double dz=stick_deadzone();
    controller_stick(stick_x,stick_y,controller_x,controller_y,dz);
    controller_push=std::min(1.f,std::hypot(controller_x,controller_y));
    // D09D: STICK RUN picks the walk or the run, each at its full pace as on
    // the keyboard. HOLD keeps the pace that grows with the push.
    if(const float length=std::hypot(controller_x,controller_y);length>0 && pad_run_mode()!=PadRun::Hold) {controller_x/=length;controller_y/=length;}
    controller_y=-controller_y;
    // D09E: the held directions are the nearest of eight, with 5 degrees of
    // hold at each edge; controller_x/y keep the exact angle.
    static int lean_x=0,lean_y=0;
    const float lean_length=std::hypot(controller_x,controller_y);
    auto lean=[&](float v,int& held) {
        const float share=lean_length>0?v/lean_length:0;
        held=share>(held>0?.30f:.38f)?1:share<(held<0?-.30f:-.38f)?-1:0;
    };
    lean(controller_x,lean_x);lean(controller_y,lean_y);
    // D08AJ3: along a ledge the stick has four ways, so a thumb a little low
    // does not let go. It stays sideways until well past the diagonal.
    static bool along=false;
    if(shimmy_owns_sides() && lean_length>0) {
        along=std::abs(controller_x)>std::abs(controller_y)*(along?.7f:1.f);
        (along?lean_y:lean_x)=0;
        if(along && !lean_x)lean_x=controller_x>0?1:-1;
    } else along=false;
    controller_held[move_left]=lean_x<0;controller_held[move_right]=lean_x>0;
    controller_held[move_forward]=lean_y>0;controller_held[move_back]=lean_y<0;
    // D19AG: every bound pad button (pad_binds) holds its action as a key
    // does (action_down), and its press does what the key's press does. The
    // triggers count past a quarter of their travel.
    const bool lt=!(controller_trigger_blocked&1) && controller_axes[4]>8192;
    const bool rt=!(controller_trigger_blocked&2) && controller_axes[5]>8192;
    const bool lt_edge=lt && !controller_lt_down, rt_edge=rt && !controller_rt_down;
    controller_lt_down=lt;controller_rt_down=rt;
    auto pad_down=[&](int code) {return code==pad_code_lt ? lt : code==pad_code_rt ? rt : code>0 && code<=15 && button(code-1);};
    auto pad_edge=[&](int code) {return code==pad_code_lt ? lt_edge : code==pad_code_rt ? rt_edge : code>0 && code<=15 && edge(code-1);};
    auto pressed_now=[&](int a) {return pad_binds[a] && pad_edge(pad_binds[a]);};
    const bool jump_was=controller_jump_down, crouch_was=controller_crouch_down;
    for(int a=0;a<action_count;++a) if(pad_binds[a]) controller_held[a]=pad_down(pad_binds[a]);
    controller_jump_down=controller_held[jump];controller_crouch_down=controller_held[crouch];
    if(pad_run_mode()!=PadRun::Hold) controller_held[walk]=false;
    controller_run_step(std::hypot(stick_x,stick_y),dz,pressed_now(walk),now);
    if(pressed_now(jump)) {
        crouch_jump_press();
        if(!push_latched && !crouch_jump_consumed && !jump_seen){jump_deadline=sequence+jump_window();jump_pressed_at=sequence;}
    }
    if(jump_was && !controller_jump_down && !action_down(jump)) crouch_jump_consumed=false;
    if(pressed_now(crouch))momentary_crouch_press();
    if(crouch_was && !controller_crouch_down && !action_down(crouch)) crouch_cancel_held=false;
    if(pressed_now(crouch_alt))toggle_crouch();
    if(pressed_now(interact)) {
        if(push_latched || push_request)push_let_go();
        interaction_pending=true;interaction_deadline=sequence+120;interaction_pulse=0;interaction_started=false;holster_pulse=0;
        if(!push_latched && !push_request && !input_jump_pending() && wall_press_ready()) wall_press_request();   // D71
    }
    if(pressed_now(holster)) {cancel_restore();airborne_interact=false;interaction_pending=false;interaction_pulse=holster_pulse=swim_redraw=0;}
    if(pressed_now(inventory)) {
        ttk_aim_toggle_crosshair();
        input_notice(ttk_aim_crosshair_enabled()?"CROSSHAIR ON":"CROSSHAIR OFF");
    }
    if(pressed_now(hud_less)) hud_step(-1);
    if(pressed_now(hud_more)) hud_step(1);
    for(int i=weapon_previous;i<=mission_next;++i) if(pressed_now(i)) command(i);
    for(int i:{camera_recenter,camera_shoulder,camera_view}) if(pressed_now(i)) camera_action(i);
    if(pressed_now(quick_save)) input_quick(Quick::Save);
    else if(pressed_now(quick_load)) input_quick(Quick::Load);
    // Convert angular velocity into the common camera accumulator. Cancel the
    // mouse-specific scale/inversion so pad preferences remain independent.
    double lx=0,ly=0;controller_turn(dz,controller_setting("DNTTK_CONTROLLER_SPEED",200,30,360),dt,lx,ly);
    const double mouse_scale=controller_setting("DNTTK_MOUSE_SENSITIVITY",0.12,0.01,2);
    const bool mouse_inv=controller_setting("DNTTK_MOUSE_INVERT_Y",0,0,1)!=0;
    const bool pad_inv=controller_setting("DNTTK_CONTROLLER_INVERT_Y",0,0,1)!=0;
    const double rate=1/1000.0/mouse_scale;
    if(lx || ly) {
        // Replaces the stop written above at the same time.
        if(!(before.rate_x || before.rate_y)) ++pad_look_n;
        pad_look[(pad_look_n-1)%64]={now,turned_x,turned_y,lx*rate,ly*rate*(mouse_inv!=pad_inv?-1:1)};
    }
    if(controller_x || controller_y || lx || ly || pressed || controller_axes[4]>8192 || controller_axes[5]>8192)device=Device::Controller;
}
static double sampled_ms;
double input_sample_age_ms() {return input_clock_ms()-sampled_ms;}   // since the last pump (diagnostics)
void input_frame() {
    sampled_ms=input_clock_ms();
    key_run_follow();
    test_controllers();driver_notice_frame(); // D24L
    if(!modern || !focused) cursor_menu=false;
    cursor_sync(); // D19Z3: capture, focus and console changes
    {   // D20L: a level that starts playing (phase 0x800ce1b0 becomes 2) starts
        // with no mouse button down: a press carried over from the screens
        // before it never fires there (a fresh press does).
        static uint16_t last_phase=0;
        const uint16_t phase=psx_mod_read_half(0x800ce1b0);
        if(phase==2 && last_phase!=2) std::memset(mouse,0,sizeof mouse);
        last_phase=phase;
    }
    // D20L: a capture never outlives gameplay (game mode 1): the frontend, the
    // ending movies and the statistics take the pointer and menu keys. A capture
    // made in the hand-off to MOLOCH's ending stayed through the movies, and
    // PRESS START answered neither Enter nor the mouse until Escape.
    if(modern && captured && psx_mod_read_half(0x800bcbb0)!=1) {input_release_for_menu();std::fprintf(stderr,"[TTK input] Mouse released (left gameplay)\n");}
    if(modern && psx_mod_read_word(0x800c27bc)==2 && psx_mod_read_half(0x800bcbb0)!=0) {
        if(captured) input_release_for_menu();
        capture_offer=false;
    }
    // Keep an intentional toggle across pause/focus changes, but never carry it
    // into death, a different actor/control scheme, swimming, flight or climbing.
    if(crouch_latched && !crouch_toggle_context()) crouch_latched=false;
    // D08A18: Enter on a mission item at its lock: the same pending interaction an E press starts.
    if(interaction_request.exchange(false) && modern && focused && captured && !push_latched && !push_request) {
        interaction_pending=true;interaction_deadline=sequence+120;interaction_pulse=0;interaction_started=false;holster_pulse=0;
    }
    if(sequence>cheat_typing.deadline)cheat_typing.reset();
    if(sequence>cheat_deadline)cheat_pending=Cheat::None;
    // Offers repeat every player update while gameplay runs; one that stopped
    // arriving (original pause menu opened right after Escape released the
    // mouse) must not capture inside that menu, where Enter/X would be eaten.
    // Host overlays (F7) do not advance sequence, so their offer stays fresh.
    // Escape's hold ends once offers stop (pause menu open); resume recaptures.
    // No offers arrive while captured, so the gap counts from the Escape press.
    // A load may consume/replace Start, or two fast Escape presses may merge
    // into one pulse. Fresh authenticated gameplay AFTER that pulse is also
    // acknowledgment: never wait forever for a pause which did not happen.
    if(escape_hold && (!allow_capture ||
       sequence-std::max<uint64_t>(capture_offer_at.load(),escape_at)>capture_offer_window ||
       (sequence>escape_start_deadline+capture_offer_window &&
        capture_offer_at.load()>escape_start_deadline)))escape_hold=false;
    if (initial_capture && !escape_hold && !console_open && sequence>=capture_after && modern && focused && allow_capture && !captured
        && capture_offer.load() && sequence-capture_offer_at.load()<=capture_offer_window) {
        capture_offer.store(false);
        if(capture_now()) {std::fprintf(stderr,"[TTK input] Gameplay captured automatically\n");}
    }
    controller_frame();
    if(!(modern && focused && captured)) {push_reset();push_released=push_letting_go=false;}
    else {
        const bool grabbed=push_grab_ready();
        const bool want=grab_down();
        if(push_latched) {
            // Releasing Grab lets go. Hit reactions or the original letting go
            // end it too; a short gap covers the grab/push/pull transitions.
            if(!want)push_let_go();
            else if(grabbed)push_lost=0;
            else if(++push_lost>12)push_give_up();
        }
        if(push_request && !want)push_let_go();
        if(push_request && grabbed) {
            push_latched=true;push_request=false;push_lost=0;push_spot_clear();
            if(hint_due(push_notice_at)) {
                char text[64];
                std::snprintf(text,sizeof text,"%s PUSH/PULL - RELEASE %s TO LET GO",hint_pad() ? "STICK" : "W/S",grab_label());
                host_osd_push_centered(text,2500);
                std::fprintf(stderr,"[TTK input] Hint: %s\n",text);
            }
            std::fprintf(stderr,"[TTK input] Pushable object grabbed\n");
        }
        if(push_request) {
            // A shot, reload or switch under way ends first; the stow is asked
            // for until it has begun, however the press fell (D08T14).
            if(weapon_drawn() && sequence<push_request_at+240)push_deadline=sequence+90;
            if(interaction_holster_ready() && sequence>push_holster_pulse+6) {
                push_holster_pulse=sequence+4;restore_owned=true;restore_pulse=restore_settle=0;
            }
            push_idle_fields=push_idle_ready()?push_idle_fields+1:0;
            push_air_fields=push_wait_grounded()?0:push_air_fields+1;
            if(push_idle_fields>24 || push_air_fields>6 || sequence>push_deadline)push_give_up();
        }
        if(push_refused && push_spot_left())push_refused=false;
        const bool touching=push_contact_ready();
        if(!push_released && !push_refused && !push_latched && !push_request && want && touching) {
            push_request=true;push_request_at=sequence;push_deadline=sequence+90;push_holster_pulse=0;push_idle_fields=push_air_fields=0;
            restore_pulse=restore_settle=0;
            if(interaction_holster_ready()) {
                // Only a stowed Duke can grab; redraw after, as for E interactions.
                push_holster_pulse=sequence+4;restore_owned=true;
            }
        }
        // Discoverability: a fresh touch names the grab input.
        if(touching && !push_touching && !want && !push_latched && hint_due(push_hint_at)) {
            char text[48];
            std::snprintf(text,sizeof text,"HOLD %s TO GRAB",grab_label());
            host_osd_push_centered(text,2000);
            std::fprintf(stderr,"[TTK input] Hint: %s\n",text);
        }
        push_touching=touching;
        if(!want) {push_released=push_refused=false;push_spot_clear();}
        if(!grabbed)push_letting_go=false;
        // D08U discoverability: a ladder top names E (D08T2 cooldown).
        const bool ladder_top=ladder_top_available();
        if(ladder_top && !ladder_top_seen && hint_due(ladder_hint_at)) {
            char text[48];
            const char* pad=hint_pad_label(pad_binds[interact]);
            std::snprintf(text,sizeof text,"%s TO CLIMB DOWN",pad ? pad : input_binding_name(interact));
            host_osd_push_centered(text,2000);
            std::fprintf(stderr,"[TTK input] Hint: %s\n",text);
        }
        ladder_top_seen=ladder_top;
    }
    // D08Z8 revision 2: a new E with the sidearm out asks whether the original
    // mantles here (sidearm_mantle.inc); the stow waits for the answer.
    if(interaction_pending && !interaction_pending_seen && sidearm_mantle_ready()) sidearm_mantle_ask();
    const int sidearm_now=sidearm_mantle_state();
    if(sidearm_now==2) {interaction_pending=false;interaction_over_fire=false;sidearm_mantle_end();}
    else if(sidearm_now==3) sidearm_mantle_end();
    // D08Z8: a new pending E with fire already down (held before this frame).
    // Ground movement only: in a hang or on a climb E is no stow (D08J8 pull-ups).
    if(input_modern_controls() && interaction_pending && !interaction_pending_seen && fire_down_seen && action_down(fire) && weapon_drawn() &&
       (movement_ready() || locomotion_input_ready()) && !traversal_input_ready() && !interaction_climb_started()) {
        interaction_over_fire=true;++interaction_over_fire_count;
        std::fprintf(stderr,"[TTK input] E over held fire (%u): fire waits for the stow and climb\n",interaction_over_fire_count);
    }
    // It lasts through E's Cross pulse after the stow (interaction_pulse), or
    // held fire's own draw (fire_draw_ready) would take the weapon back out.
    const bool e_live=interaction_pending || (interaction_pulse && sequence<=interaction_pulse);
    if(interaction_over_fire && (!action_down(fire) || !e_live || interaction_climb_started()))
        interaction_over_fire=false;
    if(interaction_pending && (sequence>interaction_deadline || (action_down(fire) && !interaction_over_fire))) {
        interaction_pending=false;interaction_over_fire=false;
    }
    if(!interaction_pending && sidearm_mantle_state()==1) sidearm_mantle_cancel();   // fire, holster or a door took E
    // A jump with the sidearm out during this E: fire stays on for the rest of it.
    if(!interaction_over_fire)sidearm_flight_seen=false;
    else if(sidearm_in_flight())sidearm_flight_seen=true;
    interaction_pending_seen=interaction_pending;fire_down_seen=action_down(fire);
    // D08J9: the stow waits for the door answer; a door use consumes E.
    const int door_now=door_use_state();
    if(door_now==2 && interaction_pending && !interaction_started) interaction_pending=false;
    if(door_now==2 || door_now==3) door_use_end();
    // D71: plain wall or open floor in front, weapon out: no stow, no Cross,
    // no sidearm question; Duke keeps going (the grunt plays in the update).
    const int wall_now=wall_press_state();
    static bool wall_quiet;   // E held after a plain/open answer: keep looking
    if((wall_now==2 || wall_now==4) && interaction_pending && !interaction_started && door_now!=2 &&
       !input_jump_pending() && weapon_drawn()) {
        interaction_pending=false;interaction_over_fire=false;wall_quiet=true;
        if(sidearm_mantle_state()==1)sidearm_mantle_cancel();
    }
    if(!action_down(interact) || !captured || !focused || interaction_pending || !weapon_drawn())wall_quiet=false;
    // D08AH12: a jump with E still held after that answer is a jump at something: the
    // weapon goes away for the grab, whatever pressed the jump.
    // D08AH13: the standing and walking jump as well. The answer to an E pressed just before
    // one came before or after the takeoff by chance, and after it the E was lost: the
    // weapon stayed out and the same jump sometimes did not catch.
    if(wall_quiet && (input_jump_pending() || airborne_input_ready() || air_grab_flying()) && !action_down(fire)) {
        wall_quiet=false;
        interaction_pending=true;interaction_deadline=sequence+120;interaction_pulse=0;interaction_started=false;holster_pulse=0;
    }
    if(wall_quiet && wall_now==3) {
        // Something came into reach with E still held: E starts over.
        wall_quiet=false;
        interaction_pending=true;interaction_deadline=sequence+120;interaction_pulse=0;interaction_started=false;holster_pulse=0;
        if(!push_latched && !push_request && door_use_ready()) door_use_request();
    } else if(wall_quiet && wall_now==0 && sequence%3==0 && !input_jump_pending() && wall_press_ready()) wall_press_request(false);
    if(wall_now>=1 && std::getenv("DNTTK_WALL_PRESS_TRACE"))
        std::fprintf(stderr,"[TTK wall] seq=%u wall=%d door=%d side=%d pending=%d started=%d jump=%d drawn=%d\n",sequence,wall_now,door_now,sidearm_mantle_state(),
            interaction_pending,interaction_started,input_jump_pending(),weapon_drawn());
    if(wall_now>=2) wall_press_end();
    // D08AH10: a direction held at a ladder or ledge in the air puts a drawn
    // weapon away as E does, for that catch only: no Cross follows the stow,
    // so nothing on the ground is ever used by it. D24W5: so does one held into
    // a crate or ledge on the ground with AUTO CLIMB, for that climb only.
    const bool grab_asks=air_grab_wanted() || auto_climb_wanted();
    if(captured && focused && grab_asks && !interaction_pending && weapon_drawn() && !action_down(fire)) {
        interaction_pending=true;interaction_deadline=sequence+45;interaction_pulse=0;interaction_started=false;holster_pulse=0;grab_stow=true;
    }
    if(grab_stow && (!interaction_pending || action_down(interact)))grab_stow=false;
    if(grab_stow && (!weapon_drawn() || !grab_asks)) {interaction_pending=false;grab_stow=false;}
    if(interaction_pending && !interaction_started && door_now!=1 && wall_now!=1 && sidearm_mantle_state()!=1 && interaction_holster_ready()) {
        // Shorter Circle pulse once jumping/airborne so stow begins inside the
        // ladder contact window; grounded approach keeps a slightly longer tap.
        const bool urgent=airborne_input_ready() || (jump_deadline && sequence<=jump_deadline);
        holster_pulse=sequence+(urgent?2:4);interaction_started=true;restore_owned=true;restore_pulse=restore_settle=0;
        if(std::getenv("DNTTK_WALL_PRESS_TRACE"))std::fprintf(stderr,"[TTK stow] seq=%u asked urgent=%d until=%u\n",(unsigned)sequence,urgent,(unsigned)holster_pulse);
    }
    // D08J1: E held (or just pressed) heading at a ladder that hangs out of
    // reach: press the original jump once, as Space would; the E reach catches.
    if(!action_down(interact) && !interaction_pending)ladder_leap_used=false;
    else if(captured && focused && !ladder_leap_used && !push_latched && !push_request &&
            !input_jump_pending() && ladder_leap_ready()) {
        ladder_leap_used=true;ladder_leap_note();
        jump_deadline=sequence+jump_window();jump_pressed_at=sequence;
        interaction_pending=true;interaction_deadline=sequence+120;
    }
    if(airborne_interact && (!airborne_input_ready() || action_down(fire)))airborne_interact=false;
    if(airborne_input_ready() && interaction_ready() &&
       (action_down(interact) || (interaction_pulse && sequence<=interaction_pulse)))airborne_interact=true;
    // D08U: E at the top of a ladder climbs down onto it (after any E stow).
    if(interaction_pending && interaction_ready() && ladder_top_available()) {
        ladder_top_request();interaction_pending=false;interaction_pulse=0;airborne_interact=false;
    }
    if(interaction_pending && interaction_ready()) {
        airborne_interact=airborne_input_ready();
        interaction_pulse=sequence+8;interaction_pending=false;
    }
    if(std::getenv("DNTTK_WALL_PRESS_TRACE")) {
        static int last=-1;
        const int now=interaction_pending|interaction_started<<1|wall_quiet<<2|airborne_input_ready()<<3|interaction_holster_ready()<<4|weapon_drawn()<<5;
        if(now!=last)std::fprintf(stderr,"[TTK stow] seq=%u pending=%d started=%d quiet=%d air=%d ready=%d drawn=%d side=%d\n",(unsigned)sequence,now&1,now>>1&1,now>>2&1,now>>3&1,now>>4&1,now>>5&1,sidearm_mantle_state());
        last=now;
    }
    if(restore_owned && !interaction_alive())cancel_restore();
    if(restore_owned && captured && focused) {
        if(restore_pulse) {
            // One short original draw request, never a held/repeated toggle.
            if(sequence>restore_pulse)cancel_restore();
        } else if(!interaction_pending && !push_request && !push_latched && sequence>interaction_pulse &&
                  !action_down(interact) && !auto_climb_wanted() && (interaction_restore_ready() || interaction_swim_restore_ready())) {
            if(!restore_settle)restore_settle=sequence;
            // D08O3: in water the draw is the original weapon request instead.
            if(sequence-restore_settle>=6 && interaction_swim_restore_ready()) {swim_redraw=sequence+30;cancel_restore();}
            else if(sequence-restore_settle>=6)restore_pulse=sequence+6;
        } else restore_settle=0;
    }
    if(command_count && sequence>command_deadline)command_count=0;
    // Performance diagnostics only (DNTTK_TEST_DRIVE=<mouse counts per frame>):
    // act focused and captured without a window (SDL offscreen on the real
    // GPU) and run on W with a constant mouse turn, so a captured
    // Modernized route can be timed reproducibly. Never set by run.py.
    static const char* test_drive=std::getenv("DNTTK_TEST_DRIVE");
    if(test_drive && modern) {
        focused=captured=true;keys[SDL_SCANCODE_W]=true;keys[SDL_SCANCODE_LSHIFT]=!key_run;
        dx+=std::atof(test_drive);
        // DNTTK_TEST_KICK=<frames>: also tap the quick kick that often.
        static const long test_kick=[]{const char* t=std::getenv("DNTTK_TEST_KICK");return t?std::atol(t):0L;}();
        if(test_kick>0 && sequence%(uint64_t)test_kick==0 && command_count<32){
            if(!command_count)command_deadline=sequence+8;
            commands[command_count++]=quick_kick;++command_serial;}
    }
    // Diagnostics only (DNTTK_TEST_INPUT=<file>): a script steers the
    // offscreen game. The file is re-read every input frame: held key names
    // (w a s d shift ctrl space e q up down enter left right x z c esc v p h backspace
    // pgup pgdn home end delete; D26J: grave opens/closes the console, 1;
    // D39E: 0, the Freezer's key; D10H1: 2-9, the other weapon keys; D09G: caps),
    // mouse1 (held left button, D08K6),
    // nowater (held: the camera update sees no water plane, D11E1),
    // cheat=<word>, act=<action> (D07E) and quick=<save/load/savemenu/loadmenu>
    // (D20; once per change of word) and
    // dx=<counts> dy=<counts>
    // per frame, and line=<id> t=<frame> (D08AK3): words at exact input frames.
    // Never set by run.py.
    static const char* test_input=std::getenv("DNTTK_TEST_INPUT");
    if(test_input && modern) {
        // DNTTK_TEST_UNCAPTURED: menus as a player sees them (X/Z/C are pad buttons).
        // D20: a file without a quick= word ends the last one (the same word again acts again).
        static char quick_last[16];bool quick_seen=false;
        static char section_last[8];bool section_seen=false;   // D19AI1
        static const bool uncaptured=std::getenv("DNTTK_TEST_UNCAPTURED")!=nullptr;
        // D26J: a console hold keeps its own focus/capture state (real defocus).
        if(!console_hold) {focused=true; captured=!uncaptured;}
        static const struct {const char* name;SDL_Scancode code;} named[]={{"w",SDL_SCANCODE_W},{"a",SDL_SCANCODE_A},
            {"s",SDL_SCANCODE_S},{"d",SDL_SCANCODE_D},{"shift",SDL_SCANCODE_LSHIFT},{"ctrl",SDL_SCANCODE_LCTRL},
            {"space",SDL_SCANCODE_SPACE},{"e",SDL_SCANCODE_E},{"q",SDL_SCANCODE_Q},
            {"up",SDL_SCANCODE_UP},{"down",SDL_SCANCODE_DOWN},{"enter",SDL_SCANCODE_RETURN},
            {"left",SDL_SCANCODE_LEFT},{"right",SDL_SCANCODE_RIGHT},{"x",SDL_SCANCODE_X},{"z",SDL_SCANCODE_Z},
            {"c",SDL_SCANCODE_C},{"esc",SDL_SCANCODE_ESCAPE},{"v",SDL_SCANCODE_V},{"p",SDL_SCANCODE_P},{"h",SDL_SCANCODE_H},{"backspace",SDL_SCANCODE_BACKSPACE},{"scroll",SDL_SCANCODE_SCROLLLOCK},
            {"pgup",SDL_SCANCODE_PAGEUP},{"pgdn",SDL_SCANCODE_PAGEDOWN},{"home",SDL_SCANCODE_HOME},{"end",SDL_SCANCODE_END},{"delete",SDL_SCANCODE_DELETE},
            {"grave",SDL_SCANCODE_GRAVE},{"1",SDL_SCANCODE_1},{"0",SDL_SCANCODE_0},
            {"2",SDL_SCANCODE_2},{"3",SDL_SCANCODE_3},{"4",SDL_SCANCODE_4},{"5",SDL_SCANCODE_5},{"6",SDL_SCANCODE_6},
            {"7",SDL_SCANCODE_7},{"8",SDL_SCANCODE_8},{"9",SDL_SCANCODE_9},{"comma",SDL_SCANCODE_COMMA},{"period",SDL_SCANCODE_PERIOD},
            {"tab",SDL_SCANCODE_TAB},{"r",SDL_SCANCODE_R},{"j",SDL_SCANCODE_J},{"minus",SDL_SCANCODE_MINUS},{"equals",SDL_SCANCODE_EQUALS},{"f",SDL_SCANCODE_F},{"caps",SDL_SCANCODE_CAPSLOCK}};
        bool was[sizeof named/sizeof named[0]];
        for(size_t i=0;i<sizeof named/sizeof named[0];++i){was[i]=keys[named[i].code];keys[named[i].code]=false;}
        mouse[1]=false;mouse[2]=false;mouse[3]=false;
        bool no_water=false;
        double mouse_rate=0,mouse_hz=1000;
        if(FILE* f=std::fopen(test_input,"r")) {
            char word[64];
            // D08AK3: t=N, a timeline in one file: the words after it hold from
            // N input frames after line=<id> last changed, until the next t=.
            static char line_last[24];static uint64_t line_start=0;
            bool timed_out=false;
            while(std::fscanf(f,"%63s",word)==1) {
                if(!std::strncmp(word,"line=",5)) {
                    if(std::strcmp(line_last,word+5)) {std::snprintf(line_last,sizeof line_last,"%s",word+5);line_start=sequence;}
                    continue;
                }
                if(!std::strncmp(word,"t=",2)) {
                    const uint64_t at=line_start+(uint64_t)std::max(0,std::atoi(word+2));
                    if(sequence>=at) {
                        timed_out=false;
                        for(const auto& n:named) keys[n.code]=false;   // the step replaces the one before
                        mouse[1]=mouse[2]=mouse[3]=false;mouse_rate=0;
                    } else timed_out=true;
                    continue;
                }
                if(timed_out) continue;
                if(!std::strncmp(word,"cheat=",6)) {
                    static char last[24];
                    if(std::strcmp(last,word+6)) {
                        std::snprintf(last,sizeof last,"%s",word+6);
                        for(auto code:cheat_codes) if(!std::strcmp(last,code.text)) {cheat_pending=code.action;cheat_deadline=sequence+120;}
                    }
                }
                else if(!std::strncmp(word,"act=",4)) {
                    static const char* const names[action_count]={
#define TTK_ACTION(name, token, code, pad) #name,
#include "input_bindings.def"
#undef TTK_ACTION
                    };
                    static char last[32];
                    if(std::strcmp(last,word+4)) {
                        std::snprintf(last,sizeof last,"%s",word+4);
                        for(int i=0;i<action_count;++i) if(!std::strcmp(last,names[i]))command(i);
                    }
                }
                // D39B: flash=I,r,g,b starts a palfrom flash, once per change of word.
                else if(!std::strncmp(word,"flash=",6)) {
                    static char last[32];
                    if(std::strcmp(last,word+6)) {
                        std::snprintf(last,sizeof last,"%s",word+6);
                        int v[5]={0,0,0,0,0};
                        if(std::sscanf(last,"%d,%d,%d,%d,%d",&v[0],&v[1],&v[2],&v[3],&v[4])>=1) screen_flash_request(v[0],v[1],v[2],v[3],v[4]!=0);
                    }
                }
                // D39E: hurt=type,amount sends one hit through Duke's own damage handler, once per change of word.
                else if(!std::strncmp(word,"hurt=",5)) {
                    static char last[32];
                    if(std::strcmp(last,word+5)) {
                        std::snprintf(last,sizeof last,"%s",word+5);
                        int type=0,amount=0;
                        if(std::sscanf(last,"%d,%d",&type,&amount)==2 && type>0) screen_flash_test_hurt(type,amount);
                    }
                }
                // D77: strike=type,amount,id sends one hit by Duke to the nearest actor of that type, once per change of word.
                else if(!std::strncmp(word,"strike=",7)) {
                    static char last[40];
                    if(std::strcmp(last,word+7)) {
                        std::snprintf(last,sizeof last,"%s",word+7);
                        int type=0,amount=0,id=0;
                        if(std::sscanf(last,"%d,%d,%d",&type,&amount,&id)==3 && type>0) freezer_test_strike(type,amount,id);
                    }
                }
                // D19AR: hostkey=N, once per change: a real key event of that scancode, for the window's own keys.
                else if(!std::strncmp(word,"hostkey=",8)) {
                    static int host_last=0;const int code=std::atoi(word+8);
#if defined(PSX_SDL3)
                    if(code>0 && code!=host_last && window) {
                        SDL_Event e{};e.type=SDL_KEYDOWN;e.key.windowID=SDL_GetWindowID(window);
                        e.key.scancode=(SDL_Scancode)code;e.key.key=SDL_GetKeyFromScancode((SDL_Scancode)code,SDL_KMOD_NONE,false);
                        SDL_PushEvent(&e);
                    }
#endif
                    host_last=code;
                }
                // D20: quick=save|load|savemenu|loadmenu, once per change (F6 / F9 / F2 / F3).
                else if(!std::strncmp(word,"quick=",6)) {
                    quick_seen=true;
                    if(std::strcmp(quick_last,word+6)) {
                        std::snprintf(quick_last,sizeof quick_last,"%s",word+6);
                        if(!std::strcmp(quick_last,"save")) input_quick(Quick::Save);
                        else if(!std::strcmp(quick_last,"load")) input_quick(Quick::Load);
                        else if(!std::strcmp(quick_last,"savemenu")) input_quick(Quick::SaveMenu);
                        else if(!std::strcmp(quick_last,"loadmenu")) input_quick(Quick::LoadMenu);
                    }
                }
                // D19AI1: section=next|prev, once per change: SOUND TEST's Tab /
                // Shift+Tab (the script's Tab is the map's, D70).
                else if(!std::strncmp(word,"section=",8)) {
                    section_seen=true;
                    if(std::strcmp(section_last,word+8)) {
                        std::snprintf(section_last,sizeof section_last,"%s",word+8);
                        const int k=!std::strcmp(section_last,"next") ? 14 : !std::strcmp(section_last,"prev") ? 15 : -1;
                        if(k>=0 && menu_downs[k].load()<6) ++menu_downs[k];
                    }
                }
                // D19G: "play" is captured gameplay for this frame (menus run uncaptured).
                else if(!std::strcmp(word,"play")) captured=captured || !console_hold;
                // D11E1: nowater, held (input_test_no_water).
                else if(!std::strcmp(word,"nowater")) no_water=true;
                else if(!std::strcmp(word,"mouse1")) mouse[1]=true;
                else if(!std::strcmp(word,"mouse3")) mouse[2]=true;
                // D66D: the right button (SDL 3, the default Grab "Mouse2").
                else if(!std::strcmp(word,"mouse2")) mouse[3]=true;
                else if(!std::strncmp(word,"dx=",3)) dx+=std::atof(word+3);
                else if(!std::strncmp(word,"dy=",3)) dy+=std::atof(word+3);
                // D70E: mousems=N, held: real motion events of N counts each
                // millisecond from a side thread, as a mouse delivers them
                // between the event pumps (the late-look paths see them).
                else if(!std::strncmp(word,"mousems=",8)) mouse_rate=std::atof(word+8);
                // D24W8: mousehz=N, the same movement in N reports a second (1000 if left out).
                else if(!std::strncmp(word,"mousehz=",8)) mouse_hz=std::clamp(std::atof(word+8),1.0,64000.0);
                else for(const auto& n:named) if(!std::strcmp(word,n.name)) keys[n.code]=true;
            }
            std::fclose(f);
            static std::atomic<double> test_mouse_rate{0},test_mouse_hz{1000};
            static std::atomic<uint32_t> test_mouse_window{0};
            test_mouse_hz.store(mouse_hz);test_mouse_rate.store(mouse_rate);
            if(window) test_mouse_window.store(SDL_GetWindowID(window));
            static bool test_mouse_thread=false;
            if(mouse_rate!=0 && !test_mouse_thread) {
                test_mouse_thread=true;
                std::thread([]{
                    double next=0;   // when the next report is due (ms); its time is that, however late this thread wakes
                    for(;;) {
                        std::this_thread::sleep_for(std::chrono::microseconds(200));
                        const double r=test_mouse_rate.load(),step=1000.0/test_mouse_hz.load(),now=input_clock_ms()-event_clock();
                        if(r==0 || now-next>200) next=now;
                        for(;r!=0 && next<=now;next+=step) {
                            SDL_Event e{};e.type=SDL_MOUSEMOTION;e.motion.windowID=test_mouse_window.load();
                            e.motion.xrel=float(r*step);
#if defined(PSX_SDL3)
                            e.motion.timestamp=(Uint64)(next*1e6);
#endif
                            SDL_PushEvent(&e);
                        }
                    }
                }).detach();
            }
            if(!quick_seen) quick_last[0]=0;
            if(!section_seen) section_last[0]=0;
        }
        test_no_water.store(no_water);
        // DNTTK_TEST_EDGES: keys change only when the file does, as a real
        // keyboard's do (a held key that the input layer clears stays clear).
        {
            static const bool edges=std::getenv("DNTTK_TEST_EDGES")!=nullptr;
            static bool wanted[sizeof named/sizeof named[0]];
            bool changed=false;
            for(size_t i=0;i<sizeof named/sizeof named[0];++i) if(wanted[i]!=keys[named[i].code]) {changed=true;wanted[i]=keys[named[i].code];}
            if(edges && !changed) for(size_t i=0;i<sizeof named/sizeof named[0];++i) keys[named[i].code]=was[i];
        }
        // D70: the map's keys from the script as the key handler takes them:
        // a Tab press cycles, an Escape press with a map up closes it (and is
        // kept from the pause while held), the HUD keys held zoom.
        {
            static bool tab_was=false,esc_was=false,esc_eaten=false,f_was=false;
            const bool tab=keys[SDL_SCANCODE_TAB],esc=keys[SDL_SCANCODE_ESCAPE],fk=keys[SDL_SCANCODE_F];
            if(tab && !tab_was && captured) automap_input_tab();
            if(fk && !f_was && captured) automap_input_follow();   // D70A
            f_was=fk;keys[SDL_SCANCODE_F]=false;
            if(esc && !esc_was && captured && automap_input_escape()) esc_eaten=true;
            if(!esc) esc_eaten=false;
            if(esc_eaten) keys[SDL_SCANCODE_ESCAPE]=false;
            tab_was=tab;esc_was=esc;
            keys[SDL_SCANCODE_TAB]=false;
            automap_zoom_keys();
        }
        // D19D: "wheelup" / "wheeldown" scroll one notch when they appear.
        {
            static bool wheel_was[2];bool wheel_now[2]{};
            if(FILE* f=std::fopen(test_input,"r")) {
                char word[64];
                while(std::fscanf(f,"%63s",word)==1) {
                    if(!std::strcmp(word,"wheelup"))wheel_now[0]=true;
                    if(!std::strcmp(word,"wheeldown"))wheel_now[1]=true;
                }
                std::fclose(f);
            }
            for(int i=0;i<2;++i) if(wheel_now[i] && !wheel_was[i] && window) {
                SDL_Event e{};e.type=SDL_MOUSEWHEEL;e.wheel.windowID=SDL_GetWindowID(window);e.wheel.y=i?-1:1;
                SDL_PushEvent(&e);
            }
            wheel_was[0]=wheel_now[0];wheel_was[1]=wheel_now[1];
        }
        // D19Z: "ptr=X,Y" (window fractions) moves the pointer when it
        // changes; "lmb" / "rmb" hold the left / right button. Real SDL events.
        {
            static float px=-1,py=-1;static bool button_was[2];
            float nx=px,ny=py;bool button_now[2]{};
            if(FILE* f=std::fopen(test_input,"r")) {
                char word[64];
                while(std::fscanf(f,"%63s",word)==1) {
                    float a,b;
                    if(std::sscanf(word,"ptr=%f,%f",&a,&b)==2) {nx=a;ny=b;}
                    if(!std::strcmp(word,"lmb"))button_now[0]=true;
                    if(!std::strcmp(word,"rmb"))button_now[1]=true;
                }
                std::fclose(f);
            }
            int w=0,h=0;
            if(window) SDL_GetWindowSize(window,&w,&h);
            if(window && w>0 && h>0 && nx>=0 && ny>=0 && (nx!=px || ny!=py)) {
                SDL_Event e{};e.type=SDL_MOUSEMOTION;e.motion.windowID=SDL_GetWindowID(window);
                e.motion.x=nx*w;e.motion.y=ny*h;
                e.motion.xrel=px<0?0:(nx-px)*w;e.motion.yrel=py<0?0:(ny-py)*h;
                if(px<0) e.motion.xrel=16; // the first sample counts as travel
                SDL_PushEvent(&e);px=nx;py=ny;test_pointer_x=nx;test_pointer_y=ny;
            }
            for(int i=0;i<2;++i) if(window && button_now[i]!=button_was[i] && px>=0) {
                SDL_Event e{};e.type=button_now[i]?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP;
                e.button.windowID=SDL_GetWindowID(window);e.button.button=i?SDL_BUTTON_RIGHT:SDL_BUTTON_LEFT;
                e.button.x=px*w;e.button.y=py*h;e.button.clicks=1;
#if defined(PSX_SDL3)
                e.button.down=button_now[i];
#else
                e.button.state=button_now[i]?SDL_PRESSED:SDL_RELEASED;
#endif
                SDL_PushEvent(&e);
            }
            button_was[0]=button_now[0];button_was[1]=button_now[1];
        }
        // D24W4: "away" while the window is to seem behind another one.
        {
            static bool away_was=false;bool away_now=false;
            if(FILE* f=std::fopen(test_input,"r")) {
                char word[64];
                while(std::fscanf(f,"%63s",word)==1) if(!std::strcmp(word,"away")) away_now=true;
                std::fclose(f);
            }
            if(window && away_now!=away_was) {
                SDL_Event e{};
#if defined(PSX_SDL3)
                e.type=away_now?SDL_EVENT_WINDOW_FOCUS_LOST:SDL_EVENT_WINDOW_FOCUS_GAINED;
#else
                e.type=SDL_WINDOWEVENT;e.window.event=away_now?SDL_WINDOWEVENT_FOCUS_LOST:SDL_WINDOWEVENT_FOCUS_GAINED;
#endif
                e.window.windowID=SDL_GetWindowID(window);
                SDL_PushEvent(&e);
            }
            away_was=away_now;
        }
        // Edges become key events, so press-driven actions (E) run as for a
        // real keyboard (queued; handled by the next event pump).
        for(size_t i=0;i<sizeof named/sizeof named[0];++i) if(was[i]!=keys[named[i].code] && window) {
            SDL_Event e{};e.type=keys[named[i].code]?SDL_KEYDOWN:SDL_KEYUP;
            e.key.windowID=SDL_GetWindowID(window);
#if defined(PSX_SDL3)
            e.key.scancode=named[i].code;
#else
            e.key.keysym.scancode=named[i].code;
#endif
            SDL_PushEvent(&e);
        }
    }
    // D26J: nothing reaches gameplay while the console holds input (the
    // diagnostics above write keys directly; real keys go to the console).
    if(console_hold) {release_keys();std::memset(mouse,0,sizeof mouse);dx=dy=0;command_count=0;}
    // D42: Open (the USE binding, keyboard, mouse or pad) presses for the
    // death scene's menu; the console holds them like any key.
    {
        static bool was;
        const bool now=modern && focused && !console_hold && action_down(interact);
        if(now && !was) open_presses.fetch_add(1);
        was=now;
    }
    // D10H4: a fire press edge in captured gameplay (WEAPON FEEL RETRO latch).
    {
        static bool was;
        const bool now=modern && focused && captured && !console_hold && action_down(fire);
        if(now && !was) weapon_feel_press();
        was=now;
    }
    if(crouch_cancel_held && focused && captured && !action_down(crouch)) crouch_cancel_held=false;
    if(crouch_jump_consumed && focused && captured && !action_down(jump)) crouch_jump_consumed=false;
    frame = {};
    frame.sequence = ++sequence; frame.epoch = epoch;
    if(modern) window_update(SDL_GetTicks()/1000.0);   // D24W4
    // Player intent survives menus, console, focus loss and explicit Legacy.
    frame.first_person=first_person;frame.shoulder=shoulder;
    if (input_modern_controls() && focused && captured) {
        frame.active = true;
        frame.command_serial=command_serial;frame.command_count=command_count;
        std::copy(commands,commands+command_count,frame.commands);frame.distance_total=distance_total;
        frame.recenter_total=recenter_total;frame.look_press_total=look_press_total;frame.shoulder=shoulder;frame.first_person=first_person;
        total_x += dx; total_y += dy;
        frame.total_x = total_x; frame.total_y = total_y;
        for (int i = 0; i < action_count; ++i) frame.held[i] = action_down(i);
        frame.held[jump]=jump_down();
        frame.held[crouch]=crouch_down();frame.held[crouch_alt]=false;
        frame.held[original_aim]=aim_down();frame.held[grab]=grab_down();frame.held[grab_alt]=false;
        frame.move_x = float(frame.held[move_right]) - float(frame.held[move_left]);
        frame.move_y = float(frame.held[move_forward]) - float(frame.held[move_back]);
        const float keyboard_x=float(binds[move_right] && down(binds[move_right]))-float(binds[move_left] && down(binds[move_left]));
        const float keyboard_y=float(binds[move_forward] && down(binds[move_forward]))-float(binds[move_back] && down(binds[move_back]));
        frame.move_x=std::clamp(keyboard_x+controller_x,-1.f,1.f);
        frame.move_y=std::clamp(keyboard_y+controller_y,-1.f,1.f);
        float magnitude = std::hypot(frame.move_x, frame.move_y);
        if (magnitude > 1) { frame.move_x /= magnitude; frame.move_y /= magnitude; }
        frame.push = controller_push;
        frame.arrow_y = float(keys[SDL_SCANCODE_UP]) - float(keys[SDL_SCANCODE_DOWN]);
        frame.look_x = dx; frame.look_y = dy;
        frame.device = device;
        // In guarded view-aim locomotion Mouse2 keeps the same view policy.
        // Resolve the action before gameplay consumers see it; explicit original
        // aim/camera, unsupported states and Vanilla retain the precision input.
        if(view_aim_input_ready())frame.held[original_aim]=false;
        // D70A: in the map's scroll mode Duke's movement and turning move and
        // turn the map and Duke stands still (EDuke32 player.cpp: fvel, svel,
        // avel and horz go to ud.fol* and are zeroed; buttons still act).
        if(input_automap_scroll()) {
            AutomapScrollInput in;
            in.forward=std::clamp(frame.move_y+frame.arrow_y,-1.f,1.f);in.right=frame.move_x;
            in.turn=int(raw_action_down(turn_right))-int(raw_action_down(turn_left));in.running=input_running();
            {std::lock_guard<std::mutex> l(automap_scroll_lock);automap_scroll_now=in;automap_turn_counts+=dx;}
            if(in.forward || in.right || in.turn) {++activity_serial;activity_ms=input_clock_ms();}
            total_x-=dx;total_y-=dy;frame.total_x=total_x;frame.total_y=total_y;
            frame.move_x=frame.move_y=frame.arrow_y=0;frame.look_x=frame.look_y=0;
            for(int a:{move_forward,move_back,move_left,move_right,turn_left,turn_right}) frame.held[a]=false;
        } else {std::lock_guard<std::mutex> l(automap_scroll_lock);automap_scroll_now={};}
        // D36Q: while Duke finishes a line at a level's exit his feet stay
        // planted: no moving, jumping, crouching or using; looking, turning,
        // aiming, firing and weapon changes still act.
        if(feet_planted.load(std::memory_order_relaxed)) {
            frame.move_x=frame.move_y=frame.arrow_y=0;
            for(int a:{move_forward,move_back,move_left,move_right,jump,crouch,crouch_alt,original_strafe_left,original_strafe_right,
                       jetpack,grab,grab_alt,interact}) frame.held[a]=false;
        }
        // D53B: player activity. A mouse nudge under 3 counts in one input
        // frame (a bumped desk) is not activity; the Walk modifier alone is not.
        // Resuming capture (load, menu, console close) counts as activity.
        bool any=!activity_was_active || frame.move_x || frame.move_y || frame.arrow_y || command_count ||
            std::abs(dx)+std::abs(dy)>=3;
        for(int i=0;i<action_count && !any;++i) any=i!=walk && frame.held[i];
        if(any) {++activity_serial;activity_ms=input_clock_ms();}
        activity_was_active=true;
    } else {
        activity_was_active=false;
        std::lock_guard<std::mutex> l(automap_scroll_lock);automap_scroll_now={};automap_turn_counts=0;
    }
    // D09F developer trace (DNTTK_STICK_TRACE=path): the raw left stick beside
    // the direction the game is given and Duke's movement, per input frame.
    static FILE* const stick_trace=[]{const char* t=std::getenv("DNTTK_STICK_TRACE");return t && *t ? std::fopen(t,"w") : nullptr;}();
    if(stick_trace) {
        const uint32_t p=0x800d7198;
        std::fprintf(stick_trace,"%.2f %d %d %.3f %.3f %d %d %d %d %d %d %llu %d\n",input_clock_ms(),controller_axes[0],controller_axes[1],
            frame.move_x,frame.move_y,(int32_t)psx_mod_read_word(p+4),(int32_t)psx_mod_read_word(p+8),(int32_t)psx_mod_read_word(p+12),
            psx_mod_read_half(p+0x60),psx_mod_read_half(p+0x1c)&4095,psx_mod_read_half(p+0xba),(unsigned long long)frame.sequence,int(frame.active));
        std::fflush(stick_trace);
    }
    dx = dy = 0;
    // D18F: held skip keys (DNTTK_TEST_INPUT sets them without events).
    if(skip_held_fn) skip_held_fn(keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER]
                                || keys[SDL_SCANCODE_SPACE] || mouse[1]);
}
double input_clock_ms() {
    return (double)SDL_GetPerformanceCounter()*1000.0/(double)SDL_GetPerformanceFrequency();
}
double input_automap_pending_turn_counts() {
    // D70E: follow mode's mouse turn reached the map only with the event pump
    // (once per guest field), so at 180 Hz the map held still for a few
    // presents and then jumped. Like the camera (input_live_look), the present
    // also sees the motion delivered since: the pump's unconsumed counts and
    // the OS queue, peeked. They are taken later as usual, so nothing is
    // counted twice.
    if(!input_automap_scroll() || !focused || !captured || !window || console_hold) return 0;
    static const bool peek=[]{const char* t=std::getenv("DNTTK_LATE_PEEK");return !(t && t[0]=='0' && !t[1]);}();
    double px=dx;
    if(peek) queued_motion([&](const SDL_Event& e) {px+=e.motion.xrel;});
    return px;
}
bool input_live_look(uint64_t& out_epoch, double& x, double& y, double at_ms) {
    if(!input_modern_controls() || !focused || !captured || !window) return false;
    // D70A: the map's scroll mode takes the look; the camera holds still.
    if(input_automap_scroll()) {out_epoch=epoch;x=total_x;y=total_y;return true;}
    double px=dx,py=dy;
    // The two reports around at_ms: `after` the first of those later than it, `before` the one
    // ahead of that. Looked for in the queue, whose sums go on from the reports taken, then in those.
    LookSample before{},after{},last=look_n ? look_ring[(look_n-1)%512] : LookSample{};
    bool found=false,first=false,reached=false,any=look_n!=0;
    double cx=look_cx, cy=look_cy;
    // Motion arrives with the runtime's event pump once per guest field; peek
    // at what the OS has delivered since, so a late camera sees it now. The
    // events stay queued and reach input_event() at the next pump as usual.
    static const bool peek=[]{const char* t=std::getenv("DNTTK_LATE_PEEK");return !(t && t[0]=='0' && !t[1]);}();
    // D26J: the console takes queued motion; it never reaches the look.
    if(peek && !console_hold) {
        const double clock=event_clock();
        queued_motion([&](const SDL_Event& e) {
            px+=e.motion.xrel;py+=e.motion.yrel;
            cx+=e.motion.xrel;cy+=e.motion.yrel;
            const LookSample s{clock+event_ticks(e),cx,cy};
            if(s.ms<=at_ms) {found=false;reached=true;}
            else if(!found) {found=true;after=s;before=last;first=!any;}
            last=s;any=true;
        });
    }
    out_epoch=epoch; x=total_x+px; y=total_y+py;
    if(pad_look_n) {   // D09D: the stick's turn up to that time, past or future of the last input frame
        double sx=0,sy=0;pad_look_at(at_ms<0 ? input_clock_ms() : at_ms,sx,sy);
        const PadLook& last=pad_look[(pad_look_n-1)%64];
        x+=sx-last.x;y+=sy-last.y;
    }
    if(at_ms<0) return true;
    const unsigned oldest=look_n>512?look_n-512:0;
    if(!reached) for(unsigned i=look_n;i>oldest && look_ring[(i-1)%512].ms>at_ms;--i) {
        found=true;after=look_ring[(i-1)%512];first=i-1==oldest;
        if(!first) before=look_ring[(i-2)%512];
    }
    if(!found) return true;
    // The look at at_ms: the totals after the last event at or before it,
    // plus the share of the next event's step (spread over at most 8 ms
    // before that event, so a move after a pause does not start early).
    // Before the first kept sample: 0 at the epoch start, else unknown
    // (ring overflow) and taken as that sample.
    if(first) before=oldest==0 ? LookSample{after.ms-8.0,0.0,0.0} : after;
    const double from=std::max(before.ms,after.ms-8.0);
    const double w=after.ms>from ? std::clamp((at_ms-from)/(after.ms-from),0.0,1.0) : 0.0;
    const double ax=before.x+(after.x-before.x)*w, ay=before.y+(after.y-before.y)*w;
    x-=cx-ax; y-=cy-ay;
    return true;
}
void input_ack_commands(uint64_t serial) {
    if(!serial || serial>command_serial)return;
    unsigned remaining=unsigned(std::min<uint64_t>(command_count,command_serial-serial));
    std::move(commands+command_count-remaining,commands+command_count,commands);
    command_count=remaining;
}
void input_plant_feet(bool on) {feet_planted.store(on,std::memory_order_relaxed);}
const InputFrame& input_snapshot(Context context) {
    return context == Context::Gameplay ? frame : empty;
}
static uint16_t last_pad=0xffff;
// D19D: the original menus as a PC player expects them (Modernized only).
// Escape (and Backspace) goes back one level, Enter confirms, the mouse wheel
// moves the cursor and V reaches Square. The PS1 buttons per screen:
// - mode 0x800bcbb0 0, frontend state 0x800d24e4 5 = PRESS START: only Start
//   opens the menu; Enter is Start, Escape nothing (it used to open the menu).
// - mode 0, states 7-10/12 (main menu, difficulty, two player, LOAD GAME,
//   OPTIONS and its screens 0x800d24d2): Cross/Start confirm, Triangle
//   cancels (does nothing on the main menu). Escape is Triangle, Enter Cross.
// - mode 1, pause 0x800be56a 12 (RESUME / LOAD / OPTIONS / QUIT): Triangle is
//   QUIT, so Escape stays Start (resume, D04A) and Enter is Cross (RESUME).
//   OPTIONS (2), SOUND (7), GAME SETTINGS (11), LOAD (5) and the QUIT prompt
//   (12 with 0x800dd1c4 set) cancel with Triangle: Escape is Triangle there.
// - mode 1, death screen (pause 15: CONTINUE / LOAD / RESTART / QUIT): Triangle
//   is QUIT and Start CONTINUE, so Escape does nothing; Enter is Cross. Its
//   confirmations (0x800dd1c6: 1 CONTINUE, 2 QUIT, 3 LOAD, 4 RESTART; 0 on
//   the choice, reset when the screen opens; a stale 4 is left outside it)
//   accept Start as well as Cross, so Escape on REALLY QUIT? used to quit to
//   the game over screen; it is Triangle (CANCEL) now.
// - mode 3, game over (CONTINUE): Enter Cross, Escape Triangle (nothing).
// - CONFIGURE CONTROLLER (options screen 4, in the frontend and the pause
//   menu) assigns whatever button is pressed to the highlighted action until
//   Start ("PRESS START TO CONTINUE") opens its CONFIRM / CANCEL prompt
//   (0x800dd276 set). Escape and Enter are Start there, then Triangle
//   (cancel) and Cross (confirm) in the prompt.
// - mode 2, statistics and SAVE GAME (0x800d2672): Cross confirms, Triangle
//   cancels the save (nothing on the statistics page).
// - anything else (intro FMV mode 0xffff, gameplay): Escape and Enter
//   stay Start as before (skip the intro, pause), Backspace does nothing.
// Each key keeps the button it was pressed as until it is released, so a
// screen that changes under the press (Triangle back to the pause menu) never
// turns it into another button (Start would resume).
enum class MenuScreen {None, PressStart, Menu, PauseTop, DeathTop, ControllerAssign};
static MenuScreen options_screen(uint16_t screen) {
    if(screen==4)return psx_mod_read_half(0x800dd276) ? MenuScreen::Menu : MenuScreen::ControllerAssign;
    return MenuScreen::Menu;
}
static MenuScreen menu_screen() {
    const uint16_t mode=psx_mod_read_half(0x800bcbb0);
    if(mode==0) {
        const uint16_t state=psx_mod_read_half(0x800d24e4);
        if(state==5)return MenuScreen::PressStart;
        if(state==12)return options_screen(psx_mod_read_half(0x800d24d2));
        return state>=7 && state<=10 ? MenuScreen::Menu : MenuScreen::None;
    }
    if(mode==1) {
        const uint16_t pause=psx_mod_read_half(0x800be56a);
        if(pause==12)return psx_mod_read_half(0x800dd1c4) ? MenuScreen::Menu : MenuScreen::PauseTop;
        if(pause==15)return psx_mod_read_half(0x800dd1c6) ? MenuScreen::Menu : MenuScreen::DeathTop;
        if(pause==4)return options_screen(pause);
        return pause==2 || pause==5 || pause==7 || pause==11 ? MenuScreen::Menu : MenuScreen::None;
    }
    return mode==2 || mode==3 ? MenuScreen::Menu : MenuScreen::None;
}
enum class MenuKey {Back, Backspace, Confirm};
static uint16_t menu_key_button(MenuKey key) {
    constexpr uint16_t start=8, triangle=4096, cross=16384;
    // D22M (D20L playtest): Escape skips an ending movie (the credits) as Enter
    // does; over a still game over screen it stays Triangle (nothing).
    if(key==MenuKey::Back && psx_mod_read_half(0x800bcbb0)==3 && mdec_recently_active(30)) return cross;
    switch(menu_screen()) {
    case MenuScreen::PressStart: return key==MenuKey::Confirm ? start : 0;
    case MenuScreen::DeathTop: return key==MenuKey::Confirm ? cross : 0;
    case MenuScreen::Menu: return key==MenuKey::Confirm ? cross : triangle;
    case MenuScreen::PauseTop: return key==MenuKey::Confirm ? cross : start;
    case MenuScreen::ControllerAssign: return start;
    default: return key==MenuKey::Backspace ? 0 : start;
    }
}
struct MenuLatch {bool held=false;uint16_t button=0;};
static MenuLatch latch_escape, latch_backspace, latch_enter, latch_click;
static uint16_t latched(MenuLatch& latch, bool held, MenuKey key) {
    if(!held) {latch.held=false;return 0;}
    if(!latch.held) {latch.held=true;latch.button=menu_key_button(key);}
    return latch.button;
}
// Wheel notches (menu_wheel, from input_event()) become Up (+) / Down (-)
// taps of menu_tap_fields pressed and released each (video fields; the pause
// and statistics screens read the pad every 2 fields, the frontend hold
// covers its 6).
static constexpr uint64_t menu_tap_fields=4;
static uint16_t menu_wheel_pad() {
    static int dir;static uint64_t until;
    const uint64_t field=s_frame_count;
    if(dir && field<until)return dir>0?16:64;
    if(dir) {dir=0;until=field+menu_tap_fields;}
    if(field<until)return 0;
    const int pending=menu_wheel.load();
    if(!pending)return 0;
    // Plain menu screens only (not PRESS START, the pause menu or the
    // controller assignment view).
    if(menu_screen()!=MenuScreen::Menu) {menu_wheel.store(0);return 0;}
    dir=pending>0?1:-1;menu_wheel.fetch_sub(dir);until=field+menu_tap_fields;
    return dir>0?16:64;
}
// D19: our OPTIONS screens (game_menu.cpp) take the menu keys while they are
// up; the pad then reads as nothing pressed. Keys still held when they hand
// back to an original screen stay released until pressed again, so the press
// that opened SOUND is never SOUND's own Cross.
// D20: what the pause key does, without an Escape: the Start pulse that
// opens the pause menu (here on SAVE / LOAD GAME) and the mouse it frees.
static void pause_from_play() {
    initial_capture=true;
    const bool was_captured=captured;
    input_release();
    escape_start_deadline=sequence+6;
    if(allow_capture && (was_captured || sequence-capture_offer_at.load()<=capture_offer_window)) {
        escape_hold=true;escape_at=sequence;
    }
}
static QuickResult (*quick_handler)(Quick);
void input_set_quick_handler(QuickResult (*handler)(Quick)) {quick_handler=handler;}
QuickResult input_quick(Quick quick) {
    const QuickResult r=modern && quick_handler ? quick_handler(quick) : QuickResult::Ignored;
    // A load recaptures once play resumes, as after an F7 load.
    if(r==QuickResult::Load) {initial_capture=true;input_release();}
    else if(r==QuickResult::Pause) pause_from_play();
    return r;
}
// A press of a quick key (scancode, mouse button -n); true when it was taken.
static bool quick_press(int code,int mods) {
    if(mods&(KMOD_CTRL|KMOD_ALT|KMOD_GUI)) return false;
    Quick q;
    if(code==binds[quick_save]) q=Quick::Save;
    else if(code==binds[quick_load]) q=Quick::Load;
    else if(code==SDL_SCANCODE_F2) q=Quick::SaveMenu;
    else if(code==SDL_SCANCODE_F3) q=Quick::LoadMenu;
    else return false;
    return input_quick(q)!=QuickResult::Ignored;
}
static bool (*menu_handler)(const MenuKeys&);
static bool menu_had_keys;
void input_set_menu_handler(bool (*handler)(const MenuKeys&)) {menu_handler=handler;}
static bool menu_owns_keys() {
    if(!menu_handler)return false;
    MenuKeys k;
    k.up=keys[SDL_SCANCODE_UP];k.down=keys[SDL_SCANCODE_DOWN];
    k.left=keys[SDL_SCANCODE_LEFT];k.right=keys[SDL_SCANCODE_RIGHT];
    k.confirm=keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_X];
    k.back=keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_BACKSPACE] || keys[SDL_SCANCODE_Z];
    k.square=keys[SDL_SCANCODE_V];
    k.wheel=captured?0:menu_wheel.load();
    int* const taps[16]={&k.up_taps,&k.down_taps,&k.left_taps,&k.right_taps,&k.confirm_taps,&k.back_taps,&k.square_taps,&k.delete_taps,
                         &k.space_taps,&k.sort_taps,&k.page_up_taps,&k.page_down_taps,&k.home_taps,&k.end_taps,
                         &k.section_next_taps,&k.section_prev_taps};
    for(int i=0;i<16;++i)*taps[i]=captured?0:menu_downs[i].exchange(0);
    if(captured)for(auto& d:menu_downs)d.store(0);
    int* const reps[4]={&k.up_reps,&k.down_reps,&k.left_reps,&k.right_reps};
    for(int i=0;i<4;++i)*reps[i]=captured?0:menu_reps[i].exchange(0);
    {   // D19Z: the pointer's samples since the last read
        std::lock_guard<std::mutex> lock(pointer_mutex);
        if(!captured) k.pointer=pointer_state;
        pointer_state.moved=false;pointer_state.presses=pointer_state.releases=0;
    }
    const bool owns=!captured && menu_handler(k);
    if(owns) {
        // Covers restored pause lists too, which bypass their entry hook.
        escape_hold=false;capture_offer=false;
        if(k.wheel)menu_wheel.fetch_sub(k.wheel);
    } else if(menu_had_keys) {
        // The menu explicitly handed control back. Its resume press must not
        // impose the generic twelve-frame release cooldown. Require a NEW
        // authenticated gameplay offer, so a stale pre-menu offer cannot grab.
        escape_hold=false;capture_after=sequence;capture_offer=false;
        for(int code:{SDL_SCANCODE_UP,SDL_SCANCODE_DOWN,SDL_SCANCODE_LEFT,SDL_SCANCODE_RIGHT,SDL_SCANCODE_RETURN,
                      SDL_SCANCODE_X,SDL_SCANCODE_ESCAPE,SDL_SCANCODE_BACKSPACE,SDL_SCANCODE_Z,SDL_SCANCODE_V,
                      SDL_SCANCODE_SPACE,SDL_SCANCODE_S})keys[code]=false;
        escape_start_deadline=0;
    }
    menu_had_keys=owns;
    if(owns) {cursor_menu=true;cursor_intro=false;}
    return owns;
}
// D19Z3 / D19Z6: which cursor shows over the window. In Modernized, while the
// window has focus, the system cursor never shows: each situation shows the
// approved dart (drawn by the presenter, ttk_menu_cursor_image) or nothing.
//   Dart: our pages, PRESS ENTER and the original menus' click-as-Enter
//         screens (D19Z3), the game over screen (mode 3, CONTINUE; not
//         while its ending movies play, D19Z12); the backtick console, which takes the mouse
//         (drag selects, right click pastes, the wheel scrolls); uncaptured
//         gameplay waiting for a click to recapture (after a focus return).
//   None: captured play (relative mouse); the boot screen, intro movies and
//         the title's loading splash (D19Z5); the level loading screen
//         (mode 1, play phase 0x800ce1b0 not yet 2: the radiation wheel
//         after statistics CONTINUE, a new game, a restart or a saved-game
//         load); the framework's keyboard-only host pages (F7 savestates,
//         runtime settings, the rewind filmstrip: capture not allowed); any
//         other original screen without pointer input (the statistics and
//         death screens before our pages take them, transitions).
//   System: Vanilla (unchanged: the game never touches the cursor) and an
//         unfocused or minimized window.
// Synced from the main thread: the pad read, the menu poll, every frame and
// every host frame (input_allow_capture), the console and focus changes.
enum class CursorShow {System, None, Dart};
static bool cursor_console() {return modern && focused && console_open;}
static CursorShow cursor_show() {
    if(!modern || !focused) return CursorShow::System;
    if(console_open) return CursorShow::Dart;
    if(captured || console_hold || !allow_capture) return CursorShow::None;
    if(cursor_menu) return cursor_intro ? CursorShow::None : CursorShow::Dart;
    // Uncaptured with no pointer menu: only running play takes a click.
    const bool play=psx_mod_read_half(0x800bcbb0)==1 && psx_mod_read_half(0x800ce1b0)==2 &&
        !psx_mod_read_half(0x800be568) && !psx_mod_read_half(0x800d2540);
    return play ? CursorShow::Dart : CursorShow::None;
}
static void cursor_sync() {
    if(!window) return;
    const bool hide=cursor_show()!=CursorShow::System;
    if(hide==os_cursor_hidden) return;
    os_cursor_hidden=hide;
    static const bool trace=std::getenv("DNTTK_POINTER_TRACE")!=nullptr;
    if(trace) std::fprintf(stderr,"[TTK pointer] system cursor %s mode %d state %d load %d intro %d\n",hide?"hidden":"shown",
        (int)(int16_t)psx_mod_read_half(0x800bcbb0),(int)(int16_t)psx_mod_read_half(0x800d24e4),
        (int)(int16_t)psx_mod_read_half(0x800d24e2),(int)cursor_intro);
#if defined(PSX_SDL3)
    if(hide) SDL_HideCursor(); else SDL_ShowCursor();
#else
    SDL_ShowCursor(hide ? SDL_DISABLE : SDL_ENABLE);
#endif
}
// Where to draw it: the latest pointer sample (window fractions), shown once
// the pointer has armed (D19Z: 8 points of travel since a key, pad press or
// capture change, or a click), inside the window, and not while KEY BINDINGS
// waits for a key. D19Z5: never over the intro (the opening movies and the
// title's loading splash): the system cursor stays hidden there and nothing is drawn,
// while a click still skips as Enter. PRESS START and the menus keep it.
// D19Z7: the drawn position is the newest the OS has delivered. Events reach
// input_event() once per guest field (60 Hz, and in bursts when fields run
// back to back), but the menus present at the display rate (180 Hz on the
// desktop), so the event sample alone left the dart standing for several
// presents. On the thread that pumps events (the emulation thread, which also
// presents; the late camera peeks there the same way) the queue is pumped and
// the newest queued motion over the window is drawn. The events stay queued
// for the next pump, so the menus' hit testing, hover and clicks keep their
// event sample (at most one field older). Anywhere else, or with no motion
// queued, the event sample is drawn. DNTTK_MENU_CURSOR_LIVE=0 (developer)
// draws the event sample only.
static std::atomic<unsigned long long> cursor_live_reads{0},cursor_event_reads{0},cursor_moves{0};
void input_menu_cursor_counts(unsigned long long& live,unsigned long long& event,unsigned long long& moves) {live=cursor_live_reads.load();event=cursor_event_reads.load();moves=cursor_moves.load();}
static bool live_pointer(float& x,float& y) {
    static const bool on=[]{const char* t=std::getenv("DNTTK_MENU_CURSOR_LIVE");return !(t && t[0]=='0' && !t[1]);}();
    if(!on || event_thread.load(std::memory_order_relaxed)!=this_thread()) return false;
    bool any=false;float px=0,py=0;
    queued_motion([&](const SDL_Event& e) {any=true;px=(float)e.motion.x;py=(float)e.motion.y;});
    if(!any) return false;
    int w=0,h=0;SDL_GetWindowSize(window,&w,&h);
    if(w<=0 || h<=0) return false;
    x=px/(float)w;y=py/(float)h;
    return true;
}
// D19Z6: the console takes the mouse events itself (they never reach
// input_event), so its dart follows SDL's own pointer state: the newest queued
// motion on the event thread, else the position SDL last delivered; held is
// the left button. It shows whenever the pointer is over the window.
static bool console_pointer(float& x,float& y,bool& held) {
    if(event_thread.load(std::memory_order_relaxed)!=this_thread()) return false;
    // DNTTK_TEST_INPUT's pushed events never reach SDL's mouse state (and the
    // console takes them before a present can peek them): there the test's
    // own last position stands in.
    static const bool test=std::getenv("DNTTK_TEST_INPUT")!=nullptr;
    if(live_pointer(x,y)) {}
    else if(test && test_pointer_x>=0) {x=test_pointer_x;y=test_pointer_y;}
    else if(SDL_GetMouseFocus()==window) {
        float mx=0,my=0;
#if defined(PSX_SDL3)
        SDL_GetMouseState(&mx,&my);
#else
        int ix=0,iy=0;SDL_GetMouseState(&ix,&iy);mx=(float)ix;my=(float)iy;
#endif
        int w=0,h=0;SDL_GetWindowSize(window,&w,&h);
        if(w<=0 || h<=0) return false;
        x=mx/(float)w;y=my/(float)h;
    } else return false;
#if defined(PSX_SDL3)
    held=(SDL_GetMouseState(nullptr,nullptr) & SDL_BUTTON_MASK(SDL_BUTTON_LEFT))!=0;
#else
    held=(SDL_GetMouseState(nullptr,nullptr) & SDL_BUTTON(SDL_BUTTON_LEFT))!=0;
#endif
    return x>=0 && y>=0 && x<1 && y<1;
}
bool input_menu_cursor(float& x,float& y,bool& held,bool& ours) {
    if(!window || cursor_show()!=CursorShow::Dart) return false;
    if(cursor_console()) {
        if(!console_pointer(x,y,held)) return false;
        ours=false;++cursor_live_reads;
        return true;
    }
    if(key_capture.load()) return false;
    float lx=0,ly=0;
    const bool live=live_pointer(lx,ly); // before the lock: the pump does not call input_event
    std::lock_guard<std::mutex> lock(pointer_mutex);
    const MenuKeys::Pointer& p=pointer_state;
    if(!p.valid || !pointer_armed || p.x<0 || p.y<0 || p.x>=1 || p.y>=1) return false;
    x=p.x;y=p.y;held=p.held;ours=menu_had_keys;
    if(live && lx>=0 && ly>=0 && lx<1 && ly<1) {x=lx;y=ly;++cursor_live_reads;}
    else ++cursor_event_reads;
    static float last_x=-1,last_y=-1; // diagnostics: draws at a new position
    if(x!=last_x || y!=last_y) {++cursor_moves;last_x=x;last_y=y;}
    return true;
}
// D19Z8: the newest pointer position the menu has not taken yet (motion still
// queued on the event thread), while our dart is up; false when the menu's
// own sample is current.
bool input_menu_pending_pointer(float& x,float& y) {
    if(!window || cursor_show()!=CursorShow::Dart || cursor_console() || key_capture.load()) return false;
    float lx=0,ly=0;
    if(!live_pointer(lx,ly) || lx<0 || ly<0 || lx>=1 || ly>=1) return false;
    std::lock_guard<std::mutex> lock(pointer_mutex);
    if(!pointer_state.valid || !pointer_armed || !menu_had_keys) return false;
    x=lx;y=ly;
    return true;
}
void input_menu_poll() {
    if(cheat_typing.active() || !modern || !focused) return;
    if(!menu_owns_keys()) cursor_menu=false;
    cursor_sync();
}
uint16_t input_pad() {
    if(cheat_typing.active())return 65535;
    uint16_t value = 0xffff;
    if (!modern || !focused) {cursor_menu=false;cursor_sync();return value;}
    if(menu_owns_keys()) {cursor_sync();return value;}
    if(modern && focused && menu_select_deadline && sequence<=menu_select_deadline)value &= ~1u;
    // D19D: Escape (its Start pulse included), Backspace and Enter as menu keys.
    value &= ~latched(latch_escape,keys[SDL_SCANCODE_ESCAPE] || (escape_start_deadline && sequence<=escape_start_deadline),MenuKey::Back);
    value &= ~latched(latch_backspace,!captured && keys[SDL_SCANCODE_BACKSPACE],MenuKey::Backspace);
    value &= ~latched(latch_enter,keys[SDL_SCANCODE_RETURN],MenuKey::Confirm);
    {   // D19Z: a held left click is Enter on PRESS START and the intro (the
        // original frontend's; our pages take the pointer themselves).
        // D19Z12: and on the game over screen (mode 3, CONTINUE), which the
        // pause list's MAIN MENU and the death list's QUIT TO MENU pass
        // through on the way to the title: the dart, a click is Enter (Cross
        // there). Mode 3 also plays the ending movies (VICTRY, KILT, CREDIT,
        // note 281): while an MDEC movie decodes no dart shows, and a click
        // still skips as Enter, as over the intro (D19Z5). A movie decodes at
        // least 15 images a second, so 30 fields without a decode is a still
        // screen.
        const uint16_t mode=psx_mod_read_half(0x800bcbb0);
        const bool over=mode==3;
        const bool front=mode==0xffff || (mode==0 && psx_mod_read_half(0x800d24e4)==5) || over;
        const bool movie=over && mdec_recently_active(30);
        bool held=false;
        // D19Z5: no cursor over the boot screen (mode 0 before the frontend
        // first sets PRESS START's state), the intro movies (mode 0xffff) or
        // the title's loading splash (that state while 0x800d24e2 is not 2,
        // the radiation wheel before PRESS ENTER appears).
        // (The first reads, before the boot clears RAM, can see 0xffff.)
        static bool frontend_seen;
        if(front && mode==0) frontend_seen=true;
        const bool boot=!frontend_seen && mode==0;
        cursor_menu=front || boot; // D19Z3: the cursor shows there too
        cursor_intro=boot || mode==0xffff || movie || (front && !over && psx_mod_read_half(0x800d24e2)!=2);
        cursor_sync();
        if(!captured && front) {
            std::lock_guard<std::mutex> lock(pointer_mutex);held=pointer_state.held;
        }
        value &= ~latched(latch_click,held,MenuKey::Confirm);
    }
    if(!captured)value &= ~menu_wheel_pad();
    // Uncaptured gameplay is waiting for recovery, not a second control scheme.
    const bool running=psx_mod_read_half(0x800bcbb0)==1 &&
        !psx_mod_read_half(0x800be568) && !psx_mod_read_half(0x800d2540);
    if(!captured && running && input_modern_controls()) {last_pad=value;return value;}
    // Fixed keys navigate menus; Modern gameplay uses only bound actions.
    const int fixed[] = {SDL_SCANCODE_UP, SDL_SCANCODE_RIGHT, SDL_SCANCODE_DOWN,
        SDL_SCANCODE_LEFT, SDL_SCANCODE_X, SDL_SCANCODE_C, SDL_SCANCODE_RSHIFT, SDL_SCANCODE_Z, SDL_SCANCODE_V};
    const uint16_t bits[] = {16, 32, 64, 128, 16384, 8192, 1, 4096, 32768};
    // D08Q6: captured, Right Shift is Shift (above), never the escape hatch's
    // Select: Select reaching input_pad_context() silently dropped capture, so
    // the host layer stopped mid-flight (hover lock left on, WASD dead).
    // D19D: V (Square: pause OPTIONS, statistics SAVE) is a menu key only.
    // D10D: captured, Left / Right are keyboard turning, never the D-pad turn.
    for (int i = 0; i < 9; ++i) if (!(captured && ((input_modern_controls() && (fixed[i]==SDL_SCANCODE_UP || fixed[i]==SDL_SCANCODE_DOWN)) || fixed[i]==SDL_SCANCODE_LEFT || fixed[i]==SDL_SCANCODE_RIGHT || fixed[i]==SDL_SCANCODE_X || fixed[i]==SDL_SCANCODE_Z || fixed[i]==SDL_SCANCODE_C || fixed[i]==SDL_SCANCODE_RSHIFT || fixed[i]==SDL_SCANCODE_V)) && keys[fixed[i]]) value &= ~bits[i];
    // Legacy is an explicit host preference, never a consequence of capture
    // or lease loss. Keep the Modernized menus and saved bindings available.
    if((captured && !input_modern_controls()) || (input_split_keyboard() && running)) {
        for(int i=0;i<action_count;++i) if(action_down(i)) value &= ~pads[i];
        if(crouch_down()) value &= ~4096;
        if(action_down(grab) || action_down(grab_alt)) value &= ~2048;
        if(action_down(interact)) value &= ~16384;
        if(action_down(inventory)) value &= ~1;
        if(action_down(move_forward)) value &= ~16;
        if(action_down(move_back)) value &= ~64;
        if(action_down(move_left) || action_down(turn_left)) value &= ~128;
        if(action_down(move_right) || action_down(turn_right)) value &= ~32;
        last_pad=value;return value;
    }
    // Retain a brief tap across host polling and a short original transition.
    // Grounded locomotion, and host-owned shallow-water jumps.
    if(captured && jump_deadline && sequence<=jump_deadline &&
       (movement_ready() || swim_host_owns_jump())) {
        // Wade / free swim: do not feed Square — host owns jump / vertical / mantle.
        // Square in deep water selects anim 176 and flips the body.
        if(!swim_host_owns_jump())value &= ~pads[jump];
    }
    // D08Y: a run jump the original queued for the coming edge launches from the
    // lip only while the button stays held; hold it for a recent press (about
    // the 1024-unit look-ahead at running speed, with margin).
    if(captured && jump_pressed_at && sequence-jump_pressed_at<=40 && edge_jump_queued())value &= ~pads[jump];
    const bool locomotion = captured && (movement_ready() || locomotion_input_ready());
    const bool jet = captured && jetpack_input_ready();
    const bool push_grab = captured && push_latched && push_grab_ready();
    const bool push_wait = captured && push_request && !push_grab;
    const bool push_owned = push_grab || push_wait;
    // After letting go, an original push/pull cycle already under way runs to
    // its end; directions stay neutral until the original has let go, so a held
    // W cannot keep feeding it (and E's Cross waits, below).
    const bool push_releasing = captured && !push_owned && push_letting_go && push_grab_ready();
    // D08V: mouse camera kept through a mantle/hang/pull-up or unowned fall.
    const bool traversal_camera = captured && traversal_camera_ready();
    // On a ladder, pole, chain, climbing wall, ledge or monkey bars the original's jump lets go. A Space
    // still down from the jump that caught it is not that: only a fresh press is.
    static bool climb_jump_spent;
    if(!jump_down()) climb_jump_spent=false;
    else if(!climb_attached(true)) climb_jump_spent=true;
    if (captured) for (int i = 0; i < action_count; ++i)
        if (!(locomotion && i == walk) && !(jet && i == walk && !jetpack_classic_input_ready()) &&
            !(i==original_aim && view_aim_input_ready()) &&
            !(i==jump && (swim_host_owns_jump() || push_owned || crouch_jump_consumed || (climb_jump_spent && climb_attached()))) && action_down(i)) value &= ~pads[i];
    // D10H4: WEAPON FEEL RETRO keeps a press on the fire pad until the game
    // has sampled it; the masks below still win (draws, climbs, pull-ups).
    if (captured && input_modern_controls() && weapon_feel_latched_fire()) value &= ~pads[fire];
    // D08Z8: while E waits over held fire, the armed fire input stays off so
    // the upper body settles and the original stow (host Circle) can run.
    // Not in a jump with the sidearm: it mantles armed there (ledge_reach.inc),
    // and with fire held the stow never happens (the upper body never rests).
    if (captured && input_modern_controls() && interaction_over_fire && weapon_drawn() && sidearm_mantle_state()==0 &&
        !(sidearm_flight_seen || (jump_deadline && sequence<=jump_deadline && sidearm_weapon_out()))) value |= pads[fire];
    // D08A37: a queued weapon switch releases the game's fire input so the
    // shot finishes and the new weapon is drawn; held fire resumes at its ready loop.
    if (captured && input_modern_controls() && switch_fire_masked()) value |= pads[fire];
    // Legacy aiming: the primary Grab input is original precision aim (R1).
    if (captured && aim_down() && !view_aim_input_ready()) value &= ~pads[original_aim];
    // The original ignores the ladder let-go while Cross is held, so a held E
    // (interact = Cross) must not keep Duke on the last rung.
    bool ladder_let_go=false;
    // D08J6A: held fire on a climb, with a sidearm to draw, stops the climb:
    // no climb directions; climb_fire.inc requests the draw at the next rest.
    const bool climb_fire_hold=captured && action_down(fire) && !action_down(holster) &&
        !action_down(interact) && climb_fire_hold_ready() && !(hang_weapon_ready() && action_down(move_forward));
    if(captured && traversal_input_ready() && !ladder_exit_ready() && !climb_fire_hold) {
        const bool mount_finishing=ladder_mount_finishing();
        if(action_down(move_forward) && !action_down(move_back) && !mount_finishing) value &= ~16;
        // D08U1: S at a ladder that ends above the floor lets go from the
        // bottom-rung hang (original Square) instead of Down, which only
        // flips the hang poses; W still climbs back up.
        // At the last rung of such a ladder, S lets go from the climbing pose
        // (the original's own probe decides), so Duke never swings into it.
        const bool descending=action_down(move_back) && !action_down(move_forward) && !mount_finishing;
        const bool end_drop=descending && ladder_end_below();
        const int bottom_hang=descending && !end_drop ? ladder_bottom_hang() : 0;
        if(descending && !bottom_hang && !end_drop) value &= ~64;
        if(bottom_hang==2 || end_drop) value &= ~pads[jump];
        ladder_let_go=bottom_hang==2 || end_drop;
        // D08U: original Down alone stops at the lowest rung; Down + Cross
        // climbs on down and steps off onto the floor (185 reversed).
        if(descending && !end_drop && ladder_descent_ready()) value &= ~16384;
        // D08X: a stalled object hang lets go through the original Square.
        if(object_hang_release_ready()) value &= ~pads[jump];
        // D08J3: unswapped again when the camera looks at Duke's front.
        const bool pole=pole_sidestep_ready() &&
            !pole_view_from_front(action_down(move_left) || action_down(move_right));
        if(action_down(move_left) && !action_down(move_right)) value &= pole?~32:~128;
        if(action_down(move_right) && !action_down(move_left)) value &= pole?~128:~32;
        // D08AJ3: in a ledge hang the host moves him sideways; between two faces
        // of a corner there is nothing to climb onto yet.
        if(shimmy_owns_sides()) value |= 32|128;
        if(shimmy_between_faces()) value |= 16;
        // D08J5: Ctrl lets go of a pole or chain, as under a ceiling; so does S
        // resting at its end with nothing to step onto (original Square).
        if(pole_sidestep_ready() && (crouch_down() || (descending && pole_let_go_ready()))) {
            value &= ~pads[jump];value |= 64;ladder_let_go=true;
        }
    }
    // D08T8: consume the drop press through the original release animation.
    // Otherwise held Space jumps again on the dumpster, and held W/E catches
    // the same ledge immediately. Fresh presses after release work normally.
    // D08J7A: S or Space in an armed ledge hang lets go with the weapon out
    // (climb_fire.inc hands the hang pose to the release); A/D (and W with another weapon) stow below.
    // Armed, the hang is no traversal state, so Space needs this Down too.
    const bool hang_drop=captured && hang_drop_armed_ready(!action_down(fire) && !action_down(holster) &&
        !action_down(interact) && !action_down(move_forward) && (action_down(move_back) || jump_down()));
    if(!captured || (!jump_down() && !action_down(interact) && !traversal_input_ready()))ledge_dropping=false;
    if(captured && (ledge_hang_ready() || hang_drop) && jump_down() && !climb_jump_spent)ledge_dropping=true;
    if(!captured || !action_down(interact))climb_exit_e_spent=false;
    else if(ladder_exit_ready())climb_exit_e_spent=true;
    // D22H10: the prayer is a fixed length; E still held when it ends does
    // not keep the original crouch (nor start another prayer) until released.
    const int prayer=captured ? prayer_pad_request() : 0;
    if(!captured || !action_down(interact))prayer_e_spent=false;
    else if(prayer)prayer_e_spent=true;
    const bool interact_held=action_down(interact) && !(climb_exit_e_spent && !ladder_exit_ready()) && !prayer_e_spent;
    if(hang_drop) value &= ~64;
    // D08J7C: W in a ledge hang with the sidearm out pulls up one-handed,
    // firing or not (climb_fire.inc hands the hang pose to the pull-up start).
    // D08J8: E held from the grab also pulls up from a hang a climb ended in armed.
    const bool trav_hang=trav_hang_climbing();
    const bool hang_pullup=captured && hang_pullup_input_ready((action_down(move_forward) || (trav_hang && action_down(interact))) &&
        !action_down(move_back) && !action_down(holster) && (!action_down(interact) || trav_hang));
    if(hang_pullup) value &= ~16;
    if(ledge_dropping) {
        jump_deadline=jump_pressed_at=0;airborne_interact=false;
        interaction_pending=false;interaction_pulse=0;interaction_started=false;holster_pulse=0;
        ladder_let_go=true;
    }
    // D08J4: under a climbable ceiling the host steers Duke's yaw from WASD and
    // the camera; the original only gets Up to carry him, or Square for Ctrl.
    if(captured && ceiling_hang_ready()) {
        value |= 16|32|64|128;
        if(ceiling_hang_drop()) value &= ~pads[jump];
        else if(ceiling_hang_advance() && !shimmy_overhead_owns()) value &= ~16;
    }
    if(captured && ceiling_armed_drop()) value &= ~pads[jump];
    // D08V: an unowned fall keeps the original fall buttons the tank fallback
    // used to give (Up/Down and the strafe pads, never D-pad turns).
    // D22B: a dodge roll or slope slide gets none; it ends in idle and the
    // lease resumes.
    // D09E: a climb-out begun swimming asks only for Forward, whatever way
    // the stick or the keys point from the view: he walks on along it, where Back or a
    // strafe started a step of the original's own off the ledge.
    const bool swim_climb=(frame.move_x || frame.move_y) && swim_dir_climb_ready();
    if(swim_climb) value &= ~16;
    else if(traversal_camera && !traversal_input_ready() && !committed_camera_ready()) {
        uint16_t strafe_left=0,strafe_right=0;
        swim_strafe_pads(strafe_left,strafe_right);
        if(action_down(move_forward) && !action_down(move_back)) value &= ~16;
        if(action_down(move_back) && !action_down(move_forward)) value &= ~64;
        if(action_down(move_left) && !action_down(move_right)) value &= ~strafe_left;
        if(action_down(move_right) && !action_down(move_left)) value &= ~strafe_right;
    }
    // Free swim: forward / back are D-pad Up/Down for 8005201c, sideways the
    // layout's strafe buttons (L2/R2 by default). D-pad Left/Right would turn
    // (anims 71/70). Space suppressed (host soft ascend). Forward magnitude
    // word is written from swim.inc.
    // D09E: one stroke at a time (swim_stroke); the exact angle is the body
    // heading's (swim_dir_begin). A stick's four held actions answer to any
    // lean, so a thumb a few degrees off straight ahead used to press a strafe
    // button as well, and W+D went by the original's own offset, not at 45.
    static SwimStroke swim_pad_stroke=SwimStroke::None;
    const bool swim_pads=captured && swim_input_ready();
    if(!swim_pads) swim_pad_stroke=SwimStroke::None;
    else {
        uint16_t strafe_left=0,strafe_right=0;
        swim_strafe_pads(strafe_left,strafe_right);
        // The original climbs out only from the forward stroke: E takes it, so he
        // climbs out wherever he is steered.
        swim_pad_stroke=(action_down(interact) || swim_climb) && (frame.move_x || frame.move_y)?SwimStroke::Forward:swim_stroke(frame.move_x,frame.move_y,swim_pad_stroke);
        if(swim_pad_stroke==SwimStroke::Forward) value &= ~16;
        else if(swim_pad_stroke==SwimStroke::Back) value &= ~64;
        else if(swim_pad_stroke==SwimStroke::Left) value &= ~strafe_left;
        else if(swim_pad_stroke==SwimStroke::Right) value &= ~strafe_right;
    }
    // D08Q jetpack flight (original mode 10): the body faces the camera, so
    // original Up/Down thrust and the layout's strafe pads are camera-relative;
    // WASD and Up / Down drive them (D-pad Left/Right turns would be
    // overridden by face_view), Space is Square. Classic (D08R) flies on
    // them. Modern (D08Q6) feeds them for the original's flame, lean poses,
    // thrust state and fuel while the host owns the velocity (jetpack.inc
    // cancels their thrust); Shift (L1, the original hover toggle) is withheld
    // there because hovering is host-owned.
    if(jet) {
        uint16_t strafe_left=0,strafe_right=0;
        swim_strafe_pads(strafe_left,strafe_right);
        value |= 16|32|64|128;
        const bool arrows=!input_automap_scroll();   // D70A: the map's scroll mode has them
        const bool forward=action_down(move_forward) || (arrows && keys[SDL_SCANCODE_UP]);
        const bool back=action_down(move_back) || (arrows && keys[SDL_SCANCODE_DOWN]);
        const bool left=action_down(move_left);
        const bool right=action_down(move_right);
        if(forward && !back) value &= ~16;
        if(back && !forward) value &= ~64;
        if(left && !right) value &= ~strafe_left;
        if(right && !left) value &= ~strafe_right;
        if(!jetpack_classic_input_ready()) {
            value |= pads[walk];
            // Space and Ctrl together hold height on the host: no lift.
            if(crouch_down()) value |= pads[jump];
        }
    }
    // Underwater (original state 5): Square is thrust along body yaw/pitch,
    // which swim.inc steers from WASD / Space / Ctrl. D-pad would pitch.
    if(captured && swim_thrust_input_ready() &&
       (action_down(move_forward) || action_down(move_back) || action_down(move_left) ||
        action_down(move_right) || jump_down() || crouch_down())) value &= ~0x8000u;
    // E can never put armed Cross on SIO. The original Circle sequence owns
    // holstering; a short queued pulse makes a tap interact after it completes.
    // Host Circle requests (E stow, weapon restore, fire draw, push stow) are
    // taps: see circle_tap below.
    bool circle_request=captured && interaction_pending && holster_pulse && sequence<=holster_pulse && interaction_holster_ready();
    // After a grab ends, E's Cross waits until the original has let go.
    // D22L: E steps back from a security camera, as the manual says (the
    // game's own exit takes the press; Space still does too).
    if(captured && action_down(interact) && security_view_input_ready()) value &= ~16384;
    if(captured && !push_owned && !(push_letting_go && push_grab_ready()) && (interact_held || airborne_interact || ladder_leap_active() || (interaction_pulse && sequence<=interaction_pulse)) && interaction_ready() && !ladder_let_go) value &= ~16384;
    if(captured && !push_owned && air_grab_hands_ready()) value &= ~16384;   // D08AH10
    if(captured && restore_owned && restore_pulse && sequence<=restore_pulse &&
       !action_down(interact) && interaction_restore_ready())circle_request=true;
    // Bound fire draws a settled holstered weapon through original Circle.
    // Suppress unarmed Cross for this request so it cannot activate an object.
    // Once drawing starts the readiness gate closes; held fire then reaches the
    // original weapon handler. No shot is buffered after release or focus loss.
    if(captured && action_down(fire) && !action_down(holster) &&
       !action_down(interact) && !push_owned && fire_draw_ready() && !mantle_fire_cross_masked() && !interaction_over_fire &&
       !switch_fire_masked()) {
        value |= 16384;
        circle_request=true;
    }
    // D08O5: in water the draw is the original weapon request (select_weapon),
    // not Circle; unarmed Cross stays off until the weapon is out.
    if(captured && action_down(fire) && !action_down(holster) &&
       !action_down(interact) && (swim_fire_cross_masked() || air_draw_cross_masked())) value |= 16384;
    // D08J6A: unarmed Cross stays off while fire waits for the sidearm on a
    // climb. Armed, climbing input spends one Circle tap to stow; the held
    // direction then climbs on once traversal input resumes (holstered).
    if(climb_fire_hold) value |= 16384;
    // D08J7B: and while fire waits for the weapon queued during a mantle.
    if(captured && action_down(fire) && mantle_fire_cross_masked()) value |= 16384;
    // D08J7C: no rounds from the armed pull-up while the chest is below the lip
    // (nor from the hang once W asks for it).
    if(captured && (hang_pullup || armed_pullup_fire_masked())) value |= 16384;
    if(captured && !hang_drop && !hang_pullup && !action_down(fire) && !action_down(holster) && !action_down(interact) &&
       (action_down(move_forward) || action_down(move_back) || action_down(move_left) || action_down(move_right)) &&
       climb_stow_ready()) circle_request=true;
    // Keep the persisted action ID/binding. In supported Modernized locomotion
    // it is the speed modifier: it reverses ALWAYS RUN and Caps Lock (input_running).
    // D53B: the held Walk bit is pad activity to the original idle routine
    // (0x8001e070 mode 2), so in walk mode Duke never idled. It is let go once
    // the player has been idle 0.5 s with Duke standing (idle_walk_release).
    if (locomotion && !short_fall_input_ready() && !wade_full_speed_ready() &&
        !input_running(false) && !idle_walk_release()) value &= ~pads[walk];
    // Camera-relative ground locomotion injects Forward for any WASD so the
    // original gait runs; free swim must keep distinct D-pad bits (A/D/S).
    if(captured && directional_takeoff_ready())value &= ~16;
    if (captured && !swim_input_ready() && !push_owned && !push_releasing &&
        (action_down(move_forward) != action_down(move_back) ||
         action_down(move_right) != action_down(move_left)) && locomotion) value &= ~16;
    // D08K4: crouched with Modern crouch, the host walks Duke; any direction
    // reaching the original crouch handler would start a roll.
    if(captured && crouch_walk_input_ready()) value |= 16|32|64|128;
    // D08T/D08T1: the host owns every direction, Cross, Circle and Square while
    // Grab requests or holds a pushable object; the original grab/push/pull
    // run. Fire, Space and precision aim wait until Duke lets go.
    if(push_owned) {
        value |= 16|32|64|128|16384|8192|32768|2048;
        if(push_grab) value &= ~(16384|push_pad(frame.move_x,frame.move_y));
        else {
            if(push_holster_pulse && sequence<=push_holster_pulse && interaction_holster_ready()) circle_request=true;
            if(push_cross_due()) value &= ~16384;
        }
    }
    // Circle is the original tap-or-hold button: a tap holsters, draws or
    // uses; held past about 100 ticks of game-frame time it opens the
    // hold-to-select inventory mode (+0x224 0x200), which stops Duke until
    // the release. Host requests used to hold Circle for 4-6 input frames, or
    // for as long as fire was held to draw a holstered weapon; at 15-20 game
    // fps that crossed the threshold: Duke froze while fire was held and an
    // item was used on release (2026-10-03 playtest: all movement was lost).
    // A request is now one tap: Circle until the game has sampled it once,
    // then released until the request ends. A bound holster key stays raw.
    // (8 input frames at most if the history cannot be read.)
    static bool circle_tapping, circle_tap_done;
    static uint64_t circle_tap_from;
    if(!circle_request) circle_tapping=circle_tap_done=false;
    else if(!circle_tap_done) {
        if(!circle_tapping) {circle_tapping=true;circle_tap_from=sequence;}
        if(sequence>circle_tap_from && (hold_button_sampled() || sequence-circle_tap_from>=8)) circle_tap_done=true;
        else value &= ~8192;
    }
    if(push_releasing) value |= 16|32|64|128|16384|8192|32768|2048;
    // No implicit tank movement or mouse-to-D-pad conversion when a Modern
    // lease is unavailable. Hooks retain their identity and state guards.
    if(ledge_dropping) {
        value |= 16384|pads[jump];
        if(traversal_input_ready())value |= 16|32|64|128;
        if(ledge_hang_ready() || hang_weapon_ready())value &= ~64;
    }
    // D22H10: a prayer at a bench holds the original's crouch (its own held-E
    // path) for the fixed prayer; no D-pad or jump moves Duke meanwhile.
    if(prayer)value=uint16_t((value|16|32|64|128|pads[jump]) & ~16384u);
    else if(prayer_e_spent)value |= 16384;
    // D36Q: feet planted at a level's exit: no D-pad, jump, crouch, grab or use.
    if(feet_planted.load(std::memory_order_relaxed)) value |= 16|32|64|128|16384|4096|2048|pads[jump];
    last_pad=value;
    return value;
}
uint16_t input_last_pad() {return last_pad;}
}
extern "C" const char* ttk_fast_timing_json(void);
extern "C" const char* ttk_input_debug_json() {
    // Holds controls_debug_json() (up to 20480, D36N) and the input fields.
    static char buffer[24576];
    const auto& f = ttk::input_snapshot(ttk::Context::Gameplay);
    // D19G: the live binding codes, in action order.
    static char binds_text[512];
    {size_t n=0;for(int i=0;i<ttk::action_count && n<sizeof binds_text-8;++i)
        n+=std::snprintf(binds_text+n,sizeof binds_text-n,"%s%d",i?",":"",ttk::binds[i]);}
    std::snprintf(buffer, sizeof buffer,
        "{\"binds\":[%s],\"sequence\":%llu,\"jump_remaining\":%llu,\"modernized\":%s,\"focused\":%s,\"captured\":%s,\"capture_hold\":%s,\"console_open\":%s,\"console_hold\":%s,\"hold_focus_lost\":%s,\"active\":%s,\"epoch\":%llu,\"capture_allowed\":%s,\"capture_requested\":%s,\"offer_age\":%llu,\"scheme\":\"%s\",\"pad\":%u,\"move_x\":%.5f,\"move_y\":%.5f,\"look_x\":%.1f,\"look_y\":%.1f,\"device\":%d,\"controls\":%s,\"cpu_timing\":%s,\"mission_browsed\":%d}",
        binds_text, (unsigned long long)ttk::sequence, (unsigned long long)(ttk::input_jump_pending()?ttk::jump_deadline-ttk::sequence+1:0),
        ttk::modern ? "true" : "false", ttk::focused ? "true" : "false", ttk::captured ? "true" : "false",
        ttk::escape_hold?"true":"false",ttk::console_open?"true":"false",ttk::console_hold?"true":"false",ttk::hold_focus_lost?"true":"false",
        f.active?"true":"false",(unsigned long long)f.epoch,ttk::allow_capture?"true":"false",ttk::initial_capture?"true":"false",
        (unsigned long long)(ttk::sequence-ttk::capture_offer_at.load()),ttk::input_modern_controls()?"modern":"legacy",
        ttk::input_pad(), f.move_x, f.move_y, f.look_x, f.look_y, (int)f.device, ttk::controls_debug_json(), ttk_fast_timing_json(),
        ttk::mission_browsed_item()); // D22H7 lab: the item the open mission inventory shows (-1 closed)
    return buffer;
}
