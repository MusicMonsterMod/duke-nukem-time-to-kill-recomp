#include "psx_replay_local.h"
#include "psx_replace_file.h"
#include "tight_camera.h"
#include "base_path.h"
#include "ttk_register.h"
#include "power_saver.h"
#include "dirty_ram_interp.h"
#include <sstream>
#include <cstdarg>
#include <ctime>
#include <deque>
#include <unordered_map>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include "action_perspective.h"
// Bounded SLUS-00583 adapter for the authenticated level overlays in
// control_guards.inc (LEVEL00, LEVEL01). Original routines retain all integration,
// collision responses and camera constraints. No final position writes.
#include "modern_controls.h"
#include "belfry_bells.h"   // D74
#include "night_vision_audio.h"
#include "piano_audio.h"
#include "anim_override.h"
#include "weapon_aim.h"
#include "aim_weapons.h"
#include "pc_input.h"
#include "inventory_hud.h"
#include "control_math.h"
#include "air_drive.h"   // D08AH2, D08AH3
#include "ground_drive.h"   // D08AK3
#include "walks.h"   // D08AL
#include "standing_arc.h"
#include "auto_climb.h"
#include "pole_grab.h"
#include "first_person_fov.h"
#include "contact_arm_ik.h"
#include "cpu_state.h"
#include "mod_plugins.h"
#include "live_env.h"
#define TTK_STRAY_FACES_GUEST
#include "stray_faces.h"
#include "roofed_room.h"
#include "wall_backs.h"
#include "code_identity.h"
#include "enemy_pool.h"
#include "flight_box.h"
#include "near_clip.h"
#include "guest_collision.h"   // D10J
#include "eye_clear.h"         // D24W3
#include "duke_shade.h"   // D41AF
#include "jewel_device_rules.h"
#include "crystal_order_rules.h"
#include "unlock_rules.h"
#include "mission_used_rules.h"
#include "mission_drop_rules.h"
#include "opened_lock_rules.h"
#include "lamp_bake.h"
#include "lamp_bake_map.h"
#include "security_monitor.h"
#include "challenge_era.h"   // D18E
#include "console_syntax.h"
#include "prop_lights.h"
#include "drill_pit.h"   // D45
#include "drill_ambience.h"   // D45
#include "stall_log.h"   // D24W1
#include "sound_test_audio.h"   // D45: the disc's sound banks
#include "window_rays.h"   // D57X (club_lights.inc: the nave rule)
#include "sky_borrow.h"
#include "exit_tunnel.h"   // D45A
#include "hog_forecourt.h"   // D45B
#include "vista_camera.h"
#include "game_menu.h"   // D20L: vista_hold
#include "duke_flicker.h"
#include "prop_state.h"
#include "prop_box.h"   // D10J
#include "screen_flash.h"
#include "rumble.h"   // D09C
#include "teleport_pads.h"   // D36P
#include "level_select.h"   // D61 goto: level_travel, level_current
#include "pgxp.h"
#include "gpu.h"
#include "host_osd.h"
#include <algorithm>
#include <array>
#include <set>
#include <future>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <chrono>
#include "audio_trace.h"
#include <map>
#include <string>
#ifdef _WIN32
#include <process.h>
static int ttk_trace_pid() {return _getpid();}
#else
#include <unistd.h>
static int ttk_trace_pid() {return (int)getpid();}
#endif

extern "C" {extern PSX_RL int g_precise_mode,g_ls_mode,g_psx_call_bail;}
extern "C" PSX_RL int g_ttk_hook_mute;
extern "C" PSX_RL uint64_t s_frame_count;
PSX_RL int g_ttk_hook_mute=0;
PSX_RL_COPY(g_ttk_hook_mute)
namespace ttk {
static constexpr uint32_t player=0x800d7198, camera=0x800d6eb0;
// D08AA: the one Modernized walk/run pace. These are the land baselines
// (walk 72/74 ~10.6, run 76/78 ~49.7 units per vblank, measured on three
// saves), in the original's velocity units: position += v*dt/1024 per player
// update. Every water state scales its own motion to them
// (mid-depth wade root, surface strokes, underwater thrust); land itself is
// still the original gait. A global walk/run retune changes these two.
static constexpr double modern_walk_pace=2030.0, modern_run_pace=9520.0;
// Effective dt of a 30 Hz player update: swimming at the pace measures
// v*10.5/1024 per update (the sampled +0xba reads 9..12).
static constexpr double pace_nominal_dt=10.5;
static double modern_pace(bool run) {return run?modern_run_pace:modern_walk_pace;}
static double travel_pace(bool run);   // walk_pace.inc: swimming and the jetpack
// Distance per player update for root-driven states (walk ~21, run ~98).
static double modern_pace_step(bool run) {return modern_pace(run)*pace_nominal_dt/1024.0;}
// Mid-depth wade root per player tick (30 Hz): the 80/81 clip carries ~25
// units (uneven 6..44; 28 measured against land) and is not time-scaled. The gain keeps the clip rhythm
// around the pace step; floor/ceiling keep it within 0.8..1.2 of it.
static constexpr double mid_wade_clip_average=28.0;
// D08AB SWIMMING original: the pre-D08AA band (walk twice the land walk).
static constexpr double mid_wade_run_gain=4.0, mid_wade_run_floor=80.0, mid_wade_run_ceiling=120.0;
static constexpr double mid_wade_walk_gain=2.0, mid_wade_walk_floor=40.0, mid_wade_walk_ceiling=60.0;
struct Guard { uint32_t address, size; const char* digest; };
#include "control_guards.inc"
static PSX_RL uint64_t camera_frame, camera_epoch, ground_frame, ground_epoch;
PSX_RL_COPY(camera_frame) PSX_RL_COPY(camera_epoch) PSX_RL_COPY(ground_frame) PSX_RL_COPY(ground_epoch)
// D07E: a lease stays fresh for one game frame, measured in host input frames
// (one per vblank). The game updates the camera every 3 at its usual 20 fps,
// so the window is the original 4 there; a busy scene (an upgraded energy
// stream runs about 12 fps, 5 vblanks) widens it to the slowest of the last
// camera intervals plus one, up to frame_window_cap. A pause or a scene that
// stops the camera still lapses within the cap.
static constexpr unsigned frame_window_min=4, frame_window_cap=10;
static PSX_RL unsigned camera_intervals[4], camera_interval_next, frame_window=frame_window_min;
PSX_RL_COPY(camera_intervals) PSX_RL_COPY(camera_interval_next) PSX_RL_COPY(frame_window)
static void frame_window_reset() {
    std::fill(std::begin(camera_intervals),std::end(camera_intervals),0u);frame_window=frame_window_min;
}
static void frame_window_note(uint64_t interval) {
    if(!interval || interval>frame_window_cap) {frame_window_reset();return;}
    camera_intervals[camera_interval_next++%4]=unsigned(interval);
    const unsigned slowest=*std::max_element(std::begin(camera_intervals),std::end(camera_intervals));
    frame_window=std::clamp(slowest+1,frame_window_min,frame_window_cap);
}
static bool within_frame(uint64_t now, uint64_t then) {return now>=then && now-then<=frame_window;}
static PSX_RL uint64_t moves, probes, cameras, refusals;
PSX_RL_COPY(moves) PSX_RL_COPY(probes) PSX_RL_COPY(cameras) PSX_RL_COPY(refusals)
static PSX_RL_OBJ Vec2 intent{};
PSX_RL_COPY(intent)
static PSX_RL double gait_length;
PSX_RL_COPY(gait_length)
static PSX_RL uint64_t gait_frame, gait_epoch;
PSX_RL_COPY(gait_frame) PSX_RL_COPY(gait_epoch)
static PSX_RL bool gait_running;
PSX_RL_COPY(gait_running)
static PSX_RL double stride_speed,fall_speed;
PSX_RL_COPY(stride_speed) PSX_RL_COPY(fall_speed)
static PSX_RL uint64_t stride_epoch,landing_until,landing_epoch;
PSX_RL_COPY(stride_epoch) PSX_RL_COPY(landing_until) PSX_RL_COPY(landing_epoch)
static PSX_RL uint32_t walking_sp, probe_return, walking_size;
PSX_RL_COPY(walking_sp) PSX_RL_COPY(probe_return) PSX_RL_COPY(walking_size)
static PSX_RL bool had_movement;
PSX_RL_COPY(had_movement)
static PSX_RL bool flight_valid;
PSX_RL_COPY(flight_valid)
static PSX_RL bool takeoff_valid, takeoff_direction;
PSX_RL_COPY(takeoff_valid) PSX_RL_COPY(takeoff_direction)
static PSX_RL uint64_t takeoff_epoch, takeoff_frame;
PSX_RL_COPY(takeoff_epoch) PSX_RL_COPY(takeoff_frame)
static PSX_RL_OBJ Vec2 takeoff_intent{};
PSX_RL_COPY(takeoff_intent)
static PSX_RL bool takeoff_obstacle;
PSX_RL_COPY(takeoff_obstacle)
static PSX_RL int32_t takeoff_top;
PSX_RL_COPY(takeoff_top)
static PSX_RL unsigned standing_takeoffs, blocked_drifts;
PSX_RL_COPY(standing_takeoffs) PSX_RL_COPY(blocked_drifts)
static PSX_RL bool vertical_steer;
PSX_RL_COPY(vertical_steer)
static PSX_RL uint64_t vertical_epoch;
PSX_RL_COPY(vertical_epoch)
static PSX_RL double vertical_cap;
PSX_RL_COPY(vertical_cap)
static bool takeoff_owned() {
    const auto& f=input_snapshot(Context::Gameplay);
    return takeoff_valid && f.active && takeoff_epoch==f.epoch &&
        f.sequence>=takeoff_frame && f.sequence-takeoff_frame<=60;
}
static PSX_RL uint64_t movement_frame, flight_epoch;
PSX_RL_COPY(movement_frame) PSX_RL_COPY(flight_epoch)
static PSX_RL_OBJ Vec2 flight_intent{};
PSX_RL_COPY(flight_intent)
static PSX_RL uint64_t jumps, speed_changes, selections;
PSX_RL_COPY(jumps) PSX_RL_COPY(speed_changes) PSX_RL_COPY(selections)
static PSX_RL uint32_t weapon_update_sp;
PSX_RL_COPY(weapon_update_sp)
static PSX_RL bool weapon_transition_boost;
PSX_RL_COPY(weapon_transition_boost)
static PSX_RL uint64_t intent_epoch;
PSX_RL_COPY(intent_epoch)
static PSX_RL bool walking;
PSX_RL_COPY(walking)
static PSX_RL bool step_dispatch, short_fall, large_fall, delayed_takeoff, fall_velocity_pending, fall_walking, small_landing;
PSX_RL_COPY(step_dispatch) PSX_RL_COPY(short_fall) PSX_RL_COPY(large_fall) PSX_RL_COPY(delayed_takeoff)
PSX_RL_COPY(fall_velocity_pending) PSX_RL_COPY(fall_walking) PSX_RL_COPY(small_landing)
static PSX_RL uint64_t terrain_epoch;
PSX_RL_COPY(terrain_epoch)
static PSX_RL int32_t delayed_vertical;
PSX_RL_COPY(delayed_vertical)
static PSX_RL unsigned step_drops, run_offs, delayed_jumps, edge_jumps, edge_postpones;
PSX_RL_COPY(step_drops) PSX_RL_COPY(run_offs) PSX_RL_COPY(delayed_jumps) PSX_RL_COPY(edge_jumps)
PSX_RL_COPY(edge_postpones)

static PSX_RL bool orbit_valid;
PSX_RL_COPY(orbit_valid)
static PSX_RL uint32_t orbit_sp;
PSX_RL_COPY(orbit_sp)
static PSX_RL uint64_t looks, orbits, facings, arms, orientations;
PSX_RL_COPY(looks) PSX_RL_COPY(orbits) PSX_RL_COPY(facings) PSX_RL_COPY(arms) PSX_RL_COPY(orientations)
static PSX_RL uint32_t presentation_vector;
PSX_RL_COPY(presentation_vector)
static PSX_RL double yaw,pitch,radius,preferred_radius,distance_seen;
PSX_RL_COPY(yaw) PSX_RL_COPY(pitch) PSX_RL_COPY(radius) PSX_RL_COPY(preferred_radius) PSX_RL_COPY(distance_seen)
// D08AJ6: all the turn a player update has given the view on its own (a ledge
// corner, shimmy.inc), never the player's look. A redraw takes back the part
// that its moment between two updates has not reached yet (frame_replay.cpp).
static PSX_RL double carried_yaw;
PSX_RL_COPY(carried_yaw)
double view_carried_yaw() {return carried_yaw;}
static PSX_RL uint64_t distance_epoch,distance_frame;
PSX_RL_COPY(distance_epoch) PSX_RL_COPY(distance_frame)
// D10: recenter swing, shoulder offset and persisted camera preferences.
static PSX_RL bool recentering,rest_pitch_valid;
PSX_RL_COPY(recentering) PSX_RL_COPY(rest_pitch_valid)
static PSX_RL double rest_pitch,shoulder_offset;
PSX_RL_COPY(rest_pitch) PSX_RL_COPY(shoulder_offset)
static PSX_RL double tight_distance=6144;
PSX_RL_COPY(tight_distance)
static PSX_RL uint64_t tight_hold_until=0;
PSX_RL_COPY(tight_hold_until)
static PSX_RL bool tight_compressed=false;
PSX_RL_COPY(tight_compressed)
static PSX_RL unsigned tight_return_rate=6;
PSX_RL_COPY(tight_return_rate)
static bool tight_camera_enabled() {
    // D10B1: native obstruction handling is the player default. D10B is
    // retained only for explicit developer comparisons.
    static const bool enabled=[] {const char* t=std::getenv("DNTTK_TIGHT_CAMERA");return t && !std::strcmp(t,"1");}();
    return enabled;
}
static PSX_RL uint64_t recenter_seen,recenters;
PSX_RL_COPY(recenter_seen) PSX_RL_COPY(recenters)
// D10F1: the camera update (cameras) whose constraint the orbit last requested.
static PSX_RL uint64_t constraint_update;
PSX_RL_COPY(constraint_update)
// D10E: yaw/pitch remain the gameplay heading; only the camera solver and
// presenter receive these inspection offsets. No player/animation state writes.
struct FreeLook {
    bool active=false,held=false;
    double x=0,y=0,ms=0,eye[3]{};
};
static PSX_RL_OBJ FreeLook free_look;
PSX_RL_COPY(free_look)
static PSX_RL bool free_look_cancelled;
PSX_RL_COPY(free_look_cancelled)
bool free_look_active() {return free_look.active;}
static double inspection_yaw() {return wrap_yaw(yaw+free_look.x);}
static double inspection_pitch() {return clamp_pitch(pitch+free_look.y);}
bool free_look_aim(double* eye,double* forward) {
    if(!free_look.active)return false;
    for(int i=0;i<3;++i)eye[i]=(int32_t)psx_mod_read_word(player+4+4*i)+free_look.eye[i];
    forward[0]=std::sin(yaw)*std::cos(pitch)*4096;
    forward[1]=std::sin(pitch)*4096;
    forward[2]=std::cos(yaw)*std::cos(pitch)*4096;
    return true;
}
// D10C Duke 3D look keys. Look Up / Down turn the pitch while held and ease
// it back to the rest pitch on release; Lock Look Up / Down turn it and leave
// it. Timed on the presenter clock, so late_view draws the same pitch between
// game frames (smooth at high refresh). Pitch grows downward (mouse down).
static PSX_RL int key_hold;                 // pitch direction held: -1 up, 1 down
PSX_RL_COPY(key_hold)
static PSX_RL bool key_lock,key_return;
PSX_RL_COPY(key_lock) PSX_RL_COPY(key_return)
static PSX_RL double key_ms=-1;             // when pitch last caught up with the keys
PSX_RL_COPY(key_ms)
static PSX_RL uint64_t key_looks,key_returns,key_taps,look_press_seen;
PSX_RL_COPY(key_looks) PSX_RL_COPY(key_returns) PSX_RL_COPY(key_taps) PSX_RL_COPY(look_press_seen)
static constexpr double key_look_rate=150*tau/360, key_lock_rate=80*tau/360;
// The V swing's 0.75 per vblank, per second: home in about a third of a second.
static constexpr double key_return_rate=17.26;
static double key_pitch_at(double ms) {
    if(key_ms<0 || (!key_hold && !key_return)) return pitch;
    const double dt=std::clamp((ms-key_ms)/1000,-0.1,0.1);
    if(key_hold) return clamp_pitch(pitch+key_hold*(key_lock?key_lock_rate:key_look_rate)*dt);
    return clamp_pitch(rest_pitch+(pitch-rest_pitch)*std::exp(-key_return_rate*dt));
}
// Brings pitch up to now under the keys held so far, then takes the new keys.
// A look key wins over a lock key; any key stops a V swing; mouse motion
// stops the ease back (as it stops V).
static void key_look(const InputFrame& f,bool mouse) {
    const double now=input_clock_ms();
    pitch=key_pitch_at(now);key_ms=now;
    if(mouse) key_return=false;
    if(key_return && std::abs(pitch-rest_pitch)<0.002) {pitch=clamp_pitch(rest_pitch);key_return=false;++key_returns;}
    const int look=int(f.held[look_down])-int(f.held[look_up]);
    // A Look press released before this update (a tap) still unlocks and
    // eases back, as a held one does on release.
    const bool tapped=f.look_press_total>look_press_seen && !look;
    look_press_seen=f.look_press_total;
    const int lock=int(f.held[lock_look_down])-int(f.held[lock_look_up]);
    if(look || lock) {
        if(!key_hold) ++key_looks;
        key_hold=look?look:lock;key_lock=!look;key_return=false;recentering=false;
    } else {
        if(key_hold && !key_lock || tapped) key_return=true;
        if(tapped) {++key_taps;recentering=false;}
        key_hold=0;
    }
}
// D10D Duke 3D keyboard turning (game.c getinput: PREAMBLETURN 5 build angle
// units per 30 Hz tic until the key has been held TURBOTURNTIME, 1/8 s, then
// NORMALTURN 15, doubled when running). Yaw grows to the right (mouse right).
// Timed on the presenter clock like the look keys, so late_view turns
// smoothly between game frames.
static PSX_RL int turn_hold;                // -1 left, 1 right
PSX_RL_COPY(turn_hold)
static PSX_RL bool turn_running;
PSX_RL_COPY(turn_running)
static PSX_RL double turn_ms=-1,turn_since; // last catch-up; when the key went down
PSX_RL_COPY(turn_ms) PSX_RL_COPY(turn_since)
static PSX_RL uint64_t key_turns;
PSX_RL_COPY(key_turns)
static constexpr double build_tic_rate=30*tau/2048;  // one unit per tic, rad/s
static constexpr double turn_preamble_rate=5*build_tic_rate,turn_normal_rate=15*build_tic_rate,turn_preamble_s=0.125;
// Angle turned after holding a turn key for `held` seconds.
static double turn_angle(double held,bool running) {
    if(held<turn_preamble_s) return turn_preamble_rate*held;
    return turn_preamble_rate*turn_preamble_s+turn_normal_rate*(running?2:1)*(held-turn_preamble_s);
}
static double turn_yaw_at(double ms) {
    if(turn_ms<0 || !turn_hold) return yaw;
    const double from=(turn_ms-turn_since)/1000,dt=std::clamp((ms-turn_ms)/1000,-0.1,0.1);
    return wrap_yaw(yaw+turn_hold*(turn_angle(std::max(from+dt,0.0),turn_running)-turn_angle(from,turn_running)));
}
// Brings yaw up to now under the turn key held so far, then takes the new
// keys. A turn key stops a V swing; the mouse adds on top.
static void key_turn(const InputFrame& f) {
    const double now=input_clock_ms();
    yaw=turn_yaw_at(now);turn_ms=now;
    const int turn=int(f.held[turn_right])-int(f.held[turn_left]);
    if(turn!=turn_hold) {turn_since=now;if(turn)++key_turns;}
    turn_hold=turn;turn_running=input_running();
    if(turn) recentering=false;
}
static PSX_RL double saved_distance=-1,written_distance=-1;
PSX_RL_COPY(saved_distance) PSX_RL_COPY(written_distance)
static constexpr int shoulder_unset=99;
static PSX_RL int written_shoulder=shoulder_unset,seen_shoulder=shoulder_unset,written_view=2,seen_view=2;
PSX_RL_COPY(written_shoulder) PSX_RL_COPY(seen_shoulder) PSX_RL_COPY(written_view) PSX_RL_COPY(seen_view)
static PSX_RL uint64_t camera_pref_changed;
PSX_RL_COPY(camera_pref_changed)
static PSX_RL_OBJ LookAccumulator look;
PSX_RL_COPY(look)
// D11 first-person blend, 0 = third-person orbit, 1 = eye level (first_person.inc).
static PSX_RL double fp_blend;
PSX_RL_COPY(fp_blend)
static PSX_RL uint64_t fp_frame;
PSX_RL_COPY(fp_frame)
// D11: a jump that starts while the eye view is live keeps the camera-only
// lease through its original animations (Space-only jumps have no flight lease).
// D22B: in third person too; the orbit used to drop to the original camera.
static PSX_RL bool jump_camera;
PSX_RL_COPY(jump_camera)
// D17: set in a render replay worker, which has no live lease of its own.
static PSX_RL bool render_override=false, override_lease_cam=false, last_lease_cam=false;
PSX_RL_COPY(render_override) PSX_RL_COPY(override_lease_cam) PSX_RL_COPY(last_lease_cam)
static PSX_RL bool override_body_coverage=false,override_third_camera=false;
PSX_RL_COPY(override_body_coverage) PSX_RL_COPY(override_third_camera)
// Nested uses of the generic list iterator cannot release this actor draw.
// Only the verified outer object-list successor or another actor can end it.
static PSX_RL bool third_body_drawing=false;
PSX_RL_COPY(third_body_drawing)
// Draw-local ownership: reflected Duke is a separate pass, never the primary
// first-person body/viewmodel. Reset at its verified list successor or entry
// to another actor, and when a replay/world snapshot is installed.
static PSX_RL bool mirror_duke_drawing=false;
PSX_RL_COPY(mirror_duke_drawing)
static PSX_RL double override_kick_frame=0;
PSX_RL_COPY(override_kick_frame)
// D12A first-person quick kick (kick.inc).
static bool kick_request(bool queue=false);
static bool tp_kick_request(bool queue);   // D12E1 tp_kick.inc
static bool kick_wait();   // D12H kick.inc
static void tp_kick_camera_offset(double* out);
// D11B: between Duke's actor draw entry and the next object-list step.
static PSX_RL bool duke_drawing,actor_drawing;
PSX_RL_COPY(duke_drawing) PSX_RL_COPY(actor_drawing)
static PSX_RL uint32_t actor_draw_sp; // D36H9: the object loop's sp at the actor entry
PSX_RL_COPY(actor_draw_sp)
static bool jump_animation(unsigned animation) {
    return animation==96 || animation==97 || animation==98 || animation==103 ||
        animation==104 || animation==105 || animation==109;
}
static bool first_person_anchor(const double* forward,double* anchor);
static ActionView swimming_view() {
    ActionView choice=ActionView::First;
    parse_action_view(ttk_live_env("DNTTK_SWIM_VIEW"),choice);
    return choice;
}
static ActionView jetpack_view() {
    ActionView choice=ActionView::First;
    parse_action_view(ttk_live_env("DNTTK_JETPACK_VIEW"),choice);
    return choice;
}
static ActionView push_view() {
    ActionView choice=ActionView::First;
    parse_action_view(ttk_live_env("DNTTK_PUSH_VIEW"),choice);
    return choice;
}
static ActionView ladder_view() {
    ActionView choice=ActionView::First;
    parse_action_view(ttk_live_env("DNTTK_LADDER_VIEW"),choice);
    return choice;
}
static ActionView wall_view() {
    ActionView value=ActionView::First;
    parse_action_view(ttk_live_env("DNTTK_WALL_VIEW"),value);return value;
}
static ActionView overhead_view() {
    ActionView choice=ActionView::First;
    parse_action_view(ttk_live_env("DNTTK_OVERHEAD_VIEW"),choice);
    return choice;
}
static ActionView mantle_view() {
    ActionView choice=ActionView::First;
    parse_action_view(ttk_live_env("DNTTK_MANTLE_VIEW"),choice);
    return choice;
}
static ActionView pole_view() {
    ActionView choice=ActionView::First;
    parse_action_view(ttk_live_env("DNTTK_POLE_VIEW"),choice);
    return choice;
}
static bool independent_camera() {
    if(!input_modern_controls())return false;
    const char* mode=ttk_live_env("DNTTK_CAMERA_MODE");
    return !mode || !std::strcmp(mode,"independent");
}
static double sensitivity() {
    const char* text=ttk_live_env("DNTTK_MOUSE_SENSITIVITY");
    char* end=nullptr; double value=text?std::strtod(text,&end):0.12;
    if (!std::isfinite(value) || value<0.01 || value>2 || (text && (!end || *end))) value=0.12;
    return value*tau/360;
}
double input_look_radians_per_count() {return sensitivity();}   // D70A: the map turns from the same look
static bool teleport_portal_look();   // D36P (teleport.inc)
// D10I: the modern third-person follow (clear_lens.inc) and how far above the
// native look target the crosshair's point sits (Duke centered below it).
static PSX_RL double camera_raise;
PSX_RL_COPY(camera_raise)
static void third_person_near_fade(CPUState* cpu);   // D10J
static bool camera_follow_modern() {
    static const bool on=[] {const char* t=std::getenv("DNTTK_CAMERA_FOLLOW");return !t || std::strcmp(t,"original");}();
    return on;
}
static double mantle_flow_look(double y);   // mantle_flow.inc
static bool pivot(double* xyz) {
    if (psx_mod_read_word(camera+0x50)!=player+0x7bc ||
        (psx_mod_read_word(camera+0x4c)!=player+0x7bc && !teleport_portal_look())) return false;
    for (int i=0;i<3;++i) xyz[i]=(int32_t)psx_mod_read_word(player+0x7bc+4*i);
    xyz[1]=mantle_flow_look(xyz[1]);   // D08AH9
    // Original normal-camera target offset. The D10 shoulder offset is applied
    // to the camera position in orbit_constraint, never to this look target.
    xyz[1]+=(int32_t)psx_mod_read_word(camera+0x88)-camera_raise;
    return true;
}
// D10 persistence. The launcher owns the profile; the runtime only reports the
// last Alt-wheel distance and shoulder side through a small side file it names.
static double camera_saved_distance() {
    const char* text=std::getenv("DNTTK_CAMERA_DISTANCE");
    char* end=nullptr;double value=text?std::strtod(text,&end):0;
    if(!text || !end || *end || !std::isfinite(value) || value<768 || value>6144)return 0;
    return value;
}
static void camera_persist(uint64_t sequence,int shoulder,int view) {
    const char* path=std::getenv("DNTTK_CAMERA_STATE_FILE");
    if(!path || !*path)return;
    if(written_distance<0)written_distance=camera_saved_distance();
    if(written_shoulder==shoulder_unset) written_shoulder=input_shoulder_value(std::getenv("DNTTK_CAMERA_SHOULDER"));
    if(written_view==2) {
        const char* text=std::getenv("DNTTK_CAMERA_VIEW");
        written_view=text && !std::strcmp(text,"first");
    }
    const double distance=saved_distance>0?saved_distance:0;
    if(distance==written_distance && shoulder==written_shoulder && view==written_view)return;
    // Half a second after the last change: one write per adjustment, not per notch.
    if(sequence<camera_pref_changed+30)return;
    std::string temporary=std::string(path)+".tmp";
    PsxStallPart part(PSX_STALL_FILE);
    if(FILE* file=std::fopen(temporary.c_str(),"w")) {
        const bool ok=std::fprintf(file,"{\"camera_distance\": %.0f, \"shoulder\": \"%s\", \"view\": \"%s\"}\n",distance,
                                   input_shoulder_name(shoulder),view?"first":"third")>0;
        if(std::fclose(file)==0 && ok && psx_replace_file(temporary.c_str(),path)==0) {
            written_distance=distance;written_shoulder=shoulder;written_view=view;return;
        }
    }
    std::remove(temporary.c_str());
    // Do not retry every frame after a failure; the next change tries again.
    written_distance=distance;written_shoulder=shoulder;written_view=view;
    std::fprintf(stderr,"[TTK camera] could not save camera preferences to %s\n",path);
}
// D19G: CAMERA DISTANCE confirmed in the menu, as an Alt-wheel change would
// set it (0: the original boom, read from the camera as orbit_begin does).
double camera_distance_setting() {return saved_distance<0?camera_saved_distance():saved_distance;}
void camera_set_distance(double distance) {
    saved_distance=distance>0?std::clamp(distance,768.0,6144.0):0;
    if(saved_distance>0) preferred_radius=saved_distance;
    else {
        double ox=(int32_t)psx_mod_read_word(camera+0x94);
        double oy=(int32_t)psx_mod_read_word(camera+0x98)-(int32_t)psx_mod_read_word(camera+0x88);
        double oz=(int32_t)psx_mod_read_word(camera+0x9c);
        const double desired=std::sqrt(ox*ox+oy*oy+oz*oz);
        preferred_radius=desired>=256 && desired<=8192 ? std::clamp(desired,768.0,6144.0) : 0;
    }
    camera_pref_changed=input_host_frame();
}
// Native damage 0x800a43c4 sets bit 0x20000 and +0x214=3000;
// 0x8004157c drains that timer and clears freeze/ice shading on thaw.
// Read-only presentation predicate, never an input or gameplay lease.
static bool frozen_eye_state() {
    return (psx_mod_read_word(player)&0x20002u)==0x20000u &&
        (int32_t)psx_mod_read_word(player+0x214)>0 &&
        (int16_t)psx_mod_read_half(player+0x32)>0;
}
// D42: Duke dying (player word 0 bit 1, no health) with the first-person view
// selected, one player. Read-only presentation predicate: the eye follows the
// body to the floor; it never authorizes movement, aim or fire.
static bool death_eye_state() {
    return input_modernized() && input_snapshot(Context::Gameplay).first_person &&
        psx_mod_read_word(0x800c27bc)==1 && (psx_mod_read_word(player)&2) &&
        (int16_t)psx_mod_read_half(player+0x32)<=0;
}
// D42: EDuke32's first-person death view, re-implemented from its behavior
// (clean room; documentation/373-d42-death-scene.md). Look input stops (late
// redraws too), the view levels out, the eye rides the body (over its root)
// and drops as Duke 3D's does: from 36 to 20 of the 38 units of standing eye
// height, falling under sprite gravity (176 per tic squared over 4096 units,
// 30 tics a second: about 0.23 s), and the screen rolls to a random angle
// (Duke 3D's dead_flag plus a map-height term: any angle), turning another
// 32 / 2048 of a turn as the body falls. Presentation only.
// While dead the view also turns toward the killer, half the remaining angle
// per tic (Duke 3D's wackedbyactor): the source object of the last hit
// (Duke's damage handler, stack +0x10; damage_flash.inc), if it was not Duke
// and is still the same object (its type id +0x2c).
// D08G9: after a dnkroz revive the roll unwinds, half per tic (Duke 3D's
// rotscrnang -= rotscrnang >> 1 once alive); CONTINUE and restarts reset it.
struct DeathView {bool active=false,revived=false;double start_ms=0,roll0=0,turn_ms=0,unwind=0,unwind_ms=0;uint32_t killer=0;uint16_t killer_id=0;};
static PSX_RL_OBJ DeathView death_view;
PSX_RL_COPY(death_view)
static PSX_RL uint32_t last_hit_source;
PSX_RL_COPY(last_hit_source)
static PSX_RL double last_hit_ms;
PSX_RL_COPY(last_hit_ms)
static constexpr double death_standing_eye=294; // the upright eye above the root (swim, climb)
static double death_fall_fraction() {
    const double tics=std::max(0.0,(input_clock_ms()-death_view.start_ms)*30/1000);
    return std::min(1.0,176*tics*(tics+1)/2/4096);
}
static double death_eye_height() {return death_standing_eye*(36-16*death_fall_fraction())/38;}
static double death_roll() {
    if(death_view.active) return death_view.roll0+death_fall_fraction()*32*tau/2048;
    return death_view.unwind*std::pow(0.5,std::max(0.0,input_clock_ms()-death_view.unwind_ms)*30/1000);
}
void death_view_revive() {death_view.revived=true;}
static void death_view_update() {
    if(!death_eye_state()) {
        if(death_view.active) {
            death_view.unwind=death_view.revived ? wrap_yaw(death_roll()) : 0;death_view.unwind_ms=input_clock_ms();
        } else if(death_view.unwind && std::abs(death_roll())<0.001) death_view.unwind=0;
        death_view.active=death_view.revived=false;return;
    }
    if(death_view.active) return;
    death_view.active=true;death_view.start_ms=death_view.turn_ms=input_clock_ms();
    const uint32_t seed=(uint32_t)SDL_GetPerformanceCounter()*2654435761u;
    death_view.roll0=(seed>>21)*tau/2048;
    death_view.killer=0;
    if(last_hit_source && last_hit_source!=player && death_view.start_ms-last_hit_ms<2000) {
        death_view.killer=last_hit_source;death_view.killer_id=psx_mod_read_half(last_hit_source+0x2c);
    }
}
static void death_view_turn() {
    const double now=input_clock_ms(),dt=std::clamp(now-death_view.turn_ms,0.0,200.0);
    death_view.turn_ms=now;
    const uint32_t k=death_view.killer;
    if(!k || psx_mod_read_half(k+0x2c)!=death_view.killer_id) return;
    const double dx=(int32_t)psx_mod_read_word(k+4)-(int32_t)psx_mod_read_word(player+4);
    const double dz=(int32_t)psx_mod_read_word(k+12)-(int32_t)psx_mod_read_word(player+12);
    if(std::hypot(dx,dz)<1) return;
    yaw=wrap_yaw(yaw+wrap_yaw(std::atan2(dx,dz)-yaw)*(1-std::pow(0.5,dt*30/1000)));
}
static bool climb_state_early();
static void orbit_begin(uint32_t sp) {
    const auto& f=input_snapshot(Context::Gameplay);
    death_view_update();
    double target[3];
    if (!independent_camera() || !pivot(target)) {free_look={};orbit_valid=false;look.reset();return;}
    // A slow original game update is not a camera ownership transition.
    // The dancers legitimately take five guest fields; the old four-field
    // timeout reseeded from an older camera and discarded accumulated mouse
    // motion. Loads and an explicit camera ownership release already
    // invalidate orbit_valid. Preserve the look across variable game cadence.
    if (!orbit_valid) {
        free_look={};
        if(std::getenv("DNTTK_CAMERA_RESEED_TRACE"))
            std::fprintf(stderr,"[camera reseed] gap=%llu valid=%d epoch=%llu/%llu yaw=%.6f field=%llu\n",
                (unsigned long long)(f.sequence-camera_frame),orbit_valid?1:0,
                (unsigned long long)camera_epoch,(unsigned long long)f.epoch,yaw,
                (unsigned long long)f.sequence);
        double x=target[0]-(int32_t)psx_mod_read_word(camera+0x64);
        double y=target[1]-(int32_t)psx_mod_read_word(camera+0x68);
        double z=target[2]-(int32_t)psx_mod_read_word(camera+0x6c);
        // The solved camera distance may be shortened by a wall, death or a
        // transition. It is never a replacement for our established follow boom.
        if(radius<256 || radius>8192) {
            // 28e1c builds the original unconstrained boom from this local offset.
            double ox=(int32_t)psx_mod_read_word(camera+0x94);
            double oy=(int32_t)psx_mod_read_word(camera+0x98)-(int32_t)psx_mod_read_word(camera+0x88);
            double oz=(int32_t)psx_mod_read_word(camera+0x9c);
            double desired=std::sqrt(ox*ox+oy*oy+oz*oz);
            radius=(psx_mod_read_word(camera+0x80)&1) && desired>=256 && desired<=8192
                ? desired : std::sqrt(x*x+y*y+z*z);
        }
        if (radius<256 || radius>8192) {orbit_valid=false;look.reset();return;}
        // Collision can put the boom to one side of the requested view. On
        // capture/state recovery seed from the visible orientation, not the boom.
        double fx=(int16_t)psx_mod_read_half(camera+12);
        double fy=(int16_t)psx_mod_read_half(camera+14);
        double fz=(int16_t)psx_mod_read_half(camera+16);
        yaw=std::atan2(fx,fz);pitch=clamp_pitch(std::atan2(fy,std::hypot(fx,fz)));
        look.reset();orbit_valid=true;recentering=false;
        key_hold=0;key_return=false;key_ms=-1;
        turn_hold=0;turn_ms=-1;
    }
    // Input epochs discard deltas, never the selected camera orientation.
    // Loads and unauthenticated/scripted camera transitions invalidate the
    // orbit separately. A console/menu/focus boundary only stops input.
    if(camera_epoch!=f.epoch || !f.active) {
        free_look={};
        look.reset();recentering=false;key_hold=0;key_return=false;key_ms=-1;
        turn_hold=0;turn_ms=-1;
    }
    // The first seed is the original follow view; recenter returns to its pitch.
    if(!rest_pitch_valid){rest_pitch=pitch;rest_pitch_valid=true;}
    if(preferred_radius==0) {
        if(saved_distance<0)saved_distance=camera_saved_distance();
        // A saved Alt-wheel preference starts in place, without a zoom on entry.
        if(saved_distance>0)radius=preferred_radius=saved_distance;
        else preferred_radius=std::clamp(radius,768.0,6144.0);
    }
    if(distance_epoch!=f.epoch) {distance_epoch=f.epoch;distance_seen=0;recenter_seen=0;look_press_seen=0;distance_frame=f.sequence;}
    if(f.active && f.distance_total!=distance_seen) {
        preferred_radius=std::clamp(preferred_radius-192.0*(f.distance_total-distance_seen),768.0,6144.0);
        saved_distance=preferred_radius;camera_pref_changed=f.sequence;
    }
    distance_seen=f.distance_total;
    const unsigned ticks=unsigned(std::min<uint64_t>(f.sequence-distance_frame,4));
    const double blend=1-std::pow(0.75,ticks);
    if(ticks) {
        tight_return_rate=(unsigned)std::clamp(std::lround(1.0/(1.0-std::exp(-ticks/(60.0*0.18)))),2l,12l);
        // Host vblank sequence, once per update; no collision feedback into preference.
        radius+=(preferred_radius-radius)*blend;distance_frame=f.sequence;
        // Shoulder side eases across; 0.22 of the boom, bounded for close/far.
        // D08J3: climbs center the view whatever the shoulder setting; the
        // preference itself is untouched and returns when the climb ends.
        const int shoulder=climb_state_early() || f.shoulder==camera_classic?0:f.shoulder;
        const double clearance=tight_camera_enabled() && fp_blend==0 ? camera_smoothstep(0.25,0.9,tight_distance/std::max(radius,1.0)) : 1.0;
        const double side=shoulder*std::clamp(0.22*radius,192.0,640.0)*clearance;
        shoulder_offset+=(side-shoulder_offset)*blend;
    }
    auto delta=look.consume(f.epoch,f.total_x,f.total_y);
    const bool frozen=frozen_eye_state() || death_eye_state(); // D42: no look while dead
    if(frozen) {
        delta={};recentering=false;key_hold=0;key_return=false;key_ms=-1;
        turn_hold=0;turn_ms=-1;
    }
    // D42: dead, the view levels out at once (Duke 3D's horizon 100, eased
    // over a tic or two).
    if(death_view.active && ticks) pitch*=std::pow(0.25,ticks);
    if(death_view.active) death_view_turn();
    // Bounded to ordinary grounded locomotion. Attached traversal, flight,
    // swimming, first person and ownership boundaries discard inspection.
    const bool inspect_ok=f.active && !f.first_person && fp_blend==0 && !frozen &&
        locomotion_input_ready() && psx_mod_read_byte(player+0x22c)==0 &&
        !f.held[original_aim] && camera_epoch==f.epoch;
    if(!inspect_ok) free_look={};
    if(!inspect_ok || !f.held[camera_free_look])free_look_cancelled=false;
    if(free_look.active && f.recenter_total>recenter_seen)free_look_cancelled=true;
    if(inspect_ok && !free_look_cancelled && f.held[camera_free_look] && !free_look.active) {
        free_look.active=true;
        for(int i=0;i<3;++i)free_look.eye[i]=(int32_t)psx_mod_read_word(camera+0x14+4*i)-(int32_t)psx_mod_read_word(player+4+4*i);
    }
    if(free_look.active) {
        free_look.held=f.held[camera_free_look] && !free_look_cancelled;
        recentering=false;
        if(free_look.held) {
            key_hold=0;key_return=false;key_ms=-1;turn_hold=0;turn_ms=-1;
            const char* inv=ttk_live_env("DNTTK_MOUSE_INVERT_Y");
            free_look.x=wrap_yaw(free_look.x+delta.x*sensitivity());
            free_look.y=clamp_pitch(pitch+free_look.y+delta.z*sensitivity()*(inv && !std::strcmp(inv,"1")?-1:1))-pitch;
            delta={};
        } else {
            // Release restores steering immediately. Only the residual visual
            // offset decays; new mouse input must never replenish that offset
            // or postpone the return while the player is trying to steer.
            const double decay=std::exp(-12.0*ticks/60.0);
            free_look.x*=decay;free_look.y*=decay;
            if(std::abs(free_look.x)<0.001 && std::abs(free_look.y)<0.001)free_look={};
        }
        free_look.ms=input_clock_ms();
    }
    if(!free_look.active && f.active && !frozen && f.recenter_total>recenter_seen) recentering=true;
    recenter_seen=f.recenter_total;
    // Mouse movement always wins over a swing in progress.
    if(delta.x || delta.z) recentering=false;
    if(recentering && ticks) {
        // Game yaw: +Z=0, +X=1024. Behind Duke means looking along his heading.
        const double heading=(psx_mod_read_half(player+0x1c)&4095)*tau/4096;
        const double dy=wrap_yaw(heading-yaw),dp=rest_pitch-pitch;
        yaw=wrap_yaw(yaw+dy*blend);pitch=clamp_pitch(pitch+dp*blend);
        if(std::abs(dy)<0.005 && std::abs(dp)<0.005) {yaw=wrap_yaw(heading);pitch=clamp_pitch(rest_pitch);recentering=false;}
        if(!recentering)++recenters;
    }
    if(f.active && !frozen && !free_look.held) {key_look(f,delta.x || delta.z);key_turn(f);}
    const char* inverted=ttk_live_env("DNTTK_MOUSE_INVERT_Y");
    {
        static const bool lat_trace=std::getenv("DNTTK_LAT_TRACE")!=nullptr;
        if(lat_trace && std::abs(delta.x)>=100)
            std::fprintf(stderr,"[lat] yaw %.2f dx %.0f seq %llu\n",input_clock_ms(),delta.x,(unsigned long long)f.sequence);
    }
    yaw=wrap_yaw(yaw+delta.x*sensitivity());
    pitch=clamp_pitch(pitch+delta.z*sensitivity()*(inverted && !std::strcmp(inverted,"1")?-1:1));
    if (delta.x || delta.z) ++looks;
    if(f.shoulder!=seen_shoulder){seen_shoulder=f.shoulder;camera_pref_changed=f.sequence;}
    if(int(f.first_person)!=seen_view){seen_view=f.first_person;camera_pref_changed=f.sequence;}
    camera_persist(f.sequence,f.shoulder,f.first_person);
    orbit_sp=sp;
}
static void view_matrix(uint32_t destination) {
    double sy=std::sin(inspection_yaw()),cy=std::cos(inspection_yaw()),sp=std::sin(inspection_pitch()),cp=std::cos(inspection_pitch());
    double matrix[]={cy,0,-sy,-sy*sp,cp,-cy*sp,sy*cp,sp,cy*cp};
    // D42: the death view's screen roll turns the right and down rows about
    // the forward row (the eye view only).
    if((death_view.active || death_view.unwind) && fp_blend>0) {
        const double r=death_roll()*fp_blend,cr=std::cos(r),sr=std::sin(r);
        for(int i=0;i<3;++i) {
            const double right=matrix[i],down=matrix[3+i];
            matrix[i]=cr*right+sr*down;matrix[3+i]=-sr*right+cr*down;
        }
    }
    for(int i=0;i<9;++i) psx_mod_write_half(destination+2*i,(int16_t)std::lround(matrix[i]*4096));
    {
        static const bool lat_trace=std::getenv("DNTTK_LAT_TRACE")!=nullptr;
        static double traced=1e9;
        if(lat_trace && std::abs(wrap_yaw(inspection_yaw()-traced))>0.2)
            std::fprintf(stderr,"[lat] viewm %.2f dest %08x\n",input_clock_ms(),destination);
        traced=inspection_yaw();
    }
}
// D36H9: requested eye delta (world) of a fully blended first-person
// mantle/hang eye, for first_person_unsolved_eye after the native solve.
static PSX_RL bool hang_eye_request;
PSX_RL_COPY(hang_eye_request)
static PSX_RL double hang_eye_delta[3];
PSX_RL_COPY(hang_eye_delta)
static bool hang_eye_owner();
static bool unsolved_eye_owner();
static void orbit_constraint(uint32_t delta) {
    double target[3]; if (!pivot(target)) {orbit_valid=false;return;}
    double sy=std::sin(inspection_yaw()),cy=std::cos(inspection_yaw()),sp=std::sin(inspection_pitch()),cp=std::cos(inspection_pitch());
    double forward[]={sy*cp,sp,cy*cp};
    // World-to-view rows: right, down, forward. Set before all original
    // constraint queries, final camera position, room and height calculations.
    view_matrix(camera);
    double eye[3],punch[3];
    const bool eye_view=fp_blend>0 && first_person_anchor(forward,eye);
    tp_kick_camera_offset(punch);
    for(int i=0;i<3;++i) {
        int32_t current=psx_mod_read_word(camera+0x64+4*i);
        // Shoulder moves the eye along the view's right row; the look target and
        // the original constraint/collision solve are unchanged.
        const double right[]={cy,0,-sy};
        double orbit=target[i]-forward[i]*radius+right[i]*shoulder_offset;
        // D11: blend the requested anchor toward the eye; collision still solves it.
        if(eye_view) orbit+=(eye[i]-orbit)*fp_blend;
        orbit+=punch[i];   // D12E1: the third-person kick's camera punch
        int32_t desired=std::lround(orbit);
        psx_mod_write_word(delta+4*i,desired-current);
        hang_eye_delta[i]=desired-current;
    }
    hang_eye_request=eye_view && unsolved_eye_owner();
    constraint_update=cameras;
    ++orbits;
}
#include "apartment_secret.inc"
// Runtime RAM image and RAM-code generation (memory.c). The plugin is linked
// into the runtime; the native tests define both beside their RAM mock.
extern "C" PSX_RL uint8_t *g_psx_ram;
extern "C" PSX_RL uint32_t g_dirty_ram_code_gen;
static PSX_RL uint64_t identity_calls, identity_checks, identity_ns;
PSX_RL_COPY(identity_calls) PSX_RL_COPY(identity_checks) PSX_RL_COPY(identity_ns)
static constexpr uint32_t level_base=0x800ca968;
static constexpr size_t level_count=sizeof level_overlays/sizeof level_overlays[0];
// D22A: the authenticated level overlay of the last identity verdict (its
// LEVELxx tag), or 0 when the verdict failed.
static thread_local uint32_t identity_tag;
static int level_index(uint32_t tag) {
    for(size_t i=0;i<level_count;++i)if(level_overlays[i].tag==tag)return int(i);
    return -1;
}
// Only LEVEL00 carries the Modernized apartment pair.
static uint32_t (*level_reader(uint32_t tag))(uint32_t) {
    return tag==3?apartment_identity_word:psx_mod_read_word;
}
static uint32_t grounded_water_identity_word(uint32_t address);
static bool identity() {
    static thread_local std::array<std::vector<uint32_t>,sizeof guards/sizeof guards[0]> expected;
    static thread_local std::array<std::vector<uint32_t>,sizeof state_guards/sizeof state_guards[0]> state_expected;
    static thread_local std::array<std::vector<uint32_t>,1> level_expected[level_count];
    static thread_local IdentityMemo memo;
    static thread_local uint32_t memo_tag;
    ++identity_calls;
    const uint64_t frame=input_host_frame();
    if(!memo.valid(frame,g_dirty_ram_code_gen)) {
        const auto t0=std::chrono::steady_clock::now();
        const uint32_t tag=psx_mod_read_word(level_base);
        const int level=level_index(tag);
        const bool ok=level>=0 && code_identity(guards,expected,grounded_water_identity_word,g_psx_ram) &&
            masked_identity(state_guards,state_expected) &&
            code_identity(level_overlays[level].body,level_expected[level],level_reader(tag),g_psx_ram);
        memo.set(frame,g_dirty_ram_code_gen,ok);memo_tag=ok?tag:0;
        identity_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count();
        ++identity_checks;
    }
    identity_tag=memo_tag;
    if(!memo.ok)++refusals;
    // Name the guard that broke, once per transition, so a lost lease in a
    // playtest log says which original code changed.
    static PSX_RL bool reported;
    if(!memo.ok && !reported) {
        uint32_t address=0,live=0,want=0;
        const uint32_t tag=psx_mod_read_word(level_base);
        const int level=level_index(tag);
        const int index=code_identity_mismatch(guards,expected,address,live,want);
        const int state=index<0?masked_identity_mismatch(state_guards,state_expected,address,live,want):-1;
        if(index>=0)
            std::fprintf(stderr,"[TTK identity] guard %d (0x%08x, %u bytes) changed at 0x%08x: 0x%08x, expected 0x%08x\n",
                index,guards[index].address,guards[index].size,address,live,want);
        else if(state>=0)
            std::fprintf(stderr,"[TTK identity] state table 0x%08x (%u bytes, mask 0x%08x) changed at 0x%08x: 0x%08x, expected 0x%08x\n",
                state_guards[state].address,state_guards[state].size,state_guards[state].mask,address,live,want);
        else if(level<0)
            std::fprintf(stderr,"[TTK identity] level overlay tag 0x%08x at 0x%08x is not an authenticated level\n",tag,level_base);
        else {
            code_identity_mismatch(level_overlays[level].body,level_expected[level],address,live,want,level_reader(tag));
            std::fprintf(stderr,"[TTK identity] level %u overlay changed at 0x%08x: 0x%08x, expected 0x%08x\n",
                tag,address,live,want);
        }
        reported=true;
    }
    if(memo.ok)reported=false;
    return memo.ok;
}
// LEVEL00-only conveniences (the apartment) require that exact overlay.
static bool first_map() { return identity() && identity_tag==3; }
static bool gameplay_context() {
    // 1bb84 dispatches mode 0 frontend/attract, mode 1 game. 268a0
    // suspends player updates for inventory/pause. A demo player is not input ownership.
    return psx_mod_read_half(0x800bcbb0)==1 && !psx_mod_read_half(0x800be568) &&
        !psx_mod_read_half(0x800d2540);
}
// D19AM: the level as it is lit and drawn in play (lamps, the bake, dynamic
// lights): in play, and behind the title while a title vista shows a level.
static bool world_lit_context() {
    return gameplay_context() || (psx_mod_read_half(0x800bcbb0)==0 && title_vista_live());
}
static PSX_RL const char* last_refusal="";
PSX_RL_COPY(last_refusal)
const char* lease_refusal_reason() { return last_refusal; }
static void lease_refuse_trace(const char* why, bool ident) {
    last_refusal=why;
    char now[96];
    unsigned animation=psx_mod_read_half(player+0x60);
    unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    uint32_t flags=psx_mod_read_word(player+0x224);
    uint32_t owner=psx_mod_read_word(camera+0xa4);
    std::snprintf(now,sizeof now,"%s a=%u %u/%u f=%08x cam=%08x id=%d ctx=%d",
        why,animation,mode,previous,flags,owner,ident?1:0,gameplay_context()?1:0);
    static char last[96];
    if(!std::strcmp(now,last))return;
    std::snprintf(last,sizeof last,"%s",now);
    // D11E1: the rest of state()'s presentation inputs, so a refusal names its cause.
    std::fprintf(stderr,"[TTK lease] inactive (%s) anim=%u state=%u/%u flags=%08x cam=%08x ident=%d ctx=%d word=%08x back=%d room=%u plane=%08x y=%d mask=%08x\n",
        why,animation,mode,previous,flags,owner,ident?1:0,gameplay_context()?1:0,psx_mod_read_word(player),
        psx_mod_read_word(player+0x7d4)==camera?1:0,psx_mod_read_byte(player+0x2e),psx_mod_read_word(player+0x834),
        (int32_t)psx_mod_read_word(player+8),psx_mod_read_word(player+0x20c));
}
static bool water_present_early() {
    return psx_mod_read_word(player+0x834)!=0x40000000u;
}
static bool water_submerged_early() {
    if(!water_present_early())return false;
    return (int32_t)psx_mod_read_word(player+8)>(int32_t)psx_mod_read_word(player+0x834);
}
static bool in_water_early() {
    return water_submerged_early() ||
        (water_present_early() && psx_mod_read_word(player+0x20c)!=0);
}
// Waist-deep / mid water is original land gait (8005201c early-outs below 0x281
// and swim states 4/5). Treat it as solid-ground locomotion, not a swim path.
static bool shallow_land_water_early() {
    if(!in_water_early())return false;
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    if(mode==4 || mode==5)return false;
    const int32_t depth=(int32_t)psx_mod_read_word(player+0x1c8)-
        (int32_t)psx_mod_read_word(player+0x834);
    return depth<0x281;
}
// D11E1: the native swim states themselves (800455bc: mode 4 surface 122-126,
// mode 5 underwater 127-133; nothing else selects them). Their water plane
// +0x834 is a per-room query (0x8005b85c, stored at 0x80048128, 0x80051ca8
// and 0x80056008 from Duke's room byte +0x2e and root). When it finds no
// water polygon for that room the plane reads 0x40000000 while the native
// swim continues: level 6 moat playtest 2026-11-19, about 5 s of 127/128 at
// 5/5 refused as unsupported-camera, first person dropping to the orbit.
// Presentation only (camera and eye) follows the native swim state through
// such a lapse; movement, aim and capture keep their own water checks.
// A lapse is one episode until 30 host frames pass without one; the log names
// each episode once (at most every 2 s), the counters keep every check.
static PSX_RL uint64_t swim_plane_lapses, swim_plane_lapse_checks, swim_plane_lapse_frame, swim_plane_lapse_logged;
PSX_RL_COPY(swim_plane_lapses) PSX_RL_COPY(swim_plane_lapse_checks) PSX_RL_COPY(swim_plane_lapse_frame)
PSX_RL_COPY(swim_plane_lapse_logged)
static bool native_swim_pose_early() {
    const unsigned mode=psx_mod_read_byte(player+0x22c), a=psx_mod_read_half(player+0x60);
    return (mode==4 || mode==5) && a>=122 && a<=133;
}
static bool swim_presentation_early() {
    const bool water=in_water_early();
    const bool lapse=!water && native_swim_pose_early();
    if(lapse) {
        ++swim_plane_lapse_checks;
        const uint64_t frame=input_host_frame();
        if(!swim_plane_lapse_frame || frame>swim_plane_lapse_frame+30) {
            ++swim_plane_lapses;
            if(!swim_plane_lapse_logged || frame>swim_plane_lapse_logged+120) {
                swim_plane_lapse_logged=frame;
                std::fprintf(stderr,"[TTK swim] water plane lapsed under the native swim (episode %llu: anim=%u state=%u/%u room=%u plane=%08x y=%d mask=%08x): view kept\n",
                    (unsigned long long)swim_plane_lapses,psx_mod_read_half(player+0x60),psx_mod_read_byte(player+0x22c),psx_mod_read_byte(player+0x22d),
                    psx_mod_read_byte(player+0x2e),psx_mod_read_word(player+0x834),(int32_t)psx_mod_read_word(player+8),psx_mod_read_word(player+0x20c));
            }
        }
        swim_plane_lapse_frame=frame;
    }
    return water || lapse;
}
// D08AC: land mechanics in grounded water belong to SWIMMING MODERN.
// ORIGINAL retains its accepted wade pace, jump boosts and ledge assistance.
static bool grounded_water_modern() {
    const char* option=ttk_live_env("DNTTK_SWIMMING");
    return input_modernized() && (!option || std::strcmp(option,"original")) &&
        shallow_land_water_early();
}
static bool land_gait_anim(unsigned animation) {
    return animation==63 || (animation>=72 && animation<=79) ||
        (animation>=178 && animation<=184);
}
// D22B: the original's own directional gait, selected by its idle dispatcher
// (0x8004c1dc..0x8004c2d4) and strafe pads: 82/83 walk and 84/85 run
// backward, 88-91 strafe (86/87 and 92/93 in mid water). Modernized never
// asks for them, but a pad held as an original move ends (a fall, roll or
// slide bridge) starts them; the lease then takes over at once instead of
// leaving the original controls in charge.
static bool original_step_anim(unsigned animation) {
    return (animation>=82 && animation<=85) || (animation>=88 && animation<=91);
}
// Landing poses: 94/95 and the heavier 106 (BLOOD BATHS, after a fall).
static bool landing_pose_anim(unsigned animation) { return animation==94 || animation==95 || animation==106; }
static bool wade_land_anim(unsigned animation) {
    return land_gait_anim(animation) || animation==70 || animation==71 ||
        animation==94 || animation==95;
}
// D08Q: original jetpack flight. 8004aaf8 enters mode 10 / anim 163 on Square
// with the jetpack on (+0x358 & 3) and fuel; 8004ade0 owns thrust, fuel and
// the hover lock (+0x224 & 0x08000000). Anims 163..170 are its poses.
static bool jetpack_anim(unsigned animation) { return animation>=163 && animation<=170; }
static bool jetpack_flying_early() {
    return psx_mod_read_byte(player+0x22c)==10 && jetpack_anim(psx_mod_read_half(player+0x60)) &&
        (psx_mod_read_half(player+0x358)&3)==3;
}
// D08Q16: two Modernized jetpack schemes (DNTTK_JETPACK), read live so OPTIONS >
// GAMEPLAY > JETPACK acts at once, in flight too. EDuke32 is the default (and
// what the former "modern" value means); classic keeps the modern flight
// controls over the original burst physics (D08R, jetpack.inc).
static bool jetpack_classic() {
    const char* v=ttk_live_env("DNTTK_JETPACK");
    return v && !std::strcmp(v,"classic");
}
static bool jet_instant_toggle(CPUState* cpu);
// After the jetpack cuts out in the air (fuel, J) the original falls with 108
// in mode 9; keep the mouse camera through that fall until the landing.
static PSX_RL bool jet_fall_grace;
PSX_RL_COPY(jet_fall_grace)
// D08AH2: the fall after an EDUKE32 jetpack cut-out steers (DNTTK_JETPACK_FALL
// =steer, read live). Unset or any other value: the straight drop.
static bool jet_fall_steer() {
    const char* v=ttk_live_env("DNTTK_JETPACK_FALL");
    return v && !std::strcmp(v,"steer") && input_modernized() && !jetpack_classic();
}
// That fall is an owned flight like a run-off: E reaches, C and landings work.
static bool jet_fall_steered() {
    return jet_fall_grace && psx_mod_read_half(player+0x60)==108 && psx_mod_read_byte(player+0x22c)==9 && jet_fall_steer();
}
static bool push_state_early();
// D08V: original mantle / hang / pull-up (mode 8 anims 134..142, hang mode 6
// 147..153, shimmy mode 7 149..153), including the entry frames whose previous
// mode is still ground, fall or hang. The original dispatchers own motion and
// facing; the host keeps only the mouse camera (and directional buttons).
static bool mantle_state_early() {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    const bool from=previous==0 || previous==6 || previous==7 || previous==8 || previous==9;
    // D08U: a ladder's top exit 190 and bottom step-off 185 (mode 8 after the
    // climb, never the 185 mount from the ground) are the same kind of handoff.
    // D08J5: so are a pole or chain's top exit 196 and step-off 191.
    // D08J8: and a climbing wall's top exit 206 and bottom exit 197 (user,
    // slot 8: the camera froze over the top, so Duke could not aim there).
    return (mode==8 && animation>=134 && animation<=142 && from) ||
        (mode==8 && (animation==185 || animation==190 || animation==191 || animation==196 || animation==197 || animation==206) &&
         (previous==3 || previous==8)) ||
        (mode==6 && animation>=147 && animation<=153 && from) ||
        // D08AH13: a direction held at the catch: the pull-up 140 starts in the catch's own
        // update, one before mode 8. Without it the native camera drew that update.
        (mode==6 && animation==140 && from) ||
        (mode==7 && animation>=149 && animation<=153 && (previous==6 || previous==7 || previous==9));
}
// D08V: an original fall that no owned jump started (107/108, mode 9: stepping
// off an edge the run-off lease does not own, a failed grab, a drop into water).
// Camera only; no air steering.
static bool unowned_fall_early() {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    // An owned short fall (108) keeps its flight lease. Any other 107/108, even
    // after an owned jump, is camera only; the camera hook then drops the stale
    // jump ownership (flight_valid) as for any animation outside the flight set.
    const bool owned=animation==108 && ((flight_valid && short_fall) || jet_fall_steered());
    // D08K15: the fall initializer sets 108 one update before the dispatcher
    // sets mode 9 (support gone under a still Duke: a crate kicked or shot apart
    // beneath him, crouched or standing). That update (0/0) was unleased, so
    // the eye view dropped and the orbit re-seeded from the native camera: the
    // view pitch snapped level.
    if(animation==108 && mode==0 && previous==0 && !owned)return true;
    return (animation==107 || animation==108) && mode==9 && (previous==9 || previous==0) && !owned;
}
// D08U: the host-blended top-of-ladder mount (ladder_top.inc).
static bool ladder_mount_early();
// D22B: the original dodge rolls, seen armed in PIG FACTORY and THE REAPER:
// 157 and 160 launch in the air (mode 9), 158/159 and 161/162 tumble and
// recover on the ground. They were missing from the lease, so each roll
// dropped the mouse camera and first person for about a second. The original
// owns the roll's motion; the host keeps the mouse camera and the selected
// view and sends no directions (committed_camera_ready).
static bool roll_state_early() {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    return animation>=157 && animation<=162 && (mode==0 || mode==9) && (previous==0 || previous==9);
}
// D22B: the original steep-slope slide. The airborne/directional handler
// 0x80055904 enters mode 2 (anim 143 or 145) when 0x800544e8 finds a slope too
// steep to stand on; Duke then leaves the slope (99 or 108, mode 9) and lands
// as 105. FAMILY JEWELS trace: jump 96, 145 (2/9), 99 (9/9), 105 (0/0), idle.
// D08Z5: Jump on the slope starts 99 or 100 (a backflip, Original) and can
// enter, slide and leave in one update (99 at 9/0); a standing jump's 99/100
// comes from 97, mode 9. The latch carries the camera through that landing only.
static PSX_RL bool slide_landing;
PSX_RL_COPY(slide_landing)
static bool slide_state_early() {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    const bool sliding=mode==2 || (mode==9 && previous==2) || ((animation==99 || animation==100) && mode==9 && (previous==9 || previous==0));
    if(sliding) slide_landing=true;
    else if(!(animation==105 && mode==0 && (previous==0 || previous==9))) slide_landing=false;
    return sliding || slide_landing;
}
// Original moves that run to their end on their own: the host keeps the mouse
// camera and the selected view but sends no directions.
static bool committed_move_early() { return roll_state_early() || slide_state_early(); }
// D08J3: ladders, poles, chains and climbing walls (mode 3, the attached set
// traversal_state_ready accepts), including their entry frames from a mount,
// grab or hang. The original keeps the normal camera and Duke's pivot there and
// only swaps in a high look-down boom; the mouse orbit replaces that boom. The
// original climb handlers still own motion and facing.
static bool climb_state_early() {
    const unsigned animation=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    return mode==3 && ((animation>=147 && animation<=156) || (animation>=185 && animation<=211)) &&
        (previous==0 || previous==3 || previous==6 || previous==7 || previous==8 || previous==9);
}
static bool first_person_wall();
// D35J: native idle selection and the reproduced ordinary-camera actions.
// These predicates describe presentation, never locomotion/aim permission.
static bool idle_fidget_eye() {
    const unsigned a=psx_mod_read_half(player+0x60);
    return a>=64 && a<=69 && psx_mod_read_byte(player+0x22c)==0 &&
        psx_mod_read_byte(player+0x22d)==0;
}
static bool use_interaction_eye() {
    const unsigned a=psx_mod_read_half(player+0x60);
    // D35J4: slot-9 crystal take/return uses 268/267 in the same native
    // selector (0x80051608). Keep its action lock and ordinary-camera gates.
    // D35K: slot-5 hinged door selects 116 at 0x800515e0. It is a
    // committed ordinary-camera use action, not a scripted camera override.
    // D35K2: native toilet use selects 275 at 0x80051630. Presentation
    // only; retain the committed action and its original one-time effect.
    // D35K3: LEVEL09 statue (type 926) selects 279 at 0x800516d4.
    // Preserve native alignment, callback/effects and weapon restoration.
    // D35K4: class-7 wheel turn (type 206) uses native pose 270.
    // Retain its committed action and normal-camera ownership requirements.
    return (a==116 || a==118 || a==266 || a==267 || a==268 || a==270 || a==275 || a==277 || a==279) &&
        psx_mod_read_byte(player+0x22c)==0 && psx_mod_read_byte(player+0x22d)==0 &&
        (psx_mod_read_word(player+0x224)&0x40);
}
static bool mirror_interaction_eye() {
    return psx_mod_read_half(player+0x60)==278 &&
        psx_mod_read_byte(player+0x22c)==0 && psx_mod_read_byte(player+0x22d)==0 &&
        (psx_mod_read_word(player+0x224)&0x40);
}
static bool first_person_ladder();
static bool first_person_pole();
static bool first_person_mantle();
static bool traversal_camera_early() { return mantle_state_early() || unowned_fall_early() || ladder_mount_early() || committed_move_early() || climb_state_early(); }
static bool state(bool camera_only=false,bool presentation=false) {
    // Menus suspend gameplay, not the authenticated world behind the menu.
    // Only the presentation lease may ignore the guest pause/inventory word.
    if(presentation) {
        if(psx_mod_read_half(0x800bcbb0)!=1 || psx_mod_read_half(0x800d2540))return false;
        // D42: the first-person death eye keeps the normal camera while Duke dies.
        if(camera_only && death_eye_state())
            return psx_mod_read_word(camera+0xa4)==player && psx_mod_read_word(player+0x7d4)==camera &&
                !(psx_mod_read_word(player+0x224)&0x20000000u);
    } else if(!gameplay_context())return false;
    unsigned animation=psx_mod_read_half(player+0x60);
    // Guarded idle/locomotion dispatch; wall bumps and this jump lease permit camera only.
    // Death can retain state bytes 0/0 and the normal camera pointer.
    const bool preparing=camera_only && (animation==96 || animation==97) && takeoff_owned();
    const bool flight=camera_only && flight_valid && (animation==98 || animation==103 || animation==104 || animation==105 || animation==109 || (animation==108 && short_fall)) &&
        flight_epoch==input_snapshot(Context::Gameplay).epoch;
    // D08M: keep independent mouselook while swimming. Full swim motion uses a
    // parallel lease (swim.inc); this only widens the camera-only gate.
    // D11E1: the presentation lease follows the native swim state through a
    // lapse of its water plane (swim_presentation_early).
    const bool swimming=camera_only && (presentation ? swim_presentation_early() : in_water_early());
    // Crystal-2 wade: original plays tank turns 70/71 in this water. Those used
    // to fail state() and kill mouse/Shift. Waist-deep water keeps the land lease.
    const bool wade_land=!camera_only && shallow_land_water_early() && (wade_land_anim(animation) ||
        (grounded_water_modern() && (animation==80 || animation==81)) ||
        original_step_anim(animation) || animation==86 || animation==87 || animation==92 || animation==93);
    // D08Q: jetpack flight (mode 10) and the fall after it cuts out keep the
    // camera-only lease, like swimming; the original handler owns the motion.
    // D11F: the native off/fuel-out tick can clear the pack before replacing
    // its flight pose. Retain only first-person presentation for that tick.
    const bool jet_eye=presentation && camera_only && input_snapshot(Context::Gameplay).first_person &&
        ((psx_mod_read_byte(player+0x22c)==10 && jetpack_anim(animation)) ||
         (psx_mod_read_byte(player+0x22c)==9 && psx_mod_read_byte(player+0x22d)==10 && animation==108));
    const bool jet=camera_only && (jetpack_flying_early() || jet_eye ||
        (jet_fall_grace && animation==108 && (psx_mod_read_byte(player+0x22c)==9 || psx_mod_read_byte(player+0x22c)==10)));
    // D11/D22B unowned jump: camera only; original takeoff, flight and landing.
    const unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    // Rendering a known jump does not need a previous input lease (a save
    // can start in midair). Action consumers retain jump_camera's continuity.
    const bool eye_air=camera_only && (jump_camera || presentation) && jump_animation(animation) &&
        (mode==0 || mode==9) && (previous==0 || previous==9);
    // D08T grab/push/pull 119..121: mouse look only; the original owns motion.
    const bool pushing=camera_only && push_state_early();
    // D12A: an original boot request (112..115 before its initializer) in the
    // eye view; the initializer hook turns it into the quick kick (kick.inc).
    const bool eye_kick=camera_only && fp_blend>=0.5 && animation>=112 && animation<=115 &&
        psx_mod_read_half(player+0x68)==0;
    // D08V: mantles, hangs, pull-ups and unowned falls keep the mouse camera, and
    // so does ordinary gait while the previous-mode byte still says mantle/fall
    // (the first frames after a pull-up or landing).
    const bool ladder_eye=presentation && camera_only && ladder_view()==ActionView::First &&
        input_snapshot(Context::Gameplay).first_person && first_person_ladder();
    const bool pole_eye=presentation && camera_only && pole_view()==ActionView::First &&
        input_snapshot(Context::Gameplay).first_person && first_person_pole();
    const bool mantle_eye=presentation && camera_only && mantle_view()==ActionView::First &&
        input_snapshot(Context::Gameplay).first_person && first_person_mantle();
    const bool wall_eye=presentation && camera_only && wall_view()==ActionView::First &&
        input_snapshot(Context::Gameplay).first_person && first_person_wall();
    // D10F2: in either view. Without the lease in third person, a door use
    // (116) dropped the orbit and clear lens to the native camera for about
    // 0.9 s, which swung out about 900 units into the wall behind Duke.
    const bool transient_eye=presentation && camera_only &&
        (idle_fidget_eye() || use_interaction_eye() || mirror_interaction_eye());
    const bool mantle=camera_only && (traversal_camera_early() || ladder_eye || pole_eye || mantle_eye || wall_eye);
    // D22B: also the landing poses themselves (an unleased landing frame left a
    // jump taken from it without camera continuity) and after a slide.
    // D08AH13: and a jump taken in the climb's last update (96 with 8 before it).
    const bool settle=camera_only && (land_gait_anim(animation) || original_step_anim(animation) || (animation==96 && previous==8) ||
        landing_pose_anim(animation) || (animation==105 && previous==10 && presentation &&
        input_snapshot(Context::Gameplay).first_person)) && mode==0 && (previous==8 || previous==9 || previous==2 ||
        (previous==10 && presentation && input_snapshot(Context::Gameplay).first_person));
    const bool frozen_eye=presentation && camera_only &&
        input_snapshot(Context::Gameplay).first_person && frozen_eye_state();
    if ((psx_mod_read_word(player)&(frozen_eye?0x2u:0x20002u)) || !(land_gait_anim(animation) || original_step_anim(animation) || wade_land ||
        (camera_only && (animation==70 || animation==71 || animation==80 || animation==81 || landing_pose_anim(animation) ||
                         animation==175 || animation==176 || animation==177 || animation==181 ||
                         (animation>=178 && animation<=184))) || preparing || flight || swimming || jet || eye_air || pushing || eye_kick || mantle || settle || transient_eye)) return false;
    // D11E: original swim weapon transitions briefly set 0x200 (observed
    // while holstering in 127). Keep the selected eye presentation through
    // that transient, without widening movement/aim/capture permissions or
    // the existing third-person policy. Death and special camera guards above
    // still apply; the script inhibit bit 0x20000000 is never relaxed.
    const bool swim_eye=presentation && camera_only && swimming && swimming_view()==ActionView::First &&
        input_snapshot(Context::Gameplay).first_person &&
        (mode==4 || mode==5) && animation>=122 && animation<=133;
    // Native held inventory suspends actions, not the selected eye view.
    // Limit the exception to the observed standing land state. Script and
    // death/ownership guards remain, and state(false/true,false) is unchanged.
    const bool inventory_eye=presentation && camera_only && input_snapshot(Context::Gameplay).first_person &&
        animation==63 && mode==0 && previous==0;
    const uint32_t inhibit=(shallow_land_water_early() || swim_eye || inventory_eye)?0x20000000u:0x20000200u;
    return psx_mod_read_word(camera+0xa4)==player && psx_mod_read_word(player+0x7d4)==camera
        && !(psx_mod_read_word(player+0x224)&inhibit)
        && (swimming || wade_land || jet || eye_air || mantle || settle || ((flight || (preparing && animation==97)) ? ((psx_mod_read_byte(player+0x22c)==9 && (psx_mod_read_byte(player+0x22d)==9 || psx_mod_read_byte(player+0x22d)==0)) ||
                      (psx_mod_read_byte(player+0x22c)==0 && psx_mod_read_byte(player+0x22d)==9))
                   : psx_mod_read_byte(player+0x22c)==0 && psx_mod_read_byte(player+0x22d)==0));
}
static bool eligible(bool camera_only=false) {
    return input_modernized() && input_snapshot(Context::Gameplay).active && state(camera_only);
}
static bool lease_ready(bool camera_only=false) {
    const auto& f=input_snapshot(Context::Gameplay);
    return eligible(camera_only) && camera_frame && f.epoch==camera_epoch &&
        within_frame(f.sequence,camera_frame);
}
// Camera presentation is not permission to move, aim, fire or capture input.
// It remains owned while the console/menu/focus suspends those actions.
static bool camera_eligible() {
    return input_modern_controls() && state(true,true);
}
static bool camera_lease_ready() {
    // Capture epochs/freshness belong to actions. A pause may keep drawing
    // this camera without another normal update; it still owns presentation.
    return camera_eligible() && camera_frame && orbit_valid;
}
bool movement_ready() { return lease_ready() && identity(); }
// D07E: why a shot missed the movement lease (diagnostics only).
const char* movement_lease_miss() {
    static char why[96];
    const auto& f=input_snapshot(Context::Gameplay);
    if(!input_modernized()) return "legacy";
    if(!f.active) return "released";
    if(!state()) {
        std::snprintf(why,sizeof why,"state a=%u %u/%u f=%08x camera=%d",psx_mod_read_half(player+0x60),
            psx_mod_read_byte(player+0x22c),psx_mod_read_byte(player+0x22d),psx_mod_read_word(player+0x224),state(true)?1:0);
        return why;
    }
    if(!camera_frame) return "no-camera";
    if(f.epoch!=camera_epoch) return "epoch";
    if(!within_frame(f.sequence,camera_frame)) {
        std::snprintf(why,sizeof why,"gap=%lld window=%u",(long long)(f.sequence-camera_frame),frame_window);return why;
    }
    return identity()?"ready":"identity";
}
// D08Y: the original run handler queued a jump for the coming edge (+0x228
// bit 4, see the 0x800780b4 hook) and keeps it only while the jump button stays
// held and Duke still runs (0x80055ea4). The modern jump is a press, so the host
// holds the button for that queue (bounded by pc_input to a recent press).
bool edge_jump_queued() {
    const unsigned animation=psx_mod_read_half(player+0x60);
    return (animation==76 || animation==78) && psx_mod_read_byte(player+0x22c)==0 &&
        (psx_mod_read_word(player+0x228)&4u) && movement_ready();
}
// Preserve held locomotion intent through owned jumps and wall bumps so the original
// landing selector can choose its running continuation instead of idle recovery.
// This does not authorize movement/facing writes or air steering.
// D08Q: jetpack flight and its cut-out fall are camera-only leases with their
// own pad bridge (jetpack.inc / input_pad); they are not ground locomotion.
static bool jetpack_camera_only() {
    if(jet_fall_steered())return false;   // D08AH2
    return jetpack_flying_early() || (jet_fall_grace && psx_mod_read_half(player+0x60)==108 && (psx_mod_read_byte(player+0x22c)==9 || psx_mod_read_byte(player+0x22c)==10));
}
bool locomotion_input_ready() { return lease_ready(true) && identity() && !jetpack_camera_only() && !push_state_early() && !traversal_camera_early(); }
// D08V: the camera-only lease is live through a mantle/hang/pull-up or an
// unowned fall. Input keeps the original directional buttons there.
bool traversal_camera_ready() { return lease_ready(true) && identity() && traversal_camera_early(); }
// D22B: rolls and slides are committed; feeding A/D (S) as the original strafe
// (Down) pads at a roll's end started the original strafe 90/91 (back-step 84)
// outside the lease.
bool committed_camera_ready() { return traversal_camera_ready() && committed_move_early(); }
bool directional_takeoff_ready() {
    return takeoff_owned() && takeoff_direction && psx_mod_read_half(player+0x60)==96 && lease_ready(true) && identity();
}
bool short_fall_input_ready() { return short_fall && terrain_epoch==input_snapshot(Context::Gameplay).epoch && airborne_input_ready(); }
bool airborne_input_ready() {
    return lease_ready(true) && (flight_valid || jet_fall_steered()) && psx_mod_read_byte(player+0x22c)==9 && identity() && !jetpack_camera_only();
}
// D07F: a shot in the air (takeoff, owned or unowned jump and fall, the
// landing frame) keeps the view aim. Only the camera-only lease is live there;
// attached traversal, pushes and the jetpack keep their own owners.
bool airborne_shot_ready() {
    if(!lease_ready(true) || !identity() || jetpack_camera_only() || push_state_early() ||
       mantle_state_early() || ladder_mount_early() || climb_state_early())return false;
    const unsigned animation=psx_mod_read_half(player+0x60);
    const unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    return mode==9 || (mode==0 && (previous==9 || animation==96 || animation==97));
}
bool player_identity_ready() { return input_modernized() && gameplay_context() && psx_mod_read_word(camera+0xa4)==player && psx_mod_read_word(player+0x7d4)==camera && identity(); }
// The original attached-traversal dispatchers own motion, facing and camera.
// Supply directional buttons only; never rotate their animation displacement.
static bool traversal_state_ready() {
    if(!input_modernized() || !gameplay_context() || psx_mod_read_byte(player+0x3b8)!=0 ||
       (psx_mod_read_word(player)&0x20002) || (psx_mod_read_word(player+0x224)&0x20000000) ||
       psx_mod_read_word(camera+0xa4)!=player || psx_mod_read_word(player+0x7d4)!=camera)return false;
    unsigned mode=psx_mod_read_byte(player+0x22c), previous=psx_mod_read_byte(player+0x22d);
    unsigned animation=psx_mod_read_half(player+0x60);
    // Ladders need a settled mode; D08V mantles/hangs also accept their entry
    // frames (previous mode ground, fall or hang).
    bool attached=(mode==3 && mode==previous && ((animation>=147 && animation<=156) || (animation>=185 && animation<=211))) ||
                  mantle_state_early();
    return attached && identity();
}
bool traversal_input_ready() {
    return input_snapshot(Context::Gameplay).active && traversal_state_ready();
}
// On a ladder, pole, chain or climbing wall (3), or hanging from a ledge (6) or
// monkey bars (7, D08J4A), from the catch's first update.
bool climb_attached(bool mounting) {
    if(!input_modernized() || !gameplay_context())return false;
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    return (mode==3 || mode==6 || mode==7 || (mounting && mode==8)) && player_identity_ready();
}
bool interaction_alive() {
    // Retain E-owned holster intent through pause/inventory/script suspension.
    // This predicate grants no input or draw permission: restore_ready still
    // requires active, settled normal gameplay. Death, frontend, foreign actor
    // or overlay loss must cancel it.
    return input_modernized() && psx_mod_read_half(0x800bcbb0)==1 &&
        psx_mod_read_word(camera+0xa4)==player && psx_mod_read_word(player+0x7d4)==camera &&
        !(psx_mod_read_word(player)&0x20002) && identity();
}
static bool prayer_owns();   // D22H10 (prayer_kneel.inc)
static bool prayer_holds_crouch();
bool interaction_restore_ready() {
    // Only normal, settled ownership can draw: never the attached/mount/exit
    // states, an equipment transition, or an active upper-body interaction.
    // D22H10: a prayer at a bench keeps the weapon away until Duke is up.
    return movement_ready() && psx_mod_read_byte(player+0x3b8)==0 && !prayer_owns() &&
        !(psx_mod_read_word(player+0x224)&4) && psx_mod_read_half(player+0x74)==psx_mod_read_half(player+0x60);
}
// The game's tap-or-hold button (Circle by default: holster, draw, use) keeps
// a per-frame press history; 0x80040584 sums the frame times of consecutive
// presses and at 100 enters the hold-to-select inventory mode (+0x224 0x200),
// which stops Duke until the button's release edge. The history word is
// *(0x800d1a90 + 4 * player+0x233), the same one that routine reads. Bit 0 set:
// the game's latest frame saw the button pressed.
bool hold_button_sampled() {
    const uint32_t index=psx_mod_read_byte(player+0x233);
    if(index>=4)return false;
    const uint32_t history=psx_mod_read_word(0x800d1a90+4*index);
    if(history<0x80000000u || history>=0x80200000u)return false;
    return (psx_mod_read_word(history)&1)!=0;
}
bool fire_draw_ready() {
    // Flight uses the same native Circle draw as ground, only after its
    // unarmed upper body has settled. Keep E restoration ground-only and
    // reject flight equipment/action transitions just like weapon shortcuts.
    // Boot (selected ID zero) retains its unarmed attack.
    const bool flight=jetpack_input_ready() && psx_mod_read_byte(player+0x3b8)==0 &&
        !(psx_mod_read_word(player+0x224)&0x2c5) &&
        psx_mod_read_half(player+0x74)==psx_mod_read_half(player+0x60);
    return (interaction_restore_ready() || flight) && psx_mod_read_byte(player+0x3ba)!=0;
}
bool interaction_holster_ready() {
    unsigned upper=psx_mod_read_half(player+0x74);
    // Do not spend the one-shot stow request inside a manual weapon switch,
    // draw/reload or attack. The pending E lease waits for original stable idle.
    return locomotion_input_ready() && psx_mod_read_byte(player+0x3b8)==2 &&
        !(psx_mod_read_word(player+0x224)&4) &&
        (upper==5 || upper==20 || upper==29 || upper==35 || upper==39);
}
bool interaction_climb_started() {
    if(!player_identity_ready()) return false;
    const unsigned mode=psx_mod_read_byte(player+0x22c);
    // climb / mantle (134-140 run in 8), ledge hang, ladder, monkey bars
    return mode==8 || mode==6 || mode==3 || mode==7;
}
bool weapon_drawn() {
    return player_identity_ready() && psx_mod_read_byte(player+0x3b8)==2;
}
bool weapon_holstered() {
    return player_identity_ready() && psx_mod_read_byte(player+0x3b8)==0;
}
// D22L: Duke is watching through a security camera (the alternate camera,
// script bit 0x20000000 at +0x224, D52). The modern lease is closed there, so
// E reached the game as nothing and only Space stepped back. The game's own
// exit (0x800427d0) ends the view on any newly pressed action.
bool security_view_input_ready() {
    return input_modernized() && gameplay_context() && (psx_mod_read_word(player+0x224)&0x20000000u);
}
bool interaction_ready() {
    unsigned upper=psx_mod_read_half(player+0x74);
    // Temporary equipment0 during a switch is not a completed E stow.
    // Original557f8 uses this same upper-table bit to gate airborne reaching.
    return (locomotion_input_ready() || traversal_input_ready()) && psx_mod_read_byte(player+0x3b8)==0 &&
        !(psx_mod_read_word(player+0x224)&4) && upper<280 &&
        !(psx_mod_read_word(0x800c2824+4*upper)&8);
}
static double view_yaw() {
    if(free_look.active)return yaw;
    return std::atan2((int16_t)psx_mod_read_half(camera+12),
                      (int16_t)psx_mod_read_half(camera+16));
}
// The independent camera must opt in: the original camera retains original facing.
static bool view_facing_input_ready(bool view_aim) {
    const char* mode=ttk_live_env("DNTTK_WEAPON_AIM");
    unsigned weapon=psx_mod_read_byte(player+0x3b9);
    unsigned equipment=psx_mod_read_byte(player+0x3b8);
    return independent_camera() && mode && !std::strcmp(mode,view_aim?"view":"original") &&
        (equipment==0 || (equipment==2 && view_weapon_supported(weapon))) &&
        (movement_ready() || locomotion_input_ready() || jetpack_input_ready() || swim_weapon_ready());
}
bool view_aim_input_ready() {return view_facing_input_ready(true);}
static bool presentation_ready() {
    return view_aim_input_ready() && !input_snapshot(Context::Gameplay).held[original_aim] &&
        !(psx_mod_read_word(player+0x224)&0x80);
}
// D07E: `original` weapon aiming faces the camera too (camera-relative moves
// never turn Duke, so his heading stayed where the level or save left it). The
// shot, auto-aim and energy lock stay original and follow that heading; the arm
// retargeting and view shots stay with `view`.
static bool facing_ready() {
    return (presentation_ready() || view_facing_input_ready(false)) &&
        !input_snapshot(Context::Gameplay).held[original_aim] && !(psx_mod_read_word(player+0x224)&0x80);
}
// D60 (jewel_device.inc, after door_use.inc): used by shortcuts.inc.
static bool jewel_mission_usable(CPUState* cpu,uint32_t handler,uint32_t object,int wanted,int item);
static void jewel_device_update();
static void jewel_mission_view(uint16_t* mission);
// D08A43 (crystal_slots.inc): a crystal device takes the browsed crystal.
static bool crystal_mission_usable(CPUState* cpu,uint32_t handler,uint32_t object,int wanted,int item);
// D22H7 (crystal_order.inc): an empty crystal holder takes the browsed crystal.
static bool crystal_holder_usable(CPUState* cpu,uint32_t handler,uint32_t object,int item);
// D22H3 (crystal_order.inc): where each crystal is, for the mission strip and Enter.
static void crystal_mission_view(uint16_t* mission);
static const char* crystal_mission_notice(int item,uint16_t owned);
#include "shortcuts.inc"
#include "steroids.inc"
#include "steroids_beat.inc"
#include "sound_fade.inc"   // D73
#include "sound_nodes.inc"   // D22J
#include "console_idle.inc"
#include "run_click.inc"
#include "pickup_select.inc"
#include "crouch.inc"
#include "crouch_hull.inc"
#include "manual_jump.inc"
#include "motion_trace.inc"   // D08AK3
#include "standing_jump.inc"   // D08AH3, D08AH4
#include "terrain.inc"
#include "wall_slide.inc"   // D71B
#include "cheats.inc"
#include "damage_flash.inc"
#include "pickup_flash.inc"
#include "apartment_interaction.inc"
#include "push.inc"
#include "ladder_top.inc"
#include "pole_climb.inc"
#include "wall_climb.inc"
#include "climb_fire.inc"
#include "door_use.inc"
#include "jewel_device.inc"
#include "jump_walls.inc"
#include "landing.inc"
#include "wall_backflip.inc"
#include "dynamite.inc"
#include "throw_feel.inc"
#include "ledge_reach.inc"
#include "high_ledge.inc"   // D08AH8
#include "pole_grab.inc"   // D08AH10: chains, poles, climbing walls
#include "air_grab.inc"   // D08AH5, D08AH10
#include "sidearm_mantle.inc"
#include "wall_press.inc"   // D71
#include "ceiling_hang.inc"
#include "weapon_pose_guard.inc"
#include "widescreen.inc"
#include "gadget_hud.inc"
#include "challenge_timer.inc"   // D73
#include "ammo_hud.inc"
#include "dynamic_lights.inc"
#include "teleport.inc"   // D36P
#include "duke_shade.inc"   // D41AF
#include "light_shadows.inc"
#include "muzzle_settle.inc"
#include "draw_distance.inc"
#include "enemy_reach.inc"
#include "sleeping_enemies.inc"
#include "far_hits.inc"   // D17BF2, D17BF1
#include "object_room.inc"
#include "night_vision_look.inc"
#include "keycard_colours.inc"
#include "jewel_colours.inc"
#include "spawn.inc"
#include "exit_tunnel.inc"   // D45A
#include "hog_forecourt.inc"   // D45B
#include "crystal_slots.inc" // D08A43
#include "crystal_order.inc" // D22H7
#include "opened_lock.inc" // D08A56
#include "hhg_look.inc" // D08A47
#include "thrown_tumble.inc" // D08A59
#include "pickup_nudge.inc"
#include "mission_drops.inc"   // D24W2
#include "level_lights.inc"
#include "goto.inc"   // D61
#include "unlock.inc"   // D26O
#include "flight_unwedge.inc"   // D08Z14
#include "relit.inc"
#include "drill_pit.inc"   // D45 (before club_lights.inc: its apply)
#include "club_lights.inc"   // D57J
#include "lamp_bake.inc"
// D10I: Duke's heading was the view's at this player update.
static PSX_RL bool body_faces_view;
PSX_RL_COPY(body_faces_view)
static bool swim_dir_climbing();   // swim.inc
static int swim_body_lean();       // swim.inc: Duke's own turn from the view underwater
static void face_view() {
    // Game yaw: +Z=0, +X=1024. Do not copy view pitch into the body's Euler angles.
    if(prayer_owns())return;   // D22H10: kneeling at a bench, squared to it
    if(swim_dir_climbing())return;   // D09E: climbing out of water the way the stick took him
    if(shimmy_owns_sides() || shimmy_overhead_owns())return;   // D08AJ3: a hang over shallow liquid keeps to its wall
    int heading=static_cast<int>(std::lround(view_yaw()*4096/tau)) & 4095;
    {
        static const bool lat_trace=std::getenv("DNTTK_LAT_TRACE")!=nullptr;
        static int traced=-1;
        if(lat_trace && traced>=0 && std::abs(((heading-traced+2048)&4095)-2048)>=64)
            std::fprintf(stderr,"[lat] face %.2f heading %d\n",input_clock_ms(),heading);
        traced=heading;
    }
    heading=(heading+swim_body_lean())&4095;   // D09E3: the model is built from this
    psx_mod_write_half(player+0x1c,heading);
    psx_mod_write_half(player+0x24,heading);
    ++facings;
}
#include "duke_model.inc"
#include "source_move.inc"   // D08AK3
#include "walk_pace.inc"   // D08AL
#include "crouch_walk.inc"
#include "onehand_pullup.inc"
#include "ladder_grab.inc"   // D08J10
#include "climb_catch.inc"   // D35I3
#include "wall_climb_pose.inc"   // D35I2
#include "pole_climb_pose.inc"   // D35I4
#include "climb_exit.inc"   // D35I5
#include "mantle_flow.inc"   // D08AH6, D08AH9
#include "auto_climb.inc"   // D24W5
#include "air_draw.inc"
#include "shimmy_pose.inc"   // D08AJ4
#include "shimmy.inc"   // D08AJ3
#include "monitor_use.inc"   // D53C
#include "prayer_kneel.inc"   // D22H10
#include "crouch_landing.inc"
#include "swim.inc"
#include "ladder_armed_hang.inc"   // D08J11
#include "climb_aim.inc"
#include "grounded_water.inc"
#include "jetpack.inc"
#include "first_person.inc"
#include "clear_lens.inc"
#include "kick.inc"
#include "tp_kick.inc"
#include "freezethrower.inc"   // D77 (after kick.inc and tp_kick.inc)
#include "action_log.inc"   // D12H
#include "walk_look.inc"   // D08AL (after tp_kick_hop.inc)
#include "weapon_feel.inc"
#include "pole_visibility.inc"
#include "earthquake.inc"
#include "actor_lists.inc"   // D24M (after spawn.inc)
#include "blast_audio.inc"   // after kick.inc (kick_call)
#include "rumble.inc"   // D09C (after earthquake.inc)
#include "drill_events.inc"   // D45 (kick_call, earthquake)

static void hook_body(CPUState* cpu, uint32_t address);
// Frame diagnostics (DNTTK_FRAME_TRACE=1): wall time between player updates
// (one game logic frame) and the CPU time spent in these hooks during it, with
// the costliest hook addresses, for frames over 25 ms or with over 3 ms of hooks.
// D08Y: the runtime CPU overclock (PSX_CPU_OVERCLOCK) is leased from the
// player update (gameplay in a level, Modernized); it lapses on its own a few
// fields after the updates stop (boot, menus, movies, loading).
extern "C" void psx_overclock_renew(void);
// D23F: the optional fast CPU timing (fast_timing.c) is leased the same way.
extern "C" void ttk_fast_timing_renew(void);
// Safety net: if emulation falls behind real time while overclocked (under 57
// host frames per second over a second), pause the lease for five seconds so
// the overclock can never be what starves audio. Logged once per pause.
// D23E/D23H: each second goes to replay_load_window (frame_replay.cpp), which
// sheds high-refresh presents on a sustained deficit and steps back up when
// emulation keeps up; the lease pauses only when nothing is left to shed.
// Seconds that span a gap (menus, loads: 3 s or more between player updates)
// and seconds while the overclock is paused are not judged. D17AR3 part 4:
// nor are the 3 s after a savestate load (its catch-up is not the scene's
// cost; judged, it halved high-refresh presents after loads).
// D17AQ: the audio ring is the one deficit the player hears. Once it has
// filled since the last load or gap, or 0.5 s after it (a scene too slow to
// refill the ring after a load never fills it; a healthy one refills in
// about 0.2 s), a fall under a third of its target sheds a present step at once
// (replay_audio_low), the settle window included; a further step waits
// 0.75 s and needs the ring still falling (5 ms lower than at the last; a
// game keeping up at 60 holds the ring level, it does not refill it).
extern "C" int psx_audio_out_stats(double* fill_ms,double* target_ms,uint64_t* underruns,uint64_t* overflow_drops,double* correction,int* legacy,int* host_rate);
extern "C" void gl_renderer_replay_diag(uint64_t* presents,uint64_t* replays,uint64_t* misses,double* target_hz,uint64_t hist[8]);
// D50 hitch log: one session-log line for each gameplay second that went
// wrong, so a slowdown the player feels can be read afterwards: the game
// under 58 frames/s, late presents (1.4x the second's mean interval or more:
// 8 ms and over at 180 presents a second), a missed redraw, an audio underrun or the audio ring falling 40
// ms or more. Presents bucketed as the GL renderer counts them (<2, <4, <5,
// <6, <8, <12, <20, >=20 ms). Healthy seconds log nothing. Modernized only
// (the lease runs only there). D23AQ: at most 300 lines a session for seconds
// the game kept up in and 300 more for slow ones (three long sessions had
// spent the one budget on late presents), and a slow second says how low the
// processor's clock fell under a heavy update (Linux): 400-800 MHz is the
// computer's own brake (power, heat), not the scene's cost. D24W6: the clock on
// every system (power_saver.cpp).
static PSX_RL double hitch_fill_min=1e9,hitch_fill_start=-1;
PSX_RL_COPY(hitch_fill_min) PSX_RL_COPY(hitch_fill_start)
static void hitch_sample_fill(double fill) {if(hitch_fill_start<0)hitch_fill_start=fill;hitch_fill_min=std::min(hitch_fill_min,fill);}
// D24W1: a single stall of 100 ms or more gets a "[TTK stall]" line that names
// what took the time (psxrecomp stall_log.h), with the clock, so it can be laid
// beside other logs and what the player saw. Modernized, at most 20 lines a minute and 600 a session.
static void stall_line(double ms,const char* parts) {
    static unsigned lines,in_minute;static std::time_t minute;
    const std::time_t t=std::time(nullptr);
    if(t/60!=minute) {minute=t/60;in_minute=0;}
    if(lines>=600 || in_minute>=20) return;   // a computer that is too busy must not fill the log
    ++lines;++in_minute;
    PsxStallPart part(PSX_STALL_LOG);
    char clock[16]="";
    if(const std::tm* l=std::localtime(&t)) std::strftime(clock,sizeof clock,"%H:%M:%S",l);
    char place[128]="not in play";
    if(psx_mod_read_half(0x800bcbb0)==1)
        std::snprintf(place,sizeof place,"level %d room %u, Duke %d %d %d, view %s",(int)psx_mod_read_word(0x800be570),(unsigned)psx_mod_read_byte(player+0x2e),
            (int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12),first_person_view_live()?"first":"third");
    std::fprintf(stderr,"[TTK stall] %s, %.0f ms: %s; %s, field %llu%s\n",clock,ms,parts,place,(unsigned long long)input_host_frame(),
        lines==600?" (no more stall lines this session)":"");
}
static void stall_log_start() {
    const char* mode=std::getenv("DNTTK_INPUT_MODE");
    psx_stall_enable(mode && !std::strcmp(mode,"modernized")?stall_line:nullptr);
}
static PSX_RL unsigned hitch_clock_mhz=0; PSX_RL_COPY(hitch_clock_mhz)
static PSX_RL double hitch_update_ms=0;   // lowest clock seen and costliest update this second
PSX_RL_COPY(hitch_update_ms)
static void hitch_sample_clock() {
    // D24W6: the clock at every update, measured (processor_mhz), so that
    // Windows and Proton see the brake too, and one that is not in a heavy update.
    if(const unsigned mhz=ttk::processor_mhz();mhz && (!hitch_clock_mhz || mhz<hitch_clock_mhz)) hitch_clock_mhz=mhz;
#if defined(__linux__)
    static uint64_t last_cpu=0,last_wall=0;
    timespec c,w;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&c);clock_gettime(CLOCK_MONOTONIC,&w);
    const uint64_t cpu=(uint64_t)c.tv_sec*1000000000ull+(uint64_t)c.tv_nsec,wall=(uint64_t)w.tv_sec*1000000000ull+(uint64_t)w.tv_nsec;
    const double ms=(cpu-last_cpu)/1e6,gap=(wall-last_wall)/1e6;const bool primed=last_wall!=0;
    last_cpu=cpu;last_wall=wall;
    if(!primed || gap>=1000) return;   // a menu, pause or load between two updates
    hitch_update_ms=std::max(hitch_update_ms,ms);
#endif
}
extern uint64_t ro_drops_total();
extern "C" uint64_t psx_audio_out_rebuffers(void);
static void hitch_second(double rate,double dt,bool unjudged) {
    static uint64_t last_p,last_m,last_h[8],last_ur,last_ro,last_rb;static bool primed;static unsigned lines,slow_lines;
    const unsigned mhz=hitch_clock_mhz;const double update_ms=hitch_update_ms;hitch_clock_mhz=0;hitch_update_ms=0;
    char parts[280];psx_stall_second(parts,sizeof parts);
    const uint64_t ro=ro_drops_total(),dro=ro-last_ro;last_ro=ro;
    const uint64_t rb=psx_audio_out_rebuffers(),drb=rb-last_rb;last_rb=rb;
    uint64_t p=0,r=0,m=0,h[8]{};double hz=0;gl_renderer_replay_diag(&p,&r,&m,&hz,h);
    double fill=0,target=0,corr=0;uint64_t ur=0,od=0;int legacy=1,host=0;
    const bool audio=psx_audio_out_stats(&fill,&target,&ur,&od,&corr,&legacy,&host) && !legacy && target>0;
    const double fill_start=hitch_fill_start,fill_min=std::min(hitch_fill_min,audio?fill:1e9);
    hitch_fill_start=audio?fill:-1;hitch_fill_min=1e9;
    if(!primed) {primed=true;last_p=p;last_m=m;std::copy(h,h+8,last_h);last_ur=ur;return;}
    uint64_t d[8];for(int i=0;i<8;++i)d[i]=h[i]-last_h[i];
    const uint64_t dp=p-last_p,dm=m-last_m,dur=ur-last_ur;
    last_p=p;last_m=m;std::copy(h,h+8,last_h);last_ur=ur;
    const bool slow=rate<58,braked=mhz && mhz<=ttk::braked_mhz;
    if(!unjudged) ttk::power_saver_second(slow || dur,braked);
    if(unjudged || (slow?slow_lines:lines)>=300) return;
    // Late: a bucket starting at 1.4x the second's mean present interval or
    // more (so a governed rate of every 2nd or 3rd refresh is not "late").
    static constexpr double lo[8]={0,2,4,5,6,8,12,20};
    const double mean=dp?1000.0*dt/dp:1000.0;
    uint64_t late=0;for(int i=0;i<8;++i) if(lo[i]>=1.4*mean) late+=d[i];
    const bool fell=audio && fill_start>=0 && fill_start-fill_min>=40;
    if(!slow && late<3 && !dm && !dur && !fell && !dro && !drb) return;
    ++(slow?slow_lines:lines);
    char host_part[420]="";int n=0;
    if(update_ms>=20) n=std::snprintf(host_part,sizeof host_part,", costliest update %.0f ms",update_ms);
    if((braked || update_ms>=20) && mhz && n>=0)
        std::snprintf(host_part+n,sizeof host_part-(size_t)n,", processor down to %u MHz%s",mhz,braked?" (the computer braked its processor)":"");
    if(slow && parts[0]) {   // D24W1: where the thread's time went, waits included
        const size_t at=std::strlen(host_part);
        std::snprintf(host_part+at,sizeof host_part-at,", time: %s",parts);
    }
    PsxStallPart log_part(PSX_STALL_LOG);
    std::fprintf(stderr,"[TTK hitch] game %.1f/s, presents %.0f/s, late %llu (presents 8-12 ms %llu, 12-20 %llu, 20+ %llu), missed %llu, audio %.0f->%.0f (min %.0f) ms, underruns %llu, rebuffers %llu, redraw-only off %llu, weapon %u, lights %u, view %s, Duke %d %d %d%s\n",
        rate,dp/dt,(unsigned long long)late,(unsigned long long)d[5],(unsigned long long)d[6],(unsigned long long)d[7],(unsigned long long)dm,
        fill_start,audio?fill:0.0,fill_min>=1e9?0.0:fill_min,(unsigned long long)dur,(unsigned long long)drb,(unsigned long long)dro,(unsigned)psx_mod_read_byte(player+0x3b9),light_view.n,
        first_person_view_live()?"first":"third",(int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12),host_part);
}
// D23Z: slow seconds in a row before the overclock pause. Developer
// DNTTK_OC_PAUSE_AFTER=N (1-5) overrides.
static int overclock_pause_after() {
    static const int v=[]{
        if(const char* t=std::getenv("DNTTK_OC_PAUSE_AFTER");t && *t) return std::clamp(std::atoi(t),1,5);
        return 1;}();
    return v;
}
static void overclock_lease() {
    using clk=std::chrono::steady_clock;
    static int slow_run=0;
    static clk::time_point window_start,paused_until,settle_until,last_call,audio_quiet_until,audio_arm_at;static uint64_t window_frame;static unsigned pauses;
    static bool audio_filled;static double audio_shed_fill;
    static clk::time_point low_seen_at;static double low_seen_fill;static uint64_t low_underruns;static unsigned steady_notes;  // D50
    static uint32_t loads_seen=psx_mod_savestate_loads();
    const auto now=clk::now();const uint64_t frame=input_host_frame();
    if(psx_mod_savestate_loads()!=loads_seen) {loads_seen=psx_mod_savestate_loads();settle_until=now+std::chrono::seconds(3);audio_filled=false;audio_arm_at=now+std::chrono::milliseconds(500);audio_shed_fill=1e9;}
    if(now-last_call>std::chrono::milliseconds(500)) {audio_filled=false;audio_arm_at=now+std::chrono::milliseconds(500);audio_shed_fill=1e9;}  // menu, pause, level load: the ring refills
    last_call=now;
    hitch_sample_clock();   // D23AQ
    double fill=0,target=0,correction=0;uint64_t underruns=0,drops=0;int legacy=1,host_rate=0;
    if(psx_audio_out_stats(&fill,&target,&underruns,&drops,&correction,&legacy,&host_rate) && !legacy && target>0) {
        hitch_sample_fill(fill);
        // D50: a ring that is low but steady is not the game falling behind
        // (the output's rate correction, at most 0.5%, refills it slowly; a
        // game keeping up at 60 holds the level), so shedding presents cannot
        // help it. Shed only on a drain: under a third of the target and at
        // least 30 ms lower than 0.4-1.5 s before (a game short of real time
        // drains 100+ ms a second), or an underrun while low. Player logs,
        // 2026-11-08: four of five sessions shed to 90 presents at 180 Hz a
        // few seconds after loading with the ring at 38-59 ms and no second
        // behind real time.
        if(fill>=target/3) low_seen_at=clk::time_point{};
        bool draining=false;
        if(fill<target/3) {
            const double since=low_seen_at.time_since_epoch().count() ? std::chrono::duration<double>(now-low_seen_at).count() : 9.0;
            if(since>1.5) {low_seen_at=now;low_seen_fill=fill;low_underruns=underruns;}
            else if(since>=0.4) {
                draining=low_seen_fill-fill>=30.0 || underruns>low_underruns;
                if(!draining) {
                    if(++steady_notes<=5)std::fprintf(stderr,"[TTK cpu] audio ring low but steady (%.0f of %.0f ms, was %.0f): no present shed\n",fill,target,low_seen_fill);
                    low_seen_at=now;low_seen_fill=fill;low_underruns=underruns;
                }
            }
        }
        if(fill>=target*0.9) {audio_filled=true;audio_shed_fill=target;}
        else if((audio_filled || now>=audio_arm_at) && fill<target/3 && draining && now>=audio_quiet_until && fill<audio_shed_fill-5 && replay_audio_low()>0) {
            low_seen_at=now;low_seen_fill=fill;low_underruns=underruns;
            audio_quiet_until=now+std::chrono::milliseconds(750);audio_shed_fill=fill;
            settle_until=now;window_start=now;window_frame=frame;
            if(++pauses<=20)std::fprintf(stderr,"[TTK cpu] audio running low (%.0f of %.0f ms): high-refresh presents reduced\n",fill,target);
        }
    }
    if(window_start.time_since_epoch().count()==0 || frame<window_frame) {window_start=now;window_frame=frame;}
    const double dt=std::chrono::duration<double>(now-window_start).count();
    if(dt>=1.0) {
        const double rate=(frame-window_frame)/dt;
        hitch_second(rate,dt,now<settle_until || now<paused_until || dt>=3.0);
        // D23AD: a second under 20 game frames is a stall (startup, the title
        // screen, a load before its counter moves, a cutscene), not a slow
        // scene (the heaviest views run 40-55): not judged. Player logs,
        // 2026-11-16: every session opened with a 2-22 frames/s second that
        // shed the redraws to every 2nd refresh (30 pictures a second on a 60
        // Hz panel) for the first half minute or more.
        const bool stall=rate<20.0;
        // D23AF1 (default on; DNTTK_BAKE_YIELD=0 off): a slow second while a level bakes
        // makes the bake yield for the next 3 s (CPUs of 3 or more physical
        // cores). Seconds while it bakes are judged as any other; the
        // governor keeps its backoff for a fallback taken then and retries
        // the redraws as soon as the bake ends (replay_load_bake).
        if(bake_yield_on()) {
            const bool baking=lamp_bake_running();
            const int b=bake_behind.load(std::memory_order_relaxed);
            bake_behind.store(baking && rate<58.5 && !stall ? 3 : std::max(0,b-1),std::memory_order_relaxed);
            replay_load_bake(baking);
        }
        const int window=dt>=3.0 || now<paused_until || now<settle_until || stall ? 2 : rate<57.0 ? 1 : 0;
        const int verdict=replay_load_window(window);
        if(verdict>0) {
            if(++pauses<=20)std::fprintf(stderr,"[TTK cpu] emulation behind real time (%.1f frames/s): high-refresh presents reduced\n",rate);
        } else if(verdict<0) {
            // D23Z: the pause waits for overclock_pause_after() slow seconds in a row.
            if(++slow_run>=overclock_pause_after()) {
                slow_run=0;
                paused_until=now+std::chrono::seconds(5);
                if(++pauses<=20)std::fprintf(stderr,"[TTK cpu] emulation behind real time (%.1f frames/s): CPU overclock paused 5 s\n",rate);
            } else if(++pauses<=20)std::fprintf(stderr,"[TTK cpu] emulation behind real time (%.1f frames/s): one slow second, overclock kept\n",rate);
        }
        if(verdict>=0 || window!=1) slow_run=0;
        window_start=now;window_frame=frame;
    }
    if(now>=paused_until)psx_overclock_renew();
}
static PSX_RL_OBJ long frame_us; PSX_RL_COPY(frame_us)
static PSX_RL_OBJ std::map<uint32_t,long> frame_per;
PSX_RL_COPY(frame_per)
bool frame_trace_on() {static const bool on=std::getenv("DNTTK_FRAME_TRACE")!=nullptr;return on;}
void frame_trace_account(uint32_t address,long us) {frame_us+=us;frame_per[address]+=us;}
// D08Q10 diagnostics (DNTTK_SOUND_TRACE): every 8006bbd8 / 8006b270 sound
// request with its caller and Duke's mode, pose and height.
static void d08q10_sound_trace(CPUState* cpu,uint32_t address) {
    static const bool on=std::getenv("DNTTK_SOUND_TRACE")!=nullptr;
    // D41U: also the position (a1) and the game tick, and 0x8006b73c's calls.
    if(on){const uint32_t a1=cpu->gpr[5];const bool pos=guest_data_ok(a1,12);   // D49I: enemies in the Expansion 1 pool too
        std::fprintf(stderr,"ttk-sound %08x id=%04x a2=%x a3=%x ra=%08x mode=%u anim=%u y=%d tick=%u at=%d,%d,%d a1=%08x\n",address,cpu->gpr[4],cpu->gpr[6],cpu->gpr[7],cpu->gpr[31],
        psx_mod_read_byte(player+0x22c),psx_mod_read_half(player+0x60),(int32_t)psx_mod_read_word(player+8),(unsigned)input_host_frame(),
        pos?(int32_t)psx_mod_read_word(a1):0,pos?(int32_t)psx_mod_read_word(a1+4):0,pos?(int32_t)psx_mod_read_word(a1+8):0,a1);}
}
// D23Z developer (DNTTK_SPIKE_TRACE=MS): each update of Duke whose
// emulation-thread CPU time or wall time since the previous update exceeds MS
// is logged with the field counter (PSX_PROF_FRAMES tags profiler stacks
// with it) and the plugin hooks that took the most time in it.
extern "C" PSX_RL uint64_t s_frame_count;
static int spike_trace_ms() {static const int v=[]{const char* t=std::getenv("DNTTK_SPIKE_TRACE");return t?std::max(1,std::atoi(t)):0;}();return v;}
static PSX_RL_OBJ std::map<uint32_t,uint64_t> spike_hooks; PSX_RL_COPY(spike_hooks)
static uint64_t spike_hook_t0;
#if defined(__linux__)
static uint64_t spike_now_ns(bool thread_cpu) {timespec ts;clock_gettime(thread_cpu?CLOCK_THREAD_CPUTIME_ID:CLOCK_MONOTONIC,&ts);return (uint64_t)ts.tv_sec*1000000000ull+(uint64_t)ts.tv_nsec;}
#else
static uint64_t spike_now_ns(bool) {return (uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
#endif
// D23AS developer (DNTTK_CYCLE_MARKS=1 with DNTTK_SPIKE_TRACE): the guest
// cycle count at the first entry of each hooked address in an update, so a
// spike line shows where the emulated CPU's time went (world update 80099530,
// object pass 80025944, 8006cefc, composition 80026164, flip 8001fcbc).
extern "C" uint64_t psx_get_cycle_count(void);
static bool cycle_marks_on() {static const bool v=std::getenv("DNTTK_CYCLE_MARKS")!=nullptr;return v;}
static PSX_RL_OBJ std::vector<std::pair<uint32_t,uint64_t>> cycle_marks;
PSX_RL_COPY(cycle_marks)
static void spike_observe(CPUState*,uint32_t address,int phase) {
    if(!phase) {
        if(cycle_marks_on() && cycle_marks.size()<1024) {
            bool seen=false;for(auto& m:cycle_marks) if(m.first==address){seen=true;break;}
            if(!seen) cycle_marks.push_back({address,psx_get_cycle_count()});
        }
        spike_hook_t0=spike_now_ns(false);return;
    }
    spike_hooks[address]+=spike_now_ns(false)-spike_hook_t0;
}
static void spike_tick() {
    const int ms=spike_trace_ms();if(!ms) return;
    if(!g_psx_mod_hook_observer) g_psx_mod_hook_observer=spike_observe;
    static uint64_t last_cpu,last_wall,last_field;
    const uint64_t cpu=spike_now_ns(true),wall=spike_now_ns(false),field=s_frame_count;
    if(last_wall) {
        const double c=(cpu-last_cpu)/1e6,w=(wall-last_wall)/1e6;
        if(c>ms || w>ms*1.6) {
            std::vector<std::pair<uint64_t,uint32_t>> top;for(auto& kv:spike_hooks) top.push_back({kv.second,kv.first});
            std::sort(top.rbegin(),top.rend());
            std::fprintf(stderr,"[TTK spike] fields %llu-%llu cpu %.1f ms wall %.1f ms hooks",(unsigned long long)last_field,(unsigned long long)field,c,w);
            for(size_t i=0;i<top.size() && i<5;++i) std::fprintf(stderr," %08x=%.1f",top[i].second,top[i].first/1e6);
            if(cycle_marks_on() && !cycle_marks.empty()) {
                std::fprintf(stderr," marks");
                for(size_t i=0;i<cycle_marks.size();++i) std::fprintf(stderr," %08x+%llu",cycle_marks[i].first,
                    (unsigned long long)(cycle_marks[i].second-cycle_marks[0].second));
                std::fprintf(stderr," end+%llu",(unsigned long long)(psx_get_cycle_count()-cycle_marks[0].second));
            }
            std::fputc('\n',stderr);
        }
    }
    cycle_marks.clear();
    spike_hooks.clear();last_cpu=cpu;last_wall=wall;last_field=field;
}
static void hook(CPUState* cpu, uint32_t address) {
    if(g_ttk_hook_mute && (uint32_t)g_ttk_hook_mute==address) {g_ttk_hook_mute=0;return;}   // D23N4b: the outer entry of a scratch run (redraw_n2.inc)
    const bool update=address==0x8005a210 && cpu->gpr[4]==player;
    if(update) spike_tick();
    if(update && input_modernized() && psx_mod_read_word(0x800c27bc)==1) {overclock_lease();ttk_fast_timing_renew();}
    const bool trace=frame_trace_on();
    if(!trace) {hook_body(cpu,address);grounded_water_query(cpu,address);return;}
    using clk=std::chrono::steady_clock;
    static clk::time_point last_update;
    if(update) {
        const auto now=clk::now();
        if(last_update.time_since_epoch().count()) {
            const long wall=(long)std::chrono::duration_cast<std::chrono::microseconds>(now-last_update).count();
            static const long min_wall=std::getenv("DNTTK_FRAME_TRACE_MS")?std::atol(std::getenv("DNTTK_FRAME_TRACE_MS"))*1000:25000;
            if(wall>min_wall || frame_us>3000) {
                std::fprintf(stderr,"frame-trace wall=%ld hooks=%ld anim=%u mode=%u",wall,frame_us,psx_mod_read_half(player+0x60),psx_mod_read_byte(player+0x22c));
                std::vector<std::pair<long,uint32_t>> top;for(auto& kv:frame_per)top.push_back({kv.second,kv.first});
                std::sort(top.rbegin(),top.rend());
                for(size_t i=0;i<top.size() && i<4;++i)std::fprintf(stderr," %08x=%ld",top[i].second,top[i].first);
                std::fputc('\n',stderr);
            }
        }
        last_update=now;frame_us=0;frame_per.clear();
    }
    const auto t0=clk::now();hook_body(cpu,address);grounded_water_query(cpu,address);
    const long us=(long)std::chrono::duration_cast<std::chrono::microseconds>(clk::now()-t0).count();
    frame_trace_account(address,us);
}

// Host-owned pointers and smoothing describe one guest world only. A load
// may resume midway through drawing, before the next normal-camera callback.
// Discard old draw tokens without writing them into the newly loaded RAM;
// first_person_draw reclaims any hidden flags stored in the save itself.
static PSX_RL bool piano_use_held;
PSX_RL_COPY(piano_use_held)
static void camera_world_reset() {
    piano_audio_reset();
    piano_use_held=input_snapshot(Context::Gameplay).held[interact];
    free_look={};free_look_cancelled=false;
    wall_last_direction=0;wall_epoch=0;
    pole_visibility_object=0;
    jet_lift_active=false;jet_air_height_hold=false;
    jet_fuel_pending=false;jet_fuel_frame=0;jet_fuel_fraction=0;jet_fuel_expected=-1;
    jet_flight_live=false;jet_hold_valid=false;jet_was_flying=false;jet_fall_grace=false;
    push_manual_object=0;push_sound_distance=0;push_blocked_pad=0;
    tight_distance=6144;tight_hold_until=0;tight_compressed=false;
    orbit_valid=false;look.reset();camera_frame=0;fp_frame=0;walking=false;
    fp_blend=0;PerspectiveFacts reset{};reset.selected=input_snapshot(Context::Gameplay).first_person;
    reset.denial=PerspectiveReason::WorldChange;fp_policy=resolve_perspective(reset);
    limb_scope_forget();
    head_flag=backpack_flag=0;min_boom_written=false;fade_save.active=false;third_body_drawing=false;mirror_duke_drawing=false;
    eye_offset_valid=false;eye_rel_valid=false;bob_last_valid=false;bob_frame=0;
    shimmy_reset();shimmy_pose_reset();   // D08AJ
    jump_camera=false;flight_valid=false;takeoff_valid=false;
}
// Per thread like the count it is compared with: shared, the emulation thread
// would move it to a load that a redraw worker's own count has not reached, and
// the worker would reset its camera in every job.
static PSX_RL uint32_t hook_loads_seen; PSX_RL_COPY(hook_loads_seen)
static void hook_body(CPUState* cpu, uint32_t address) {
    const uint32_t loads=psx_mod_savestate_loads();
    if(loads!=hook_loads_seen) {
        // D08G8: a load's longjmp can abandon a host guest call
        // (original_call and friends) mid-flight; that call never clears
        // guest_busy, which would refuse every later one.
        hook_loads_seen=loads;camera_world_reset();input_state_loaded();guest_busy=false;
        swim_dir_heading=swim_dir_climb=swim_under_heading=false;   // D09E: the heading to put back was the old state's
    }
    // D08S pause/menus can keep fields advancing without a player update.
    // Do not charge that gap when normal flight resumes.
    if(!gameplay_context())jet_fuel_frame=0;
    // D44A: the steady camera is back before the camera update (normally
    // already at the composition's end).
    if(address==0x8003ade4) replay_quake_restore();
    grounded_water_restore();
    crouch_water_restore(); // D08K11: scoped native crouch water veto, also after loads/Vanilla.
    // D08A13: running steroids hidden from Duke's damage handler come back at
    // the first hook after it.
    steroids_damage_restore();
    // D08O1: hidden fire comes back at the next player-update step, an
    // animation start or the camera update, whichever runs first. Routines
    // the swim handler calls before its fire test (0x80076330) must not.
    if(address==0x80055e80 || address==0x800493a4 || address==0x8003ade4) swim_fire_restore(address);
    if(address==0x800493a4) fire_cross_restore();   // D12H: before the upper-body code reads the lent pose
    if(address==0x80055e80 || address==0x800493a4 || address==0x8003ade4) ceiling_catch_restore();
    // D09E: the surface stroke's heading lives only inside the swim handler.
    if(address==0x80055e80 || address==0x8003ade4) swim_dir_restore();
    // D08O2A: the swim arm aim lives only inside Duke's model build.
    if(address==0x80055e80 || address==0x800493a4 || address==0x8003ade4 ||
       address==0x800455bc || address==0x800411b8) {swim_aim_restore();climb_aim_return();climb_aim_set=false;}
    // D08A8: steroids hidden from the status bar's armor element come back
    // after it, whatever the mode is by then.
    if(address==0x8001fc44 || address==0x800b4d9c) steroids_hud_restore();
    if (!input_modernized()) return;
    if(address==0x800493a4) ceiling_catch_hide(cpu);   // D08J4A
    steroids_death_clear(); // D08A14
    dynamite_track(); // D08A12
    const auto& f=input_snapshot(Context::Gameplay);
    if((address==0x8005a210 || address==0x800493a4) && cpu->gpr[4]==player && !f.held[interact])
        piano_use_held=false;
    uint32_t ra=cpu->gpr[31], sp=cpu->gpr[29];
    if (sp<0x80010100 || sp>0x801ffff0 || (sp&3)) {head_restore();return;}
    if(address==0x800b4d9c) title_vista_projection(cpu,ra);
    if(address==0x8006276c || address==0x80062b48 || address==0x8002ffec) {draw_distance_apply(cpu,address,ra);if(address==0x8002ffec) pole_visibility_draw(cpu,ra);return;}
    if(address==0x80076330) {apartment_switch_query(cpu);mirror_use_query(cpu);return;}
    if(address==0x80081a48) {valve_key_closed(cpu);pickup_flash_begin();pickup_select_begin(cpu);steroids_pickup(cpu);apartment_pickup(cpu);return;}
    if(address==0x80051cf0) {fire_cross_obstacle_refuse(cpu,ra);auto_climb_action(cpu,ra);sidearm_obstacle_action(cpu,ra);push_obstacle_action(cpu,ra);return;}
    if(address==0x80051890) {fire_cross_restore();auto_climb_cross_restore();push_idle_action(cpu,ra);door_click_action(cpu,ra);jewel_device_action(cpu);crystal_order_action(cpu);opened_lock_action(cpu);return;}
    if(address==0x800455bc) {
        swim_plunge_begin(cpu);
        // D08O1: the ground weapon-selection point (0x80058120) is not reached
        // in the original swim states; their handler entry takes its place.
        if(cpu->gpr[4]==player && ra==0x8004b5bc && swim_weapon_ready()) select_weapon(cpu);
        swim_fire_hide(cpu,ra);
        swim_dir_begin(cpu,ra);
        return;
    }
    if(address==0x80055e80) {shimmy_dispatch(cpu);jet_cutout_prestate(cpu,ra);crouch_landing_finish(cpu,ra);grounded_water_transition(cpu,ra);return;}
    if(address==0x800411b8) {grab_pull_update(cpu);crouch_walk_pose(cpu);walk_look_pose(cpu);tp_kick_pose(cpu);shimmy_tell_pose(cpu);shimmy_pose_apply(cpu);mantle_flow_late(cpu);shimmy_pose_yield();onehand_pullup_pose(cpu);ladder_entry_pose(cpu);climb_catch_late(cpu);climb_exit_late(cpu);wall_climb_pose(cpu);pole_climb_pose(cpu);armed_hang_pose(cpu);monitor_use_pose(cpu);prayer_update(cpu);swim_dir_draw(cpu,ra);swim_aim_begin(cpu,ra);climb_aim_begin(cpu,ra);return;}
    if(address==0x8002b9f4) {
        // The original level teardown destroys these records. Forget host
        // ownership before their addresses can be reused by another scene.
        bool reset_caller=false;
        for(uint32_t r:{0x8001b510u,0x8001b8a0u,0x800222a8u,0x80025474u,0x800270d0u,0x80028594u})reset_caller|=ra==r;
        if(cpu->gpr[4]==1 && reset_caller && psx_mod_read_word(ra-8)==0x0c00ae7d) {
            camera_world_reset(); // also a same-level restart/new game, not just a new overlay
            hidden_enemies.clear();monsters_hidden=false;hidden_table=hidden_count=0;
        }
        return;
    }
    if (address==0x800493a4) {
        // D38: native use selector 800515d0 selects pose 277 for class 2.
        // Current LEVEL01 piano is type 102, actor kind 16. The initializer
        // is reached only after native contact/alignment and committed use.
        // Observe it without changing animation, callback, or equipment state.
        const uint32_t piano=psx_mod_read_word(player+0x290);
        if(cpu->gpr[4]==player && ra==0x8005a3a0 &&
           psx_mod_read_half(player+0x60)==277 && psx_mod_read_half(player+0x68)==0 &&
           psx_mod_read_byte(player+0x22c)==0 && psx_mod_read_byte(player+0x22d)==0 &&
           psx_mod_read_byte(player+0x3b8)==0 && (psx_mod_read_word(player+0x224)&0x40) &&
           piano>=0x800e0000 && piano<=0x801fff80 && !(piano&3) &&
           psx_mod_read_half(piano+0x2c)==102 && psx_mod_read_byte(piano+0x19)==16 &&
           player_identity_ready() && identity_tag==4 && !piano_use_held) {
            piano_use_held=f.held[interact];
            piano_sound(int32_t(psx_mod_read_word(piano+4)),
                        int32_t(psx_mod_read_word(piano+8)),int32_t(psx_mod_read_word(piano+12)));
        }
        if(std::getenv("DNTTK_TRAVERSAL_TRACE") && cpu->gpr[4]==player && psx_mod_read_half(player+0x60)==96)
            std::fprintf(stderr,"ttk-standing ra=%08x track=%u active=%d dir=%.2f/%.2f frame=%llu/%llu epoch=%llu/%llu state=%u/%u flags=%08x player=%08x identity=%d aim=%d crouch=%d\n",ra,psx_mod_read_half(player+0x68),f.active,f.move_x,f.move_y,(unsigned long long)f.sequence,(unsigned long long)camera_frame,(unsigned long long)f.epoch,(unsigned long long)camera_epoch,psx_mod_read_byte(player+0x22c),psx_mod_read_byte(player+0x22d),psx_mod_read_word(player+0x224),psx_mod_read_word(player),player_identity_ready(),f.held[original_aim],f.held[crouch]);
        if(cpu->gpr[4]==player && (ra==0x8005a3a0 || ra==0x8005a4d0 || ra==0x8005a490 || ra==0x8005a520 || ra==0x8005a548))
            grounded_water_gait();
        crouch_landing_start(cpu,ra);
        kick_convert(cpu,ra);
        tp_kick_convert(cpu,ra);
        // Original lower-body initializer, after the game accepted jump from
        // normal ground. Keep its 96 preparation and clearance choice intact.
        // D08Z7: a held jump can land and take off again in one update, so
        // the last camera sample is still the live jump camera, not ground.
        const bool landed_ground=jump_camera && camera_frame && camera_epoch==f.epoch &&
            within_frame(f.sequence,camera_frame);
        if(cpu->gpr[4]!=player || (ra!=0x8005a3a0 && ra!=0x8005a4d0) || psx_mod_read_half(player+0x60)!=96 ||
           psx_mod_read_half(player+0x68)!=0 || !f.active || !independent_camera() ||
           !(landed_ground || (ground_frame && ground_epoch==f.epoch && within_frame(f.sequence,ground_frame))) ||
           !player_identity_ready() || (psx_mod_read_word(player)&0x20002) ||
           psx_mod_read_byte(player+0x22c)!=0 ||
           (psx_mod_read_byte(player+0x22d)!=0 && !(landed_ground && psx_mod_read_byte(player+0x22d)==9)) ||
           (psx_mod_read_word(player+0x224)&0x202002c1) || f.held[crouch] || f.held[original_aim])return;
        if(takeoff_owned())return;
        takeoff_intent=movement(view_yaw(),f.move_x,f.move_y);
        takeoff_epoch=f.epoch;takeoff_frame=f.sequence;takeoff_valid=true;takeoff_obstacle=false;takeoff_direction=f.move_x || f.move_y;
        if(takeoff_direction)++standing_takeoffs;
    } else if (address==0x8005a210) {
        if(cpu->gpr[4]==player && cpu->gpr[5]==0x800c2754 && ra==0x80041b34) {
            motion_trace(f); // D08AK3
            source_update(); // D08AK3
            walk_look_restore();walk_pace_begin(); // D08AL
            steroids_gait_align(); // D08A55
            push_manual_prepare(cpu);
            // Attached cameras remain original-owned. Resume capture through
            // the authenticated player update, without needing an active input
            // frame or a normal locomotion camera to bootstrap it.
            // Escape sets initial_capture and releases. Recapture must not wait
            // for 0x8003ade4 (absent on alternate camera) or for walk-only
            // state() (anim 70/71 in the turret wade are turns, not gaits).
            if(input_wants_initial_capture() && gameplay_context() && identity())
                input_offer_gameplay_capture();
            if(shallow_land_water() && f.active && !f.held[original_aim] && identity())
                face_view();
            trav_aim_flag_clear(); // D08J8D: the build's fire-request bit, before the game reads it
            weapon_update_sp=sp;weapon_transition_boost=false;quick_takeoff_boost=false;
            shimmy_begin(); // D08AJ3
            ladder_entry_update(); // D08J10
            climb_catch_update(); // D35I3
            pole_pace_update(); // D35I4
            climb_exit_update(); // D35I5
            cheats_update(cpu);
            spawn_update(cpu);
            exit_tunnel_lanterns(cpu); // D45A
            hog_forecourt_props(cpu); // D45B
            unwedge_update(cpu); // D08Z14
            crystal_slots_update(cpu); // D08A43
            crystal_order_update(cpu); // D22H7
            hhg_look_update(); // D08A47
            breathing_update(); // D08O6
            pickup_nudge_update(cpu); // D08A41
            mission_drops_update(cpu); // D24W2
            level_lamps_update(cpu); // D41D
            level_vram_share_update(); // D57F
            steroids_beat(cpu); // D08A10
            heard_voice_update(cpu); // D49I
            console_idle_hold(cpu); // D26K, D53B idle owner
            weapon_feel_update(f.held[fire] && !switch_fire_masked()); // D10H4
            switch_tick(f.held[fire] && !switch_fire_masked()); // D63
            stand_jump_update(); // D08AH3, D08AH4, before anything reads the flight
            grounded_water_gait();
            terrain_update(cpu);
            crouch_landing_track(cpu);
            stance_request(cpu);
            crouch_hull_update(cpu); // D08K2
            crouch_walk_update(cpu); // D08K4
            swim_update(cpu,false);
            jetpack_update(cpu);
            ladder_top_update(cpu);
            pole_climb_update();
            ladder_leap_update();
            jump_walls_update(); // D08Z1, before the ledge helpers read it
            air_grab_update(cpu); // D08AH5, D08AH10, before the helpers ask for E
            ledge_reach_mantle(cpu);
            ledge_reach_retry(cpu);
            ledge_step_up(cpu);
            mantle_glide();
            mantle_upper_restore(); // D08Z2
            ledge_hang_settle();
            hang_fire_update(); // D08J7A; D08J7C: its armed pull-up handoff feeds the retry
            ledge_pullup_retry(cpu); // D08T8
            object_hang_update();
            ceiling_hang_update();
            climb_turn_update(cpu); // D08J6E
            mantle_fire_update(); // D08J7B; D08J8 traversal draw
            door_use_update(cpu); // D08J9
            landing_fire_begin(); // D08AK7
            wall_press_update(cpu); // D71, before the sidearm question can lend Duke
            sidearm_mantle_update(cpu); // D08Z8
            auto_climb_update(); // D24W5
            weapon_pose_guard(); // stuck-weapon backstop
            weapon_ghost_guard();
            air_draw_update(f);
            unsigned animation=psx_mod_read_half(player+0x60);
            // Space may precede direction. An authenticated neutral preparation
            // keeps its input/camera lease, but supplies no Forward until the
            // first direction arrives. Never reset the original animation timer.
            if(animation==96 && takeoff_owned() && !takeoff_direction &&
               (f.move_x || f.move_y) && locomotion_input_ready() &&
               !(psx_mod_read_word(player+0x224)&0x202002c1) &&
               !f.held[crouch] && !f.held[original_aim]) {
                takeoff_intent=movement(view_yaw(),f.move_x,f.move_y);
                takeoff_direction=true;++standing_takeoffs;
            }
            const bool lifted=source_jump(cpu,f); // D08AK3
            // Walking's 53404 handler has no jump branch. Start the same
            // original 96 preparation on a fresh buffered press, before the
            // original animation initializer/events. Running selection stays original.
            const unsigned jet=psx_mod_read_half(player+0x358);
            const bool thrust=(jet&3)==3 && (int16_t)psx_mod_read_half(player+0x35a)>=
                (int32_t)psx_mod_read_word(0x800d21fc);
            // D08Z6: a wall ends the run in 94/95 for about 20 fields.
            // That exceeds the jump buffer, so a press just after contact
            // used to vanish before idle. A fresh grounded manual-run press
            // may enter the same preparation now, using the camera-only
            // stop lease. Do not interrupt landings or other committed moves.
            const bool stopped_run=(animation==94 || animation==95) && manual_jump() &&
                input_running() && psx_mod_read_byte(player+0x22c)==0 &&
                psx_mod_read_byte(player+0x22d)==0 && !psx_mod_read_word(player+0x20c) &&
                lease_ready(true) && identity();
            // D23W: a walk the step probe switched to the run gait (76/78) to
            // climb a step is still a walk: without this its jump was the
            // original running jump 104 (the long jump and its vocal).
            const bool stepped_walk=(animation==76 || animation==78) && !input_running();
            if(!lifted && (((animation==63 || (animation>=72 && animation<=75) || stepped_walk) && movement_ready()) || stopped_run) &&
               independent_camera() && (f.move_x || f.move_y) &&
               !(psx_mod_read_word(player+0x224)&0x202002c1) && !thrust &&
               !f.held[crouch] && !f.held[original_aim] && input_take_jump()) {
                // Neutral jumps use the original idle handler on dry and Modern water ground.
                takeoff_intent=movement(view_yaw(),f.move_x,f.move_y);
                takeoff_epoch=f.epoch;takeoff_frame=f.sequence;takeoff_valid=true;takeoff_obstacle=false;takeoff_direction=true;++standing_takeoffs;
                psx_mod_write_half(player+0x60,96);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
            }
        }
    } else if(address==0x80059db0) {
        throw_quick(cpu,ra); // D08A58
        stance_advance(cpu);
        manual_quick_takeoff(cpu,ra);
        if(!walk_clip_rate(cpu,ra))source_clip_rate(cpu,ra); // D08AL, D08AK3
        pullup_advance(cpu,ra); // D08J7B
        // Only original upper-body equip/stow tracks, with their normal event
        // runner intact. Consume the extra time once per player update: the
        // original runner may call back repeatedly with a remaining delta.
        const unsigned upper=psx_mod_read_half(player+0x74);
        const bool transition=upper==6 || upper==7 || upper==13 || upper==21 ||
            upper==22 || upper==30 || upper==31 || upper==36 || upper==40;
        // E-owned stow must finish before original reach (upper-table bit8).
        // Boost on the ground as well as in flight so armed run→jump→E can
        // clear the weapon before contact and feel like the holstered grab.
        const bool e_stow=input_auto_stow_pending() &&
            (airborne_input_ready() || movement_ready() || locomotion_input_ready());
        // Two-handed stow finishes through original generic blend0/1 AFTER
        // equipment becomes zero. Its table bit8 still blocks the reach at558a0.
        // Keep the E-owned budget through that tail; never skip its events.
        const bool stow_tail=e_stow && psx_mod_read_byte(player+0x3b8)==0 && (upper==0 || upper==1);
        // D08J6A: on a climb the sidearm's draw and stow run 2x and, once
        // fire is let go, its one-arm aim lowering (8/9/11) 4x, so stop,
        // draw, fire and climb on feel quick. Held fire keeps the original rate.
        const bool climb_lowering=climb_weapon_ready() && !f.held[fire] && (upper==8 || upper==9 || upper==11);
        // D08J7B: the queued draw on landing after a mantle runs 2x too,
        // with the generic blend (0/1) a two-handed draw starts with.
        // D08J8: the sidearm drawn inside a climb over a lip comes out 4x.
        const bool trav_draw=trav_drawn && transition && trav_weapon_ready();
        const bool trav_lower=sidearm_lowering && transition;   // D08AK9: down with the view's 170 ms drop
        const bool climb=climb_lowering || trav_draw || trav_lower || (climb_weapon_ready() && (transition || upper==3 || upper==0)) ||
            ((mantle_draw_boost || idle_draw_boost) && (transition || upper==0 || upper==1)); // D53B: the idle redraw too
        // D08A36: a switch in a jump or fall runs 2x, with the generic blend
        // (0/1) between stow and draw (the D08J7B rule), so the new weapon is
        // ready while Duke is still in the air (1x took the whole jump).
        const bool air_switch=airborne_shot_ready() && !roll_state_early() && (transition ||
            ((upper==0 || upper==1) && psx_mod_read_byte(player+0x3b8)==0 && psx_mod_read_byte(player+0x3ba)!=0));
        // D63: the eye view's switch runs its holster, empty hands and draw
        // within the drop and rise (switch_track_factor, switch_motion.inc);
        // the faster of that and the rules above applies.
        const double switch_k=switch_track_factor(upper);
        const bool native_rule=(transition || stow_tail || climb || air_switch) && (movement_ready() || e_stow || climb || air_switch);
        if(!weapon_transition_boost && (native_rule || switch_k>0) &&
           cpu->gpr[4]==player+0x74 && cpu->gpr[5]==player && ra==0x8005a5a8 &&
           cpu->gpr[7]==1 && cpu->gpr[6]==weapon_update_sp-0x2e) {
            int delta=(int16_t)psx_mod_read_half(cpu->gpr[6]);
            if(delta>0 && delta<=4096) {
                // 4x finishes E stow inside the flight window without skipping
                // original upper events (8x left upper stuck on jump poses).
                const double k=native_rule ? (trav_lower?3.0:e_stow || climb_lowering || trav_draw?4.0:climb || air_switch?2.0:1.5) : 1.0;
                const double use=std::max(k,switch_k);
                if(use>1) {
                    psx_mod_write_half(cpu->gpr[6],(uint16_t)std::min(4096L,std::lround(delta*use)));weapon_transition_boost=true;
                    if(switch_k>k) ++switch_track_boosts;
                }
            }
        }
        // D08J8D: held fire in the mantles 134-139 puts the fire track on the gun arm.
        if(!weapon_transition_boost && cpu->gpr[4]==player+0x74 && cpu->gpr[5]==player && ra==0x8005a5a8 &&
           cpu->gpr[7]==1 && cpu->gpr[6]==weapon_update_sp-0x2e)
            trav_fire_drive(upper,f.held[fire] && !f.held[holster] && !switch_fire_masked());
        // D10H4: WEAPON FEEL RETRO runs a press's raise and fire track
        // faster until its round leaves; D10H6 paces held fire to EDuke32's
        // tics. The original runs every event.
        if(!weapon_transition_boost && cpu->gpr[4]==player+0x74 && cpu->gpr[5]==player && ra==0x8005a5a8 &&
           cpu->gpr[7]==1 && cpu->gpr[6]==weapon_update_sp-0x2e) {
            const int delta=(int16_t)psx_mod_read_half(cpu->gpr[6]);
            int feel=delta>0 && delta<=4096 ? weapon_feel_delta(upper,delta,f.held[fire] && !switch_fire_masked()) : delta;
            if(feel>=0 && feel<=4096)feel=trav_fire_wrap(feel); // D08J8: the driven track loops
            if(feel>0 && feel<=4096)feel=landing_fire_loop(upper,feel,f); // D08AK7
            if(feel!=delta && feel>=0 && feel<=4096) {
                psx_mod_write_half(cpu->gpr[6],(uint16_t)feel);weapon_transition_boost=true;++feel_boost_updates;
            }
        }
    } else if (address==0x80048410) {
        if(cpu->gpr[4]==player && ra==0x8004b634)wall_slide_live=false;   // D71B: planned below, per update
        landing_steady(cpu,ra,f); // D08Z14
        push_manual_dispatch(cpu,ra);
        if(cpu->gpr[4]==player && ra==0x8004b634)push_face_restore();
        if(push_wait_stand(cpu,ra)) {source_stop();source.gait=false;return;} // D08T14
        if(cpu->gpr[4]==player && ra==0x8004b634)grounded_water_gait();
        if(crouch_water_dispatch(cpu,ra))return;
        const bool landed=landing_recover(cpu,ra,f) || landing_rejump(cpu,ra,f); // D08Z3, D08Z11
        source_dispatch(cpu,ra,f); // D08AK3
        if(landed)return;
        // Switch only the two ordinary walk/run gait pairs, at the original
        // locomotion dispatcher. Restart their original animation just as the
        // transition routine does; retain root delta and all collision handling.
        unsigned animation=psx_mod_read_half(player+0x60);
        const bool wade_turn=locomotion_input_ready() && (animation==70 || animation==71);
        if(cpu->gpr[4]!=player || ra!=0x8004b634 ||
           !(movement_ready() || wade_turn) ||
           f.held[original_aim] || f.held[jump] || !(f.move_x || f.move_y))return;
        step_dispatch=false;
        if(!input_running() && (animation==63 || animation==72 || animation==74 || animation==76 || animation==78))
            step_dispatch=terrain_step_probe(cpu);
        if(!wade_turn && !source.gait)wall_slide_plan(cpu,movement(view_yaw(),f.move_x,f.move_y),f.held[interact]);   // D71B
        const bool run=input_running() || step_dispatch;
        if((animation==70 || animation==71) && (f.move_x || f.move_y)) {
            psx_mod_write_half(player+0x60,run?76:72);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
            ++speed_changes;
        }
        if(step_dispatch && animation==63) {
            psx_mod_write_half(player+0x60,76);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
        }
        if((run && (animation==72 || animation==74)) || (!run && (animation==76 || animation==78))) {
            // Immediate frame-0 restart (original transition). Plant-aligned delay
            // felt laggy and still clunked; soft mid-stride phase reuse froze pose.
            // Shift-run plant SFX silencing is deferred low-priority (D27).
            // D08AL: from a walk of ours, the run whose first frame has his boots.
            psx_mod_write_half(player+0x60,run && walk_state.live?(walk_run_second(walk_step_phase())?78:76):run?animation+4:animation-4);
            psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
            ++speed_changes;
        }
    } else if (address==0x8003ebf4) {
        steroid_air_time(cpu,ra);   // D08Z12, before every other hook at this entry
        source_air_time(cpu,ra);    // D08AK3
        if(std::getenv("DNTTK_TRAVERSAL_TRACE") && cpu->gpr[4]==player)
            std::fprintf(stderr,"ttk-jump ra=%08x anim=%u state=%u/%u flags=%08x had=%d gap=%llu epoch=%llu/%llu\n",ra,psx_mod_read_half(player+0x60),psx_mod_read_byte(player+0x22c),psx_mod_read_byte(player+0x22d),psx_mod_read_word(player+0x224),had_movement,(unsigned long long)(f.sequence-movement_frame),(unsigned long long)f.epoch,(unsigned long long)intent_epoch);

        // D08Z7: the vertical jump 97 of an owned takeoff. When original
        // clearance refused a directional takeoff, its small drift along Duke's
        // facing (it shows on the descent) points where the player pressed
        // instead, so a blocked backward jump never travels forward. Manual
        // style steers it like any other jump, capped at that drift (at least
        // the walking-fall floor): jump, then hold S, and Duke comes down
        // behind, not in front. Original gravity, height and swept collision;
        // with no key held Space alone keeps the original drift.
        if(cpu->gpr[4]==player && ra==0x80055bc4 && f.active && psx_mod_read_half(player+0x60)==97 &&
           psx_mod_read_byte(player+0x22c)==9 &&
           !(psx_mod_read_word(player)&0x20002) && !(psx_mod_read_word(player+0x224)&0x20000200) && identity()) {
            if(psx_mod_read_byte(player+0x22d)==0) {
                vertical_steer=false;
                if(takeoff_owned() && !f.held[original_aim]) {
                    if(takeoff_direction) {
                        auto v=redirect((int32_t)psx_mod_read_word(player+0x1f4),
                                        (int32_t)psx_mod_read_word(player+0x1fc),takeoff_intent);
                        psx_mod_write_word(player+0x1f4,(int32_t)std::lround(v.x));
                        psx_mod_write_word(player+0x1fc,(int32_t)std::lround(v.z));
                        ++blocked_drifts;
                    }
                    vertical_steer=true;vertical_epoch=f.epoch;
                    vertical_cap=std::max(std::hypot((double)(int32_t)psx_mod_read_word(player+0x1f4),
                                                     (double)(int32_t)psx_mod_read_word(player+0x1fc)),air_cap_floor);momentum_begin(flight_velocity());
                }
            } else if(vertical_steer && vertical_epoch==f.epoch && manual_jump() && !stand_push_owned() && !f.held[original_aim]) {
                manual_air_steer(f,vertical_cap);
            }
            return;
        }
        // Directional-jump ballistic update: initial takeoff is 9/0 before 9/9.
        // Latch the last supported movement
        // direction once, before original gravity, swept collision and integration.
        // Subsequent impacts retain their own velocity; no air steering/reinjection.
        // D08Z: the E reach 109 keeps the same ballistic update; only the
        // manual style's air steering acts on it.
        if(jet_fall_drive(cpu,ra,f))return;   // D08AH2
        const bool reach_steer=psx_mod_read_half(player+0x60)==109 && manual_jump();
        if (cpu->gpr[4]!=player || ra!=0x80055934 || !f.active ||
            (psx_mod_read_half(player+0x60)!=98 && psx_mod_read_half(player+0x60)!=103 && psx_mod_read_half(player+0x60)!=104 &&
             !reach_steer && !(psx_mod_read_half(player+0x60)==108 && short_fall && terrain_epoch==f.epoch)) ||
            (psx_mod_read_word(player)&0x20002) ||
            (psx_mod_read_word(player+0x224)&0x20000200) ||
            psx_mod_read_byte(player+0x22c)!=9 ||
            (psx_mod_read_byte(player+0x22d)!=9 && psx_mod_read_byte(player+0x22d)!=0) ||
            psx_mod_read_word(camera+0xa4)!=player || psx_mod_read_word(player+0x7d4)!=camera ||
            !identity()) return;
        if(reach_steer) {manual_air_control(f);return;}
        if(psx_mod_read_half(player+0x60)==108) {
            if(fall_velocity_pending) {
                auto v=redirect((int32_t)psx_mod_read_word(player+0x1f4),
                                (int32_t)psx_mod_read_word(player+0x1fc),flight_intent);
                const double magnitude=std::hypot(v.x,v.z);
                double speed=fall_speed>0?fall_speed:(fall_walking?std::min(magnitude,walk_off_speed()):magnitude);
                // D08L: never above the running jump (10085) or walking's 2048.
                // The stride estimate can spike to its 14000 clamp at a run
                // start; a ledge departure must not outreach the original jump.
                speed=std::min(speed,fall_walking?walk_off_speed():10000.0);
                if(magnitude>0) {v.x*=speed/magnitude;v.z*=speed/magnitude;}
                psx_mod_write_word(player+0x1f4,(int32_t)std::lround(v.x));
                psx_mod_write_word(player+0x1fc,(int32_t)std::lround(v.z));
                fall_velocity_pending=false;
                manual_air_seed();
            }
            manual_air_control(f);
            return;
        }
        // D08Z6: a blocked running request takes the standing 97 -> 98
        // clearance path. Its small horizontal initializer must not also cap
        // manual air steering for the whole flight. Only after terrain_update
        // has accepted clearance, allow held run input to build toward the
        // ordinary running speed. Keep the original vertical arc and sweep.
        const bool cleared_run=delayed_takeoff && terrain_epoch==f.epoch &&
            takeoff_owned() && takeoff_direction && manual_jump() && input_running() &&
            (f.move_x || f.move_y) && !f.held[original_aim] &&
            !psx_mod_read_word(player+0x20c);
        if(delayed_takeoff && terrain_epoch==f.epoch) {
            psx_mod_write_word(player+0x1f8,delayed_vertical);delayed_takeoff=false;
        }
        swim_ledge_ballistic(f);
        if(flight_valid && flight_epoch!=f.epoch) flight_valid=false;
        const bool standing=psx_mod_read_half(player+0x60)==98;
        const bool fresh=standing ? takeoff_owned() && takeoff_direction : had_movement && intent_epoch==f.epoch &&
            within_frame(f.sequence,movement_frame);
        // Own the flight lease even if Mouse2 is still held. View-aim clears
        // original_aim only while movement_ready; once airborne that clears
        // and the physical button returns, which used to skip flight_valid and
        // block E-owned airborne stow/ladder grabs. Keep aim's original jump
        // arc: only redirect ballistic velocity when aim is not held.
        ledge_reach_arm(f);
        sidearm_reach(cpu,f); // D08Z8 revisions 4-5
        if(!flight_valid && fresh) {
            input_take_jump(); // A committed launch cannot leave a second buffered press.
            flight_intent=standing?takeoff_intent:intent;flight_epoch=f.epoch;flight_valid=true;
            if(!f.held[original_aim]) {
                auto v=redirect((int32_t)psx_mod_read_word(player+0x1f4),
                                (int32_t)psx_mod_read_word(player+0x1fc),flight_intent);
                psx_mod_write_word(player+0x1f4,(int32_t)std::lround(v.x));
                psx_mod_write_word(player+0x1fc,(int32_t)std::lround(v.z));++jumps;
            }
            source_launch(); // D08AK3
            manual_air_seed();
            if(cleared_run) {
                air_cap=std::max(air_cap,10000.0);
                manual_air_control(f);
            }
        } else manual_air_control(f);
    } else if (address==0x8002a7fc) {
        min_boom_restore();
        // Normal camera's final orientation conversion after position collision.
        // Supply the requested view matrix to its original quaternion/smoothing
        // path, so a shortened/sideways boom cannot pin look-at yaw to the wall.
        if (!orbit_valid || !camera_lease_ready() || !identity() ||
            cpu->gpr[18]!=camera || sp!=orbit_sp-0xb8-0xa8) return;
        const bool smooth=ra==0x80029220 && cpu->gpr[4]==sp+0x18 && cpu->gpr[5]==sp+0x68;
        const bool direct=ra==0x8002920c && cpu->gpr[4]==camera && cpu->gpr[5]==camera+0x54;
        if (!smooth && !direct) return;
        view_matrix(cpu->gpr[4]);++orientations;
        // D10I: s3 is the step toward this view (of 4096); all of it.
        if(smooth && clear_lens_rigid()) cpu->gpr[19]=4096;
    } else if (address==0x8004ac08) {
        jet_clearance_step(cpu);
    } else if (address==0x80058120) {
        // Immediately after original heading update; before original aim/model work.
        if (cpu->gpr[4]==player && ra==0x80041c44) {
            door_fire_window_end(); // D08J9: before anything reads the use state
            sidearm_loan_close(); // D08Z8: the weapon back before anything reads it
            fire_cross_restore(); // D08Z13
            auto_climb_cross_restore(); // D24W5
            god_mode_update(); // after this update's mode-10 fuel drain, before the HUD
            jet_post_update(cpu);
            bio_mask_boundary(true);
            select_weapon(cpu);
            freezer_strike_update(cpu);
            freezer_update(cpu);   // D77: his own kick at a frozen enemy, before the kicks' update
            kick_update(cpu);
            tp_kick_update(cpu);
            action_log_update();
            body_faces_view=facing_ready();   // D10I (late_heading)
            if(body_faces_view)face_view();
            prayer_face();   // D22H10
        }
    } else if (address==0x80097a44) {
        // D08J6B: on a climb the head's look-at takes the clamped view direction.
        if (ra==0x80097f28 && climb_aim_direction(cpu)) {++climb_look_aims;return;}
        // Existing upper-body aim path only. Replace its direction argument,
        // never persistent auto-aim state, model flags, or body pitch.
        if (ra!=0x80097f28 || cpu->gpr[18]!=player || cpu->gpr[5]!=player+0x124 ||
            cpu->gpr[4]<0x1f800000 || cpu->gpr[4]>0x1f8003e0 || (cpu->gpr[4]&31) ||
            psx_mod_read_byte(player+0x3b8)!=2 || !(presentation_ready() || armed_pullup_view_aim())) return;
        if (!presentation_vector) presentation_vector=psx_mod_alloc_guest_memory(16,16);
        if (!presentation_vector) return;
        int32_t dir[3];
        for(int i=0;i<3;++i) dir[i]=(int32_t)(int16_t)psx_mod_read_half(camera+12+2*i);
        if(free_look.active) {
            double eye[3],forward[3];free_look_aim(eye,forward);
            for(int i=0;i<3;++i)dir[i]=(int32_t)std::lround(forward[i]);
        }
        // D08K6: the chest (depth 2, 0x1f800040) stays hunched when firing crouched.
        if(cpu->gpr[4]==0x1f800040) crouch_fire_direction(dir);
        for(int i=0;i<3;++i) psx_mod_write_word(presentation_vector+4*i,dir[i]);
        cpu->gpr[5]=presentation_vector;
        ++arms;
    } else if (address==0x8002a038) {
        min_boom_restore();
        first_person_follow(cpu,ra,sp);
        first_person_unsolved_eye(cpu,ra,sp);
        first_person_solved_eye(cpu,ra,sp);
        // Native solver has already checked the requested position. Its delta
        // is now in view space. Enter a constraint immediately; ease only the
        // outward boom, never yaw/pitch or the player's preferred distance.
        if(tight_camera_enabled() && fp_blend==0 && orbit_valid && camera_lease_ready() &&
           sp==orbit_sp-0xb8 && (ra==0x8003af40 || ra==0x8003af60 || ra==0x8003af80) && identity()) {
            if(ra==0x8003af40) {
                double target[3];
                if(pivot(target)) {
                    double current=0;
                    const double forward[]={std::sin(inspection_yaw())*std::cos(inspection_pitch()),std::sin(inspection_pitch()),std::cos(inspection_yaw())*std::cos(inspection_pitch())};
                    for(int i=0;i<3;++i) current+=(target[i]-(int32_t)psx_mod_read_word(sp+0x28+4*i))*forward[i];
                    tight_distance=std::max(0.0,current-(int32_t)psx_mod_read_word(sp+0x20));
                    tight_compressed=tight_distance<radius-96;
                    if(tight_compressed && (int32_t)psx_mod_read_word(sp+0x20)>16) tight_hold_until=f.sequence+8;
                }
            }
            if(tight_compressed) cpu->gpr[5]=1;
            if(ra==0x8003af80 && (int32_t)cpu->gpr[4]<0) {
                if(f.sequence<tight_hold_until) cpu->gpr[4]=0;
                else cpu->gpr[5]=tight_return_rate;
            }
        } else if(!tight_camera_enabled() && clear_lens_enabled() && fp_blend==0 && orbit_valid &&
                  camera_lease_ready() && identity()) {
            // D10F1: a clear lens on the orbit axis replaces the native solve's result.
            clear_lens_follow(cpu,ra,sp);
        }
    } else if (address==0x8008ba30) {
        widescreen_hud_begin(ra);
        keyed_icons_begin(cpu);
        gadget_hud(cpu);
        ammo_hud(cpu);
        hud_border_begin();
    } else if (address==0x8001fc44) {
        widescreen_hud_restore();
    } else if (address==0x800b4d9c) {
        widescreen_hud_restore();
        widescreen_view_rect(ra);
        first_person_projection(cpu,ra);
    } else if (address==0x800348d8) {
        // An actor entry is a boundary even if the previous draw was interrupted.
        // Reflections and foreign actors must never inherit a primary joint owner.
        limb_scope_end(cpu);weapon_live=false;weapon_duke_draw=false;
        if(mirror_duke_drawing)fade_restore(cpu);
        actor_blend_begin();   // D39H: no actor starts with the look of the one drawn before
        mirror_duke_drawing=cpu->gpr[5]==player && ra==0x8003816c &&
            input_modernized() && identity();
        // The main draw consumes the flame bit before the mirror pass
        // (0x8003816c). Re-arm native flames for each draw of the running pack.
        if(cpu->gpr[5]==player && jet_flight_live && jetpack_flying_early() &&
           input_modernized() && !jetpack_classic() && identity() &&
           psx_mod_read_word(camera+0xa4)==player && psx_mod_read_word(player+0x7d4)==camera)
            psx_mod_write_word(player+0x224,psx_mod_read_word(player+0x224)|0x82000000u);
        // Original actor draw (a0 camera, a1 actor) from the object-list loop.
        actor_drawing=true;actor_draw_sp=cpu->gpr[29];
        // D42: a dying Duke is drawn from the second object loop (0x800376c0,
        // its list step returns to 0x80037724); the death eye owns that draw.
        duke_drawing=cpu->gpr[4]==camera && cpu->gpr[5]==player && (ra==0x8003769c || (ra==0x8003771c && death_eye_state()));
        third_body_drawing=duke_drawing;
        duke_shade_draw(duke_drawing || mirror_duke_drawing);   // D41AF: before anything reads his light
        weapon_draw_bounds(duke_drawing && fp_blend>0 && identity(),false);
        if(duke_drawing && fp_blend==0) replay_body_camera(true);   // D10I: until the next list step
        {
            // D17: the live evaluation is kept for render replay workers;
            // lease_ready() itself must not be called again (state() has effects).
            const bool lease_cam=render_override ? override_lease_cam : camera_lease_ready();
            if(!render_override && duke_drawing) last_lease_cam=lease_cam;
            first_person_draw(duke_drawing && identity(),psx_mod_read_word(camera+0xa4)==player && lease_cam);
        }
    } else if (address==0x8001ca4c) {
        if(ra==0x80038184 && mirror_duke_drawing) {
            fade_restore(cpu);mirror_duke_drawing=false;duke_shade_restore();
        }
        // Next object-list step after Duke's draw returns: the head joint flag is cleared.
        // D36H9: the same list iterator also runs inside an actor draw (ra
        // 0x80075810 in the ledge hang, below the loop's stack frame). That
        // call is not a list step and must not end Duke's draw ownership.
        const bool nested=actor_drawing && cpu->gpr[29]<actor_draw_sp;
        if(!nested) {duke_drawing=false;actor_drawing=false;duke_shade_restore();}
        if(ra==0x8007fe78) pickup_select_end(); // D08A9: after the pickup dispatcher
        if(ra==0x800376b4 || ra==0x80037724) {third_body_drawing=false;head_restore();weapon_draw_bounds(false,true);}
    } else if (address==0x800b4d2c) {
        first_person_ladder_near(cpu,ra);
        camera_target_near(cpu,ra);
    } else if (address==0x800292a0) {
        first_person_weapon_joint(cpu,ra);
        view_locked_transform(cpu,ra);   // D08A53: after the joint's matrix is chosen
        if(ra==0x80034c6c) {third_person_mesh_begin(cpu);third_person_near_fade(cpu);}
    } else if (address==0x80033e40 || address==0x800341e4 || address==0x80033f5c) {
        first_person_weapon_attached(cpu,address,ra);
    } else if (address==0x8003ade4) {
        min_boom_restore();
        if (cpu->gpr[4]!=camera || cpu->gpr[5]!=player || ra!=0x80025ee8) return;
        earthquake_tremor_mask(); // D44C
        // D11E1 developer test (nowater): this update sees the native water
        // query's no-water result; the game's own update writes the plane again.
        if(input_test_no_water() && identity()) psx_mod_write_word(player+0x834,0x40000000u);
        const bool ident=identity();
        // A different authenticated level is a different world, even if no
        // normal-camera callback ran during the intervening loading screen.
        static uint32_t camera_level_tag;
        if(ident && camera_level_tag!=identity_tag) {
            camera_level_tag=identity_tag;camera_world_reset();
        }
        if(input_wants_initial_capture() && ident && gameplay_context() &&
           (state() || state(true) || swim_lease_ready())) input_offer_gameplay_capture();
        unsigned animation=psx_mod_read_half(player+0x60);
        if(!takeoff_owned() || (animation!=96 && animation!=97 && animation!=98)) {takeoff_valid=false;takeoff_direction=false;}
        // Continue the camera only from a live lease on the previous camera update.
        if(!jump_animation(animation)) jump_camera=false;
        else if(!jump_camera && orbit_valid && camera_frame && camera_epoch==f.epoch &&
                within_frame(f.sequence,camera_frame)) jump_camera=true;
        if (!camera_eligible() || !ident) {
            const auto reason=!input_modern_controls()?PerspectiveReason::Legacy:!ident?PerspectiveReason::Identity:
                psx_mod_read_half(0x800bcbb0)!=1 || psx_mod_read_half(0x800d2540)?PerspectiveReason::Frontend:
                psx_mod_read_word(camera+0xa4)!=player?PerspectiveReason::Scripted:PerspectiveReason::Unsupported;
            lease_refuse_trace(perspective_reason(reason),ident);
            free_look={};distance_seen=f.distance_total;distance_epoch=f.epoch;camera_frame=0;walking=false;orbit_valid=false;look.reset();
            first_person_release(reason);return;
        }
        if (flight_epoch!=f.epoch || (psx_mod_read_half(player+0x60)!=98 && psx_mod_read_half(player+0x60)!=103 && psx_mod_read_half(player+0x60)!=104 && psx_mod_read_half(player+0x60)!=105 && psx_mod_read_half(player+0x60)!=109 && !(short_fall && psx_mod_read_half(player+0x60)==108))) flight_valid=false;
        if(first_map())apartment_patch_install();
        const bool acquiring=!orbit_valid;
        orbit_begin(sp);
        if(!orbit_valid) first_person_release(independent_camera()?PerspectiveReason::Orbit:PerspectiveReason::Original);
        else {
            const unsigned ticks=fp_frame && f.sequence>fp_frame ? unsigned(std::min<uint64_t>(f.sequence-fp_frame,4)) : 1;
            pole_visibility_update();
            first_person_update(f,ticks,acquiring);fp_frame=f.sequence;
        }
        if(f.active && gameplay_context() && shallow_land_water_early() && !f.held[original_aim])face_view();
        if(camera_frame && camera_epoch==f.epoch) frame_window_note(f.sequence-camera_frame);
        else frame_window_reset();
        camera_frame=f.sequence; camera_epoch=f.epoch; ++cameras;
        if(f.active && swim_lease_ready()) {
            swim_frame=f.sequence;swim_epoch=f.epoch;
            swim_update(cpu,true);
        }
        // D08Z7: the original also takes a held or repeated jump straight out
        // of a landing (105/106) or a wall bump (94/95). Those are settled
        // ground poses with camera-only leases; without a sample here the
        // takeoff was unowned and 98 left along Duke's facing (a forward jump
        // with S held).
        if((state() && (animation==63 || (animation>=72 && animation<=79))) ||
           (state(true) && (landing_pose_anim(animation) || animation==105) &&
            psx_mod_read_byte(player+0x22c)==0 && psx_mod_read_byte(player+0x22d)==0)) {
            ground_frame=f.sequence;ground_epoch=f.epoch;
        }
        // A short run-up can enter jump before a root-motion callback. Keep the
        // verified normal-state input intent fresh independently of gait phase.
        if(state() && (f.move_x || f.move_y) && !f.held[original_aim]) {
            intent=movement(view_yaw(),f.move_x,f.move_y);had_movement=true;
            intent_epoch=f.epoch;movement_frame=f.sequence;
        }
        if (psx_mod_read_half(player+0x60)==63 && !f.move_x && !f.move_y) had_movement=false;
    } else if (address==0x8003aa48) {
        if (!orbit_valid || !camera_lease_ready() || !identity() || cpu->gpr[4]!=camera || ra!=0x8003aeb0 ||
            sp!=orbit_sp-0xb8 || sp<0x80010000 || sp>0x801fffdc || (sp&3) ||
            cpu->gpr[5]!=sp+0x18) {min_boom_restore();return;}
        first_person_constraint();
        // The original minimum re-expands an already collision-solved boom.
        // Let confined third-person views compress instead of pushing the
        // camera back through the obstruction; restore at the next follow hook.
        if(tight_camera_enabled() && fp_blend==0 && psx_mod_read_word(min_boom_word)==min_boom_original) {
            psx_mod_write_word(min_boom_word,256);min_boom_written=true;
        }
        orbit_constraint(cpu->gpr[5]);
    } else if(address==0x80054308) {
        walking=false;
        if(cpu->gpr[4]!=player || (ra!=0x80048a68 && ra!=0x80048ab0) || !movement_ready())return;
        if(f.move_x || f.move_y) {
            intent=movement(view_yaw(),f.move_x,f.move_y);
            auto delta=redirect((int16_t)psx_mod_read_half(player+0xfc),(int16_t)psx_mod_read_half(player+0x100),intent);
            psx_mod_write_half(player+0xfc,(int16_t)std::lround(delta.x));psx_mod_write_half(player+0x100,(int16_t)std::lround(delta.z));
            walking_sp=sp;walking_size=0x20;probe_return=0x8005432c;walking=true;
        }
    } else if (address==0x800539f8) {
        // Mid-depth wade handler (anims 80/81, mode 1), entered from the gait
        // dispatcher's wade cases only. The track advance has already written
        // this update's world-space root; the handler's own 800788e0 collision
        // and position add still follow. Retarget that root to camera-relative
        // WASD at the land pace instead of the clip's forward-only ~22 units.
        // No direction held: keep the original displacement and stop.
        if(cpu->gpr[4]!=player || (ra!=0x8004870c && ra!=0x8004873c && ra!=0x8004876c && ra!=0x8004879c))return;
        if(!mid_wade_input_ready() || (!f.move_x && !f.move_y) || f.held[original_aim])return;
        const auto dir=movement(view_yaw(),f.move_x,f.move_y);
        double length=std::hypot((int16_t)psx_mod_read_half(player+0xfc),
                                 (int16_t)psx_mod_read_half(player+0x100));
        // The wade clip's stride is uneven (6..44 per tick, ~25 average) and,
        // unlike the land handlers, not time-scaled. Keep its rhythm, but at
        // the shared walk/run pace (D08AA; Shift decides as on land).
        const bool run=input_running();
        if(swimming_modern()) {
            const double step=modern_pace_step(run);
            length=std::clamp(length*step/mid_wade_clip_average,step*0.8,step*1.2);
        } else {
            length=std::clamp(length*(run?mid_wade_run_gain:mid_wade_walk_gain),
                              run?mid_wade_run_floor:mid_wade_walk_floor,
                              run?mid_wade_run_ceiling:mid_wade_walk_ceiling);
        }
        psx_mod_write_half(player+0xfc,(int16_t)std::lround(dir.x*length));
        psx_mod_write_half(player+0x100,(int16_t)std::lround(dir.z*length));
        ++moves;
    } else if (address==0x80053500 || address==0x80053404 || address==0x80054218) {
        walking=false;
        bool run=address==0x80053500, stopping=address==0x80054218;
        if (stopping && ((ra!=0x800487c4 && ra!=0x80048810) || cpu->gpr[5]!=63 || cpu->gpr[6]!=4)) return;
        if (cpu->gpr[4]!=player || (!stopping && (run ? (ra!=0x80048664 && ra!=0x800486a8) : (ra!=0x80048620 && ra!=0x800485dc)))
            || !movement_ready()) return;
        // Original 52298/4bc68 set bit 8 on run entry; 539b4 rejects jump
        // until the stride completes at 4b938. A fresh bounded press may remove
        // that animation delay. The original run handler still owns its floor,
        // obstruction, jetpack and takeoff checks; never clear other flags.
        if(run && input_jump_pending() && independent_camera() &&
           (f.move_x || f.move_y) && !f.held[crouch] && !f.held[original_aim] &&
           !(psx_mod_read_word(player+0x224)&0x202002c1))
            psx_mod_write_word(player+0x228,psx_mod_read_word(player+0x228)&~8u);
        if (intent_epoch!=f.epoch) {had_movement=false;intent_epoch=f.epoch;}
        if (f.move_x || f.move_y) {intent=movement(view_yaw(),f.move_x,f.move_y);had_movement=true;movement_frame=f.sequence;}
        else if (!had_movement && !source.gait) return;
        // Continue the original animation's deceleration in the last requested
        // direction. Never revert its tail displacement to actor facing.
        walking_size=run?0x30:0x20; probe_return=stopping?0x80054240:(run?0x80053548:0x80053424);
        if(source_handler_step(f)) {walking_sp=sp;walking=true;++moves;return;}   // D08AK3
        double length=std::hypot((int16_t)psx_mod_read_half(player+0xfc),
                                 (int16_t)psx_mod_read_half(player+0x100));
        if(stopping) {
            // Shorten the animation-driven braking tail; original collision still commits it.
            length*=0.35;gait_frame=0;
        } else if(f.move_x || f.move_y) {
            if(!gait_frame || gait_epoch!=f.epoch || f.sequence-gait_frame>4 || gait_running!=run)
                gait_length=std::max(length,run?80.0:20.0);
            else if(f.sequence!=gait_frame) gait_length=(gait_length+length)*0.5;
            else gait_length=length; // multiple original updates, never replay a cached displacement
            gait_frame=f.sequence;gait_epoch=f.epoch;gait_running=run;length=gait_length;
        }
        const unsigned dt=psx_mod_read_half(player+0xba);
        const double paced=stopping?-1:walk_paced_step();   // D08AL: WALK's own pace, not the clip's
        if(paced>=0) {
            length=gait_length=paced;
            stride_speed=land_walk_speed()*source_rate()*1024/ground_ticks;stride_epoch=f.epoch;
        } else
        if(!stopping && (f.move_x || f.move_y) && dt>0 && dt<=64) {
            if(landing_epoch==f.epoch && f.sequence<=landing_until && fall_speed>0) {
                // The original landing starts with a running stride even for
                // walking. Bridge its first few updates at the owned approach
                // speed; no position write and no extension after release.
                length=fall_speed*dt/1024.0;gait_length=length;
            } else if(!step_dispatch && !small_landing && run==input_running()) {
                stride_speed=std::clamp(length*1024.0/dt,0.0,run?14000.0:4096.0);
                stride_epoch=f.epoch;
            }
        }
        if(paced<0 && step_dispatch && !input_running()) {
            length=std::min(length,20.0);gait_length=length;
        }
        Vec2 delta{length*intent.x,length*intent.z};
        // D71B: along a plain wall, the share of the request that runs along it.
        if(!stopping && wall_slide_live) {
            delta={length*wall_slide_share*wall_slide_dir.x,length*wall_slide_share*wall_slide_dir.z};
            ++wall_slide_moves;
        }
        if(paced>=0)delta=walk_paced_round(delta);
        psx_mod_write_half(player+0xfc,(int16_t)std::lround(delta.x));
        psx_mod_write_half(player+0x100,(int16_t)std::lround(delta.z));
        walking_sp=sp; walking=true; ++moves;
    } else if (address==0x800780b4) {
        // Standing preparation's original 375-unit clearance query. Rotate
        // vector AND endpoint; original room/headroom/wall tests still decide.
        if(cpu->gpr[4]==player && ra==0x8007985c && cpu->gpr[5]==sp+0x10 &&
           psx_mod_read_word(sp+0x44)==0x800549c4 && directional_takeoff_ready()) {
            auto v=redirect((int32_t)psx_mod_read_word(sp+0x10),
                            (int32_t)psx_mod_read_word(sp+0x18),takeoff_intent);
            int32_t x=std::lround(v.x),z=std::lround(v.z);
            psx_mod_write_word(sp+0x10,x);psx_mod_write_word(sp+0x18,z);
            psx_mod_write_word(sp+0x30,psx_mod_read_word(player+4)+x);
            psx_mod_write_word(sp+0x38,psx_mod_read_word(player+12)+z);
            return;
        }
        // The original run-jump helper looks 1024 units ahead and postpones
        // takeoff until the edge. Modern jump means jump now. Probe the current
        // support instead; original jump selection, gravity and swept collision
        // still run. This caller is not the actual movement collision query.
        // D08Y: except before a real gap. The levels are built around that
        // postponement (Duke leaps from the lip: the slot-5 gap is ~200 units
        // too long for a takeoff where Space was pressed). When the original
        // floor probe at the helper's 1024-ahead endpoint (sp+0x20) finds a
        // large drop (over 768, D08L's run-off threshold), leave the helper
        // alone so the original queues the jump (+0x228 bit 4) and launches
        // it at the edge. Small drops (furniture, steps) still jump now.
        if(cpu->gpr[4]==player && ra==0x80078c78 && cpu->gpr[5]==sp+0x10 &&
           psx_mod_read_word(sp+0x44)==0x8005398c && movement_ready() &&
           !f.held[original_aim] && (f.move_x || f.move_y) && input_running()) {
            // D08Z: the manual jump style leaves on the press before gaps too.
            if(!manual_jump()) {
                uint32_t probe[0x60/4];
                for(unsigned i=0;i<0x60/4;++i)probe[i]=psx_mod_read_word(player+0x174+4*i);
                int32_t ignored=0;
                const bool probed=!psx_mod_read_word(player+0x174) && original_call(cpu,0x8007765c,sp+0x20,&ignored);
                const int32_t ahead=(int32_t)psx_mod_read_word(player+0x1c4);
                for(unsigned i=0;i<0x60/4;++i)psx_mod_write_word(player+0x174+4*i,probe[i]);
                if(probed && ahead>768) {++edge_postpones;return;}
            }
            for(int i=0;i<3;++i) {
                psx_mod_write_word(sp+0x10+4*i,0);
                psx_mod_write_word(sp+0x20+4*i,psx_mod_read_word(player+4+4*i));
            }
            return;
        }
        // D71B: wall_slide_probe's own call of 7926c (from original_call).
        if(wall_slide_steer && guest_busy && cpu->gpr[4]==player && ra==0x800794b8 && cpu->gpr[5]==sp+0x10 &&
           psx_mod_read_word(sp+0x54)==0x800000fc) {
            auto v=redirect((int32_t)psx_mod_read_word(sp+0x10),(int32_t)psx_mod_read_word(sp+0x18),wall_slide_steer_dir);
            int32_t x=std::lround(v.x),z=std::lround(v.z);
            psx_mod_write_word(sp+0x10,x); psx_mod_write_word(sp+0x18,z);
            psx_mod_write_word(sp+0x30,psx_mod_read_word(player+4)+x);
            psx_mod_write_word(sp+0x38,psx_mod_read_word(player+12)+z);
            return;
        }
        // 7926c's world probe is fully rotated at this point. Its local endpoint
        // is already calculated, so update BOTH vector and endpoint before the
        // original world query; preserve probe length, vertical component/mode.
        if (cpu->gpr[4]!=player || ra!=0x800794b8 || cpu->gpr[5]!=sp+0x10 ||
            !movement_ready()) return;
        const bool starting=(psx_mod_read_word(sp+0x54)==0x80052228 || psx_mod_read_word(sp+0x54)==0x80052d34) &&
            (psx_mod_read_half(player+0x60)==63 || psx_mod_read_half(player+0x60)==178) && (f.move_x || f.move_y) &&
            !f.held[original_aim];
        // Idle's forward clearance test runs BEFORE locomotion is selected.
        // It must test requested WASD direction too, otherwise a wall in front
        // prevents starting a strafe/backpedal although that path is clear.
        if (starting) intent=movement(view_yaw(),f.move_x,f.move_y);
        else if (!walking || sp!=walking_sp-walking_size-0x58 ||
                 psx_mod_read_word(sp+0x54)!=probe_return) return;
        // D71B: this update slides along a plain wall; the original judges that step.
        const bool slide=wall_slide_live && (starting || probe_return==0x80053548 || probe_return==0x80053424);
        auto v=redirect((int32_t)psx_mod_read_word(sp+0x10),
                        (int32_t)psx_mod_read_word(sp+0x18),slide?wall_slide_dir:source.gait && !starting?source.heading:intent);
        wall_slide_live=false;
        int32_t x=std::lround(v.x),z=std::lround(v.z);
        psx_mod_write_word(sp+0x10,x); psx_mod_write_word(sp+0x18,z);
        psx_mod_write_word(sp+0x30,psx_mod_read_word(player+4)+x);
        psx_mod_write_word(sp+0x38,psx_mod_read_word(player+12)+z);
        walking=false; ++probes;
    }
}
// D17 render replay: the host state the draw-time hooks read, captured with each
// published frame and loaded in the worker process that redraws it (a worker
// holds only a fork-time copy of this file's statics).
// D70: automap.cpp installs these at registration (native tests run without it).
void (*automap_state_save)(int* full)=nullptr;
void (*automap_state_load)(int full)=nullptr;
struct RenderState {
    int eye_projection;
    bool hud_borderless;
    FreeLook inspection;
    double mask_bob;
    ActionPerspective perspective;
    uint32_t pole_visibility_object;
    double fp_blend; bool orbit_valid, eye_offset_valid, live_valid, lease_cam, crouch_weapon, swim_weapon, body_coverage, third_camera;
    double eye_offset[3], live_q[4], live_rel[3], live_torso_q[4], live_torso[3], kick;
    FirePose fire_poses[32];
    RifleReload rifle_reload; RunArms run_arms; unsigned weapon_slot;
    uint32_t weapon_matrix, hidden_matrix;
    bool kick_active; double kick_frame; uint32_t kick_point, leg_matrices;
    // D17AR2: the live frame's host visibility switch (the console toggle
    // changes only this process; redraw workers forked before it).
    bool host_visibility;
    // D40: the live frame's world renderer (switchable in game).
    bool world_classic;
    bool push_letgo;
    int duke_shade;   // D41AF: the light Duke is drawn in (-1 the game's byte)
    // D17AY: tick-rate presentation values blended per redraw, and the
    // jetpack flame re-arm's flight flag (workers fork before a flight).
    bool door_valid; double door_frame;
    ChannelHand channel_hand;
    ExactArms exact_arms;   // D08A53
    double projection_blend;
    bool jet_flight;
    // D08J7D: the one-handed pull-up's off hand and viewmodel high ready.
    OnehandView onehand_view;
    // D44A: the earthquake offset of this image (held, never blended).
    QuakeView quake;
    // D41A: this image's dynamic lights.
    LightView lights;
    EffectLevels effects;   // D45C (prop_lights.h)
    // D08A32: the ammo box icon cell the live frame chose (-1 the game's belt).
    int ammo_view;
    // D49F: the live frame's "boltlaunch" switch (the Laser Gatling's toe-in).
    bool laser_toe_in;
    // D53E: the OPTIONS values confirmed in game (live_env.h).
    char live_env[4096];   // D08AH7: room for every live row (ttk_live_env_pack)
    // D53G: the first-person idle gesture's pose (pitch, yaw, roll, x, y, z).
    double fp_idle[6];
    // D36N: the viewmodel motion pose (viewmodel_motion.inc), same convention.
    double fp_motion[motion_values];
    // D63: the switch pose (switch_motion.inc) and its full-size flag.
    double fp_switch[switch_values];
    // D41AC: the live frame's "lamp emitters" switch (fixtures only or all).
    bool emitters_fixtures;
    // D70: the full level map is up: the frame keeps only its HUD (automap.cpp).
    int automap_full;
    // D56B: the live frame's "lamp coins" switch (the power-up coins' glow).
    bool coin_glow;
    // D08A59: the newest frame's posed thrown rounds (thrown_tumble.inc).
    TumbleView tumble;
    // D74: the belfry bells' swing (belfry_bells.cpp).
    BellView bells;
    // D20L1: vista mode or the level-end page: no challenge timer or stage
    // message over the picture (game_menu.cpp vista_picture_quiet).
    bool vista_quiet;
};
static_assert(sizeof(RenderState)<=16384,"RenderState must fit frame_replay's Frame::render");
bool replay_gameplay_context() { return gameplay_context(); }
void render_state_prepare() {
    // These matrices are completely populated by their draw hooks before use.
    // Reserve the host pointers before forking so first exposure does not
    // synchronously replace every worker during active camera movement.
    if(!weapon_matrix) weapon_matrix=psx_mod_alloc_guest_memory(0x20,16);
    if(!hidden_matrix) hidden_matrix=psx_mod_alloc_guest_memory(0x20,16);
    if(!kick_point) kick_point=psx_mod_alloc_guest_memory(16,16);
    if(!leg_matrices) leg_matrices=psx_mod_alloc_guest_memory(0x20*leg_joints,16);
    if(!tp_point) tp_point=psx_mod_alloc_guest_memory(16,16);
    if(!tp_spark_point) tp_spark_point=psx_mod_alloc_guest_memory(16,16);
    if(!presentation_vector) presentation_vector=psx_mod_alloc_guest_memory(16,16);
    if(!ignored_pickup) ignored_pickup=psx_mod_alloc_guest_memory(0x40,16);
    if(!object_room_scratch) object_room_scratch=psx_mod_alloc_guest_memory(16,16);
}
bool late_view(double& out_yaw,double& out_pitch,double at_ms) {
    // Only while the modern camera owns the view (the live frame's lease at
    // Duke's draw) and follows Duke: a game-owned camera (new-game opening,
    // scripted views, climbs) must never get the mouse direction.
    if(!input_modernized() || !orbit_valid || recentering || !independent_camera() || !last_lease_cam || frozen_eye_state() || death_eye_state() ||
       psx_mod_read_word(camera+0xa4)!=player) return false;
    uint64_t live_epoch=0; double x=0,y=0;
    if(!input_live_look(live_epoch,x,y,at_ms) || !look.valid || look.epoch!=live_epoch) return false;
    const char* inverted=ttk_live_env("DNTTK_MOUSE_INVERT_Y");
    out_yaw=wrap_yaw(turn_yaw_at(at_ms<0?input_clock_ms():at_ms)+(x-look.x)*sensitivity());
    out_pitch=clamp_pitch(key_pitch_at(at_ms<0?input_clock_ms():at_ms)+(y-look.y)*sensitivity()*(inverted && !std::strcmp(inverted,"1")?-1:1));
    if(free_look.active) {
        const double dt=std::clamp(((at_ms<0?input_clock_ms():at_ms)-free_look.ms)/1000.0,0.0,0.1);
        const double decay=free_look.held?1:std::exp(-12.0*dt);
        out_yaw=wrap_yaw(out_yaw+free_look.x*decay);
        out_pitch=clamp_pitch(out_pitch+free_look.y*decay);
    }
    return true;
}
bool late_pivot(double* xyz) {return pivot(xyz);}
double late_fp_blend() {return fp_blend;}
// D10I: Duke's heading in this game frame, when it is the player's view that
// turns him (third person): a redraw may then draw him at its own later view.
bool late_heading(double& heading) {
    if(!camera_follow_modern() || !body_faces_view || fp_blend!=0 || free_look.active || prayer_owns()) return false;
    // D09E3: only the view's part. With a sideways swim's own turn in it, the
    // redraw turned him back by that much and past the view, head to the wrong side.
    heading=((psx_mod_read_half(player+0x1c)-swim_body_lean())&4095)*tau/4096;
    return true;
}
bool late_rigid_boom() {return camera_follow_modern();}
size_t render_state_size() {return sizeof(RenderState);}
void render_state_save(void* out) {
    // D41T: a blast, launch or spark since this tick's rebuild (lights_tick)
    // reaches this image without a rebuild per event.
    if(light_dirty && lights_enabled() && gameplay_context()) lights_publish();
    RenderState r{};
    r.eye_projection=eye_projection();
    r.duke_shade=duke_shade_shown;
    r.hud_borderless=hud_borderless();
    r.inspection=free_look;
    r.perspective=fp_policy;r.pole_visibility_object=pole_visibility_object;
    r.mask_bob=bob_dip; r.fp_blend=fp_blend; r.orbit_valid=orbit_valid; r.eye_offset_valid=eye_offset_valid; r.live_valid=live_valid;
    r.lease_cam=last_lease_cam;
    r.body_coverage=psx_mod_present_replay_available()!=0;
    r.third_camera=third_person_camera_live();
    r.crouch_weapon=crouch_weapon_active();
    r.swim_weapon=swim_weapon_view_active();
    r.rifle_reload=rifle_reload_pose();r.run_arms=running_arm_pose();r.weapon_slot=weapon_view_slot();
    std::memcpy(r.eye_offset,eye_offset,sizeof eye_offset); std::memcpy(r.live_q,live_q,sizeof live_q);
    std::memcpy(r.live_rel,live_rel,sizeof live_rel); std::memcpy(r.live_torso_q,live_torso_q,sizeof live_torso_q);
    std::memcpy(r.live_torso,live_torso,sizeof live_torso); r.kick=kick;
    std::memcpy(r.fire_poses,fire_poses,sizeof fire_poses);
    r.weapon_matrix=weapon_matrix; r.hidden_matrix=hidden_matrix;
    r.kick_active=kick_active; r.kick_frame=kick_active ? kick_frame() : 0u;
    r.door_valid=door_kick_frame_live(r.door_frame);
    r.channel_hand={};r.channel_hand.valid=animated_weapon_channel_live(r.channel_hand.q,r.channel_hand.rel);
    r.exact_arms=exact_arm_pose_live();
    r.projection_blend=fp_blend;
    r.jet_flight=jet_flight_live;
    r.kick_point=kick_point; r.leg_matrices=leg_matrices;
    r.host_visibility=host_visibility_enabled();
    r.world_classic=ttk_world_classic()!=0;
    r.push_letgo=push_letgo;
    r.onehand_view=onehand_view_live();
    r.quake=quake_view;
    r.lights=light_view;
    r.effects=effect_levels_live();
    r.tumble=tumble_view;
    r.bells=bell_view();
    r.ammo_view=ammo_view;
    r.laser_toe_in=aim_bolt_launch_enabled();
    r.emitters_fixtures=model_emitters_fixtures_only.load(std::memory_order_relaxed);
    r.automap_full=0;if(automap_state_save) automap_state_save(&r.automap_full);
    r.coin_glow=powerup_glow_enabled.load(std::memory_order_relaxed);
    r.vista_quiet=vista_picture_quiet();
    fp_idle_pose_live(r.fp_idle);
    std::memcpy(r.fp_motion,motion_pose_live,sizeof r.fp_motion);
    std::memcpy(r.fp_switch,switch_pose_live,sizeof r.fp_switch);
    ttk_live_env_pack(r.live_env,sizeof r.live_env);
    std::memcpy(out,&r,sizeof r);
}
void render_state_blend_mask(void* out,const void* next,double alpha) {
    RenderState a,b;std::memcpy(&a,out,sizeof a);std::memcpy(&b,next,sizeof b);
    alpha=std::clamp(alpha,0.0,1.0);
    a.mask_bob+=(b.mask_bob-a.mask_bob)*alpha;
    if(a.weapon_slot==b.weapon_slot) {
        if(a.run_arms.weight==0 && b.run_arms.weight>0) {a.run_arms=b.run_arms;a.run_arms.weight=0;}
        a.run_arms.weight+=(b.run_arms.weight-a.run_arms.weight)*alpha;
    }
    if(a.weapon_slot==6 && b.weapon_slot==6) {
        a.rifle_reload.lift+=(b.rifle_reload.lift-a.rifle_reload.lift)*alpha;
        a.rifle_reload.pull+=(b.rifle_reload.pull-a.rifle_reload.pull)*alpha;
        a.kick+=(b.kick-a.kick)*alpha;
    }
    // DNTTK_DRAW_POSE=tick (developer, D17AY): the values below keep the last tick.
    static const bool tick=[]{const char* t=std::getenv("DNTTK_DRAW_POSE");return t && !std::strcmp(t,"tick");}();
    if(tick) {std::memcpy(out,&a,sizeof a);return;}
    if(!(a.weapon_slot==6 && b.weapon_slot==6) && a.weapon_slot==b.weapon_slot && b.kick<=a.kick) {
        // D17AY: every weapon's recoil eases back between game ticks. A new
        // shot (kick rising) still starts with its muzzle flash, at the tick.
        a.kick+=(b.kick-a.kick)*alpha;
    }
    // D17AY: the quick kick's leg frame, the door kick and the crouch/swim
    // animated hand advance between ticks; the FOV eases into the eye.
    if(a.kick_active && b.kick_active && b.kick_frame>=a.kick_frame && b.kick_frame-a.kick_frame<=8)
        a.kick_frame+=(b.kick_frame-a.kick_frame)*alpha;
    if(a.door_valid && b.door_valid && b.door_frame>=a.door_frame)
        a.door_frame+=(b.door_frame-a.door_frame)*alpha;
    if(a.channel_hand.valid && b.channel_hand.valid && a.weapon_slot==b.weapon_slot) {
        double* q=a.channel_hand.q;const double* p=b.channel_hand.q;
        const double sign=q[0]*p[0]+q[1]*p[1]+q[2]*p[2]+q[3]*p[3]<0 ? -1 : 1;
        double n=0;
        for(int i=0;i<4;++i) {q[i]+=(sign*p[i]-q[i])*alpha;n+=q[i]*q[i];}
        n=std::sqrt(n);
        if(n>1e-9) for(int i=0;i<4;++i) q[i]/=n;
        for(int i=0;i<3;++i) a.channel_hand.rel[i]+=(b.channel_hand.rel[i]-a.channel_hand.rel[i])*alpha;
    }
    // D08A53: the exact arm pose advances between ticks like the channel hand.
    // D08A53: across a weapon change too (a draw's first tick), the same skeleton.
    if(a.exact_arms.valid && b.exact_arms.valid && a.exact_arms.run_baked==b.exact_arms.run_baked) {
        for(int j=0;j<6;++j) exact_nlerp(a.exact_arms.q[j],b.exact_arms.q[j],alpha);
        for(int i=0;i<3;++i) a.exact_arms.left[i]+=(b.exact_arms.left[i]-a.exact_arms.left[i])*alpha;
        for(int k=0;k<4;++k) {
            if(a.exact_arms.has_roll[k] && b.exact_arms.has_roll[k])
                a.exact_arms.roll[k]+=std::remainder(b.exact_arms.roll[k]-a.exact_arms.roll[k],360.0)*alpha;
            else if(b.exact_arms.has_roll[k]) {a.exact_arms.has_roll[k]=true;a.exact_arms.roll[k]=b.exact_arms.roll[k];}
        }
        for(int s=0;s<2;++s) a.exact_arms.roll_w[s]+=(b.exact_arms.roll_w[s]-a.exact_arms.roll_w[s])*alpha;
    }
    a.projection_blend+=(b.projection_blend-a.projection_blend)*alpha;
    a.onehand_view.raise+=(b.onehand_view.raise-a.onehand_view.raise)*alpha;
    if(a.weapon_slot==b.weapon_slot) for(int i=0;i<6;++i) a.fp_idle[i]+=(b.fp_idle[i]-a.fp_idle[i])*alpha;
    if(a.weapon_slot==b.weapon_slot) for(int i=0;i<motion_values;++i) a.fp_motion[i]+=(b.fp_motion[i]-a.fp_motion[i])*alpha;
    if(a.weapon_slot==b.weapon_slot) for(int i=0;i<6;++i) a.fp_switch[i]+=(b.fp_switch[i]-a.fp_switch[i])*alpha;
    if(a.weapon_slot==b.weapon_slot && a.fp_switch[7]>0.5 && b.fp_switch[7]>0.5) a.fp_switch[8]+=(b.fp_switch[8]-a.fp_switch[8])*alpha;   // D63A deploy
    std::memcpy(out,&a,sizeof a);
}
// D10H8: the draw-time state for a redraw of the newer frame's display list.
// Discrete state (weapon, frames, flags) is the newer frame's; the values the
// base list blends between ticks take the same blended value, under the same
// conditions, so poses match the pair blend. A new shot (kick rising) shows at
// the newer tick with its muzzle flash, as the base list shows it at its tick.
void render_state_blend_newer(void* out,const void* older,double alpha) {
    RenderState n,a,f;std::memcpy(&n,out,sizeof n);std::memcpy(&a,older,sizeof a);
    alignas(RenderState) unsigned char buf[sizeof(RenderState)];
    std::memcpy(buf,&a,sizeof a);render_state_blend_mask(buf,&n,alpha);std::memcpy(&f,buf,sizeof f);
    n.mask_bob=f.mask_bob;
    if(a.weapon_slot==n.weapon_slot) n.run_arms=f.run_arms;
    if(a.weapon_slot==6 && n.weapon_slot==6) {n.rifle_reload=f.rifle_reload;n.kick=f.kick;}
    static const bool tick=[]{const char* t=std::getenv("DNTTK_DRAW_POSE");return t && !std::strcmp(t,"tick");}();
    if(!tick) {
        if(!(a.weapon_slot==6 && n.weapon_slot==6) && a.weapon_slot==n.weapon_slot && n.kick<=a.kick) n.kick=f.kick;
        if(a.kick_active && n.kick_active && n.kick_frame>=a.kick_frame && n.kick_frame-a.kick_frame<=8) n.kick_frame=f.kick_frame;
        if(a.door_valid && n.door_valid && n.door_frame>=a.door_frame) n.door_frame=f.door_frame;
        if(a.channel_hand.valid && n.channel_hand.valid && a.weapon_slot==n.weapon_slot) n.channel_hand=f.channel_hand;
        if(a.exact_arms.valid && n.exact_arms.valid) n.exact_arms=f.exact_arms;
        n.projection_blend=f.projection_blend;
        n.onehand_view.raise=f.onehand_view.raise;
        if(a.weapon_slot==n.weapon_slot) std::memcpy(n.fp_idle,f.fp_idle,sizeof n.fp_idle);
        if(a.weapon_slot==n.weapon_slot) std::memcpy(n.fp_motion,f.fp_motion,sizeof n.fp_motion);
        if(a.weapon_slot==n.weapon_slot) std::memcpy(n.fp_switch,f.fp_switch,sizeof n.fp_switch);
    }
    std::memcpy(out,&n,sizeof n);
}
// D70J: a play redraw is submitted for a coming present; it draws the full
// map's world-free frame as the map is now, so the press shows at once
// instead of a game frame and the redraw pipeline later.
void render_state_automap_live(void* out) {
    if(!automap_state_save) return;
    RenderState r;std::memcpy(&r,out,sizeof r);
    automap_state_save(&r.automap_full);
    std::memcpy(out,&r,sizeof r);
}
void render_state_load(const void* in) {
    RenderState r;
    std::memcpy(&r,in,sizeof r);
    override_eye_projection=r.eye_projection;
    duke_shade_shown=r.duke_shade;
    override_hud_borderless=r.hud_borderless;
    hud_applied=hud_border_applied=false;
    free_look=r.inspection;
    fp_policy=r.perspective;pole_visibility_object=r.pole_visibility_object;
    bob_dip=r.mask_bob; fp_blend=r.fp_blend; orbit_valid=r.orbit_valid; eye_offset_valid=r.eye_offset_valid; live_valid=r.live_valid;
    std::memcpy(eye_offset,r.eye_offset,sizeof eye_offset); std::memcpy(live_q,r.live_q,sizeof live_q);
    std::memcpy(live_rel,r.live_rel,sizeof live_rel); std::memcpy(live_torso_q,r.live_torso_q,sizeof live_torso_q);
    std::memcpy(live_torso,r.live_torso,sizeof live_torso); kick=r.kick;
    std::memcpy(fire_poses,r.fire_poses,sizeof fire_poses);
    weapon_matrix=r.weapon_matrix; hidden_matrix=r.hidden_matrix;
    kick_active=r.kick_active; override_kick_frame=r.kick_frame;
    kick_point=r.kick_point; leg_matrices=r.leg_matrices;
    host_vis_override=r.host_visibility?1:0;
    ttk_world_classic_set(r.world_classic);
    push_letgo=r.push_letgo;
    override_onehand_view=r.onehand_view;
    std::memcpy(override_fp_idle,r.fp_idle,sizeof override_fp_idle);
    std::memcpy(override_motion_pose,r.fp_motion,sizeof override_motion_pose);
    std::memcpy(override_switch_pose,r.fp_switch,sizeof override_switch_pose);
    override_door_valid=r.door_valid; override_door_frame=r.door_frame;
    override_channel_hand=r.channel_hand;
    override_exact_arms=r.exact_arms;
    override_projection_blend=r.projection_blend;
    jet_flight_live=r.jet_flight;
    quake_view=r.quake;
    light_view=r.lights;
    effect_levels_replay(r.effects);
    tumble_view=r.tumble;
    bell_view()=r.bells;
    if(automap_state_load) automap_state_load(r.automap_full);
    override_ammo_view=r.ammo_view;
    laser_toe_in_replay=r.laser_toe_in?1:0;
    model_emitters_fixtures_only.store(r.emitters_fixtures,std::memory_order_relaxed);   // D41AC: a worker's own copy
    powerup_glow_enabled.store(r.coin_glow,std::memory_order_relaxed);   // D56B: likewise
    vista_picture_quiet_replay(r.vista_quiet);   // D20L1
    // DNTTK_REPLAY_LIVE_ENV=0 (developer A/B): the worker keeps its fork-time values.
    static const bool live_env_carry=[]{const char* t=std::getenv("DNTTK_REPLAY_LIVE_ENV");return !(t && t[0]=='0' && !t[1]);}();
    if(live_env_carry) ttk_live_env_unpack(r.live_env,sizeof r.live_env);
    // Draw-time transients start clean, as at the start of a live frame.
    head_flag=backpack_flag=0; third_body_drawing=false; mirror_duke_drawing=false; duke_drawing=false; actor_drawing=false; limb_scope_forget();
    render_override=true; override_lease_cam=r.lease_cam;
    override_crouch_weapon=r.crouch_weapon;
    override_swim_weapon=r.swim_weapon;
    override_rifle_reload=r.rifle_reload;
    override_run_arms=r.run_arms;
    override_body_coverage=r.body_coverage;
    override_third_camera=r.third_camera;
    fade_save.active=false;
}
bool third_person_duke_drawing() {return third_body_drawing;}
bool third_person_camera_live() {
    if(render_override)return override_third_camera && fp_blend==0 && psx_mod_read_word(camera+0xa4)==player;
    return tight_camera_enabled() && input_modernized() && independent_camera() && orbit_valid && fp_blend==0 &&
        (render_override?override_lease_cam:last_lease_cam) && psx_mod_read_word(camera+0xa4)==player;
}
bool third_person_orbit_live() {
    return input_modernized() && independent_camera() && orbit_valid && fp_blend==0 &&
        (render_override?override_lease_cam:last_lease_cam) && psx_mod_read_word(camera+0xa4)==player;
}
// D10J: Duke's draw (0x800348d8) sets his close-up fade (depth under 1024:
// light blend, brightness depth / 8) at his first joint only, and skips each
// joint nearer than the projection distance (386). With the lens closer than
// that the first joint is skipped and the rest, his gun hand first, came out
// solid: a floating shotgun. The later joints then get the fade the first
// one would have set, from its own depth.
static void third_person_near_fade(CPUState* cpu) {
    static PSX_RL double root=1e9;
    if(cpu->gpr[20]!=player || cpu->gpr[4]!=camera) return;
    const unsigned joint=cpu->gpr[23];
    if(joint==0) {
        root=1e9;
        if(!third_person_orbit_live() || !identity()) return;
        const uint32_t matrix=cpu->gpr[5];
        root=0;
        for(int k=0;k<3;++k) root+=((double)(int32_t)psx_mod_read_word(matrix+0x14+4*k)-(int32_t)psx_mod_read_word(camera+0x14+4*k))*(int16_t)psx_mod_read_half(camera+12+2*k)/4096.0;
        return;
    }
    if(root>=(double)(cpu->gte_ctrl[26]&0xffff) || cpu->gpr[19]!=render_context) return;
    const uint32_t level=(uint32_t)std::clamp(root/8,0.0,255.0);
    psx_mod_write_word(render_context+0x48,0x02000000u);psx_mod_write_word(render_context+0x4c,0x00600000u);
    for(int k=0;k<3;++k) {psx_mod_write_byte(render_context+0x54+k,(uint8_t)level);cpu->gte_ctrl[13+k]=level<<4;}   // 0x80010d44
}
static bool body_coverage_supported() {return render_override?override_body_coverage:psx_mod_present_replay_available()!=0;}
static bool third_person_body_effect() {
    return (psx_mod_read_word(player)&0x6040) || (psx_mod_read_word(player+0x224)&0x200000) ||
        psx_mod_read_half(player+0x89c) || psx_mod_read_half(player+0x89e) || psx_mod_read_half(player+0x8a0);
}
// D41C: Duke's primary body in an outside view (not the eye view or its
// blend, not the death eye, no power-up effect): it may be host-drawn, lit.
bool third_person_body_lightable() {
    return third_body_drawing && fp_blend==0 && input_modernized() && !death_eye_state() &&
        !third_person_body_effect() && identity();
}
void third_person_mesh_begin(CPUState* cpu) {
    // The root sets the native fade AFTER its transform. Catch it at its
    // mesh too, before any pelvis polygons; subsequent joints use the same
    // saved context. Reflected Duke stays opaque at close range in Modernized;
    // this never enables the primary-body dissolve. Power-up effects remain native.
    if((mirror_duke_drawing || (third_body_drawing && third_person_camera_live() && body_coverage_supported())) &&
       !third_person_body_effect() && identity()) fade_clear(cpu);
}
void first_person_mesh_begin(CPUState* cpu) {
    // D14E: pelvis/root proximity fade is installed after the joint hook.
    // Correct it at mesh submission, using the same scoped restoration as the
    // other body parts. Actor effects and the native shader's tint stay native.
    const uint32_t desc=duke_model(),sp=cpu->gpr[29];
    if(!weapon_duke_draw || !first_person_view_live() || !fp_policy.effective ||
       limb_draw.owner!=LimbOwner::Body || limb_draw.parts!=limb_part(0) ||
       cpu->gpr[31]!=0x800351f4 || cpu->gpr[20]!=player || !desc ||
       duke_joint_part(desc,cpu->gpr[23])!=0 ||
       cpu->gpr[4]!=psx_mod_read_word(desc+0x44+0x28*cpu->gpr[23]+0x24) ||
       sp<0x80010000 || sp>0x801fff60 || (sp&3) || psx_mod_read_word(sp+0x98)!=camera ||
       third_person_body_effect() || !identity()) return;
    fade_clear(cpu);
}
// D08A35: the Bio Mask (face equipment 2, [800ddb18]+0x1030) and the goggles
// (3, +0x10c4) replace the whole head joint's mesh with a bare default head,
// so the Old West costume lost its hat. When that head is submitted for Duke,
// draw instead a private copy of it with the hat faces of the costume's own
// head (the pristine model, [[800ddb14]+4]) appended, the D17Y way: only a0
// changes, the game's model and saves never hold the copy. The hat is every
// face of the original head lying wholly above the bare skull (y <= -60) and
// reaching the crown, the brim or its back; the original's vertices keep their
// light data. Rebuilt at every draw (redraw workers draw from their own RAM).
// DNTTK_COWBOY_HAT=0 (developer) keeps the native bare head.
static PSX_RL uint32_t hat_copy[2];
PSX_RL_COPY(hat_copy)
static PSX_RL uint64_t hat_draws;
PSX_RL_COPY(hat_draws)
static constexpr uint32_t hat_copy_bytes=0x1000;
bool cowboy_hat_mesh(uint32_t address) {
    for(const uint32_t c:hat_copy) if(c && address>=c && address<c+hat_copy_bytes) return true;
    return false;
}
void cowboy_hat_mesh_begin(CPUState* cpu) {
    static const bool on=[]{const char* t=std::getenv("DNTTK_COWBOY_HAT");return !(t && t[0]=='0' && !t[1]);}();
    const unsigned face=psx_mod_read_half(player+0x854);
    const uint32_t desc=duke_model(),mesh=cpu->gpr[4];
    if(!on || (face!=2 && face!=3) || cpu->gpr[31]!=0x800351f4 || cpu->gpr[20]!=player || !desc ||
       duke_part_joint(desc,part_neck)!=(int)cpu->gpr[23] || !identity()) return;
    // Only the Old West model wears a hat: its neck is joint 15 (D11D). The
    // other costumes' heads (hair, helmets) never match.
    if(cpu->gpr[23]!=15) return;
    auto valid=[](uint32_t a,uint32_t n) {return a>=0x80010000u && a<=0x80200000u-n && !(a&3);};
    const uint32_t gadgets=psx_mod_read_word(0x800ddb18),heads=psx_mod_read_word(0x800ddb14);
    if(!valid(gadgets,0x10c8) || mesh!=psx_mod_read_word(gadgets+(face==2?0x1030:0x10c4)) || !valid(heads,8)) return;
    const uint32_t pristine=psx_mod_read_word(heads+4);
    if(!valid(pristine,0x44+0x28*duke_joints)) return;
    const uint32_t head=psx_mod_read_word(pristine+0x44+0x28*cpu->gpr[23]+0x24);
    if(!valid(head,0x18) || !valid(mesh,0x18) || head==mesh) return;
    struct Mesh {unsigned count;uint32_t box,verts,list;};
    auto read=[&](uint32_t m,Mesh& out) {
        out={psx_mod_read_byte(m+6),psx_mod_read_word(m+8),psx_mod_read_word(m+0x10),psx_mod_read_word(m+0x14)};
        return out.count && valid(out.box,0x10) && valid(out.verts,8*out.count) && valid(out.list,4);
    };
    Mesh bare{},own{};
    if(!read(mesh,bare) || !read(head,own)) return;
    auto vy=[&](unsigned i){return (int16_t)psx_mod_read_half(own.verts+8*i+2);};
    // The bare head's list, kept whole; the costume head's hat faces (GT3).
    uint32_t cursor=bare.list,bare_bytes=0;
    for(unsigned guard=0;;++guard) {
        if(guard>16 || !valid(cursor,4)) return;
        const uint32_t header=psx_mod_read_word(cursor);
        const unsigned type=header&0xff,n=header>>16;
        if(type==0xff) break;
        const unsigned size=type==0x2c || type==0x24 ? 16 : type==0x28 || type==0x20 ? 8 : 0;
        if(!size || !n || n>512 || !valid(cursor,4+n*size)) return;
        cursor+=4+n*size;bare_bytes+=4+n*size;
    }
    const uint32_t end_word=psx_mod_read_word(cursor);
    std::vector<uint32_t> hat;std::array<int,256> remap;remap.fill(-1);
    unsigned added=0,brim=0;
    cursor=own.list;
    for(unsigned guard=0;;++guard) {
        if(guard>16 || !valid(cursor,4)) return;
        const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
        const unsigned type=header&0xff,n=header>>16;
        if(type==0xff) break;
        const unsigned size=type==0x2c || type==0x24 ? 16 : type==0x28 || type==0x20 ? 8 : 0;
        if(!size || !n || n>512 || !valid(cursor,n*size)) return;
        for(unsigned k=0;k<n && type==0x24;++k) {
            const uint32_t r=cursor+16*k,idx=psx_mod_read_word(r);
            bool above=true,crown=false,wide=false;
            for(unsigned j=0;j<3;++j) {
                const unsigned i=(idx>>(8*j))&0xff;
                if(i>=own.count) return;
                const int16_t x=(int16_t)psx_mod_read_half(own.verts+8*i),y=vy(i),z=(int16_t)psx_mod_read_half(own.verts+8*i+4);
                above&=y<=-60;crown|=y<-98 || std::abs(x)>35 || z<-60;wide|=std::abs(x)>60;
            }
            if(!above || !crown) continue;
            hat.push_back(r);brim+=wide;
            for(unsigned j=0;j<3;++j) {const unsigned i=(idx>>(8*j))&0xff;if(remap[i]<0) remap[i]=int(bare.count+added++);}
        }
        cursor+=n*size;
    }
    // A costume without a hat (or another costume's head) draws as native.
    if(hat.size()<16 || brim<8 || bare.count+added>255) return;
    const uint32_t verts_at=0x28,list_at=verts_at+8*(bare.count+added);
    if(list_at+bare_bytes+4+16*hat.size()+4>hat_copy_bytes) return;
    uint32_t& copy=hat_copy[face==2?0:1];
    if(!copy) copy=psx_mod_alloc_guest_memory(hat_copy_bytes,16);
    if(!copy) return;
    for(uint32_t i=0;i<0x18;i+=4) psx_mod_write_word(copy+i,psx_mod_read_word(mesh+i));
    psx_mod_write_byte(copy+6,bare.count+added);
    psx_mod_write_word(copy+8,copy+0x18);
    psx_mod_write_word(copy+0x10,copy+verts_at);
    psx_mod_write_word(copy+0x14,copy+list_at);
    // Box: min x, y, z, extent; max x, y, z, extent. The costume head's box
    // already holds its hat, so the union is conservative.
    for(unsigned k=0;k<8;++k) {
        const int16_t a=(int16_t)psx_mod_read_half(bare.box+2*k),b=(int16_t)psx_mod_read_half(own.box+2*k);
        psx_mod_write_half(copy+0x18+2*k,(uint16_t)(k<3?std::min(a,b):std::max(a,b)));
    }
    // The bare head is taller and wider than the costume's skull (flat top at
    // -122 and 40 across). At the back the hat's brim meets the crown low
    // (about -84 at z -41) and the head's hair sat between them, where the
    // painter sort drew it over the hat: there the head's top (above -66) is
    // pressed under the brim line, to -76 at most, and in by 15%. At the front
    // the brim meets the crown high (about -98 at z 49), so only the forehead
    // above -95 is lowered to -95: pressing it further folded the mask's face
    // plate and opened a hole at the eyes. Blended over z 0..20. The side
    // respirator canisters (|x| >= 45) keep their shape.
    for(unsigned i=0;i<bare.count;++i) {
        const uint32_t v=bare.verts+8*i,o=copy+verts_at+8*i;
        psx_mod_write_word(o,psx_mod_read_word(v));psx_mod_write_word(o+4,psx_mod_read_word(v+4));
        const int x=(int16_t)psx_mod_read_half(v),y=(int16_t)psx_mod_read_half(v+2),z=(int16_t)psx_mod_read_half(v+4);
        if(y>=-66 || std::abs(x)>=45) continue;
        const int front=std::clamp(z,0,20); // 0 back .. 20 front
        const int bx=x*85/100,by=-66+(y+66)*10/56,bz=z*85/100,fy=std::max(y,-95);
        psx_mod_write_half(o,(uint16_t)(int16_t)((bx*(20-front)+x*front)/20));
        psx_mod_write_half(o+2,(uint16_t)(int16_t)((by*(20-front)+fy*front)/20));
        psx_mod_write_half(o+4,(uint16_t)(int16_t)((bz*(20-front)+z*front)/20));
    }
    for(unsigned i=0;i<own.count;++i)
        if(remap[i]>=0) for(unsigned w=0;w<2;++w)
            psx_mod_write_word(copy+verts_at+8*remap[i]+4*w,psx_mod_read_word(own.verts+8*i+4*w));
    for(uint32_t i=0;i<bare_bytes;i+=4) psx_mod_write_word(copy+list_at+i,psx_mod_read_word(bare.list+i));
    uint32_t out=copy+list_at+bare_bytes;
    psx_mod_write_word(out,0x24u|(uint32_t)hat.size()<<16);out+=4;
    for(const uint32_t r:hat) {
        const uint32_t idx=psx_mod_read_word(r);
        uint32_t mapped=idx&0xff000000u;
        for(unsigned j=0;j<3;++j) mapped|=(uint32_t)remap[(idx>>(8*j))&0xff]<<(8*j);
        psx_mod_write_word(out,mapped);
        for(uint32_t w=4;w<16;w+=4) psx_mod_write_word(out+w,psx_mod_read_word(r+w));
        out+=16;
    }
    psx_mod_write_word(out,end_word);
    cpu->gpr[4]=copy;++hat_draws;
}
double first_person_legs_coverage() {return body_coverage_supported()?hang_legs_alpha():1.0;}
double third_person_body_coverage() {
    if(!third_person_camera_live() || !body_coverage_supported() || third_person_body_effect()) return 1.0;
    double d[3];
    // Chest center, independent of animation jitter and costume joint indices.
    // D17AY: Duke where this draw shows him (between game ticks in a redraw).
    draw_object_pose(player,d,nullptr);
    for(int i=0;i<3;++i) d[i]-=(int32_t)psx_mod_read_word(camera+0x14+4*i);
    d[1]-=640;
    const double lateral=d[0]*(int16_t)psx_mod_read_half(camera)/4096.0+d[1]*(int16_t)psx_mod_read_half(camera+2)/4096.0+d[2]*(int16_t)psx_mod_read_half(camera+4)/4096.0;
    const double coverage=camera_body_coverage(std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]),lateral);
    present_trace_value("body_coverage",coverage);
    return coverage;
}
bool first_person_view_live() {return input_modernized() && fp_blend>0 && orbit_valid;}
bool first_person_duke_drawing() {return duke_drawing;}
bool first_person_actor_drawing() {return actor_drawing;}
LimbPresentation first_person_limb_presentation() {
    return weapon_duke_draw && first_person_view_live() ? limb_draw : LimbPresentation{};
}
bool first_person_interaction_drawing() {return first_person_limb_presentation().interaction();}
bool first_person_weapon_drawing() {return first_person_limb_presentation().viewmodel();}
// D36N (native test): one motion update with the given camera rows (right,
// down, forward), as the first build of a live frame would run it.
// D63 native test: one player update of the switch layer with the eye view
// stood in for, and the transition hook's factor for an upper track.
void weapon_switch_test_step(bool eye,bool fire) {switch_test_fp=eye;switch_tick(fire);switch_test_fp=false;}
double weapon_switch_test_factor(unsigned upper,bool eye) {switch_test_fp=eye;const double k=switch_track_factor(upper);switch_test_fp=false;return k;}
uint32_t weapon_rpg_deploy_test(double deploy) {rpg_copy_source=0;if(!rpg_deploy_prepare())return 0;rpg_deploy_pose(deploy);return rpg_copy;}
void viewmodel_motion_test_step(const double rows[9]) {
    double c[3][3];for(int i=0;i<9;++i)c[i/3][i%3]=rows[i];
    motion_update(c);
}
const char* controls_debug_json() {
    static char buffer[20480];
    std::snprintf(buffer,sizeof buffer,"{\"free_look\":{\"active\":%s,\"held\":%s,\"offset_yaw\":%.6f,\"offset_pitch\":%.6f},\"tight_camera\":{\"live\":%s,\"safe_boom\":%.2f,\"compressed\":%s,\"coverage\":%.4f},\"clear_lens\":%s,\"fp_motion\":%s,\"mouse_deg\":%.4f,\"edge_jumps\":%u,\"step_drops\":%u,\"run_offs\":%u,\"delayed_jumps\":%u,\"standing_takeoffs\":%u,\"blocked_drifts\":%u,\"swim_mantles\":%u,\"wade_jumps\":%u,\"swim_dives\":%u,\"swim_dive_stops\":%u,\"swim_pitch_eases\":%u,\"swim_paces\":%u,\"swim_dir\":[%u,%u],\"swimming\":\"%s\",\"swim_fire_masks\":%u,\"swim_fire_restores\":%u,\"swim_aims\":%u,\"swim_aim_restores\":%u,\"swim_arm_aims\":%u,\"swim_redraws\":%u,\"swim_fire_draws\":%u,\"ledge_assists\":%u,\"jet_updates\":%u,\"jet_hovers\":%u,\"jet_descents\":%u,\"jet_hold_captures\":%u,\"jet_root_nudges\":%u,\"jet\":%s,\"jet_scheme\":\"%s\",\"jet_classic\":%s,\"jet_classic_updates\":%u,\"push_masks\":%u,\"push_idle_masks\":%u,\"push_grab\":%s,\"ledge_reach_arms\":%u,\"air_mantles\":%u,\"hang_releases\":%u,\"lift_catches\":%u,\"ladder_lift_placements\":%u,\"ladder_false_tops\":%u,\"turn_catches\":%u,\"drop_mantles\":%u,\"last_drop_rel\":%d,\"step_ups\":%u,\"mantle_upper_handoffs\":%u,\"mantle_upper_restores\":%u,\"last_step_rel\":%d,\"edge_postpones\":%u,\"jump_style\":\"%s\",\"air_steers\":%u,\"coyote_jumps\":%u,\"quick_takeoffs\":%u,\"air_cap\":%.0f,\"hang_settles\":%u,\"ceiling\":{\"ready\":%s,\"updates\":%u,\"turns\":%u,\"advances\":%u,\"drops\":%u},\"ladder_top\":{\"available\":%s,\"active\":%s,\"starts\":%u,\"mounts\":%u,\"aborts\":%u,\"leaps\":%u,\"leap_nudges\":%u,\"end_probes\":%u,\"end_hits\":%u,\"end_stops\":%u,\"mount_finishes\":%u,\"actor_exits\":%u,\"actor_exit_checks\":%u},\"pole\":{\"mount_starts\":%u,\"mounts\":%u,\"mount_aborts\":%u,\"floor_rejects\":%u,\"stall_drops\":%u,\"mounting\":%s},\"identity_calls\":%llu,\"identity_checks\":%llu,\"identity_us\":%llu,\"selections\":%llu,\"jumps\":%llu,\"speed_changes\":%llu,\"moves\":%llu,\"probes\":%llu,\"cameras\":%llu,\"frame_window\":%u,\"refusals\":%llu,\"ready\":%s,\"swim\":%s,\"looks\":%llu,\"orbits\":%llu,\"yaw\":%.6f,\"pitch\":%.6f,\"radius\":%.3f,\"preferred_radius\":%.3f,\"shoulder_offset\":%.3f,\"recentering\":%s,\"recenters\":%llu,\"rest_pitch\":%.6f,\"key_look\":{\"hold\":%d,\"lock\":%s,\"returning\":%s,\"looks\":%llu,\"returns\":%llu,\"taps\":%llu},\"key_turn\":{\"hold\":%d,\"running\":%s,\"turns\":%llu},\"selected_item\":%u,\"last_weapon\":%u,\"crouch_entries\":%u,\"crouch_exits\":%u,\"crouch_blocked\":%u,\"facings\":%llu,\"arms\":%llu,\"orientations\":%llu,\"fp\":{\"action\":\"%s\",\"effective\":%s,\"requested\":%s,\"supported\":%s,\"blend\":%.3f,\"reason\":\"%s\",\"updates\":%llu,\"fallbacks\":%llu,\"follows\":%llu,\"head_hides\":%llu,\"head_reclaims\":%llu,\"swim_plane_lapses\":%llu,\"swim_plane_lapse_checks\":%llu,\"swim_legs_hidden\":%llu,\"head_flag\":%u,\"min_boom\":%u,\"projection\":%d,\"fov\":%s,\"projections\":%llu,\"near\":%s,\"weapon\":{\"enabled\":%s,\"hands\":%llu,\"draws\":%llu,\"flashes\":%llu,\"items\":%llu,\"readies\":%llu,\"pose\":\"%s\",\"recorded\":%llu,\"arm_hides\":%llu,\"fade_clears\":%llu,\"matrix\":%u},\"kick\":%s,\"tp_kick\":%s},\"aim\":%s,\"draw_distance\":%s,\"steroids\":%s,\"steroid_beat\":%s,\"pickup_select\":%s,\"run_click\":%s,\"powerups\":%s,\"ammo_icons\":%s,\"jump_walls\":%s,\"landing\":%s,\"standing_jump\":%s,\"high_ledge\":%s,\"air_grab\":%s,\"wall_backflip\":%s,\"dynamite\":%s,\"throws\":%s,\"climb_fire\":%s,\"climb_aim\":%s,\"mantle_fire\":%s,\"ladder_grab\":%s,\"sidearm_mantle\":%s,\"freezethrower\":%s,\"weapon_feel\":%s,\"weapon_switch\":%s,\"weapon_pose\":%s,\"muzzle_settle\":%s,\"monitor_use\":%s,\"prayer\":%s,\"teleport\":%s,\"idle\":%s,\"wall_slide\":%s,\"source\":%s,\"walk\":%s,\"shimmy\":%s,\"shimmy_pose\":%s,\"duke_shade\":%s}",
        free_look.active?"true":"false",free_look.held?"true":"false",free_look.x,free_look.y,
        third_person_camera_live()?"true":"false",tight_distance,tight_compressed?"true":"false",third_person_body_coverage(),clear_lens_debug_json(),fp_motion_debug_json(),sensitivity()*360/tau,
        edge_jumps,step_drops,run_offs,delayed_jumps,standing_takeoffs,blocked_drifts,swim_mantles,wade_jumps,swim_dives,swim_dive_stops,swim_pitch_eases,swim_paces,swim_dir_updates,swim_dir_swaps,swimming_modern()?"modern":"original",swim_fire_masks,swim_fire_restores,swim_aims,swim_aim_restores,swim_arm_aims,swim_redraws,swim_fire_draws,ledge_assists,jet_updates,jet_hover_engages,jet_descents,jet_hold_captures,jet_root_nudges,jetpack_input_ready()?"true":"false",jetpack_classic()?"classic":"eduke32",jetpack_classic_input_ready()?"true":"false",jet_classic_updates,push_masks,push_idle_masks,push_grab_ready()?"true":"false",ledge_reach_arms,air_mantles,hang_releases,lift_catches,ladder_lift_placements,ladder_false_tops,turn_catches,drop_mantles,last_drop_rel,step_ups,mantle_upper_handoffs,mantle_upper_restores,last_step_rel,edge_postpones,manual_jump()?"manual":"assisted",air_steers,coyote_jumps,quick_takeoffs,air_cap,hang_settles,ceiling_hang_ready()?"true":"false",ceiling_updates,ceiling_turns,ceiling_advances,ceiling_drops,ladder_top_available()?"true":"false",mount.active?"true":"false",ladder_mount_starts,ladder_mounts,ladder_mount_aborts,ladder_leaps,ladder_leap_nudges,ladder_end_probes,ladder_end_hits,ladder_end_stops,ladder_mount_finishes,ladder_actor_exits,ladder_actor_checks,pole_mount_starts,pole_mounts,pole_mount_aborts,pole_floor_rejects,pole_stall_drops,pole_mount.active?"true":"false",(unsigned long long)identity_calls,(unsigned long long)identity_checks,(unsigned long long)(identity_ns/1000),(unsigned long long)selections,(unsigned long long)jumps,(unsigned long long)speed_changes,(unsigned long long)moves,(unsigned long long)probes,(unsigned long long)cameras,frame_window,
        (unsigned long long)refusals,lease_ready()?"true":"false",swim_lease_ready()?"true":"false",(unsigned long long)looks,(unsigned long long)orbits,yaw,pitch,radius,preferred_radius,shoulder_offset,recentering?"true":"false",(unsigned long long)recenters,rest_pitch,key_hold,key_lock?"true":"false",key_return?"true":"false",(unsigned long long)key_looks,(unsigned long long)key_returns,(unsigned long long)key_taps,turn_hold,turn_running?"true":"false",(unsigned long long)key_turns,selected_item,last_equipped,crouch_entries,crouch_exits,crouch_blocked,(unsigned long long)facings,(unsigned long long)arms,(unsigned long long)orientations,
        perspective_action(fp_policy.action),fp_policy.effective?"true":"false",fp_policy.selected?"true":"false",fp_policy.capable?"true":"false",fp_blend,perspective_reason(fp_policy.reason),(unsigned long long)fp_updates,(unsigned long long)fp_fallbacks,(unsigned long long)fp_follows,(unsigned long long)head_hides,(unsigned long long)head_reclaims,(unsigned long long)swim_plane_lapses,(unsigned long long)swim_plane_lapse_checks,(unsigned long long)swim_legs_hidden,head_flag,psx_mod_read_word(min_boom_word),fp_blend>0?last_projection:(int)(int16_t)psx_mod_read_half(camera+0x42),first_person_fov_debug_json(),(unsigned long long)projections,near_clip_debug_json(),weapon_view_enabled()?"true":"false",(unsigned long long)weapon_hands,(unsigned long long)weapon_draws,(unsigned long long)weapon_flashes,(unsigned long long)weapon_items,(unsigned long long)weapon_readies,weapon_ready_pose()?"ready":"animated",(unsigned long long)poses_recorded,(unsigned long long)arm_hides,(unsigned long long)fade_clears,weapon_matrix,kick_debug_json(),tp_kick_debug_json(),aim_debug_json(),draw_distance_debug_json(),steroids_debug_json(),steroids_beat_debug_json(),pickup_select_debug_json(),run_click_debug_json(),powerups_debug_json(),ammo_hud_debug_json(),jump_walls_debug_json(),landing_debug_json(),stand_jump_debug_json(),high_ledge_debug_json(),air_grab_debug_json(),wall_backflip_debug_json(),dynamite_debug_json(),throw_quick_debug_json(),climb_fire_debug_json(),climb_aim_debug_json(),mantle_fire_debug_json(),ladder_grab_debug_json(),sidearm_mantle_debug_json(),freezer_debug_json(),weapon_feel_debug_json(),weapon_switch_debug_json(),weapon_pose_debug_json(),muzzle_settle_debug_json(),monitor_use_debug_json(),prayer_debug_json(),teleport_debug_json(),idle_json(),wall_slide_debug_json(),source_debug_json(),walk_debug_json(),shimmy_debug_json(),shimmy_pose_debug_json(),duke_shade_debug_json());
    return buffer;
}
}
TTK_REGISTER(register_ttk_controls, TTK_RANK_CONTROLS) {
    ttk::level_lamp_bound=ttk::level_lamp_bound_to;   // D57F (prop_lights.cpp)
    ttk::prop_signal_now=ttk::signal_now;              // D41Y (prop_lights.cpp)
    psx_mod_register_activation_plugin("ttk.widescreen",[] {ttk::widescreen_activate();ttk::stall_log_start();});   // D24W1: the stall log from the first frame
    for (uint32_t address: {0x8004ac08u,0x80076330u,0x80081a48u,0x8002b9f4u,0x800493a4u,0x80054308u,0x8005a210u,0x80059db0u,0x80048410u,0x8004b644u,0x8003ebf4u,0x8002a7fcu,0x80058120u,0x80097a44u,0x80054218u,0x80053404u,0x80053500u,0x800539f8u,0x800780b4u,0x8003ade4u,0x8003aa48u,0x800348d8u,0x8001ca4cu,0x8002a038u,0x800b4d9cu,0x800b4d2cu,0x800292a0u,0x80033e40u,0x800341e4u,0x80033f5cu,0x80051cf0u,0x80051890u,0x8008ba30u,0x8001fc44u,0x8006276cu,0x80062b48u,0x8002ffecu,0x800455bcu,0x80055e80u,0x800411b8u})
        psx_mod_register_function_entry_plugin("ttk.modern.controls",address,ttk::hook);
    // D17AQ dormant enemies: spawner range, spawner tick, actor prep, the empty
    // class handler and the call after the actor loop.
    if(ttk::duke_link_trace()) for(uint32_t a:{0x8001c918u,0x8001c9acu,0x8001c6acu})psx_mod_register_function_entry_plugin("ttk.duke.link",a,ttk::duke_link_trace_hook);   // D49H developer trace
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x80099164,[](CPUState* cpu,uint32_t){ttk::reach_range(cpu);});
    // D36P: the game's beam (start, update): Duke's teleports run short.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x80099614,[](CPUState* cpu,uint32_t){ttk::teleport_beam_start(cpu);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x800996f4,[](CPUState* cpu,uint32_t){ttk::teleport_beam_update(cpu);});
    ttk::crowd_bound_register();   // D17BF8A developer cost bound
    ttk::freezer_register();       // D77: the damage handlers' native bodies
    ttk::doom_sight_register();    // D17BF8C Doom sight (horde mode only)
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x80099530,[](CPUState* cpu,uint32_t){ttk::vista_spawner_center(cpu);ttk::cast_tick(cpu);ttk::reach_tick(cpu);ttk::sleeping_update(cpu);ttk::far_probe(cpu);ttk::actor_lists_watch();});
    // D17BF2/D17BF1: Duke's projectiles before each sweep (round range, far wakes).
    psx_mod_register_function_entry_plugin("ttk.far.hits",0x8006dd2c,[](CPUState* cpu,uint32_t){ttk::far_hits_sweep(cpu);ttk::freezer_sweep(cpu);});
    // D17BF3: the spawner setup at level load (more enemy slots).
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8009934c,[](CPUState* cpu,uint32_t){ttk::reach_slots_setup(cpu);});
    // D17BF6: the enemy pool in mod memory (pinned now, once) and the level
    // load's heap requests.
    ttk::enemy_pool_reserve();
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8002b8bc,[](CPUState* cpu,uint32_t){ttk::pool_alloc_entry(cpu);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8002b834,[](CPUState* cpu,uint32_t){ttk::pool_after_load(cpu);});
    // D08A44: the object loop's draws and its step (night-vision creatures).
    for(uint32_t address:ttk::nv_draws) psx_mod_register_function_entry_plugin("ttk.night.vision.look",address,ttk::night_vision_object_entry);
    psx_mod_register_function_entry_plugin("ttk.night.vision.look",0x8001ca4cu,ttk::night_vision_object_step);
    // D41B: every round's launch and impact (shot lights).
    psx_mod_register_function_entry_plugin("ttk.lights",0x800718ac,[](CPUState* cpu,uint32_t){ttk::lights_launch(cpu);});
    psx_mod_register_function_entry_plugin("ttk.lights",0x8006f1b8,[](CPUState* cpu,uint32_t){ttk::lights_impact(cpu);ttk::freezer_bounce(cpu);});
    // D47: a shot from rest smokes at the drawn muzzle (gun call, then Duke's draw).
    psx_mod_register_function_entry_plugin("ttk.muzzle.settle",0x8003c500,[](CPUState* cpu,uint32_t){ttk::muzzle_settle_shot(cpu);});
    psx_mod_register_function_entry_plugin("ttk.muzzle.settle",0x80032bd8,[](CPUState* cpu,uint32_t){ttk::muzzle_settle_drawn(cpu);});
    // D41I developer probe: DNTTK_LIGHT_PROBE=<hex>[,<hex>...] counts entries of
    // game functions that carry the mod hook (note 413 section 11).
    if(const char* probe=std::getenv("DNTTK_LIGHT_PROBE")) for(const char* q=probe;*q;) {
        char* end=nullptr;const unsigned long a=std::strtoul(q,&end,16);if(end==q) break;
        if(a) psx_mod_register_function_entry_plugin("ttk.lights.probe",(uint32_t)a,[](CPUState* cpu,uint32_t fn){ttk::lights_probe_entry(cpu,fn);});
        q=*end?end+1:end;
    }
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x80028a2c,[](CPUState* cpu,uint32_t){ttk::lights_shake(cpu);ttk::rumble_shake(cpu);ttk::earthquake_native_shake(cpu);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x80025944,[](CPUState* cpu,uint32_t){ttk::reach_hold(cpu);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x800632b8,[](CPUState* cpu,uint32_t){ttk::reach_release(cpu);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x800374cc,[](CPUState* cpu,uint32_t){ttk::open_sky_object_pass(cpu);ttk::sleeping_draw(cpu);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8006cefc,[](CPUState*,uint32_t){ttk::reach_restore();});
    // D08O2A: a shared matrix routine; its own hook keeps the per-joint cost to a few compares.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x800b42ec,[](CPUState* cpu,uint32_t){ttk::hop_root(cpu);ttk::shimmy_pose_root(cpu);ttk::swim_aim_arm(cpu);ttk::climb_aim_arm(cpu);});
    // D08AA, D22H11: a shared rotation; only the swim tail's call (ra 0x80046ec8) and the climb's up question (ra 0x8007dc84) go further.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x80066e34,[](CPUState* cpu,uint32_t){if(cpu->gpr[31]==0x80046ec8u)ttk::swim_pace(cpu);else if(cpu->gpr[31]==0x8007dc84u)ttk::ladder_up_segment(cpu);});
    // Shared bone lookup: D08AF plunge sweep, D08J5 pole floor probe and D08AC final water-entry
    // neck query only. Other joint lookups retain the cheap caller check.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8003964c,[](CPUState* cpu,uint32_t){if(cpu->gpr[31]==0x8007a9f8u)ttk::swim_plunge_sweep(cpu);else if(cpu->gpr[31]==0x8007d7fcu)ttk::pole_probe_floor(cpu);else if(cpu->gpr[31]==0x8005610cu)ttk::hook(cpu,0x8003964c);});
    // D22H7: TIME TO KILL's crystal placement lines (any order).
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x80092dfc,[](CPUState* cpu,uint32_t){if(ttk::input_modernized())ttk::crystal_hint_entry(cpu);});
    // D08A4: the sound routine; only the pickup tail's call (ra 0x800828d8) goes further.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8006b73c,[](CPUState* cpu,uint32_t){ttk::steroids_damage_restore();ttk::sound_logged(cpu);ttk::d08q10_sound_trace(cpu,0x8006b73c);ttk::lights_sound(cpu);ttk::rumble_sound(cpu);ttk::blast_audio_positional(cpu);if(cpu->gpr[31]==0x800828d8u){ttk::steroids_pickup_sound(cpu);ttk::pickup_flash_sound(cpu);ttk::rumble_pickup(cpu,true);}});
    // D27A: the player update; only Duke's call goes further.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x800412a4,[](CPUState* cpu,uint32_t){ttk::steroids_damage_restore();if(cpu->gpr[4]==ttk::player){ttk::duke_shade_tick();ttk::lights_tick();ttk::blast_audio_tick();ttk::rumble_tick();ttk::drill_tick(cpu);ttk::flash_frame(cpu);ttk::freezer_tick();ttk::run_click_presync();ttk::jet_water_start(cpu);ttk::grounded_water_jet_close_arm(cpu);}});
    // D12C: the damage sphere; only the original kick's call (ra 0x80049098) goes further.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x800a979c,[](CPUState* cpu,uint32_t){ttk::steroids_damage_restore();ttk::far_kick_entry(cpu);if(cpu->gpr[31]==0x80049098u)ttk::kick_sphere_entry(cpu);});
    // D17BF4: radius damage (blasts) and flame damage reach sleeping copies.
    psx_mod_register_function_entry_plugin("ttk.far.hits",0x800a9bf8,[](CPUState* cpu,uint32_t){ttk::far_area_entry(cpu,true);});
    psx_mod_register_function_entry_plugin("ttk.far.hits",0x800a9ee0,[](CPUState* cpu,uint32_t){ttk::far_area_entry(cpu,false);});
    // D08A8: the composition's call after the status bar when 0x8001fc44 is skipped.
    // D73: the challenge countdown (its text call; the box follows it).
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8008b454,[](CPUState* cpu,uint32_t a){ttk::challenge_timer_entry(cpu,a);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8002e850,[](CPUState* cpu,uint32_t){ttk::steroids_damage_restore();if(cpu->gpr[31]==0x800265d4u){ttk::steroids_hud_restore();ttk::widescreen_hud_restore();ttk::flash_dead_frame();ttk::teleport_frame();}});
    // D09C: the original's three vibration calls (rumble.inc).
    for(uint32_t address:{0x8001e840u,0x8001e8a4u,0x8001e97cu}) psx_mod_register_function_entry_plugin("ttk.rumble",address,ttk::rumble_native);
    // D35I: authenticated wall motion before the native climb dispatcher.
    psx_mod_register_function_entry_plugin("ttk.wall.climb",0x80043eb8,[](CPUState* cpu,uint32_t){ttk::wall_climb_dispatch(cpu,cpu->gpr[31]);});
    psx_mod_register_function_entry_plugin("ttk.climb.fire",0x80043eb8,[](CPUState* cpu,uint32_t){ttk::climb_fire_dispatch(cpu);});
    // D08Z5: the slope jump's first airborne update, before D08Z1 sees the velocity.
    psx_mod_register_function_entry_plugin("ttk.wall.backflip",0x8003ebf4,[](CPUState* cpu,uint32_t){ttk::wall_backflip_climb(cpu);});
    // D08Z1: after ttk.modern.controls at the same entry, so the velocity is final.
    // D08AH3-5: the first player update after a savestate load, Vanilla too.
    psx_mod_register_function_entry_plugin("ttk.motion.loaded",0x8005a210,[](CPUState* cpu,uint32_t){if(cpu->gpr[4]==ttk::player && !ttk::guest_busy)ttk::motion_loaded();});
    psx_mod_register_function_entry_plugin("ttk.stand.reveal",0x80055e80,[](CPUState* cpu,uint32_t){if(cpu->gpr[4]==ttk::player && !ttk::guest_busy)ttk::stand_jump_reveal();});
    psx_mod_register_function_entry_plugin("ttk.jump.walls",0x8003ebf4,[](CPUState* cpu,uint32_t){ttk::stand_jump_entry(cpu);ttk::jump_walls_presolve(cpu);ttk::jump_walls_bounce_rerun(cpu);});
    // D08Z2: the sound call; only the bounce's contact sound (ra 0x80055a10) goes further.
    // D22J: the frame flip, right after the sound update (sound_nodes.inc).
    psx_mod_register_function_entry_plugin("ttk.sound.nodes",0x8001fcbc,[](CPUState*,uint32_t){ttk::sound_nodes_flip();});
    psx_mod_register_function_entry_plugin("ttk.jump.walls",0x8006bbd8,[](CPUState* cpu,uint32_t){ttk::d08q10_sound_trace(cpu,0x8006bbd8);ttk::jump_walls_bounce_sound(cpu);if(cpu->gpr[31]==0x80082d3cu){ttk::pickup_flash_sound(cpu);ttk::rumble_pickup(cpu,false);ttk::mission_pickup_message(cpu);}});
    // D08Z5: the slope slide start (after the mode 2 store), its fall start and that fall's launch rotation.
    psx_mod_register_function_entry_plugin("ttk.wall.backflip",0x8005446c,[](CPUState* cpu,uint32_t){ttk::wall_backflip_slide_start(cpu);});
    psx_mod_register_function_entry_plugin("ttk.wall.backflip",0x8003f060,[](CPUState* cpu,uint32_t){ttk::wall_backflip_fall(cpu);});
    psx_mod_register_function_entry_plugin("ttk.wall.backflip",0x80066e34,[](CPUState* cpu,uint32_t){ttk::wall_backflip_launch(cpu);});
    // D08Z5: the slide's jump start (99/100 backwards) at the lower-body initializer.
    psx_mod_register_function_entry_plugin("ttk.wall.backflip",0x800493a4,[](CPUState* cpu,uint32_t){ttk::wall_backflip_jump(cpu);});
    // D08A13: Duke's damage handler; running steroids no longer shield the hit.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x800a40a8,[](CPUState* cpu,uint32_t){ttk::steroids_damage_entry(cpu);ttk::bio_mask_damage_entry(cpu);ttk::damage_flash_entry(cpu);ttk::rumble_damage_entry(cpu);});
    // D08A12: the held-throwable handler; dynamite stays unlit until fire.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8004dea4,[](CPUState* cpu,uint32_t){ttk::dynamite_entry(cpu);});
    // D08A12: the sparks and the sizzle; only the unlit stick's calls (ra 0x8004e138 / 0x8004e154) go further.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8006d594,[](CPUState* cpu,uint32_t){ttk::dynamite_sparks(cpu);});
    // D49I: a dormant enemy neither hears the noise loop nor calls out (enemy_reach.inc).
    psx_mod_register_function_entry_plugin("ttk.enemy.reach",0x8001ca4c,[](CPUState* cpu,uint32_t){ttk::reach_noise_step(cpu);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x8006b270,[](CPUState* cpu,uint32_t){ttk::jet_loop_request(cpu);ttk::reach_noise_voice(cpu);ttk::d08q10_sound_trace(cpu,0x8006b270);if(cpu->gpr[31]==0x80054cb0u)ttk::hook(cpu,0x8006b270);if(cpu->gpr[31]==0x80054ce4u)ttk::landing_fire_keep(cpu);if(cpu->gpr[31]==0x800538c4u)ttk::weapon_feel_bump(cpu);ttk::dynamite_sizzle(cpu);ttk::lights_sound_water(cpu);ttk::rumble_sound(cpu);ttk::blast_audio_plain(cpu);});
    // D24M: an actor's lists back to the pool: its own removal, its row's, the level's teardown. Kept last: the training counts go by a hook's place here.
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x800964e4,[](CPUState* cpu,uint32_t){ttk::actor_lists_removed(cpu);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x80096924,[](CPUState* cpu,uint32_t){ttk::actor_lists_row_removed(cpu);});
    psx_mod_register_function_entry_plugin("ttk.modern.controls",0x80026f90,[](CPUState* cpu,uint32_t){ttk::actor_lists_teardown(cpu);});
    psx_mod_register_function_entry_plugin("ttk.actor.lists",0x8002b9f4,[](CPUState* cpu,uint32_t){ttk::actor_lists_reclaim(cpu);});
}
