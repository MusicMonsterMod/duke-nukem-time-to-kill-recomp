// D19: the Modernized title OPTIONS menu, replicated and extended. The original
// OPTIONS screen (frontend state 0x800d24e4 = 12, sub-screen 0x800d24d2 = 9,
// handler 0x800841c4) lists SOUND, CONTROLLER and GAME SETTINGS. Modernized
// shows the same list plus PC CONTROLS, DISPLAY and MODERNIZED, and those
// three screens, all drawn by the game's own code: text 0x8008b454, text width
// 0x8008b3c8, sprites 0x8008b678 (the prompt buttons), sliders 0x80083c40 /
// 0x80083edc and the menu sounds 0x8006bbd8. Nothing is drawn by the host, so
// the screens match the originals glyph for glyph and the D17 frontend
// interpolation redraws them like any menu.
//
// While one of these screens is up the sub-screen is 8, a value the frontend's
// handler table (0x80013200) leaves without a handler: the guest draws no menu
// and reads no menu input, and the attract demo keeps playing behind. SOUND,
// CONTROLLER and GAME SETTINGS still run the original handlers (sub-screens 7,
// 4, 11); they return 9, which brings our OPTIONS back with that item
// highlighted. Back from OPTIONS is the original's: sub-screen 10, cursor 0.
//
// Settings: a change is kept as a draft until CONFIRM (CANCEL drops it), as on
// GAME SETTINGS. Confirmed values are written to DNTTK_MENU_SETTINGS_FILE,
// which run.py folds into the Modernized profile when the game closes (and on
// the next launch). Options marked live also apply at once (ttk_live_env).
// Contract: documentation/145-d19-game-menu.md.
//
// D19H: in gameplay the pause menu (0x800be56a = 12) and the death screen (15)
// become lists in the same style (RESUME, MISSION BRIEFING, OPTIONS, LOAD
// GAME, RESTART LEVEL, MAIN MENU; CONTINUE, LOAD GAME, RESTART LEVEL, QUIT)
// on the free screen values 8 and 9, with YES / NO prompts. Each choice does
// what the original's handler and main loop do with it (LOAD GAME: D19K). Contract: documentation/147-d19h-pause-menu.md.
//
// D19I: in gameplay our pages are drawn at the pause dispatch, where the
// original draws its pause text, so they are as bright as the original's
// (documentation/148-d19i-menu-brightness.md).
//
// D19M: QUIT GAME at the end of both lists asks QUIT GAME? (NO first); YES
// sends the window's own close event, so the program shuts down exactly as
// when the window is closed (documentation/149-d19m-quit-game.md).
// D19P: the death list's QUIT reads QUIT TO MENU (asking QUIT TO MENU?);
// it still gives up through the game over screen to the title.
//
// D19K: LOAD GAME on the title, pause and death lists opens our LOAD GAME
// page instead of the memory card's: the savestate slots (D24B: level name,
// era, save time) as a list in the menu font, the chosen slot's thumbnail
// beside it (a host image placed on the game picture), then LOAD THIS GAME?.
// CONFIRM loads the slot as F7 does. The original's startup memory card
// check (frontend states 1-3) still runs, unseen and without its waits
// (documentation/169-d19k-load-game.md).
//
// D19J: the title main menu (frontend state 7), CHOOSE DIFFICULTY LEVEL (8),
// TWO PLAYER OPTIONS (8) and CHOOSE CHARACTER (9) are ours too, plus QUIT GAME.
// They run on state 12 with the free sub-screen 12 (no handler: the attract
// demo and its loads go on), drawn with the originals' own calls and
// positions, and keep their state in the originals' variables. Starting a
// game hands the last page to the original handler with one Cross press: it
// draws the same image and exits the frontend itself
// (documentation/150-d19j-title-menu.md).
//
// D20B: the one-player statistics screen (game mode 2) is ours too: the same
// lines, positions and prompts, drawn at the flip of its run handler, and SAVE
// opens our SAVE GAME page instead of the memory card's. The original still
// runs underneath (its timer is held, so it never shows its prompts or reads
// the pad, and its text is hidden); CONFIRM hands it the result its own Cross gives (documentation/179-d20b-statistics-screen.md).
#include "update_check.h"   // D24V
#include "psx_replay_local.h"
#include "game_menu.h"
#include "base_path.h"
#include "movie_player.h"   // D18F
#include "menu_latency.h"
#include "menu_click.h"
#include "sound_test_audio.h"
#include "night_vision_audio.h"
#include "spu.h"
#include "enemy_pool.h"
#include "console_syntax.h"
#include "hidden_titles.h"
#include "ttk_register.h"
#include <cctype>
#include <cmath>
#include "host_osd.h"
#include "live_env.h"
#include "power_saver.h"
#include "gpu.h"
#include "cpu_state.h"
#include "mod_plugins.h"
#include "code_identity.h"
#include "rumble.h"
#include "pc_input.h"
#include "modern_controls.h"
#include "weapon_aim.h"
#include "psx_replace_file.h"
#include "stall_log.h"   // D24W1
#include "psx_sdl.h"
#include "savestate.h"
#include "hud_frame.h"
#include "savestate_slots.h"
#include "ttk_font.h"
#include "inventory_hud.h"
#include "near_clip.h"
#include "challenge_era.h"
#include "screen_flash.h"   // D20L: the vista fade
#include "vista_camera.h"   // D20L
#include "level_select.h"   // D08G10
#include "../../psxrecomp/runtime/src/gpu_uv.h"   // D19Z8: the renderer's PS1 uv model
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include "credits_text.h"   // D19AQ (<cstring> comes with screen_flash.h)
#include <ctime>
#include <deque>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <string>
#include <vector>

extern "C" PSX_RL int g_psx_call_bail, g_precise_mode, g_ls_mode;


namespace ttk {bool frame_rate_live();bool frame_rate_set(const char* value);bool world_renderer_request(bool classic);}

namespace ttk {
namespace {
struct Guard {uint32_t address,size;const char* digest;};
// Read-only digests of the owned executable's bytes (tests/local/test_game_menu.py).
const Guard guards[]={
    {0x8008aa08u,0x640u,"7f6f1b1c43aa6c6f2ee5782a93f3b9ff790f876fefbbacc62315214eb952c0fc"}, // D21 native sound owner
    {0x8006acecu,0x5cu,"6df12d3b8a18e4bba04622510963bdb9a584f7e067a74b5991a37cf85a03cb39"}, // D21 native sound owner

    {0x80013200u,0x30u,"c8df06f70c493d55ff7bd25b49dd202cd611692bb6a445213eed75d5dcf75dd6"},        // frontend sub-screen handler table
    {0x80023228u,0xd8u,"f977b9b9f9075bc46ea87de071e8a37912fb9a2205bb521978ee07e7e9d1dec7"},  // state 12 entry and sub-screen dispatch
    {0x80083c40u,0x170u,"7ff2ef0497a53afcf63c77b1ccb414f0f56a439844ec59d150d605b6ff480841"},    // slider init
    {0x80083edcu,0x204u,"b26f6edb991ac07642f0fd54db110440042b5884fdd45a94f6a86492bd26eef3"},    // slider draw
    {0x8008411cu,0x418u,"bf064314cbaaf45fc8e26ccd6d489a541ce00344518bb82b1b727f2b2aac5d62"},  // prompt helper and the OPTIONS handler
    {0x80013558u,0x40u,"e38a09bc1b05e4f6850535e623455c202dadb6846e794b920a5094cbc8550df2"},   // pause menu handler table
    {0x80025fb0u,0x1b4u,"954687d1cca308195b7207a86abbd7343d565e70529d788655aeef18c545dd3d"},  // pause menu dispatch
    {0x80086174u,0x308u,"a51470c88430cd8b1d31be722968c6f26c74b2b8876ccf75f4a970218049f41a"},  // pause OPTIONS handler
    {0x8008b210u,0x3e8u,"4a2ed47060bc5ca37cc486f180c0a3f949b941d9ad1e0979a6ab7f480ed45cc9"},     // glyph, width and text
    {0x8008b678u,0x40u,"226e8fcb4f143545c487c091f96ca9a853daa3a332e5ab5ad9e66cd4038c188a"},    // sprite draw entry
    // Font glyph tables from 0x800c3f38 (0x800c3f32 and 0x800c3f34 are menu
    // variables). D19P: 0x800c3f94 is the selected item (D08A6), not guarded:
    // a state with an item selected failed the check and kept the original menus.
    {0x800c3f38u,0x5cu,"a73396cc61ae5213b2ebcbc29e8300c06854a58ada6ef55179341636c2f926ee"},
    // D19Q: GAME SETTINGS' word 0x800c3f9c (GORE, STATUS BARS) and GAME SPEED
    // 0x800c3fa0 are the player's settings (the memory card restores them):
    // not guarded. A check first made after a card with other settings had
    // loaded (a savestate restored early) kept the original menus.
    {0x800c3f98u,0x4u,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"},
    {0x800c3fa4u,0x38cu,"1833d1cc459e582980e7fed23d3171a68f99677561b9ad13626832bb9413b7ec"},
    {0x800c43b4u,0xf0u,"9ea07ba25cff15a7da9de43768b28d70b836cf13269c705e70e6730b55395b3b"},   // sprite records and font info
    {0x800c60f4u,0x400u,"1298dbf2ac90b8efff35a60c7ec93bc3dd6897d1434ec84ba5b1871093b09a7a"},  // text table
    // D19H: the pause and death screens our lists stand in for.
    {0x800857e4u,0x990u,"80acc5a03247a7a97930a0d8278cc68839fd0694914e5e1dee3cf04e5d5d4cc8"},  // pause top handler (12)
    {0x8008647cu,0x7f0u,"af33ec8f74e797df8f960b844588faa1011fdf22e8a6469ca34177a363b1da38"},  // death screen handler (15)
    {0x8002690cu,0x90u,"03968170f1610cb68b72423a8fb70e3664bd36899f7b5d15b2fdaba62fe67c19"},   // mode 1: dispatch, resume on 0
    // D42: Duke's death updates, the waiting state's CONTINUE and the pause entry.
    {0x80042be8u,0x11cu,"7519fc935fd5b59266746d8a3386d18728ca2734675e2fae943a2df6cd1d7d5f"},  // death update
    {0x80042d04u,0xe4u,"4eeded191034a67106d424529ea7137712fbf8e6be836850f634b4b058500d9c"},   // death update (second)
    {0x80042de8u,0x60u,"37ce5d5fbf140e0eb25865c08849d9f15019262dcaf03baeb15f5cad5720f96d"},   // waiting state: CONTINUE
    {0x800269a0u,0xd0u,"14c0c22e8b683b663ce5ae1be3e9df954b3af69a1804dcf04c8780eb77fc6006"},   // mode 1: Start pauses (not while waiting)
    {0x8003c240u,0xb4u,"1ebb4fd688ca5863ed818723201c41dd0064818e6c924291327950530f028668"},   // CD music: resume at the saved position
    {0x800c3d2cu,0x40u,"c9ef39aacbbd3027c182f6bdb255613e0794c223519cfcda97ce4a45a604c513"},   // level name string ids
    {0x800c3e10u,0x104u,"76189e6a61e1552476bb95a777ad819198c94812700157401ed2092b1f146fb8"},  // briefing string ids (13 x 10)
    {0x80094a38u,0x40u,"8e661ce6839ad2f8cefacf50eea5e0a97e9f547f5f060ce100590cc04d12f03b"},   // game event (restart, quit, replay)
    {0x8006ac24u,0x30u,"d45ab3dd28ba07a76ba1e90b5f64cc4ab0f3342cd41c224cbe0b5e022b8265d9"},   // resume: sound
    {0x8003c3dcu,0x40u,"b02ecd72ad0fe5b8072a35109c6e6c88ae7cd108fbfe80c604ab8a3999633b64"},   // resume: music
    {0x800c64f4u,0x26cu,"3716c4900759d23bbd1d3f71ca5024a5aef410814ab33aca47a435d1d6fd5945"},  // text table 0x100-0x19a (briefings)
    // D19J: the title pages we stand in for and the tables they read.
    {0x80022324u,0xfd8u,"cbcdd79ea3bfa28c53362e64f06b2bf3cb192bec173cdd906f1aa349e801b908"},  // frontend tick and states 0-12
    {0x800131b0u,0x34u,"14222073a6cd63ed99f8768a6ac93f00160a251c4ead8600cc096210b79636b8"},   // frontend state table
    {0x800131e8u,0x14u,"fe4a165c813fddb5da320da4e98bd354f3c4d3beee23f4728837ced6d7abb939"},   // main menu choice table
    {0x80084534u,0x318u,"f117c07c8be0dad501401838d2bc854c3b1a999a08808baa0187e89eb573a14d"},  // CHOOSE DIFFICULTY LEVEL
    {0x8008484cu,0x814u,"18b50b14cc0a6cdf340c521f56855fef0a0839921c294dab61750ec4d393d810"},  // TWO PLAYER OPTIONS
    {0x80085060u,0x6b0u,"5bbfb37b63bccf7306ddd0d46e2c9b7e163509795ece67dd50fddf601bd36ec5"},  // CHOOSE CHARACTER
    {0x800c3de4u,0x10u,"5cd023106a3b69feb9e1a71b77471c35d4a43b210a1751a4a3aab314a1dfc30f"},   // difficulty string ids
    {0x80016e8cu,0x30u,"9d528df15f856133001784171950a0e3c1a7c9d05b1ae7ecb1393b71a5f0b164"},   // two player levels, formats, characters
    // D19N: GAME SETTINGS' values, the pad layouts and the memory card's settings.
    {0x80089920u,0xacu,"755b97bdc2a6a2074cdca0f00b7c6c3d645c01f623163a83bfdb30874cb36031"},   // GAME SPEED apply
    {0x800899ccu,0x8e8u,"31f94a7078b4714634cd78d7a9bd4d56d49f97da7e6d014ffbc26ef908d260b7"},  // GAME SETTINGS handler
    {0x80082f64u,0x220u,"e860559817616eac4b4d75765356b5ea2ccf6a10b6f9e678d9ebcd9dbf572308"},  // card settings pack and unpack
    {0x8001e394u,0xb0u,"93339da683cb20d974a0bbdbd408155d2f24ceb84afdef270976b091aea716ce"},   // pad layout copies
    {0x800bda7cu,0x10u,"fb1a32f64869bc2512840a45c4e2191f18294129c8cfa8bc2f3d6d7b49b08bb3"},   // default pad layout
    {0x800270e8u,0xe8u,"eb6e3fbd7db19271a49d47b0767dafd6f9ff9d4035320933519db031d8d0ffe2"},   // D20B: game mode 1 exit (to the statistics screen)
    // D20B: game mode 2 (init, enter, the challenge, two-player and one-player
    // screens, run, next level, exit).
    {0x800271d0u,0x1018u,"49525d942bc3a82ceb034bde4dfc33f9b69b654a76fa60f2625907c8a3fbf572"},
    // D19AI: SOUND TEST plays (0x8006bbd8), finds (0x80068b20), checks
    // (0x80067e14) and stops (0x8006af44) sounds, and reads the sample
    // addresses the level's bank load lays out (0x8006a3ac, 0x800da730).
    {0x8006bbd8u,0x168u,"59f080ed7f58949ce909f9b1511ebf8e27b27cfc54542b5cbe3c84171f8e035d"},
    {0x80068b20u,0x70u,"61776b9fe8f6fa5cbc564b0b5efe4670415fc3c6a14bb8e6296ade8c7f368c32"},
    {0x80067e14u,0x60u,"5407218852086fba9d8b358de28b16223d3c3a344a4333df0fce2ba25b0440a7"},
    {0x8006af44u,0x58u,"a24e25d325033729369c54d909641ae8fa722e82d9d25400dc40103060f93415"},
    {0x8006a3acu,0x50u,"b0f3fcc7a47046d04e0204df83e6b36958a25d9c05ebb3bd4b98424a0fd8d1bd"},
};
std::array<std::vector<uint32_t>,sizeof guards/sizeof guards[0]> expected;

constexpr uint32_t game_mode=0x800bcbb0, controller_pad=0x800be56c, geometry=0x800d2210;
constexpr uint32_t image_counter=0x800bdbd0;
constexpr uint32_t fn_text=0x8008b454, fn_width=0x8008b3c8, fn_sprite=0x8008b678;
constexpr uint32_t fn_slider_init=0x80083c40, fn_slider_draw=0x80083edc, fn_sound=0x8006bbd8;
constexpr uint32_t fn_prompt=0x8008411c, sprites=0x800c43b4, sentinel=0x800000fc;
// D19G: the glyph call (0x8008b210) adds one 40-byte packet at the pointer
// 0x800d67a8, its CLUT at +14. Section headings use the font column's amber
// ramp (row 239, 14 rows below gold 225; entry 0 transparent like gold's).
constexpr uint32_t glyph_next=0x800d67a8, glyph_size=40;
constexpr int clut_amber=14*64;
// D19T: the font has no double quote (the small font's '"' entry is its
// apostrophe, the large one's stray pixels): a quote is two of its own
// apostrophes, closing as they are, opening turned half round (both texture
// axes flipped over the apostrophe's ink rows). Glyph call (char, x, y, flags);
// glyph table 0x800c3f30 + font * 0x100 + char * 4: u, v, width (guarded).
constexpr uint32_t fn_glyph=0x8008b210, glyph_table=0x800c3f30;
struct QuoteMetrics {int pair_step,ink_rows;};
const QuoteMetrics quote_metrics[]={{5,8},{6,10}}; // small font, menu font
// D20D: the small font has no '!' or '%' either. They are the Modernized text
// pack's (build_ttk_fonts.py: D24C '!' from I and period, D24E '%' as './.'),
// drawn here as 1-row runs copied from the font's own I, '.' and '/' texels
// (analysis d20d-stats/runs.py): {x, row, length, u, v} from the pen. The game's
// glyph quads take u..u+w, v..v+11 at x..x+w, y..y+11 (exclusive).
struct GlyphRun {uint8_t x,y,n,u,v;};
constexpr GlyphRun small_bang[]={{3,0,4,18,84},{3,1,5,18,85},{2,2,5,17,86},{2,3,3,17,87},{5,3,1,21,87},{2,4,2,17,88},
    {4,4,1,21,88},{1,5,3,16,89},{4,5,1,21,89},{1,6,4,16,94},{0,8,6,17,80},{0,9,6,17,81},{1,10,4,16,94}};
constexpr GlyphRun small_percent[]={{0,0,6,17,80},{8,0,2,20,84},{0,1,6,17,81},{7,1,4,19,85},{1,2,4,16,94},{7,2,4,19,86},
    {6,3,4,18,87},{6,4,4,27,76},{5,5,4,19,80},{5,6,4,18,90},{4,7,4,17,90},{4,8,4,18,90},{9,8,6,17,80},{3,9,4,16,92},
    {9,9,6,17,81},{4,10,3,16,94},{10,10,4,16,94}};
// D19N: a row with no effect is drawn at this texture modulation (0x80 is
// full; D08A6 dims an off gadget's digits the same way). The font's gray CLUT
// row 224 has an opaque entry 0: it drew a box behind each glyph.
constexpr uint8_t dim_level=0x48;
// D20K: dimmed / recolored strings that continued past the packet ring's
// wrap (each one drew undimmed or gold for a frame before D20K).
uint64_t glyph_wraps[2]={0,0};
constexpr uint16_t ours_sub=8, death_sub=9;
// D19N: the original GAME SETTINGS' values (0x800899cc): the settings word
// (bit 0 AUTO AIM, bits 1-2 GORE 0-2, bit 3 STATUS BARS, bit 4 vibration,
// bit 5 a vibrating pad) and GAME SPEED (0-100), applied by 0x80089920. The pad
// layouts (16 bytes per pad, default 0x800bda7c) are the original CONTROLLER's.
// The memory card's settings are packed by 0x80082f64 and unpacked by
// 0x80083070, which ends with 0x80089920 (return 0x8008315c).
constexpr uint32_t settings_word=0x800c3f9c, game_speed=0x800c3fa0, fn_game_speed=0x80089920;
constexpr uint32_t pad_layouts=0x800d1b60, default_layout=0x800bda7c, layout_size=16;
constexpr uint32_t fn_card_pack=0x80082f64, card_unpacked=0x8008315cu;
constexpr uint16_t auto_aim_bit=1, gore_bits=6, status_bars_bit=8;
// D19H: the pause menu (0x800be56a = 12, its prompt 0x800dd1c4, reset flag
// 0x800c3f28) and the death screen (15, prompt 0x800dd1c6, reset 0x800c3f34).
// D19K: their LOAD (pause screen 5, death prompt 3) is no longer used.
constexpr uint32_t pause_screen=0x800be56a;
constexpr uint32_t pause_reset=0x800c3f28, death_reset=0x800c3f34;
constexpr uint32_t level_index=0x800be570, players=0x800c27bc, continues=0x800d7411;
constexpr uint32_t level_names=0x800c3d2c, briefings=0x800c3e10, strings=0x800c60f4;
constexpr uint16_t pause_top=12, death_top=15;
constexpr uint32_t paused=0x800be568, player=0x800d7198, player_size=0x8a4, player_flags=0x224;
constexpr uint32_t fn_resume_sound=0x8006ac24, fn_resume_music=0x8003c3dc, fn_event=0x80094a38;
constexpr uint32_t continue_request=0x800d71cd; // byte 2: the death screen's CONTINUE (not the challenge stages)
// D42: the death scene. Duke's death updates (0x80042be8, 0x80042d04) count
// the player's +0x3a down by the tick's fields (0x800d21fc). When it runs out
// a one-player game with continues left (+0x279) sets the waiting state
// (+0x15 = 0x19, +0x35 = 1) and opens the death screen (paused, 15); with
// none it gives up (event 0xff). Modernized holds the count above the tick's
// fields, so the scene stays live (the original pause on Start works there,
// 0x800269a0 refuses only the waiting state), until Open (the USE binding)
// lets it run out. Continues never run out: the count is kept at one or more.
// Escape on the death list puts the death state back and resumes the scene.
constexpr uint32_t fn_death_update=0x80042be8, fn_death_update_alt=0x80042d04;
constexpr uint32_t death_timer=player+0x3a, player_state=player+0x15;
constexpr uint8_t state_waiting=0x19;
// The CD music player (documentation/182): drive state, saved music position,
// resume at that position.
constexpr uint32_t cd_state=0x800c26a8, music_position=0x800d7184, fn_music_resume=0x8003c240;
constexpr uint16_t restart_code=13, main_menu_code=1; // the pause handler's results the main loop acts on
constexpr uint32_t event_replay=0xfd, event_restart=0xfe, event_quit=0xff;
// Text ids: YES, NO, REALLY QUIT?, RESTART LEVEL?, CONFIRM CONTINUE, CONFIRM
// REPLAY.
constexpr int text_yes=0xfb, text_no=0xfc, text_quit=0x102, text_restart=0x103;
constexpr int text_continue=0x104, text_replay=0x113;
constexpr int text_last=0x19a; // the highest id a level name or briefing uses (guarded)
// D19J: the frontend (state 0x800d24e4 and its handlers' variables).
constexpr uint32_t fe_state=0x800d24e4, fe_cursor=0x800d24e6, fe_items=0x800d2528, fe_timer=0x800d24d0, fe_fields=0x800d21fc;
constexpr uint32_t players_choice=0x800bdea4, level_choice=0x800bdeaa;
constexpr uint32_t diff_cursor=0x800c3d7c, diff_saved=0x800c3df6, diff_fresh=0x800c3df8, diff_ids=0x800c3de4;
constexpr uint32_t two_cursor=0x800dd1b0, two_split=0x800dd1b2, two_level=0x800c3dfc, two_time=0x800c3dfe, two_kills=0x800c3e00;
constexpr uint32_t two_fresh=0x800c3e04, split_mode=0x800be564, two_levels=0x80016e8c, two_format=0x80016e98;
constexpr uint32_t char_choice=0x800dd1b8, char_locks=0x800dd1c0, char_saved=0x800c3e08, char_fresh=0x800c3e0c, char_ids=0x80016ea4;
// Pad history words (0x8001d5ac): pad 1 from +0x10 (Start), pad 2 0x54 on;
// bit 0 = pressed at this tick, bit 1 = at the tick before.
constexpr uint32_t pad_history=0x800d1aa0, history_cross=0x3c;
constexpr uint32_t history_checked[]={0x10,0x14,0x18,0x1c,0x20,0x34,0x3c};
constexpr uint16_t title_sub=12, state_start=4, state_difficulty=8, state_character=9;
constexpr uint16_t idle_fields=0x4650; // state 6: the main menu's idle time before PRESS START
// Where the frontend calls 0x800220f4: state 12 before its sub-screen
// dispatch, states 8 and 9 before their handlers.
constexpr uint32_t from_options=0x80023248, from_difficulty=0x80023130, from_character=0x800231b4;
constexpr uint32_t demo_load=0x800d24e2; // D19O: 0 = a demo scene's blocking load (no pad read)
// D19K: the startup memory card check. State 1 shows CHECKING MEMORY CARD and
// probes the card (0x80082e6c) once its status 0x800bdeb0 (starts at -3) has
// counted up to -1; result 0 / 1 (a card) leads to state 2, else state 3.
// State 2 shows CHECKING SAVE GAME FILE, waits on 0x800d24d0 (-3 up to 0),
// reads the file (0x80083490) and unpacks the saved settings (0x80083070)
// before PRESS START (state 4). State 3 is the no card / not formatted / no
// free block message, left with CONTINUE (Cross) for state 4.
constexpr uint32_t card_status=0x800bdeb0, card_wait=0x800d24d0;
constexpr uint16_t state_card=1, state_save_file=2, state_card_message=3;
constexpr int text_checking_card=0x39, text_checking_save=0xf2;
constexpr uint32_t card_states_begin=0x80022440, card_states_end=0x80022664; // states 1 and 2
constexpr uint32_t card_unpaced_budget=300; // D19R: fields per tick, well above the probe's 90
// D20B: game mode 2, the statistics screen. Its run handler (0x80027df8)
// draws a screen between 0x8001fe60(2) and the flip 0x8001fcbc(1) (return
// 0x80027f4c), stores its result (0x800d2694: 1 SAVE, -1 CONTINUE) and leaves
// the mode when that is negative. Page 0x800d2672: 0 statistics, 1 the memory
// card's SAVE GAME (0x8008747c), 2 statistics after a save (CONTINUE only).
// The screens show their prompts and read the pad only once the timer
// 0x800d2670 (300 on entry, less the fields 0x800d21fc of each tick) is out:
// one player 0x800277dc, challenge stages 0x80027214 (two players 0x80027474).
constexpr uint32_t stats_timer=0x800d2670, stats_page=0x800d2672, stats_result=0x800d2694, tick_fields=0x800d21fc;
constexpr uint32_t flip=0x8001fcbc, stats_flip_ra=0x80027f4c;
// Game mode 1's exit (0x800270e8): end code 0x800be55e 4 (level complete), or
// 0xfe in a challenge stage, leads to mode 2. The image on screen is still the
// level's last; by mode 2's first flip it has been cleared.
constexpr uint32_t gameplay_exit=0x800270e8, end_code=0x800be55e;
constexpr uint32_t stats_one_begin=0x800277dc, stats_one_end=0x80027df8, stats_challenge_begin=0x80027214, stats_challenge_end=0x80027474;
constexpr uint16_t stats_wait_fields=300;
// The one-player screen's values: the player's kills (+0x3b6), time in ms
// (+0x398) and secrets (+0x3b0; D42: continues +0x279 no longer shown), the level's secret count,
// the challenge item found (0x800d79f6) and the challenge stages won (bits of
// 0x800d79f7 from stage 21).
constexpr uint32_t secrets_total=0x800beb18, challenge_found=0x800d79f6, challenges_done=0x800d79f7;
constexpr int text_kills_label=0x86, text_time_label=0x87, text_secrets_label=0x88;
constexpr int text_challenge_label=0xfa, text_completed=0xd5, text_failed=0xd6, text_save=0x17, text_continue_prompt=0x19;
// Text ids of the title pages (the originals pass the same).
constexpr int text_title1=1, text_title2=2, text_one=0x57, text_two=0x58, text_load=0x31, text_options=0x59;
constexpr int text_select=0x11, text_confirm=0x12, text_return=0x13, text_change=0x14, text_cancel=0x15, text_start=0x8a;
constexpr int text_difficulty=0x21, text_two_heading=0x2c, text_level=0x25, text_time=0x2d, text_kills=0x2e, text_split=0x24;
constexpr int text_horizontal=0x22, text_vertical=0x23, text_unlimited=0x2f, text_minutes=0x30;
constexpr int text_character=0xc9, text_player1=0xca, text_player2=0xcb;
constexpr uint16_t screen_no_titles=14; // 0x800be56a: the title pages leave their headings out
// Where OPTIONS lives: the title frontend (state 0x800d24e4 = 12, sub-screen
// 0x800d24d2, handler 0x800841c4) and the pause menu (mode 1, 0x800be56a,
// handler 0x80086174). Both use 8 as an unused screen with no handler.
struct MenuContext {
    uint16_t mode; uint32_t state; uint16_t state_value; uint32_t sub; uint16_t options,back;
    uint32_t cursor; const char* back_label;
};
const MenuContext contexts[]={
    {0,0x800d24e4u,12,0x800d24d2u,9,10,0x800c3de0u,"CANCEL"},
    {1,0,0,0x800be56au,2,12,0x800c3f32u,"RETURN"},
};
// The context showing OPTIONS (or one of our screens) now, else null.
const MenuContext* current_context() {
    const uint16_t mode=psx_mod_read_half(game_mode);
    for(const MenuContext& c:contexts)
        if(c.mode==mode && (!c.state || psx_mod_read_half(c.state)==c.state_value)) return &c;
    return nullptr;
}
// Screen values with no handler that our screens use: 8 (OPTIONS, settings,
// the pause list and its pages), 9 in gameplay (the death list), 12 on the
// title (D19J: the main menu and its pages).
bool our_screen(const MenuContext* c,uint16_t sub) {
    return sub==ours_sub || (c->mode==1 && sub==death_sub) || (c->mode==0 && sub==title_sub);
}
// Text flags: font << 8, 4 centered, 8 right-aligned, 1 highlighted (blue CLUT).
constexpr uint32_t font_small=0, font_menu=0x100, centre=4, right=8, blue=1;
constexpr uint32_t text_red=0x20;   // the text call's red (note 159)
enum Icon {icon_triangle=4, icon_circle=5, icon_cross=6, icon_square=7, icon_change=11, icon_select=12};

struct Choice {const char* label;const char* env;const char* json;};
// D19N: Game rows are the original GAME SETTINGS' own values in guest memory
// (saved on the memory card as before), never in the profile. D24W6: Computer
// rows belong to this computer (run.py keeps them beside the profile).
enum class Section {Controls, Presentation, Game, Sound, Computer};
struct Row {
    const char* label; Section section; const char* key; const char* env; bool live; const char* desc;
    std::vector<Choice> choices; int def; // a pick
    bool slider=false; int lo=0,hi=0,step=1; double scale=1; // value * scale is the setting
    bool link=false; // D19G: CONFIRM opens a page (KEY BINDINGS), no value of its own
    bool heading=false; // D19N: an amber section heading (ADVANCED), skipped by the cursor
    bool sound_test=false; // D19AI: CONFIRM opens SOUND TEST (link set too)
    bool customize=false; // D19Z14: CONFIRM opens CUSTOMIZE STYLE (link set too)
};
// One value per row: a choice index, or the slider value.
using Values=std::vector<int>;
struct Screen {const char* title; std::vector<Row> rows;};

const Choice on_off[]={{"ON","1","true"},{"OFF","0","false"}};
Row heading(const char* label) {Row r{label,Section::Controls,nullptr,nullptr,false,"",{},0};r.heading=true;return r;}
// Enum rows use the existing draft/apply_live/atomic write_settings path.
Row view_row(const char* label,const char* key,const char* env,const char* help,bool action=false) {
    return {label,Section::Controls,key,env,true,help,
        action?std::vector<Choice>{{"FIRST PERSON","first","\"first\""},
                                   {"THIRD PERSON","legacy-third","\"legacy-third\""}}:
               std::vector<Choice>{{"THIRD PERSON","third","\"third\""},
                                   {"FIRST PERSON","first","\"first\""}},0};
}
// D19N (user-approved layout A, 2026-10-20): OPTIONS is SOUND (D21 now
// owns its page), CONTROLS, DISPLAY and GAMEPLAY with the everyday rows, and ADVANCED
// with every original / modern switch under section headings. The original
// CONTROLLER (pad layout) is not offered: Modernized play needs the default
// layout (enforce_modern_settings). GAME SETTINGS' rows moved: GORE and STATUS
// BARS to GAMEPLAY; AUTO AIM (now the profile's aim assist, written into the
// game) and GAME SPEED to ADVANCED > ORIGINAL GAME, with the RED DOT that
// AUTO AIM drives (user review, 2026-10-20); D10H3 moved AUTO AIM to ADVANCED >
// COMBAT once its default became HITSCAN. Contract: documentation/166-d19n-options-layout.md.
Row sound_test_row() {
    Row r{"SOUND TEST",Section::Controls,nullptr,nullptr,true,"EVERY SOUND OF THIS LEVEL. CONFIRM OPENS",{},0};
    r.link=true;r.sound_test=true;return r;
}
Row customize_row() {
    Row r{"CUSTOMIZE STYLE",Section::Controls,nullptr,nullptr,true,"EVERY ROW THE STYLE SETS, ONE BY ONE. CONFIRM OPENS",{},0};
    r.link=true;r.customize=true;return r;
}
constexpr int gameplay_screen=2, style_screen=5;
std::vector<Screen> make_screens() {
    std::vector<Screen> s(6);
    s[4]={"SOUND",{
        {"MASTER VOLUME",Section::Sound,"sound_master","DNTTK_SOUND_MASTER",true,"VOLUME OF ALL GAME AUDIO",{},100,true,0,100,5},
        {"SOUND EFFECTS",Section::Sound,"sound_effects","DNTTK_SOUND_EFFECTS",true,"WEAPONS, WORLD SOUNDS AND GADGET CUES",{},100,true,0,100,5},
        {"MUSIC",Section::Sound,"sound_music","DNTTK_SOUND_MUSIC",true,"THE ORIGINAL GAME MUSIC VOLUME",{},100,true,0,100,5},
        {"SPEECH",Section::Sound,"sound_speech","DNTTK_SOUND_SPEECH",true,"THE ORIGINAL GAME SPEECH VOLUME",{},100,true,0,100,5},
        {"SOUND MODE",Section::Sound,"sound_mode","DNTTK_SOUND_MODE",true,"STEREO OR MONO SOUND",
         {{"STEREO","0","0"},{"MONO","1","1"}},0},
        // D53B: EDuke32's Duke talk. A controls value (not one of the five
        // sound slots, which stay rows 0-4); OFF plays his lines silently.
        {"DUKE TALK",Section::Controls,"duke_talk","DNTTK_DUKE_TALK",true,"OFF: DUKE NEVER SPEAKS. EDUKE32 HAS THE SAME OPTION",
         {{"ON","on","\"on\""},{"OFF","off","\"off\""}},0},
        // D76: a free song in the INTRO, for people who record (movie_player.cpp).
        {"STREAMER MODE",Section::Controls,"streamer_mode","DNTTK_STREAMER_MODE",true,"SWAPS THE LICENSED INTRO SONG",
         {{"OFF","off","\"off\""},{"ON","on","\"on\""}},0},
        // D19AI: SOUND TEST, the last row, its speaker icon as the value.
        sound_test_row(),
    }};
    s[0]={"CONTROLS",{
        // D19Z14: CONTROL SCHEME, the first row before, is on CUSTOMIZE STYLE.
        // D19AG: the keyboard's list or the gamepad's: CHANGE picks one (shown
        // as their icons), CONFIRM opens it; the device used last is picked.
        {"KEY BINDINGS",Section::Controls,nullptr,nullptr,true,"KEYS OR GAMEPAD BUTTONS. CHANGE PICKS, CONFIRM OPENS",
         {{"KEYBOARD","keyboard","\"keyboard\""},{"GAMEPAD","gamepad","\"gamepad\""}},0,false,0,0,1,1,true},
        {"MOUSE SENSITIVITY",Section::Controls,"mouse_sensitivity","DNTTK_MOUSE_SENSITIVITY",true,
         "HOW FAR THE CAMERA TURNS FOR EACH MOUSE MOVE",{},12,true,1,200,1,0.01},
        {"INVERT MOUSE",Section::Controls,"invert_y","DNTTK_MOUSE_INVERT_Y",true,
         "MOVING THE MOUSE UP LOOKS DOWN",{{"OFF","0","false"},{"ON","1","true"}},0},
        {"TWO PLAYER INPUT",Section::Controls,"split_devices","DNTTK_SPLIT_DEVICES",true,
         "TWO PADS: A PAD EACH. KEYS AND PAD: PLAYER 1 ON THE KEYBOARD",
         {{"TWO PADS","two-pads","\"two-pads\""},{"KEYS AND PAD","keyboard-pad","\"keyboard-pad\""}},0},
        // D09D: how the left stick runs and how the right stick turns.
        {"STICK RUN",Section::Controls,"controller_run","DNTTK_CONTROLLER_RUN",true,
         "ALWAYS: PUSH FURTHER TO RUN. TOGGLE, HOLD: A BUTTON RUNS",
         {{"ALWAYS","always","\"always\""},{"TOGGLE","toggle","\"toggle\""},{"HOLD","hold","\"hold\""}},0},
        {"TURN FEEL",Section::Controls,"controller_feel","DNTTK_CONTROLLER_FEEL",true,
         "STEADY AIMS BEST, QUICK SPINS FASTEST. LINEAR: NO CURVE",
         {{"STEADY","steady","\"steady\""},{"BALANCED","balanced","\"balanced\""},{"QUICK","quick","\"quick\""},{"LINEAR","linear","\"linear\""}},1},
        {"STICK LOOK",Section::Controls,"controller_speed","DNTTK_CONTROLLER_SPEED",true,
         "RIGHT STICK TURN SPEED IN DEGREES PER SECOND",{},200,true,30,360,10},
        {"STICK DEADZONE",Section::Controls,"controller_deadzone","DNTTK_CONTROLLER_DEADZONE",true,
         "HOW FAR THE STICKS MOVE BEFORE THEY COUNT, IN PERCENT",{},15,true,5,50,5},
        {"INVERT CONTROLLER",Section::Controls,"controller_invert_y","DNTTK_CONTROLLER_INVERT_Y",true,
         "MOVING THE RIGHT STICK UP LOOKS DOWN",{{"OFF","0","false"},{"ON","1","true"}},0},
        // D09C: controller rumble (rumble.h); each step plays a sample on the pad.
        {"VIBRATION",Section::Controls,"vibration","DNTTK_VIBRATION",true,
         "HOW STRONGLY THE GAMEPAD RUMBLES. CHANGE IT TO FEEL IT",{},100,true,0,100,10},
        // D19F: the menu prompts' buttons (pc_prompts).
        {"PROMPT ICONS",Section::Controls,"prompt_icons","DNTTK_PROMPT_ICONS",true,"BUTTONS SHOWN IN MENUS. AUTOMATIC: THE LAST DEVICE USED",
         {{"AUTOMATIC","automatic","\"automatic\""},{"KEYBOARD","keyboard","\"keyboard\""},{"PLAYSTATION","playstation","\"playstation\""},{"XBOX","xbox","\"xbox\""}},0},
    }};
    s[1]={"DISPLAY",{
        // D23P2: a grade sets RESOLUTION, LIGHTING, LIVE SHADOWS and DRAW
        // DISTANCE (graphics_grade); changing one of them makes it CUSTOM.
        // D23AF8: FRAME RATE is the player's own row, never set by a grade.
        {"GRAPHICS",Section::Controls,"graphics","DNTTK_GRAPHICS",true,"QUALITY PRESET. AUTO PICKS ONE FOR YOUR GPU",
         {{"AUTO","auto","\"auto\""},{"SIMPLE","simple","\"simple\""},{"BALANCED","balanced","\"balanced\""},
          {"PRETTY","pretty","\"pretty\""},{"ULTRA","ultra","\"ultra\""},{"CUSTOM","custom","\"custom\""}},0},
        {"WINDOW",Section::Presentation,"display",nullptr,true,"HOW THE GAME OPENS. F11 SWITCHES TO FULLSCREEN",
         {{"WINDOWED","windowed","\"windowed\""},{"BORDERLESS","borderless","\"borderless\""},{"EXCLUSIVE","exclusive","\"exclusive\""}},0},
        // D23W: AUTO (0) is measured from the GPU at launch (gpu_auto.py).
        {"RESOLUTION",Section::Presentation,"internal_scale",nullptr,false,"3D DETAIL. AUTO MEASURES YOUR GPU. 1X IS THE ORIGINAL",
         {{"AUTO","0","0"},{"1X","1","1"},{"2X","2","2"},{"3X","3","3"},{"4X","4","4"}},0},
        {"WIDESCREEN",Section::Controls,"widescreen","DNTTK_WIDESCREEN",true,"A WIDER VIEW, HUD IN THE CORNERS. MOVIES STAY 4:3",
         {{"16:9","16:9","\"16:9\""},{"16:10","16:10","\"16:10\""},{"21:9","21:9","\"21:9\""},{"AUTO","auto","\"auto\""},{"OFF","off","\"off\""}},0},
        // D23AG: every number counts new pictures a second; the original
        // presentation (about 30, each shown twice) is named as such. The menu
        // font draws ( ) as < >, so ORIGINAL 30 has no brackets.
        {"FRAME RATE",Section::Controls,"frame_rate","DNTTK_FRAME_RATE",true,"NEW PICTURES A SECOND. ORIGINAL: AS ON THE PS1. SAME GAME SPEED",
         {{"AUTO","auto","\"auto\""},{"DISPLAY","display","\"display\""},{"ORIGINAL 30","original","\"original\""},{"30","30","\"30\""},{"60","60","\"60\""},{"120","120","\"120\""},{"144","144","\"144\""},
          {"165","165","\"165\""},{"180","180","\"180\""},{"240","240","\"240\""},{"UNLIMITED: TEST","unlimited","\"unlimited\""}},0},
        // D23X: the swap interval (psx_mod_request_vsync). D17BH: also for the
        // extra pictures above 60, up to the display's refresh.
        {"VERTICAL SYNC",Section::Controls,"vsync","DNTTK_VSYNC",true,"ON: NO TEARING. OFF: LESS INPUT LAG",
         {{"ON","on","\"on\""},{"OFF","off","\"off\""},{"ADAPTIVE","adaptive","\"adaptive\""}},0},
        // D17AR6: the world renderer (D17AM/D17AR switches). D40: live, from the next frame.
        {"RENDERER",Section::Controls,"world_renderer","DNTTK_WORLD_RENDERER",true,"POLYMORPH: OUR RENDERER. CLASSIC: THE ORIGINAL DRAWING",
         {{"POLYMORPH","polymorph","\"polymorph\""},{"CLASSIC","classic","\"classic\""}},0},
        // D19AN: DRAW DISTANCE moved here from ADVANCED > GRAPHICS, beside the
        // picture rows. D17P1: live, from the next picture (draw_distance.inc).
        {"DRAW DISTANCE",Section::Controls,"draw_distance","DNTTK_DRAW_DISTANCE",true,"EXTENDED: SEE FAR. DISTANT ENEMIES WAIT UNTIL NEAR",
         {{"EXTENDED","extended","\"extended\""},{"ORIGINAL","original","\"original\""}},0},
        // D41A: real light from blasts and muzzle flashes (Polymorph). D41E:
        // LIGHTING, with RELIT (the painted light dimmed, relit.inc). D41AD:
        // ENHANCED is the budget mode (no live shadows; dynamic_lights.inc).
        {"LIGHTING",Section::Controls,"dynamic_lights","DNTTK_LIGHTS",true,"ENHANCED: LIGHT FROM SHOTS AND BLASTS. RELIT: LAMPS AND SHADOWS",
         {{"ENHANCED","on","\"on\""},{"RELIT","relit","\"relit\""},{"ORIGINAL","off","\"off\""}},0},
        // D41F1: the shadow edge (light_shadows.inc, the GL renderer's shadow_vis).
        // D41O: since the D41M bake it only changes live lights (blasts, flickering
        // and breakable lamps); the stored values stay smooth/simple. D41R: OFF
        // ("off") draws no live shadow maps (light_shadows.inc shadows_on).
        {"LIVE SHADOWS",Section::Controls,"shadow_edges","DNTTK_SHADOW_EDGES",true,"FROM BLASTS AND FLICKERING LAMPS. STEADY LAMPS ARE BAKED IN",
         {{"SHARP","smooth","\"smooth\""},{"SIMPLE","simple","\"simple\""},{"OFF","off","\"off\""}},0},
        // D41S: Quake-style effects for LIVE SHADOWS OFF (near_clip.cpp model_shade, scene_glows).
        {"MODEL SHADOWS",Section::Controls,"model_shadows","DNTTK_MODEL_SHADOWS",true,"WITH LIVE SHADOWS OFF: SHADOWS SHAPED LIKE EACH ENEMY, OR ROUND",
         {{"SHAPE","on","\"on\""},{"ROUND","round","\"round\""},{"OFF","off","\"off\""}},0},
        {"GLOWS",Section::Controls,"glows","DNTTK_GLOWS",true,"WITH LIVE SHADOWS OFF: HALOS AROUND FLAMES AND SHOTS IN FLIGHT",
         {{"ON","on","\"on\""},{"OFF","off","\"off\""}},0},
        // D19AB: view settings follow FRAME RATE here, as in EDuke32's display menu.
        {"FIELD OF VIEW",Section::Controls,"first_person_fov","DNTTK_FP_FOV",true,
         "FIRST PERSON. DEGREES ACROSS A 4:3 SCREEN. CONFIRM TO APPLY",{},90,true,60,120,1},
        {"CAMERA DISTANCE",Section::Controls,"camera_distance","DNTTK_CAMERA_DISTANCE",true,
         "THIRD PERSON. IN GAME, ALT AND THE MOUSE WHEEL SET IT TOO",{},0,true,0,6144,128},
        // D20I: EDuke32's level stats, and the console's fps block (the command
        // and this row stay in step: fps_sync).
        {"LEVEL STATS",Section::Controls,"level_stats","DNTTK_LEVEL_STATS",true,"LEVEL TIME, KILLS AND SECRETS AT THE BOTTOM LEFT",
         {on_off[0],on_off[1]},0},
        {"PERFORMANCE STATS",Section::Controls,"fps",nullptr,true,"FRAMES PER SECOND AND TIMING AT THE TOP LEFT, AS THE FPS COMMAND",
         {on_off[0],on_off[1]},1},
    }};
    s[gameplay_screen]={"GAMEPLAY",{
        // D19Z14: how Duke moves, one choice over the rows of CUSTOMIZE STYLE
        // (style_rows below; row_desc has each choice's description).
        {"PLAY STYLE",Section::Controls,"play_style","DNTTK_PLAY_STYLE",true,"",
         {{"MODERN","modern","\"modern\""},{"SOURCE","source","\"source\""},{"CLASSIC","classic","\"classic\""},{"CUSTOM","custom","\"custom\""}},0},
        customize_row(),
        // D09G: the keys' walk or run (pc_input.cpp); the pad's is STICK RUN.
        {"ALWAYS RUN",Section::Controls,"always_run","DNTTK_ALWAYS_RUN",true,"KEYBOARD. HOLD WALK / RUN TO REVERSE IT. CAPS LOCK SWITCHES",
         {{"ON","1","\"on\""},{"OFF","0","\"off\""}},0},
        view_row("VIEW","view","DNTTK_CAMERA_VIEW","FIRST OR THIRD PERSON. THE FIRST / THIRD PERSON KEY SWITCHES IN GAME"),
        {"CAMERA",Section::Controls,"shoulder","DNTTK_CAMERA_SHOULDER",true,"THIRD PERSON. ABOVE: CROSSHAIR OVER DUKE. CLASSIC: ORIGINAL HEIGHT. THE CAMERA KEY SWITCHES IT",
         {{"ABOVE","center","\"center\""},{"CLASSIC","classic","\"classic\""},{"LEFT","left","\"left\""},{"RIGHT","right","\"right\""}},0},
        {"CROSSHAIR",Section::Controls,"crosshair","DNTTK_CROSSHAIR",true,"SHOWS OR HIDES THE CROSSHAIR",
         {on_off[0],on_off[1]},0},
        {"GORE",Section::Game,"gore",nullptr,true,"HOW MUCH BLOOD",{{"NONE","0","0"},{"SOME","1","1"},{"LOTS","2","2"}},2},
        {"STATUS BARS",Section::Controls,"status_bars","DNTTK_STATUS_BARS",true,"THE HUD AT THE BOTTOM. MINUS AND PLUS CHANGE IT IN GAME",{{"FULL","full","\"full\""},{"BORDERLESS","borderless","\"borderless\""},{"HIDDEN","hidden","\"hidden\""}},1},
        // D22H3A: the mission inventory opens on a newly acquired mission item.
        {"MISSION PICKUPS",Section::Controls,"mission_pickups","DNTTK_MISSION_PICKUPS",true,"A NEW KEY, CRYSTAL OR OTHER MISSION ITEM SHOWS IN YOUR MISSION ITEMS. OFF: THE ORIGINAL MESSAGE",
         {{"ON","on","\"on\""},{"OFF","off","\"off\""}},0},
        {"VIEW BOB",Section::Controls,"view_bob","DNTTK_VIEW_BOB",true,"FIRST PERSON HEAD BOB WHILE WALKING",
         {{"OFF","off","\"off\""},{"SUBTLE","subtle","\"subtle\""},{"ON","on","\"on\""},{"STRONG","strong","\"strong\""}},2},
        // D36N: the first-person weapon and arms' motion (viewmodel_motion.inc).
        {"WEAPON MOTION",Section::Controls,"weapon_motion","DNTTK_WEAPON_MOTION",true,"FIRST PERSON GUN SWAY, STEP BOB, JUMPS AND LANDINGS",
         {{"ON","on","\"on\""},{"SUBTLE","subtle","\"subtle\""},{"OFF","off","\"off\""}},0},
        // D63: the first-person weapon switch (switch_motion.inc).
        {"WEAPON SWITCH",Section::Controls,"weapon_switch","DNTTK_WEAPON_SWITCH",true,"MODERN: A QUICKER DROP AND RISE OF THE GUN. CLASSIC: THE ORIGINAL",
         {{"MODERN","modern","\"modern\""},{"CLASSIC","classic","\"classic\""}},0},
        // D39C: accessibility (D21). REDUCED halves a flash, at most a quarter.
        {"SCREEN FLASHES",Section::Controls,"screen_flashes","DNTTK_SCREEN_FLASHES",true,"FULL SCREEN COLOR FLASHES. REDUCED: SOFTER AND NEVER BRIGHT",
         {{"ON","on","\"on\""},{"REDUCED","reduced","\"reduced\""},{"OFF","off","\"off\""}},0},
        // D44A: Duke 3D's map-wide earthquake for TNT barrels and characters blown apart.
        {"EARTHQUAKES",Section::Controls,"earthquakes","DNTTK_EARTHQUAKES",true,"BIG EXPLOSIONS SHAKE THE LEVEL, DUKE 3D STYLE",
         {{"ON","on","\"on\""},{"OFF","off","\"off\""}},0},
        // D53: Duke 3D-style security monitors (larger lit TVs, camera frame).
        {"SECURITY MONITORS",Section::Controls,"security_monitors","DNTTK_SECURITY_MONITORS",true,"DUKE 3D: BIGGER LIT SCREENS IN A CAMERA FRAME. POLYMORPH ONLY",
         {{"DUKE 3D","duke3d","\"duke3d\""},{"ORIGINAL","ttk","\"ttk\""}},0},
        // D53B: what Duke does when left alone (console_idle.inc).
        {"IDLE ANIMATIONS",Section::Controls,"idle_animations","DNTTK_IDLE_ANIMATIONS",true,"WHAT DUKE DOES WHEN LEFT ALONE. FIRST PERSON: GUN GESTURES",
         {{"ON","on","\"on\""},{"VOICE ONLY","voice","\"voice\""},{"OFF","off","\"off\""}},0},
    }};
    s[3]={"ADVANCED",{
        heading("CAMERA AND AIM"),
        {"CAMERA",Section::Controls,"camera","DNTTK_CAMERA_MODE",true,"INDEPENDENT: THE MOUSE TURNS THE CAMERA",
         {{"INDEPENDENT","independent","\"independent\""},{"ORIGINAL","original","\"original\""}},0},
        {"WEAPON AIM",Section::Controls,"weapon_aim","DNTTK_WEAPON_AIM",true,"VIEW: SHOTS GO WHERE THE CROSSHAIR POINTS",
         {{"VIEW","view","\"view\""},{"ORIGINAL","original","\"original\""}},0},
        {"FIRST-PERSON LEGS",Section::Controls,"first_person_legs","DNTTK_FP_LEGS",true,
         "SHOW LEGS WHEN LOOKING DOWN. TORSO STAYS HIDDEN",
         {{"ON","on","\"on\""},{"OFF","off","\"off\""}},0},
        heading("ACTION PERSPECTIVE"),
        view_row("SWIMMING VIEW","swim_view","DNTTK_SWIM_VIEW",
                 "IN FIRST PERSON PLAY: THE VIEW WHILE SWIMMING",true),
        view_row("JETPACK VIEW","jetpack_view","DNTTK_JETPACK_VIEW",
                 "IN FIRST PERSON PLAY: THE VIEW WHILE FLYING THE JETPACK",true),
        view_row("PUSH/PULL VIEW","push_view","DNTTK_PUSH_VIEW",
                 "IN FIRST PERSON PLAY: THE VIEW TO GRAB, PUSH AND PULL OBJECTS",true),
        view_row("LADDER VIEW","ladder_view","DNTTK_LADDER_VIEW",
                 "IN FIRST PERSON PLAY: THE VIEW ON LADDERS, MOUNTS AND EXITS TOO",true),
        view_row("CHAIN/POLE VIEW","pole_view","DNTTK_POLE_VIEW",
                 "IN FIRST PERSON PLAY: THE VIEW CLIMBING CHAINS AND POLES",true),
        view_row("MANTLE VIEW","mantle_view","DNTTK_MANTLE_VIEW",
                 "IN FIRST PERSON PLAY: THE VIEW ON LEDGES, HANGS AND CLIMB-OUTS",true),
        view_row("OVERHEAD VIEW","overhead_view","DNTTK_OVERHEAD_VIEW",
                 "IN FIRST PERSON PLAY: THE VIEW IN CEILING HANGS AND ON MONKEY BARS",true),
        view_row("WALL CLIMB VIEW","wall_view","DNTTK_WALL_VIEW",
                 "IN FIRST PERSON PLAY: THE VIEW CLIMBING WALLS AND LEAVING THEM",true),
        // D12E1: the third-person quick kick (tp_kick.inc); ORIGINAL keeps 112..115.
        heading("COMBAT"),
        {"KICK",Section::Controls,"third_person_kick","DNTTK_TP_KICK",true,"QUICK: A FAST KICK IN THIRD PERSON, WEAPON STAYS UP",
         {{"QUICK","quick","\"quick\""},{"ORIGINAL","original","\"original\""}},0},
        // D10H4 / D10H6: RETRO gives the Duke 3D analog guns close to EDuke32's shot timing.
        {"WEAPON FEEL",Section::Controls,"weapon_feel","DNTTK_WEAPON_FEEL",true,"RETRO: EVERY CLICK FIRES, A STEADY FIRE RATE",
         {{"RETRO","retro","\"retro\""},{"MODERN","modern","\"modern\""}},0},
        // D77: the Freezer's rules (freezethrower.inc).
        {"FREEZETHROWER",Section::Controls,"freezethrower","DNTTK_FREEZETHROWER",true,"DUKE 3D: ICE HURTS, THEN FREEZES. DUKE KICKS",
         {{"DUKE 3D","duke3d","\"duke3d\""},{"ORIGINAL","original","\"original\""}},0},
        // AUTO AIM is the profile's aim assist. D10H3: EDuke32's autoaim, never
        // NPCs (weapon_aim.cpp): EDUKE32 every weapon but throws, HITSCAN (the
        // default) the bullet guns. ORIGINAL follows the original
        // target lock and also turns the original's auto aim on in the game (the
        // native red dot then draws without a lock).
        {"AUTO AIM",Section::Controls,"aim_assist","DNTTK_AIM_ASSIST",true,"HITSCAN: BULLET GUNS AIM AT THE NEAREST ENEMY. EDUKE32: ALL GUNS",
         {{"EDUKE32","eduke32","\"eduke32\""},{"HITSCAN","hitscan","\"hitscan\""},{"OFF","off","\"off\""},{"ORIGINAL","original-lock","\"original-lock\""}},1},
        heading("ITEMS"),
        {"EQUIP PICKUPS",Section::Controls,"equip_pickups","DNTTK_EQUIP_PICKUPS",true,"IF NEW: DRAW A NEW WEAPON, SELECT A NEW ITEM",
         {{"IF NEW","if-new","\"if-new\""},{"NEVER","never","\"never\""}},0},
        // D19AH: the help line says it acts on climbs (climbs, hangs, armed drops and pull-ups).
        {"SIDEARM RETURN",Section::Controls,"sidearm_return","DNTTK_SIDEARM_RETURN",true,"AUTO: ON CLIMBS, YOUR WEAPON COMES BACK WHEN YOU STOP FIRING",
         {{"AUTO","auto","\"auto\""},{"NEVER","never","\"never\""}},0},
        {"AUTO BIO MASK",Section::Controls,"auto_bio_mask","DNTTK_AUTO_BIO_MASK",true,"ON: PUTS ITSELF ON IN GAS AT ONCE, EVEN WHILE FIRING",
         {{"ON","on","\"on\""},{"OFF","off","\"off\""}},0},
        {"NIGHT VISION",Section::Controls,"night_vision","DNTTK_NIGHT_VISION",true,"MODERN: INSTANT ON/OFF WITHOUT INTERRUPTING FIRE",
         {{"MODERN","modern","\"modern\""},{"ORIGINAL","original","\"original\""}},0},
        {"NIGHT VISION LOOK",Section::Controls,"night_vision_look","DNTTK_NIGHT_VISION_LOOK",true,"DUKE 3D: GREEN WORLD, ENEMIES GLOW. ORIGINAL: FLAT GREEN",
         {{"DUKE 3D","duke3d","\"duke3d\""},{"ORIGINAL","original","\"original\""}},0},
        // D08A51: the held and thrown grenade's model (hhg_look.inc).
        {"HOLY HAND GRENADE",Section::Controls,"hhg_look","DNTTK_HHG_LOOK",true,"ACCURATE: HELD AND THROWN IT LOOKS LIKE ITS PICKUP",
         {{"ACCURATE","accurate","\"accurate\""},{"ORIGINAL","original","\"original\""}},0},
        {"DYNAMITE",Section::Controls,"dynamite","DNTTK_DYNAMITE",true,"MODERN: A DRAWN STICK STAYS UNLIT UNTIL YOU FIRE",
         {{"MODERN","modern","\"modern\""},{"ORIGINAL","original","\"original\""}},0},
        {"STEROIDS",Section::Controls,"steroids","DNTTK_STEROIDS",false,"PORTABLE: STORED, THE STEROIDS KEY TAKES THEM",
         {{"PORTABLE","portable","\"portable\""},{"ORIGINAL","original","\"original\""}},0},
        heading("GRAPHICS"),
        {"BACKEND",Section::Presentation,"renderer",nullptr,false,"OPENGL OR SOFTWARE. SOFTWARE IS THE ORIGINAL LOOK",
         {{"OPENGL","opengl","\"opengl\""},{"SOFTWARE","software","\"software\""}},0},
        {"FILTER",Section::Presentation,"output_filter",nullptr,false,"HOW THE FINISHED IMAGE IS SCALED TO THE WINDOW",
         {{"LINEAR","linear","\"linear\""},{"NEAREST","nearest","\"nearest\""}},0},
        {"GEOMETRY",Section::Controls,"geometry_precision","DNTTK_GEOMETRY_PRECISION",false,"CORRECTED: STEADIER POLYGON EDGES",
         {{"ORIGINAL","original","\"original\""},{"CORRECTED","corrected","\"corrected\""}},1},
        {"TEXTURES",Section::Controls,"texture_precision","DNTTK_TEXTURE_PRECISION",false,"CORRECTED: NO TEXTURE WARPING",
         {{"ORIGINAL","original","\"original\""},{"CORRECTED","corrected","\"corrected\""}},1},
        // D17CE2: the Los Angeles levels' horizon (sky_borrow.cpp, read live).
        {"LA HORIZON",Section::Controls,"la_horizon","DNTTK_LA_HORIZON",true,"SKYLINE: A CITY SKYLINE ROUND THE LOS ANGELES NIGHT SKY",
         {{"SKYLINE","skyline","\"skyline\""},{"ORIGINAL","original","\"original\""}},0},
        heading("PERFORMANCE"),
        {"CPU SPEED",Section::Controls,"cpu_overclock","PSX_CPU_OVERCLOCK",false,"150 KEEPS BUSY SCENES SMOOTH. 100 IS THE ORIGINAL",
         {{"100","100","100"},{"125","125","125"},{"150","150","150"},{"175","175","175"},{"200","200","200"}},2},
        {"CPU TIMING",Section::Controls,"cpu_timing","DNTTK_CPU_TIMING",false,"FAST USES FAR LESS HOST CPU AT THE SAME GAME SPEED",
         {{"FAST","fast","\"fast\""},{"ACCURATE","accurate","\"accurate\""}},0},
        // D24W6: the desktop's power saver while the game runs, a choice of the
        // computer (host-power.json), not of the profile. power_saver.cpp.
        {"POWER SAVER",Section::Computer,"power_saver","DNTTK_POWER_SAVER",true,"FOR LAPTOPS THAT STUTTER ON A SMALL CHARGER. SAVES POWER",
         {{"OFF","off","\"off\""},{"ON","on","\"on\""}},0},
        heading("ORIGINAL GAME"),
        {"RED DOT",Section::Controls,"red_dot","DNTTK_RED_DOT",true,"ORIGINAL AIM MARKER. HIDES THE MODERN CROSSHAIR",
         {{"OFF","0","false"},{"ON","1","true"}},0},
        // D19AD: no GAME SPEED here. It only scales animation rates and
        // Modernized holds it at 50 (hold_game_speed); Vanilla keeps the
        // original GAME SETTINGS slider.
    }};
    // D19Z14: every row a play style sets, opened from GAMEPLAY. D08AH's
    // rows (note 690) are read live by the motion code, as the older ones are.
    s[style_screen]={"CUSTOMIZE STYLE",{
        heading("CONTROLS"),
        {"CONTROL SCHEME",Section::Controls,"scheme","DNTTK_CONTROL_SCHEME",true,
         "LEGACY: ORIGINAL TURNING. ALSO SETS AIM, CROSSHAIR AND JUMP",
         {{"MODERN","modern","\"modern\""},{"LEGACY","legacy","\"legacy\""}},0},
        // D08AK3: read live (source_move.inc).
        heading("RUNNING"),
        {"GROUND",Section::Controls,"ground","DNTTK_GROUND",true,"SOURCE: QUICK, EVEN STARTS AND STOPS. A TAP IS A SMALL STEP",
         {{"ORIGINAL","original","\"original\""},{"SOURCE","source","\"source\""}},0},
        // D08AL: read live (walk_look.inc).
        {"WALK",Section::Controls,"walk","DNTTK_WALK",true,"BRISK: TWICE THE ORIGINAL PACE. SOURCE: THREE TIMES. RUNNING IS THE SAME",
         {{"BRISK","brisk","\"brisk\""},{"SOURCE","source","\"source\""},{"ORIGINAL","original","\"original\""}},0},
        heading("JUMPING"),
        {"JUMP ANIMATION",Section::Controls,"jump_look","DNTTK_JUMP_LOOK",true,"SOURCE: A COMPACT JUMP, NO LONG LEAP. HEIGHT AND REACH ARE THE SAME",
         {{"ORIGINAL","original","\"original\""},{"SOURCE","source","\"source\""}},0},
        {"JUMP",Section::Controls,"jump","DNTTK_JUMP",true,"MANUAL: JUMP THE MOMENT YOU PRESS AND STEER IN THE AIR",
         {{"MANUAL","manual","\"manual\""},{"ASSISTED","assisted","\"assisted\""}},0},
        {"STANDING JUMP",Section::Controls,"standing_jump","DNTTK_STANDING_JUMP",true,"QUICK: THE SAME HEIGHT, UP AND DOWN IN HALF THE TIME",
         {{"ORIGINAL","original","\"original\""},{"QUICK","quick","\"quick\""}},0},
        {"JUMP WEIGHT",Section::Controls,"jump_weight","DNTTK_JUMP_WEIGHT",true,"SAME HEIGHT AND REACH, SOONER DOWN. SOURCE: AS IN HALF-LIFE 2",
         {{"ORIGINAL","original","\"original\""},{"HEAVY","heavy","\"heavy\""},{"SOURCE","source","\"source\""}},0},
        {"JUMP MOMENTUM",Section::Controls,"jump_momentum","DNTTK_JUMP_MOMENTUM",true,"KEEP: LET GO OF FORWARD IN A JUMP AND STEER WITH LEFT AND RIGHT",
         {{"ORIGINAL","original","\"original\""},{"KEEP","keep","\"keep\""}},0},
        {"AIR PUSH",Section::Controls,"air_push","DNTTK_AIR_PUSH",true,"STRONG: MOVE WHERE YOU PUSH FOR THE WHOLE STANDING JUMP",
         {{"STRONG","strong","\"strong\""},{"ORIGINAL","original","\"original\""}},0},
        {"HIGH LEDGES",Section::Controls,"high_ledges","DNTTK_HIGH_LEDGES",true,"AUTO: THE HIGH JUMP WHEN A LEDGE AHEAD NEEDS IT",
         {{"AUTO","auto","\"auto\""},{"ORIGINAL","original","\"original\""}},0},
        {"WALLS MID-JUMP",Section::Controls,"jump_walls","DNTTK_JUMP_WALLS",true,"SLIDE: A WALL HIT IN THE AIR STOPS ONLY THE MOTION INTO IT",
         {{"SLIDE","slide","\"slide\""},{"ORIGINAL","original","\"original\""}},0},
        {"WALL BACKFLIP",Section::Controls,"wall_backflip","DNTTK_WALL_BACKFLIP",true,"MODERN: NO BACKWARDS LAUNCH OFF STEEP SLOPES AND OBJECTS",
         {{"MODERN","modern","\"modern\""},{"ORIGINAL","original","\"original\""}},0},
        heading("CLIMBING"),
        {"GRAB",Section::Controls,"grab","DNTTK_GRAB",true,"AUTO: PUSH TOWARD A LADDER, CHAIN, POLE OR LEDGE IN THE AIR TO GRAB IT",
         {{"HOLD KEY","hold","\"hold\""},{"AUTO","auto","\"auto\""},{"AUTO CLIMB","climb","\"climb\""}},0},
        {"GRAB REACH",Section::Controls,"grab_reach","DNTTK_GRAB_REACH",true,"LONG: CATCHES FROM A LITTLE FURTHER BACK",
         {{"LONG","long","\"long\""},{"ORIGINAL","original","\"original\""}},0},
        {"MANTLE",Section::Controls,"mantle","DNTTK_MANTLE",true,"CALM QUICK: ONE SMOOTH PULL. QUICK: TWICE AS FAST",
         {{"CALM QUICK","calm","\"calm\""},{"QUICK","quick","\"quick\""},{"FLOW","flow","\"flow\""},{"NO PAUSE","nopause","\"nopause\""},{"ORIGINAL","original","\"original\""}},0},
        {"SHIMMY",Section::Controls,"shimmy","DNTTK_SHIMMY",true,"FLUID: FAST AND AROUND CORNERS",
         {{"FLUID","fluid","\"fluid\""},{"ORIGINAL","original","\"original\""}},0},
        // D08J10, D35I3: ladder, wall, pole and chain grabs climb on at once
        // (ladder_grab.inc, climb_catch.inc).
        {"LADDER CLIMBING",Section::Controls,"ladder_climbing","DNTTK_LADDER_CLIMBING",true,"MODERN: GRAB ON AND CLIMB HAND OVER HAND AT ONCE",
         {{"MODERN","modern","\"modern\""},{"CLASSIC","classic","\"classic\""}},0},
        heading("JETPACK, WATER AND CROUCH"),
        // D08Q16: the flight scheme, live (jetpack.inc).
        {"JETPACK",Section::Controls,"jetpack","DNTTK_JETPACK",true,"EDUKE32: INSTANT FLIGHT. CLASSIC: ORIGINAL BURSTS",
         {{"EDUKE32","eduke32","\"eduke32\""},{"CLASSIC","classic","\"classic\""}},0},
        {"JETPACK FALL",Section::Controls,"jetpack_fall","DNTTK_JETPACK_FALL",true,"STEER: KEEP YOUR SPEED AND STEER AFTER SWITCHING IT OFF",
         {{"STEER","steer","\"steer\""},{"DROP","drop","\"drop\""}},0},
        {"SWIMMING",Section::Controls,"swimming","DNTTK_SWIMMING",true,"MODERN: SHIFT WALKS OR RUNS IN WATER AS ON LAND",
         {{"MODERN","modern","\"modern\""},{"ORIGINAL","original","\"original\""}},0},
        // D08O6: air on surfacing (swim.inc).
        {"BREATH RESTORE",Section::Controls,"breath_restore","DNTTK_BREATH_RESTORE",true,"INSTANT: FULL AIR THE MOMENT DUKE SURFACES",
         {{"INSTANT","instant","\"instant\""},{"CLASSIC","classic","\"classic\""}},0},
        {"CROUCH",Section::Controls,"crouch","DNTTK_CROUCH",true,"MODERN: CROUCH WALK AND CROUCH ON LANDING",
         {{"MODERN","modern","\"modern\""},{"ORIGINAL","original","\"original\""}},0},
    }};
    return s;
}

struct Item {const char* label;int guest_sub;int screen;};
// OPTIONS: the original SOUND (its handler's own return value), then ours.
const Item options_items[]={{"SOUND",-1,4},{"CONTROLS",-1,0},{"DISPLAY",-1,1},{"GAMEPLAY",-1,2},{"ADVANCED",-1,3},{"UPDATES",-1,-2}};
int option_rows();   // D24V: UPDATES is a sixth row on the title (update_page.inc)

// Recursive: a pad read inside one of our guest calls comes back into
// game_menu_input on this thread; it then leaves the keys for the next read.
std::recursive_mutex mutex;
bool busy=false;
std::vector<Screen> screens;
std::vector<Values> committed, draft;
std::once_flag init_once;
std::deque<std::string> owned_strings; // env values not among the choices (stable addresses)
std::map<std::string,std::string> style_mix; // D19Z14: the last CUSTOM play style, key to value (empty: none yet)
std::map<std::string,std::string> scheme_aim; // D19Z14: "scheme.key" to value: AUTO AIM, RED DOT and CROSSHAIR as last left under that scheme

int screen=-1;            // -1 OPTIONS, else screens[]
int cursor=0, top=0;      // selection and first visible row
bool owned=false;         // sub-screen 8 (or 9) is ours
int fps_seen=-1;          // D20I: the fps block as last seen (-1 not yet)
// Actions for the next live frame (guest writes and sounds happen there).
int pending_sub=-1, pending_cursor=-1, pending_sound=-1;
int sound_want[5]={-1,-1,-1,-1,-1};
bool sound_master_pending=false;

// D19H: the pause menu and death screen as lists. Page::Options is D19's
// OPTIONS (screen -1) and settings screens; the rest are gameplay pages.
// D19J: Main, Difficulty, TwoPlayer and Character are the title pages.
// D19G: Keys is KEY BINDINGS (from PC CONTROLS).
// D19K: Load is LOAD GAME's slot list, LoadAsk its LOAD THIS GAME?.
// D19Q: Save is SAVE GAME's slot list, SaveAsk its OVERWRITE THIS SAVE?.
// D19S: DeleteAsk is DELETE SAVED GAME: on either list.
// D20B: Stats is the statistics screen (game mode 2).
// D19AI: SoundTest is SOUND TEST (from SOUND).
// D19AK: Episode is SELECT AN EPISODE (from NEW GAME); D19AL: Multi is
// MULTIPLAYER (its one mode today, TWO PLAYER, opens TWO PLAYER OPTIONS).
// Both are ours alone: no original screen or variable stands behind them.
enum class Page {Options, Pause, Death, Brief, Ask, Main, Difficulty, TwoPlayer, Character, Keys, Load, LoadAsk, Save, SaveAsk, DeleteAsk, Stats, GameOver, SoundTest, Episode, Multi, Press, Levels, LevelAsk, Credits, Update};
enum class Act {Resume, Brief, Options, Save, Load, Restart, MainMenu, Continue, Quit, QuitGame, OnePlayer, TwoPlayer, LevelSelect, RestoreKeys, Credits, Update};
struct ListItem {const char* label;Act act;}; bool update_shown();bool update_row();void update_from_main();void update_ask_first();void update_tick();bool list_update=false;   // D24V (update_page.inc)
std::atomic<uint64_t> press_left_field{0};   // D20L: when PRESS START was left (its press is its own)
bool title_page(Page p) {return p==Page::Press || p==Page::Main || p==Page::Difficulty || p==Page::TwoPlayer || p==Page::Character || p==Page::Episode || p==Page::Multi;}
// D19AK: the episodes and the level index each starts at, its present-day
// opening (note 628, D26D); the next-level routine carries the campaign on.
struct Episode {const char* name;uint16_t level;};
constexpr Episode episodes[]={{"THE OLD WEST",0},{"MEDIEVAL",5},{"ANCIENT ROME",9}};
constexpr int episode_count=(int)std::size(episodes);
int episode_cursor=0;         // the episode chosen, kept while CHOOSE DIFFICULTY LEVEL is open
Page difficulty_from=Page::Main;   // Escape there returns to SELECT AN EPISODE or LEVEL SELECT (D08G10)
// D19J: the title pages act in the frontend tick, on the originals' variables,
// in the order the keys came (a page change and the next key in one tick).
enum class Cmd {Up, Down, Left, Right, Confirm, Back, Pick};
// D19Z: Pick puts the page's cursor on row arg (the pointer's row).
struct TitleCmd {Cmd cmd;int arg=0;TitleCmd(Cmd c,int a=0):cmd(c),arg(a) {}bool operator!=(Cmd c) const {return cmd!=c;}};
std::vector<TitleCmd> title_cmds;
std::vector<Cmd> second_character_cmds;
bool split_return_main=false;
bool title_activity=false;    // a key this tick: the main menu's idle time starts again
bool title_enter=false;       // the main menu opens: state 6's idle time and level reset
// A frontend state for the next tick's entry (PRESS START 4, or a handoff): the image of this tick still shows our page, as the original
// handler draws its screen in the tick that chooses.
int pending_state=-1;
// Starting a game: the original handler (difficulty 8, character 9) runs
// with one Cross press and exits the frontend itself; it draws the same image.
enum class Handoff {None, Pending, Armed};
Handoff handoff=Handoff::None;
Page page=Page::Options;
std::vector<ListItem> list;   // the pause or death list on screen
// D08G10: LEVEL SELECT in the lists (dnlevels, the pad code): this run of the
// program only, so host state that no save, setting or savestate holds.
// list_levels: the list on screen was built with it.
std::atomic<bool> level_select_on{false};
bool list_levels=false;
// A pad code entered on the pause list: run at the next pause dispatch, its
// confirmation shown in the title's place for 3 s (the original's 900 / 300).
PadTyping pad_typing;
Cheat pad_cheat_pending=Cheat::None;
std::string pause_note;
uint64_t pause_note_until=0;
Page ask_from=Page::Pause;    // a YES / NO prompt: the list it came from,
Act ask_act=Act::Resume;      // what YES does
Act return_item=Act::Resume;  // the item highlighted when the list comes back
// Every final action runs, in the tick, exactly what the original's handler
// does on that confirmation (its sound, flags and calls) and what the main
// loop then does with its result. The handler itself never runs: it would draw
// the old screen into the next image, which then shows for one frame.
enum class Final {None, Resume, PauseRestart, PauseMainMenu, DeathContinue, DeathRestart, DeathQuit, DeathScene, PauseTravel, DeathTravel};
// D42: the death scene (see death_update_entry). death_state is the dying
// state the waiting state replaced (0: not known, after a load on the list).
bool death_scene=false, death_open=false;
uint8_t death_state=0;
uint64_t death_holds=0, death_opens=0, death_returns=0, death_music=0, death_revives=0;
// D20L4: a death on a challenge stage stops the stage's clock. The original
// opens its death screen about 1.5 s after the fall, so the clock never
// mattered; our held scene (D42) left it running, and when it reached its end
// the timeout's check (0x80025db0) cut the scene to its paused REPLAY LEVEL /
// GIVE UP frame. The time the death left is kept while Duke is dying; it runs
// again once he is up (REPLAY LEVEL restarts the stage, dnkroz revives).
int32_t death_stage_time=0;
uint64_t death_stage_holds=0;
// D20L4 (second round): on a stage, E opens REPLAY LEVEL / GIVE UP as our own
// page over the running level (death_live), not the original's death screen,
// which pauses: the scene stays live under the list. Drawn into the menu
// layer at each composition (death_live_draw) as D20L's page is; the dying
// count stays held under it. Escape goes back to the scene.
bool death_live=false;
std::atomic<bool> death_live_flag{false};   // read by the input thread
uint64_t death_live_opens=0, death_live_acts=0;
// The Escape or Enter that closed the list is not the game's until released
// (Escape went on to open the pause menu over the scene).
bool death_live_release=false;
// D08G9: dnkroz on the death scene brings Duke back where he fell, through the
// game's own CONTINUE respawn (0x80042de8: +0x35 = 2 in the waiting state).
// That respawn takes its position from the checkpoint's placement row (the
// table *0x800de720, 48-byte rows, row index from 0x800d82f8 by the
// checkpoint +0x27a; position words +8..+0x14 to the player's +4..+0x10, the
// room from the position). For the one tick it runs, the row holds Duke's own
// position; it is put back as soon as Duke is up (game_menu_frame).
uint32_t revive_row=0;
// D26D: dnscotty from the death scene: the level is ending, so the death
// screen is held off and the prompt stays down until it has.
bool death_travel=false;
uint8_t revive_saved[0x30];
// The line at the top, in the notice style, naming the key bound to USE. It
// never covers another notice (it waits for one to end) and goes when a menu
// opens or Duke is up again. D19Z11: while a pad was used last it names Start,
// which opens the menu there (death_pad_open), on every pad type; it follows
// the device as it changes.
char death_prompt[64], death_prompt_shown[64];
std::atomic<bool> death_pad_open{false};
uint64_t death_pad_opens=0;
void death_prompt_show() {
    char key[32];std::snprintf(key,sizeof key,"%s",input_prompt_device()!=PromptDevice::Keyboard ? "START" : input_binding_name(interact));
    for(char& c:key) c=(char)std::toupper((unsigned char)c);
    std::snprintf(death_prompt,sizeof death_prompt,"PRESS %s TO OPEN MENU",key);
    const bool ours=death_prompt_shown[0] && host_osd_text_is(death_prompt_shown);
    if(ours && !std::strcmp(death_prompt,death_prompt_shown)) return;
    if(!ours && host_osd_text_centered()) return;
    host_osd_push_centered(death_prompt,3600000);
    std::snprintf(death_prompt_shown,sizeof death_prompt_shown,"%s",death_prompt);
}
void death_prompt_clear() {
    if(death_prompt_shown[0] && host_osd_text_is(death_prompt_shown)) host_osd_push(" ",1);
    death_prompt_shown[0]=0;
}
bool duke_dead();
Final pending_final=Final::None;
// After a resume the screen value stays ours through that dispatch and reads 0
// again at the next composition.
bool resumed=false;
bool quitting=false;          // D19M: the close event is sent; keys are ignored until the exit
const char* back_label="CANCEL";
bool identity_ok=false, identity_checked=false;
uint32_t last_image=~0u;
// D19O: the call site of the last draw. Where a demo scene's load hands over
// (the blocking load to the tick's logo, the logo to the demo), the guest
// builds the same image twice and shows the second pass, which covered the
// menu drawn in the first: about 100 ms without the menu each time. A new
// call site in the same image draws again.
uint32_t last_draw_ra=0;
uint64_t draws=0, entries=0, writes=0, finals=0, card_skips=0, card_hidden=0;
bool card_unpaced=false; // D19R: an unpaced window requested
// D19N: slider objects in guest RAM, the original SOUND screen's three
// (0x800dd290, +0x40, +0x80; the handler 0x8008aa08 initializes them each time
// it opens, and it never runs while our screens are up). Objects in the
// framework's GPU-DMA memory were not in the D17 frontend replay's copy of the
// machine: at a high frame rate a title screen with a slider in view showed
// nothing at all.
constexpr uint32_t sliders=0x800dd290u;
constexpr int slider_slots=4, slider_size=0x40;
// D21: fourth slider has its own DMA-addressable object, allocated before
// replay starts. Never alias another slider packet in a deferred frame.
uint32_t sound_slider=0;

// D19J: a savestate load drops what the menu knew of the guest before it; the
// screens reopen from the loaded state (our screens: OPTIONS, the lists, the
// title main menu).
bool key_wait=false; // D19G: KEY BINDINGS waits for the new key (input_capture_key)
bool keys_pad=false; // D19AG: the gamepad's list (else the keyboard's)
uint64_t pad_quiet_until=0; // D19AG: after a button is taken, the pad steers no menu for a moment
uint32_t seen_loads=0;
bool loading=false;  // D19K: a slot load is requested; keys wait for it
// D19Q: a SAVE GAME save is requested (keys wait for it); its slot, and
// whether the framework reported it written (game_menu_saved).
bool saving=false, save_written=false;
int save_slot=-1;
// D19Q: the game as it was when the pause list opened (the displayed image
// then is the last gameplay image): a save from the pause menu gets it as its
// thumbnail instead of the menu.
uint32_t pause_thumb[SAVESTATE_THUMB_W*SAVESTATE_THUMB_H];
bool pause_thumb_ok=false;
// D19Q3: every successfully loaded paused gameplay save resumes once, regardless
// of load route or old sidecar metadata. Later manual pauses are independent.
bool resume_load=false, quiet_resume=false;
bool thumb_from_load=false; // pause_thumb is the loaded slot's picture
// D20: EDuke32's quick save and quick load. The slot last saved to or loaded
// from this session (any way: menus, F7, the quick keys); none at launch, as in
// EDuke32, so the first quick save opens SAVE GAME and quick load LOAD GAME.
int quick_slot=-1;
// A quick save or load under way: its notice comes once the framework is done.
bool quick_saving=false, quick_loading=false;
int quick_save_slot=-1;
uint32_t quick_loading_from=0;
// F2 / F3 (or a quick key with no slot yet): the pause menu about to open goes
// straight to SAVE GAME or LOAD GAME (direct, until direct_until), and Escape
// there returns to play (direct_open), as EDuke32's menus opened from play do.
Page direct=Page::Options;
uint64_t direct_until=0;
bool direct_open=false;
// D20B: our statistics screen is up (its page, or SAVE GAME opened from it);
// fields until its prompts show; CONFIRM waits for the next flip; a savestate
// was loaded since it last opened (it then opens with its prompts).
bool stats_open=false, stats_continue=false, stats_after_load=false;
// D19Z12: our game over screen (mode 3) is up; fields until CONTINUE shows;
// CONTINUE waits for the next flip.
bool over_open=false, over_continue=false;
int over_wait=0;
// D18F: Enter, Escape or a click leaves the game over card before its
// CONTINUE shows (the original waits 300 fields), once half a second of it
// has passed (note 657).
constexpr int over_early=300-30;
uint64_t over_entries=0, over_continues=0;   // diagnostic
// D20D: the best time for this level and difficulty (ms, 0 = none) and
// whether this level just set it.
uint32_t stats_best_ms=0;bool stats_new_best=false;
int stats_wait=0;
// D20L: the level end over a vista (Modernized, one player, a level with
// spots in vistas.txt, the menu layer drawing). When the exit's countdown is
// nearly out (the slip has gone black) it is held: the level runs on, the
// view cuts to one of the level's vista spots and fades up, Duke is hidden and
// untouchable, and our statistics page is drawn over it as a layer. CONTINUE
// (or SAVE GAME) lets the countdown run out; the original statistics screen
// then runs unseen behind black and is passed at once (CONTINUE) or opens on
// SAVE GAME's page.
enum class VistaEnd {None,Open,Continue,Save};
VistaEnd vista_end=VistaEnd::None;
uint32_t vista_time=0, vista_image=0;   // TIME TAKEN as the countdown ran out; the image last drawn
uint16_t vista_god=0;                    // the god-mode flag before the hold
uint32_t end_thumb[SAVESTATE_THUMB_W*SAVESTATE_THUMB_H];
bool end_thumb_ok=false;
constexpr uint32_t god_flag=0x800c3cc6;
constexpr uint64_t vista_wait_ms=400;   // D20L (fourth playtest): the prompts show at once; input waits 0.4 s, so a button held through the exit cannot skip the page
uint64_t vista_opened=0;                 // SDL_GetTicks when the page opened
constexpr int32_t vista_hold_ms=200;     // the countdown is held from here (the slip is near black)
uint64_t vista_opens=0, vista_handoffs=0, vista_draws=0, vista_aborts=0;   // diagnostic
unsigned boss_bar_seen=0,boss_bar_hidden=0,boss_bar_odd=0;   // D20L boss bar under the page (diagnostic)
int vista_level=-1;                      // the level whose exit is held
// D20L2: the page over a challenge stage given up (time out or death, GIVE
// UP): no exit is held; Duke stays in the waiting state the timeout or
// death left him in, the level runs on, and CONTINUE sends GIVE UP's 0xfe.
bool vista_failed=false;
bool vista_fail_reopen=false;            // a savestate was loaded: a given-up stage's page opens again
// The stage timer (0x800d82e0). Its check (0x80025db0, levels 21-26, each
// tick): a positive time at or under the tick's fields sets the waiting state
// and opens the death screen; the time is left as it was, so the death screen
// opens again every unpaused tick. Under the page it is held at 0 (the check
// skips), and put back for a save, so a save is the original's state.
constexpr uint32_t stage_timer=0x800d82e0;
int32_t vista_fail_timer=0;
uint64_t vista_fail_opens=0;             // diagnostic
constexpr uint32_t exit_state=0x800c5684;   // teleport.inc's tp_exit_state: 7 while held
// D73: the level's sounds fade from the page's opening over 2.5 s (second
// playtest: a 2 s hold let DUKE HILL's lift machinery run under the page; the
// exit already waits for Duke's line, D36Q).
constexpr double vista_sound_hold_ms=0, vista_sound_fade_ms=2500;
// The hold is over (handed off, or a savestate replaced the world).
// D20L (second playtest): while the page is up Duke is invisible to enemies
// (the game's own timer, player +0x89c, enemy AI 0x800A5CBC; goto quiet's):
// the shot's enemies all stay awake (one near the exit stood frozen in HOLY
// TERROR's library) and none attacks. Cleared when the page closes.
constexpr uint32_t duke_unseen=0x89c;constexpr int16_t vista_unseen_ticks=2400;
void vista_unseen() {if((int16_t)psx_mod_read_half(player+duke_unseen)<vista_unseen_ticks) psx_mod_write_half(player+duke_unseen,(uint16_t)vista_unseen_ticks);}
bool vista_saving=false;
// A save taken at the level end carries Duke as he was (his own god flag, no
// invisibility): the page's are put back until the framework has written it,
// then taken again. Loading it resumes the held exit, which opens the page.
void vista_save_begin() {
    if(vista_end!=VistaEnd::Open || vista_saving) return;
    vista_saving=true;
    psx_mod_write_half(god_flag,vista_god);
    if(vista_failed) psx_mod_write_word(stage_timer,(uint32_t)vista_fail_timer);   // D20L2
    psx_mod_write_half(player+duke_unseen,0);
}
void vista_save_end() {
    if(!vista_saving) return;
    vista_saving=false;
    if(vista_end==VistaEnd::Open) {psx_mod_write_half(god_flag,1);vista_unseen();}
    if(vista_end==VistaEnd::Open && vista_failed) psx_mod_write_word(stage_timer,0);
}
// D20L vista mode (fifth playtest): the console's `vista` in play is also
// for watching a scene and recording it (music mixes over a level's art), so
// while it is on nothing is drawn over the picture (the HUD, the level stats,
// the title card, inventory and card overlays, the crosshair, the fps block,
// toasts, flashes, the boss bar), the game's sounds fade out and stay out
// (the SPU's host voice gain: every voice, those keyed later too, so a
// jetpack's hum flying on after a focus change (F11) stays silent; the CD
// bus, music and Duke's streamed lines, plays on) and Duke is unseen by enemies
// (his invisibility timer held, as the level end). Invisibility rather than
// god mode: a save taken meanwhile carries no flag the player did not have;
// the timer simply runs out. Off: Duke's own invisibility (what was left of
// it, none mostly) and the sounds come back. The level end takes over from it
// as the exit starts.
extern "C" void host_osd_set_quiet(int quiet);
extern "C" void spu_set_voice_gain(float gain,int ms);
std::atomic<bool> vista_mode_flag{false};
void osd_quiet(int quiet) {static int said=-1;if(quiet!=said){said=quiet;host_osd_set_quiet(quiet);}}
struct VistaMode {bool on=false;int16_t unseen=0;uint32_t loads=0;int level=-1;};
VistaMode vista_mode;
void vista_mode_tick() {
    const bool want=input_modernized() && vista_active() && vista_end==VistaEnd::None &&
        psx_mod_read_half(game_mode)==1 && psx_mod_read_byte(0x800c5684)<2 && psx_mod_read_word(players)<2;
    // Toasts never over the level-end page or vista mode; the fps block
    // only in vista mode (it measures the page).
    osd_quiet((want?3:0)|(vista_end!=VistaEnd::None?1:0));
    const uint32_t loads=psx_mod_savestate_loads();
    if(want && (!vista_mode.on || loads!=vista_mode.loads || (int)psx_mod_read_word(0x800be570u)!=vista_mode.level)) {
        // On, or a load or level change under it: the fade is the level's
        // (cleared by those), Duke's timer the one he has now.
        if(!vista_mode.on) std::fprintf(stderr,"[TTK vista] vista mode on: nothing over the picture, the game's sounds faded, Duke unseen\n");
        vista_mode.on=true;vista_mode.loads=loads;vista_mode.level=(int)psx_mod_read_word(0x800be570u);
        vista_mode.unseen=(int16_t)psx_mod_read_half(player+duke_unseen);
        if(vista_mode.unseen>=vista_unseen_ticks-60) vista_mode.unseen=0;   // ours, saved earlier
        spu_set_voice_gain(0.0f,400);
        vista_mode_flag.store(true);
    }
    if(want) {vista_unseen();return;}
    if(!vista_mode.on) return;
    vista_mode.on=false;vista_mode_flag.store(false);
    if(psx_mod_read_half(game_mode)==1 && (int)psx_mod_read_word(0x800be570u)==vista_mode.level && loads==vista_mode.loads)
        psx_mod_write_half(player+duke_unseen,(uint16_t)std::max<int16_t>(0,vista_mode.unseen));
    spu_set_voice_gain(1.0f,400);
    std::fprintf(stderr,"[TTK vista] vista mode off\n");
}
void vista_end_reset(bool restore) {
    vista_saving=false;
    if(vista_end==VistaEnd::None) return;
    VistaPose off;ttk::vista_set(off);
    psx_mod_write_half(player+duke_unseen,0);
    if(restore) psx_mod_write_half(god_flag,vista_god);
    vista_end=VistaEnd::None;vista_failed=false;
}
void thumb_hide();
void savestate_check() {
    const uint32_t n=psx_mod_savestate_loads();
    if(n==seen_loads) return;
    seen_loads=n;
    {   // D20: the slot just loaded (LOAD GAME, F7 or quick load).
        char status[192];savestate_status_json(status,sizeof status);
        const char* at=std::strstr(status,"\"last_slot\":");
        if(std::strstr(status,"\"last_op\":\"load\"") && at) {
            const int slot=std::atoi(at+12);
            if(slot>=0 && slot<SAVESTATE_SLOTS) quick_slot=slot;
        }
    }
    direct=Page::Options;direct_open=false;
    owned=false;page=Page::Options;screen=-1;pending_sub=pending_cursor=-1;
    pending_final=Final::None;resumed=false;
    death_scene=death_open=false;death_state=0; // D42: a loaded world's own death
    revive_row=0;                               // D08G9: the load replaced the row
    resume_load=psx_mod_read_half(game_mode)==1 && psx_mod_read_half(paused)!=0;
    quiet_resume=false;
    pending_state=-1;handoff=Handoff::None;title_cmds.clear();second_character_cmds.clear();split_return_main=false;title_enter=false;
    if(key_wait) {key_wait=false;input_capture_key(false);input_capture_pad(false);}
    loading=false;saving=false;thumb_hide();
    // D20B: a state loaded on the statistics screen opens it with its prompts.
    stats_open=false;stats_continue=false;stats_after_load=psx_mod_read_half(game_mode)==2;
    over_open=false;over_continue=false; // D19Z12: it opens again on its next tick
    if(vista_end!=VistaEnd::None) {vista_end_reset(false);level_end_vista(0);}   // D20L: a held exit reopens on its own
    vista_fail_reopen=psx_mod_read_half(game_mode)==1;   // D20L2: a given-up stage's reopens at the next composition
}

const char* intern(const char* text) {owned_strings.emplace_back(text);return owned_strings.back().c_str();}

int choice_from_env(Row& row,const char* value) {
    if(!value) return row.def;
    for(size_t i=0;i<row.choices.size();++i) if(!std::strcmp(row.choices[i].env,value)) return (int)i;
    // A value the list does not offer (an Alt-wheel camera distance): keep it as a choice.
    const char* v=intern(value);
    row.choices.push_back({v,v,v});
    return (int)row.choices.size()-1;
}
const char* presentation_value(const char* key) {
    static std::string text=[]{const char* t=std::getenv("DNTTK_MENU_PRESENTATION");return std::string(t?t:"");}();
    const std::string want=std::string(key)+"=";
    size_t at=0;
    while(at<text.size()) {
        size_t end=text.find(',',at);if(end==std::string::npos) end=text.size();
        if(text.compare(at,want.size(),want)==0) return intern(text.substr(at+want.size(),end-at-want.size()).c_str());
        at=end+1;
    }
    return nullptr;
}
void init() {
    screens=make_screens();
    sound_slider=psx_mod_alloc_gpu_dma_memory(slider_size,16);
    for(auto& s:screens) {
        Values v;
        for(size_t i=0;i<s.rows.size();++i) {
            Row& r=s.rows[i];
            const char* env=r.link ? nullptr : r.section==Section::Presentation ? presentation_value(r.key) : r.env ? std::getenv(r.env) : nullptr;
            if(r.slider) {
                int value=r.def;
                if(env) {
                    char* end=nullptr;const double d=std::strtod(env,&end)/r.scale;
                    if(end!=env && !*end && std::isfinite(d) && d>=r.lo && d<=r.hi)
                        value=(int)std::round(d);
                    if(!std::strcmp(r.key,"camera_distance") && value>0 && value<768)value=0;
                }
                v.push_back(value);
            } else v.push_back(choice_from_env(r,env));
        }
        committed.push_back(v);
    }
    draft=committed;
    // D19Z14: the saved CUSTOM mix and each scheme's aim rows, "key=value,key=value".
    auto read=[](const char* env,std::map<std::string,std::string>& out) {
        const char* value=std::getenv(env);
        const std::string text=value ? value : "";
        for(size_t at=0;at<text.size();) {
            size_t end=text.find(',',at);if(end==std::string::npos) end=text.size();
            const size_t eq=text.find('=',at);
            if(eq<end) out[text.substr(at,eq-at)]=text.substr(eq+1,end-eq-1);
            at=end+1;
        }
    };
    read("DNTTK_PLAY_STYLE_CUSTOM",style_mix);
    read("DNTTK_SCHEME_AIM",scheme_aim);
    for(int i=0;i<5;++i) {
        const char* v=std::getenv(screens[4].rows[i].env);
        if(v && *v) sound_want[i]=std::clamp(std::atoi(v),0,i==4?1:100);
    }
    sound_master_pending=sound_want[0]>=0;
}
void ensure_init() {std::call_once(init_once,init);}

bool authentic() {
    if(!identity_checked) {identity_checked=true;identity_ok=code_identity(guards,expected);
        if(!identity_ok) std::fprintf(stderr,"[TTK menu] executable identity mismatch: original OPTIONS kept\n");}
    return identity_ok;
}
bool enabled() {
    static const bool v=[]{const char* t=std::getenv("DNTTK_GAME_MENU");return !(t && !std::strcmp(t,"off"));}();
    return v && input_modernized();
}

// ---- D19F: PC prompt icons ----
// Modernized menus show the PC keys they answer to (D19D) in place of the PS1
// prompt buttons: Triangle Escape, Circle C, Cross Enter, Square V, CHANGE
// Left/Right, SELECT Up/Down. Original art (assets/ui/prompts/), loaded into an
// empty block of the HUD sheet in front of every button that uses it.
#include "prompt_icons.inc"
// D19F1: AUTOMATIC (the default) follows the device used last
// (input_prompt_device): the keyboard's keys, a PlayStation pad's own disc
// buttons, an Xbox pad's (or any other pad's) A / B / X / Y set.
enum class PromptSet {PlayStation, Keyboard, Xbox, Switch};
PromptSet prompt_set() {
    if(!enabled()) return PromptSet::PlayStation;
    const char* t=ttk_live_env("DNTTK_PROMPT_ICONS");
    if(t && !std::strcmp(t,"playstation")) return PromptSet::PlayStation;
    if(t && !std::strcmp(t,"keyboard")) return PromptSet::Keyboard;
    if(t && !std::strcmp(t,"xbox")) return PromptSet::Xbox;
    switch(input_prompt_device()) {
        case PromptDevice::PlayStation: return PromptSet::PlayStation;
        case PromptDevice::Xbox: return PromptSet::Xbox;
        case PromptDevice::Switch: return PromptSet::Switch;   // D19AG: what a Switch Pro pad prints
        default: return PromptSet::Keyboard;
    }
}
bool pc_prompts() {return prompt_set()!=PromptSet::PlayStation;}
const PromptArt* prompt_art_for(unsigned record,PromptSet set) {
    if(set==PromptSet::Xbox) {for(const PromptArt& a:xbox_art) if(a.record==record) return &a;return nullptr;}
    if(set==PromptSet::Switch) {for(const PromptArt& a:switch_art) if(a.record==record) return &a;return nullptr;}
    for(const PromptArt& a:prompt_art) if(a.record==record) return &a;
    return nullptr;
}

// ---- D19AG: the gamepad's buttons, in the connected pad's own look ----
// Pad codes (pc_input.h): 1 South, 2 East, 3 West, 4 North, 5 Back, 8 / 9 stick
// clicks, 10 / 11 shoulders, 12-15 D-pad up, down, left, right, 16 / 17 triggers.
int pad_glyph_art(int code,PromptDevice type) {
    switch(code) {
    case 12: return pa_dpad_up;
    case 13: return pa_dpad_down;
    case 14: return pa_dpad_left;
    case 15: return pa_dpad_right;
    default: break;
    }
    if(type==PromptDevice::PlayStation) switch(code) {
        case 5: return pa_ps_select;
        case 8: return pa_ps_l3;
        case 9: return pa_ps_r3;
        case 10: return pa_ps_l1;
        case 11: return pa_ps_r1;
        case 16: return pa_ps_l2;
        case 17: return pa_ps_r2;
        default: return -1;   // the face buttons are the disc's (Guest::pad_glyph)
    }
    if(type==PromptDevice::Switch) switch(code) {
        case 1: return pa_nx_b;
        case 2: return pa_nx_a;
        case 3: return pa_nx_y;
        case 4: return pa_nx_x;
        case 5: return pa_nx_minus;
        case 8: return pa_xb_ls;
        case 9: return pa_xb_rs;
        case 10: return pa_nx_l;
        case 11: return pa_nx_r;
        case 16: return pa_nx_zl;
        case 17: return pa_nx_zr;
        default: return -1;
    }
    switch(code) {
    case 1: return pa_xbox_a;
    case 2: return pa_xbox_b;
    case 3: return pa_xbox_x;
    case 4: return pa_xbox_y;
    case 5: return pa_xb_view;
    case 8: return pa_xb_ls;
    case 9: return pa_xb_rs;
    case 10: return pa_xb_lb;
    case 11: return pa_xb_rb;
    case 16: return pa_xb_lt;
    case 17: return pa_xb_rt;
    default: return -1;
    }
}
// What the pad prints there, for the list's messages.
const char* pad_name(int code,PromptDevice type) {return input_pad_name(code,type);}
// The rows the sticks own: the stick and its direction.
int pad_fixed_art(int action) {
    switch(action) {
    case move_forward: return pa_lstick_up;
    case move_back: return pa_lstick_down;
    case move_left: return pa_lstick_left;
    case move_right: return pa_lstick_right;
    case look_up: return pa_rstick_up;
    case look_down: return pa_rstick_down;
    case turn_left: return pa_rstick_left;
    case turn_right: return pa_rstick_right;
    default: return -1;
    }
}
int pad_device_art() {
    const PromptDevice t=input_pad_type();
    return t==PromptDevice::PlayStation ? pa_dev_ps1 : t==PromptDevice::Switch ? pa_dev_switch : pa_dev_xbox;
}

// ---- D19G: key names ----
const char* const action_names[action_count]={
#define TTK_ACTION(name, token, code, pad) #name,
#include "input_bindings.def"
#undef TTK_ACTION
};
struct KeyName {int code;const char* token;const char* shown;};
// The profile's tokens (tools/local/pc_input.py TOKENS) for the codes that are
// not a plain letter or digit, and how the menu shows them (menu font: capitals,
// digits and a little punctuation, so no brackets).
const KeyName key_names[]={
    {45,"Minus","MINUS"},{46,"Equals","PLUS / EQUALS"},{86,"KPMinus","KEYPAD MINUS"},{87,"KPPlus","KEYPAD PLUS"},
    {0,"Unbound","NONE"},{44,"Space","SPACE"},{224,"LCtrl","LEFT CTRL"},{225,"LShift","SHIFT"},{226,"Alt","ALT"},
    {71,"ScrollLock","SCROLL LOCK"},{47,"LBracket","["},{48,"RBracket","]"},
    {74,"Home","HOME"},{75,"PageUp","PAGE UP"},{77,"End","END"},{78,"PageDown","PAGE DOWN"},
    {80,"Left","LEFT ARROW"},{79,"Right","RIGHT ARROW"},
    {61,"F4","F4"},{62,"F5","F5"},{63,"F6","F6"},{66,"F9","F9"},{69,"F12","F12"},
    {51,"Semicolon","SEMICOLON"},{52,"Apostrophe","APOSTROPHE"},{54,"Comma","COMMA"},{55,"Period","PERIOD"},
    {-1,"Mouse1","LEFT MOUSE"},{-3,"Mouse2","RIGHT MOUSE"},{-2,"Mouse3","MIDDLE MOUSE"},{-4,"Mouse4","MOUSE 4"},{-5,"Mouse5","MOUSE 5"},
};
std::string token_of(int code) {
    if(code>=SDL_SCANCODE_A && code<=SDL_SCANCODE_Z) return std::string(1,char('A'+code-SDL_SCANCODE_A));
    if(code>=SDL_SCANCODE_1 && code<=SDL_SCANCODE_9) return std::string(1,char('1'+code-SDL_SCANCODE_1));
    if(code==SDL_SCANCODE_0) return "0";
    for(const KeyName& k:key_names) if(k.code==code) return k.token;
    return "Unbound";
}
std::string key_shown(int code) {
    for(const KeyName& k:key_names) if(k.code==code) return k.shown;
    return token_of(code);
}
// In sentences (the text call has no bracket glyph): the brackets by name.
std::string key_said(int code) {
    if(code==47) return "LEFT BRACKET";
    if(code==48) return "RIGHT BRACKET";
    return key_shown(code);
}

// D19Z14: the aim rows each control scheme keeps for itself (scheme_aim).
const char* const aim_keys[3]={"aim_assist","red_dot","crosshair"};
const Choice* choice_named(const std::string& key,const std::string& value) {
    for(const auto& s:screens) for(const auto& r:s.rows)
        if(r.key && key==r.key) for(const auto& c:r.choices) if(value==c.env) return &c;
    return nullptr;
}
std::string scheme_aim_json() {
    std::string out;
    for(const char* scheme:{"modern","legacy"}) {
        std::string rows;
        for(const char* key:aim_keys) {
            const auto kept=scheme_aim.find(std::string(scheme)+"."+key);
            const Choice* c=kept==scheme_aim.end() ? nullptr : choice_named(key,kept->second);
            if(c) rows+=std::string(rows.empty()?"":",")+"\""+key+"\":"+c->json;
        }
        if(!rows.empty()) out+=std::string(out.empty()?"":",")+"\""+scheme+"\":{"+rows+"}";
    }
    return "{"+out+"}";
}
// The confirmed settings, for run.py (DNTTK_MENU_SETTINGS_FILE).
void write_settings() {
    const char* path=std::getenv("DNTTK_MENU_SETTINGS_FILE");
    if(!path || !*path) return;
    // Vanilla is a launch flag (run.py --vanilla, D33); the side file keeps its
    // version 1 "active" field, always Modernized.
    std::string controls, presentation, computer, bindings;
    for(size_t s=0;s<screens.size();++s) for(size_t i=0;i<screens[s].rows.size();++i) {
        const Row& r=screens[s].rows[i];const int v=committed[s][i];
        if(r.link || r.heading || r.section==Section::Game) continue;
        char value[64];
        if(r.section==Section::Sound) {
            const int wanted=i==0 && sound_want[0]>=0 && !sound_master_pending ? host_volume_get() : sound_want[i];
            std::snprintf(value,sizeof value,"%d",wanted);
        } else if(r.slider && r.scale==1) std::snprintf(value,sizeof value,"%d",v);
        else if(r.slider) std::snprintf(value,sizeof value,"%.2f",v*r.scale);
        else std::snprintf(value,sizeof value,"%s",r.choices[v].json);
        std::string& out=(r.section==Section::Controls || r.section==Section::Sound) ? controls : r.section==Section::Computer ? computer : presentation;
        out+=std::string(out.empty()?"":",")+"\""+r.key+"\":"+value;
    }
    // D19Z14: the CUSTOM play style's own values, kept while another is on.
    std::string mix;
    for(const auto& m:style_mix) mix+=std::string(mix.empty()?"":",")+"\""+m.first+"\":\""+m.second+"\"";
    controls+=",\"play_style_custom\":{"+mix+"}";
    controls+=",\"scheme_aim\":"+scheme_aim_json();
    // D19G: the bindings in the profile's terms (run.py validates them).
    for(int a=0;a<action_count;++a)
        bindings+=std::string(a?",":"")+"\""+action_names[a]+"\":\""+token_of(input_binding_code(Action(a)))+"\"";
    // D19AG: the gamepad's, by position (tools/local/pad_input.py TOKENS).
    static const char* const pad_tokens[pad_code_count]={"Unbound","South","East","West","North","Back","Unbound","Unbound",
        "LStick","RStick","LShoulder","RShoulder","DUp","DDown","DLeft","DRight","LTrigger","RTrigger"};
    std::string pads;
    for(int a=0;a<action_count;++a) {
        const int c=input_pad_binding(Action(a));
        pads+=std::string(a?",":"")+"\""+action_names[a]+"\":\""+pad_tokens[c>=0 && c<pad_code_count ? c : 0]+"\"";
    }
    const std::string text="{\"version\":1,\"active\":\"modernized\",\"controls\":{"+controls+"},\"presentation\":{"+presentation+"},\"computer\":{"+computer+"},\"bindings\":{"+bindings+"},\"pad_bindings\":{"+pads+"}}\n";
    const std::string temp=std::string(path)+".tmp";
    PsxStallPart part(PSX_STALL_FILE);
    if(FILE* f=std::fopen(temp.c_str(),"wb")) {
        const bool ok=std::fwrite(text.data(),1,text.size(),f)==text.size();
        if(std::fclose(f)==0 && ok && psx_replace_file(temp.c_str(),path)==0) {++writes;return;}
    }
    std::remove(temp.c_str());
    std::fprintf(stderr,"[TTK menu] could not write %s\n",path);
}

// ---- input (from input_pad) ----
struct Repeat {bool held=false;uint64_t next=0,since=0;};
Repeat rep_up,rep_down,rep_left,rep_right;
// A press (a key-down event since the last read, so a tap shorter than the
// gap between two reads still counts and a key held when the screen opened
// does not) steps at once.
// D19AJ: holding steps as in EDuke32. A held arrow key steps on each of the
// system's key repeats (MenuKeys' *_reps: EDuke32's CONTROL_ClearUserInput
// leaves the keyboard to "the OS repeat rate"; 500 ms, then 33 a second on a
// stock desktop). A held d-pad, which the system does not repeat, uses
// EDuke32's own pad repeat (control.cpp USERINPUTDELAY 500 ms, then
// USERINPUTFASTDELAY 60 ms). D19B's rule of one step per drawn image is gone:
// the menu layer (D19Z8) shows every step on the next present.
extern "C" PSX_RL uint64_t s_frame_count;
constexpr uint64_t repeat_delay_ms=500, repeat_step_ms=60;
uint64_t repeat_due=0;   // D19B diagnostics: when the last repeat step was due (SDL ms)
int repeat(Repeat& r,bool held,int taps,uint64_t now) {
    if(taps>0) {r.held=held;r.since=now;r.next=now+repeat_delay_ms;return taps;}
    if(!held || !r.held) {r.held=false;return 0;}
    if(now<r.next) return 0;
    repeat_due=r.next;
    // D19O: after a gap with no read the steps go on from now; replaying the
    // missed ones ran the cursor through the list in a burst.
    r.next=now>r.next+repeat_step_ms ? now+repeat_step_ms : r.next+repeat_step_ms;
    return 1;
}
// More than five rows: the compact layout (14 apart), nine at a time.
bool compact(const Screen& s) {return s.rows.size()>5;}
// The view sliders (D19X/D19Y, on DISPLAY since D19AB): label above the bar,
// value at the right, two row places, and the mouse wheel adjusts them.
bool view_slider(const Row& r) {
    return r.slider && r.key && (!std::strcmp(r.key,"first_person_fov") || !std::strcmp(r.key,"camera_distance"));
}
int rows_visible(const Screen& s) {return compact(s) ? 9 : (int)s.rows.size();}
// D19N: the cursor's row visible, with its section heading when that is just
// above (as KEY BINDINGS scrolls).
// D19AF: an inline slider takes one row place, as every other row (the
// original's disc was taller than the 14 between rows and took two; our
// 12-line knob fits one). The precision sliders (FOV, CAMERA DISTANCE) take
// two: the label's line and the wide bar's line under it.
int row_units(const Screen& s,int i) {
    if(!compact(s) || !s.rows[i].slider)return 1;
    return view_slider(s.rows[i]) ? 2 : 1;
}
// A slider row's value as the page shows it.
void slider_value(const Row& r,int v,char* out,size_t n) {
    if(r.key && !std::strcmp(r.key,"first_person_fov")) std::snprintf(out,n,"%d",v);
    else if(r.key && !std::strcmp(r.key,"camera_distance") && v==0) std::snprintf(out,n,"ORIGINAL");
    else if(r.key && !std::strcmp(r.key,"vibration") && v==0) std::snprintf(out,n,"OFF");
    else if(r.scale==1) std::snprintf(out,n,"%d",v);
    else std::snprintf(out,n,"%.2f",v*r.scale);
}
int units_between(const Screen& s,int from,int to) {int u=0;for(int i=from;i<=to;++i) u+=row_units(s,i);return u;}
// The last first row: the list's end just in view (rows take 1 or 2 places).
int settings_max_top(const Screen& s) {
    const int n=(int)s.rows.size(), units=rows_visible(s);
    int max_top=n-1;
    while(max_top>0 && units_between(s,max_top-1,n-1)<=units) --max_top;
    return max_top;
}
void settings_scroll(const Screen& s) {
    const int vis=rows_visible(s);
    if(cursor<top) top=cursor;
    while(top<cursor && units_between(s,top,cursor)>vis) ++top;
    if(top==cursor && top>0 && s.rows[top-1].heading) --top;
}
int first_row(const Screen& s) {int i=0;while(i<(int)s.rows.size()-1 && s.rows[i].heading) ++i;return i;}
// D19AJ: the move sound (1) starts at once as a host voice of its own
// (menu_click.h), so each step sounds when it is taken and fast steps stack,
// as in EDuke32. Until the voice is learned, or when its sample is gone, it
// waits for the guest's tick as before. The original's sound call
// (0x8006bbd8) plays nothing unless its sound system is up (0x800c39b4 7) and
// the SOUND effects slider (0x800c39e0) is above 0; the voice keeps that.
uint64_t click_native=0, click_guest=0;   // D19AJ diagnostics
constexpr uint32_t snd_ready=0x800c39b4, snd_effects=0x800c39e0, snd_banks=0x800c39c4;
// The descriptor of sound id (bank << 12 | index), as 0x80068b20 finds it; 0
// for none or a disabled one.
uint32_t sound_descriptor(uint32_t id) {
    const uint32_t bank=(id>>12)&0xff, index=id&0x7ff;
    if(bank>=0x1d) return 0;
    const uint32_t entry=psx_mod_read_word(snd_banks)+0xc+bank*8;
    const uint32_t count=psx_mod_read_word(entry), base=psx_mod_read_word(entry+4);
    if(!base || (int32_t)index>=(int32_t)count) return 0;
    const uint32_t d=base+index*16;
    return (psx_mod_read_byte(d+4)&0x80) ? 0 : d;
}
// The voice volume the original programs for a centered one-shot: the
// descriptor's level (+6) times the effects slider / 0x3fff (0x80068018).
uint16_t sound_volume(uint32_t descriptor) {
    const int32_t v=(int32_t)((uint32_t)(int16_t)psx_mod_read_half(descriptor+6)*psx_mod_read_word(snd_effects));
    const int32_t hi=(int32_t)(((int64_t)v*(int64_t)(int32_t)0x80020009u)>>32);
    return (uint16_t)(int16_t)(((hi+v)>>13)-(v>>31));
}
bool click_now() {
    // Developer A/B: DNTTK_MENU_CLICK=guest keeps every move sound on the
    // guest's tick call (the voice is still learned).
    static const bool guest=[]{const char* v=std::getenv("DNTTK_MENU_CLICK");return v && !std::strcmp(v,"guest");}();
    if(guest) return false;
    if(psx_mod_read_word(snd_ready)!=7) return true;          // the original plays nothing
    if(!psx_mod_read_word(snd_effects)) return true;
    const uint32_t d=sound_descriptor(1);
    if(!d) return true;
    if(psx_mod_read_byte(d+4)&4) return false;                // one instance: the guest's rule
    if(!menu_click_play(sound_volume(d))) return false;
    ++click_native;
    static const bool trace=std::getenv("DNTTK_MENU_TRACE")!=nullptr;
    if(trace) std::fprintf(stderr,"[TTK menu trace] D19AJ click %llu at %llu ms\n",(unsigned long long)click_native,(unsigned long long)SDL_GetTicks());
    return true;
}
void sound(int which) {
    if(which==1 && click_now()) return;
    if(which==1) ++click_guest;
    if(pending_sound<0 || which==0) pending_sound=which;
}
// D19AJ: learn the voice the original programs for sound 1 from one call of
// its own with the effects slider at 1 (volume 1 * 0x2328 / 0x3fff = 0, so
// the voice is silent): the start address, pitch and envelope it keys.
int click_learn_tries=0;
// ---- D19H: the pause and death lists ----
int level() {return (int)psx_mod_read_word(level_index);}
bool challenge() {return (unsigned)(level()-21)<6u;} // stages 21-26: no RESTART, REPLAY / GIVE UP
bool has_briefing() {
    const int n=level();
    if(n<0 || n>=13) return false;
    for(int i=0;i<10;++i) if(psx_mod_read_half(briefings+20*n+2*i)) return true;
    return false;
}
// The original's choices, in the original's terms: the pause menu's RESUME,
// OPTIONS, LOAD (one player only) and its QUIT prompt's RESTART (not in the
// challenge stages) and MAIN MENU; the death screen's CONTINUE, LOAD, RESTART
// and QUIT, or REPLAY LEVEL and GIVE UP in the challenge stages.
void build_list(Page p) {
    list.clear();
    const bool levels=list_levels=level_select_on.load();
    if(p==Page::Main) {
        // D19J: the original main menu's items. Its fifth, the level choice
        // of its own level select code, is our LEVEL SELECT (D08G10).
        // D19AK / D19AL: ONE PLAYER reads NEW GAME, TWO PLAYER reads MULTIPLAYER.
        list.push_back({"NEW GAME",Act::OnePlayer});
        list.push_back({"MULTIPLAYER",Act::TwoPlayer});
        list.push_back({"LOAD GAME",Act::Load});
        if(levels) list.push_back({"LEVEL SELECT",Act::LevelSelect});
        list.push_back({"OPTIONS",Act::Options});list.push_back({"CREDITS",Act::Credits});if((list_update=update_row())) list.push_back({"UPDATE GAME",Act::Update});   // D19AQ; D24V
    } else if(p==Page::Pause) {
        list.push_back({"RESUME",Act::Resume});
        if(has_briefing()) list.push_back({"MISSION BRIEFING",Act::Brief});
        list.push_back({"OPTIONS",Act::Options});
        if(psx_mod_read_word(players)==1) {
            if(!duke_dead()) list.push_back({"SAVE GAME",Act::Save}); // D19Q; D42: not on the death scene
            list.push_back({"LOAD GAME",Act::Load});
            if(levels) list.push_back({"LEVEL SELECT",Act::LevelSelect});
        }
        if(!challenge()) list.push_back({"RESTART LEVEL",Act::Restart});
        list.push_back({"MAIN MENU",Act::MainMenu});
    } else if(challenge()) {
        list.push_back({"REPLAY LEVEL",Act::Continue});
        if(levels) list.push_back({"LEVEL SELECT",Act::LevelSelect});
        list.push_back({"GIVE UP",Act::Quit});
    } else {
        list.push_back({"CONTINUE",Act::Continue});
        list.push_back({"LOAD GAME",Act::Load});
        if(levels) list.push_back({"LEVEL SELECT",Act::LevelSelect});
        list.push_back({"RESTART LEVEL",Act::Restart});
        list.push_back({"QUIT TO MENU",Act::Quit}); // D19P: QUIT, beside QUIT GAME
    }
    list.push_back({"QUIT GAME",Act::QuitGame}); // D19M: closes the program
}
int item_of(Act a) {
    for(size_t i=0;i<list.size();++i) if(list[i].act==a) return (int)i;
    return 0;
}
void open_list(Page p,Act highlight) {
    page=p;build_list(p);cursor=item_of(highlight);top=0;screen=-1;direct_open=false;
}
// D08G10: LEVEL SELECT switched while a list is up (the pad code, or dnlevels
// in the console): the row comes or goes, the highlight stays on its item.
void list_refresh() {
    if((page!=Page::Main && page!=Page::Pause && page!=Page::Death) || list.empty() || (list_levels==level_select_on.load() && (page!=Page::Main || list_update==update_row()))) return;
    const Act at=list[std::clamp<int>(cursor,0,(int)list.size()-1)].act;
    build_list(page);cursor=item_of(at);
}
// ---- D19G: KEY BINDINGS ----
// Every action, grouped; a row without an action is a section heading (the
// cursor skips it). Changes apply and are saved at once; DEFAULT asks first.
// fixed: a key that always does it too (not rebindable), shown first.
// hint: one line about the action, above the CONFIRM line.
struct KeyRow {const char* label;int action;const char* fixed=nullptr;const char* hint=nullptr;};
const KeyRow key_rows[]={
    {"MOVEMENT",-1},{"MOVE FORWARD",move_forward},{"MOVE BACK",move_back},{"STRAFE LEFT",move_left},{"STRAFE RIGHT",move_right},
    {"JUMP",jump},{"CROUCH",crouch},{"CROUCH TOGGLE",crouch_alt,nullptr,"PRESS TO CROUCH, AGAIN TO STAND"},{"WALK / RUN",walk,nullptr,"HOLD KEY TO REVERSE ALWAYS RUN"},{"USE / MANTLE",interact},
    {"GRAB",grab,nullptr,"HOLD TO GRAB, PUSH AND PULL"},{"SECOND GRAB",grab_alt,nullptr,"ANOTHER KEY THAT GRABS"},
    // The weapon keys select a group; each is named after its first weapon.
    {"WEAPONS",-1},{"FIRE",fire},{"QUICK KICK",quick_kick},{"HOLSTER",holster},{"PREVIOUS WEAPON",weapon_previous},
    {"NEXT WEAPON",weapon_next},{"LAST WEAPON",weapon_last},
    {"MIGHTY BOOT",weapon_group_1,nullptr,"ALSO THROWING KNIFE AND AXE"},{"DESERT EAGLE",weapon_group_2},
    {"COMBAT SHOTGUN",weapon_group_3},{"GATLING GUN",weapon_group_4},{"RPG",weapon_group_5},
    {"PIPE BOMB",weapon_group_6,nullptr,"ALSO HAND GRENADE AND DYNAMITE"},{"ENERGY WEAPON",weapon_group_7},
    {"FLAMETHROWER",weapon_group_8},{"BUFFALO RIFLE",weapon_group_9,nullptr,"ALSO THE CROSSBOW"},{"FREEZER",weapon_group_0},
    // inventory's key toggles the crosshair (the inventory screen is Right Shift).
    {"ITEMS",-1},{"CROSSHAIR",inventory,nullptr,"SHOWS OR HIDES THE CROSSHAIR"},{"PREVIOUS ITEM",item_previous},{"NEXT ITEM",item_next},
    {"USE ITEM",item_use,"ENTER","ENTER USES IT. ADD A SECOND KEY"},
    {"MEDKIT",medkit},{"STEROIDS",steroids},{"JETPACK",jetpack},{"GOGGLES",goggles},{"BIO MASK",biomask},
    {"PREVIOUS MISSION ITEM",mission_previous},{"NEXT MISSION ITEM",mission_next},
    {"CAMERA",-1},{"FIRST / THIRD PERSON",camera_view},{"SWITCH CAMERA",camera_shoulder,nullptr,"THIRD PERSON: ABOVE, CLASSIC, LEFT, RIGHT"},{"RECENTER CAMERA",camera_recenter},
    {"LESS HUD",hud_less,nullptr,"FULL TO BORDERLESS TO HIDDEN"},
    {"MORE HUD",hud_more,nullptr,"HIDDEN TO BORDERLESS TO FULL"},
    {"FREE LOOK",camera_free_look,nullptr,"HOLD TO LOOK AROUND DUKE"},
    {"LOOK UP",look_up,nullptr,"HOLD, EASES BACK ON RELEASE"},{"LOOK DOWN",look_down,nullptr,"HOLD, EASES BACK ON RELEASE"},
    {"LOCK LOOK UP",lock_look_up,nullptr,"HOLD. STAYS UNTIL A LOOK KEY"},{"LOCK LOOK DOWN",lock_look_down,nullptr,"HOLD. STAYS UNTIL A LOOK KEY"},
    {"TURN LEFT",turn_left,nullptr,"HOLD. FASTER WHILE RUNNING"},{"TURN RIGHT",turn_right,nullptr,"HOLD. FASTER WHILE RUNNING"},
    // D20: EDuke32's quick keys (F2 / F3 always open SAVE / LOAD GAME).
    {"SAVES",-1},{"QUICK SAVE",quick_save,nullptr,"SAVES OVER THE LAST SLOT USED"},
    {"QUICK LOAD",quick_load,nullptr,"LOADS THE LAST SLOT USED"},
    {"ORIGINAL CONTROLS",-1},{"ORIGINAL AIM",original_aim},{"ORIGINAL STRAFE LEFT",original_strafe_left},
    {"ORIGINAL STRAFE RIGHT",original_strafe_right},
};
constexpr int key_row_count=sizeof key_rows/sizeof key_rows[0], key_rows_visible=9;
static_assert(key_row_count==action_count+6,"every action has one KEY BINDINGS row");
std::string key_note;         // the description's message after a change
int keys_cursor=1, keys_top=0; // kept while DEFAULT asks
const char* action_label(int a) {
    for(const KeyRow& k:key_rows) if(k.action==a) return k.label;
    return "";
}
void key_wait_end() {
    if(!key_wait) return;
    key_wait=false;input_capture_key(false);
    if(keys_pad) {input_capture_pad(false);pad_quiet_until=s_frame_count+20;}
}
// The cursor's row visible, with its section heading when that is just above.
void keys_scroll() {
    if(cursor<top) top=cursor;
    if(cursor>=top+key_rows_visible) top=cursor-key_rows_visible+1;
    if(top==cursor && top>0 && key_rows[top-1].action<0) --top;
}
void open_keys(bool pad) {page=Page::Keys;keys_pad=pad;cursor=1;top=0;key_note.clear();key_wait_end();sound(0);}
void keys_move(int dir) {
    do cursor=(cursor+dir+key_row_count)%key_row_count; while(key_rows[cursor].action<0);
    keys_scroll();key_note.clear();sound(1);
}
void keys_back() {
    key_wait_end();key_note.clear();
    page=Page::Options;screen=0;top=0;cursor=0;
    for(size_t i=0;i<screens[0].rows.size();++i) if(screens[0].rows[i].link) cursor=(int)i;
    sound(0);
}
void keys_ask_default() {
    keys_cursor=cursor;keys_top=top;key_note.clear();
    ask_from=Page::Keys;ask_act=Act::RestoreKeys;page=Page::Ask;cursor=1;sound(1);
}
void keys_return() {page=Page::Keys;cursor=keys_cursor;top=keys_top;}
void restore_keys() {
    int codes[action_count];
    if(keys_pad) {
        for(int a=0;a<action_count;++a) codes[a]=input_pad_default(Action(a));
        input_set_pad_bindings(codes);
    } else {
        for(int a=0;a<action_count;++a) codes[a]=input_default_code(Action(a));
        input_set_binding_codes(codes);
    }
    write_settings();
    keys_return();key_note=keys_pad ? "DEFAULT BUTTONS RESTORED" : "DEFAULT KEYS RESTORED";sound(0);
}
bool capture_cancel_click(int code); // D19Z
// The key pressed while waiting: Escape cancels, Backspace clears; a key
// another action has swaps with it (that action takes this one's old key).
void pad_pressed(int code);
void key_pressed(int code) {
    const Action a=Action(key_rows[cursor].action);
    if(code==SDL_SCANCODE_ESCAPE || capture_cancel_click(code)) {key_wait_end();sound(0);return;}
    // D19AG: the gamepad's list takes a button; on the keyboard only Escape
    // (above) and Backspace (clears) count.
    if(keys_pad) {
        if(code==SDL_SCANCODE_BACKSPACE) pad_pressed(0);
        else {key_note="PRESS A BUTTON ON THE GAMEPAD";sound(1);}
        return;
    }
    if(code==SDL_SCANCODE_BACKSPACE) code=0;
    else if(code==SDL_SCANCODE_RSHIFT) code=SDL_SCANCODE_LSHIFT;  // either Shift, as in play
    else if(code==SDL_SCANCODE_RALT) code=SDL_SCANCODE_LALT;      // either Alt
    if(code && !input_code_bindable(code,a)) {
        key_note=code==SDL_SCANCODE_C ? "C IS THE HOLSTER KEY ONLY. PRESS ANOTHER" : "THAT KEY IS RESERVED. PRESS ANOTHER";
        sound(1);return;
    }
    int codes[action_count];
    for(int i=0;i<action_count;++i) codes[i]=input_binding_code(Action(i));
    const int old=codes[a];
    key_note.clear();
    if(code!=old) {
        for(int b=0;code && b<action_count;++b) if(b!=a && codes[b]==code) {
            codes[b]=old==SDL_SCANCODE_C && b!=holster ? 0 : old; // C stays the holster's
            key_note=key_said(code)+" WAS "+action_label(b)+": "+(codes[b] ? "THAT IS ON "+key_said(codes[b])+" NOW" : "THAT HAS NO KEY NOW");
        }
        codes[a]=code;
        input_set_binding_codes(codes);
        write_settings();
    }
    key_wait_end();sound(0);
}
// D19AG: the button pressed while the gamepad's list waits: Start cancels;
// a button another action has swaps with it, as keys do.
void pad_pressed(int code) {
    const Action a=Action(key_rows[cursor].action);
    if(code==pad_code_start) {key_wait_end();sound(0);return;}
    if(code && !input_pad_code_bindable(code)) {sound(1);return;}
    int codes[action_count];
    for(int i=0;i<action_count;++i) codes[i]=input_pad_binding(Action(i));
    const int old=codes[a];
    const PromptDevice type=input_pad_type();
    key_note.clear();
    if(code!=old) {
        for(int b=0;code && b<action_count;++b) if(b!=a && codes[b]==code) {
            codes[b]=old;
            key_note=std::string(pad_name(code,type))+" WAS "+action_label(b)+": "+(old ? "THAT IS ON "+std::string(pad_name(old,type))+" NOW" : "THAT HAS NO BUTTON NOW");
        }
        codes[a]=code;
        input_set_pad_bindings(codes);
        write_settings();
    }
    key_wait_end();sound(0);
}
// ---- D19AI: SOUND TEST ----
// Every sound of the bank the game has loaded (the level's, or the title's),
// listed as KEY BINDINGS lists its keys and played through the game's own
// sound call (0x8006bbd8), so the SOUND sliders set its volume. The table
// (0x800c39c4, read by 0x80068b20): 29 groups of (count, entries) from +0xc,
// 16-byte entries: program, tone, note (center 64: note 40 plays 11025 Hz),
// flags (0x80 off), the volume at +6, 1 at +12 for a 2D sound, else a hearing
// distance at +13. The bank load (0x8006a3ac) keeps each sample's SPU address
// at 0x800da730 + 4 * (program * 16 + tone), the next one's address ending it;
// the sample's first end flag says whether it loops (bit 1). Contract:
// documentation/630-d19ai-sound-test.md.
constexpr uint32_t sample_starts=0x800da730, fn_sound_stop=0x8006af44;
constexpr int sample_count=0x8c, test_groups=0x1d;
constexpr int test_rows_visible=7;   // D19AI1: 8 before the section row
// D19AI1: the page's sections, each its own list (Tab / Shift+Tab, L1 / R1, a
// click on its name): the level's bank (D19AI), the music, the movies' sound,
// Duke's lines, the recomp's own cues and the other levels' banks. Contract:
// documentation/658-d19ai1-sound-test-sources.md.
enum class TestSection {Level, Music, Movies, Voice, Recomp, Others};
constexpr int test_section_count=6;
const char* const test_section_names[test_section_count]={"LEVEL","MUSIC","MOVIES","VOICE","RECOMP","OTHERS"};
struct TestSound {
    uint32_t id=0;int group=0,index=0;bool off=false,loop=false,positional=false,timed=false;
    int program=0,tone=0,rate=0,volume=0,range=0;double secs=0;std::string name;
    TestSection section=TestSection::Level;
    int first=0,end=0,channel=0;   // XA sectors [first, end) and channel (music, movies, voice)
    int bank=-1;                   // sound_test::disc_bank_sounds() index (other levels)
    int cue=-1;                    // OwnCue (recomp)
    bool song=false;               // streamer mode's song (recomp)
    int level=-1;                  // other levels: the bank's level; voice: the one level that plays it
    int caller=0;                  // voice: 0 the main code, 1 one level's code, 2 no caller found
    bool repeats=false;            // voice: may play again (flag bit 1)
    int note=64;                   // D19AI2: the entry's note (byte 2)
    uint64_t hash=0;               // D19AI2: the sample's bytes (level, others)
    uint32_t levels=0;             // D19AI2: the levels whose bank has this sound (bit n level n)
    const struct TestPitch* pitch=nullptr;   // D19AI2: how the code plays it, where traced
};
// Names only where the code that plays the sound is traced (groups 0-7 and
// 28 are the same in every level).
struct TestName {uint32_t id;const char* name;};
const TestName test_names[]={
    // (The menu font has no underscore: words are spaced.)
    {0x0001,"WALK RUN CLICK"},{0x2000,"FOOTSTEP 1"},{0x2001,"FOOTSTEP 2"},{0x2007,"DUKE THUD"},
    {0x2009,"DUKE PAIN"},{0x200a,"DUKE PAIN FALL"},{0x3003,"DUKE DIVE"},{0x7004,"ITEM PICKUP"},
    {0x7005,"ITEM PICKUP 2"},{0x7009,"DUKE DEATH"},{0x1c000,"DUKE HURT WATER"},
};
// D19AI2: the game's pitch. The voice setup (0x80068690) programs the SPU
// pitch register (0x800bb2cc) with (note + value) * 23, value the sound's
// signed pitch byte (object +0x3e): 0x40, what every call but 0x8006b73c
// stores, means value 4 plus a random 0-7 (0x80068738). Linear, not in
// semitones: 0x1000 plays 44100 Hz, so note 40 plays about 10.9 kHz and
// HOLY TERROR's choir (16003, note 7) 0xFD-0x104, as heard in the nave.
constexpr int pitch_default=0x40;
int test_spu_pitch(int note,int value) {
    if(value==pitch_default) return (note+4)*23+(int)(SDL_GetTicks()%8);
    return std::max(1,(note+value)*23);
}
double test_rate(int note,int value) {   // Hz, the default's spread averaged
    const double p=value==pitch_default ? (note+4)*23+3.5 : std::max(1,(note+value)*23);
    return p*44100.0/4096;
}
// D19AI2: the sounds the code plays at a pitch of its own through
// 0x8006b73c(id, position, volume, pitch), from a static pass over the
// executable and the 25 level overlays (call sites with a constant id;
// documentation/661-d19ai2-complete-sound-test.md). level -1: the main code
// (every level). lo..hi: the values; varies: the code draws one in the range
// each time (random or from the game's state), else lo is the commonest and
// hi another call's. also_default: the id is also played at the default
// pitch somewhere, which the page then keeps.
struct TestPitch {int level;uint32_t id;int lo,hi;bool varies,also_default;};
const TestPitch test_pitches[]={
    {-1,0x100f,-10,-10,false,true},{-1,0x1016,-18,-18,false,true},{-1,0x101e,-20,-23,false,false},
    {-1,0x6003,-15,-15,false,false},{-1,0x6004,-10,-10,false,false},{-1,0x6005,-15,-15,false,true},
    {-1,0x6009,15,15,false,false},{-1,0x600f,-8,-8,false,false},{-1,0x7002,-8,-8,false,true},
    {-1,0x7003,-8,-7,false,false},{-1,0xd009,-5,-5,false,false},{-1,0x15006,-10,-10,false,false},
    {-1,0x6001,-4,3,true,false},{-1,0x100c,-7,0,true,false},{-1,0x9004,51,60,true,false},
    {-1,0x2000,-4,3,true,true},{-1,0x2001,-4,3,true,true},
    {0,0x7008,10,10,false,true},{1,0xc001,-10,-10,false,false},{5,0x100b,12,12,false,true},
    {6,0x7001,-12,-12,false,false},{6,0x7008,5,5,false,true},{9,0x100b,12,12,false,true},
};
const TestPitch* test_pitch_of(int level,uint32_t id) {
    for(const TestPitch& p:test_pitches) if(p.id==id && p.level==level) return &p;
    for(const TestPitch& p:test_pitches) if(p.id==id && p.level<0) return &p;
    return nullptr;
}
// The value the page plays a sound at: the code's own where it has one
// and never plays the id at the default; a varying one drawn as the code does.
int test_value(const TestSound& t) {
    const TestPitch* p=t.pitch;
    if(!p || p->also_default) return pitch_default;
    if(!p->varies) return p->lo;
    return p->lo+(int)(SDL_GetTicks()%(uint64_t)(p->hi-p->lo+1));
}
int test_shown_value(const TestSound& t) {   // for the rate and length shown
    const TestPitch* p=t.pitch;
    if(!p || p->also_default) return pitch_default;
    return p->varies ? (p->lo+p->hi)/2 : p->lo;
}
std::vector<TestSound> test_sounds;
std::vector<int> test_view;    // test_sounds in the shown order; cursor indexes it
std::vector<int> test_items;   // rows: a test_view index, or -1 - group (a group heading)
int test_sort=0;               // 0 ID (with group headings), 1 NAME, 2 SECS
int test_section=0;            // D19AI1: TestSection shown
int test_request=-1;           // for the next tick: a test_sounds index to play, -2 stop
int test_playing=-1;           // test_sounds index, while its sound plays
uint32_t test_handle=0;        // the sound call's handle (object | session << 24)
uint64_t test_until=0;         // SDL ms its sample ends (0: loops until stopped)
uint64_t test_plays=0, test_stops=0;   // diagnostics
// The columns' places (draw_sound_test measures them once a page opening).
struct TestColumns {bool valid=false;int start,id,name,secs,vol,flags,end,bar;} test_cols;
const char* test_name(uint32_t id) {
    for(const TestName& n:test_names) if(n.id==id) return n.name;
    return "";
}
// The flags byte of a sample's first block with an end flag (0 if none).
uint8_t sample_end_flags(uint32_t start,uint32_t end) {
    for(uint32_t a=start;a+16<=end;a+=16) {
        uint8_t h[2]{};
        if(spu_ram_peek(a,h,2)!=2) return 0;
        if(h[1]&1) return h[1];
    }
    return 0;
}
std::string level_name(int n);
// D19AI1: the sections past the level's bank, read when the page opens.
// Music: the five table records at 0x800c26b8 (XA channel, start, end; LBA
// minus the disc base 0x800d7178, as concurrent_music.cpp plays them), file 1
// of MUSIC1.IDF; channels 6-8 of the file are digital silence. Every track
// loops (native and the second music bus go back to the start).
constexpr uint32_t music_table=0x800c26b8, voice_table=0x800c0dac, movie_table=0x800c6764, xa_base=0x800d7178;
constexpr int voice_lines=396, music_tracks=5, movie_clips=8;
const char* const movie_names[movie_clips]={"LOGO","GTLOGO","INTRO","VICTRY","RTOPEN","CREDIT","KILT","3DRLOGO"};
// Duke's lines 1-396 (0x8006cad8 -> 0x8003c000; the table at 0x800c0dac:
// flags, channel 0-7, start, end), each from the first sector of its DISM
// file. Who plays each, from note 560's static pass over the executable and
// every overlay: '*' the main code (or more than one level), 'A' + n only
// level n's overlay, '-' no caller found (132 lines; static, so a missed jump
// table could still reach one).
const char voice_callers[voice_lines+1]=
    "*A**A-A-*******A------******-*****************-*****--------***-**********B*B*BB********-*-*-*------**-D***-DDDD**DC*----------------**EEEEE***----*--*-F**--**--FF---*-*---GGGG*GGG**-**-A*-H--H-----***----**----*-*-----*-*---*-*--------***F**F******GG*****-****GG***H*****-****--*******JJJ----********************--*****-*-*-***********-***********-*--------********-*---*******-*****-*********--";
constexpr double xa_sector_secs=2016.0/37800;   // a 37.8 kHz stereo sector: 2016 frames
struct OwnCueRow {ttk::OwnCue cue;const char* name;};
const OwnCueRow own_cues[]={{ttk::OwnCue::NightVision,"NIGHT VISION"},{ttk::OwnCue::BioMask,"BIO MASK"},{ttk::OwnCue::Piano,"PIANO"},{ttk::OwnCue::Bell,"BELFRY BELL"}};
void test_read_sources() {
    const int base=(int)psx_mod_read_word(xa_base);
    for(int k=0;k<music_tracks;++k) {
        const uint32_t r=music_table+12u*k;
        TestSound t;t.section=TestSection::Music;t.group=0x100;t.index=k;t.id=(uint32_t)k+1;
        t.channel=(int)psx_mod_read_word(r);t.first=(int)psx_mod_read_word(r+4)+base;t.end=(int)psx_mod_read_word(r+8)+base;
        if(t.channel<1 || t.channel>8 || t.first<=base || t.end<=t.first) continue;
        t.name="TRACK "+std::to_string(k+1);t.loop=true;t.timed=true;t.rate=37800;
        t.secs=(t.end-t.first)/8*xa_sector_secs;
        test_sounds.push_back(t);
    }
    // The movies: (frames, start) at 0x800c6764; 15 frames a second at ten
    // sectors a frame, the sound on XA file 1 channel 1 (every clip, measured).
    for(int k=0;k<movie_clips;++k) {
        const int frames=(int)psx_mod_read_word(movie_table+8u*k), start=(int)psx_mod_read_word(movie_table+8u*k+4)+base;
        if(frames<=0 || frames>20000 || start<=base) continue;
        TestSound t;t.section=TestSection::Movies;t.group=0x200;t.index=k;t.id=(uint32_t)k+1;
        t.first=start;t.end=start+10*frames;t.channel=1;t.name=movie_names[k];t.timed=true;t.rate=37800;
        t.off=k==ttk::media::intro_clip && ttk::media::streamer_mode();   // D76: its sound is the licensed song
        t.secs=frames/15.0;t.range=frames;
        test_sounds.push_back(t);
    }
    std::vector<int> starts;
    for(int line=1;line<=voice_lines;++line) {
        const uint32_t r=voice_table+16u*line;
        const int s0=(int)psx_mod_read_word(r+8);
        if(s0>0 && std::find(starts.begin(),starts.end(),s0)==starts.end()) starts.push_back(s0);
    }
    std::sort(starts.begin(),starts.end());   // DISM01-50 lie in this order on the disc
    for(int line=1;line<=voice_lines;++line) {
        const uint32_t r=voice_table+16u*line;
        const uint32_t flags=psx_mod_read_word(r);
        const int ch=(int)psx_mod_read_word(r+4),s0=(int)psx_mod_read_word(r+8),e0=(int)psx_mod_read_word(r+12);
        if(s0<=0 || e0<=s0 || ch<0 || ch>7) continue;
        TestSound t;t.section=TestSection::Voice;t.index=line;t.id=(uint32_t)line;
        t.group=0x300+1+(int)(std::lower_bound(starts.begin(),starts.end(),s0)-starts.begin());
        t.channel=ch+1;t.first=s0+base;t.end=e0+base;t.timed=true;t.rate=37800;
        t.secs=(e0-s0)/8*xa_sector_secs;t.repeats=(flags&2)!=0;
        const char c=voice_callers[line-1];
        t.caller=c=='*' ? 0 : c=='-' ? 2 : 1;
        if(c>='A' && c<'A'+32) t.level=c-'A';
        t.name=t.caller==2 ? "NO CALLER FOUND" : t.caller==1 ? level_name(t.level) : "";
        test_sounds.push_back(t);
    }
    int n=0;
    for(const OwnCueRow& o:own_cues) {
        unsigned frames=0;
        if(!ttk::own_cue(o.cue,frames) || !frames) continue;
        TestSound t;t.section=TestSection::Recomp;t.group=0x400;t.index=n;t.id=(uint32_t)++n;
        t.cue=(int)o.cue;t.name=o.name;t.timed=true;t.rate=44100;t.secs=frames/44100.0;
        test_sounds.push_back(t);
    }
    if(const double secs=ttk::media::song_seconds();secs>0) {   // D76: a file of the game's, not built in
        TestSound t;t.section=TestSection::Recomp;t.group=0x400;t.index=n;t.id=(uint32_t)++n;
        t.song=true;t.name="STREAMER MODE SONG";t.timed=true;t.rate=44100;t.secs=secs;
        test_sounds.push_back(t);
    }
    // The other levels' banks, read once from the disc; D19AI2: every sound
    // (sample and note) the loaded bank does not play is listed, under the
    // first level that has it; the loaded bank's sounds learn their levels.
    const auto& bank=ttk::sound_test::disc_bank_sounds();
    const size_t level_end=test_sounds.size();
    for(TestSound& t:test_sounds) if(t.section==TestSection::Level && t.hash)
        for(const auto& d:bank) if(d.hash==t.hash && d.note==t.note) {t.levels=d.levels;break;}
    for(size_t b=0;b<bank.size();++b) {
        const auto& d=bank[b];
        bool loaded=false;
        for(size_t i=0;i<level_end && !loaded;++i) loaded=test_sounds[i].section==TestSection::Level && test_sounds[i].hash==d.hash && test_sounds[i].note==d.note;
        if(loaded) continue;
        TestSound t;t.section=TestSection::Others;t.group=0x500+d.level;t.index=(int)(d.id&0x7ff);t.id=d.id;
        t.bank=(int)b;t.level=d.level;t.name=test_name(d.id);t.note=d.note;t.hash=d.hash;t.levels=d.levels;
        t.pitch=test_pitch_of(d.level,d.id);
        const double rate=test_rate(d.note,test_shown_value(t));
        t.rate=(int)std::lround(rate);t.volume=d.volume;
        t.positional=d.positional;t.range=d.range;t.loop=d.loop;
        t.timed=t.rate>0;t.secs=t.timed ? (double)(d.blocks.size()/16)*28.0/rate : 0;
        test_sounds.push_back(t);
    }
}
void test_read() {
    test_sounds.clear();
    const uint32_t table=psx_mod_read_word(snd_banks);
    if(table<0x80010000u || table>=0x80200000u) return;
    for(int g=0;g<test_groups;++g) {
        const uint32_t count=psx_mod_read_word(table+0xc+8u*g), base=psx_mod_read_word(table+0x10+8u*g);
        if(!base || count>0x7ff || base<0x80010000u || base+16*count>0x80200000u) continue;
        for(uint32_t i=0;i<count;++i) {
            const uint32_t d=base+16*i;
            TestSound t;
            t.group=g;t.index=(int)i;t.id=(uint32_t)g<<12|i;
            t.off=(psx_mod_read_byte(d+4)&0x80)!=0;
            t.name=test_name(t.id);
            if(!t.off) {
                t.program=psx_mod_read_byte(d);t.tone=psx_mod_read_byte(d+1);
                t.note=psx_mod_read_byte(d+2);
                t.pitch=test_pitch_of(level(),t.id);   // D19AI2
                const double rate=test_rate(t.note,test_shown_value(t));
                t.rate=(int)std::lround(rate);
                t.volume=(int16_t)psx_mod_read_half(d+6);
                t.positional=psx_mod_read_byte(d+12)!=1;
                t.range=psx_mod_read_byte(d+13)|psx_mod_read_byte(d+14)<<8;
                const int k=t.program*16+t.tone;
                if(k+1<sample_count && t.rate>0) {
                    const uint32_t start=psx_mod_read_word(sample_starts+4u*k), end=psx_mod_read_word(sample_starts+4u*k+4);
                    if(start>=0x1000 && end>start && end<=0x80000 && end-start<=0x40000) {
                        t.timed=true;t.secs=(end-start)/16*28.0/rate;
                        t.loop=(sample_end_flags(start,end)&2)!=0;
                        std::vector<uint8_t> bytes(end-start);
                        if(spu_ram_peek(start,bytes.data(),(uint32_t)bytes.size())==bytes.size())
                            t.hash=ttk::sound_test::sample_hash(bytes.data(),bytes.size());
                    }
                }
            }
            test_sounds.push_back(t);
        }
    }
    test_read_sources();
}
bool test_headed() {   // D19AI1: sections of more than one group head their groups
    return test_section==(int)TestSection::Level || test_section==(int)TestSection::Voice || test_section==(int)TestSection::Others;
}
void test_rebuild() {
    test_view.clear();
    for(size_t i=0;i<test_sounds.size();++i) if((int)test_sounds[i].section==test_section) test_view.push_back((int)i);
    auto by_id=[](int a,int b) {
        const TestSound &x=test_sounds[a],&y=test_sounds[b];
        return x.group!=y.group ? x.group<y.group : x.id<y.id;
    };
    if(test_sort==0) std::stable_sort(test_view.begin(),test_view.end(),by_id);   // D19AI1: Duke's lines by file
    else if(test_sort==1) std::stable_sort(test_view.begin(),test_view.end(),[&](int a,int b) {
        const TestSound &x=test_sounds[a],&y=test_sounds[b];
        if(x.name.empty()!=y.name.empty()) return !x.name.empty();   // named ones first
        const int c=x.name.compare(y.name);
        return c ? c<0 : by_id(a,b);
    });
    else if(test_sort==2) std::stable_sort(test_view.begin(),test_view.end(),[&](int a,int b) {
        const double x=test_sounds[a].timed ? test_sounds[a].secs : -1, y=test_sounds[b].timed ? test_sounds[b].secs : -1;
        return x!=y ? x>y : by_id(a,b);
    });
    test_items.clear();
    int group=-1;
    for(size_t v=0;v<test_view.size();++v) {
        const int g=test_sounds[test_view[v]].group;
        if(test_sort==0 && test_headed() && g!=group) {test_items.push_back(-1-g);group=g;}
        test_items.push_back((int)v);
    }
}
int test_item_of(int v) {for(size_t i=0;i<test_items.size();++i) if(test_items[i]==v) return (int)i;return 0;}
int test_max_top() {return std::max(0,(int)test_items.size()-test_rows_visible);}
// The selection in view, with its group heading when that is just above.
void test_scroll() {
    const int c=test_item_of(cursor);
    if(c<top) top=c>0 && test_items[c-1]<0 ? c-1 : c;
    if(c>=top+test_rows_visible) top=c-test_rows_visible+1;
    top=std::clamp(top,0,test_max_top());
}
void test_stop() {if(test_handle || test_playing>=0 || ttk::sound_test::active()) test_request=-2;}
// D19AI1: another section (its first sound, sorted by ID).
void test_section_to(int s) {
    test_section=(s%test_section_count+test_section_count)%test_section_count;
    test_sort=0;test_cols.valid=false;test_rebuild();cursor=0;top=0;test_scroll();sound(1);
}
// D19AI1: the loaded bank's identity (the table's place and counts, the
// sample addresses). The title's vistas load other levels behind the page.
uint64_t test_bank_sig=0, test_bank_pending=0, test_bank_since=0, test_rereads=0;
uint64_t test_bank_signature() {
    uint64_t h=1469598103934665603ull;
    auto mixin=[&](uint32_t v) {for(int b=0;b<4;++b) {h^=(v>>(8*b))&0xff;h*=1099511628211ull;}};
    const uint32_t table=psx_mod_read_word(snd_banks);
    mixin(table);
    if(table>=0x80010000u && table<0x80200000u) for(int g=0;g<test_groups;++g) mixin(psx_mod_read_word(table+0xc+8u*g));
    for(int k=0;k<sample_count;++k) mixin(psx_mod_read_word(sample_starts+4u*k));
    return h;
}
// Each menu tick: the host voice decodes ahead and follows the sliders; off
// the page it is closed. A bank that changed and has held for half a second
// is read again (the selection and the playing sound kept by identity).
// D19AI1: opened from the title, the page fades the title's own sound (the
// vista level's voices) out over 400 ms and back in when it closes; the voices
// of the page's own LEVEL sound keep their level (spu_set_page_gain / keep).
constexpr int test_quiet_ms=400;
bool test_sound_live();
bool test_quiet=false;
uint32_t test_keep=0;   // the SPU voices the page's LEVEL sound keyed on
uint64_t test_keep_sets=0;
void test_quiet_tick() {
    const bool want=page==Page::SoundTest && psx_mod_read_half(game_mode)==0;
    if(want!=test_quiet) {test_quiet=want;spu_set_page_gain(want ? 0.0f : 1.0f,test_quiet_ms);}
    if(test_keep && (!want || !test_sound_live())) {test_keep=0;spu_set_page_keep(0);}
}
void test_host_tick() {
    test_quiet_tick();
    if(page!=Page::SoundTest) {ttk::sound_test::close();return;}
    ttk::sound_test::pump();
    const uint64_t sig=test_bank_signature();
    if(sig==test_bank_sig) {test_bank_pending=0;return;}
    if(sig!=test_bank_pending) {test_bank_pending=sig;test_bank_since=s_frame_count;return;}
    if(s_frame_count-test_bank_since<30) return;
    auto key=[](int i) {const TestSound& t=test_sounds[i];return std::make_tuple((int)t.section,t.group,t.id);};
    const bool had_cursor=!test_view.empty();
    const auto at=had_cursor ? key(test_view[cursor]) : std::make_tuple(-1,0,0u);
    const auto playing=test_playing>=0 ? key(test_playing) : std::make_tuple(-1,0,0u);
    test_read();test_cols.valid=false;test_rebuild();
    test_bank_sig=sig;test_bank_pending=0;++test_rereads;
    test_playing=-1;
    for(size_t i=0;i<test_sounds.size();++i) if(key((int)i)==playing) test_playing=(int)i;
    cursor=0;
    for(size_t v=0;v<test_view.size();++v) if(key(test_view[v])==at) cursor=(int)v;
    top=std::clamp(top,0,test_max_top());test_scroll();
}
void open_sound_test() {
    test_bank_sig=test_bank_signature();test_bank_pending=0;
    test_read();test_cols.valid=false;test_sort=0;test_section=0;test_rebuild();
    page=Page::SoundTest;cursor=0;top=0;test_playing=-1;test_request=-1;
    sound(0);
}
void test_back() {
    test_stop();
    page=Page::Options;screen=4;top=0;cursor=0;
    for(size_t i=0;i<screens[4].rows.size();++i) if(screens[4].rows[i].sound_test) cursor=(int)i;
    settings_scroll(screens[4]);
    sound(0);
}
void test_jump(int v) {
    if(test_view.empty()) return;
    v=std::clamp(v,0,(int)test_view.size()-1);
    if(v==cursor) return;
    cursor=v;test_scroll();sound(1);
}
// Left / Right: the group's first sound, then the group before; the next
// group. Sorted by NAME or SECS they page instead.
void test_group(int dir) {
    if(test_view.empty()) return;
    if(test_sort!=0 || !test_headed()) {test_jump(cursor+dir*test_rows_visible);return;}
    const int g=test_sounds[test_view[cursor]].group;
    int first=cursor;while(first>0 && test_sounds[test_view[first-1]].group==g) --first;
    int to=first;
    if(dir<0 && cursor==first) {to=first-1;while(to>0 && test_sounds[test_view[to-1]].group==test_sounds[test_view[first-1]].group) --to;}
    else if(dir>0) {to=cursor;while(to<(int)test_view.size() && test_sounds[test_view[to]].group==g) ++to;if(to>=(int)test_view.size()) to=cursor;}
    if(to<0) to=0;
    if(to==cursor) return;
    cursor=to;
    top=std::clamp(test_item_of(cursor)-1,0,test_max_top());   // the heading on the first row
    sound(1);
}
void test_play() {
    if(test_view.empty()) return;
    const int s=test_view[cursor];
    if(test_sounds[s].off) {sound(1);return;}   // switched off in this level: nothing to play
    test_request=s;
}
void test_sort_next(int to=-1) {
    if(test_view.empty()) return;
    const int s=test_view[cursor];
    test_sort=to>=0 ? to : (test_sort+1)%3;
    test_rebuild();
    for(size_t v=0;v<test_view.size();++v) if(test_view[v]==s) cursor=(int)v;
    top=0;test_scroll();sound(1);
}
// The sound the page started is still playing: its object is busy (+8) with
// our id (+0x5c), and a one-shot's sample has not run out.
bool test_sound_live() {
    if(test_playing>=0 && (test_sounds[test_playing].section!=TestSection::Level || !test_handle)) return ttk::sound_test::active();   // D19AI1: the host voice (D19AI2: a LEVEL sound at the code's pitch too)
    if(!test_handle || test_playing<0) return false;
    const uint32_t obj=0x80000000u|(test_handle&0xffffffu);
    if(obj<0x80010000u || obj>=0x80200000u) return false;
    if(!psx_mod_read_half(obj+8) || psx_mod_read_word(obj+0x5c)!=test_sounds[test_playing].id) return false;
    return !test_until || SDL_GetTicks()<test_until;
}
// At the tick (with a Guest): stop the page's sound, start the requested one.
// A page left any other way stops it too.
template<class G> void test_tick(G& g) {
    if(page!=Page::SoundTest && (test_handle || test_playing>=0 || ttk::sound_test::active())) test_request=-2;
    if(test_request==-1) return;
    ttk::sound_test::stop();   // D19AI1: the host voice (music, movies, lines, cues, other banks)
    if(test_handle) {
        const uint32_t obj=0x80000000u|(test_handle&0xffffffu);
        if(test_playing>=0 && obj>=0x80010000u && obj<0x80200000u && psx_mod_read_half(obj+8)
           && psx_mod_read_word(obj+0x5c)==test_sounds[test_playing].id) {g.call(fn_sound_stop,test_handle,0,0,0);++test_stops;}
        test_handle=0;
    }
    test_playing=-1;
    if(test_request>=0 && test_request<(int)test_sounds.size()) {
        const TestSound& t=test_sounds[test_request];
        namespace st=ttk::sound_test;
        bool host=false;
        switch(t.section) {
        case TestSection::Level: {
            // D19AI2: a sound the code plays only at a pitch of its own plays
            // through the host voice at that pitch, its sample read from SPU
            // RAM (the game's call would give the default).
            const int value=test_value(t);
            auto from_spu_ram=[&]() {
                const int k=t.program*16+t.tone;
                const uint32_t start=k+1<sample_count ? psx_mod_read_word(sample_starts+4u*k) : 0, end=k+1<sample_count ? psx_mod_read_word(sample_starts+4u*k+4) : 0;
                if(start>=0x1000 && end>start && end<=0x80000 && end-start<=0x40000) {
                    std::vector<uint8_t> bytes(end-start);
                    if(spu_ram_peek(start,bytes.data(),(uint32_t)bytes.size())==bytes.size())
                        host=st::play_adpcm(std::move(bytes),test_spu_pitch(t.note,value),t.volume);
                }
            };
            if(value!=pitch_default) {from_spu_ram();break;}
            SpuGlobalState before{};spu_get_global_state(&before);
            test_handle=g.call(fn_sound,t.id,0,0,0);
            // The game plays some sounds once at a time (HOLY TERROR's choir,
            // already looping in the nave): the call refuses, so the page
            // plays the same sample at the same pitch itself.
            if(!test_handle) {from_spu_ram();break;}
            SpuGlobalState after{};spu_get_global_state(&after);
            // The voice it keyed: the key-on latch (one voice a call), else
            // the voices that started.
            uint32_t keyed=after.kon_latch;
            if(!keyed || __builtin_popcount(keyed)>2) keyed=after.active_mask&~before.active_mask;
            test_keep=test_handle ? keyed : 0;spu_set_page_keep(test_keep);
            if(test_keep) ++test_keep_sets;
            break;
        }
        case TestSection::Music: host=st::play_xa(t.first,t.end,1,t.channel,true,st::Bus::Music);break;
        case TestSection::Movies: host=st::play_xa(t.first,t.end,1,t.channel,false,st::Bus::Movie);break;
        case TestSection::Voice: host=st::play_xa(t.first,t.end,1,t.channel,false,st::Bus::Speech);break;
        case TestSection::Recomp: {
            if(t.song) {host=st::play_song();break;}
            unsigned frames=0;const int16_t* pcm=ttk::own_cue((ttk::OwnCue)t.cue,frames);
            host=st::play_pcm(pcm,frames);break;
        }
        case TestSection::Others: {
            const auto& bank=st::disc_bank_sounds();
            if(t.bank>=0 && t.bank<(int)bank.size()) {
                host=st::play_adpcm(bank[t.bank].blocks,test_spu_pitch(t.note,test_value(t)),t.volume);   // at SOUND EFFECTS
            }
            break;
        }
        }
        if(host) {test_playing=test_request;++test_plays;test_until=0;}
        else if(test_handle) {
            test_playing=test_request;++test_plays;
            test_until=t.loop || !t.timed ? 0 : SDL_GetTicks()+(uint64_t)(t.secs*1000)+60;
        }
    }
    test_request=-1;
}
// ---- D19K: LOAD GAME from the savestate slots ----
struct SlotInfo {bool exists=false,compatible=false,named=false,complete=false;unsigned level=0;int64_t stamp=0;};
SlotInfo slot_info[SAVESTATE_SLOTS];
constexpr int load_rows_visible=9;
Page load_from=Page::Main;   // the list LOAD GAME was chosen on
uint32_t loading_from=0;     // psx_mod_savestate_loads() when the load was requested
std::string load_note;       // a refused or failed load
uint64_t stats_note_until=0; // the statistics page shows it until then (D19Z16)
bool loadable(int slot) {return slot_info[slot].exists && slot_info[slot].compatible;}
void read_slots() {
    for(int i=0;i<SAVESTATE_SLOTS;++i) {
        SlotInfo& s=slot_info[i];
        s=SlotInfo{};
        s.exists=savestate_slot_exists(i);
        if(!s.exists) continue;
        s.compatible=savestate_slot_compatible(i,nullptr,0);
        s.named=savestate_slot_level(i,s.level);
        s.complete=s.named && savestate_slot_complete(i); // D20B
        if(!savestate_slot_mtime(i,&s.stamp)) s.stamp=0;
    }
}
void load_scroll() {
    if(cursor<top) top=cursor;
    if(cursor>=top+load_rows_visible) top=cursor-load_rows_visible+1;
}
// The list opens on slot 1 (user, 2026-10-20).
void open_load(Page from) {
    load_from=from;read_slots();thumb_hide(); // a slot saved again since: its new picture
    page=Page::Load;cursor=0;top=0;load_note.clear();
}
void act_now(Act a);
void load_back() {
    thumb_hide();load_note.clear();
    if(direct_open) {act_now(Act::Resume);return;} // D20: F3 / F9 from play: back to play
    // On the title as LOAD's CANCEL returns there (state 6: idle time, level choice).
    open_list(load_from,Act::Load);
    if(load_from==Page::Main) title_enter=true;
    sound(0);
}
void load_move(int dir) {
    cursor=(cursor+dir+SAVESTATE_SLOTS)%SAVESTATE_SLOTS;
    load_scroll();load_note.clear();sound(1);
}
// The load itself is F7's: the framework restores the slot at its next safe
// point (never inside one of our guest calls) and the menu starts again from
// the loaded state (savestate_check).
void load_now() {
    if(savestate_request_load(cursor)) {
        loading=true;loading_from=psx_mod_savestate_loads();sound(0);
        // Resume policy is set from the successfully applied load generation.
        // A paused save that does not resume keeps its own picture for SAVE GAME.
        pause_thumb_ok=thumb_from_load=savestate_slot_picture(cursor,pause_thumb);
        return;
    }
    page=Page::Load;load_note="THIS SAVE COULD NOT BE LOADED";sound(1);
}

// ---- D08G10: LEVEL SELECT ----
// LOAD GAME's page with the levels down the side: each episode's heading, its
// levels in play order and its challenge stages (level_select.cpp's order; the
// hidden levels are not in it), the chosen one's picture on the right. In play
// the page opens on the level Duke is in. A choice in play asks GO TO X? (NO
// first) and travels as the console's level command does; on the title it asks
// the difficulty and starts a new game there.
int level_rows[40], level_row_count=0;   // a level's index, or -e for episode e's heading
Page levels_from=Page::Main;
int levels_last=-1;      // the level last chosen on the title, for the way back
int save_choice=1;       // SaveAsk and LevelAsk: 0 YES, 1 NO
int travel_to=-1;        // Final::PauseTravel / DeathTravel
bool level_row_ok(int r) {return r>=0 && r<level_row_count && level_rows[r]>=0;}
int levels_max_top() {return std::max(0,level_row_count-load_rows_visible);}
void levels_scroll() {
    // An episode's heading stays in view with its first level.
    const int first=cursor>0 && level_rows[cursor-1]<0 ? cursor-1 : cursor;
    if(first<top) top=first;
    if(cursor>=top+load_rows_visible) top=cursor-load_rows_visible+1;
    top=std::clamp(top,0,levels_max_top());
}
void levels_show(int n) {
    page=Page::Levels;cursor=1;top=0;
    for(int i=0;i<level_row_count;++i) if(level_rows[i]>=0 && level_rows[i]==n) cursor=i;
    levels_scroll();
}
void open_levels(Page from) {
    level_row_count=level_select_rows(level_rows,(int)std::size(level_rows));
    if(level_row_count<2) {level_row_count=0;sound(1);return;}   // the game's level order was not recognized
    levels_from=from;thumb_hide();
    levels_show(from==Page::Main ? levels_last : level());
    sound(0);
}
void levels_back() {
    thumb_hide();
    open_list(levels_from,Act::LevelSelect);
    if(levels_from==Page::Main) title_enter=true;   // as LOAD GAME's way back
    sound(0);
}
void levels_move(int dir) {
    int c=cursor;
    do c=(c+dir+level_row_count)%level_row_count; while(level_rows[c]<0);
    cursor=c;levels_scroll();sound(1);
}
void enter_difficulty();
void levels_confirm() {
    if(!level_row_ok(cursor)) return;
    if(levels_from!=Page::Main) {page=Page::LevelAsk;save_choice=1;sound(0);return;}
    levels_last=level_rows[cursor];
    psx_mod_write_half(players_choice,1);psx_mod_write_half(level_choice,(uint16_t)levels_last);
    difficulty_from=Page::Levels;enter_difficulty();thumb_hide();sound(1);
}
void level_go() {
    travel_to=level_rows[cursor];
    pending_final=levels_from==Page::Death ? Final::DeathTravel : Final::PauseTravel;
}

// ---- D19Q: SAVE GAME to the savestate slots ----
// The page is LOAD GAME's (its slots, thumbnail and details) with every slot
// open: an empty one saves at once, a used one asks OVERWRITE THIS SAVE? (NO
// first, as the other prompts that lose something). The save is F7's: the
// framework writes the paused game at its next safe point; the page then says
// SAVED or that it could not.
void open_save() {
    read_slots();thumb_hide();
    page=Page::Save;cursor=0;top=0;load_note.clear();
}
void save_now() {
    page=Page::Save;load_note.clear();
    vista_save_begin();
    if(savestate_request_save(cursor)) {saving=true;save_written=false;save_slot=cursor;sound(0);return;}
    vista_save_end();
    load_note="THE GAME COULD NOT BE SAVED";sound(1);
}
void save_done() {
    saving=false;read_slots();thumb_hide();page=Page::Save;
    vista_save_end();
    // D20: SAVE GAME opened from play (F2, or F6 with no slot yet) closes on a
    // save, as EDuke32's does.
    // The notice itself is ttk_savestate_notice's (D50F).
    if(save_written && direct_open) {load_note.clear();act_now(Act::Resume);return;}
    // D20B: from the statistics screen, back to it.
    // D50F: with the result under its list, as on SAVE GAME (no toast shows there).
    if(save_written) {
        char t[32];std::snprintf(t,sizeof t,"SAVED TO SLOT %02d",save_slot+1);load_note=t;sound(0);
        if(stats_open) {page=Page::Stats;cursor=1;stats_note_until=SDL_GetTicks()+3000;}
    }
    else {load_note="THE GAME COULD NOT BE SAVED";sound(1);}
}
void save_confirm() {
    if(!slot_info[cursor].exists) {save_now();return;}
    page=Page::SaveAsk;save_choice=1;load_note.clear();sound(0);
}

// ---- D20B: the statistics screen ----
// The original's choices once its prompts show: CONTINUE (Cross), and SAVE
// (Square) on the statistics page before the last level's ending; after a
// memory card save (page 2, a Vanilla state) CONTINUE only. SAVE is our SAVE
// GAME; CONTINUE is handed to the original at the next flip.
// D20F: a list, CONTINUE then SAVE GAME (cursor 0 / 1); V stays a shortcut.
bool stats_can_save() {return (vista_end==VistaEnd::Open || psx_mod_read_half(stats_page)==0) && level()<29;}
int stats_items() {return stats_can_save() ? 2 : 1;}
void stats_confirm() {if(stats_wait<=0) stats_continue=true;}
void vista_leave(VistaEnd how);
void stats_save() {
    if(stats_wait>0 || !stats_can_save()) return;
    // D20L (fourth playtest): SAVE GAME opens over the live vista, the level
    // end still held (it went to black and 4:3 in the statistics mode before).
    if(vista_end==VistaEnd::Open) {
        pause_thumb_ok=end_thumb_ok;
        if(end_thumb_ok) std::memcpy(pause_thumb,end_thumb,sizeof pause_thumb);
        open_save();sound(1);return;
    }
    open_save();sound(1);
}
void stats_choose() {if(cursor==1 && stats_can_save()) stats_save(); else stats_confirm();}
void stats_move(int dir) {
    if(stats_wait>0 || stats_items()<2) return;
    cursor=(cursor+dir+2)%2;sound(1);
}

// ---- D19S: Delete on a used slot of LOAD GAME or SAVE GAME ----
// DELETE SAVED GAME: and the slot's name, YES / NO with NO first. YES removes
// that slot's file, thumbnail and sidecar (never a card or another slot) and
// the list shows it EMPTY; a delete that fails leaves the slot as it was.
// Saves from another build can be deleted too (the only way to clear them).
Page delete_from=Page::Load;
int delete_choice=1;  // DeleteAsk: 0 YES, 1 NO
void delete_ask() {
    if((page!=Page::Load && page!=Page::Save) || !slot_info[cursor].exists) return;
    delete_from=page;page=Page::DeleteAsk;delete_choice=1;load_note.clear();sound(0);
}
void delete_now() {
    page=delete_from;
    char t[40];
    if(!savestate_busy() && savestate_slot_delete(cursor)) {std::snprintf(t,sizeof t,"DELETED SLOT %02d",cursor+1);sound(0);}
    else {std::snprintf(t,sizeof t,"SLOT %02d COULD NOT BE DELETED",cursor+1);sound(1);}
    read_slots();thumb_hide();load_note=t;
}

// ---- D20: quick save and quick load (EDuke32's F6 / F9) ----
// Duke is dead (player word 0 bit 1, health 0; see steroids.inc).
bool duke_dead() {return (psx_mod_read_word(player)&2) && (int16_t)psx_mod_read_half(player+0x32)<=0;}
// The notices once the framework has taken a quick save or load.
void quick_poll() {
    // savestate_busy: the result comes when the file is written (D50A writer).
    if(quick_saving && !savestate_busy()) {
        quick_saving=false;   // its notice came with the result (ttk_savestate_notice)
    }
    if(quick_loading && !savestate_pending()) {
        quick_loading=false;
        if(psx_mod_savestate_loads()==quick_loading_from) {
            resume_load=false;thumb_from_load=false;
        }
    }
    if(direct!=Page::Options && SDL_GetTicks()>direct_until) direct=Page::Options;
}
// The pause menu about to open goes to SAVE GAME or LOAD GAME.
QuickResult quick_open(Page p) {direct=p;direct_until=SDL_GetTicks()+1500;return QuickResult::Pause;}

void ask_cancel() {
    if(ask_from==Page::Keys) keys_return();
    else open_list(ask_from,ask_act);
    sound(1);
}
void open_credits();void credits_back();void credits_turn(int dir);void update_move(int dir);void update_change();void update_confirm();void update_back();void update_open(int view,int row);int update_rows();   // D19AQ (credits_page.inc); D24V
void act_now(Act a) {
    const bool death=page==Page::Death || (page==Page::Ask && ask_from==Page::Death);
    switch(a) {
    case Act::Resume: pending_final=Final::Resume;break;
    case Act::Restart: pending_final=death ? Final::DeathRestart : Final::PauseRestart;break;
    case Act::MainMenu: pending_final=Final::PauseMainMenu;break;
    case Act::Continue: pending_final=Final::DeathContinue;break;
    case Act::Quit: pending_final=Final::DeathQuit;break;
    case Act::RestoreKeys: restore_keys();break;
    case Act::QuitGame: {
        // The window's close event: the main loop's own shutdown (settings
        // were written on CONFIRM; run.py folds them in when the game exits).
        quitting=true;sound(0);
        SDL_Event quit{};quit.type=SDL_QUIT;
        SDL_PushEvent(&quit);
        break;
    }
    default: break;
    }
}
// The original's prompt for each choice: CONTINUE (REPLAY) is confirmed as
// the original asks (YES first); RESTART, MAIN MENU, QUIT and QUIT GAME
// start on NO. QUIT GAME?, QUIT TO MENU? and REALLY GIVE UP? have no text id: -1, -2, -4.
int ask_heading() {
    switch(ask_act) {
    case Act::Continue: return challenge() ? text_replay : text_continue;
    case Act::Restart: return text_restart;
    case Act::QuitGame: return -1;
    case Act::Quit: return challenge() ? -4 : -2; // D20L2: GIVE UP asks REALLY GIVE UP? (the original's REALLY QUIT? read as quitting the game)
    case Act::RestoreKeys: return -3;
    default: return text_quit;
    }
}
void list_confirm() {
    const Act a=list[cursor].act;
    return_item=a;
    switch(a) {
    case Act::Brief: page=Page::Brief;sound(0);break;
    case Act::Options: page=Page::Options;screen=-1;cursor=0;top=0;back_label=contexts[1].back_label;sound(0);break;
    case Act::Load: open_load(page);sound(0);break;
    case Act::LevelSelect: open_levels(page);break;   // D08G10
    case Act::Save: open_save();sound(0);break;
    case Act::Resume: act_now(a);break;
    // D42: continues are unlimited, so CONTINUE (and REPLAY LEVEL) act at
    // once; the original's CONFIRM CONTINUE asked whether to spend one.
    case Act::Continue: act_now(a);break;
    default: ask_from=page;ask_act=a;page=Page::Ask;cursor=1;sound(1);break;
    }
}

int title_command(Cmd cmd,unsigned seat,int arg);
void move(int dir) {
    if(title_page(page)) {
        // D19AJ: an arrow step on the title lists (main menu, DIFFICULTY, TWO
        // PLAYER) acts at once, as on every other page, with its sound: only
        // the original's cursor changes, which its tick reads. Queued behind
        // other keys (or before the move sound is learned) it waits for the
        // frontend tick as before (D19J).
        if(menu_click_known() && title_cmds.empty() && pending_state<0 && handoff==Handoff::None &&
           (page==Page::Main || page==Page::Difficulty || page==Page::TwoPlayer || page==Page::Episode || page==Page::Multi)) {
            const int s=title_command(dir<0 ? Cmd::Up : Cmd::Down,0,0);
            if(s>=0) sound(s);
            return;
        }
        title_cmds.push_back(dir<0 ? Cmd::Up : Cmd::Down);return;
    }
    if(page==Page::Load) {load_move(dir);return;}
    if(page==Page::LoadAsk) return;
    if(page==Page::Save) {load_move(dir);return;}
    if(page==Page::Levels) {levels_move(dir);return;} if(page==Page::Update) {update_move(dir);return;}   // D08G10; D24V
    if(page==Page::SaveAsk || page==Page::LevelAsk) {save_choice^=1;sound(1);return;}
    if(page==Page::DeleteAsk) {delete_choice^=1;sound(1);return;}
    if(page==Page::Keys) {if(!key_wait) keys_move(dir);return;}
    if(page==Page::SoundTest) {test_jump(cursor+dir);return;}   // D19AI
    if(page==Page::Stats) {stats_move(dir);return;}
    if(page==Page::Brief || page==Page::GameOver || page==Page::Credits) return;
    if(page!=Page::Options) {
        const int n=page==Page::Ask ? 2 : (int)list.size();
        if(n) cursor=(cursor+dir+n)%n;
        sound(1);
        return;
    }
    const int n=screen<0 ? option_rows() : (int)screens[screen].rows.size();
    cursor=(cursor+dir+n)%n;
    if(screen>=0) {
        while(screens[screen].rows[cursor].heading) cursor=(cursor+dir+n)%n;
        settings_scroll(screens[screen]);
    }
    sound(1);
}
int row_of(int s,const char* key) {
    for(size_t i=0;i<screens[s].rows.size();++i) if(screens[s].rows[i].key && !std::strcmp(screens[s].rows[i].key,key)) return (int)i;
    return -1;
}
void change(int dir,uint64_t held_ms) {
    if(title_page(page)) {title_cmds.push_back(dir<0 ? Cmd::Left : Cmd::Right);return;}
    if(page==Page::Credits) {credits_turn(dir);return;} if(page==Page::Update) {update_change();return;} if(page==Page::SoundTest) {test_group(dir);return;}   // D19AQ; D19AI: a group
    if(page!=Page::Options || screen<0) return;
    Row& r=screens[screen].rows[cursor];
    if(r.sound_test || r.customize) return;   // D19AI, D19Z14: no value to change
    int& v=draft[screen][cursor];
    const int before=v;
    if(r.slider) {
        v=std::clamp(v+dir*r.step*(held_ms>1200?5:1),r.lo,r.hi);
        if(!std::strcmp(r.key,"camera_distance") && v>0 && v<768)v=dir>0?768:0;
    }
    else {const int n=(int)r.choices.size();v=(v+dir+n)%n;}
    // D19Z14: JUMP is on CONTROL SCHEME's page, so the scheme's JUMP
    // (scheme_aim_defaults) shows at once and can be changed before CONFIRM.
    if(r.key && !std::strcmp(r.key,"scheme") && v!=before) {
        const int jump=row_of(screen,"jump");
        if(jump>=0) draft[screen][jump]=v==committed[screen][cursor] ? committed[screen][jump] :
            choice_from_env(screens[screen].rows[jump],!std::strcmp(r.choices[v].env,"legacy") ? "assisted" : "manual");
    }
    if(v!=before) sound(1);
    if(v!=before && r.key && !std::strcmp(r.key,"vibration")) rumble_preview(v);   // D09C
}
// D19G: rows that apply when confirmed. D19G1: FRAME RATE wherever replay
// presentation can run (OpenGL), from any launch rate.
bool row_live(const Row& r) {
    if(!r.live) return false;
    if(r.key && !std::strcmp(r.key,"frame_rate")) return frame_rate_live();
    return true;
}
// A confirmed value, now. Settings read through ttk_live_env() take the new
// value; view, shoulder, distance and the display go to their owners.
void apply_live(const Row& r,int v) {
    const char* value;
    if(r.slider) {char t[32];std::snprintf(t,sizeof t,"%.2f",v*r.scale);value=intern(t);}
    else value=r.choices[v].env;
    const std::string key=r.key;
    if(r.section==Section::Sound) {
        for(int i=0;i<5;++i) if(key==screens[4].rows[i].key) {
            sound_want[i]=v;
            if(i==0) sound_master_pending=true;
        }
        return;
    }
    if(r.section==Section::Game) {
        // D19N: the original's own values, as its GAME SETTINGS CONFIRM leaves them.
        const uint16_t w=psx_mod_read_half(settings_word);
        if(key=="gore") psx_mod_write_half(settings_word,(uint16_t)((w&~gore_bits)|((v&3)<<1)));
        return;
    }
    if(key=="frame_rate" && !frame_rate_set(value)) return;
    if(key=="fps") {fps_seen=!std::strcmp(value,"1");psx_mod_set_fps_display(fps_seen);return;}
    if(key=="vsync") psx_mod_request_vsync(!std::strcmp(value,"off") ? 0 : !std::strcmp(value,"adaptive") ? -1 : 1);
    if(key=="power_saver") ttk::power_saver_set(!std::strcmp(value,"on"));
    if(key=="world_renderer" && !world_renderer_request(!std::strcmp(value,"classic"))) return;
    // Until a change ttk_live_env() is plain getenv (an unset variable stays unset).
    if(r.env) ttk_live_env_set(r.env,value);
    if(key=="status_bars") {
        const uint16_t w=psx_mod_read_half(settings_word);
        psx_mod_write_half(settings_word,!std::strcmp(value,"hidden") ? w&~status_bars_bit : w|status_bars_bit);
    }
    else if(key=="crosshair") ttk_aim_reset_crosshair_override();
    else if(key=="view") input_set_view(!std::strcmp(value,"first"));
    else if(key=="shoulder") input_set_shoulder(input_shoulder_value(value));
    else if(key=="first_person_fov") first_person_set_fov(std::atof(value));
    else if(key=="camera_distance") camera_set_distance(std::atof(value));
    else if(key=="display") psx_mod_request_fullscreen_mode(!std::strcmp(value,"exclusive") ? 2 : !std::strcmp(value,"borderless") ? 1 : 0);
    else if(key=="widescreen") {
        unsigned num=4,den=3;
        if(!std::strcmp(value,"auto")) psx_mod_request_display_aspect(21,9,1);
        else {if(std::strcmp(value,"off")) std::sscanf(value,"%u:%u",&num,&den);psx_mod_request_display_aspect(num,den,0);}
    }
}
// P, H and Alt + wheel change view, shoulder and distance in game: the
// MODERNIZED screen opens on what is live now.
void refresh_from_game(int s) {
    if(s==4) {
        committed[s][0]=host_volume_get();
        for(int i=1;i<4;++i) committed[s][i]=std::clamp<int>((psx_mod_read_word(0x800c39dcu+4*i)*100u+8191u)/16383u,0,100);
        committed[s][4]=psx_mod_read_word(0x800c39ec)&1;
        return;
    }
    auto set=[&](const char* key,const char* value) {
        const int i=row_of(s,key);
        if(i>=0) committed[s][i]=choice_from_env(screens[s].rows[i],value);
    };
    // D19N: GORE and STATUS BARS as the game has them now (a memory card may
    // have loaded others).
    const uint16_t w=psx_mod_read_half(settings_word);
    for(size_t i=0;i<screens[s].rows.size();++i) {
        const Row& r=screens[s].rows[i];
        if(r.section!=Section::Game) continue;
        const std::string key=r.key;
        if(key=="gore") committed[s][i]=std::min((w&gore_bits)>>1,2);
    }
    set("status_bars",ttk_live_env("DNTTK_STATUS_BARS"));
    set("fps",psx_mod_fps_display() ? "1" : "0");
    set("view",input_first_person() ? "first" : "third");
    set("shoulder",input_shoulder_name(input_shoulder()));
    const int distance_row=row_of(s,"camera_distance");
    if(distance_row>=0) committed[s][distance_row]=(int)std::round(camera_distance_setting());
}
void open_screen(int s) {
    refresh_from_game(s);
    screen=s;cursor=first_row(screens[s]);top=0;
    // D19AG: KEY BINDINGS picks the device used last.
    for(size_t i=0;i<screens[s].rows.size();++i)
        if(screens[s].rows[i].link && !screens[s].rows[i].sound_test && !screens[s].rows[i].customize) committed[s][i]=input_prompt_device()==PromptDevice::Keyboard ? 0 : 1;
    draft[s]=committed[s];sound(0);
}
// Apply once on a confirmed scheme transition, never on load or every frame:
// subsequent manual aiming choices belong to the player. D08Z10 (user,
// 2026-11-13: modern controls use manual jumping): MODERN also sets
// JUMP MANUAL, LEGACY sets JUMP ASSISTED. keep: the rows confirmed by hand
// together with it (D19Z14). The aim rows are each scheme's own: left holds
// them as they were under the scheme before, and a scheme used before gets its
// own back; the defaults are for the first visit.
using AimRows=std::array<std::string,3>;
AimRows aim_rows() {
    AimRows out;
    for(size_t s=0;s<screens.size();++s) for(int k=0;k<3;++k) {
        const int i=row_of((int)s,aim_keys[k]);
        if(i>=0) out[k]=screens[s].rows[i].choices[committed[s][i]].env;
    }
    return out;
}
void scheme_aim_defaults(bool legacy,const AimRows& left,const std::vector<std::string>& keep={}) {
    for(int k=0;k<3;++k) scheme_aim[std::string(legacy ? "modern." : "legacy.")+aim_keys[k]]=left[k];
    for(size_t s=0;s<screens.size();++s) for(size_t i=0;i<screens[s].rows.size();++i) {
        Row& r=screens[s].rows[i];
        if(!r.key)continue;
        const std::string key=r.key;
        const char* value=key=="aim_assist" ? (legacy?"original-lock":"hitscan") :
            key=="red_dot" ? (legacy?"1":"0") : key=="crosshair" ? (legacy?"0":"1") :
            key=="jump" ? (legacy?"assisted":"manual") : nullptr;
        const auto kept=scheme_aim.find((legacy ? "legacy." : "modern.")+key);
        if(kept!=scheme_aim.end()) value=intern(kept->second.c_str());
        if(!value || std::find(keep.begin(),keep.end(),key)!=keep.end())continue;
        const int v=choice_from_env(r,value);
        committed[s][i]=draft[s][i]=v;
        apply_live(r,v);
    }
}
// D23P2: GRAPHICS. The rows a grade sets (player_profiles.GRAPHICS_PRESETS,
// kept in step by test_graphics_presets), and AUTO's grade from the launcher.
struct GradeRow {const char* key; const char* value[4];};
const char* const grade_names[4]={"simple","balanced","pretty","ultra"};
const GradeRow grade_rows[]={
    {"internal_scale",{"2","2","3","4"}},
    {"dynamic_lights",{"off","on","relit","relit"}},
    {"shadow_edges",{"simple","simple","smooth","smooth"}},
    {"draw_distance",{"original","extended","extended","extended"}},
};
bool grade_key(const char* key) {
    for(const auto& g:grade_rows) if(key && !std::strcmp(key,g.key)) return true;
    return false;
}
// Sets every row a grade owns, on every screen, live where the row is.
void graphics_grade(const char* grade) {
    if(grade && !std::strcmp(grade,"auto")) grade=std::getenv("DNTTK_GRAPHICS_AUTO");
    int k=-1;
    for(int i=0;i<4;++i) if(grade && !std::strcmp(grade,grade_names[i])) k=i;
    if(k<0) return;
    for(size_t s=0;s<screens.size();++s) for(size_t i=0;i<screens[s].rows.size();++i) {
        Row& r=screens[s].rows[i];
        for(const auto& g:grade_rows) if(r.key && !std::strcmp(r.key,g.key)) {
            const int v=choice_from_env(r,g.value[k]);
            if(committed[s][i]==v) continue;
            committed[s][i]=draft[s][i]=v;
            if(row_live(r)) apply_live(r,v);
        }
    }
}
// A row a grade owns, changed by hand: GRAPHICS becomes CUSTOM.
void graphics_custom() {
    for(size_t s=0;s<screens.size();++s) {
        const int g=row_of((int)s,"graphics");
        if(g<0) continue;
        Row& r=screens[s].rows[g];
        const int v=choice_from_env(r,"custom");
        committed[s][g]=draft[s][g]=v;
        apply_live(r,v);
    }
}
// D19Z14: PLAY STYLE. The rows a style sets, all on CUSTOMIZE STYLE
// (player_profiles.PLAY_STYLES, kept in step by test_play_style). CLASSIC is
// the original motion with the original controls: to leave the controls out of
// it, make every value of "scheme" the same here and there. SOURCE (D08AK3) is
// MODERN with its own ground and jumps, and GRAB that climbs by itself.
constexpr int style_count=3;
struct StyleRow {const char* key; const char* value[style_count];};
const char* const style_names[style_count]={"modern","source","classic"};
const StyleRow style_rows[]={
    {"scheme",{"modern","modern","legacy"}},
    {"ground",{"original","source","original"}},
    {"walk",{"brisk","source","original"}},
    {"jump_look",{"original","source","original"}},
    {"jump",{"manual","manual","assisted"}},
    {"standing_jump",{"original","original","original"}},
    {"jump_weight",{"original","source","original"}},
    {"jump_momentum",{"original","keep","original"}},
    {"air_push",{"strong","strong","original"}},
    {"high_ledges",{"auto","auto","original"}},
    {"jump_walls",{"slide","slide","original"}},
    {"wall_backflip",{"modern","modern","original"}},
    {"grab",{"hold","climb","hold"}},
    {"grab_reach",{"long","long","original"}},
    {"mantle",{"calm","calm","original"}},
    {"shimmy",{"fluid","fluid","original"}},
    {"ladder_climbing",{"modern","modern","classic"}},
    {"jetpack",{"eduke32","eduke32","classic"}},
    {"jetpack_fall",{"steer","steer","drop"}},
    {"swimming",{"modern","modern","original"}},
    {"breath_restore",{"instant","instant","classic"}},
    {"crouch",{"modern","modern","original"}},
};
bool style_key(const std::string& key) {
    for(const auto& r:style_rows) if(key==r.key) return true;
    return false;
}
const char* style_value(const char* key) {
    const int i=row_of(style_screen,key);
    return screens[style_screen].rows[i].choices[committed[style_screen][i]].env;
}
// One row's confirmed value, live. True when it changed.
bool set_row(int s,const char* key,const char* value) {
    const int i=row_of(s,key);
    Row& r=screens[s].rows[i];
    const int v=choice_from_env(r,value);
    if(committed[s][i]==v) return false;
    committed[s][i]=draft[s][i]=v;
    apply_live(r,v);
    return true;
}
void style_mix_keep() {for(const auto& r:style_rows) style_mix[r.key]=style_value(r.key);}
// Sets every row of the style; CUSTOM brings the last mix back (without one,
// the rows stay and become it). True when CONTROL SCHEME changed: the caller
// refreshes the replay workers.
bool play_style_apply(const std::string& style,const AimRows& left,const std::vector<std::string>& keep={}) {
    int k=-1;
    for(int i=0;i<style_count;++i) if(style==style_names[i]) k=i;
    auto want=[&](const StyleRow& r)->const char* {
        if(k>=0) return r.value[k];
        const auto m=style_mix.find(r.key);
        return m==style_mix.end() ? style_value(r.key) : intern(m->second.c_str());
    };
    // The scheme first: its own JUMP gives way to the style's.
    const bool scheme=set_row(style_screen,"scheme",want(style_rows[0]));
    if(scheme) scheme_aim_defaults(!std::strcmp(style_value("scheme"),"legacy"),left,keep);
    for(const auto& r:style_rows) set_row(style_screen,r.key,want(r));
    if(k<0) style_mix_keep();
    return scheme;
}
// A style's row changed by hand: the style those rows now are, or CUSTOM,
// kept as the mix.
void play_style_match() {
    const char* style="custom";
    for(int k=0;k<style_count;++k) {
        bool all=true;
        for(const auto& r:style_rows) all=all && !std::strcmp(style_value(r.key),r.value[k]);
        if(all) {style=style_names[k];break;}
    }
    if(!std::strcmp(style,"custom")) style_mix_keep();
    set_row(gameplay_screen,"play_style",style);
}
void leave_screen(bool keep) {
    const int s=screen;
    // D19Z14: a new PLAY STYLE, or a style's row changed by hand. Rows of this
    // page confirmed with it win over CONTROL SCHEME's own defaults.
    const int style=row_of(s,"play_style");
    const bool style_changed=keep && style>=0 && draft[s][style]!=committed[s][style];
    bool style_row_changed=false;
    std::vector<std::string> by_hand;
    const AimRows aim_before=aim_rows();
    if(s==style_screen) by_hand.push_back("jump");   // shown on the page as confirmed
    for(size_t i=0;i<screens[s].rows.size();++i) if(screens[s].rows[i].key && draft[s][i]!=committed[s][i]) {
        by_hand.push_back(screens[s].rows[i].key);
        if(style_key(by_hand.back())) style_row_changed=true;
    }
    // D23P2: a new GRAPHICS grade, or a grade's row changed by hand.
    const int graphics=row_of(s,"graphics");
    const bool graphics_changed=keep && graphics>=0 && draft[s][graphics]!=committed[s][graphics];
    bool grade_row_changed=false;
    if(keep) for(size_t i=0;i<screens[s].rows.size();++i)
        if(grade_key(screens[s].rows[i].key) && draft[s][i]!=committed[s][i]) grade_row_changed=true;
    const int scheme=row_of(s,"scheme");
    const bool scheme_changed=scheme>=0 && draft[s][scheme]!=committed[s][scheme];
    const int red_dot=row_of(s,"red_dot");
    const bool marker_changed=red_dot>=0 && draft[s][red_dot]!=committed[s][red_dot];
    // D41S: model shadows and glows are drawn by the replay workers, which
    // read these rows (and LIVE SHADOWS, their condition) from their own copy.
    // LIGHTING too (user report 2026-11-14: at FRAME RATE 120 a LIGHTING
    // change was saved but showed only after a relaunch: every picture there
    // is a worker's redraw).
    bool worker_row_changed=false;
    // D17P1: DRAW DISTANCE too (the workers also get it with each job, D53E).
    for(const char* k:{"model_shadows","glows","shadow_edges","dynamic_lights","draw_distance"}) {
        const int i=row_of(s,k);
        if(keep && i>=0 && draft[s][i]!=committed[s][i]) worker_row_changed=true;
    }
    if(keep && (draft[s]!=committed[s] || s==4)) {
        for(size_t i=0;i<screens[s].rows.size();++i) {
            const Row& r=screens[s].rows[i];
            if((draft[s][i]!=committed[s][i] || s==4) && !r.link && !r.heading && row_live(r)) apply_live(r,draft[s][i]);
        }
        committed[s]=draft[s];
        if(graphics_changed) graphics_grade(screens[s].rows[graphics].choices[committed[s][graphics]].env);
        else if(grade_row_changed) graphics_custom();
        if(scheme_changed) scheme_aim_defaults(!std::strcmp(screens[s].rows[scheme].choices[committed[s][scheme]].env,"legacy"),aim_before,by_hand);
        bool style_scheme=false;
        if(style_changed) style_scheme=play_style_apply(screens[s].rows[style].choices[committed[s][style]].env,aim_before,by_hand);
        else if(style_row_changed) play_style_match();
        // Replay workers are forked processes: inherit the completed preset,
        // including live marker visibility, before rendering resumed gameplay.
        if(scheme_changed || style_scheme || marker_changed || worker_row_changed) psx_mod_replay_workers_refresh();
        write_settings();
    }
    draft[s]=committed[s];
    screen=-1;cursor=0;top=0;sound(0);
    for(int i=0;i<option_rows();++i) if(options_items[i].screen==s) cursor=i;
    if(s==style_screen) {   // D19Z14: back to GAMEPLAY, on the row that opened it
        open_screen(gameplay_screen);
        for(size_t i=0;i<screens[screen].rows.size();++i) if(screens[screen].rows[i].customize) cursor=(int)i;
        settings_scroll(screens[screen]);
    }
}
void defaults() {
    if(page==Page::Stats) {stats_save();return;} // D20B: Square is SAVE
    if(page==Page::Keys) {if(!key_wait) keys_ask_default();return;}
    if(page==Page::SoundTest) {test_stop();return;}   // D19AI: Square / V is STOP
    if(page!=Page::Options || screen<0) return;
    for(size_t i=0;i<screens[screen].rows.size();++i) draft[screen][i]=screens[screen].rows[i].def;
    sound(0);
}
void confirm() {
    switch(page) {
    case Page::Pause: case Page::Death: list_confirm();return;
    case Page::Brief: return;
    case Page::Ask:
        if(cursor==0) act_now(ask_act);
        else ask_cancel();
        return;
    case Page::Keys:
        if(key_wait) return;
        // D19AG: the sticks' rows are shown, not changed.
        if(keys_pad && input_pad_fixed(Action(key_rows[cursor].action))) {
            const Action a=Action(key_rows[cursor].action);
            key_note=a==move_forward || a==move_back || a==move_left || a==move_right ? "THE LEFT STICK MOVES. IT CANNOT BE CHANGED" : "THE RIGHT STICK LOOKS. IT CANNOT BE CHANGED";
            sound(1);return;
        }
        key_wait=true;key_note.clear();input_capture_key(true);
        if(keys_pad) input_capture_pad(true);
        sound(0);return;
    case Page::SoundTest: test_play();return;   // D19AI: play (again)
    case Page::Load: if(loadable(cursor)) {page=Page::LoadAsk;load_note.clear();sound(0);} return;
    case Page::LoadAsk: load_now();return;
    case Page::Stats: stats_choose();return;
    case Page::GameOver: if(over_wait<=over_early) over_continue=true;return; // D19Z12; D18F: early
    case Page::Save: save_confirm();return;
    case Page::SaveAsk: if(save_choice==0) save_now(); else {page=Page::Save;sound(1);} return;
    case Page::Credits: return; case Page::Update: update_confirm();return; case Page::Levels: levels_confirm();return;   // D19AQ; D08G10
    case Page::LevelAsk: if(save_choice==0) level_go(); else {page=Page::Levels;sound(1);} return;
    case Page::DeleteAsk: if(delete_choice==0) delete_now(); else {page=delete_from;sound(1);} return;
    case Page::Options: break;
    default: title_cmds.push_back(Cmd::Confirm);return; // D19J: the title pages
    }
    if(screen>=0 && screens[screen].rows[cursor].sound_test) {open_sound_test();return;}   // D19AI
    if(screen>=0 && screens[screen].rows[cursor].customize) {   // D19Z14: this page confirmed, so the rows are its style's
        leave_screen(true);open_screen(style_screen);return;
    }
    if(screen>=0 && screens[screen].rows[cursor].link) {open_keys(draft[screen][cursor]==1);return;}
    if(screen>=0) {leave_screen(true);return;}
    const Item& it=options_items[cursor];if(it.screen==-2) {update_open(1,0);sound(0);return;}   // D24V
    if(it.guest_sub>=0) {pending_cursor=cursor;pending_sub=it.guest_sub;sound(0);}
    else open_screen(it.screen);
}
void back(uint16_t mode) {
    switch(page) {
    case Page::Pause: act_now(Act::Resume);return;  // Escape resumes, as the original's Start
    case Page::Death:                                // D42: back to the death scene
        if(death_state) pending_final=Final::DeathScene;
        return;
    case Page::Brief: open_list(Page::Pause,Act::Brief);sound(0);return;
    case Page::Ask: ask_cancel();return;
    case Page::Keys: keys_back();return;
    case Page::SoundTest: test_back();return;   // D19AI: SOUND, on the SOUND TEST row
    case Page::Load: load_back();return;
    case Page::LoadAsk: page=Page::Load;sound(1);return;
    case Page::Stats: return; // as the original: only CONTINUE leaves
    case Page::GameOver: if(over_wait<=over_early) over_continue=true;return; // D18F: Escape leaves the card too
    case Page::Save:
        thumb_hide();load_note.clear();
        if(stats_open) {page=Page::Stats;cursor=1;sound(0);return;} // D20B; D20F: on SAVE GAME
        if(direct_open) {act_now(Act::Resume);return;} // D20: F2 / F6 from play: back to play
        open_list(Page::Pause,Act::Save);sound(0);return;
    case Page::SaveAsk: page=Page::Save;sound(1);return;
    case Page::Credits: credits_back();return; case Page::Update: update_back();return; case Page::Levels: levels_back();return;   // D19AQ; D08G10
    case Page::LevelAsk: page=Page::Levels;sound(1);return;
    case Page::DeleteAsk: page=delete_from;sound(1);return;
    case Page::Options: break;
    default: title_cmds.push_back(Cmd::Back);return; // D19J: the title pages
    }
    if(screen>=0) {leave_screen(false);return;}
    // In gameplay OPTIONS goes back to our pause list (the original's 12 would
    // draw its own pause menu for a frame first).
    if(mode==1) {open_list(Page::Pause,Act::Options);sound(0);return;}
    // D19J: on the title to our main menu, OPTIONS highlighted (the original's
    // 10 is a tick with no menu, then state 6). The OPTIONS cursor resets.
    open_list(Page::Main,Act::Options);title_enter=true;
    pending_cursor=0;pending_sub=title_sub;sound(0);
}

// ---- D19Z: the mouse pointer ----
// Every page records, as it draws, where its rows, values, sliders, scroll
// bars, prompts and buttons are (menu units, the text call's own space); the
// pointer is mapped into that space through the presented picture: the 4:3
// menu area of its height, centered, as the LOAD GAME image is placed
// (gpu_gl_renderer / host_osd). Hover selects as the arrow keys do (only after
// real travel, pc_input); a press starts a slider or scroll drag; a release
// over the hotspot it was pressed on acts, on the page it was pressed on, so a
// click never acts on the page it opens and a held button never reaches play.
enum class Hot {Row, Slider, Prompt, ScrollUp, ScrollDown, ScrollBar, Delete, Device, Column};
// Column (D19AI): a SOUND TEST column heading, index the sort it picks.
// Device (D19AG): index the KEY BINDINGS row, a 0 keyboard / 1 gamepad.
// Slider: index the row, c track start, d its texels, e the units' scale (0x800d22a4).
// ScrollBar: a / b groove top / bottom, c visible, d count, e first. Prompt: index the icon.
struct Hotspot {Hot kind;int x0,y0,x1,y1,index;int a=0,b=0,c=0,d=0,e=0;};
struct HotLayout {Page page=Page::Options;int screen=-2,top=0;bool key_wait=false;int x0=0,y0=0,w=0,h=0;bool valid=false;};
std::vector<Hotspot> hot_next, hot_shown;
HotLayout layout_shown;
bool hot_drawing=false;
void hot_add(Hot kind,int x0,int y0,int x1,int y1,int index,int a=0,int b=0,int c=0,int d=0,int e=0) {
    if(hot_drawing && x1>x0 && y1>y0) hot_next.push_back({kind,x0,y0,x1,y1,index,a,b,c,d,e});
}
bool pointer_trace() {static const bool v=std::getenv("DNTTK_POINTER_TRACE")!=nullptr;return v;}
void hot_begin() {hot_next.clear();hot_drawing=true;}
void hot_end(int x0,int y0,int w,int h) {
    hot_drawing=false;
    const HotLayout l{page,screen,top,key_wait,x0,y0,w,h,true};
    if(pointer_trace()) {
        bool same=l.page==layout_shown.page && l.screen==layout_shown.screen && l.top==layout_shown.top && l.key_wait==layout_shown.key_wait && hot_next.size()==hot_shown.size();
        for(size_t i=0;same && i<hot_next.size();++i) {const Hotspot& a=hot_next[i],&b=hot_shown[i];same=a.kind==b.kind && a.index==b.index && a.x0==b.x0 && a.y0==b.y0 && a.x1==b.x1 && a.y1==b.y1;}
        if(!same) {
            int px=0,py=0,pw=0,ph=0,dw=0,dh=0;host_osd_picture(&px,&py,&pw,&ph,&dw,&dh);
            std::fprintf(stderr,"[TTK pointer] layout page %d screen %d top %d wait %d geo %d %d %d %d pic %d %d %d %d %d %d:",(int)page,screen,top,key_wait?1:0,x0,y0,w,h,px,py,pw,ph,dw,dh);
            for(const Hotspot& a:hot_next) std::fprintf(stderr," %d/%d[%d,%d,%d,%d]",(int)a.kind,a.index,a.x0,a.y0,a.x1,a.y1);
            std::fprintf(stderr,"\n");
        }
    }
    hot_shown.swap(hot_next);layout_shown=l;
}
bool layout_current() {
    return layout_shown.valid && layout_shown.page==page && layout_shown.screen==screen && layout_shown.top==top && layout_shown.key_wait==key_wait;
}
// Window fractions to menu units.
bool pointer_units(float fx,float fy,int& mx,int& my) {
    int px,py,pw,ph,dw,dh;
    if(!layout_shown.valid || layout_shown.w<=0 || layout_shown.h<=0 || !host_osd_picture(&px,&py,&pw,&ph,&dw,&dh)) return false;
    const double X=fx*dw, Y=fy*dh, aw=ph*4.0/3.0, ax=px+(pw-aw)/2.0;
    mx=(int)std::floor(layout_shown.x0+(X-ax)*layout_shown.w/aw);
    my=(int)std::floor(layout_shown.y0+(Y-py)*layout_shown.h/ph);
    return true;
}
const Hotspot* hot_at(int mx,int my) {
    for(size_t i=hot_shown.size();i-->0;) {
        const Hotspot& h=hot_shown[i];
        if(mx>=h.x0 && mx<h.x1 && my>=h.y0 && my<h.y1) return &h;
    }
    return nullptr;
}
struct PointerPress {bool on=false,drag=false;Hotspot hot{};Page page=Page::Options;int screen=-1,grab=0;};
PointerPress ptr_press;
bool pointer_active=false;    // the mouse is in use: DELETE shows, prompts light under it
int hover_kind=-1, hover_index=-1, hover_device=-1; // D19AG: the KEY BINDINGS icon under the pointer
Repeat rep_arrow;
uint64_t pointer_acts=0, pointer_hovers=0; // diagnostics (game_menu json)
uint64_t menu_sounds[2]={0,0}; // D19Z10 diagnostics: menu sounds 0 (confirm/back) and 1 (move) played
uint32_t counted_sound(uint32_t s) {if(s<2) ++menu_sounds[s];return s;}
void pointer_forget() {ptr_press=PointerPress{};rep_arrow=Repeat{};hover_kind=hover_index=hover_device=-1;}
// The pointer's row becomes the selection, as the arrow keys make it, but
// silently: as in EDuke32 only keyboard and gamepad moves play the move sound
// (D19Z10); clicks, back and slider changes keep theirs. The title pages go
// through their commands (Cmd::Pick, also silent).
void pointer_select(int i) {
    int before=-1;
    switch(page) {
    case Page::Main: case Page::Difficulty: case Page::TwoPlayer: case Page::Episode: case Page::Multi: case Page::Press: title_cmds.push_back({Cmd::Pick,i});return;
    case Page::Options:
        if(screen<0 ? (i<0 || i>=option_rows()) : (i<0 || i>=(int)screens[screen].rows.size() || screens[screen].rows[i].heading)) return;
        before=cursor;cursor=i;break;
    case Page::Pause: case Page::Death: if(i<0 || i>=(int)list.size()) return; before=cursor;cursor=i;break;
    case Page::Ask: if(i<0 || i>1) return; before=cursor;cursor=i;break;
    case Page::Keys:
        if(key_wait || i<0 || i>=key_row_count || key_rows[i].action<0) return;
        before=cursor;cursor=i;if(before!=i) key_note.clear();
        break;
    case Page::Load: case Page::Save: if(i<0 || i>=SAVESTATE_SLOTS) return; before=cursor;cursor=i;if(before!=i) load_note.clear();break;
    case Page::SoundTest: if(i<0 || i>=(int)test_view.size()) return; before=cursor;cursor=i;break;
    case Page::Levels: if(!level_row_ok(i)) return; before=cursor;cursor=i;break; case Page::Update: if(i<0 || i>=update_rows()) return; before=cursor;cursor=i;break;   // D08G10; D24V
    case Page::SaveAsk: case Page::LevelAsk: before=save_choice;save_choice=i&1;break;
    case Page::DeleteAsk: before=delete_choice;delete_choice=i&1;break;
    case Page::Stats: if(stats_wait>0 || stats_items()<2 || i<0 || i>1) return; before=cursor;cursor=i;break;
    default: return;
    }
    if(before!=i) ++pointer_hovers;
}
// A slider's value at menu x (the inverse of Guest::slider's knob place).
void pointer_slider(const Hotspot& h,int mx) {
    if(page!=Page::Options || screen<0 || h.index<0 || h.index>=(int)screens[screen].rows.size() || h.e<=0 || h.d<=6) return;
    const Row& r=screens[screen].rows[h.index];
    if(!r.slider || r.hi<=r.lo) return;
    const double K=(double)(mx-h.c)*320.0/h.e;
    const double f=std::clamp((K-2.0)/(h.d-6),0.0,1.0);
    const int step=std::max(r.step,1);
    int v=std::clamp(r.lo+(int)std::lround(f*(r.hi-r.lo)/step)*step,r.lo,r.hi);
    if(r.key && !std::strcmp(r.key,"camera_distance") && v>0 && v<768) v=v<384?0:768;
    cursor=h.index;
    int& d=draft[screen][h.index];
    if(d!=v) {d=v;sound(1);}
}
// The rows (or slots) from first visible: the scroll bar's thumb dragged.
void list_set_top(int first);
void pointer_scroll(const Hotspot& h,int thumb_y) {
    const int len=h.b-h.a, count=h.d, vis=h.c;
    if(len<10 || count<=vis) return;
    const int th=std::clamp(len*vis/std::max(count,1),8,len);
    const int pos=std::clamp(thumb_y-h.a,0,std::max(len-th,0));
    list_set_top(len>th ? (int)std::lround((double)pos*(count-vis)/(len-th)) : 0);
}
// A scrolling list's first visible row; the selection is kept in view.
void list_set_top(int first) {
    if(page==Page::Keys) {
        top=std::clamp(first,0,key_row_count-key_rows_visible);
        if(cursor<top) {cursor=top;while(cursor<key_row_count-1 && key_rows[cursor].action<0) ++cursor;}
        if(cursor>=top+key_rows_visible) {cursor=top+key_rows_visible-1;while(cursor>0 && key_rows[cursor].action<0) --cursor;}
    } else if(page==Page::SoundTest) {
        // D19AI: the selection stays a sound row in view.
        top=std::clamp(first,0,test_max_top());
        const int n=(int)test_items.size(), c=test_item_of(cursor);
        if(c<top) {int k=top;while(k<n-1 && test_items[k]<0) ++k;if(k<n && test_items[k]>=0) cursor=test_items[k];}
        if(c>=top+test_rows_visible) {int k=std::min(top+test_rows_visible,n)-1;while(k>0 && test_items[k]<0) --k;if(k>=0 && test_items[k]>=0) cursor=test_items[k];}
    } else if(page==Page::Load || page==Page::Save) {
        top=std::clamp(first,0,SAVESTATE_SLOTS-load_rows_visible);
        cursor=std::clamp(cursor,top,top+load_rows_visible-1);
    } else if(page==Page::Levels) {   // D08G10
        top=std::clamp(first,0,levels_max_top());
        const int last=std::min(top+load_rows_visible,level_row_count)-1;
        if(cursor<top) {cursor=top;while(cursor<last && level_rows[cursor]<0) ++cursor;}
        if(cursor>last) {cursor=last;while(cursor>top && level_rows[cursor]<0) --cursor;}
    } else if(page==Page::Options && screen>=0) {
        const Screen& sc=screens[screen];
        const int n=(int)sc.rows.size(), units=rows_visible(sc);
        top=std::clamp(first,0,settings_max_top(sc));
        int last=top,used=0;
        for(int i=top;i<n && used+row_units(sc,i)<=units;++i) {used+=row_units(sc,i);last=i;}
        if(cursor<top) {cursor=top;while(cursor<last && sc.rows[cursor].heading) ++cursor;}
        if(cursor>last) {cursor=last;while(cursor>top && sc.rows[cursor].heading) --cursor;}
    }
}
// D19Z: the wheel only scrolls. On a page with a scroll bar it scrolls the
// list a row a notch (over a slider too: sliders take Left / Right, a click or
// a drag), and the selection becomes the row under the pointer once the wheel
// rests (or stays put, kept in view); elsewhere nothing (D19D's wheel moved the
// selection on every list; the user chose scrolling lists only).
// D19Z15: while the wheel turns, the selection goes with its row wherever the
// pointer is. Taking the row under the pointer at every notch moved it twice a
// notch (with the list, then back), which read as rough scrolling.
bool rehover=false;
uint64_t rehover_at=0;                      // not before this (SDL_GetTicks)
constexpr uint64_t wheel_rest_ms=180;
bool wheel_turning() {return rehover && SDL_GetTicks()<rehover_at;}
void wheel_input(int notches) {
    const bool shown=layout_shown.valid && layout_shown.page==page && layout_shown.screen==screen;
    bool scrollable=false;
    if(shown) for(const Hotspot& h:hot_shown) if(h.kind==Hot::ScrollBar) scrollable=true;
    if(scrollable) {
        const int before=top;
        list_set_top(top-notches);
        if(pointer_active && (top!=before || rehover)) {rehover=true;rehover_at=SDL_GetTicks()+wheel_rest_ms;}
    }
    // A page with no scroll bar has nothing to scroll: the wheel does nothing
    // (the pointer selects by hovering; the keys and pad move the selection).
}
void pointer_activate(const Hotspot& h,uint16_t mode) {
    ++pointer_acts;
    switch(h.kind) {
    case Hot::Prompt:
        switch(h.index) {
        case icon_cross: confirm();break;
        case icon_triangle: back(mode);break;
        case icon_square: defaults();break;
        case icon_change: change(1,0);break;
        case icon_circle: if(page==Page::SoundTest) test_sort_next();break;   // D19AI: SORT
        default: break;
        }
        return;
    case Hot::Column:   // D19AI: a column sorts; D19AI1: a section name shows it
        if(page==Page::SoundTest) {if(h.index>=100) test_section_to(h.index-100); else test_sort_next(h.index);}
        return;
    case Hot::Delete: delete_ask();return;
    case Hot::Device:   // D19AG: an icon on KEY BINDINGS opens its list
        if(page==Page::Options && screen>=0 && h.index>=0 && h.index<(int)screens[screen].rows.size()) {
            pointer_select(h.index);
            draft[screen][h.index]=h.a;
            confirm();
        }
        return;
    case Hot::Row: break;
    default: return;
    }
    pointer_select(h.index);
    switch(page) {
    case Page::Options:
        if(screen<0) {if(cursor==h.index) confirm();return;}
        if(cursor!=h.index) return;
        if(screens[screen].rows[cursor].link) confirm();     // KEY BINDINGS
        else if(!screens[screen].rows[cursor].slider) change(1,0); // the next value; CONFIRM keeps them
        return;
    case Page::TwoPlayer: change(1,0);return;
    case Page::Character: if(h.index==0) change(1,0);return; // the mouse is player 1's
    case Page::Brief: case Page::LoadAsk: return;
    default: confirm();return;
    }
}
// Older pointer samples (carried while the menu waited) under newer ones.
void pointer_merge(MenuKeys::Pointer& p,const MenuKeys::Pointer& older) {
    if(!older.valid) return;
    if(!p.valid) {p=older;return;}
    if(older.presses) {p.press_x=older.press_x;p.press_y=older.press_y;}
    p.presses+=older.presses;p.releases+=older.releases;p.moved=p.moved || older.moved;
}
// The scroll bar's arrows: a step of the selection (D19Z); SOUND TEST
// scrolls its list a row instead, the selection kept in view (D19AI).
void scroll_arrow(int dir) {
    if(page==Page::SoundTest) {const int before=top;list_set_top(top+dir);if(top!=before && pointer_active) {rehover=true;rehover_at=0;}return;}
    move(dir);
}
void pointer_input(const MenuKeys::Pointer& p,uint16_t mode,uint64_t now) {
    if(!p.valid) {rehover=false;return;}
    int mx=0,my=0;
    if(rehover && !wheel_turning() && layout_current()) {
        // The list scrolled under the pointer: its row is the selection.
        rehover=false;
        if(pointer_units(p.x,p.y,mx,my)) {
            const Hotspot* h=hot_at(mx,my);
            hover_kind=h ? (int)h->kind : -1;hover_index=h ? h->index : -1;hover_device=h && h->kind==Hot::Device ? h->a : -1;
            if(h && (h->kind==Hot::Row || h->kind==Hot::Slider || h->kind==Hot::Device)) pointer_select(h->index);
        }
    }
    if(p.presses && layout_current() && pointer_units(p.press_x,p.press_y,mx,my)) {
        pointer_active=true;ptr_press=PointerPress{};rep_arrow=Repeat{};
        if(const Hotspot* h=hot_at(mx,my)) {
            ptr_press.on=true;ptr_press.hot=*h;ptr_press.page=page;ptr_press.screen=screen;
            hover_kind=(int)h->kind;hover_index=h->index;hover_device=h->kind==Hot::Device ? h->a : -1;
            switch(h->kind) {
            case Hot::Row: case Hot::Device: pointer_select(h->index);break;
            case Hot::Slider: pointer_select(h->index);ptr_press.drag=true;pointer_slider(*h,mx);break;
            case Hot::ScrollBar: {
                const int len=h->b-h->a, th=std::clamp(len*h->c/std::max(h->d,1),8,std::max(len,8));
                const int at=h->a+(h->d>h->c ? (len-th)*h->e/(h->d-h->c) : 0);
                ptr_press.drag=true;ptr_press.grab=my>=at && my<at+th ? my-at : th/2;
                pointer_scroll(*h,my-ptr_press.grab);
                break;
            }
            case Hot::ScrollUp: case Hot::ScrollDown:
                if(repeat(rep_arrow,true,1,now)) scroll_arrow(h->kind==Hot::ScrollUp ? -1 : 1);
                break;
            default: break; // prompts and DELETE act on release
            }
        }
        if(pointer_trace()) std::fprintf(stderr,"[TTK pointer] press %d,%d hot %d/%d page %d cursor %d\n",mx,my,ptr_press.on?(int)ptr_press.hot.kind:-1,ptr_press.on?ptr_press.hot.index:-1,(int)page,cursor);
    }
    const bool same_page=ptr_press.on && page==ptr_press.page && screen==ptr_press.screen;
    if(p.held && same_page) {
        if(ptr_press.drag && pointer_units(p.x,p.y,mx,my)) {
            if(ptr_press.hot.kind==Hot::Slider) pointer_slider(ptr_press.hot,mx);
            else pointer_scroll(ptr_press.hot,my-ptr_press.grab);
        }
        if(ptr_press.hot.kind==Hot::ScrollUp || ptr_press.hot.kind==Hot::ScrollDown)
            for(int n=repeat(rep_arrow,true,0,now);n>0;--n) scroll_arrow(ptr_press.hot.kind==Hot::ScrollUp ? -1 : 1);
    } else if(p.moved && !p.held && !wheel_turning() && layout_current() && pointer_units(p.x,p.y,mx,my)) {
        pointer_active=true;
        const Hotspot* h=hot_at(mx,my);
        const int kind=h ? (int)h->kind : -1, index=h ? h->index : -1, device=h && h->kind==Hot::Device ? h->a : -1;
        if(kind!=hover_kind || index!=hover_index || device!=hover_device) {
            hover_kind=kind;hover_index=index;hover_device=device;
            if(h && (h->kind==Hot::Row || h->kind==Hot::Slider || h->kind==Hot::Device)) pointer_select(h->index);
            if(pointer_trace()) std::fprintf(stderr,"[TTK pointer] hover %d,%d hot %d/%d page %d cursor %d\n",mx,my,kind,index,(int)page,cursor);
        }
    }
    if(p.releases) {
        if(same_page && !ptr_press.drag && ptr_press.hot.kind!=Hot::ScrollUp && ptr_press.hot.kind!=Hot::ScrollDown
           && layout_current() && pointer_units(p.x,p.y,mx,my)) {
            const Hotspot* h=hot_at(mx,my);
            if(h && h->kind==ptr_press.hot.kind && h->index==ptr_press.hot.index) {
                if(pointer_trace()) std::fprintf(stderr,"[TTK pointer] act %d/%d page %d cursor %d\n",(int)h->kind,h->index,(int)page,cursor);
                pointer_activate(*h,mode);
            }
        }
        ptr_press=PointerPress{};rep_arrow=Repeat{};
    }
}
// D19G + D19Z: a mouse button pressed while KEY BINDINGS waits: on the CANCEL
// prompt it cancels (the mouse's way out), anywhere else it is the new key.
bool capture_cancel_click(int code) {
    if(code!=-1 || layout_shown.page!=Page::Keys || !layout_shown.key_wait) return false;
    float fx,fy;int mx,my;
    if(!input_captured_key_at(fx,fy) || !pointer_units(fx,fy,mx,my)) return false;
    const Hotspot* h=hot_at(mx,my);
    return h && h->kind==Hot::Prompt && h->index==icon_triangle;
}
} // namespace

// D20, from a key press or the console (not the emulation thread): EDuke32's
// Quick_Save, Quick_Load and its F2 / F3 save / load menus, in a one-player
// game (gameplay, or the death list for loads).
QuickResult game_menu_quick(Quick q) {
    static const bool quick_trace=std::getenv("DNTTK_LOAD_UI_TRACE")!=nullptr;   // D50B: why a key did nothing
    if(!enabled() || psx_mod_replay_active()) {if(quick_trace) std::fprintf(stderr,"[TTK quick] %d ignored: replay\n",(int)q);return QuickResult::Ignored;}
    std::lock_guard<std::recursive_mutex> lock(mutex);
    if(!identity_checked || !identity_ok || psx_mod_read_half(game_mode)!=1 || psx_mod_read_word(players)!=1) {
        if(quick_trace) std::fprintf(stderr,"[TTK quick] %d ignored: mode %d\n",(int)q,psx_mod_read_half(game_mode));
        return QuickResult::Ignored;
    }
    // One thing at a time; menus (other than the death list) keep their keys.
    if(quitting || loading || saving || quick_saving || quick_loading || savestate_busy()
       || pending_final!=Final::None || resumed || direct!=Page::Options) {
        if(quick_trace) std::fprintf(stderr,"[TTK quick] %d busy: quit %d load %d save %d qsave %d qload %d busy %d final %d resumed %d direct %d\n",(int)q,
            quitting,loading,saving,quick_saving,quick_loading,savestate_busy(),(int)(pending_final!=Final::None),resumed,(int)(direct!=Page::Options));
        return QuickResult::Done;
    }
    const bool death_list=owned && page==Page::Death && psx_mod_read_half(pause_screen)==death_sub;
    if(!death_list && (owned || psx_mod_read_half(paused) || psx_mod_read_half(pause_screen))) {
        if(quick_trace) std::fprintf(stderr,"[TTK quick] %d in a menu: owned %d paused %d screen %d\n",(int)q,owned,psx_mod_read_half(paused),psx_mod_read_half(pause_screen));
        return QuickResult::Done;
    }
    if(q==Quick::Save || q==Quick::SaveMenu) {
        if(death_list || duke_dead()) {input_notice("CAN'T SAVE WHILE DEAD");return QuickResult::Done;}
        if(q==Quick::SaveMenu || quick_slot<0) return quick_open(Page::Save);
        quick_save_slot=quick_slot;
        // D50F: SAVING... replaces the last notice, so saving twice in a row
        // shows two notices, not one that never changed.
        if(savestate_request_save(quick_slot)) {quick_saving=true;input_notice("SAVING...");}
        else input_notice("THE GAME COULD NOT BE SAVED");
        return QuickResult::Done;
    }
    bool ready=q==Quick::Load && quick_slot>=0;
    if(ready) ready=savestate_slot_exists(quick_slot) && savestate_slot_compatible(quick_slot,nullptr,0);
    if(!ready) {
        // No slot yet (or it is gone): LOAD GAME, from the death list too.
        if(!death_list) return quick_open(Page::Load);
        open_load(Page::Death);sound(0);
        return QuickResult::Done;
    }
    const uint32_t from=psx_mod_savestate_loads();
    if(!savestate_request_load(quick_slot)) {input_notice("THIS SAVE COULD NOT BE LOADED");return QuickResult::Done;}
    quick_loading=true;quick_loading_from=from;
    // Resume policy is set from the successfully applied load generation.
    pause_thumb_ok=thumb_from_load=savestate_slot_picture(quick_slot,pause_thumb);
    return QuickResult::Load;
}

// Sampled once per runtime pad poll. Keyboard events retain their existing path.
// D19B: the d-pad each controller holds (PS1 bits, set = held). Every menu
// read adds them to the held keys, so a held d-pad repeats like a held arrow
// key (before, a controller gave one step per press however long it was held).
std::atomic<uint16_t> pad_held[2]{};
std::atomic<uint64_t> pad_held_field[2]{};   // the poll that set it (a pad unplugged mid-hold stops polling)
namespace {
bool controller_input(unsigned seat,uint16_t buttons) {
    static uint16_t previous[2]={0xffff,0xffff};
    if(seat>=2) return false;
    const uint16_t pressed=previous[seat]&~buttons;
    previous[seat]=buttons;
    // D19AG: the button the gamepad's list just took steers nothing.
    if(s_frame_count<pad_quiet_until) return owned;
    pad_held_field[seat].store(s_frame_count);
    pad_held[seat].store(enabled() && !(owned && page==Page::Character && seat==1) ? (uint16_t)(~buttons&0x00f0) : 0);
    if(!enabled()) return false;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    // Idle controller polls must not clear the keyboard's held-key repeat
    // (the keyboard's read adds the held d-pad).
    if(!pressed) return owned;
    ttk_menu_press(0); // D19B diagnostics: the poll that saw the press
    if(owned && page==Page::Character && seat==1) {
        if(pressed&0x80) second_character_cmds.push_back(Cmd::Left);
        if(pressed&0x20) second_character_cmds.push_back(Cmd::Right);
        if(pressed&(0x4000|8)) second_character_cmds.push_back(Cmd::Confirm);
        else if(pressed&0x1000) second_character_cmds.push_back(Cmd::Back);
        return true;
    }
    // D08G10: the original's pad codes, on our pause list. The d-pad still
    // moves the highlight; L1, R1, L2, R2 and Select do nothing else here.
    if(owned && page==Page::Pause) {
        const Cheat code=pad_typing.press(pressed);
        if(code!=Cheat::None) pad_cheat_pending=code;
    }
    MenuKeys k;
    k.up_taps=!!(pressed&0x10);k.down_taps=!!(pressed&0x40);
    k.left_taps=!!(pressed&0x80);k.right_taps=!!(pressed&0x20);
    // D19Z9: Start resumes from the pause list, whatever row is highlighted,
    // as the pause key does in nearly every game (Escape on the keyboard).
    // Elsewhere Start still confirms, as the original's Start does.
    const bool start_resumes=owned && page==Page::Pause && (pressed&8);
    k.confirm_taps=!!(pressed&(start_resumes ? 0x4000 : 0x4000|8));
    k.back_taps=!!(pressed&0x1000) || start_resumes;
    k.square_taps=!!(pressed&0x8000);
    k.sort_taps=!!(pressed&0x2000);   // D19AI: Circle sorts SOUND TEST
    k.section_prev_taps=!!(pressed&0x0400);k.section_next_taps=!!(pressed&0x0800);   // D19AI1: L1 / R1 its sections
    return game_menu_input(k);
}
// D19Z9: the buttons a controller still held when our page handed the pad
// back (set = held). The game sees them released until they are let go, so the
// press that closed our page is never a new press to the original: Start on
// RESUME reached the pause check (0x800269a0) at the next poll and paused
// again, and the menu only blinked. The keyboard has the same rule in
// menu_owns_keys().
uint16_t handback_mask[2]{};
bool handback_owned[2]{};
}
MenuStickUse game_menu_stick() {
    std::lock_guard<std::recursive_mutex> lock(mutex);
    if(!enabled() || !owned) return MenuStickUse::Closed;
    return key_wait ? MenuStickUse::Capture : MenuStickUse::Menu;
}
bool game_menu_controller(unsigned seat,uint16_t menu,uint16_t game,uint16_t plain) {
    static uint16_t previous[2]={0xffff,0xffff};
    const bool own=controller_input(seat,menu);
    if(seat<2) {
        // D19AO: in a level a stick still held moves Duke at once; only
        // buttons and the d-pad wait to be let go.
        const uint16_t buttons=psx_mod_read_half(game_mode)==1 ? plain : game;
        const uint16_t pressed=previous[seat]&~buttons;
        previous[seat]=buttons;
        if(handback_owned[seat] && !own) handback_mask[seat]=(uint16_t)~buttons;
        handback_owned[seat]=own;
        // D19Z11: player 1's Start on the death scene opens the death menu, as
        // USE does (the line says PRESS START TO OPEN MENU). The original never
        // sees that press: Escape's pause menu stays the keyboard's.
        if(seat==0 && !own && (pressed&8) && death_scene && enabled() && psx_mod_read_half(game_mode)==1) {
            death_pad_open.store(true);++death_pad_opens;
            handback_mask[seat]|=8;
        }
        handback_mask[seat]&=(uint16_t)~buttons; // a released button is free again
    }
    return own;
}
uint16_t game_menu_pad_handback(unsigned seat,uint16_t pad) {
    return seat<2 ? (uint16_t)(pad|handback_mask[seat]) : pad;
}

// D19B: a frontend tick that title_entry will turn into one of our title pages
// (it runs under the same conditions); at most 12 fields, so the keys are never
// held for a page that does not come.
uint64_t title_gap_since=0, title_gap_taps=0;
bool title_gap() {
    // identity_ok as title_entry found it (authentic() here could run the check before init).
    if(psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail || !identity_checked || !identity_ok ||
       psx_mod_read_half(game_mode)!=0 || handoff!=Handoff::None || pending_state>=0) {title_gap_since=0;return false;}
    const uint16_t state=psx_mod_read_half(fe_state);
    if(!(state==6 || state==7 || state==state_difficulty || state==state_character)) {title_gap_since=0;return false;}
    if(!title_gap_since) title_gap_since=s_frame_count;
    return s_frame_count-title_gap_since<=12;
}
uint64_t start_exit_drops=0;   // D19Z10 diagnostic: PRESS START presses kept from the main menu
uint64_t drops=0; int drop_why=0; uint16_t drop_state=0, drop_sub=0;   // diagnostic
uint64_t tap_drops=0; int tap_drop_why=0, tap_drop_page=0; uint16_t tap_drop_state=0, tap_drop_sub=0, tap_drop_mode=0;   // D19B diagnostic
bool game_menu_input(const MenuKeys& keys) {
    if(!enabled()) return false;
    if(media::movie_preview_on()) return true;   // D18F: a console preview holds the menu's keys
    std::lock_guard<std::recursive_mutex> lock(mutex);
    savestate_check();
    // Taps that arrive while the menu cannot act yet wait for the next read.
    static MenuKeys carry;
    MenuKeys k=keys;
    // D20L4: the key that closed the stage's live death list, until released.
    if(death_live_release) {
        if(keys.back || keys.confirm) return true;
        death_live_release=false;
    }
    // D19Z10: the Enter, click or pad press that leaves PRESS START is the
    // original's Start. Read in the title gap it was carried into the main
    // menu and confirmed 1 PLAYER there too (a stray sound and DIFFICULTY,
    // now and then, by timing). Confirms and pointer presses read at PRESS
    // START or within 12 fields of leaving it are its own: they are dropped.
    // D20L: PRESS START is our page (Page::Press) and reads its own press;
    // the drop is for the 12 fields after leaving it.
    static uint64_t press_start_field=0;
    if(psx_mod_read_half(game_mode)==0) {
        const uint16_t state=psx_mod_read_half(fe_state);
        if(state==state_start || state==state_start+1) press_start_field=s_frame_count;   // not ours yet
    }
    if(const uint64_t left=press_left_field.load()) press_start_field=std::max(press_start_field,left);
    if(page!=Page::Press && press_start_field && s_frame_count-press_start_field<=12 && (k.confirm_taps || k.pointer.presses || k.pointer.releases)) {
        k.confirm_taps=0;k.pointer.presses=k.pointer.releases=0;k.pointer.held=false;++start_exit_drops;
    }
    // D19AJ: the held d-pad drives the menu's own repeat; held arrow keys
    // repeat through the system's key repeats (k.*_reps).
    bool pad_up=false,pad_down=false,pad_left=false,pad_right=false;
    {
        // A key held when the page opened never steps (as before): its
        // repeats count only after a press this menu read, until released.
        static bool armed[4];
        const bool kb[4]={k.up,k.down,k.left,k.right};
        int* const taps[4]={&k.up_taps,&k.down_taps,&k.left_taps,&k.right_taps};
        int* const reps[4]={&k.up_reps,&k.down_reps,&k.left_reps,&k.right_reps};
        for(int i=0;i<4;++i) {
            if(*taps[i]>0) armed[i]=true;
            else if(!kb[i] && !*reps[i]) armed[i]=false;
            if(!armed[i]) *reps[i]=0;
        }
    }
    {
        uint16_t held=0;
        for(int p=0;p<2;++p) if(s_frame_count-pad_held_field[p].load()<=30) held|=pad_held[p].load();
        pad_up=held&0x10;pad_down=held&0x40;pad_left=held&0x80;pad_right=held&0x20;
        k.up=k.up || pad_up;k.down=k.down || pad_down;
        k.left=k.left || pad_left;k.right=k.right || pad_right;
    }
    k.up_taps+=carry.up_taps;k.down_taps+=carry.down_taps;k.left_taps+=carry.left_taps;k.right_taps+=carry.right_taps;
    k.up_reps+=carry.up_reps;k.down_reps+=carry.down_reps;k.left_reps+=carry.left_reps;k.right_reps+=carry.right_reps;
    k.confirm_taps+=carry.confirm_taps;k.back_taps+=carry.back_taps;k.square_taps+=carry.square_taps;k.delete_taps+=carry.delete_taps;
    k.space_taps+=carry.space_taps;k.sort_taps+=carry.sort_taps;k.section_next_taps+=carry.section_next_taps;k.section_prev_taps+=carry.section_prev_taps;k.page_up_taps+=carry.page_up_taps;k.page_down_taps+=carry.page_down_taps;
    k.home_taps+=carry.home_taps;k.end_taps+=carry.end_taps;
    pointer_merge(k.pointer,carry.pointer); // D19Z
    carry=MenuKeys{};
    static const bool trace=std::getenv("DNTTK_MENU_TRACE")!=nullptr;
    if(trace && (k.up_reps || k.down_reps)) std::fprintf(stderr,"[TTK menu trace] field %llu reps u%d d%d\n",(unsigned long long)s_frame_count,k.up_reps,k.down_reps);
    if(trace && (k.up_taps || k.down_taps || k.confirm_taps || k.back_taps))
        std::fprintf(stderr,"[TTK menu trace] field %llu read taps u%d d%d c%d b%d: owned %d busy %d quitting %d handoff %d loading %d saving %d pending %d/%d/%d\n",
            (unsigned long long)s_frame_count,k.up_taps,k.down_taps,k.confirm_taps,k.back_taps,owned?1:0,busy?1:0,quitting?1:0,(int)handoff,loading?1:0,saving?1:0,pending_sub,(int)pending_final,pending_state);
    // Busy drawing, or a screen change waits for the next tick: keys wait too.
    if(quitting) return owned;
    // D19J: starting a game; no key reaches the original handler meanwhile.
    if(handoff!=Handoff::None) {
        if(psx_mod_read_half(game_mode)==0) return true;
        handoff=Handoff::None;
    }
    if(loading) {
        // D19K: until the load (savestate_check ends this), or its failure.
        if(!savestate_pending() && psx_mod_savestate_loads()==loading_from) {
            loading=false;resume_load=false;page=Page::Load;load_note="THIS SAVE COULD NOT BE LOADED";sound(1);
        }
        return owned;
    }
    if(saving) {
        // D19Q: until the framework has taken the save (or refused it).
        if(!savestate_busy()) save_done();
        return owned;
    }
    if(busy || (owned && (pending_sub>=0 || pending_final!=Final::None || pending_state>=0 || stats_continue))) {
        if(owned) carry=k;
        return owned;
    }
    // D20B: the statistics screen has no menu context of its own.
    const bool stats=psx_mod_read_half(game_mode)==2 || vista_end==VistaEnd::Open;   // D20L
    // The native multiplayer results screen labels Triangle as QUIT.
    // Return to MAIN MENU after that choice, not the setup-page stack.
    if(stats && psx_mod_read_word(players)==2 && k.back_taps) split_return_main=true;
    // D19Z12: nor the game over screen.
    const bool over=psx_mod_read_half(game_mode)==3;
    // D20L4: the death list over a live stage has no menu context either.
    const bool live=death_live && !stats && !over;
    const MenuContext* c=stats || over || live ? nullptr : current_context();
    // D19B: the frontend reopens its main menu (state 6, e.g. when an attract
    // demo scene changes) or a savestate restores the original's pages (8, 9);
    // title_entry makes them ours again at the next tick, before any handler
    // reads the pad. Until then the keys stay ours and taps wait for that
    // page: one in 24 title taps was lost in this gap.
    if(!stats && !over && title_gap()) {
        if(k.up_taps || k.down_taps || k.left_taps || k.right_taps || k.confirm_taps || k.back_taps || k.square_taps || k.delete_taps) ++title_gap_taps;
        carry=k;return true;
    }
    title_gap_since=0;
    if(stats ? !(owned && stats_open) : over ? !(owned && over_open && page==Page::GameOver) : live ? !owned : (!owned || !c || !our_screen(c,psx_mod_read_half(c->sub)))) {
        if(rep_up.held || rep_down.held || rep_left.held || rep_right.held || k.up || k.down) {
            ++drops; drop_why=!owned?1:!c?2:3; drop_state=psx_mod_read_half(fe_state); drop_sub=c?psx_mod_read_half(c->sub):0xffff;
        }
        // D19B diagnostics: key-down events no page took.
        if(k.up_taps || k.down_taps || k.left_taps || k.right_taps || k.confirm_taps || k.back_taps || k.square_taps || k.delete_taps) {
            static const bool trace=std::getenv("DNTTK_MENU_TRACE")!=nullptr;
            if(trace) std::fprintf(stderr,"[TTK menu trace] field %llu tap dropped: owned %d context %d state %u mode %u page %d\n",(unsigned long long)s_frame_count,owned?1:0,c?1:0,psx_mod_read_half(fe_state),psx_mod_read_half(game_mode),(int)page);
            ++tap_drops; tap_drop_why=!owned?1:!c?2:3; tap_drop_state=psx_mod_read_half(fe_state); tap_drop_sub=c?psx_mod_read_half(c->sub):0xffff;
            tap_drop_page=(int)page; tap_drop_mode=psx_mod_read_half(game_mode);
        }
        rep_up=rep_down=rep_left=rep_right=Repeat{};
        key_wait_end();
        pointer_forget(); // D19Z: no press carries into the next page that opens
        ttk_menu_forget_press();
        return false;
    }
    // D19G: waiting for a new key, only that key counts.
    if(key_wait) {
        if(page!=Page::Keys) key_wait_end();
        else {
            const int code=input_take_captured_key();
            if(code!=input_no_key()) key_pressed(code);
            else if(keys_pad) {
                const int button=input_take_captured_pad();
                if(button!=input_no_key()) pad_pressed(button);
            }
            return true;
        }
    }
    const uint64_t now=SDL_GetTicks();
    // D19B diagnostics: one timed change per tap, repeat step or wheel notch.
    int tap_steps=0,repeat_steps=0;
    auto steps=[&](int n,int taps,int reps) {if(n>0) {if(taps>0) tap_steps+=n; else ++repeat_steps;} repeat_steps+=reps;return n+reps;};
    // D19AJ: a system key repeat is one more step of the held key. Slider
    // steps from key repeats do not accelerate (EDuke32's sliders do not; 33
    // plain steps a second cross a 0-100 slider in about the old accelerated
    // time); the d-pad's slower repeat keeps the x5 after 1.2 s.
    for(int n=steps(repeat(rep_up,pad_up,k.up_taps,now),k.up_taps,k.up_reps);n>0;--n) move(-1);
    for(int n=steps(repeat(rep_down,pad_down,k.down_taps,now),k.down_taps,k.down_reps);n>0;--n) move(1);
    for(int n=steps(repeat(rep_left,pad_left,k.left_taps,now),k.left_taps,k.left_reps);n>0;--n) change(-1,k.left_reps ? 0 : now-rep_left.since);
    for(int n=steps(repeat(rep_right,pad_right,k.right_taps,now),k.right_taps,k.right_reps);n>0;--n) change(1,k.right_reps ? 0 : now-rep_right.since);
    if(k.wheel) wheel_input(k.wheel); // D19Z
    const bool test_keys=k.space_taps || k.sort_taps || k.page_up_taps || k.page_down_taps || k.home_taps || k.end_taps
        || k.section_next_taps || k.section_prev_taps;
    if(page==Page::SoundTest) {   // D19AI
        for(int n=k.page_up_taps;n>0;--n) test_jump(cursor-test_rows_visible);
        for(int n=k.page_down_taps;n>0;--n) test_jump(cursor+test_rows_visible);
        if(k.home_taps) test_jump(0);
        if(k.end_taps) test_jump((int)test_view.size()-1);
        if(k.sort_taps) test_sort_next();
        if(k.space_taps && !k.confirm_taps) test_play();
        for(int n=k.section_next_taps;n>0;--n) test_section_to(test_section+1);   // D19AI1
        for(int n=k.section_prev_taps;n>0;--n) test_section_to(test_section-1);
    }
    // D19Z: a key or pad press takes the selection back from the pointer.
    if(k.up_taps || k.down_taps || k.left_taps || k.right_taps || k.confirm_taps || k.square_taps || k.delete_taps || test_keys) {
        pointer_active=false;hover_kind=hover_index=hover_device=-1;rehover=false;
    }
    if(k.confirm_taps) confirm();
    else if(k.back_taps) back(stats ? 2 : over ? 3 : live ? 1 : c->mode);
    else if(k.square_taps) defaults();
    else if(k.delete_taps) delete_ask();
    else pointer_input(k.pointer,stats ? 2 : over ? 3 : live ? 1 : c->mode,now); // D19Z
    if(k.wheel) ttk_menu_change(menu_change_wheel,0);
    else if(tap_steps || k.confirm_taps || k.back_taps || k.square_taps || k.delete_taps || test_keys) ttk_menu_change(menu_change_tap,0);
    else if(repeat_steps) ttk_menu_change(menu_change_repeat,k.up_reps || k.down_reps || k.left_reps || k.right_reps ? 0 : ttk_menu_now_ms()-(double)(now-repeat_due));
    // D19J: any key keeps the main menu from going back to PRESS START.
    if(k.up || k.down || k.left || k.right || k.confirm || k.back || k.square || k.wheel || k.up_taps || k.down_taps
       || k.left_taps || k.right_taps || k.confirm_taps || k.back_taps || k.square_taps || k.delete_taps
       || k.pointer.moved || k.pointer.presses) title_activity=true;
    return true;
}

namespace {
std::string text_of(int id);
// D19Z: the lettering's height below the text call's y (small font, menu
// font), for the pointer's row bands.
constexpr int small_text_h=9, menu_text_h=13;
int text_left(int w,int x,uint32_t flags) {return flags&centre ? x-w/2 : flags&right ? x-w : x;}
// A row's pointer target: x0..x1 padded, the band of its row place (spacing
// tall, the lettering in its middle) so neighboring rows meet.
void hot_band(Hot kind,int index,int x0,int x1,int y,int spacing,int text_h) {
    const int top=y+text_h/2-spacing/2;
    hot_add(kind,x0-6,top,x1+6,top+spacing,index);
}
// ---- drawing: the original's own calls, on one saved stack and scratchpad ----
struct Guest {
    CPUState* source;uint32_t top,text,base;bool ok=true;
    uint32_t saved[1024],scratch[256];
    explicit Guest(CPUState* cpu):source(cpu),top(cpu->gpr[29]),text(top-0x80),base((top-4096)&~3u) {
        for(unsigned i=0;i<1024;++i) saved[i]=psx_mod_read_word(base+4*i);
        for(unsigned i=0;i<256;++i) scratch[i]=psx_mod_read_word(0x1f800000+4*i);
    }
    ~Guest() {
        for(unsigned i=0;i<1024;++i) if(psx_mod_read_word(base+4*i)!=saved[i]) psx_mod_write_word(base+4*i,saved[i]);
        for(unsigned i=0;i<256;++i) if(psx_mod_read_word(0x1f800000+4*i)!=scratch[i]) psx_mod_write_word(0x1f800000+4*i,scratch[i]);
    }
    uint32_t call(uint32_t address,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,uint32_t s16=0,uint32_t s20=0,uint32_t s24=0) {
        if(!ok) return 0;
        CPUState cpu=*source;cpu.pc=0;cpu.gpr[29]=top-0x100;cpu.gpr[31]=sentinel;
        cpu.gpr[4]=a0;cpu.gpr[5]=a1;cpu.gpr[6]=a2;cpu.gpr[7]=a3;
        psx_mod_write_word(top-0x100+16,s16);psx_mod_write_word(top-0x100+20,s20);psx_mod_write_word(top-0x100+24,s24);
        psx_mod_host_call_begin(); // D19J: no savestate inside our call
        psx_dispatch_call(&cpu,address,sentinel);
        psx_mod_host_call_end();
        ok=cpu.pc==0 && !g_psx_call_bail;
        return cpu.gpr[2];
    }
    void put(const char* s) {
        unsigned i=0;
        for(;s[i] && i<100;++i) psx_mod_write_byte(text+i,(uint8_t)s[i]);
        psx_mod_write_byte(text+i,0);
    }
    static bool drawn_char(char c,uint32_t flags) {return c=='"' || ((c=='!' || c=='%') && quote_font(flags)==0);}
    static bool has_drawn(const char* s,uint32_t flags) {for(;*s;++s) if(drawn_char(*s,flags)) return true;return false;}
    void say(const char* s,int x,int y,uint32_t flags) {
        if(has_drawn(s,flags)) {say_quoted(s,x,y,flags);return;}
        put(s);call(fn_text,text,(uint32_t)x,(uint32_t)y,flags);
    }
    // D19T: text with double quotes, as the text call would place it: the
    // runs between quotes left-aligned from the aligned start, '"' opening
    // and closing in turn.
    static int quote_font(uint32_t flags) {return (flags>>8&3)==1 ? 1 : 0;}
    int quote_width(uint32_t flags) {
        const int f=quote_font(flags);
        return quote_metrics[f].pair_step+psx_mod_read_byte(glyph_table+0x100u*(uint32_t)f+4u*'\''+2);
    }
    void say_quoted(const char* s,int x,int y,uint32_t flags) {
        const uint32_t left=flags&~(centre|right);
        const int w=width(s,flags&0x300);
        if(flags&centre) x-=w/2; else if(flags&right) x-=w;
        std::string run;bool open=true;
        for(const char* p=s;;++p) {
            if(*p && !drawn_char(*p,flags)) {run+=*p;continue;}
            if(!run.empty()) {const int rw=width(run.c_str(),flags&0x300);put(run.c_str());call(fn_text,text,(uint32_t)x,(uint32_t)y,left);x+=rw;run.clear();}
            if(!*p) break;
            if(*p=='"') {say_quote(x,y,left,open);x+=quote_width(flags);open=!open;}
            else {say_runs(*p,x,y,left);x+=drawn_width(*p);}
        }
    }
    // D20D: '!' and '%' in the small font, one glyph quad per run.
    int drawn_width(char c) {return c=='!' ? width("I",0) : width("/",0)+7;}
    void say_runs(char c,int x,int y,uint32_t flags) {
        const GlyphRun* r=c=='!' ? small_bang : small_percent;
        const size_t n=c=='!' ? std::size(small_bang) : std::size(small_percent);
        for(size_t i=0;i<n && ok;++i) {
            call(fn_glyph,'I',(uint32_t)x,(uint32_t)y,flags);
            if(!ok) return;
            const uint32_t p=psx_mod_read_word(glyph_next)-glyph_size;
            const uint16_t x0=(uint16_t)(psx_mod_read_half(p+8)+r[i].x),y0=(uint16_t)(psx_mod_read_half(p+0xa)+r[i].y);
            const uint16_t x1=(uint16_t)(x0+r[i].n),y1=(uint16_t)(y0+1);
            const uint8_t u0=r[i].u,u1=(uint8_t)(r[i].u+r[i].n),v0=r[i].v,v1=(uint8_t)(r[i].v+1);
            const uint16_t xs[4]={x0,x1,x0,x1},ys[4]={y0,y0,y1,y1};const uint8_t us[4]={u0,u1,u0,u1},vs[4]={v0,v0,v1,v1};
            for(uint32_t k=0;k<4;++k) {
                psx_mod_write_half(p+8+8*k,xs[k]);psx_mod_write_half(p+0xa+8*k,ys[k]);
                psx_mod_write_byte(p+0xc+8*k,us[k]);psx_mod_write_byte(p+0xd+8*k,vs[k]);
            }
        }
    }
    void say_quote(int x,int y,uint32_t flags,bool open) {
        const QuoteMetrics& m=quote_metrics[quote_font(flags)];
        for(int i=0;i<2;++i) {
            call(fn_glyph,'\'',(uint32_t)(x+i*m.pair_step),(uint32_t)y,flags);
            if(!open || !ok) continue;
            const uint32_t p=psx_mod_read_word(glyph_next)-glyph_size; // the packet just added
            const uint8_t u=psx_mod_read_byte(p+0xc),v=psx_mod_read_byte(p+0xd),u1=psx_mod_read_byte(p+0x14);
            const uint8_t v1=(uint8_t)(v+m.ink_rows-1);
            psx_mod_write_byte(p+0xc,u1);psx_mod_write_byte(p+0xd,v1);
            psx_mod_write_byte(p+0x14,u);psx_mod_write_byte(p+0x15,v1);
            psx_mod_write_byte(p+0x1c,u1);psx_mod_write_byte(p+0x1d,v);
            psx_mod_write_byte(p+0x24,u);psx_mod_write_byte(p+0x25,v);
            const uint16_t y1=(uint16_t)(psx_mod_read_half(p+0xa)+m.ink_rows-1);
            psx_mod_write_half(p+0x1a,y1);psx_mod_write_half(p+0x22,y1);
        }
    }
    // A string of the game's text table, by id, as the original passes it.
    void say_id(int id,int x,int y,uint32_t flags) {
        const uint32_t s=psx_mod_read_word(strings+4u*(uint32_t)id);
        if(s>=0x80010000u && s<0x80200000u) call(fn_text,s,(uint32_t)x,(uint32_t)y,flags);
    }
    // D19Z: a game text string's width, by id.
    int width_id(int id,uint32_t font) {
        const uint32_t s=psx_mod_read_word(strings+4u*(uint32_t)id);
        return s>=0x80010000u && s<0x80200000u ? (int)call(fn_width,s,font>>8,0,0) : 0;
    }
    int width(const char* s,uint32_t font) {
        const char* q=s;
        while(*q && !drawn_char(*q,font)) ++q;
        if(*q) {
            const std::string before(s,q);
            return (before.empty() ? 0 : width(before.c_str(),font))+(*q=='"' ? quote_width(font) : drawn_width(*q))+(q[1] ? width(q+1,font) : 0);
        }
        put(s);return (int)call(fn_width,text,font>>8,0,0);
    }
    // D20K: each glyph packet the text call between `before` and `after` added.
    // The ring (cursor glyph_next, start +4, end +8) is shared with the world
    // draw and does not restart per frame: 0x8008b210 moves the cursor to the
    // start when a packet would pass the end, so a string may continue at the
    // start. Skipping such a string left it undimmed (or gold) for that frame:
    // the grayed rows blinked as the wrap point drifted through them.
    template<class F> static void each_glyph(uint32_t before,uint32_t after,int kind,F f) {
        const uint32_t start=psx_mod_read_word(glyph_next+4),end=psx_mod_read_word(glyph_next+8);
        uint32_t n=0;
        if(after>=before) n=(after-before)/glyph_size;
        else if(before<=end && after>=start) n=(end-before)/glyph_size+(after-start)/glyph_size;
        if(n>128) return; // not one string's glyphs: leave them
        if(after>=before) {for(uint32_t p=before;p<after;p+=glyph_size) f(p);return;}
        ++glyph_wraps[kind];
        for(uint32_t p=before;p+glyph_size<=end;p+=glyph_size) f(p);
        for(uint32_t p=start;p<after;p+=glyph_size) f(p);
    }
    // D19N: text drawn dimmer: the modulation of the glyph packets just added.
    void say_dim(const char* s,int x,int y,uint32_t flags) {
        const uint32_t before=psx_mod_read_word(glyph_next);
        say(s,x,y,flags);
        each_glyph(before,psx_mod_read_word(glyph_next),0,[](uint32_t p) {
            if(psx_mod_read_byte(p+7)==0x2c) for(uint32_t c=4;c<7;++c) psx_mod_write_byte(p+c,dim_level);
        });
    }
    // D20L: a game string with its glyphs' color multiplier set (128 is
    // neutral, 255 about doubles a channel): the text call's dark red, brightened.
    void say_id_tint(int id,int x,int y,uint32_t flags,uint8_t r,uint8_t gr,uint8_t b) {
        const uint32_t before=psx_mod_read_word(glyph_next);
        say_id(id,x,y,flags);
        each_glyph(before,psx_mod_read_word(glyph_next),0,[r,gr,b](uint32_t p) {
            if(psx_mod_read_byte(p+7)==0x2c) {psx_mod_write_byte(p+4,r);psx_mod_write_byte(p+5,gr);psx_mod_write_byte(p+6,b);}
        });
    }
    // D19G: text in another CLUT row of the font's column (the call offers
    // gold, blue and red): shift the CLUT of the glyph packets it just added.
    void say_clut(const char* s,int x,int y,uint32_t flags,int clut_delta) {
        const uint32_t before=psx_mod_read_word(glyph_next);
        say(s,x,y,flags);
        each_glyph(before,psx_mod_read_word(glyph_next),1,[clut_delta](uint32_t p) {
            psx_mod_write_half(p+14,(uint16_t)(psx_mod_read_half(p+14)+clut_delta));
        });
    }
    // D19J: the prompt helper itself, with a text id, as the title pages call it.
    void prompt_id(Icon icon,int x,int y,int id) {
        // D19Z: under the pointer, the same prompt drawn by ours with its label blue.
        if(hover_kind==(int)Hot::Prompt && hover_index==(int)icon && icon!=icon_select) {prompt(icon,text_of(id).c_str(),x,y);return;}
        call(fn_prompt,(uint32_t)icon,(uint32_t)x,(uint32_t)y,(uint32_t)id);
        const uint32_t s=psx_mod_read_word(strings+4u*(uint32_t)id);
        if(icon!=icon_select && s>=0x80010000u && s<0x80200000u) hot_prompt(icon,(int)call(fn_width,s,0,0,0),x,y);
    }
    // D19Z: a prompt's pointer target: its button and label (SELECT does nothing).
    // A PC key wider than the 16-texel button grows to the left (pc_icon).
    static void hot_prompt(Icon icon,int w,int x,int y) {
        if(icon==icon_select) return;
        const PromptArt* a=prompt_art_for((unsigned)icon,prompt_set());
        const int extra=a && a->width>16 ? a->width-16 : 0;
        hot_add(Hot::Prompt,x-w/2-29-extra,y-5,x+(w+1)/2+3,y+15,(int)icon);
    }
    // The prompt helper 0x8008411c with our own label: button left of the
    // centered small-font label.
    void prompt(Icon icon,const char* label,int x,int y) {
        const int w=width(label,font_small);
        call(fn_sprite,sprites+16*icon,(uint32_t)(x-w/2-26),(uint32_t)(y-3),0,100);
        pc_icon(icon);
        const bool lit=hover_kind==(int)Hot::Prompt && hover_index==(int)icon && icon!=icon_select; // D19Z
        say(label,x,y,font_small|centre|(lit?blue:0));
        hot_prompt(icon,w,x,y);
    }
    // ---- D19F2: our menu art (sliders, scroll bar) and steel headings ----
    // A piece is drawn by the sprite call from a record of our own (CLUT, w, h,
    // VRAM x, y, flags) in the text buffer's tail; the art and palettes are
    // loaded once a page by art_flush, linked last so the GPU runs it first.
    // Within OT slot 0 the first primitive added is drawn last (on top).
    bool art_used=false,heading_used=false,desc_used=false;uint16_t heading_source=0;
    int units(int texels) {return texels*(int16_t)psx_mod_read_half(0x800d22a4)/320;}
    void art(const MenuArt& a,int x,int y,bool blue,int w=-1,int h=-1) {
        if(!ok) return;
        const uint32_t rec=text+0x68;
        psx_mod_write_half(rec,(uint16_t)((blue?menu_blue_clut_y:menu_clut_y)<<6|menu_clut_x>>4));
        psx_mod_write_byte(rec+2,(uint8_t)(w<0?a.w:w));psx_mod_write_byte(rec+3,(uint8_t)(h<0?a.h:h));
        psx_mod_write_word(rec+4,a.x);psx_mod_write_word(rec+8,a.y);psx_mod_write_word(rec+12,0);
        call(fn_sprite,rec,(uint32_t)x,(uint32_t)y,0,100);
        art_used=true;
    }
    // A slider from x0 to x1 (menu units) on the text row at y: the knob first
    // (on top), then the filled track up to it and the empty groove after.
    void slider(int x0,int x1,int y,int lo,int hi,int v,bool blue) {
        const int gw=(int16_t)psx_mod_read_half(0x800d22a4);
        if(gw<=0) return;
        const int T=(x1-x0)*320/gw;
        if(T<16) return;
        const int K=2+(hi>lo?(int)((long long)(std::clamp(v,lo,hi)-lo)*(T-6)/(hi-lo)):0);
        art(art_knob,x0+units(K-3),y-2,blue);
        const int ty=y+1;
        // D19Z: both caps before the track, so they lie on top of it: the
        // track then runs a texel under the right cap and a unit under the
        // left one, and the rounding of texels to units can never open a seam
        // at either end (the right cap used to sit under the last run, which
        // stopped exactly at its edge).
        art(K>=T-4?art_cap_right_full:art_cap_right_empty,x0+units(T-3),ty,blue);
        art(K>2?art_cap_left_full:art_cap_left_empty,x0,ty,blue);
        for(int t=2;t<T-3;) {
            const bool full=t<K;
            // runs of at most 15 texels (+1 overlap): the sample never reaches
            // the next cell's first column
            int end=std::min(t+14,T-3);
            if(full) end=std::min(end,K);
            if(end<=t) end=t+1;
            // one texel of overlap so the scaled runs never leave a gap
            art(full?art_track_full:art_track_empty,x0+units(t)-(t==2?1:0),ty,blue,std::min(15,end-t+1));
            t=end;
        }
    }
    // A scroll bar centered on cx from ytop to ybot: the Up/Down keys at its
    // ends, a groove between and a thumb sized to the visible share.
    void scroll_bar(int cx,int ytop,int ybot,int first,int visible,int count) {
        art(art_arrow_up,cx-units(5),ytop,false);
        art(art_arrow_down,cx-units(5),ybot-7,false);
        const int g0=ytop+9,g1=ybot-9,len=g1-g0;
        // D19Z: the arrows step, the groove and thumb drag.
        hot_add(Hot::ScrollUp,cx-units(9),ytop-3,cx+units(9),g0,0);
        hot_add(Hot::ScrollDown,cx-units(9),g1,cx+units(9),ybot+3,0);
        hot_add(Hot::ScrollBar,cx-units(9),g0,cx+units(9),g1,0,g0,g1,visible,count,first);
        if(len<10 || count<=0) return;
        const int th=std::clamp(len*visible/std::max(count,1),8,len);
        const int pos=count>visible?(len-th)*first/(count-visible):0;
        const int gx=cx-units(3),y0=g0+pos;
        art(art_thumb_top,gx,y0,false);
        for(int y=y0+3;y<y0+th-4;++y) art(art_thumb_mid,gx,y,false,-1,1);
        art(art_thumb_bottom,gx,y0+th-4,false);
        for(int y=g0;y<g1;y+=7) art(art_groove,gx,y,false,-1,std::min(7,g1-y));
    }
    // Text in a project palette: the lettering's own palette recolored by
    // brightness (art_flush builds it from live VRAM). D19B: section headings
    // in Stats beige (the D20I LEVEL STATS values), descriptions in the D19F2 silver.
    void say_recoloured(const char* s,int x,int y,uint32_t flags,uint16_t clut_x,uint16_t clut_y) {
        const uint32_t before=psx_mod_read_word(glyph_next);
        say(s,x,y,flags);
        each_glyph(before,psx_mod_read_word(glyph_next),1,[this,clut_x,clut_y](uint32_t p) {
            if(!heading_source) heading_source=psx_mod_read_half(p+14);
            psx_mod_write_half(p+14,(uint16_t)(clut_y<<6|clut_x>>4));
        });
    }
    void say_heading(const char* s,int x,int y,uint32_t flags) {say_recoloured(s,x,y,flags,heading_clut_x,heading_clut_y);heading_used=true;}
    void say_desc(const char* s,int x,int y,uint32_t flags) {say_recoloured(s,x,y,flags,desc_clut_x,desc_clut_y);desc_used=true;}
    void art_flush() {
        if(!ok || (!art_used && !heading_used && !desc_used)) return;
        uint16_t steel[16]{},desc[16]{};
        bool steel_ok=false,desc_ok=false;
        if((heading_used || desc_used) && heading_source) if(const uint16_t* vram=gpu_get_vram()) {
            const uint16_t* gold=vram+(heading_source>>6)*1024+(heading_source&63)*16;
            for(int i=0;i<16;++i) {
                const uint16_t c=gold[i];
                if(!(c&0x7fffu)) {steel[i]=desc[i]=c;continue;}
                const int lum=std::clamp(((c&31)*3+((c>>5)&31)*6+((c>>10)&31))*14/(31*10),1,14);
                steel[i]=(uint16_t)(k_heading_ramp[lum]|(c&0x8000u));
                desc[i]=(uint16_t)(k_desc_ramp[lum]|(c&0x8000u));
            }
            steel_ok=heading_used;desc_ok=desc_used;
        }
        const unsigned block=menu_block_words*menu_block_rows/2;
        const unsigned words=1+(art_used?3+block+2*(3+8):0)+(steel_ok?3+8:0)+(desc_ok?3+8:0)+1;
        uint32_t load=psx_mod_read_word(glyph_next);
        const uint32_t start=psx_mod_read_word(glyph_next+4),end=psx_mod_read_word(glyph_next+8);
        if(end<load+4*words) load=start;
        if(load<0x80010000u || load+4*words>0x80200000u || end<start+4*words) return;
        psx_mod_write_word(glyph_next,load+4*words);
        uint32_t a=load;
        auto put=[&](uint32_t v) {psx_mod_write_word(a,v);a+=4;};
        auto palette=[&](uint16_t x,uint16_t y,const uint16_t* c) {
            put(0xa0000000u);put((uint32_t)y<<16|x);put(1u<<16|16u);
            for(int i=0;i<16;i+=2) put((uint32_t)c[i+1]<<16|c[i]);
        };
        put((words-1)<<24|0xffffffu);
        if(art_used) {
            put(0xa0000000u);put((uint32_t)menu_cell_y<<16|menu_cell_x);put((uint32_t)menu_block_rows<<16|menu_block_words);
            for(unsigned i=0;i<block;++i) put((uint32_t)k_menu_block[2*i+1]<<16|k_menu_block[2*i]);
            palette(menu_clut_x,menu_clut_y,k_menu_clut);
            palette(menu_clut_x,menu_blue_clut_y,k_menu_blue_clut);
        }
        if(steel_ok) palette(heading_clut_x,heading_clut_y,steel);
        if(desc_ok) palette(desc_clut_x,desc_clut_y,desc);
        put(0x01000000u);
        call(0x8002bc18,0,load,0,0);
        art_used=heading_used=desc_used=false;
    }
    // D19F: the prompt button 0x8008b678 just added (the last 40-byte packet
    // of the ring at 0x800d67a8, a POLY_FT4 in the HUD sheet's texture page)
    // drawn as its PC key: the cell's UVs and the shared palette, the quad
    // widened for an 18-texel key, and a CPU-to-VRAM load of the cell and
    // palette linked after it in OT slot 0, so the GPU runs it first (the
    // D08A7 gadget art's way: nothing in VRAM has to survive a level load, a
    // savestate or a redraw worker).
    void pc_icon(unsigned record) {
        if(!ok) return;
        const PromptSet set=prompt_set();
        if(set==PromptSet::PlayStation) return;
        const PromptArt* art=prompt_art_for(record,set);
        const uint16_t* clut=set==PromptSet::Xbox?k_xbox_clut:k_prompt_clut;
        if(!art) return;
        const uint32_t p=psx_mod_read_word(glyph_next)-glyph_size;
        if(p<0x80010000u || p+glyph_size>0x80200000u) return;
        if((psx_mod_read_byte(p+7)&0xfcu)!=0x2c || psx_mod_read_half(p+0xe)!=psx_mod_read_half(sprites+16*record)) return;
        const uint8_t u0=(uint8_t)((art->cell_x%64)*4),u1=(uint8_t)(u0+art->width);
        const uint8_t v0=(uint8_t)(prompt_cell_y%256),v1=(uint8_t)(v0+16);
        const uint8_t uv[8]={u0,v0,u1,v0,u0,v1,u1,v1};
        for(unsigned i=0;i<4;++i) {psx_mod_write_byte(p+0xc+8*i,uv[2*i]);psx_mod_write_byte(p+0xd+8*i,uv[2*i+1]);}
        psx_mod_write_half(p+0xe,(uint16_t)(prompt_clut_y<<6|prompt_clut_x>>4));
        // A wider key grows to the left, so the gap to its label stays the original's.
        if(art->width!=16) for(uint32_t xo:{0x8u,0x18u}) {
            const int16_t left=(int16_t)psx_mod_read_half(p+xo),right=(int16_t)psx_mod_read_half(p+xo+8);
            psx_mod_write_half(p+xo,(uint16_t)(right-(right-left)*art->width/16));
        }
        // The load: tag, A0 cell (3 + 8 words a VRAM word column), A0 palette
        // (3 + 8), texture-cache clear; from the same ring, back to its start
        // when it would pass the end.
        const unsigned cell_words=8u*art->words,words=1+3+cell_words+3+8+1;
        uint32_t load=psx_mod_read_word(glyph_next);
        const uint32_t start=psx_mod_read_word(glyph_next+4),end=psx_mod_read_word(glyph_next+8);
        if(end<load+4*words) load=start;
        if(load<0x80010000u || load+4*words>0x80200000u || end<start+4*words) return;
        psx_mod_write_word(glyph_next,load+4*words);
        uint32_t a=load;
        auto put=[&](uint32_t v) {psx_mod_write_word(a,v);a+=4;};
        put((words-1)<<24|0xffffffu);
        put(0xa0000000u);put((uint32_t)prompt_cell_y<<16|art->cell_x);put(16u<<16|art->words);
        for(unsigned i=0;i<cell_words;++i) put((uint32_t)art->cell[2*i+1]<<16|art->cell[2*i]);
        put(0xa0000000u);put((uint32_t)prompt_clut_y<<16|prompt_clut_x);put(1u<<16|16u);
        for(unsigned i=0;i<16;i+=2) put((uint32_t)clut[i+1]<<16|clut[i]);
        put(0x01000000u);
        call(0x8002bc18,0,load,0,0);
    }
    // D19Z12: 16-bit pixels loaded into VRAM at (x, y), w x h, as packets in
    // the glyph ring linked into this image's list (a packet holds at most 255
    // words, so a few rows each). Linked after a draw, they load before it.
    void vram_load(const uint16_t* px,int x,int y,int w,int h) {
        if(!ok || w<=0 || (w&1)) return;
        const int rows=std::max(1,std::min(h,(255-3)*2/w));
        for(int r=0;r<h && ok;r+=rows) {
            const int n=std::min(rows,h-r);
            const unsigned data=(unsigned)(n*w/2),words=1+3+data;
            uint32_t load=psx_mod_read_word(glyph_next);
            const uint32_t start=psx_mod_read_word(glyph_next+4),end=psx_mod_read_word(glyph_next+8);
            if(end<load+4*words) load=start;
            if(load<0x80010000u || load+4*words>0x80200000u || end<start+4*words) return;
            psx_mod_write_word(glyph_next,load+4*words);
            uint32_t a=load;
            auto put=[&](uint32_t v) {psx_mod_write_word(a,v);a+=4;};
            put((words-1)<<24|0xffffffu);
            put(0xa0000000u);put((uint32_t)(y+r)<<16|(uint32_t)x);put((uint32_t)n<<16|(uint32_t)w);
            const uint16_t* p=px+r*w;
            for(unsigned i=0;i<data;++i) put((uint32_t)p[2*i+1]<<16|p[2*i]);
            call(0x8002bc18,0,load,0,0);
        }
    }
    // D19AG: a gamepad-list glyph or device icon (pad_art, prompt_icons.inc),
    // drawn as the prompts are: the sprite call from a record of our own, then
    // a load of its cell and palette linked after it, so the GPU loads it just
    // before drawing it. Every piece shares one scratch cell. dim: the palette
    // darkened (the unpicked device icon).
    void pad_piece(int id,int x,int y,bool dim=false) {
        if(!ok || id<0 || id>=pa_count) return;
        const PadArt& art=pad_art[id];
        const uint32_t rec=text+0x68;
        const uint16_t clut_id=(uint16_t)(prompt_clut_y<<6|prompt_clut_x>>4);
        psx_mod_write_half(rec,clut_id);
        psx_mod_write_byte(rec+2,(uint8_t)art.w);psx_mod_write_byte(rec+3,(uint8_t)art.h);
        psx_mod_write_word(rec+4,pad_cell_x);psx_mod_write_word(rec+8,pad_cell_y);psx_mod_write_word(rec+12,0);
        call(fn_sprite,rec,(uint32_t)x,(uint32_t)y,0,100);
        if(!ok) return;
        const uint32_t p=psx_mod_read_word(glyph_next)-glyph_size;
        if(p<0x80010000u || p+glyph_size>0x80200000u) return;
        if((psx_mod_read_byte(p+7)&0xfcu)!=0x2c || psx_mod_read_half(p+0xe)!=clut_id) return;
        const unsigned halves=art.h*art.words,cell_words=(halves+1)/2,words=1+3+cell_words+3+8+1;
        uint32_t load=psx_mod_read_word(glyph_next);
        const uint32_t start=psx_mod_read_word(glyph_next+4),end=psx_mod_read_word(glyph_next+8);
        if(end<load+4*words) load=start;
        if(load<0x80010000u || load+4*words>0x80200000u || end<start+4*words) return;
        psx_mod_write_word(glyph_next,load+4*words);
        uint32_t a=load;
        auto put=[&](uint32_t v) {psx_mod_write_word(a,v);a+=4;};
        put((words-1)<<24|0xffffffu);
        put(0xa0000000u);put((uint32_t)pad_cell_y<<16|pad_cell_x);put((uint32_t)art.h<<16|art.words);
        for(unsigned i=0;i<cell_words;++i) put((uint32_t)(2*i+1<halves ? art.cell[2*i+1] : 0)<<16|art.cell[2*i]);
        uint16_t clut[16];
        for(int i=0;i<16;++i) {
            const uint16_t c=art.clut[i];
            if(!dim || !c) {clut[i]=c;continue;}
            const int r=(c&31)*42/100,g=((c>>5)&31)*42/100,b=((c>>10)&31)*42/100;
            clut[i]=(uint16_t)((r|g<<5|b<<10) ? (r|g<<5|b<<10) : 0x8000u);
        }
        put(0xa0000000u);put((uint32_t)prompt_clut_y<<16|prompt_clut_x);put(1u<<16|16u);
        for(unsigned i=0;i<16;i+=2) put((uint32_t)clut[i+1]<<16|clut[i]);
        put(0x01000000u);
        call(0x8002bc18,0,load,0,0);
    }
    // A pad code's glyph in the connected pad's own look: a PlayStation pad's
    // face buttons are the disc's own sprites; everything else is ours.
    void pad_glyph(int code,int x,int y) {
        const PromptDevice type=input_pad_type();
        if(type==PromptDevice::PlayStation && code>=1 && code<=4) {
            static const unsigned disc[]={0,6,5,7,4};   // Cross, Circle, Square, Triangle
            call(fn_sprite,sprites+16*disc[code],(uint32_t)x,(uint32_t)y,0,100);
            return;
        }
        pad_piece(pad_glyph_art(code,type),x,y);
    }
};
void click_learn(Guest& g) {
    if(menu_click_known() || click_learn_tries>=3) return;
    if(psx_mod_read_word(snd_ready)!=7 || !psx_mod_read_word(snd_effects) || !sound_descriptor(1)) return;
    ++click_learn_tries;
    const uint32_t effects=psx_mod_read_word(snd_effects);
    SpuDebugInfo before{},after{};spu_debug_info(&before);
    psx_mod_write_word(snd_effects,1);
    g.call(fn_sound,1,0,0,0);
    psx_mod_write_word(snd_effects,effects);
    spu_debug_info(&after);
    SpuGlobalState gs{};spu_get_global_state(&gs);
    if(after.key_on_count!=before.key_on_count+1 || !gs.kon_latch) return;
    int voice=0;while(!(gs.kon_latch&(1u<<voice))) ++voice;
    SpuVoiceState vs{};spu_get_voice_state(voice,&vs);
    if(vs.vol_ctrl_l || vs.vol_ctrl_r) return;   // not the silent call's voice
    MenuClickVoice v;
    v.addr=((uint32_t)(vs.start_lo&~1u))<<3;v.pitch_min=v.pitch_max=vs.pitch;
    v.adsr_lo=vs.adsr_lo;v.adsr_hi=vs.adsr_hi;
    spu_ram_peek(v.addr,v.signature,sizeof v.signature);
    menu_click_learned(v);
    if(std::getenv("DNTTK_MENU_TRACE")) std::fprintf(stderr,"[TTK menu] D19AJ move sound learned: voice %d addr %05x pitch %04x adsr %04x %04x reverb %d (on %d)\n",voice,v.addr,vs.pitch,vs.adsr_lo,vs.adsr_hi,(int)((gs.eon>>voice)&1),(int)gs.reverb_on);
}
struct Geometry {int x0,y0,w,h;};
Geometry read_geometry() {
    return {(int16_t)psx_mod_read_half(geometry),(int16_t)psx_mod_read_half(geometry+2),
            (int16_t)psx_mod_read_half(geometry+4),(int16_t)psx_mod_read_half(geometry+6)};
}
// Prompt row at the original's y. OPTIONS: its three, w/4 apart. Settings:
// GAME SETTINGS' four (SELECT -3w/8, CHANGE 5 - w/8, CONFIRM w/8 - 5, CANCEL
// 3w/8), and DEFAULT on the heading line in the CANCEL column.
void prompts(Guest& g,const Geometry& geo,bool settings) {
    const int y=-geo.y0-(geo.h>>4)-19;
    if(!settings) {
        g.prompt(icon_select,"SELECT",-geo.w/4,y);
        g.prompt(icon_cross,"CONFIRM",0,y);
        g.prompt(icon_triangle,back_label,geo.w/4,y);
        return;
    }
    const int eighth=geo.w/8;
    g.prompt(icon_select,"SELECT",-3*eighth,y);
    g.prompt(icon_change,"CHANGE",5-eighth,y);
    g.prompt(icon_cross,"CONFIRM",eighth-5,y);
    g.prompt(icon_triangle,"CANCEL",3*eighth,y);
    g.prompt(icon_square,"DEFAULT",3*eighth,geo.y0+(171*geo.h>>11)+3);
}
void draw_options(Guest& g,const Geometry& geo) {
    // The handler's 19-line spacing, centered where its three were.
    const int y=(geo.h-57)/2+geo.y0-19*(option_rows()-3)/2;
    for(int i=0;i<option_rows();++i) {
        g.say(options_items[i].label,0,y+19*i,font_menu|centre|(i==cursor?blue:0));
        const int w=g.width(options_items[i].label,font_menu);
        hot_band(Hot::Row,i,-w/2,w-w/2,y+19*i,19,menu_text_h);
    }
    prompts(g,geo,false);
}
void wrap(Guest& g,const char* text,int max,std::vector<std::string>& lines) {
    std::string line,word;
    auto flush=[&]{
        const std::string t=line.empty()?word:line+" "+word;
        if(!line.empty() && g.width(t.c_str(),font_small)>max) {lines.push_back(line);line=word;}
        else line=t;
        word.clear();
    };
    for(const char* p=text;;++p) {
        if(*p==' ' || !*p) {if(!word.empty()) flush();if(!*p) break;}
        else word+=*p;
    }
    if(!line.empty()) lines.push_back(line);
}
// D19N: the value a row shows now (the draft on the open screen).
const char* value_of(const char* key) {
    for(size_t s=0;s<screens.size();++s) for(size_t i=0;i<screens[s].rows.size();++i) {
        const Row& r=screens[s].rows[i];
        if(r.key && !r.slider && !r.link && !std::strcmp(r.key,key)) return r.choices[(int)s==screen ? draft[s][i] : committed[s][i]].env;
    }
    return "";
}
// D19N: what a row needs to have an effect, or null. Such a row stays
// changeable; it is drawn gray and its description says what it needs.
const char* needs(const Row& r) {
    if(!r.key) return nullptr;
    const std::string k=r.key;
    auto is=[](const char* key,const char* v) {return !std::strcmp(value_of(key),v);};
    if((k=="shoulder" || k=="camera_distance" || k=="weapon_aim") && is("camera","original")) return "NEEDS CAMERA INDEPENDENT, IN ADVANCED";
    if(k=="crosshair" && is("red_dot","1")) return "RED DOT ON HIDES THE MODERN CROSSHAIR";
    if(k=="crosshair" && is("weapon_aim","original")) return "NEEDS WEAPON AIM VIEW, IN ADVANCED";
    if((k=="internal_scale" || k=="geometry_precision" || k=="texture_precision") && is("renderer","software")) return "NEEDS BACKEND OPENGL, IN ADVANCED";
    // D41V: the lighting works at both draw distances (the light camera and
    // rooms come from the game's own walk at ORIGINAL, host_visibility.inc).
    // D41AD: LIGHTING ENHANCED draws no live shadows (the budget mode).
    if(k=="shadow_edges" && is("dynamic_lights","on")) return "NEEDS LIGHTING RELIT: ENHANCED HAS NONE";
    // D08A44: the look is drawn by Polymorph (present lookup, creature remap).
    if(k=="night_vision_look" && is("world_renderer","classic")) return "NEEDS RENDERER POLYMORPH, IN ADVANCED";
    // D53B: with DUKE TALK OFF Duke never speaks: VOICE ONLY is an OFF, and
    // SPEECH is muted (every speech line goes through the one say 0x8006cad8 /
    // line table 0x800c0dac; no other speaker was found, note 531).
    if(k=="idle_animations" && is("idle_animations","voice") && is("duke_talk","off")) return "VOICE ONLY IS SILENT: DUKE TALK IS OFF, IN SOUND";
    // D19Z14: what the motion code asks (note 690): stand_setting() is JUMP
    // MANUAL; pushing, grabbing and steering in the air read the modern
    // controls' input, as mantle_style() does; the steered fall is EDUKE32's.
    const bool assisted=is("jump","assisted"), legacy=is("scheme","legacy");
    if((k=="standing_jump" || k=="jump_weight" || k=="jump_momentum") && assisted) return "NEEDS JUMP MANUAL";
    if(k=="walk" && !legacy && is("camera","original")) return "NEEDS CAMERA INDEPENDENT, IN ADVANCED";
    if(k=="ground") {
        if(legacy) return "NEEDS CONTROL SCHEME MODERN";
        if(is("camera","original")) return "NEEDS CAMERA INDEPENDENT, IN ADVANCED";
    }
    if(k=="air_push" || k=="high_ledges" || k=="grab" || k=="grab_reach") {
        if(legacy) return assisted ? "NEEDS CONTROL SCHEME MODERN AND JUMP MANUAL" : "NEEDS CONTROL SCHEME MODERN";
        if(assisted) return "NEEDS JUMP MANUAL";
    }
    if((k=="mantle" || k=="shimmy" || k=="walk") && legacy) return "NEEDS CONTROL SCHEME MODERN";
    if(k=="jetpack_fall") {
        const bool classic=is("jetpack","classic");
        if(legacy) return classic ? "NEEDS CONTROL SCHEME MODERN AND JETPACK EDUKE32" : "NEEDS CONTROL SCHEME MODERN";
        if(classic) return "NEEDS JETPACK EDUKE32";
    }
    if(k=="sound_speech" && is("duke_talk","off")) return "MUTED: DUKE TALK IS OFF";
    return nullptr;
}
// D19Z14: a row's description; PLAY STYLE has one a choice, and so has GRAB (D24W5).
// The smooth rates end at 240: what goes over it says so, DISPLAY only on a monitor that does.
const char* frame_rate_desc(const char* value,double display_hz) {
    if(!std::strcmp(value,"unlimited")) return "ONLY FOR TESTING: IT CAN STUTTER. PLAY WITH AUTO, OR 240 AT MOST";
    if(!std::strcmp(value,"display") && display_hz>241) return "YOUR DISPLAY RUNS OVER 240, WHICH CAN STUTTER. AUTO IS SMOOTHER";
    return nullptr;
}
const char* row_desc(const Row& r,int v) {
    static const char* const style[4]={"BUILT FOR MOUSE AND KEYBOARD. STEERED JUMPS, LONG REACH, FAST CLIMBS",
        "MODERN WITH TIGHT STARTS, STOPS AND JUMPS. CLIMBS BY ITSELF",
        "THE 1998 GAME. SLOWER AND STEADIER, AT HOME ON A D-PAD",
        "YOUR OWN MIX. IT IS KEPT WHEN YOU TRY ANOTHER STYLE"};
    if(r.key && !std::strcmp(r.key,"play_style") && v>=0 && v<4) return style[v];
    static const char* const grab[3]={"HOLD THE INTERACT KEY TO GRAB LADDERS AND LEDGES AND TO CLIMB",
        "PUSH TOWARD A LADDER, CHAIN, POLE OR LEDGE IN THE AIR TO GRAB IT",
        "AS AUTO, AND KEEP WALKING INTO A CRATE OR LEDGE TO CLIMB IT"};
    if(r.key && !std::strcmp(r.key,"grab") && v>=0 && v<3) return grab[v];
    if(r.key && !std::strcmp(r.key,"frame_rate") && v>=0 && v<int(r.choices.size()))
        if(const char* t=frame_rate_desc(r.choices[v].env,psx_mod_display_refresh_hz())) return t;
    return r.desc;
}
// D19F2: the scroll bar's center, where the SELECT scroll mark stood.
int scroll_x(const Geometry& geo) {return geo.w/2-geo.w/8+12;}
// D19AE: a test-only text audit (DNTTK_MENU_TEXT_AUDIT=<dir>). When <dir>/go
// exists at a settings draw, every row's label, values and description (and
// its NEXT LAUNCH form), every KEY BINDINGS row and hint (one line), and each extra
// "label|value|desc|hint|line<TAB>text" line of <dir>/strings.txt (line: one
// centered line across the screen) are measured in the
// menu's own font against their room: labels end at -10 and must clear the
// row's left edge, values start at +10 and must clear the scroll bar, and a
// description must wrap to at most the two lines drawn. Writes
// <dir>/report.txt (FAIL lines first), then removes go. Off in play.
void text_audit(Guest& g,const Geometry& geo) {
    static const char* dir=std::getenv("DNTTK_MENU_TEXT_AUDIT");
    if(!dir || !*dir) return;
    const std::string go=std::string(dir)+"/go";
    if(std::FILE* f=std::fopen(go.c_str(),"r")) std::fclose(f); else return;
    std::remove(go.c_str());
    const int label_room=-10-(geo.x0+12), value_room=scroll_x(geo)-g.units(12)-10, desc_room=geo.w*3/4;
    std::vector<std::string> fails, oks;
    auto add=[&](bool ok,const std::string& line) {(ok?oks:fails).push_back((ok?"ok   ":"FAIL ")+line);};
    auto label=[&](const std::string& where,const char* t) {
        const int w=g.width((std::string(t)+":").c_str(),font_small);
        add(w<=label_room,where+" label \""+t+"\" "+std::to_string(w)+"/"+std::to_string(label_room));
    };
    auto value=[&](const std::string& where,const char* t) {
        const int w=g.width(t,font_small);
        add(w<=value_room,where+" value \""+t+"\" "+std::to_string(w)+"/"+std::to_string(value_room));
    };
    auto desc=[&](const std::string& where,const std::string& t) {
        std::vector<std::string> lines;wrap(g,t.c_str(),desc_room,lines);
        int widest=0;for(const std::string& l:lines) widest=std::max(widest,g.width(l.c_str(),font_small));
        add(lines.size()<=2 && widest<=desc_room,where+" desc \""+t+"\" lines "+std::to_string(lines.size())+" widest "+std::to_string(widest)+"/"+std::to_string(desc_room));
    };
    auto hint=[&](const std::string& where,const char* t) {
        const int w=g.width(t,font_small);
        add(w<=desc_room,where+" hint \""+t+"\" "+std::to_string(w)+"/"+std::to_string(desc_room));
    };
    for(const Screen& s:screens) for(const Row& r:s.rows) {
        const std::string where=std::string(s.title)+" / "+r.label;
        if(r.heading) {const int w=g.width(r.label,font_small);add(w<=2*value_room,where+" heading "+std::to_string(w));continue;}
        label(where,r.label);
        for(const Choice& c:r.choices) value(where,c.label);
        if(r.key && (!std::strcmp(r.key,"play_style") || !std::strcmp(r.key,"grab") || !std::strcmp(r.key,"frame_rate"))) for(int v=0;v<(int)r.choices.size();++v) desc(where,row_desc(r,v));
        else desc(where,r.desc);
        if(r.key && !std::strcmp(r.key,"frame_rate")) desc(where,frame_rate_desc("display",360));
        if(!row_live(r)) desc(where,std::string(r.desc)+". NEXT LAUNCH");
    }
    for(const KeyRow& k:key_rows) {
        const std::string where=std::string("KEY BINDINGS / ")+k.label;
        if(k.action<0) continue;
        label(where,k.label);
        if(k.hint) hint(where,k.hint); // drawn as one line, above the CONFIRM line
        else desc(where,std::string(k.label)+". CONFIRM, THEN PRESS THE NEW KEY");
        // D19AG: the gamepad's list says the same in its own words.
        desc(where+" (gamepad)",std::string(k.label)+". CONFIRM, THEN PRESS A BUTTON");
        if(k.action>=0 && input_pad_fixed(Action(k.action))) {hint(where+" (gamepad)",k.label);}
    }
    // D19AG: the gamepad list's fixed lines and its longest message.
    for(const char* t:{"PRESS A BUTTON ON THE GAMEPAD.","START CANCELS, BACKSPACE CLEARS","ON A STICK. IT CANNOT BE CHANGED",
                       "CONFIRM, THEN PRESS A BUTTON","DEFAULT BUTTONS RESTORED"}) hint("KEY BINDINGS (gamepad)",t);
    value("KEY BINDINGS (gamepad)","PRESS A BUTTON");
    for(const char* t:{"THE LEFT STICK MOVES. IT CANNOT BE CHANGED","THE RIGHT STICK LOOKS. IT CANNOT BE CHANGED",
                       "PRESS A BUTTON ON THE GAMEPAD","D-PAD RIGHT WAS PREVIOUS MISSION ITEM: THAT IS ON D-PAD DOWN NOW",
                       "TRIANGLE WAS PREVIOUS MISSION ITEM: THAT HAS NO BUTTON NOW"}) desc("KEY BINDINGS (gamepad)",t);
    if(std::FILE* f=std::fopen((std::string(dir)+"/strings.txt").c_str(),"r")) {
        char line[512];
        while(std::fgets(line,sizeof line,f)) {
            std::string l=line;while(!l.empty() && (l.back()=='\n' || l.back()=='\r')) l.pop_back();
            const size_t tab=l.find('\t');if(tab==std::string::npos) continue;
            const std::string kind=l.substr(0,tab),text=l.substr(tab+1);
            if(kind=="label") label("EXTRA",text.c_str());
            else if(kind=="value") value("EXTRA",text.c_str());
            else if(kind=="hint") hint("EXTRA",text.c_str());
            else if(kind=="line") {const int w=g.width(text.c_str(),font_small);add(w<=geo.w-24,"EXTRA line \""+text+"\" "+std::to_string(w)+"/"+std::to_string(geo.w-24));}
            else desc("EXTRA",text);
        }
        std::fclose(f);
    }
    if(std::FILE* f=std::fopen((std::string(dir)+"/report.txt").c_str(),"w")) {
        std::fprintf(f,"geo %d %d %d %d label_room %d value_room %d desc_room %d\n",geo.x0,geo.y0,geo.w,geo.h,label_room,value_room,desc_room);
        for(const std::string& l:fails) std::fprintf(f,"%s\n",l.c_str());
        for(const std::string& l:oks) std::fprintf(f,"%s\n",l.c_str());
        std::fclose(f);
    }
}
void draw_settings(Guest& g,const Geometry& geo) {
    text_audit(g,geo);
    const Screen& s=screens[screen];
    const Values& v=draft[screen];
    // GAME SETTINGS: heading y0 + 171h/2048, rows from y0/2 + 10, 20 apart,
    // label right-aligned at -10, value at +10. Sliders (D19Z) the same, the
    // value first, then the bar to the rows' right edge (D19AF); FOV and
    // CAMERA DISTANCE a wide bar on the line under the label.
    g.say(s.title,0,geo.y0+(171*geo.h>>11),font_menu|centre);
    const int n=(int)s.rows.size(), vis=rows_visible(s);
    const bool tight=compact(s);
    const int spacing=tight?14:20, y0=tight?geo.y0/2-14:geo.y0/2+10;
    int slot=0, used=0, last=top-1;
    const int row_x1=scroll_x(geo)-g.units(12);
    for(int i=top;i<n && used+row_units(s,i)<=vis;++i) {
        // A two-place slider row is drawn halfway down its places.
        const int y=y0+used*spacing+(row_units(s,i)-1)*spacing/2;
        // D19AF: the page's value slot, measured once a page: the widest value
        // its inline sliders can show, so each value sits right against its
        // bar and every bar on the page starts at one place.
        static std::vector<int> number_slots;
        if(number_slots.size()!=screens.size()) number_slots.assign(screens.size(),0);
        int& number_slot=number_slots[screen];
        if(!number_slot) {
            for(const Row& rr:s.rows) {
                if(!rr.slider || view_slider(rr)) continue;
                for(int k=rr.lo;k<=rr.hi;k+=std::max(rr.step,1)) {
                    char t[32];slider_value(rr,k,t,sizeof t);
                    number_slot=std::max(number_slot,g.width(t,font_small));
                }
            }
        }
        // D19Z: the whole row (its places) is its pointer target.
        if(!s.rows[i].heading) {
            const int place=y0+used*spacing+small_text_h/2-spacing/2;
            hot_add(Hot::Row,geo.x0+12,place,row_x1,place+row_units(s,i)*spacing,i);
        }
        used+=row_units(s,i);last=i;
        const Row& r=s.rows[i];
        const uint32_t hi=i==cursor?blue:0;
        if(r.heading) {g.say_heading(r.label,0,y,font_small|centre);continue;}
        if(needs(r) && !r.slider) {
            // D19N: a row with no effect now: dimmed (its label blue under the cursor).
            const std::string label=std::string(r.label)+":";
            if(hi) g.say(label.c_str(),-10,y,font_small|right|hi);
            else g.say_dim(label.c_str(),-10,y,font_small|right);
            g.say_dim(r.choices[v[i]].label,10,y,font_small);
            continue;
        }
        if(r.slider && slot<slider_slots) {
            const uint32_t obj=slot==3 ? sound_slider : sliders+slider_size*slot;
            ++slot;
            if(!obj) continue;
            // D19Z: laid out as the other rows: the label (with a colon) in the
            // label column, the value and bar in the value column (D19AF: the
            // value first), clear of the scroll bar. The precision sliders (FOV,
            // CAMERA DISTANCE: 43-61 steps) put a wide bar on the line under
            // the label for finer control (two places, y between them).
            const char* label=tight && r.key && !std::strcmp(r.key,"mouse_sensitivity") ? "MOUSE LOOK" : r.label;
            const std::string text=std::string(label)+":";
            const bool wide=tight && view_slider(r);
            const int edge=scroll_x(geo)-g.units(12);
            // D19AF: an inline slider's value comes first, right-aligned in the
            // page's value slot, and its bar runs from just after it to the
            // rows' right edge.
            const int slot=number_slot;
            const int sx=wide ? -edge+20 : 10+slot+6;
            const int sx1=wide ? edge-g.width("ORIGINAL",font_small)-10 : edge;
            const int vx=wide ? sx1+10 : 10+slot;
            const int half=spacing/2;
            const int ly=wide ? y-half : y, sy=wide ? y+half+2 : y+2, vy=wide ? y+half : y;
            if(needs(r) && !view_slider(r)) {
                // D53B: a muted slider: dimmed label and MUTED for its bar.
                if(hi) g.say(text.c_str(),-10,ly,font_small|right|hi);
                else g.say_dim(text.c_str(),-10,ly,font_small|right);
                g.say_dim("MUTED",wide ? sx : 10,vy,font_small);
                continue;
            }
            g.say(text.c_str(),-10,ly,font_small|right|hi);
            // D19F2: our own slider at the lettering's density.
            g.slider(sx,sx1,sy,r.lo,r.hi,v[i],hi!=0);
            {   // D19Z: the track (and knob) drags; drawn above the row's target.
                const int gw=(int16_t)psx_mod_read_half(0x800d22a4);
                if(gw>0) hot_add(Hot::Slider,sx-6,sy-5,sx1+6,sy+9,i,0,0,sx,(sx1-sx)*320/gw,gw); // D19AF: within its row
            }
            char value[32];slider_value(r,v[i],value,sizeof value);
            g.say(value,vx,vy,font_small|hi|(wide?0:right));
        } else if(r.slider) {
            char value[16];std::snprintf(value,sizeof value,"%.2f",v[i]*r.scale);
            g.say((std::string(r.label)+":").c_str(),-10,y,font_small|right|hi);
            g.say(value,10,y,font_small);
        } else if(r.sound_test) {
            // D19AI: the speaker icon, underlined in the row's blue under the cursor.
            g.say((std::string(r.label)+":").c_str(),-10,y,font_small|right|hi);
            g.pad_piece(pa_dev_speaker,10,y-2);
            if(hi) g.art(MenuArt{art_track_full.x,(uint16_t)(art_track_full.y+1),14,1},10+g.units(3),y+11,true);
        } else if(r.customize) {
            // D19Z14: a page of its own, no value.
            g.say((std::string(r.label)+":").c_str(),-10,y,font_small|right|hi);
            g.say("OPEN",10,y,font_small);
        } else if(r.link) {
            // D19AG: the keyboard and the gamepad (in the connected pad's look),
            // the picked one bright, underlined in the row's blue under the cursor.
            g.say((std::string(r.label)+":").c_str(),-10,y,font_small|right|hi);
            const int icons[2]={pa_dev_keyboard,pad_device_art()};
            int x=10;
            // D19AG: under the mouse, the icon it is over stands out instead.
            const bool over=pointer_active && hover_kind==(int)Hot::Device && hover_index==i && (hover_device==0 || hover_device==1);
            const int lit=over ? hover_device : v[i];
            for(int d=0;d<2;++d) {
                const int w=g.units(20);
                g.pad_piece(icons[d],x,y-2,lit!=d);
                if((hi || over) && lit==d) g.art(MenuArt{art_track_full.x,(uint16_t)(art_track_full.y+1),14,1},x+g.units(3),y+11,true);
                hot_add(Hot::Device,x-2,y-4,x+w+2,y+12,i,d);
                x+=w+6;
            }
        } else {
            g.say((std::string(r.label)+":").c_str(),-10,y,font_small|right|hi);
            g.say(r.choices[v[i]].label,10,y,font_small);
        }
    }
    if(tight) {
        // D19F2: a scroll bar beside the list while rows are hidden.
        // D19Z: counted in first rows, so the thumb is at the end exactly when the list is.
        if(top>0 || last<n-1) g.scroll_bar(scroll_x(geo),y0-2,y0+spacing*vis-6,top,vis,settings_max_top(s)+vis);
    }
    const Row& r=s.rows[cursor];
    std::string desc=row_desc(r,v[cursor]);
    if(const char* need=needs(r)) desc=need;
    else if(!row_live(r)) desc+=". NEXT LAUNCH";
    std::vector<std::string> lines;
    wrap(g,desc.c_str(),geo.w*3/4,lines);
    const int ybase=-geo.y0-(geo.h>>4)-19-14-12*((int)std::min<size_t>(lines.size(),2)-1);
    for(size_t l=0;l<lines.size() && l<2;++l) g.say_desc(lines[l].c_str(),0,ybase+12*(int)l,font_small|centre);
    prompts(g,geo,true);
    g.art_flush();
}

// D19G: a key name; [ and ] (the menu font has no brackets) are built from
// its own glyphs, as D24C built '!' from I and a period: "[" is L (stem and
// bottom bar in one glyph, no seam) with a hyphen as its top bar; "]" is I
// with hyphen bars, the stem queued first so the top bar does not cut it.
void say_key(Guest& g,const std::string& key,int x,int y,uint32_t flags) {
    if(key=="[") {g.say("L",x,y,flags);g.say("-",x+3,y-5,flags);return;}
    if(key=="]") {g.say("I",x+6,y,flags);g.say("-",x+4,y-5,flags);g.say("-",x,y+3,flags);return;}
    g.say(key.c_str(),x,y,flags);
}
// D19G: KEY BINDINGS, laid out as the compact settings screens.
void draw_keys(Guest& g,const Geometry& geo) {
    const int hy=geo.y0+(171*geo.h>>11);
    g.say("KEY BINDINGS",0,hy,font_menu|centre);
    // D19AG: the device whose list this is, left of the heading.
    g.pad_piece(keys_pad ? pad_device_art() : pa_dev_keyboard,-g.width("KEY BINDINGS",font_menu)/2-g.units(20)-8,hy);
    const int spacing=14, y0=geo.y0/2-14;
    for(int j=0;j<key_rows_visible && top+j<key_row_count;++j) {
        const int i=top+j, y=y0+j*spacing;
        const KeyRow& k=key_rows[i];
        if(k.action<0) {g.say_heading(k.label,0,y,font_small|centre);continue;}
        hot_band(Hot::Row,i,geo.x0+12,scroll_x(geo)-g.units(12)-6,y,spacing,small_text_h); // D19Z
        g.say((std::string(k.label)+":").c_str(),-10,y,font_small|right|(i==cursor?blue:0));
        if(i==cursor && key_wait) g.say(keys_pad ? "PRESS A BUTTON" : "PRESS A KEY",10,y,font_small|blue);
        else if(keys_pad) {
            // D19AG: the pad's glyph (the sticks' rows their stick), a dash for none.
            if(input_pad_fixed(Action(k.action))) g.pad_piece(pad_fixed_art(k.action),10,y-3);
            else if(const int code=input_pad_binding(Action(k.action))) g.pad_glyph(code,10,y-3);
            else g.say("-",10,y,font_small);
        } else {
            const int code=input_binding_code(Action(k.action));
            int x=10;
            if(k.fixed) {
                g.say(code ? (std::string(k.fixed)+" /").c_str() : k.fixed,x,y,font_small);
                x+=g.width((std::string(k.fixed)+" / ").c_str(),font_small);
            }
            if(code || !k.fixed) say_key(g,key_shown(code),x,y,font_small);
        }
    }
    if(top>0 || top+key_rows_visible<key_row_count)
        g.scroll_bar(scroll_x(geo),y0-2,y0+spacing*key_rows_visible-6,top,key_rows_visible,key_row_count);
    std::string desc=key_note;
    std::vector<std::string> lines;
    if(!desc.empty()) wrap(g,desc.c_str(),geo.w*3/4,lines);
    // D19Z11: Backspace (clear) is named only while the keyboard was used last.
    else if(key_wait && keys_pad) lines={"PRESS A BUTTON ON THE GAMEPAD.",input_prompt_device()==PromptDevice::Keyboard ? "START CANCELS, BACKSPACE CLEARS" : "START CANCELS"};
    else if(key_wait) lines={"PRESS A KEY OR MOUSE BUTTON.","ESCAPE CANCELS, BACKSPACE CLEARS"};
    else if(keys_pad) {
        // D19AG: the keyboard's hints that speak of keys are left out here.
        const KeyRow& k=key_rows[cursor];
        if(input_pad_fixed(Action(k.action))) lines={k.label,"ON A STICK. IT CANNOT BE CHANGED"};
        else if(k.hint && !k.fixed && !std::strstr(k.hint,"KEY")) lines={k.hint,"CONFIRM, THEN PRESS A BUTTON"};
        else wrap(g,(std::string(k.label)+". CONFIRM, THEN PRESS A BUTTON").c_str(),geo.w*3/4,lines);
    }
    else if(key_rows[cursor].hint) lines={key_rows[cursor].hint,"CONFIRM, THEN PRESS THE NEW KEY"};
    else wrap(g,(std::string(key_rows[cursor].label)+". CONFIRM, THEN PRESS THE NEW KEY").c_str(),geo.w*3/4,lines);
    const int py=-geo.y0-(geo.h>>4)-19;
    const int ybase=py-14-12*((int)std::min<size_t>(lines.size(),2)-1);
    for(size_t l=0;l<lines.size() && l<2;++l) g.say_desc(lines[l].c_str(),0,ybase+12*(int)l,font_small|centre);
    g.art_flush();   // D19B: after the description, whose silver palette it loads
    // D19AG: waiting for a pad button, the pad's own Triangle / Y would be
    // taken as the button: CANCEL shows only as the keyboard's Escape.
    if(key_wait) {if(!keys_pad || prompt_set()==PromptSet::Keyboard) g.prompt(icon_triangle,"CANCEL",0,py);return;}
    g.prompt(icon_select,"SELECT",-geo.w/4,py);
    g.prompt(icon_cross,"CHANGE",0,py);
    g.prompt(icon_triangle,"RETURN",geo.w/4,py);
    g.prompt(icon_square,"DEFAULT",3*(geo.w/8),hy+3);
}

// ---- D19H pages ----
// The original's text height: headings at y0 + 171h/2048 in the menu font.
int heading_y(const Geometry& geo) {return geo.y0+(171*geo.h>>11);}
// ---- D19AI: SOUND TEST ----
// A prompt with its key from the pad pieces (Space, S) on the keyboard's
// prompts, placed as prompt() places a wider PC key: grown to the left.
void test_prompt(Guest& g,Icon icon,int piece,const char* label,int x,int y) {
    if(prompt_set()!=PromptSet::Keyboard || piece<0) {g.prompt(icon,label,x,y);return;}
    const int w=g.width(label,font_small), extra=g.units(pad_art[piece].w)-g.units(16);
    g.pad_piece(piece,x-w/2-26-extra,y-3);
    const bool lit=hover_kind==(int)Hot::Prompt && hover_index==(int)icon;
    g.say(label,x,y,font_small|centre|(lit?blue:0));
    hot_add(Hot::Prompt,x-w/2-29-extra,y-5,x+(w+1)/2+3,y+15,(int)icon);
}
std::string test_hex(uint32_t id) {char t[16];std::snprintf(t,sizeof t,"%04X",id);return t;}
// The ID column: a sound id in hex (the level's and the other banks'), else
// the number of the track, movie, line or cue.
std::string test_id(const TestSound& t) {
    return t.section==TestSection::Level || t.section==TestSection::Others ? test_hex(t.id) : std::to_string(t.id);
}
std::string test_group_name(int g) {
    if(g>=0x500) {const std::string n=level_name(g-0x500);return n.empty() ? "LEVEL "+std::to_string(g-0x500) : n;}
    if(g>0x300 && g<0x400) {char t[16];std::snprintf(t,sizeof t,"DISM%02d",g-0x300);return t;}
    if(g==0) return "MENU";
    if(g==0x1c) return "GADGETS";
    return (g>=8 ? "LEVEL GROUP " : "GROUP ")+std::to_string(g);
}
std::string test_secs(const TestSound& t) {char v[16];std::snprintf(v,sizeof v,"%.2f",t.secs);return v;}
std::string test_flags(const TestSound& t) {
    if(t.off) return "--X";
    return std::string(t.loop ? "L" : "-")+(t.positional ? "3" : "-")+(t.section==TestSection::Voice && t.repeats ? "R" : "-");
}
// The columns, measured from this bank's sounds in the menu's own font (once a
// page opening): ID, NAME, SECS, VOL, FLAGS and the scroll bar, centered.
void test_measure(Guest& g) {
    if(test_cols.valid) return;
    const int gap=14;
    int id=g.width("ID",font_small), name=g.width("NAME",font_small), secs=g.width("SECS",font_small);
    const int vol=std::max(g.width("VOL",font_small),g.width("100",font_small)), flags=g.width("FLAGS",font_small);
    for(const TestSound& t:test_sounds) {
        if((int)t.section!=test_section) continue;   // D19AI1: this section's columns
        id=std::max(id,g.width(test_id(t).c_str(),font_small));
        name=std::max(name,g.width(t.name.empty() ? "-" : t.name.c_str(),font_small));
        if(t.timed) secs=std::max(secs,g.width(test_secs(t).c_str(),font_small));
    }
    const int bar=g.units(10), total=id+name+secs+vol+flags+4*gap+18+bar;
    TestColumns& c=test_cols;
    int x=-total/2;
    c.start=x;c.id=x+id;x+=id+gap;
    c.name=x;x+=name+gap;
    c.secs=x+secs;x+=secs+gap;
    c.vol=x+vol;x+=vol+gap;
    c.flags=x+flags/2;c.end=x+flags;
    c.bar=c.end+18+bar/2;
    c.valid=true;
}
// A small level meter left of the sound that plays: three bars of the
// slider's bright track row (gold, blue on the selected row), rising and falling.
void test_meter(Guest& g,int x,int y,bool hi) {
    const uint64_t t=SDL_GetTicks()/90;
    static const int ramp[]={3,5,7,9,7,5};
    for(int k=0;k<3;++k) {
        const int h=ramp[(t+2*k)%6];
        for(int r=0;r<h;++r) g.art(MenuArt{art_track_full.x,(uint16_t)(art_track_full.y+1),2,1},x+g.units(3*k),y+10-r,hi);
    }
}
// D19AI1: the hint's two lines for the sections past the level's bank.
// D19AI2: the levels whose bank has the sound, and the pitch the code
// plays it at where traced.
std::string test_levels_text(const TestSound& t) {
    const int n=__builtin_popcount(t.levels);
    if(n<=0) return "";
    if(n==1) return t.section==TestSection::Level ? "ONLY HERE" : "ONLY THERE";
    return n==32 ? "IN EVERY LEVEL" : "IN "+std::to_string(n)+" LEVELS";
}
std::string test_pitch_text(const TestSound& t) {
    const TestPitch* p=t.pitch;
    if(!p) return "";
    auto v=[](int x) {return (x>0 ? "+" : "")+std::to_string(x);};
    if(p->varies) return std::string(p->also_default ? "ALSO PITCH " : "PITCH ")+v(p->lo)+" TO "+v(p->hi);
    std::string s=(p->also_default ? "ALSO PITCH " : "PITCH ")+v(p->lo);
    if(p->hi!=p->lo) s+=" OR "+v(p->hi);
    return s;
}
std::string test_join(std::string a,const std::string& b) {
    if(b.empty()) return a;
    return a.empty() ? b : a+". "+b;
}
std::vector<std::string> test_hint(const TestSound& t) {
    int n=0;for(const TestSound& s:test_sounds) if(s.section==t.section) ++n;
    const std::string of=std::to_string(t.index+(t.section==TestSection::Voice ? 0 : 1))+" OF "+std::to_string(n);
    switch(t.section) {
    case TestSection::Music:
        return {"MUSIC1.IDF, CHANNEL "+std::to_string(t.channel)+", TRACK "+of,"37800 HZ STEREO. LOOPS. AT THE MUSIC LEVEL"};
    case TestSection::Movies:
        if(t.off) return {"MOVIE "+of+", "+std::to_string(t.range)+" FRAMES","NOT PLAYED IN STREAMER MODE"};   // D76
        return {"MOVIE "+of+", "+std::to_string(t.range)+" FRAMES","37800 HZ STEREO. AT THE MOVIE PLAYER LEVEL"};
    case TestSection::Voice: {
        char f[24];std::snprintf(f,sizeof f,"DISM%02d",t.group-0x300);
        std::string b=t.caller==2 ? "NO CODE FOUND THAT PLAYS IT" : t.caller==1 ? "PLAYED ONLY IN "+t.name : "PLAYED BY THE MAIN CODE";
        if(t.repeats) b+=". REPEATS";
        return {std::string(f)+", CHANNEL "+std::to_string(t.channel)+". LINE "+of,b+". AT THE SPEECH LEVEL"};
    }
    case TestSection::Recomp:
        if(t.song) return {"ADDED BY THE RECOMP, "+of+". REPLACES THE INTRO SONG","44100 HZ STEREO. AT THE MOVIE PLAYER LEVEL"};
        return {"ADDED BY THE RECOMP, "+of,"44100 HZ MONO. AT THE SOUND EFFECTS LEVEL"};
    case TestSection::Others: {
        std::string b=std::to_string(t.rate)+" HZ";
        if(t.loop) b+=". LOOPS";
        b+=t.positional ? ". 3D" : ". 2D";
        b=test_join(b,test_pitch_text(t));
        return {test_join(test_group_name(t.group)+", GROUP "+std::to_string(t.id>>12)+", SOUND "+std::to_string(t.index+1),test_levels_text(t)),b+". AT THE SOUND EFFECTS LEVEL"};
    }
    case TestSection::Level: break;
    }
    return {};
}
void draw_sound_test(Guest& g,const Geometry& geo) {
    test_measure(g);
    const TestColumns& c=test_cols;
    const int hy=heading_y(geo), eighth=geo.w/8;
    g.say("SOUND TEST",0,hy,font_menu|centre);
    test_prompt(g,icon_circle,pa_key_s,"SORT",-3*eighth,hy+3);
    g.prompt(icon_square,"STOP",3*eighth,hy+3);
    const int spacing=14, sy=geo.y0/2-16, y0=sy+spacing+16, cy=y0-16;
    // D19AI1: the sections, a row of names (the shown one lit), each a click.
    {
        const int gap=9;
        int total=0;
        for(int k=0;k<test_section_count;++k) total+=g.width(test_section_names[k],font_small)+(k ? gap : 0);
        int x=-total/2;
        for(int k=0;k<test_section_count;++k) {
            const int w=g.width(test_section_names[k],font_small);
            const bool lit=hover_kind==(int)Hot::Column && hover_index==100+k;
            if(k==test_section) g.say(test_section_names[k],x,sy,font_small|(lit?blue:0));
            else if(lit) g.say(test_section_names[k],x,sy,font_small|blue);
            else g.say_desc(test_section_names[k],x,sy,font_small);
            hot_add(Hot::Column,x-3,sy-1,x+w+3,sy+12,100+k);
            x+=w+gap;
        }
        // Its keys at the ends: Tab on the keyboard (Shift+Tab goes back), the
        // shoulder buttons on a pad.
        int left=-1,right=-1;
        switch(prompt_set()) {
        case PromptSet::Keyboard: left=pa_key_tab;break;
        case PromptSet::PlayStation: left=pa_ps_l1;right=pa_ps_r1;break;
        case PromptSet::Xbox: left=pa_xb_lb;right=pa_xb_rb;break;
        case PromptSet::Switch: left=pa_nx_l;right=pa_nx_r;break;
        }
        if(left>=0) g.pad_piece(left,-total/2-gap-g.units(pad_art[left].w),sy-3);
        if(right>=0) g.pad_piece(right,total/2+gap,sy-3);
    }
    auto column=[&](int sort,const char* label,int x,uint32_t align) {
        const bool on=sort==test_sort;
        if(on) g.say(label,x,cy,font_small|align); else g.say_desc(label,x,cy,font_small|align);
        if(sort<0) return;
        const int w=g.width(label,font_small), x0=text_left(w,x,align);
        hot_add(Hot::Column,x0-3,cy-1,x0+w+3,cy+12,sort);
    };
    column(0,"ID",c.id,right);column(1,"NAME",c.name,0);column(2,"SECS",c.secs,right);
    column(-1,"VOL",c.vol,right);column(-1,"FLAGS",c.flags,centre);
    const bool live=test_sound_live();
    for(int j=0;j<test_rows_visible && top+j<(int)test_items.size();++j) {
        const int item=test_items[top+j], y=y0+j*spacing;
        if(item<0) {g.say_heading(test_group_name(-1-item).c_str(),(c.start+c.end)/2,y,font_small|centre);continue;}
        const TestSound& t=test_sounds[test_view[item]];
        const bool sel=item==cursor;
        const uint32_t hi=sel ? blue : 0;
        auto put=[&](const std::string& text,int x,uint32_t align) {
            if(t.off && !sel) g.say_dim(text.c_str(),x,y,font_small|align);
            else g.say(text.c_str(),x,y,font_small|align|hi);
        };
        put(test_id(t),c.id,right);
        put(t.name.empty() ? "-" : t.name,c.name,0);
        put(t.off || !t.timed ? "-" : test_secs(t),c.secs,right);
        const bool table_volume=t.section==TestSection::Level || t.section==TestSection::Others;
        put(t.off || !table_volume ? "-" : std::to_string((t.volume*100+8191)/16383),c.vol,right);
        put(test_flags(t),c.flags,centre);
        if(live && test_view[item]==test_playing) test_meter(g,c.start-16,y,sel);
        hot_band(Hot::Row,item,c.start-6,c.end+6,y,spacing,small_text_h);
    }
    if((int)test_items.size()>test_rows_visible)
        g.scroll_bar(c.bar,y0-2,y0+spacing*test_rows_visible-6,top,test_rows_visible,(int)test_items.size());
    std::vector<std::string> lines;
    if(test_view.empty()) lines={test_section==(int)TestSection::Level ? "NO SOUNDS ARE LOADED HERE" : "NOTHING TO LIST HERE"};
    else if(test_sounds[test_view[cursor]].section!=TestSection::Level) lines=test_hint(test_sounds[test_view[cursor]]);
    else {
        const TestSound& t=test_sounds[test_view[cursor]];
        int n=0;for(const TestSound& s:test_sounds) if(s.group==t.group) ++n;
        std::string a=test_group_name(t.group)+", "+std::to_string(t.index+1)+" OF "+std::to_string(n);
        if(!t.off) a+=". PROGRAM "+std::to_string(t.program)+", TONE "+std::to_string(t.tone);
        if(!t.off) a=test_join(a,test_levels_text(t));   // D19AI2
        std::string b;
        if(t.off) b="SWITCHED OFF IN THIS LEVEL";
        else {
            b=std::to_string(t.rate)+" HZ";
            if(t.loop) b+=". LOOPS";
            if(!t.positional) b+=". 2D";
            else if(t.range>0) b+=". 3D, HEARD TO "+std::to_string((t.range+512)/1024)+"K";
            else b+=". 3D";
            b=test_join(b,test_pitch_text(t));   // D19AI2
        }
        lines={a,b};
    }
    const int py=-geo.y0-(geo.h>>4)-19;
    const int ybase=py-14-12*((int)lines.size()-1);
    for(size_t l=0;l<lines.size() && l<2;++l) g.say_desc(lines[l].c_str(),0,ybase+12*(int)l,font_small|centre);
    g.art_flush();
    g.prompt(icon_select,"SELECT",-3*eighth,py);
    g.prompt(icon_change,"GROUP",5-eighth,py);
    test_prompt(g,icon_cross,pa_space,"PLAY",eighth-5,py);
    g.prompt(icon_triangle,"RETURN",3*eighth,py);
}

// A centered list in the menu font, 19 apart, centered where OPTIONS' three were
// (the original's own arithmetic), plus a shift.
void draw_list(Guest& g,const Geometry& geo,int shift) {
    // D08G10: nine rows (LEVEL SELECT on a level with a briefing) sit closer.
    const int n=(int)list.size(), step=n>8 ? 17 : 19, y=(geo.h-57)/2+geo.y0-step*(n-3)/2+shift+(n>8?5:0);
    for(int i=0;i<n;++i) {
        g.say(list[i].label,0,y+step*i,font_menu|centre|(i==cursor?blue:0));
        const int w=g.width(list[i].label,font_menu);
        hot_band(Hot::Row,i,-w/2,w-w/2,y+step*i,step,menu_text_h); // D19Z
    }
}
// D19Z: a centered row of game text (or our label) as a pointer target.
void hot_id(Guest& g,int index,int id,int x,int y,uint32_t font,int spacing) {
    const int w=g.width_id(id,font);
    hot_band(Hot::Row,index,x-w/2,x+w-w/2,y,spacing,font==font_menu?menu_text_h:small_text_h);
}
void hot_label(Guest& g,int index,const char* label,int x,int y,uint32_t font,int spacing) {
    const int w=g.width(label,font);
    hot_band(Hot::Row,index,x-w/2,x+w-w/2,y,spacing,font==font_menu?menu_text_h:small_text_h);
}
bool overlay_title(const Geometry& geo,std::string text,int x,int y);
void overlay_commit();
void title_words(const Geometry& geo,int hy,bool version);   // D78
std::string text_of(int id);
// D20L: the level's name as the game shows it (D61B: a hidden level's own).
std::string level_name(int n) {
    if(n<0 || n>=32) return "";
    if(const char* hidden=ttk::hidden_level_title(unsigned(n))) return hidden;
    const int id=(int16_t)psx_mod_read_half(level_names+2*n);
    return id>0 && id<=text_last ? text_of(id) : "";
}
// The pause and briefing pages' heading. D20L: in title red, the level title
// card's font and size (overlay_title), lifted by the taller font's
// difference; the game's menu font when the TTK fonts are missing.
constexpr int title_heading_lift=4;
void level_title(Guest& g,const Geometry& geo) {
    const std::string name=level_name(level());
    if(!name.empty() && !overlay_title(geo,name,geo.x0+geo.w/2,heading_y(geo)-title_heading_lift))
        g.say(name.c_str(),0,heading_y(geo),font_menu|centre);
    overlay_commit();
}
int prompt_y(const Geometry& geo) {return -geo.y0-(geo.h>>4)-19;}
void draw_pause(Guest& g,const Geometry& geo) {
    // D08G10: a pad code's confirmation, in blue in the title's place.
    if(!pause_note.empty() && SDL_GetTicks()>=pause_note_until) pause_note.clear();
    if(pause_note.empty()) level_title(g,geo);
    else {
        const uint32_t f=g.width(pause_note.c_str(),font_menu)<=geo.w-24 ? font_menu : font_small;
        g.say(pause_note.c_str(),0,heading_y(geo),f|centre|blue);
        overlay_commit();
    }
    draw_list(g,geo,0);
    const int y=prompt_y(geo);
    g.prompt(icon_select,"SELECT",-geo.w/4,y);
    g.prompt(icon_cross,"CONFIRM",0,y);
    g.prompt(icon_triangle,"RESUME",geo.w/4,y);
}
void draw_death(Guest& g,const Geometry& geo) {
    // D42: no "N CONTINUES REMAINING" (continues are unlimited).
    draw_list(g,geo,8);
    const int y=prompt_y(geo);
    g.prompt(icon_select,"SELECT",-geo.w/8,y);
    g.prompt(icon_cross,"CONFIRM",geo.w/8,y);
}
void draw_brief(Guest& g,const Geometry& geo) {
    // The original pause screen's briefing: title, then up to ten lines from
    // x0 + w/32 + 15, 26 below the title and 15 apart, in the small font.
    level_title(g,geo);
    const int n=level(), x=geo.x0+(geo.w>>5)+15, y=heading_y(geo)+26;
    for(int i=0;i<10;++i) {
        const int id=(int16_t)psx_mod_read_half(briefings+20*n+2*i);
        if(id>0 && id<=text_last) g.say_id(id,x,y+15*i,font_small);
    }
    g.prompt(icon_triangle,"RETURN",0,prompt_y(geo));
}
void draw_ask(Guest& g,const Geometry& geo) {
    const int heading=ask_heading();
    if(heading<0) g.say(heading==-1 ? "QUIT GAME?" : heading==-2 ? "QUIT TO MENU?" : heading==-4 ? "REALLY GIVE UP?" : keys_pad ? "RESTORE DEFAULT BUTTONS?" : "RESTORE DEFAULT KEYS?",0,-40,font_menu|centre);
    else g.say_id(heading,0,-40,font_menu|centre);
    g.say_id(text_yes,0,-6,font_menu|centre|(cursor==0?blue:0));
    g.say_id(text_no,0,13,font_menu|centre|(cursor==1?blue:0));
    hot_id(g,0,text_yes,0,-6,font_menu,19);hot_id(g,1,text_no,0,13,font_menu,19); // D19Z
    const int y=prompt_y(geo);
    g.prompt(icon_select,"SELECT",-geo.w/4,y);
    g.prompt(icon_cross,"CONFIRM",0,y);
    g.prompt(icon_triangle,"CANCEL",geo.w/4,y);
}

// ---- D19J title pages: the originals' calls, arguments and order ----
bool show_headings() {return psx_mod_read_half(pause_screen)!=screen_no_titles;}
int16_t half(uint32_t a) {return (int16_t)psx_mod_read_half(a);}
// State 7 (0x80022b64): the title in two lines, the items from y -30, 15
// apart, in font 0 (blue highlighted), then SELECT and CONFIRM.
constexpr int main_title_gap=20;   // D20L: game lines between the two title lines
void draw_main(Guest& g,const Geometry& geo) {
    const int hy=heading_y(geo);
    // D20L: DUKE NUKEM / TIME TO KILL in title red, the level title card's
    // font and size (overlay_title); the game's menu font without TTK fonts.
    if(show_headings()) {
        if(!overlay_title(geo,text_of(text_title1),geo.x0+geo.w/2,hy-title_heading_lift) ||
           !overlay_title(geo,text_of(text_title2),geo.x0+geo.w/2,hy-title_heading_lift+main_title_gap))
            {g.say_id(text_title1,0,hy,font_menu|centre);g.say_id(text_title2,0,hy+19,font_menu|centre);}
    }
    title_words(geo,hy,true);   // D78
    overlay_commit();
    for(int i=0;i<(int)list.size();++i) {
        const int y=-30+15*i;
        const uint32_t f=font_small|centre|(i==cursor?blue:0);
        switch(list[i].act) {
        case Act::Load: g.say_id(text_load,0,y,f);hot_id(g,i,text_load,0,y,font_small,15);break;
        case Act::Options: g.say_id(text_options,0,y,f);hot_id(g,i,text_options,0,y,font_small,15);break;
        default: g.say(list[i].label,0,y,f);hot_label(g,i,list[i].label,0,y,font_small,15);break; // QUIT GAME; D19AK / D19AL: NEW GAME, MULTIPLAYER
        }
    }
    const int y=prompt_y(geo);
    g.prompt_id(icon_select,-(geo.w/4),y,text_select);
    g.prompt_id(icon_cross,geo.w/4,y,text_confirm);
}
// 0x80084534: SELECT, CONFIRM and RETURN, the heading at y -76, then the
// four difficulties from y -47, 19 apart.
void draw_difficulty(Guest& g,const Geometry& geo) {
    const int y=prompt_y(geo);
    g.prompt_id(icon_select,-(geo.w/4),y,text_select);
    g.prompt_id(icon_cross,0,y,text_confirm);
    g.prompt_id(icon_triangle,geo.w/4,y,text_return);
    if(show_headings()) g.say_id(text_difficulty,0,-76,font_menu|centre);
    const int cur=half(diff_cursor);
    for(int i=0;i<4;++i) {
        const int id=(int)psx_mod_read_word(diff_ids+4*i);
        g.say_id(id,0,19*i-47,font_menu|centre|(i==cur?blue:0));
        hot_id(g,i,id,0,19*i-47,font_menu,19); // D19Z
    }
}
// D19AK: SELECT AN EPISODE, as CHOOSE DIFFICULTY LEVEL (its prompts, the
// heading at -76, rows 19 apart in the menu font), the three rows centered in
// the difficulty page's four-row space (half a row lower: from -38).
void draw_episode(Guest& g,const Geometry& geo) {
    const int y=prompt_y(geo);
    g.prompt_id(icon_select,-(geo.w/4),y,text_select);
    g.prompt_id(icon_cross,0,y,text_confirm);
    g.prompt_id(icon_triangle,geo.w/4,y,text_return);
    if(show_headings()) g.say("SELECT AN EPISODE",0,-76,font_menu|centre);
    for(int i=0;i<episode_count;++i) {
        const int ry=19*i-38;
        g.say(episodes[i].name,0,ry,font_menu|centre|(i==cursor?blue:0));
        hot_label(g,i,episodes[i].name,0,ry,font_menu,19);
    }
}
// D19AL: MULTIPLAYER, the same layout with its one mode (room for more later);
// SELECT stays for consistency with the other pages.
void draw_multi(Guest& g,const Geometry& geo) {
    const int y=prompt_y(geo);
    g.prompt_id(icon_select,-(geo.w/4),y,text_select);
    g.prompt_id(icon_cross,0,y,text_confirm);
    g.prompt_id(icon_triangle,geo.w/4,y,text_return);
    if(show_headings()) g.say("MULTIPLAYER",0,-76,font_menu|centre);
    g.say("TWO PLAYER",0,-47,font_menu|centre|(cursor==0?blue:0));
    hot_label(g,0,"TWO PLAYER",0,-47,font_menu,19);
}
// 0x8008484c: four prompts w/8 apart, the heading, then LEVEL (menu font) and
// TIME, KILLS and SPLIT (font 0), labels right-aligned at 0, values from 0.
void draw_two(Guest& g,const Geometry& geo) {
    const int y=prompt_y(geo), e=geo.w/8;
    g.prompt_id(icon_select,15-3*e,y,text_select);
    g.prompt_id(icon_change,5-e,y,text_change);
    g.prompt_id(icon_cross,e-5,y,text_confirm);
    g.prompt_id(icon_triangle,3*e,y,text_cancel);
    if(show_headings()) g.say_id(text_two_heading,0,heading_y(geo),font_menu|centre);
    const int cur=half(two_cursor);
    int row=geo.y0+(geo.h-76)/2;
    // D19Z: each row (label and value) a target; a click changes its value.
    const int hx0=-(geo.w/4)-30, hx1=geo.w/4+30;
    hot_band(Hot::Row,0,hx0,hx1,row,19,menu_text_h);
    for(int i=1;i<4;++i) hot_band(Hot::Row,i,hx0,hx1,row+38+15*(i-1),15,small_text_h);
    g.say_id(text_level,0,row,font_menu|right|(cur==0?blue:0));
    g.say_id(half(two_levels+2*std::clamp<int>(half(two_level),0,5)),0,row,font_menu);
    row+=38;
    // The original's formats (0x80016e98, guarded): "%d %s" with MINUTES, "%d".
    char value[48];
    g.say_id(text_time,0,row,font_small|right|(cur==1?blue:0));
    if(const int t=half(two_time)) {
        const uint32_t s=psx_mod_read_word(strings+4u*text_minutes);
        std::string minutes;
        for(uint32_t a=s;s>=0x80010000u && s<0x80200000u && minutes.size()<20;++a) {const char ch=(char)psx_mod_read_byte(a);if(!ch) break;minutes+=ch;}
        std::snprintf(value,sizeof value,"%d %s",t,minutes.c_str());
        g.say(value,0,row,font_small);
    } else g.say_id(text_unlimited,0,row,font_small);
    row+=15;
    g.say_id(text_kills,0,row,font_small|right|(cur==2?blue:0));
    if(const int k=half(two_kills)) {std::snprintf(value,sizeof value,"%d",k);g.say(value,0,row,font_small);}
    else g.say_id(text_unlimited,0,row,font_small);
    row+=15;
    g.say_id(text_split,0,row,font_small|right|(cur==3?blue:0));
    g.say_id(half(two_split) ? text_vertical : text_horizontal,0,row,font_small);
}
// 0x80085060: the heading, PLAYER 1 and PLAYER 2 (a name blue until that
// player confirms), then CHANGE and CONFIRM, or START once both have; CANCEL.
void draw_character(Guest& g,const Geometry& geo) {
    if(show_headings()) g.say_id(text_character,0,heading_y(geo),font_menu|centre);
    const uint32_t locks=psx_mod_read_word(char_locks);
    int row=geo.y0+(geo.h-76)/2;
    if(!(locks&1u)) hot_band(Hot::Row,0,-(geo.w/4)-30,geo.w/4+30,row,19,menu_text_h); // D19Z: player 1's (the mouse's) choice
    for(uint32_t p=0;p<2;++p,row+=38) {
        g.say_id(p ? text_player2 : text_player1,0,row,font_menu|right);
        const uint32_t sel=psx_mod_read_word(char_choice+4*p);
        g.say_id((int)psx_mod_read_word(char_ids+4*(sel<6 ? sel : 0)),0,row,font_menu|(locks&(1u<<p) ? 0 : blue));
    }
    const int y=prompt_y(geo);
    const unsigned connected=input_controller_connections();
    const char* hint=input_split_keyboard() ? (!(connected&1) ? "CONNECT A GAMEPAD FOR PLAYER 2" : locks!=3 ? "KEYBOARD: PLAYER 1. FIRST GAMEPAD: PLAYER 2" : "BOTH READY - CONFIRM TO START") : connected!=3 ? "CONNECT TWO CONTROLLERS" : locks!=3 ? "CONFIRM ON EACH CONTROLLER" : "BOTH READY - CONFIRM TO START";
    g.say(hint,0,y-15,font_small|centre);
    if(locks!=3) {g.prompt_id(icon_change,-(geo.w/4),y,text_change);g.prompt_id(icon_cross,0,y,text_confirm);}
    else g.prompt_id(icon_cross,geo.x0+geo.w/3,y,text_start);
    g.prompt_id(icon_triangle,geo.w/4,y,text_cancel);
}

// ---- D19K: LOAD GAME ----
// The page's host image: the chosen slot's thumbnail (the menu font cannot
// draw a picture) and the date / warning lines in Console steel (TTK Medium
// Italic with its navy shadow, the console's set; user 2026-10-20). They are
// composed in the 4:3 menu area at 960x720, the text at 2x (a third larger
// than the console's 1x in the 480-line space, so it reads beside the menu
// font), cropped to what is drawn, and the renderer places that rectangle on the game
// picture after the guest's image. Shown while the page draws it; gone 250 ms
// after the last draw (a page left, the game resumed) or at once on a change.
constexpr int canvas_w=960, canvas_h=720, steel_set=2, steel_scale=2;
// D20L: a line may use another TTK font set and scale (the statistics title).
// D20L: a line may use another TTK font set and its own scale across and
// down (the titles: the level title card's size).
struct OverlayText {std::string text;int x,y;int set=steel_set;float sx=steel_scale,sy=steel_scale;bool smooth=false;   // smooth (D19AQ): averaged, for scales that are not whole
    bool operator==(const OverlayText& o) const {return text==o.text && x==o.x && y==o.y && set==o.set && sx==o.sx && sy==o.sy && smooth==o.smooth;}};
struct Overlay {
    int slot=-1;bool dim=false;int tx=0,ty=0,tw=0,th=0; // thumbnail, canvas pixels
    int level=-1;                                        // D08G10: a level's picture instead of a slot's
    std::vector<OverlayText> lines;                      // centered at x, top at y
    bool version=false;                                  // D78: the main menu's, with the version in the corner
    bool operator==(const Overlay& o) const {return slot==o.slot && level==o.level && dim==o.dim && tx==o.tx && ty==o.ty && tw==o.tw && th==o.th && version==o.version && lines==o.lines;}
};
std::mutex thumb_mutex;
Overlay overlay_next, overlay_shown;
// A composed overlay: ARGB pixels and their rectangle in canvas pixels.
struct OverlayImage {std::vector<uint32_t> px;int x=0,y=0,w=0,h=0;};
OverlayImage overlay_live;   // the drawn page's
std::vector<uint32_t> overlay_out;
bool overlay_on=false, overlay_valid=false;
// D19Z8: while a menu-layer variant draws, its overlay is kept here instead of shown.
bool overlay_capturing=false;
Overlay overlay_captured;
uint64_t overlay_until=0;
// D19AM: the title's ticks can come 10 to 45 fields apart over the spinner,
// and a scene's blocking load draws no page for about 1.8 s: the overlay (the
// red title) blinked out between them. In the title (game mode 0) it is kept
// up to 2.5 s, and shown only while the game mode is still the one it was
// drawn in.
uint16_t overlay_mode=0;
void thumb_hide() {std::lock_guard<std::mutex> lock(thumb_mutex);overlay_on=false;overlay_valid=false;}
bool steel_text() {return ttk_font_line_height(steel_set)>0;}
// Letter spacing one pixel wider than the console's, for dates and times.
int steel_width(const std::string& t) {
    int w=0;
    for(char c:t) {const char one[2]={c,0};w+=ttk_font_text_width(steel_set,one)+1;}
    return w>0 ? w*steel_scale : 0;
}
int canvas_x(const Geometry& geo,int x) {return (x-geo.x0)*canvas_w/geo.w;}
int canvas_y(const Geometry& geo,int y) {return (y-geo.y0)*canvas_h/geo.h;}
void overlay_thumb(int slot,bool dim,const Geometry& geo,int x,int y,int w,int h) {
    Overlay& o=overlay_next;
    o.slot=slot;o.dim=dim;o.tx=canvas_x(geo,x);o.ty=canvas_y(geo,y);
    o.tw=canvas_x(geo,x+w)-o.tx;o.th=canvas_y(geo,y+h)-o.ty;
}
// D19Z13: the picture on the save, load and level pages has the mission
// inventory's frame (D08A60, hud_frame.h) in the menu lettering's orange. A
// frame texel is a line of the 240-line picture, 3 canvas pixels, square on
// screen as the inventory's.
constexpr int frame_texel=canvas_h/240;
// D08G10: LEVEL SELECT's pictures, build-local/ttk-levels.pack: made from the
// owned disc by build_level_pictures.py (all at once, by the game itself), so
// never tracked. "TTKLVL1\0", count, width, height, then per level its index
// and RGB rows, little endian. Read once; without it the page has no pictures.
const std::vector<uint32_t>* level_picture(int n) {
    static std::vector<uint32_t> pictures[32];
    static bool tried=false;
    if(!tried) {
        tried=true;
        std::string path;
        if(const char* p=std::getenv("DNTTK_LEVEL_PICTURES")) path=p;
        else if(auto base=ttk_base_path()) {
            path=std::string(base)+"ttk-levels.pack";
#if !defined(PSX_SDL3)
            SDL_free(base);
#endif
        }
        std::ifstream file(path,std::ios::binary);
        std::vector<uint8_t> b((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
        auto word=[&](size_t o) {return uint32_t(b[o])|uint32_t(b[o+1])<<8|uint32_t(b[o+2])<<16|uint32_t(b[o+3])<<24;};
        constexpr size_t pixels=size_t(SAVESTATE_THUMB_W)*SAVESTATE_THUMB_H, record=4+3*pixels;
        if(b.size()>=20 && !std::memcmp(b.data(),"TTKLVL1\0",8) && word(12)==SAVESTATE_THUMB_W && word(16)==SAVESTATE_THUMB_H &&
           word(8)<=32 && b.size()==20+word(8)*record) {
            for(uint32_t i=0;i<word(8);++i) {
                const size_t o=20+i*record;
                const uint32_t level=word(o);
                if(level>=32) continue;
                auto& px=pictures[level];px.resize(pixels);
                for(size_t k=0;k<pixels;++k) px[k]=0xff000000u|uint32_t(b[o+4+3*k])<<16|uint32_t(b[o+5+3*k])<<8|b[o+6+3*k];
            }
        } else std::fprintf(stderr,"[TTK menu] no level pictures (ttk-levels.pack): LEVEL SELECT shows names only\n");
    }
    return n>=0 && n<32 && !pictures[n].empty() ? &pictures[n] : nullptr;
}
bool overlay_level(int n,const Geometry& geo,int x,int y,int w,int h) {
    if(!level_picture(n)) return false;
    overlay_thumb(-1,false,geo,x,y,w,h);overlay_next.level=n;
    return true;
}
void overlay_text(const Geometry& geo,const std::string& text,int x,int y) {overlay_next.lines.push_back({text,canvas_x(geo,x),canvas_y(geo,y)});}
int overlay_line_w(const OverlayText& t);
int overlay_line_h(const OverlayText& t);
// D20L: a title in TTK Big Italic, title red with its shadow (set 13, "Title
// red (project)" in the font picker), the size of the D43 level title card:
// one font pixel per game screen pixel across the 4:3 picture, 240 lines
// down; narrowed to fit the 4:3 menu area when longer. Centered on x, its
// top at y (game pixels). False when the TTK fonts are missing.
bool overlay_title(const Geometry& geo,std::string text,int x,int y) {
    if(ttk_font_line_height(TTK_FONT_LEVEL_TITLE)<=0) return false;
    for(char& c:text) c=(char)std::toupper((unsigned char)c);
    const int sw=(int16_t)psx_mod_read_half(geometry+4);
    OverlayText t{text,canvas_x(geo,x),canvas_y(geo,y),TTK_FONT_LEVEL_TITLE};
    t.sx=float(canvas_w)/float(sw>=256 && sw<=1024 ? sw : geo.w);t.sy=float(canvas_h)/240.f;
    const float fit=float(canvas_w-48)/float(std::max(1,overlay_line_w(t)));
    if(t.sx>fit) {t.sy*=fit/t.sx;t.sx=fit;}
    overlay_next.lines.push_back(t);
    return true;
}
// D08G10: a heading in a list of the small menu font: the same letters at the
// same size and place (a font pixel per game screen pixel), in the title's red.
// False without the TTK fonts. Developer: DNTTK_LIST_HEADING=steel draws them in
// Console steel (the console's set) for comparison.
bool overlay_heading(const Geometry& geo,const std::string& text,int x,int y) {
    static const int set=[]{const char* e=std::getenv("DNTTK_LIST_HEADING");return e && !std::strcmp(e,"steel") ? steel_set : (int)TTK_FONT_LIST_HEADING;}();
    if(ttk_font_line_height(set)<=0) return false;
    const int sw=(int16_t)psx_mod_read_half(geometry+4);
    OverlayText t{text,0,canvas_y(geo,y),set};
    t.sx=float(canvas_w)/float(sw>=256 && sw<=1024 ? sw : geo.w);t.sy=float(canvas_h)/240.f;
    t.x=canvas_x(geo,x)+int(overlay_line_w(t)*t.sx+0.5f)/2;
    overlay_next.lines.push_back(t);
    return true;
}
// A line's size at 1x: the steel set one pixel apart (steel_width), others as the set draws.
int overlay_line_w(const OverlayText& t) {return t.set==steel_set ? steel_width(t.text)/steel_scale+1 : ttk_font_text_width(t.set,t.text.c_str())+2;}
int overlay_line_h(const OverlayText& t) {return ttk_font_line_height(t.set)+1;}
#include "overlay_average.inc"   // D19AQ
// The slot's picture (bilinear) in its frame, an incompatible slot darkened. Then the text lines.
void overlay_compose(const Overlay& o,OverlayImage& out) {
    static uint32_t argb[SAVESTATE_THUMB_W*SAVESTATE_THUMB_H];
    // D19Z8: each slot's picture read once per save (its stamp): the menu
    // layer composes every hoverable slot's overlay, on the emulation thread.
    struct Thumb {int64_t stamp=0;bool ok=false;std::vector<uint32_t> px;};
    static Thumb thumbs[SAVESTATE_SLOTS];
    bool picture=false;
    if(const auto* px=level_picture(o.level)) {std::copy(px->begin(),px->end(),argb);picture=true;}   // D08G10
    else if(o.slot>=0 && o.slot<SAVESTATE_SLOTS) {
        Thumb& t=thumbs[o.slot];
        const int64_t stamp=slot_info[o.slot].stamp;
        if(!stamp || t.stamp!=stamp || t.px.empty()) {
            t.ok=savestate_slot_picture(o.slot,argb);
            t.px.assign(argb,argb+SAVESTATE_THUMB_W*SAVESTATE_THUMB_H);t.stamp=stamp;
        } else std::copy(t.px.begin(),t.px.end(),argb);
        picture=t.ok;
    }
    int x0=canvas_w,y0=canvas_h,x1=0,y1=0;
    auto grow=[&](int a,int b,int c,int d) {x0=std::min(x0,a);y0=std::min(y0,b);x1=std::max(x1,c);y1=std::max(y1,d);};
    namespace frame=hud_frame;
    constexpr int T=frame_texel;
    // The picture's frame in whole texels, on the texel grid.
    const int fx0=o.tx/T*T, fy0=o.ty/T*T, fw=(o.tw+T/2)/T, fh=(o.th+T/2)/T;
    if(picture) grow(fx0,fy0,fx0+fw*T,fy0+fh*T);
    for(const OverlayText& t:o.lines) {const int w=int(overlay_line_w(t)*t.sx+0.5f);grow(t.x-w/2,t.y,t.x-w/2+w,t.y+int(overlay_line_h(t)*t.sy+0.5f));}
    x0=std::max(x0,0);y0=std::max(y0,0);x1=std::min(x1,canvas_w);y1=std::min(y1,canvas_h);
    if(x1<=x0 || y1<=y0) {out.w=out.h=0;return;}
    out.x=x0;out.y=y0;out.w=x1-x0;out.h=y1-y0;
    out.px.assign(size_t(out.w)*out.h,0u);
    auto texels=[&](int ox,int oy) {return [&out,ox,oy,x0,y0](int tx,int ty,uint32_t c) {
        for(int y=0;y<frame_texel;++y) for(int x=0;x<frame_texel;++x) {
            const int px=ox+tx*frame_texel+x-x0, py=oy+ty*frame_texel+y-y0;
            if(px>=0 && py>=0 && px<out.w && py<out.h) out.px[size_t(py)*out.w+px]=c;
        }
    };};
    if(picture) {auto put=texels(fx0,fy0);frame::open_box(put,fw,fh,frame::Metal::menu);}
    // Inside the rim and its dark line; square pixels, what overhangs cut evenly.
    const int in=(frame::rim+1)*T, iw=fw*T-2*in, ih=fh*T-2*in;
    const float per=std::min(float(SAVESTATE_THUMB_W)/std::max(iw,1),float(SAVESTATE_THUMB_H)/std::max(ih,1));
    const float sx0=(SAVESTATE_THUMB_W-iw*per)/2, sy0=(SAVESTATE_THUMB_H-ih*per)/2;
    if(picture) for(int y=0;y<ih;++y) for(int x=0;x<iw;++x) {
        const int px=fx0+in+x-x0, py=fy0+in+y-y0;
        if(px<0 || py<0 || px>=out.w || py>=out.h) continue;
        uint32_t c;
        {
            const float fx=std::max(0.f,sx0+(x+0.5f)*per-0.5f), fy=std::max(0.f,sy0+(y+0.5f)*per-0.5f);
            const int ix=std::min((int)fx,SAVESTATE_THUMB_W-1), iy=std::min((int)fy,SAVESTATE_THUMB_H-1);
            const int jx=std::min(ix+1,SAVESTATE_THUMB_W-1), jy=std::min(iy+1,SAVESTATE_THUMB_H-1);
            const float ax=fx-ix, ay=fy-iy;
            c=0;
            for(int sh=0;sh<24;sh+=8) {
                auto ch=[&](int sx,int sy) {return float((argb[sy*SAVESTATE_THUMB_W+sx]>>sh)&255);};
                const float v=(ch(ix,iy)*(1-ax)+ch(jx,iy)*ax)*(1-ay)+(ch(ix,jy)*(1-ax)+ch(jx,jy)*ax)*ay;
                c|=uint32_t(std::min(255.f,v+0.5f))<<sh;
            }
            if(o.dim) c=(c>>2)&0x3f3f3fu;
        }
        out.px[size_t(py)*out.w+px]=0xff000000u|c;
    }
    // Each line at 1x, one pixel between letters, then scaled up.
    for(const OverlayText& t:o.lines) {
        const int w=overlay_line_w(t), h=overlay_line_h(t);
        const int cw=int(w*t.sx+0.5f), ch=int(h*t.sy+0.5f);
        std::vector<uint32_t> line(size_t(w)*h,0u);
        if(t.set==steel_set) ttk_font_draw_spaced(steel_set,t.text.c_str(),line.data(),w,h,0,0,1);
        else ttk_font_draw(t.set,t.text.c_str(),line.data(),w,h,0,0);
        const int left=t.x-cw/2-x0, top=t.y-y0;
        for(int y=0;y<ch;++y) for(int x=0;x<cw;++x) {
            const uint32_t c=t.smooth ? overlay_average(line,w,h,x/t.sx,(x+1)/t.sx,y/t.sy,(y+1)/t.sy) : line[size_t(std::min(h-1,int(y/t.sy)))*w+std::min(w-1,int(x/t.sx))];
            const int px=left+x, py=top+y;
            if((c>>24) && px>=0 && py>=0 && px<out.w && py<out.h) out.px[size_t(py)*out.w+px]=c;
        }
    }
}
// D78: PRESS START and the main menu say RECOMPILED under the 1998 title, in the
// letters of the first CREDITS page; the main menu also which version this is
// (ttk_version_image).
constexpr int main_title_lines=2;
void title_words(const Geometry& geo,int hy,bool version) {
    overlay_next.version=version;
    if(show_headings() && ttk_font_line_height(TTK_FONT_PANEL_TITLE)>0) {
        OverlayText t{"RECOMPILED",canvas_w/2,canvas_y(geo,hy-title_heading_lift+main_title_lines*main_title_gap)+4,TTK_FONT_PANEL_TITLE,1.5f,2.25f,true};
        overlay_next.lines.push_back(t);
    }
}
// The page drew its image: compose what changed and show it.
void overlay_commit() {
    if(overlay_capturing) {overlay_captured=overlay_next;overlay_next=Overlay{};return;}   // D19Z8
    std::lock_guard<std::mutex> lock(thumb_mutex);
    Overlay o=overlay_next;overlay_next=Overlay{};
    if(o.slot<0 && o.level<0 && o.lines.empty() && !o.version) {overlay_on=false;overlay_valid=false;return;}
    if(!overlay_valid || !(o==overlay_shown)) {overlay_compose(o,overlay_live);overlay_shown=o;overlay_valid=true;}
    overlay_mode=psx_mod_read_half(game_mode);
    overlay_on=overlay_live.w>0;overlay_until=SDL_GetTicks()+(overlay_mode==0 ? 2500 : 250);
}
// A string of the game's text table as host text.
std::string text_of(int id) {
    const uint32_t s=psx_mod_read_word(strings+4u*(uint32_t)id);
    std::string t;
    for(uint32_t a=s;s>=0x80010000u && s<0x80200000u && t.size()<40;++a) {const char ch=(char)psx_mod_read_byte(a);if(!ch) break;t+=ch;}
    return t;
}
// ---- D43: the level title card ----
// When a level starts (a new level, the next one after the statistics screen,
// RESTART LEVEL, a savestate load; not CONTINUE, which respawns in place), its
// name shows in red a little below the middle of the picture (Duke 3D's place,
// under the crosshair), as EDuke32 shows the map name: 85 tics at 30 Hz, the
// last 32 fading. The clock runs only while play does; pause and menus hold
// and hide it. Drawn by the presenter from ttk_level_title_image (TTK font
// set 13), in the game's screen pixels like the menu text (its width across
// the 4:3 picture, 240 lines down).
constexpr uint32_t level_phase=0x800ce1b0;
constexpr uint16_t phase_playing=2;
constexpr double title_total_ms=85*1000.0/30, title_fade_ms=32*1000.0/30;
struct LevelCard {bool was_playing=false, pending=false;uint32_t loads=0;double left=0;uint64_t at=0;uint64_t shown=0;} level_card;
std::mutex title_mutex;
char title_text[64];
int title_alpha=0, title_screen_w=0; // the game's screen width (the menu text's pixels)
// D43A: when the card was last published. The tick runs once per gameplay
// composition; a level exit (D36P's flare, D36Q's time slip, the statistics)
// stops calling it, and the alpha it published last stayed on screen through
// the exit and behind the statistics (a card cut off within its 2.8 s, as by
// running onto an exit pad straight after a load). The presenter now drops a
// card that is no longer being published.
uint64_t title_published_at=0;
constexpr uint64_t title_stale_ms=400;
void title_publish(const char* text,int alpha) {
    std::lock_guard<std::mutex> lock(title_mutex);
    title_published_at=SDL_GetTicks();
    if(text) std::snprintf(title_text,sizeof title_text,"%s",text);
    title_alpha=alpha;
    if(text) {const int w=(int16_t)psx_mod_read_half(geometry+4);title_screen_w=w>=256 && w<=1024 ? w : 0;}
}
// Once per gameplay composition (game_menu_frame), Modernized only.
void level_title_tick() {
    const bool playing=psx_mod_read_half(game_mode)==1 && psx_mod_read_half(level_phase)==phase_playing;
    // D43A: and the level not ending (end code 1 while it plays).
    const bool running=playing && !psx_mod_read_half(paused) && !psx_mod_read_half(0x800d2540) &&
                       psx_mod_read_byte(end_code)==1;
    const uint32_t loads=psx_mod_savestate_loads();
    if(loads!=level_card.loads) {level_card.loads=loads;level_card.pending=playing;level_card.left=0;}
    else if(playing && !level_card.was_playing) {level_card.pending=true;level_card.left=0;}
    if(!playing) {level_card.pending=false;level_card.left=0;}
    level_card.was_playing=playing;
    const uint64_t now=SDL_GetTicks();
    const double step=std::min<double>(double(now-level_card.at),100.0);
    level_card.at=now;
    if(level_card.pending && running) {
        level_card.pending=false;
        const int n=level(),id=n>=0 && n<32 ? (int16_t)half(level_names+2*n) : 0;
        const char* hidden=n>=0 ? ttk::hidden_level_title(unsigned(n)) : nullptr;   // D61B
        if(hidden || (id>0 && id<=text_last)) {
            std::string name=hidden?hidden:text_of(id);
            for(char& c:name) c=(char)std::toupper((unsigned char)c);
            if(!name.empty()) {title_publish(name.c_str(),255);level_card.left=title_total_ms;++level_card.shown;return;}
        }
    }
    if(running && level_card.left>0) level_card.left=std::max(0.0,level_card.left-step);
    // Hidden (and held) under the pause menu and other screens.
    title_publish(nullptr,!running || level_card.left<=0 ? 0 : level_card.left>=title_fade_ms ? 255 : (int)std::lround(255*level_card.left/title_fade_ms));
}
std::string slot_name(int slot) {
    const SlotInfo& s=slot_info[slot];
    if(!s.exists) return "EMPTY";
    const int id=s.named ? half(level_names+2*s.level) : 0;
    const char* hidden=s.named ? ttk::hidden_level_title(unsigned(s.level)) : nullptr;   // D61B
    const std::string name=hidden ? std::string(hidden) : id>0 && id<=text_last ? text_of(id) : "";
    return name.empty() ? "SAVED GAME" : name; // saved before D24B, or outside gameplay
}
std::string slot_time(int slot) {
    std::time_t t=std::time_t(slot_info[slot].stamp);std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm,&t);
#else
    localtime_r(&t,&tm);
#endif
    char line[32];std::strftime(line,sizeof line,"%Y-%m-%d %H:%M",&tm);
    return line;
}
// Layout A (user-approved mockup, 2026-10-20): slots on the left in the main
// menu's font, the chosen one's thumbnail and details on the right.
// D19Q: SAVE GAME is the same page with every slot open.
void draw_load(Guest& g,const Geometry& geo,bool save=false) {
    if(save) g.say("SAVE GAME",0,heading_y(geo),font_menu|centre);
    else g.say_id(text_load,0,heading_y(geo),font_menu|centre);
    const int x=-geo.w/2+36, y0=-66, spacing=14;
    for(int j=0;j<load_rows_visible && top+j<SAVESTATE_SLOTS;++j) {
        const int i=top+j, y=y0+spacing*j;
        char number[16];std::snprintf(number,sizeof number,"%02d",i+1);
        const std::string name=slot_name(i);
        hot_band(Hot::Row,i,x-4,geo.w/4+12-(84*geo.w/geo.h)/2-10,y,spacing,small_text_h); // D19Z: left of the picture
        if(i==cursor || loadable(i) || save) {
            g.say(number,x,y,font_small|(i==cursor?blue:0));
            g.say(name.c_str(),x+28,y,font_small|(i==cursor?blue:0));
        } else {g.say_dim(number,x,y,font_small);g.say_dim(name.c_str(),x+28,y,font_small);}
    }
    if(top>0 || top+load_rows_visible<SAVESTATE_SLOTS) {
        g.scroll_bar(x-26+g.units(8),y0-2,y0+spacing*load_rows_visible-6,top,load_rows_visible,SAVESTATE_SLOTS);
        g.art_flush();
    }
    // 4:3 on screen: the menu area is 4:3, so w = h * geo.w / geo.h.
    const SlotInfo& s=slot_info[cursor];
    const int cx=geo.w/4+12, th=84, tw=th*geo.w/geo.h, ty=-68;
    if(!s.exists) {
        if(save) g.say("NEW SAVE",cx,ty+th/2-4,font_small|centre);
        else g.say_dim("EMPTY",cx,ty+th/2-4,font_small|centre);
    } else {
        overlay_thumb(cursor,!s.compatible,geo,cx-tw/2,ty,tw,th);
        if(!s.compatible) {
            g.say(save ? "SAVE OVER" : "CANNOT LOAD",cx,ty+th+16,font_small|centre);
            g.say_dim("FROM ANOTHER BUILD",cx,ty+th+30,font_small|centre);
        } else {
            // D20B: a save on the statistics screen: LEVEL COMPLETE, not the era.
            if(s.complete) g.say("LEVEL COMPLETE",cx,ty+th+16,font_small|centre);
            else if(s.named && *level_era(s.level)) g.say(level_era(s.level),cx,ty+th+16,font_small|centre);
            // The save time in Console steel (the guest font without the font pack).
            if(steel_text()) overlay_text(geo,slot_time(cursor),cx,ty+th+32);
            else g.say(slot_time(cursor).c_str(),cx,ty+th+30,font_small|centre);
        }
        // D19Z: DELETE (the Delete key's DELETE SAVED GAME:, NO first) while the
        // mouse is in use.
        if(pointer_active) {
            static const char label[]="DELETE";
            const int dy=ty+th+46, w=g.width(label,font_small);
            if(hover_kind==(int)Hot::Delete) g.say(label,cx,dy,font_small|centre|blue);
            else g.say_dim(label,cx,dy,font_small|centre);
            hot_add(Hot::Delete,cx-w/2-6,dy-4,cx+w-w/2+6,dy+small_text_h+4,0);
        }
    }
    overlay_commit();
    const int py=prompt_y(geo);
    if(!load_note.empty()) g.say(load_note.c_str(),0,py-18,font_small|centre);
    g.prompt_id(icon_select,-(geo.w/4),py,text_select);
    g.prompt_id(icon_cross,0,py,text_confirm);
    g.prompt_id(icon_triangle,geo.w/4,py,text_return);
}
// D19Q: OVERWRITE THIS SAVE?, the slot's picture smaller to leave room for
// YES and NO (NO first).
void draw_save_ask(Guest& g,const Geometry& geo) {
    g.say("SAVE GAME",0,heading_y(geo),font_menu|centre);
    const int th=62, tw=th*geo.w/geo.h, ty=-76;
    overlay_thumb(cursor,!slot_info[cursor].compatible,geo,-tw/2,ty,tw,th);
    overlay_commit();
    char slot[24];std::snprintf(slot,sizeof slot,"SLOT %02d",cursor+1);
    const std::string line=slot_info[cursor].named ? std::string(slot)+" - "+slot_name(cursor) : std::string(slot);
    g.say(line.c_str(),0,ty+th+14,font_small|centre);
    g.say("OVERWRITE THIS SAVE?",0,ty+th+32,font_menu|centre);
    g.say_id(text_yes,0,ty+th+54,font_menu|centre|(save_choice==0?blue:0));
    g.say_id(text_no,0,ty+th+72,font_menu|centre|(save_choice==1?blue:0));
    hot_id(g,0,text_yes,0,ty+th+54,font_menu,18);hot_id(g,1,text_no,0,ty+th+72,font_menu,18); // D19Z
    const int py=prompt_y(geo);
    g.prompt(icon_select,"SELECT",-geo.w/4,py);
    g.prompt(icon_cross,"CONFIRM",0,py);
    g.prompt(icon_triangle,"CANCEL",geo.w/4,py);
}
// D19S: DELETE SAVED GAME: and the slot's name (no quotes, D19T1), under the
// slot's picture as OVERWRITE THIS SAVE? shows it; YES / NO with NO first.
void draw_delete_ask(Guest& g,const Geometry& geo) {
    if(delete_from==Page::Save) g.say("SAVE GAME",0,heading_y(geo),font_menu|centre);
    else g.say_id(text_load,0,heading_y(geo),font_menu|centre);
    const int th=62, tw=th*geo.w/geo.h, ty=-76;
    overlay_thumb(cursor,!slot_info[cursor].compatible,geo,-tw/2,ty,tw,th);
    char slot[24];std::snprintf(slot,sizeof slot,"SLOT %02d",cursor+1);
    const std::string name=slot_info[cursor].named ? std::string(slot)+" - "+slot_name(cursor) : std::string(slot);
    g.say("DELETE SAVED GAME:",0,ty+th+14,font_menu|centre);
    // The save's name in Console steel, as the save time on the list.
    if(steel_text()) overlay_text(geo,name,0,ty+th+34);
    else g.say(name.c_str(),0,ty+th+32,font_small|centre);
    overlay_commit();
    g.say_id(text_yes,0,ty+th+54,font_menu|centre|(delete_choice==0?blue:0));
    g.say_id(text_no,0,ty+th+72,font_menu|centre|(delete_choice==1?blue:0));
    hot_id(g,0,text_yes,0,ty+th+54,font_menu,18);hot_id(g,1,text_no,0,ty+th+72,font_menu,18); // D19Z
    const int py=prompt_y(geo);
    g.prompt(icon_select,"SELECT",-geo.w/4,py);
    g.prompt(icon_cross,"CONFIRM",0,py);
    g.prompt(icon_triangle,"CANCEL",geo.w/4,py);
}
// D08G10: LEVEL SELECT, on LOAD GAME's layout.
void draw_levels(Guest& g,const Geometry& geo) {
    g.say("LEVEL SELECT",0,heading_y(geo),font_menu|centre);
    // The longest name (MOLOCH THE GATEKEEPER) needs a little more room than a
    // save's: the list starts 10 further left, the picture is a bit smaller.
    const int x=-geo.w/2+26, y0=-66, spacing=14, codes=g.width("E1C2",font_small)+9;
    const int th=70, tw=th*geo.w/geo.h, cx=geo.w/2-8-tw/2, ty=-66;
    for(int j=0;j<load_rows_visible && top+j<level_row_count;++j) {
        const int i=top+j, y=y0+spacing*j, n=level_rows[i];
        if(n<0) {
            const std::string era=-n<=episode_count ? std::string(": ")+episodes[-n-1].name : "";
            const std::string head="EPISODE "+std::to_string(-n)+era;
            // Letter by letter, each where the menu font puts it. Without the
            // TTK fonts, that font's own dark red.
            const int whole=g.width(head.c_str(),font_small);
            for(size_t k=0;k<head.size();++k) {
                if(head[k]==' ') continue;
                if(!overlay_heading(geo,head.substr(k,1),x+whole-g.width(head.c_str()+k,font_small),y)) {g.say(head.c_str(),x,y,font_small|text_red);break;}
            }
            continue;
        }
        char code[16];level_label(unsigned(n),code,sizeof code);
        const uint32_t f=font_small|(i==cursor?blue:0);
        g.say(code,x,y,f);g.say(level_name(n).c_str(),x+codes,y,f);
        hot_band(Hot::Row,i,x-4,cx-tw/2-10,y,spacing,small_text_h);
    }
    if(level_row_count>load_rows_visible) {
        g.scroll_bar(x-26+g.units(8),y0-2,y0+spacing*load_rows_visible-6,top,load_rows_visible,level_row_count);
        g.art_flush();
    }
    if(level_row_ok(cursor)) {
        const int n=level_rows[cursor];
        overlay_level(n,geo,cx-tw/2,ty,tw,th);
        const char* era=n>=21 && n<=26 ? "CHALLENGE" : level_era(unsigned(n));
        if(*era) g.say(era,cx,ty+th+16,font_small|centre);
        if(levels_from!=Page::Main && n==level()) g.say_dim("YOU ARE HERE",cx,ty+th+30,font_small|centre);
    }
    overlay_commit();
    const int py=prompt_y(geo);
    g.prompt_id(icon_select,-(geo.w/4),py,text_select);
    g.prompt_id(icon_cross,0,py,text_confirm);
    g.prompt_id(icon_triangle,geo.w/4,py,text_return);
}
// GO TO X?, as OVERWRITE THIS SAVE? asks: the picture, YES and NO (NO first).
void draw_level_ask(Guest& g,const Geometry& geo) {
    g.say("LEVEL SELECT",0,heading_y(geo),font_menu|centre);
    const int n=level_row_ok(cursor) ? level_rows[cursor] : 0;
    const int th=62, tw=th*geo.w/geo.h, ty=-76;
    overlay_level(n,geo,-tw/2,ty,tw,th);
    overlay_commit();
    const std::string ask="GO TO "+level_name(n)+"?";
    const bool fits=g.width(ask.c_str(),font_menu)<=geo.w-24;
    g.say(ask.c_str(),0,ty+th+(fits?16:18),(fits?font_menu:font_small)|centre);
    g.say_dim("UNSAVED PROGRESS WILL BE LOST",0,ty+th+35,font_small|centre);
    g.say_id(text_yes,0,ty+th+54,font_menu|centre|(save_choice==0?blue:0));
    g.say_id(text_no,0,ty+th+72,font_menu|centre|(save_choice==1?blue:0));
    hot_id(g,0,text_yes,0,ty+th+54,font_menu,18);hot_id(g,1,text_no,0,ty+th+72,font_menu,18);
    const int py=prompt_y(geo);
    g.prompt(icon_select,"SELECT",-geo.w/4,py);
    g.prompt(icon_cross,"CONFIRM",0,py);
    g.prompt(icon_triangle,"CANCEL",geo.w/4,py);
}
// LOAD THIS GAME?, as the original LOAD screen asks, with CONFIRM and CANCEL.
void draw_load_ask(Guest& g,const Geometry& geo) {
    g.say_id(text_load,0,heading_y(geo),font_menu|centre);
    const int th=96, tw=th*geo.w/geo.h, ty=-80;
    overlay_thumb(cursor,false,geo,-tw/2,ty,tw,th);
    char slot[24];std::snprintf(slot,sizeof slot,"SLOT %02d",cursor+1);
    const std::string line=slot_info[cursor].named ? std::string(slot)+" - "+slot_name(cursor) : std::string(slot);
    g.say(line.c_str(),0,ty+th+14,font_small|centre);
    g.say("LOAD THIS GAME?",0,ty+th+34,font_menu|centre);
    if(load_from!=Page::Main) {
        static const char warning[]="UNSAVED PROGRESS WILL BE LOST";
        if(steel_text()) overlay_text(geo,warning,0,ty+th+54);
        else g.say_dim(warning,0,ty+th+52,font_small|centre);
    }
    overlay_commit();
    const int py=prompt_y(geo);
    g.prompt_id(icon_cross,-(geo.w/4),py,text_confirm);
    g.prompt_id(icon_triangle,geo.w/4,py,text_cancel);
}

// ---- D20B: the statistics screen, as 0x800277dc and 0x80027214 draw it ----
// The original: the level's name (small font, blue) 30 above the first row,
// at y0 + (h - 60) / 2. One player: labels left-aligned at -(w/4) - 20,
// values right-aligned at w/4 + 20, 15 apart: kills, time (mm:ss), continues,
// then secrets (not the bosses 27-30) and the challenge item (levels 0, 2, 5,
// 7, 9, 11). Challenge stages: COMPLETED or FAILED, centered on the first row.
// D20F: the choices are a list in the menu font (CONTINUE, SAVE GAME; 19
// apart, blue highlighted) at row + stats_list_y, with SELECT / CONFIRM.
// Nothing of it before the wait ends.
// D20D (layout approved 2026-10-21): the name 44 above the row and
// DIFFICULTY: under it; the rows 13 apart from 12 above it (the original's
// columns), adding BEST TIME under TIME TAKEN, MISSION ITEMS (levels that
// have them) before the challenge item and HEALTH / ARMOR last. The list
// keeps its place.
constexpr int stats_lift=25, stats_list_y=95;
constexpr int stats_title=44, stats_step=13;
// D20E: the level's enemy total, by the rule the level load 0x800242b0 uses
// for its enemies-left count 0x800d253c: placement rows (*0x800de720, 48
// bytes) whose type is not Duke (0x20), has type flag bit 0 (*0x800d2660 +
// 28*type) and is not in the load's exclusion list. The count itself is no
// use here: dancers are counted but never subtracted. The rows stay through
// deaths, Continue and the statistics screen.
//
// D20I: the total grows when the game adds an enemy, as EDuke32's does. The
// load copies the level's enemies to rows [0, 0x800d253e) and adds 6 spare
// rows (flag 0x10) before the spawner count 0x800c56a0; the table count
// 0x800de724 goes on with object rows. The only enemies made later are
// reinforcements: 0x80091920 arms a free spare row (type 57, or 95 on levels
// 7, 9 and 11) when Duke kills a dancer or other innocent (damage class 4)
// and from level scripts (levels 1, 2, 7, 8, 9); a spare's enemy that dies or
// is despawned frees the row for the next one. So the total is the rule over
// the level's own rows plus every spare enemy that has appeared
// (enemy_extras_tick). -1 when the table does not read sensibly.
constexpr uint32_t spawner_table=0x800de720, placed_enemies=0x800d253e, spawner_count=0x800c56a0, type_table=0x800d2660;
bool counted_enemy(uint32_t type,uint32_t types) {
    static constexpr uint32_t excluded[]={0x7a,0x7b,0xa7,0xcc,0x112,0x13f,0x158,0x21a,0x21c,0x243,0x25d};
    return type<1100 && type!=0x20 && (psx_mod_read_word(types+28*type)&1) &&
           std::find(std::begin(excluded),std::end(excluded),type)==std::end(excluded);
}
bool spawner_rows(uint32_t& table,uint32_t& placed,uint32_t& count,uint32_t& types) {
    auto inside=[](uint32_t a,uint32_t n) {return !(a&3) && a>=0x80010000 && a<=0x80200000-n;};
    table=psx_mod_read_word(spawner_table);placed=psx_mod_read_half(placed_enemies);
    count=psx_mod_read_word(spawner_count);types=psx_mod_read_word(type_table);
    return placed<=count && count<=placed+8 && count<=1024 && inside(table,count*48) && inside(types,28*1100);
}
// Reinforcements that have appeared this level: the low half of a tagged word
// in mod memory, so savestates carry it (host copy until the arena exists).
constexpr uint32_t extras_tag=0xd2010000u;
uint32_t extras_host=0;
uint32_t enemy_extras() {
    const uint32_t a=near_clip_enemy_extras_word();
    if(!a) return extras_host;
    const uint32_t v=psx_mod_read_word(a);
    return (v&0xffff0000u)==extras_tag ? v&0xffffu : 0;
}
void enemy_extras_set(uint32_t n) {
    extras_host=std::min<uint32_t>(n,0xffff);
    if(const uint32_t a=near_clip_enemy_extras_word()) psx_mod_write_word(a,extras_tag|extras_host);
}
int enemy_total() {
    uint32_t table,placed,count,types;
    if(!spawner_rows(table,placed,count,types) || !placed) return -1;
    int total=0;
    for(uint32_t i=0;i<placed;++i) {
        const uint32_t type=psx_mod_read_word(table+48*i);
        if(type>=1100) return -1;
        total+=counted_enemy(type,types);
    }
    return total+(int)enemy_extras();
}
// Once per gameplay composition: a spare row whose enemy is now live (actor
// +4, flag bit 0 spawned) and was not at the last look is a new enemy. A
// level (re)start clears the count; a savestate load brings its own.
struct ExtrasWatch {uint32_t loads=~0u;bool was_playing=false;uint8_t live=0;} extras_watch;
void enemy_extras_tick() {
    const bool playing=psx_mod_read_half(game_mode)==1 && psx_mod_read_half(level_phase)==phase_playing;
    uint8_t live=0;
    uint32_t table,placed,count,types;
    if(playing && spawner_rows(table,placed,count,types))
        for(uint32_t i=placed;i<count;++i) {
            const uint32_t row=table+48*i;
            if(psx_mod_read_word(row+4) && (psx_mod_read_word(row+20)&1) && counted_enemy(psx_mod_read_word(row),types))
                live|=uint8_t(1u<<(i-placed));
        }
    const uint32_t loads=psx_mod_savestate_loads();
    if(loads!=extras_watch.loads) extras_watch.loads=loads;
    else if(playing && !extras_watch.was_playing) enemy_extras_set(0);
    else if(const uint8_t fresh=live&~extras_watch.live) {
        uint32_t n=0;
        for(uint8_t b=fresh;b;b&=uint8_t(b-1)) ++n;
        enemy_extras_set(enemy_extras()+n);
    }
    extras_watch.live=live;extras_watch.was_playing=playing;
}
constexpr int stats_title_lift=10;
constexpr int stats_title_rise=4;   // D20L: game pixels up
uint8_t title_tint[3]={0xff,0xc0,0xc0};   // the red brightened (developer: DNTTK_TITLE_TINT=r,g,b)
[[maybe_unused]] const bool title_tint_env=[]{if(const char* e=std::getenv("DNTTK_TITLE_TINT")){unsigned r,g,b;if(std::sscanf(e,"%u,%u,%u",&r,&g,&b)==3){title_tint[0]=(uint8_t)r;title_tint[1]=(uint8_t)g;title_tint[2]=(uint8_t)b;}}return true;}();
void draw_stats(Guest& g,const Geometry& geo) {
    const int n=level(), row=(geo.h-60)/2+geo.y0-stats_lift, title=row-stats_title;
    if(n>=0 && n<32) {
        const int id=half(level_names+2*n);
        // D20L: the level's name large and red (the text call's third color).
        // D20L: the level's name in TTK Big Italic, title red with its shadow
        // (set 13, the level title card's: "Title red (project)" in the font
        // picker), a host line of the page's overlay; the game's red (its
        // glyphs brightened) when the TTK fonts are missing.
        const std::string name=level_name(n);
        if(!name.empty() && !overlay_title(geo,name,geo.x0+geo.w/2,title-stats_title_lift-stats_title_rise) && id>0 && id<=text_last)
            g.say_id_tint(id,0,title-stats_title_lift,font_menu|centre|text_red,title_tint[0],title_tint[1],title_tint[2]);
        overlay_commit();
    }
    const int d=std::clamp<int>(half(diff_cursor),0,3);
    g.say(("DIFFICULTY: "+text_of((int)psx_mod_read_word(diff_ids+4*d))).c_str(),0,title+14,font_small|centre);
    // D20L4: a given-up stage reads FAILED, also on a replay of a stage this
    // game already won (its bit, the weapon, stays set; the original's
    // screen reads the bit and said COMPLETED there).
    const bool won=!(vista_end==VistaEnd::Open && vista_failed) && ((psx_mod_read_byte(challenges_done)>>(n-21))&1);
    if(challenge()) g.say_id(won ? text_completed : text_failed,0,row,font_small|centre);
    else {
        const int lx=-(geo.w/4)-20, vx=geo.w/4+20;
        int y=title+32;
        char value[48];
        auto line=[&](const char* label,const char* text,uint32_t vflags=0) {g.say(label,lx,y,font_small);g.say(text,vx,y,font_small|right|vflags);y+=stats_step;};
        auto line_id=[&](int label,const char* text) {g.say_id(label,lx,y,font_small);g.say(text,vx,y,font_small|right);y+=stats_step;};
        auto clock=[&](uint32_t ms) {const unsigned t=ms/1000;std::snprintf(value,sizeof value,"%02u:%02u",t/60,t%60);return value;};
        const int enemies=enemy_total(), kills=(int)half(player+0x3b6);
        if(enemies>0) std::snprintf(value,sizeof value,"%d OF %d",kills,enemies);
        else std::snprintf(value,sizeof value,"%d",kills);
        line_id(text_kills_label,value);
        line_id(text_time_label,clock(psx_mod_read_word(player+0x398)));
        if(stats_new_best) line("BEST TIME:","NEW BEST!",blue);
        else line("BEST TIME:",stats_best_ms ? clock(stats_best_ms) : "--:--");
        // D42: continues are unlimited in Modernized; the count is not shown.
        if((unsigned)(n-27)>=4u) {
            std::snprintf(value,sizeof value,"%d OF %d",(int)half(player+0x3b0),(int)half(secrets_total));
            line_id(text_secrets_label,value);
        }
        uint16_t flags[17]{};
        for(unsigned i=6;i<17;++i) flags[i]=psx_mod_read_half(player+0x354+4*i);
        int got=0,total=0;
        mission_tally((unsigned)n,flags,got,total);
        if(total) {std::snprintf(value,sizeof value,"%d OF %d",got,total);line("MISSION ITEMS:",value);}
        if(n==0 || n==2 || n==5 || n==7 || n==9 || n==11) {
            g.say_id(text_challenge_label,lx,y,font_small);
            g.say_id(psx_mod_read_byte(challenge_found) ? text_yes : text_no,vx,y,font_small|right);
            y+=stats_step;
        }
        std::snprintf(value,sizeof value,"%d%% / %d%%",(int16_t)half(player+0x32)/100,(int16_t)half(player+0x234)/100);
        line("HEALTH / ARMOR:",value);
    }
    if(stats_wait>0 && vista_end==VistaEnd::None) return;
    const int ly=row+stats_list_y, items=stats_items();
    g.say("CONTINUE",0,ly,font_menu|centre|(cursor==0 || items<2 ? blue : 0));
    if(items>1) g.say("SAVE GAME",0,ly+19,font_menu|centre|(cursor==1 ? blue : 0));
    hot_label(g,0,"CONTINUE",0,ly,font_menu,19); // D19Z
    if(items>1) hot_label(g,1,"SAVE GAME",0,ly+19,font_menu,19);
    const int py=prompt_y(geo);
    // D19Z16: the result of a save takes the prompts' place for three seconds.
    // Between the rows and the list there is no room for it on every level.
    if(!load_note.empty() && SDL_GetTicks()<stats_note_until) {g.say(load_note.c_str(),0,py,font_small|centre);return;}
    if(items>1) {
        g.prompt(icon_select,"SELECT",-geo.w/8,py);
        g.prompt(icon_cross,"CONFIRM",geo.w/8,py);
    } else g.prompt(icon_cross,"CONFIRM",0,py);
}

// ---- D20I: LEVEL STATS ----
// EDuke32's level stats, replicated from its observed behavior (clean room,
// 2026-11-03, a private run of the user's EDuke32 at 720p): three lines in the
// bottom-left corner, T: minutes:seconds.hundredths (minutes uncapped, no
// hours), K: kills/total, S: secrets/total; letters red, values beige; a count
// that is complete (X = Y, 0/0 included) turns red. They sit over the HUD and
// stay at the bottom when it is hidden. Ours: the level timer player +0x398
// (ms; a savestate load rewinds it), kills +0x3b6 of enemy_total() (the
// statistics screen's X OF Y), secrets +0x3b0 of 0x800beb18. Shown in one-player
// play while the game runs (pause, menus and other screens hide it), Modernized
// with OPTIONS > DISPLAY > LEVEL STATS on. Drawn by the presenter from
// ttk_level_stats_image (TTK font sets 14 and 15).
struct StatsLine {const char* label;char value[24];bool done;};
std::mutex stats_mutex;
StatsLine stats_lines[3]={{"T:",{},false},{"K:",{},false},{"S:",{},false}};
bool stats_shown=false, stats_hud=true;
uint32_t stats_serial=0; // bumped when the text changes
// Gameplay composition stops calling the tick on other screens (the
// statistics screen): lines not refreshed for this long are hidden.
constexpr uint64_t stats_stale_ms=250;
uint64_t stats_at=0;
void stats_publish(bool shown,const StatsLine* lines=nullptr,bool hud=true) {
    std::lock_guard<std::mutex> lock(stats_mutex);
    if(shown && lines) {
        bool same=stats_hud==hud;
        for(int i=0;i<3;++i) same=same && stats_lines[i].done==lines[i].done && !std::strcmp(stats_lines[i].value,lines[i].value);
        if(!same) {for(int i=0;i<3;++i) stats_lines[i]=lines[i];stats_hud=hud;++stats_serial;}
    }
    stats_shown=shown;
    stats_at=SDL_GetTicks();
}
// Once per gameplay composition (game_menu_frame), Modernized only.
void level_stats_tick() {
    const char* on=ttk_live_env("DNTTK_LEVEL_STATS");
    const bool running=on && !std::strcmp(on,"1") && psx_mod_read_half(game_mode)==1 &&
        psx_mod_read_half(level_phase)==phase_playing && !psx_mod_read_half(paused) &&
        !psx_mod_read_half(0x800d2540) && psx_mod_read_word(players)<2 && vista_end==VistaEnd::None && !vista_mode.on;   // D20L
    if(!running) {stats_publish(false);return;}
    StatsLine l[3]={{"T:",{},false},{"K:",{},false},{"S:",{},false}};
    const uint32_t ms=psx_mod_read_word(player+0x398),s=ms/1000;
    std::snprintf(l[0].value,sizeof l[0].value,"%u:%02u.%02u",s/60,s%60,ms%1000/10);
    const int kills=(int)half(player+0x3b6),enemies=enemy_total();
    if(enemies>=0) {std::snprintf(l[1].value,sizeof l[1].value,"%d/%d",kills,enemies);l[1].done=kills>=enemies;}
    else std::snprintf(l[1].value,sizeof l[1].value,"%d",kills);
    const int found=(int)half(player+0x3b0),secrets=(int)half(secrets_total);
    std::snprintf(l[2].value,sizeof l[2].value,"%d/%d",found,secrets);
    l[2].done=found>=secrets;
    stats_publish(true,l,psx_mod_read_half(settings_word)&status_bars_bit);
}

// D20I: the console `fps` command and the performance key turn the fps block
// on and off behind the menu's back; DISPLAY > PERFORMANCE STATS follows and is saved.
void fps_sync() {
    const int now=psx_mod_fps_display();
    if(now==fps_seen) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    ensure_init();
    const bool first=fps_seen<0;
    fps_seen=now;
    const int s=1,i=row_of(s,"fps");
    if(i<0) return;
    const int v=choice_from_env(screens[s].rows[i],now ? "1" : "0");
    if(committed[s][i]==v) return;
    committed[s][i]=draft[s][i]=v;
    if(!first) write_settings();
}

// ---- D19J: the title pages' actions, in the frontend tick ----
// Each page's entry is what its handler does while its fresh flag is set.
// The main menu on the original's cursor (the item a page was entered from).
void enter_main() {
    open_list(Page::Main,Act::OnePlayer);
    cursor=std::clamp<int>(half(fe_cursor),0,(int)list.size()-2);
    title_enter=true;
}
// ---- D20L: PRESS START is ours ----
// The original's states 4 and 5 (0x8002298c, 0x800229ac; owned SLUS-00583):
// state 4 sets the cursor 0x800d24e6 to 0 and the prompt's blink timer
// 0x800d24d4 to 600, then state 5. State 5, each tick: the frontend
// background 0x800220f4 (the spinning nuke and the attract demo's world,
// which our state 12 runs too); unless the screen 0x800be56a is 14, the
// title, texts 1 and 2 in the menu font centered at heading_y and 19 below;
// then, unless the card port's state (0x8001d718(0): byte 0x800d1825 0 or 3)
// holds it, an entry wait 0x800d24d8 counted down by the frame step first;
// then PRESS START (text 0xdd, small font, centered at -y0 - h/16 - 60) while
// the blink timer reads 151 or more, the timer counted down by the frame
// step and set back to 600 at 0; and pad 1 or 2 Start / Cross: sound 0 and
// state 6. Ours draws the same, in our own calls and order: the title in
// title red in the level title card's font (overlay_title), the prompt
// through the text call (D19F1 names Enter for the keyboard), and reads our
// input (title_command): Enter, a click on the prompt or the pad.
constexpr uint32_t press_blink=0x800d24d4, press_delay=0x800d24d8, press_card_state=0x800d1825;
constexpr int press_blink_fields=600, press_shown_from=151, text_press_prompt=0xdd;
bool press_ready() {
    const uint8_t card=psx_mod_read_byte(press_card_state);
    return card!=0 && card!=3 && (int16_t)psx_mod_read_half(press_delay)<=0;
}
// D19AM: the prompt's blink on the host clock. The original's timer counts
// down by the frontend tick's step, so it stopped whenever the frontend did
// not tick (a scene's blocking load, about 2 s; spinner ticks up to 45 fields
// apart) and the prompt froze, shown or hidden. Ours keeps the same cycle
// (600 units at 5 a field: 120 fields, shown for the first 90) in real time
// from the page's entry; the original's timer still runs for its own reads.
// The menu layer carries the page with the prompt and a copy without it
// (press_blank_selection), and the presenter picks one by this clock on every
// present (ttk_menu_layer_quads), so the blink holds through any stall.
uint64_t press_epoch_ms=0;
constexpr uint64_t press_cycle_ms=(uint64_t)(120*1000/59.94), press_shown_ms=(uint64_t)(90*1000/59.94);
constexpr int press_blank_selection=-3;
int press_draw_mode=0;   // 0: by the clock, 1: the prompt shown, 2: hidden (the layer's copies)
bool press_blink_on() {return (SDL_GetTicks()-press_epoch_ms)%press_cycle_ms<press_shown_ms;}
void enter_press(bool fresh) {
    page=Page::Press;cursor=0;
    if(fresh) {psx_mod_write_half(fe_cursor,0);psx_mod_write_half(press_blink,(uint16_t)press_blink_fields);press_epoch_ms=SDL_GetTicks();}
}
// Each frontend tick on the page (title_tick): the original's timers.
void press_tick() {
    const uint8_t card=psx_mod_read_byte(press_card_state);
    if(card==0 || card==3) return;
    const uint16_t step=psx_mod_read_half(fe_fields);
    if((int16_t)psx_mod_read_half(press_delay)>0) {psx_mod_write_half(press_delay,(uint16_t)(psx_mod_read_half(press_delay)-step));return;}
    const uint16_t t=(uint16_t)(psx_mod_read_half(press_blink)-step);
    psx_mod_write_half(press_blink,(int16_t)t>0 ? t : (uint16_t)press_blink_fields);
}
bool overlay_title(const Geometry& geo,std::string text,int x,int y);
std::string text_of(int id);
void overlay_commit();
bool show_headings();
void title_words(const Geometry& geo,int hy,bool version);
int heading_y(const Geometry& geo);
void draw_press(Guest& g,const Geometry& geo) {
    const int hy=heading_y(geo);
    if(show_headings()) {
        if(!overlay_title(geo,text_of(text_title1),geo.x0+geo.w/2,hy-title_heading_lift) ||
           !overlay_title(geo,text_of(text_title2),geo.x0+geo.w/2,hy-title_heading_lift+main_title_gap))
            {g.say_id(text_title1,0,hy,font_menu|centre);g.say_id(text_title2,0,hy+19,font_menu|centre);}
    }
    title_words(geo,hy,false);   // D78
    overlay_commit();
    const int y=-geo.y0-(geo.h>>4)-60;
    const bool shown=press_draw_mode==1 || (press_draw_mode==0 && press_blink_on());
    if(press_ready() && shown) g.say_id(text_press_prompt,0,y,font_small|centre);
    hot_id(g,0,text_press_prompt,0,y,font_small,15);   // D19Z: a click on the prompt
}
void enter_difficulty() {
    page=Page::Difficulty;
    if(psx_mod_read_word(diff_fresh)) {psx_mod_write_word(diff_fresh,0);psx_mod_write_half(diff_saved,psx_mod_read_half(diff_cursor));}
}
void enter_two() {
    page=Page::TwoPlayer;
    if(psx_mod_read_word(two_fresh)) {
        psx_mod_write_half(two_cursor,0);
        const uint32_t m=psx_mod_read_word(split_mode);
        if(m==1) psx_mod_write_half(two_split,1);
        else if(m==2) psx_mod_write_half(two_split,0);
        psx_mod_write_word(two_fresh,0);
    }
}
void enter_character() {
    second_character_cmds.clear();
    page=Page::Character;
    if(psx_mod_read_word(char_fresh)) {
        for(uint32_t p=0;p<2;++p) psx_mod_write_word(char_choice+4*p,(uint32_t)(int32_t)half(char_saved+2*p));
        psx_mod_write_word(char_locks,0);psx_mod_write_word(char_fresh,0);
    }
}
// Wrap v + step into [0, n), as the handlers do for their values.
int16_t wrap_add(int16_t v,int step,int n) {const int r=v+step;return (int16_t)(r>=n ? 0 : r<0 ? n-1 : r);}
// One key on a title page: the original handler's response. Returns the sound.
int title_command(Cmd cmd, unsigned seat=0, int arg=0) {
    switch(page) {
    case Page::Press:
        // D20L: PRESS START's Start / Cross (Enter, a click, the pad): the
        // original's sound 0 and state 6, our main menu (title_enter does
        // state 6's work). Only once the prompt can show (press_ready).
        // D18F: Escape too, as Duke 3D's title opens its menu on Escape:
        // Escape pressed through the movies arrives at the main menu, where
        // it does nothing (note 657).
        if((cmd!=Cmd::Confirm && cmd!=Cmd::Pick && cmd!=Cmd::Back) || !press_ready()) {
            static int told=0;   // D24AA: Enter does nothing yet, and why
            if(cmd==Cmd::Confirm && told<4) {++told;std::fprintf(stderr,"[TTK title] Enter has to wait: card state %u, delay %d\n",(unsigned)psx_mod_read_byte(press_card_state),(int)(int16_t)psx_mod_read_half(press_delay));}
            return -1;
        }
        if(cmd==Cmd::Pick) return -1;   // the pointer's row; its click confirms
        enter_main();update_ask_first();press_left_field=s_frame_count;
        return 0;
    case Page::Main: {
        const int n=(int)list.size();
        const Act a=list[cursor].act;
        int s=-1;
        switch(cmd) {
        case Cmd::Up: cursor=(cursor+n-1)%n;s=1;break;
        case Cmd::Down: cursor=(cursor+1)%n;s=1;break;
        case Cmd::Left: case Cmd::Right: break;
        case Cmd::Back: break; // nothing, as the original
        case Cmd::Pick: if(arg>=0 && arg<n && arg!=cursor) cursor=arg; break; // D19Z; D19Z10: silent
        case Cmd::Confirm:
            s=1;
            switch(a) {
            case Act::OnePlayer: psx_mod_write_half(players_choice,1);page=Page::Episode;cursor=episode_cursor=0;break; // D19AK
            case Act::LevelSelect: open_levels(Page::Main);s=-1;break;   // D08G10; it sounds itself
            case Act::Credits: open_credits();break; case Act::Update: update_from_main();break; case Act::TwoPlayer: page=Page::Multi;cursor=0;break; // D19AQ; D19AL
            case Act::Load: psx_mod_write_half(players_choice,1);open_load(Page::Main);break; // D19K
            case Act::Options:
                // State 11: sub-screen 9, which D19 makes ours in this very tick.
                page=Page::Options;screen=-1;cursor=0;top=0;back_label=contexts[0].back_label;
                psx_mod_write_half(contexts[0].sub,contexts[0].options);
                break;
            default: ask_from=Page::Main;ask_act=Act::QuitGame;page=Page::Ask;cursor=1;break; // QUIT GAME?
            }
            break;
        }
        if(page==Page::Main && list[cursor].act!=Act::QuitGame) psx_mod_write_half(fe_cursor,(uint16_t)cursor);
        return s;
    }
    case Page::Difficulty: {
        const int16_t c=half(diff_cursor);
        switch(cmd) {
        case Cmd::Up: psx_mod_write_half(diff_cursor,(uint16_t)wrap_add(c,-1,4));return 1;
        case Cmd::Down: psx_mod_write_half(diff_cursor,(uint16_t)wrap_add(c,1,4));return 1;
        case Cmd::Pick: if(arg<0 || arg>3 || arg==c) return -1; psx_mod_write_half(diff_cursor,(uint16_t)arg);return -1; // D19Z; D19Z10: silent
        case Cmd::Back:
            psx_mod_write_half(diff_cursor,psx_mod_read_half(diff_saved));psx_mod_write_word(diff_fresh,1);
            if(difficulty_from==Page::Episode) {page=Page::Episode;cursor=episode_cursor;return 0;} // D19AK
            if(difficulty_from==Page::Levels) {levels_show(levels_last);return 0;} // D08G10
            enter_main();return 0;
        case Cmd::Confirm: pending_state=state_difficulty;handoff=Handoff::Pending;return -1; // its handler sounds
        default: return -1;
        }
    }
    case Page::TwoPlayer: {
        const int16_t c=half(two_cursor);
        switch(cmd) {
        case Cmd::Up: psx_mod_write_half(two_cursor,(uint16_t)wrap_add(c,-1,4));return 1;
        case Cmd::Down: psx_mod_write_half(two_cursor,(uint16_t)wrap_add(c,1,4));return 1;
        case Cmd::Pick: if(arg<0 || arg>3 || arg==c) return -1; psx_mod_write_half(two_cursor,(uint16_t)arg);return -1; // D19Z; D19Z10: silent
        case Cmd::Left: case Cmd::Right: {
            const int d=cmd==Cmd::Right ? 1 : -1;
            switch(c) {
            case 0: psx_mod_write_half(two_level,(uint16_t)wrap_add(half(two_level),d,6));break;
            case 1: psx_mod_write_half(two_time,(uint16_t)(d>0 ? (half(two_time)+5>=16 ? 0 : half(two_time)+5) : (half(two_time)-5<0 ? 15 : half(two_time)-5)));break;
            case 2: psx_mod_write_half(two_kills,(uint16_t)(d>0 ? (half(two_kills)+5>=16 ? 0 : half(two_kills)+5) : (half(two_kills)-5<0 ? 15 : half(two_kills)-5)));break;
            case 3: psx_mod_write_half(two_split,(uint16_t)wrap_add(half(two_split),1,2));break; // both keys toggle
            }
            return 1;
        }
        case Cmd::Back: psx_mod_write_word(two_fresh,1);page=Page::Multi;cursor=0;return 0; // D19AL: back to MULTIPLAYER
        case Cmd::Confirm: {
            const int16_t split=half(two_split);
            if(split==0) psx_mod_write_word(split_mode,2);
            else if(split==1) psx_mod_write_word(split_mode,1);
            psx_mod_write_word(two_fresh,1);
            psx_mod_write_half(level_choice,(uint16_t)(half(two_level)+15));
            enter_character();
            return 1;
        }
        }
        return -1;
    }
    case Page::Episode: { // D19AK: SELECT AN EPISODE
        switch(cmd) {
        case Cmd::Up: cursor=(cursor+episode_count-1)%episode_count;return 1;
        case Cmd::Down: cursor=(cursor+1)%episode_count;return 1;
        case Cmd::Pick: if(arg>=0 && arg<episode_count) cursor=arg; return -1; // silent (D19Z10)
        case Cmd::Back: enter_main();return 0;
        case Cmd::Confirm:
            // The difficulty handler starts the game at the level choice.
            episode_cursor=cursor;
            psx_mod_write_half(level_choice,episodes[cursor].level);
            difficulty_from=Page::Episode;
            enter_difficulty();
            return 1;
        default: return -1;
        }
    }
    case Page::Multi: { // D19AL: MULTIPLAYER (one mode today)
        switch(cmd) {
        case Cmd::Up: case Cmd::Down: return 1;
        case Cmd::Pick: return -1;
        case Cmd::Back: enter_main();return 0;
        case Cmd::Confirm: psx_mod_write_half(players_choice,2);enter_two();return 1;
        default: return -1;
        }
    }
    case Page::Character: {
        // D34B: each seat owns only its own character, as on the console.
        const uint32_t locks=psx_mod_read_word(char_locks);
        const int row=(locks&(1u<<seat)) ? -1 : (int)seat;
        switch(cmd) {
        case Cmd::Left: case Cmd::Right: {
            if(row<0) return -1;
            const uint32_t a=char_choice+4*row, v=psx_mod_read_word(a);
            psx_mod_write_word(a,cmd==Cmd::Right ? (v+1>=6 ? 0 : v+1) : (v==0 || v>=6 ? 5 : v-1));
            return 1;
        }
        case Cmd::Confirm:
            if(row>=0) {psx_mod_write_word(char_locks,locks|(1u<<row));return 1;}
            if(locks==3) {pending_state=state_character;handoff=Handoff::Pending;}
            return -1; // its handler sounds
        case Cmd::Back:
            if(locks&(1u<<seat)) {psx_mod_write_word(char_locks,locks&~(1u<<seat));return 4;}
            psx_mod_write_word(char_fresh,1);enter_two();return 0;
        default: return -1;
        }
    }
    default: return -1;
    }
}
} // namespace

bool gameplay_tick(CPUState* cpu);
bool title_tick(CPUState* cpu,const MenuContext* c);
void draw_page(CPUState* cpu,const MenuContext* c);

// Frontend state 12 calls 0x800220f4 each tick just before the sub-screen
// dispatch: the place to apply the keys' actions (the original screen then
// runs in this very tick) and to take over the original OPTIONS before its
// handler draws anything.
bool trace() {static const bool v=std::getenv("DNTTK_MENU_TRACE")!=nullptr;return v;}
// D42: at Duke's death updates (a0 the player), each game tick while he is
// dying and play runs: hold the count, or let it run out after Open.
bool death_live_open();
void death_update_entry(CPUState* cpu) {
    if(!enabled() || psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail) return;
    if(cpu->gpr[4]!=player || psx_mod_read_half(game_mode)!=1 || psx_mod_read_word(players)!=1) return;
    ensure_init();
    if(!authentic()) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    savestate_check();
    const uint8_t s=psx_mod_read_byte(player_state);
    if(s==state_waiting) return;
    death_state=s;
    if(!psx_mod_read_byte(continues)) psx_mod_write_byte(continues,1); // never the game over
    if(!death_scene) {
        death_scene=true;death_open=false;death_travel=false;input_take_open_presses();death_pad_open.store(false);
        death_stage_time=challenge() ? (int32_t)psx_mod_read_word(stage_timer) : 0;
        // The music plays on through the death scene (user, 2026-11-03): the
        // death's hit paused the CD music (0x800a470c -> 0x8003c478, drive
        // state 0x800c26a8 = 0); the game's own resume (0x8003c240, as
        // CONTINUE calls it) seeks back to the saved position and plays.
        if(psx_mod_read_half(cd_state)==0 && psx_mod_read_word(music_position)) {
            busy=true;
            {Guest g(cpu);g.call(fn_music_resume,0,0,0,0);}
            busy=false;++death_music;
        }
    }
    if(death_stage_time>0 && challenge() && (int32_t)psx_mod_read_word(stage_timer)!=death_stage_time) {
        psx_mod_write_word(stage_timer,(uint32_t)death_stage_time);++death_stage_holds;
    }
    const bool pad_open=death_pad_open.exchange(false);
    if((input_take_open_presses()>0 || pad_open) && !death_open && !death_live) {death_open=true;++death_opens;}
    const int cheat=revive_row || death_travel ? 0 : death_cheat_take();
    if(cheat==2) {death_travel=true;death_open=false;death_prompt_clear();}
    if(cheat==1) {
        const int cp=(int8_t)psx_mod_read_byte(player+0x27a);
        const uint32_t rows=psx_mod_read_word(0x800de720);
        const int row=(int16_t)psx_mod_read_half(0x800d82f8+2*cp);
        const uint32_t at=rows+48u*(uint32_t)row;
        if(cp>=0 && row>=0 && rows>=0x80010000u && guest_data_ok(at,0x30)) {
            for(uint32_t i=0;i<0x30;++i) revive_saved[i]=psx_mod_read_byte(at+i);
            for(uint32_t i=0;i<16;i+=4) psx_mod_write_word(at+8+i,psx_mod_read_word(player+4+i));
            revive_row=at;
            psx_mod_write_byte(player_state,state_waiting);psx_mod_write_byte(continue_request,2);
            death_scene=death_open=false;death_prompt_clear();++death_revives;
            death_view_revive();
            const uint32_t fields=psx_mod_read_word(tick_fields);
            if(fields<0x8000u) psx_mod_write_half(death_timer,(uint16_t)(fields+1)); // this update: no death screen
            return;
        }
    }
    if(death_open && !death_travel && challenge() && death_live_open()) death_open=false;   // D20L4: over the live stage
    if(death_open && !death_travel) {
        // Runs out in this update: the waiting state and the death list.
        psx_mod_write_half(death_timer,0);death_open=false;death_scene=false;
        return;
    }
    const uint32_t fields=psx_mod_read_word(tick_fields);
    if(psx_mod_read_half(death_timer)<=fields && fields<0x8000u) {psx_mod_write_half(death_timer,(uint16_t)(fields+1));++death_holds;}
    if(!death_travel && !death_live) death_prompt_show();
}
void game_menu_tick(CPUState* cpu) {
    if(trace()) {static uint32_t n;if(n++<40) std::fprintf(stderr,"[TTK menu] tick pc=%08x mode %u enabled %d replay %d precise %d ls %d bail %d\n",
        cpu->pc,psx_mod_read_half(game_mode),enabled(),psx_mod_replay_active(),g_precise_mode,g_ls_mode,g_psx_call_bail);}
    if(!enabled() || psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail) return;
    if(psx_mod_read_half(game_mode)!=1) {   // D20L: out of play, the toasts, fps block and game sounds are back
        osd_quiet(0);
        if(vista_mode.on) vista_mode_tick();
    }
    if(handoff==Handoff::Armed) {
        // D19J: the original difficulty (8) or character (9) handler is about to
        // run: one Cross press on pad 1, nothing else new. It draws the page we
        // showed and starts the game, as on the original's own Cross.
        const uint32_t ra=cpu->gpr[31];
        const uint16_t state=psx_mod_read_half(fe_state);
        if(psx_mod_read_half(game_mode)==0 && ((ra==from_difficulty && state==state_difficulty) || (ra==from_character && state==state_character))) {
            std::lock_guard<std::recursive_mutex> lock(mutex);
            for(uint32_t pad:{0u,0x54u}) for(uint32_t at:history_checked) {
                const uint32_t a=pad_history+pad+at, w=psx_mod_read_word(a);
                if(w&3u) psx_mod_write_word(a,w&~3u);
            }
            psx_mod_write_word(pad_history+history_cross,(psx_mod_read_word(pad_history+history_cross)&~3u)|1u);
            handoff=Handoff::None;++finals;
            if(trace()) std::fprintf(stderr,"[TTK menu] title handoff %u\n",state);
        }
        return;
    }
    const MenuContext* c=current_context();
    if(!c) return;
    ensure_init();
    if(!authentic()) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    savestate_check();
    test_host_tick();   // D19AI1
    // D19I: in gameplay our pages are drawn here, after the actions, like the
    // original's pause text (see draw_page).
    struct DrawAfter {CPUState* cpu;const MenuContext* c;~DrawAfter() {if(c->mode==1) draw_page(cpu,c);}} draw_after{cpu,c};
    // D19O: the blocking load of a demo scene reads no pad; our menu still does.
    if(c->mode==0 && owned && cpu->gpr[31]!=from_options && psx_mod_read_half(demo_load)==0) input_menu_poll();
    if(pending_sound>=0 || (owned && !menu_click_known() && click_learn_tries<3) || test_request!=-1 || (page!=Page::SoundTest && test_handle)) {
        busy=true;
        {Guest g(cpu);click_learn(g);if(pending_sound>=0) g.call(fn_sound,counted_sound((uint32_t)pending_sound),0,0,0);test_tick(g);}
        busy=false;
        pending_sound=-1;
    }
    if(c->mode==1) {
        if(gameplay_tick(cpu)) return;
    }
    uint16_t sub=psx_mod_read_half(c->sub);
    if(pending_sub!=-1) {
        // D19J: back from OPTIONS to our main menu keeps the keys.
        const bool title=pending_sub==title_sub && sub==ours_sub;
        if(sub==ours_sub) {
            if(pending_cursor>=0) psx_mod_write_half(c->cursor,(uint16_t)pending_cursor);
            if(c->mode==0) psx_mod_write_half(controller_pad,0);
            psx_mod_write_half(c->sub,(uint16_t)(pending_sub==-2 ? c->back : pending_sub));
        }
        pending_sub=pending_cursor=-1;owned=title;screen=-1;
        if(!title && title_page(page)) page=Page::Options;
        return;
    }
    if(c->mode==0) {
        if(sub==title_sub) {
            if(title_tick(cpu,c)) return;
            sub=psx_mod_read_half(c->sub); // OPTIONS chosen: sub-screen 9, below
        } else if(page!=Page::Keys && page!=Page::SoundTest && page!=Page::Update && !(page==Page::Ask && ask_from==Page::Keys)) page=Page::Options;
    }
    if(sub==c->options) {
        // The original OPTIONS (entered, or back from SOUND, CONTROLLER or GAME
        // SETTINGS): ours instead, that item highlighted.
        cursor=std::clamp<int>((int16_t)psx_mod_read_half(c->cursor),0,2);
        screen=-1;top=0;owned=true;back_label=c->back_label;++entries;
        psx_mod_write_half(c->sub,ours_sub);
    } else if(sub==ours_sub && !owned) {
        // A savestate saved on one of our screens: start again at OPTIONS.
        cursor=0;screen=-1;top=0;owned=true;back_label=c->back_label;
    } else if(sub!=ours_sub) owned=false; else if(c->mode==0 && page==Page::Update && owned) update_tick();   // D24V
}

// D19H, in gameplay (mode 1) at the pause dispatch, before the screen's
// handler runs: our actions, and the original pause menu and death screen
// replaced by our lists before they draw. True when the tick is done.
bool vista_fail_open();   // D20L2, with the level end over a vista
bool fail_reload=false;   // D20L2: the next final is a load's silent GIVE UP
bool vista_can_open(VistaPose& v);
constexpr uint32_t sound_cheat=0x3000;   // D08G10: 0x80083680's
bool gameplay_tick(CPUState* cpu) {
    uint16_t sub=psx_mod_read_half(pause_screen);
    if(resume_load) {
        resume_load=false; // one load, one resume; never consume a later Escape pause
        if(psx_mod_read_half(paused) && sub!=death_top && sub!=death_sub && !duke_dead()) {
            // Includes original pause/options screens and metadata-free F7 saves.
            // Run the normal resume finalizer, including sound/music and flags.
            sub=ours_sub;
            psx_mod_write_half(pause_screen,sub);
            pending_final=Final::Resume;
            quiet_resume=true;
        }
    }
    if(pending_final!=Final::None) {
        const Final f=pending_final;
        pending_final=Final::None;
        const bool pause=f==Final::Resume || f==Final::PauseRestart || f==Final::PauseMainMenu || f==Final::PauseTravel;
        bool give_up_vista=false;   // D20L2
        death_prompt_clear();
        if(sub==(pause ? ours_sub : death_sub)) {
            // D19I: this image still shows the page, as the original's
            // handler draws its screen in the tick that acts on the press.
            // D19Q: not when a loaded SAVE GAME save resumes at once.
            if(!quiet_resume) draw_page(cpu,&contexts[1]);
            quiet_resume=false;
            busy=true;
            {
                Guest g(cpu);
                // The handler's part (pause 0x80085c04 / 0x80086130, death
                // 0x8008692c / 0x80086c04 / 0x80086aa4).
                if(!fail_reload) g.call(fn_sound,counted_sound(f==Final::Resume ? 0u : 1u),0,0,0);
                fail_reload=false;
                switch(f) {
                case Final::Resume: psx_mod_write_half(pause_reset,1);break;
                case Final::PauseRestart: screen_fade_cut("restart");psx_mod_write_half(pause_reset,1);psx_mod_write_half(pause_screen,restart_code);break;   // D17U1: the page fades out
                case Final::PauseMainMenu: split_return_main=psx_mod_read_word(players)==2;psx_mod_write_half(pause_reset,1);psx_mod_write_half(pause_screen,main_menu_code);break;
                case Final::DeathContinue:
                    // D42: REPLAY LEVEL no longer spends a continue.
                    if(challenge()) {screen_fade_cut("replay");g.call(fn_event,event_replay,0,0,0);}
                    else psx_mod_write_byte(continue_request,2);
                    psx_mod_write_half(death_reset,1);break;
                case Final::DeathScene:
                    // D42: the dying state again, as before its count ran out;
                    // death_update_entry holds the count from the next tick.
                    psx_mod_write_byte(player_state,death_state);psx_mod_write_byte(continue_request,0);
                    psx_mod_write_half(death_reset,1);death_scene=false;++death_returns;break;
                case Final::DeathRestart: screen_fade_cut("restart");g.call(fn_event,event_restart,0,0,0);psx_mod_write_half(death_reset,1);break;
                case Final::DeathQuit:
                    psx_mod_write_half(death_reset,1);
                    // D20L2: GIVE UP on a stage opens our FAILED page over a
                    // vista (below); its CONTINUE sends the event.
                    if(challenge() && psx_mod_read_byte(player_state)==state_waiting) {VistaPose v;give_up_vista=vista_can_open(v);}
                    if(!give_up_vista && challenge()) screen_fade_cut("give up");
                    if(!give_up_vista) g.call(fn_event,challenge() ? event_restart : event_quit,0,0,0);
                    break;
                // D08G10: LEVEL SELECT: RESTART LEVEL's own way out, the level
                // load then taking the chosen level (level_select.cpp).
                case Final::PauseTravel: screen_fade_cut("level select");level_travel_menu(travel_to);psx_mod_write_half(pause_reset,1);psx_mod_write_half(pause_screen,restart_code);break;
                case Final::DeathTravel: screen_fade_cut("level select");level_travel_menu(travel_to);psx_mod_write_half(death_reset,1);break;
                case Final::None: break;
                }
                // The handler returned 0 (resume, continue, restart and quit
                // from death): the main loop's resume (0x80026950-0x80026994).
                if(f!=Final::PauseRestart && f!=Final::PauseMainMenu && f!=Final::PauseTravel) {
                    const uint32_t flags=player+player_size*psx_mod_read_half(controller_pad)+player_flags;
                    psx_mod_write_half(paused,0);
                    psx_mod_write_word(flags,psx_mod_read_word(flags)|0x4000u);
                    g.call(fn_resume_sound,0,0,0,0);g.call(fn_resume_music,0,0,0,0);
                    resumed=true;
                }
            }
            busy=false;
            ++finals;
            if(trace()) std::fprintf(stderr,"[TTK menu] final %d\n",(int)f);
        }
        owned=false;page=Page::Options;screen=-1;return_item=Act::Resume;direct_open=false;
        if(give_up_vista && !vista_fail_open()) {
            // The page could not open after all: GIVE UP as before.
            busy=true;
            {Guest g(cpu);g.call(fn_event,event_restart,0,0,0);}
            busy=false;
        }
        return true;
    }
    // D08G10: a pad code entered on the list, run where the original ran it: in
    // the pause dispatch, with its own confirmation sound.
    if(pad_cheat_pending!=Cheat::None) {
        const Cheat code=pad_cheat_pending;pad_cheat_pending=Cheat::None;
        if(owned && page==Page::Pause && sub==ours_sub) {
            char said[64]="";
            busy=true;
            {
                Guest g(cpu);
                g.call(fn_sound,sound_cheat,0,0,0);
            }
            pad_cheat(cpu,code,said,sizeof said);
            busy=false;
            pause_note=said;for(char& ch:pause_note) ch=(char)std::toupper((unsigned char)ch);
            pause_note_until=SDL_GetTicks()+3000;
            list_refresh();
        }
    }
    if(sub==pause_top) {
        pad_typing.reset();pause_note.clear();
        death_prompt_clear(); // D42: Escape on the death scene; Open presses
        death_scene=false;    // made in the pause menu are dropped on return
        // D19Q: the displayed image is still the last of play.
        pause_thumb_ok=savestate_grab_thumb(pause_thumb)!=0;
        open_list(Page::Pause,return_item);return_item=Act::Resume;
        // D20: F2 / F3 (or a quick key with no slot yet): straight to the page.
        if(direct!=Page::Options && SDL_GetTicks()<=direct_until) {
            if(direct==Page::Save) open_save(); else open_load(Page::Pause);
            direct_open=true;
        }
        direct=Page::Options;
        owned=true;back_label="RESUME";++entries;
        input_release_for_menu();
        psx_mod_write_half(pause_screen,ours_sub);
        return true;
    }
    if(sub==death_top) {
        death_prompt_clear();
        if(vista_fail_reopen) {
            // D20L2: the death screen a timeout opened right after loading a
            // save from the given-up stage's page: GIVE UP at once, unseen
            // and silent, which reopens the page.
            vista_fail_reopen=false;
            if(challenge() && psx_mod_read_byte(player_state)==state_waiting) {
                open_list(Page::Death,Act::Quit);owned=true;
                psx_mod_write_half(pause_screen,death_sub);
                pending_final=Final::DeathQuit;quiet_resume=true;fail_reload=true;
                std::fprintf(stderr,"[TTK vista] the death screen after a given-up stage's load: its page again\n");
                return true;
            }
        }
        open_list(Page::Death,Act::Continue);owned=true;++entries;
        input_release_for_menu();
        psx_mod_write_half(pause_screen,death_sub);
        return true;
    }
    if(!sub) return_item=Act::Resume;
    if(!owned && !resumed && (sub==ours_sub || sub==death_sub)) {
        // A savestate saved on one of our screens: the list again. (Not after
        // our own resume: the level start after the death screen's RESTART
        // LEVEL runs this tick through 0x800220f4 before the composition
        // clears the value.)
        open_list(sub==death_sub ? Page::Death : Page::Pause,Act::Resume);
        owned=true;back_label="RESUME";
        if(!thumb_from_load) pause_thumb_ok=false; // an F7 load: no picture of its play
        thumb_from_load=false;
        return true;
    }
    if(sub==death_sub) return true;
    if(page!=Page::Options && sub==ours_sub) return true;
    page=Page::Options;
    return false; // OPTIONS and its screens: D19's own handling
}

// D19J: the title pages, at state 12's call before its sub-screen dispatch
// (the pad was read just before). True when the tick is done.
bool title_tick(CPUState* cpu,const MenuContext* c) {
    if(cpu->gpr[31]!=from_options) {
        // A load loop's backdrop (D19O): the menu is drawn over the loading
        // logo, so it moves there too. Confirm and Back wait for a normal tick.
        if(!owned || !title_page(page)) return true;
        size_t i=0;
        busy=true;
        {
            Guest g(cpu);
            click_learn(g); // D19AJ
            for(;i<title_cmds.size() && title_cmds[i]!=Cmd::Confirm && title_cmds[i]!=Cmd::Back && title_page(page);++i) {
                const int s=title_command(title_cmds[i].cmd,0,title_cmds[i].arg);
                if(s>=0 && !(s==1 && click_now())) g.call(fn_sound,counted_sound((uint32_t)s),0,0,0);
            }
        }
        busy=false;
        title_cmds.erase(title_cmds.begin(),title_cmds.begin()+(std::ptrdiff_t)i);
        return true;
    }
    if(!owned) {
        // A savestate saved on one of our pages: the main menu again.
        enter_main();owned=true;back_label=c->back_label;title_cmds.clear();
    }
    if(!title_page(page) && page!=Page::Ask && page!=Page::Load && page!=Page::LoadAsk && page!=Page::DeleteAsk && page!=Page::Levels && page!=Page::Credits && page!=Page::Update) return false;
    busy=true;
    {
        Guest g(cpu);
        click_learn(g); // D19AJ
        size_t i=0;
        for(;i<title_cmds.size() && pending_state<0 && title_page(page);++i) {
            const int s=title_command(title_cmds[i].cmd,0,title_cmds[i].arg);
            if(s>=0 && !(s==1 && click_now())) g.call(fn_sound,counted_sound((uint32_t)s),0,0,0);
        }
        // D19K: keys queued behind the one that opened LOAD GAME (or QUIT
        // GAME?) act on that page, as they would have a moment later.
        for(;i<title_cmds.size() && pending_state<0 && (page==Page::Load || page==Page::LoadAsk || page==Page::DeleteAsk || page==Page::Ask || page==Page::Levels || page==Page::Credits || page==Page::Update);++i) {
            switch(title_cmds[i].cmd) {
            case Cmd::Left: change(-1,0);break; case Cmd::Right: change(1,0);break; case Cmd::Up: move(-1);break;
            case Cmd::Down: move(1);break;
            case Cmd::Confirm: confirm();break;
            case Cmd::Back: back(0);break;
            default: break;
            }
        }
        title_cmds.clear();
        for(Cmd cmd:second_character_cmds) {
            if(page!=Page::Character || pending_state>=0) break;
            const int s=title_command(cmd,1);
            if(s>=0) g.call(fn_sound,counted_sound((uint32_t)s),0,0,0);
        }
        second_character_cmds.clear();
        if(title_enter) {
            // State 6: the idle time starts again and the level choice resets.
            // D17BG's notice of a missing graphics driver was here. It is up
            // from the first picture now, for the title can take minutes to
            // get this far without a driver (driver_notice.cpp, D24L). These
            // lines fill its place: the training counts of the release build
            // name the functions below by their line.
            psx_mod_write_half(fe_timer,idle_fields);
            psx_mod_write_half(level_choice,0);
            title_enter=false;
        }
        update_tick();if(page==Page::Press && pending_state<0) press_tick();   // D20L
        if(page==Page::Main && pending_state<0) {
            // State 7: back to PRESS START (state 4) after the idle time.
            if(title_activity) psx_mod_write_half(fe_timer,idle_fields);
            const uint16_t t=(uint16_t)(psx_mod_read_half(fe_timer)-psx_mod_read_half(fe_fields));
            psx_mod_write_half(fe_timer,t);
            if((int16_t)t<=0) pending_state=state_start;
        }
        title_activity=false;
    }
    busy=false;
    return psx_mod_read_half(c->sub)==title_sub;
}

#include "credits_page.inc"   // D19AQ
// D19J: the frontend tick's entry (0x80022324), before the pad read and the state dispatch: the original main menu (state 6 or 7) and its pages (8, 9) become ours before their handlers draw anything, and a state chosen on our
// pages in the last tick is set.
#include "title_vista.inc"   // D19AM
#include "update_page.inc"
void title_entry(CPUState* cpu) {
    (void)cpu;
    if(!enabled() || psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail) return;
    if(psx_mod_read_half(game_mode)!=0) return;
    ensure_init();
    if(!authentic()) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    savestate_check();
    title_vista_tick();screen_dim(owned && (page==Page::Credits || update_dims()));   // D19AM; D19AQ; D24V
    if(handoff==Handoff::Armed) handoff=Handoff::None; // the handler never ran
    const uint16_t state=psx_mod_read_half(fe_state);
    // D19B (developer, DNTTK_MENU_TRACE): frontend state changes at tick entry.
    static const bool trace=std::getenv("DNTTK_MENU_TRACE")!=nullptr;
    static uint32_t traced=0xffffffffu;
    const uint32_t now_state=(uint32_t)state<<16|psx_mod_read_half(contexts[0].sub);
    if(trace && now_state!=traced) {std::fprintf(stderr,"[TTK menu trace] field %llu tick state %u sub %u owned %d page %d demo %u\n",(unsigned long long)s_frame_count,state,psx_mod_read_half(contexts[0].sub),owned?1:0,(int)page,psx_mod_read_half(demo_load));traced=now_state;}
    // D19R: the card probe (state 1) and the file read (state 2) block the
    // main loop in the BIOS card driver, which advances once per VBlank, for
    // about 90 fields with nothing new on screen. Those VBlanks run unpaced:
    // the guest sees the same fields, the player no black pause. The budget
    // is renewed each tick and bounds a wait that never returns.
    if(state==state_card || state==state_save_file) {psx_mod_request_unpaced(card_unpaced_budget);card_unpaced=true;}
    else if(card_unpaced) {psx_mod_request_unpaced(0);card_unpaced=false;}
    if(pending_state>=0) {
        if(state==contexts[0].state_value && psx_mod_read_half(contexts[0].sub)==title_sub) {
            psx_mod_write_half(fe_state,(uint16_t)pending_state);
            if(handoff==Handoff::Pending) handoff=Handoff::Armed;
        } else handoff=Handoff::None;
        pending_state=-1;owned=false;page=Page::Options;screen=-1;title_cmds.clear();
        return;
    }
    if(handoff!=Handoff::None) return;
    // D19K: the memory card check without its PlayStation presentation: no
    // waits before the probe and the file read (the card work itself runs as
    // before, so the saved settings still load), and no card message: state 3
    // continues as its CONTINUE does.
    if(state==state_card && (int16_t)psx_mod_read_half(card_status)<-1) {psx_mod_write_half(card_status,0xffff);++card_skips;}
    else if(state==state_save_file && (int16_t)psx_mod_read_half(card_wait)<0) {psx_mod_write_half(card_wait,0);++card_skips;}
    else if(state==state_card_message) {psx_mod_write_half(fe_state,state_start);++card_skips;return;}
    if(split_return_main && state>=6 && state<=state_character) {
        split_return_main=false;enter_main();
    } else if(state==6 || state==7) {
        enter_main();
    } else if(state==state_start || state==state_start+1) {
        enter_press(state==state_start);   // D20L
    } else if(state==state_difficulty || state==state_character) {
        // A savestate saved on the original's pages: ours.
        if(state==state_character) enter_character();
        else if(half(players_choice)==2) enter_two();
        else enter_difficulty();
    } else return;
    owned=true;screen=-1;top=0;back_label=contexts[0].back_label;title_cmds.clear();title_activity=false;++entries;
    psx_mod_write_half(fe_state,contexts[0].state_value);
    psx_mod_write_half(contexts[0].sub,title_sub);
}

// Our page for this image, once per image. The title draws it at the view
// composition (game_menu_frame). D19I: gameplay draws it at the pause
// dispatch, after 0x80025f28 has put the paused world's darkening quad into the
// drawing chain that follows the composition: the original pause text is drawn
// there too. Drawn at the composition, our text went into the world's chain,
// under that quad and behind Duke, at about half brightness.
uint64_t skip_owned=0,skip_screen=0,skip_image=0,drawn_calls=0;uint32_t skip_ra=0;   // diagnostic
// ---- D19Z8: the menu layer ----
// Every packet a page draws (glyphs, sprites, prompt keys, our art and its
// VRAM loads) goes into ordering-table slot 0 through the linker 0x8002bc18:
// bucket 0x800d27a0 + 8 * slot holds {newest packet, oldest packet}, a packet
// links to the previous newest, and an empty bucket sets bit slot of the
// bitmap 0x800d26a0. The GPU walks a bucket newest first. While the OpenGL
// presenter draws the layer (it asks ttk_menu_layer_quads on every present),
// the page is drawn into an emptied bucket; the bucket and bitmap are then put
// back, so the game's own picture has no menu, and the chain becomes the
// layer: every opaque textured quad (POLY_FT4 0x2C / 0x2D, all our pages
// draw) with its texels decoded into an RGBA atlas, the chain's VRAM loads
// applied in order (one scratch cell serves several pieces, D19AG). The
// presenter draws it over every present (gpu_gl_renderer gl_draw_menu_layer).
// Anything else in the chain (semi-transparency, a texture window) puts the
// chain back into the picture instead. DNTTK_MENU_LAYER=0 (developer) keeps
// the pages in the picture.
constexpr uint32_t ot_bucket0=0x800d27a0u, ot_bitmap=0x800d26a0u;
std::atomic<int> layer_console{-1};   // D19Z8 developer console "menulayer 0|1" (-1: the environment)
bool layer_dev_off() {
    static const bool v=[]{const char* t=std::getenv("DNTTK_MENU_LAYER");return t && *t=='0';}();
    const int c=layer_console.load();
    return c>=0 ? c==0 : v;
}
bool layer_trace() {static const bool v=std::getenv("DNTTK_MENU_LAYER_TRACE")!=nullptr;return v;}
std::atomic<uint32_t> layer_asked{0};   // SDL_GetTicks of the presenter's last ask (0: never)
bool layer_presenter() {const uint32_t t=layer_asked.load();return t && SDL_GetTicks()-t<250u;}
constexpr int layer_atlas_w=512, layer_atlas_max_h=4096;
// The atlas of one page and its variants: tiles are decoded once per distinct
// content (the variants repeat most glyphs).
struct LayerAtlas {
    std::vector<uint32_t> px;   // ARGB, layer_atlas_w wide
    int shelf_x=0,shelf_y=0,shelf_h=0;
    std::unordered_map<uint64_t,std::pair<int,int>> tiles;
    int height() const {return std::max(1,shelf_y+shelf_h);}
};
struct LayerPage {
    int selection=-1;           // the page's selection it was drawn with
    std::vector<float> tris;    // 20 floats a triangle (gl_draw_menu_layer)
    std::shared_ptr<const OverlayImage> overlay;   // LOAD / SAVE: its own thumbnail overlay, when it differs from the drawn page's
};
// The presenter's overlay choice for this present (ttk_menu_thumb_image): 0 the
// drawn page's, 1 layer_thumb (empty: none).
int layer_thumb_mode=0;std::shared_ptr<const OverlayImage> layer_thumb;
struct LayerImage {
    std::vector<LayerPage> pages;   // [0] the drawn page, then its variants
    std::vector<uint32_t> atlas;
    int ah=0;uint32_t gen=0;uint64_t field=0;bool on=false;
    uint16_t mode=0;    // D19AM: the game mode it was drawn in
    bool blink=false;   // D19AM: PRESS START: pages[k] with press_blank_selection while the blink is off
};
std::mutex layer_mutex;
LayerImage layer_live;   // the emulation thread's latest page (under layer_mutex)
uint64_t layer_captures=0,layer_fallbacks=0,layer_clears=0,layer_asks=0,layer_variant_shows=0,layer_variant_us=0,layer_reuses=0;unsigned layer_last_quads=0,layer_last_nodes=0,layer_variants=0;
int layer_fail_cmd=-1;
uint64_t layer_draw_ticks=0,layer_build_ticks=0,layer_ask_ticks=0,layer_misses=0,layer_resets=0;int layer_miss_want=-1;unsigned layer_miss_count=0;   // D19Z8 diagnostics: variant guest draws, captures
// Diagnostics (D19Z8 harness): the performance counter and selection of each
// change of the selection presented (with the layer) and drawn (any page).
struct SelMark {uint64_t t=0;int sel=-1;};
SelMark layer_shown_ring[8],layer_drawn_ring[8];unsigned layer_shown_n=0,layer_drawn_n=0;
int layer_shown_last=-2,layer_drawn_last=-2;
void layer_clear() {
    std::lock_guard<std::mutex> lock(layer_mutex);
    if(layer_live.on) {layer_live.on=false;++layer_clears;}
}
struct LayerCapture {
    uint32_t head=0,tail=0,bits=0;
    void begin() {
        head=psx_mod_read_word(ot_bucket0);tail=psx_mod_read_word(ot_bucket0+4);bits=psx_mod_read_word(ot_bitmap);
        psx_mod_write_word(ot_bucket0,0);psx_mod_write_word(ot_bucket0+4,0);
    }
    // The linker's own insertion into bucket 0 (the bitmap bit when it was empty).
    static void link(uint32_t node) {
        const uint32_t h=psx_mod_read_word(ot_bucket0);
        if(!h) {psx_mod_write_word(ot_bucket0,node);psx_mod_write_word(ot_bucket0+4,node);psx_mod_write_word(ot_bitmap,psx_mod_read_word(ot_bitmap)|1u);return;}
        psx_mod_write_word(node,(psx_mod_read_word(node)&0xff000000u)|(h&0xffffffu));
        psx_mod_write_word(ot_bucket0,node);
    }
    // Puts the bucket back; true when the chain became the layer in out (false:
    // the chain is linked into the picture as the game would have drawn it).
    bool end(LayerPage& out,LayerAtlas& atlas,int gx0,int gy0,int gw,int gh,bool relink=true) {
        const uint32_t first=psx_mod_read_word(ot_bucket0),last=psx_mod_read_word(ot_bucket0+4);
        psx_mod_write_word(ot_bucket0,head);psx_mod_write_word(ot_bucket0+4,tail);psx_mod_write_word(ot_bitmap,bits);
        std::vector<uint32_t> nodes;
        bool ok=true;
        if(first) for(uint32_t p=first;;) {
            if(p<0x80010000u || p>=0x80200000u || nodes.size()>=4096) {ok=false;break;}
            nodes.push_back(p);
            if(p==last) break;
            p=0x80000000u|(psx_mod_read_word(p)&0xffffffu);
        }
        if(ok) ok=build(nodes,out,atlas,gx0,gy0,gw,gh);
        if(!ok && relink) {
            // Newest first: link the oldest first.
            if(first && (nodes.empty() || nodes.back()==last)) for(auto it=nodes.rbegin();it!=nodes.rend();++it) link(*it);
            ++layer_fallbacks;
        }
        layer_last_nodes=(unsigned)nodes.size();
        return ok;
    }
    static bool build(const std::vector<uint32_t>& nodes,LayerPage& out,LayerAtlas& at,int gx0,int gy0,int gw,int gh) {
        const uint16_t* vram=gpu_get_vram();
        if(!vram || gw<=0 || gh<=0) return false;
        // The chain's VRAM loads so far, newest last (a few per page).
        struct Load {int x,y,w,h;uint32_t node,first;};
        std::vector<Load> loads;
        auto pix=[&](int x,int y)->uint16_t {
            x&=1023;y&=511;
            for(auto it=loads.rbegin();it!=loads.rend();++it)
                if(x>=it->x && x<it->x+it->w && y>=it->y && y<it->y+it->h) {
                    const uint32_t k=(uint32_t)((y-it->y)*it->w+(x-it->x));
                    const uint32_t v=psx_mod_read_word(it->node+4*(it->first+k/2+1));
                    return (uint16_t)(k&1 ? v>>16 : v&0xffff);
                }
            return vram[(uint32_t)y*1024u+(uint32_t)x];
        };
        out.tris.clear();
        std::vector<uint32_t> tile;
        for(const uint32_t node:nodes) {
            const uint32_t n=psx_mod_read_word(node)>>24;
            auto word=[&](uint32_t i) {return psx_mod_read_word(node+4*(i+1));};
            for(uint32_t i=0;i<n;) {
                const uint32_t w0=word(i),cmd=w0>>24;
                if(cmd==0x00 || cmd==0x01 || cmd==0xe1 || cmd==0xe3 || cmd==0xe4 || cmd==0xe5 || cmd==0xe6) {++i;continue;}
                if(cmd==0xe2) {if(w0&0xfffffu) {layer_fail_cmd=(int)cmd;return false;} ++i;continue;}
                if(cmd==0xa0) {
                    if(i+3>n) return false;
                    const uint32_t xy=word(i+1),wh=word(i+2);
                    const int x0=(int)(xy&0x3ff),y0=(int)((xy>>16)&0x1ff),w=(int)(wh&0xffff),h=(int)(wh>>16);
                    const uint32_t count=(uint32_t)(w*h),words=(count+1)/2;
                    if(i+3+words>n) return false;
                    if(w>0 && h>0 && x0+w<=1024 && y0+h<=512) loads.push_back({x0,y0,w,h,node,i+3});
                    else if(count) return false;
                    i+=3+words;continue;
                }
                if(cmd!=0x2c && cmd!=0x2d) {layer_fail_cmd=(int)cmd;return false;}
                if(i+9>n) return false;
                int xs[4],ys[4],us[4],vs[4];
                for(int k=0;k<4;++k) {
                    const uint32_t xy=word(i+1+2*k),uvw=word(i+2+2*k);
                    xs[k]=(int16_t)(xy&0xffff);ys[k]=(int16_t)(xy>>16);us[k]=(int)(uvw&0xff);vs[k]=(int)((uvw>>8)&0xff);
                }
                const uint32_t clut=word(i+2)>>16,tp=word(i+4)>>16;
                const int depth=(int)((tp>>7)&3),tpx=(int)(tp&15)*64,tpy=(int)((tp>>4)&1)*256;
                const int clx=(int)(clut&63)*16,cly=(int)((clut>>6)&511);
                if(depth==3) {layer_fail_cmd=0x100;return false;}
                const int u0=*std::min_element(us,us+4),u1=*std::max_element(us,us+4);
                const int v0=*std::min_element(vs,vs+4),v1=*std::max_element(vs,vs+4);
                const int tw=u1-u0+1,th=v1-v0+1;
                if(tw>layer_atlas_w) return false;
                tile.assign((size_t)tw*th,0u);
                uint64_t hash=1469598103934665603ull;
                for(int y=0;y<th;++y) for(int x=0;x<tw;++x) {
                    const int u=(u0+x)&255,v=(v0+y)&255;
                    uint16_t t;
                    if(depth==0) {const uint16_t p=pix(tpx+(u>>2),tpy+v);t=pix(clx+((p>>((u&3)*4))&15),cly);}
                    else if(depth==1) {const uint16_t p=pix(tpx+(u>>1),tpy+v);t=pix(clx+((p>>((u&1)*8))&255),cly);}
                    else t=pix(tpx+u,tpy+v);
                    uint32_t c=0;
                    if(t) {
                        auto e=[](int c5) {return (uint32_t)((c5*255+15)/31);};
                        c=0xff000000u|e(t&31)<<16|e((t>>5)&31)<<8|e((t>>10)&31);
                    }
                    tile[(size_t)y*tw+x]=c;
                    hash=(hash^c)*1099511628211ull;
                }
                hash=(hash^(uint64_t)tw<<32^(uint64_t)th)*1099511628211ull;
                int shelf_x,shelf_y;
                const auto found=at.tiles.find(hash);
                if(found!=at.tiles.end()) {shelf_x=found->second.first;shelf_y=found->second.second;}
                else {
                    if(at.shelf_x+tw>layer_atlas_w) {at.shelf_y+=at.shelf_h;at.shelf_x=0;at.shelf_h=0;}
                    if(at.shelf_y+th>layer_atlas_max_h) return false;
                    if((size_t)(at.shelf_y+th)*layer_atlas_w>at.px.size()) at.px.resize((size_t)std::min(layer_atlas_max_h,std::max({at.shelf_y+th,64,(int)(at.px.size()/layer_atlas_w)*2}))*layer_atlas_w,0u);
                    shelf_x=at.shelf_x;shelf_y=at.shelf_y;
                    for(int y=0;y<th;++y) std::memcpy(&at.px[(size_t)(shelf_y+y)*layer_atlas_w+shelf_x],&tile[(size_t)y*tw],(size_t)tw*4);
                    at.tiles[hash]={shelf_x,shelf_y};
                    at.shelf_x+=tw;at.shelf_h=std::max(at.shelf_h,th);
                }
                // Two triangles (0, 1, 2) and (1, 2, 3), as the renderer splits a
                // POLY_FT4, each with the shared PS1 uv model (gpu_uv.h): its
                // sampled-texel limits from the original uvs, then the +1 bump
                // of a mirrored axis, in atlas texels.
                static const int tri[2][3]={{0,1,2},{1,2,3}};
                for(const auto& t:tri) {
                    int txs[3],tys[3],tus[3],tvs[3],lim[4];
                    for(int k=0;k<3;++k) {txs[k]=xs[t[k]];tys[k]=ys[t[k]];tus[k]=us[t[k]];tvs[k]=vs[t[k]];}
                    psx_uv_tri_limits(txs,tys,tus,tvs,lim);
                    psx_uv_tri_mirror_offset(txs,tys,tus,tvs);
                    for(int k=0;k<3;++k) {
                        out.tris.push_back((float)(txs[k]-gx0)/(float)gw);
                        out.tris.push_back((float)(tys[k]-gy0)/(float)gh);
                        out.tris.push_back((float)(shelf_x+tus[k]-u0));
                        out.tris.push_back((float)(shelf_y+tvs[k]-v0));
                    }
                    out.tris.push_back((float)(shelf_x+std::clamp(lim[0],u0,u1)-u0));out.tris.push_back((float)(shelf_y+std::clamp(lim[1],v0,v1)-v0));
                    out.tris.push_back((float)(shelf_x+std::clamp(lim[2],u0,u1)-u0));out.tris.push_back((float)(shelf_y+std::clamp(lim[3],v0,v1)-v0));
                    out.tris.push_back((float)(w0&0xff));out.tris.push_back((float)((w0>>8)&0xff));
                    out.tris.push_back((float)((w0>>16)&0xff));out.tris.push_back((float)(cmd&1));
                }
                i+=9;
            }
        }
        return true;
    }
};
bool layer_live_on() {std::lock_guard<std::mutex> lock(layer_mutex);return layer_live.on && !layer_live.pages.empty();}
int layer_live_base() {std::lock_guard<std::mutex> lock(layer_mutex);return layer_live.pages.empty() ? -2 : layer_live.pages[0].selection;}
// The page was drawn again unchanged: the published one stays current.
void layer_touch() {std::lock_guard<std::mutex> lock(layer_mutex);layer_live.field=s_frame_count;++layer_captures;++layer_reuses;}
// The emulation thread's new page and its variants: published for the presenter.
void layer_publish(const std::vector<LayerPage>& pages,const LayerAtlas& atlas) {
    LayerImage img;
    img.ah=atlas.height();
    img.atlas.assign(atlas.px.begin(),atlas.px.begin()+(std::ptrdiff_t)std::min(atlas.px.size(),(size_t)img.ah*layer_atlas_w));
    img.atlas.resize((size_t)img.ah*layer_atlas_w,0u);
    img.pages=pages;
    std::lock_guard<std::mutex> lock(layer_mutex);
    const bool same_atlas=layer_live.on && img.ah==layer_live.ah && img.atlas==layer_live.atlas;
    img.gen=same_atlas ? layer_live.gen : layer_live.gen+1;
    img.field=s_frame_count;img.on=true;img.blink=page==Page::Press;img.mode=psx_mod_read_half(game_mode);
    layer_last_quads=img.pages.empty() ? 0u : (unsigned)(img.pages[0].tris.size()/20);
    layer_variants=(unsigned)img.pages.size();
    layer_live=std::move(img);
    ++layer_captures;
}
// D19Z8: the page's selection, as pointer_select sets it (-1: none).
int selection() {
    switch(page) {
    case Page::SaveAsk: case Page::LevelAsk: return save_choice;
    case Page::DeleteAsk: return delete_choice;
    case Page::Difficulty: return (int16_t)psx_mod_read_half(diff_cursor);   // the original's own cursors
    case Page::TwoPlayer: return (int16_t)psx_mod_read_half(two_cursor);
    case Page::Options: case Page::Pause: case Page::Death: case Page::Ask: case Page::Keys:
    case Page::Main: case Page::Load: case Page::Save: case Page::SoundTest: case Page::Episode: case Page::Multi: case Page::Press: case Page::Levels: case Page::Update: return cursor;
    default: return -1;
    }
}
// D19Z8: the selection the page will show next: on the title pages a row the
// pointer picked waits in title_cmds for the frontend tick (up to 100 ms).
int coming_selection() {
    int sel=selection();
    if(page==Page::Main || page==Page::Difficulty || page==Page::TwoPlayer || page==Page::Episode || page==Page::Multi)
        for(const TitleCmd& c:title_cmds) {
            if(c.cmd==Cmd::Pick) sel=c.arg;
            else return selection();   // a key's step or an action: no guess
        }
    return sel;
}
void draw_switch(Guest& g,const Geometry& geo) {
    switch(page) {
    case Page::Pause: draw_pause(g,geo);break;
    case Page::Death: draw_death(g,geo);break;
    case Page::Brief: draw_brief(g,geo);break;
    case Page::Ask: draw_ask(g,geo);break;
    case Page::Options: if(screen<0) draw_options(g,geo); else draw_settings(g,geo);break;
    case Page::Main: draw_main(g,geo);break;
    case Page::Press: draw_press(g,geo);break;
    case Page::Difficulty: draw_difficulty(g,geo);break;
    case Page::TwoPlayer: draw_two(g,geo);break;
    case Page::Character: draw_character(g,geo);break;
    case Page::Keys: draw_keys(g,geo);break;
    case Page::SoundTest: draw_sound_test(g,geo);break;
    case Page::Episode: draw_episode(g,geo);break;
    case Page::Multi: draw_multi(g,geo);break;
    case Page::Load: draw_load(g,geo);break;
    case Page::LoadAsk: draw_load_ask(g,geo);break;
    case Page::Save: draw_load(g,geo,true);break;
    case Page::SaveAsk: draw_save_ask(g,geo);break;
    case Page::DeleteAsk: draw_delete_ask(g,geo);break;
    case Page::Credits: draw_credits(g,geo);break; case Page::Update: draw_update(g,geo);break; case Page::Levels: draw_levels(g,geo);break;        // D19AQ; D08G10
    case Page::LevelAsk: draw_level_ask(g,geo);break;
    }
}
// D19Z8: the page as drawn with each other row selected that the pointer can
// select (its Row and Slider hotspots, as pointer_select would leave it), so
// the presenter can show the row under the pointer, or a selection the menu
// made after the last draw, on the next present. A variant depends only on the
// page's content and its row, so it stands while the content does: every page
// draw is captured into one persistent atlas (identical tiles land on the same
// texels), and a draw that matches the cached variant of its own selection
// keeps the cache. Otherwise the cache restarts from this draw. Missing
// variants are drawn a few at a time (about 3 ms a draw, the rows nearest the
// selection first), each captured, the menu's state put back and the shared
// glyph ring rewound (the packets were copied). LOAD / SAVE (their thumbnail
// follows the cursor), pages without a selection and slider drags have none.
struct LayerCache {
    LayerAtlas atlas;
    std::vector<LayerPage> pages;   // one per selection
    Page page=Page::Options;int screen=-2,top=-1;
} layer_cache;
int layer_variant_row_ok(int r) {
    switch(page) {
    case Page::Options: return screen<0 ? r<option_rows() : r<(int)screens[screen].rows.size() && !screens[screen].rows[r].heading;
    case Page::Pause: case Page::Death: case Page::Main: return r<(int)list.size();
    case Page::Difficulty: case Page::TwoPlayer: return r<4;
    case Page::Episode: return r<episode_count;
    case Page::Multi: case Page::Press: return r<1;
    case Page::Load: case Page::Save: return r<SAVESTATE_SLOTS;
    case Page::Ask: case Page::SaveAsk: case Page::DeleteAsk: case Page::LevelAsk: return r<=1;
    case Page::Levels: return level_row_ok(r); case Page::Update: return r<update_rows();   // D08G10; D24V
    case Page::Keys: return r<key_row_count && key_rows[r].action>=0;
    case Page::SoundTest: return r<(int)test_view.size();
    default: return false;
    }
}
void layer_after_draw(CPUState* cpu,const Geometry& geo,LayerCapture& cap) {
    LayerCache& C=layer_cache;
    if(C.page!=page || C.screen!=screen || C.top!=top || C.atlas.height()>layer_atlas_max_h/2) {C=LayerCache{};C.page=page;C.screen=screen;C.top=top;}
    LayerPage base;base.selection=selection();
    if(!cap.end(base,C.atlas,geo.x0,geo.y0,geo.w,geo.h)) {layer_clear();C=LayerCache{};return;}
    auto find=[&](int sel)->LayerPage* {for(LayerPage& p:C.pages) if(p.selection==sel) return &p;return nullptr;};
    bool changed=false;
    if(LayerPage* cached=find(base.selection)) {
        if(cached->tris!=base.tris) {C.pages.clear();changed=true;++layer_resets;}
    } else if(!C.pages.empty()) {C.pages.clear();changed=true;++layer_resets;}   // cannot tell: restart
    else changed=true;
    if(C.pages.empty()) C.pages.push_back(base);
    // Missing variants, nearest the selection first, within the budget.
    bool added=false;
    if(base.selection>=0 && !key_wait && !(ptr_press.on && ptr_press.drag)) {
        std::vector<int> rows;
        for(const Hotspot& h:hot_shown)
            if((h.kind==Hot::Row || h.kind==Hot::Slider) && h.index>=0 && layer_variant_row_ok(h.index) && !find(h.index)
               && std::find(rows.begin(),rows.end(),h.index)==rows.end()) rows.push_back(h.index);
        std::sort(rows.begin(),rows.end(),[&](int a,int b) {return std::abs(a-base.selection)<std::abs(b-base.selection);});
        const uint64_t f=SDL_GetPerformanceFrequency(),t0=SDL_GetPerformanceCounter(),budget=f*3/1000;
        const int keep_cursor=cursor,keep_top=top,keep_save=save_choice,keep_delete=delete_choice;
        const std::string keep_key=key_note,keep_load=load_note;
        const uint16_t keep_diff=psx_mod_read_half(diff_cursor),keep_two=psx_mod_read_half(two_cursor);
        const uint32_t ring=psx_mod_read_word(glyph_next);
        Overlay drawn_overlay;
        {std::lock_guard<std::mutex> lock(thumb_mutex);if(overlay_valid) drawn_overlay=overlay_shown;}
        for(const int r:rows) {
            if(SDL_GetPerformanceCounter()-t0>budget) break;
            switch(page) {
            case Page::SaveAsk: case Page::LevelAsk: save_choice=r&1;break;
            case Page::DeleteAsk: delete_choice=r&1;break;
            case Page::Difficulty: psx_mod_write_half(diff_cursor,(uint16_t)r);break;
            case Page::TwoPlayer: psx_mod_write_half(two_cursor,(uint16_t)r);break;
            default: cursor=r;break;
            }
            if(page==Page::Keys) key_note.clear();
            if(page==Page::Load || page==Page::Save) load_note.clear();
            overlay_capturing=true;overlay_captured=Overlay{};overlay_next=Overlay{};
            LayerCapture vc;
            vc.begin();
            const uint64_t d0=SDL_GetPerformanceCounter();
            {Guest g(cpu);draw_switch(g,geo);}
            const uint64_t d1=SDL_GetPerformanceCounter();
            LayerPage v;v.selection=selection();
            const bool ok=vc.end(v,C.atlas,geo.x0,geo.y0,geo.w,geo.h,false);
            layer_draw_ticks+=d1-d0;layer_build_ticks+=SDL_GetPerformanceCounter()-d1;
            psx_mod_write_word(glyph_next,ring);
            overlay_capturing=false;
            cursor=keep_cursor;top=keep_top;save_choice=keep_save;delete_choice=keep_delete;key_note=keep_key;load_note=keep_load;
            psx_mod_write_half(diff_cursor,keep_diff);psx_mod_write_half(two_cursor,keep_two);
            // The thumbnail and save time this selection shows (LOAD / SAVE).
            if(!(overlay_captured==drawn_overlay)) {
                auto img=std::make_shared<OverlayImage>();
                if(overlay_captured.slot>=0 || overlay_captured.level>=0 || !overlay_captured.lines.empty()) overlay_compose(overlay_captured,*img);
                v.overlay=std::move(img);
            }
            if(ok && !find(v.selection)) {C.pages.push_back(std::move(v));added=true;}
        }
        if(f) layer_variant_us=(SDL_GetPerformanceCounter()-t0)*1000000ull/f;
    }
    // D19AM: PRESS START's copy without the prompt (its blink, by the clock).
    if(page==Page::Press && press_ready() && !find(press_blank_selection)) {
        const uint32_t ring=psx_mod_read_word(glyph_next);
        overlay_capturing=true;overlay_captured=Overlay{};overlay_next=Overlay{};
        LayerCapture vc;
        vc.begin();
        press_draw_mode=2;
        {Guest g(cpu);draw_switch(g,geo);}
        press_draw_mode=1;
        LayerPage v;
        const bool ok=vc.end(v,C.atlas,geo.x0,geo.y0,geo.w,geo.h,false);
        v.selection=press_blank_selection;
        psx_mod_write_word(glyph_next,ring);
        overlay_capturing=false;
        if(ok) {C.pages.push_back(std::move(v));added=true;}
    }
    // Publish: the drawn page first, then the other variants.
    const bool fresh=changed || added || !layer_live_on() || layer_live_base()!=base.selection;
    if(!fresh) {layer_touch();return;}
    std::vector<LayerPage> out;out.reserve(C.pages.size());
    out.push_back(base);
    for(const LayerPage& p:C.pages) if(p.selection!=base.selection) out.push_back(p);
    layer_publish(out,C.atlas);
}
void draw_page(CPUState* cpu,const MenuContext* c) {
    if(vista_end==VistaEnd::Open && psx_mod_read_half(game_mode)==1) return;   // D20L: drawn at the flip
    // D20L: the page's host overlay (a title line, a thumbnail) goes with the
    // layer, not 250 ms later (the pause title stayed a moment after Escape).
    if(!owned) {++skip_owned;skip_ra=cpu->gpr[31];layer_clear();thumb_hide();return;}
    if(!our_screen(c,psx_mod_read_half(c->sub))) {++skip_screen;skip_ra=cpu->gpr[31];layer_clear();thumb_hide();return;}
    if(c->mode==1 && !psx_mod_read_half(paused)) {layer_clear();thumb_hide();return;} // only over the paused world
    const uint32_t image=psx_mod_read_word(image_counter);
    if(image==last_image && cpu->gpr[31]==last_draw_ra) {++skip_image;skip_ra=cpu->gpr[31];return;}
    ++drawn_calls;
    last_image=image;last_draw_ra=cpu->gpr[31];
    ttk_menu_drawn(); // D19B diagnostics
    // (D20L: the pause, briefing, main and PRESS START pages commit their title lines.)
    if(page!=Page::Load && page!=Page::LoadAsk && page!=Page::Save && page!=Page::SaveAsk && page!=Page::DeleteAsk &&
       page!=Page::Pause && page!=Page::Brief && page!=Page::Main && page!=Page::Press && page!=Page::Levels && page!=Page::LevelAsk && page!=Page::Credits && page!=Page::Update) thumb_hide();
    list_refresh();   // D08G10
    busy=true;
    const bool layer=!layer_dev_off() && layer_presenter(); // D19Z8
    LayerCapture cap;
    if(layer) cap.begin();
    press_draw_mode=layer ? 1 : 0;   // D19AM: the layer blinks the prompt
    {
        Guest g(cpu);
        const Geometry geo=read_geometry();
        hot_begin(); // D19Z
        draw_switch(g,geo);
        hot_end(geo.x0,geo.y0,geo.w,geo.h); // D19Z
        if(selection()!=layer_drawn_last) {layer_drawn_last=selection();layer_drawn_ring[layer_drawn_n++%8]={SDL_GetPerformanceCounter(),layer_drawn_last};}
        // Diagnostics only (DNTTK_TEST_MENU_TEXT=<text>): the text in both
        // menu fonts at the top of every page (D19T glyph checks).
        static const char* test_text=std::getenv("DNTTK_TEST_MENU_TEXT");
        if(test_text) {g.say(test_text,0,-110,font_small|centre);g.say(test_text,0,96,font_menu|centre);}
    }
    if(layer) {
        const Geometry geo=read_geometry();
        layer_after_draw(cpu,geo,cap);
        if(layer_trace()) std::fprintf(stderr,"[TTK layer] page %d nodes %u quads %u variants %u atlas %d fallbacks %llu fail %d us %llu (draw %llu build %llu us total)\n",(int)page,layer_last_nodes,layer_last_quads,layer_variants,layer_live.ah,(unsigned long long)layer_fallbacks,layer_fail_cmd,(unsigned long long)layer_variant_us,(unsigned long long)(layer_draw_ticks/(SDL_GetPerformanceFrequency()/1000000)),(unsigned long long)(layer_build_ticks/(SDL_GetPerformanceFrequency()/1000000)));
    } else layer_clear();
    busy=false;
    ++draws;
}

// D20B: the one-player statistics screen is ours (Modernized, the authentic
// code, not a replay, not the memory card's SAVE GAME page).
bool stats_ours() {
    return enabled() && !psx_mod_replay_active() && !g_precise_mode && !g_ls_mode && !g_psx_call_bail
        && psx_mod_read_half(game_mode)==2 && psx_mod_read_word(players)==1 && psx_mod_read_half(stats_page)!=1 && authentic();
}
// D20L1: the stage messages of the challenge stages (KILL ALL ENEMIES AND
// ESCAPE / BEFORE TIME RUNS OUT at the start, ALL ENEMIES DESTROYED once the
// last enemy is down) are drawn in play by the routine 0x80094cd4 (text call
// return 0x80094db8, to 0x80094ff8), centered over the view. Under the
// level-end page the second message overlapped COMPLETED, and the console's
// vista mode kept both over the picture: there the call draws the string's
// empty end, in the live frame and in the redraws (vista_picture_quiet). The
// game's message timers run on.
constexpr uint32_t stage_message_begin=0x80094cd4, stage_message_end=0x8009501c;
uint64_t stage_messages_hidden=0;   // diagnostic
void vista_text_entry(CPUState* cpu) {
    const uint32_t ra=cpu->gpr[31];
    if(ra<stage_message_begin || ra>=stage_message_end) return;
    if(!vista_picture_quiet()) return;
    uint32_t end=cpu->gpr[4];
    if(end<0x80010000u || end>=0x80200000u) return;
    for(int i=0;i<128 && psx_mod_read_byte(end);++i) ++end;
    if(!psx_mod_read_byte(end)) {cpu->gpr[4]=end;++stage_messages_hidden;}
}
// The original screen's text (0x8008b454 called from its drawing) draws the
// string's empty end: our page is drawn in its place.
void stats_text_entry(CPUState* cpu) {
    const uint32_t ra=cpu->gpr[31];
    if(!((ra>=stats_one_begin && ra<stats_one_end) || (ra>=stats_challenge_begin && ra<stats_challenge_end))) return;
    if(!stats_ours()) return;
    uint32_t end=cpu->gpr[4];
    for(int i=0;i<64 && psx_mod_read_byte(end);++i) ++end;
    if(!psx_mod_read_byte(end)) cpu->gpr[4]=end;
}
uint64_t stats_entries=0, stats_continues=0;   // diagnostic
// Gameplay ends towards the statistics screen: keep the level's last image.
void gameplay_exit_entry() {
    if(!enabled() || psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail) return;
    const uint8_t code=psx_mod_read_byte(end_code);
    if(psx_mod_read_word(players)!=1 || !(code==4 || (code==0xfe && challenge()))) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    end_thumb_ok=savestate_grab_thumb(end_thumb)!=0;
}
// The flip at the end of the statistics screen's tick (0x8001fcbc called from
// 0x80027df8): open the page, act, draw it into this image, and hold the
// original's timer so it never shows its prompts or reads the pad.
// ---- D20D: best times, per level and difficulty ----
// ttk-best-times.txt beside the savestates (never the memory card): one line
// "level difficulty milliseconds" per record. A finished level (not a
// savestate loaded onto the statistics screen) records its TIME TAKEN when it
// is the first or a shorter one; the screen then reads NEW BEST!.
std::string best_times_path() {
    const char* dir=savestate_dir();
    return dir && *dir ? std::string(dir)+"/ttk-best-times.txt" : std::string();
}
struct BestTime {int level,difficulty;uint32_t ms;};
std::vector<BestTime> best_times_read(const std::string& path) {
    std::vector<BestTime> out;
    if(FILE* f=std::fopen(path.c_str(),"rb")) {
        int l,d;unsigned long ms;
        while(std::fscanf(f,"%d %d %lu",&l,&d,&ms)==3) if(l>=0 && l<32 && d>=0 && d<4 && ms) out.push_back({l,d,(uint32_t)ms});
        std::fclose(f);
    }
    return out;
}
void best_times_write(const std::string& path,const std::vector<BestTime>& all) {
    std::string text;
    for(const BestTime& b:all) {char line[48];std::snprintf(line,sizeof line,"%d %d %u\n",b.level,b.difficulty,b.ms);text+=line;}
    const std::string temp=path+".tmp";
    PsxStallPart part(PSX_STALL_FILE);
    if(FILE* f=std::fopen(temp.c_str(),"wb")) {
        const bool ok=std::fwrite(text.data(),1,text.size(),f)==text.size();
        if(std::fclose(f)==0 && ok && psx_replace_file(temp.c_str(),path.c_str())==0) return;
    }
    std::remove(temp.c_str());
    std::fprintf(stderr,"[TTK menu] could not write %s\n",path.c_str());
}
void stats_best_update(bool finished) {
    stats_best_ms=0;stats_new_best=false;
    const int n=level(), d=half(diff_cursor);
    const std::string path=best_times_path();
    if(path.empty() || n<0 || n>=32 || d<0 || d>3 || challenge()) return;
    std::vector<BestTime> all=best_times_read(path);
    auto it=std::find_if(all.begin(),all.end(),[&](const BestTime& b) {return b.level==n && b.difficulty==d;});
    if(it!=all.end()) stats_best_ms=it->ms;
    const uint32_t ms=psx_mod_read_word(player+0x398);
    if(!finished || !ms || (stats_best_ms && ms>=stats_best_ms)) return;
    if(it!=all.end()) it->ms=ms; else all.push_back({n,d,ms});
    best_times_write(path,all);
    stats_best_ms=ms;stats_new_best=true;
}
void stats_flip(CPUState* cpu) {
    if(cpu->gpr[31]!=stats_flip_ra) return;
    ensure_init();
    if(!stats_ours()) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    savestate_check();
    // D20L: the statistics were shown over the vista.
    const VistaEnd handed=vista_end;
    if(handed==VistaEnd::Continue || handed==VistaEnd::Save) {
        vista_end_reset(true);++vista_handoffs;
        if(handed==VistaEnd::Continue) {
            // Passed at once, unseen (the black holds until the next level).
            psx_mod_write_half(stats_result,0xffff);
            level_end_vista(0);end_thumb_ok=false;
            return;
        }
        // SAVE GAME: this page opens on SAVE GAME's list, its prompts at once,
        // fading up from the black; the best time was recorded at the vista.
        level_end_vista(0);
        pause_thumb_ok=end_thumb_ok;
        if(end_thumb_ok) std::memcpy(pause_thumb,end_thumb,sizeof pause_thumb);
        end_thumb_ok=false;thumb_from_load=false;resume_load=false;stats_after_load=false;
        stats_wait=0;stats_open=true;stats_continue=false;
        owned=true;screen=-1;top=0;direct_open=false;++entries;++stats_entries;
        open_save();
        input_release_for_menu();
    }
    if(!stats_open) {
        // The original's own wait on entry; none after a savestate load.
        stats_wait=stats_after_load ? 0 : stats_wait_fields;
        // The picture of play for SAVE GAME: the level's last image (taken
        // as gameplay ended), or the loaded slot's.
        if(!stats_after_load) {
            pause_thumb_ok=end_thumb_ok;
            if(end_thumb_ok) std::memcpy(pause_thumb,end_thumb,sizeof pause_thumb);
        } else if(!thumb_from_load) pause_thumb_ok=false;
        end_thumb_ok=false;
        stats_best_update(!stats_after_load);
        thumb_from_load=false;resume_load=false;
        stats_after_load=false;stats_open=true;stats_continue=false;
        owned=true;page=Page::Stats;screen=-1;cursor=0;top=0;direct_open=false;load_note.clear();++entries;++stats_entries;
        input_release_for_menu();
    } else stats_wait-=(int)psx_mod_read_word(tick_fields);
    busy=true;
    {
        Guest g(cpu);
        click_learn(g); // D19AJ
        if(pending_sound>=0) {g.call(fn_sound,counted_sound((uint32_t)pending_sound),0,0,0);pending_sound=-1;}
        const Geometry geo=read_geometry();
        hot_begin(); // D19Z
        switch(page) {
        case Page::Save: draw_load(g,geo,true);break;
        case Page::SaveAsk: draw_save_ask(g,geo);break;
        case Page::DeleteAsk: draw_delete_ask(g,geo);break;
        default: thumb_hide();draw_stats(g,geo);break;
        }
        hot_end(geo.x0,geo.y0,geo.w,geo.h);
        if(stats_continue) {
            // The original's Cross: its sound, then -1, and the run handler
            // leaves the mode after this flip (this image still shows the page).
            g.call(fn_sound,counted_sound(1),0,0,0);
            psx_mod_write_half(stats_result,0xffff);
            stats_continue=false;stats_open=false;owned=false;page=Page::Options;thumb_hide();++stats_continues;
        }
    }
    busy=false;
    ++draws;
    if(stats_open) psx_mod_write_half(stats_timer,stats_wait_fields);
}

// ---- D20L: the level end over a vista ----
// CONTINUE or SAVE GAME on the vista page: cut to black and let the countdown
// run out; stats_flip passes the original statistics or opens SAVE GAME.
namespace {
void vista_leave(VistaEnd how) {
    vista_end=how;
    if(how==VistaEnd::Continue) screen_fade_cut("continue");   // D17U1: the page holds and fades out
    level_end_vista(2);
    stats_open=false;stats_continue=false;owned=false;page=Page::Options;thumb_hide();layer_clear();
    if(how==VistaEnd::Save) sound(1);
}
}  // namespace
// Each gameplay composition (game_menu_frame) while the vista page is up:
// the page is drawn into the menu layer (the presenter draws it over every
// present, redraws included); the game's own picture keeps no text.
void vista_keep();void vista_fail_load(CPUState*);
void vista_draw(CPUState* cpu) {
    // After CONTINUE or SAVE GAME the countdown runs out into the statistics
    // mode; in play on another level, that never came: undo the black.
    if((vista_end==VistaEnd::Continue || vista_end==VistaEnd::Save) && psx_mod_read_half(game_mode)==1 &&
       level()!=vista_level) {
        std::lock_guard<std::recursive_mutex> lock(mutex);
        vista_end_reset(true);level_end_vista(0);end_thumb_ok=false;++vista_aborts;
        return;
    }
    if(vista_fail_reopen && vista_end==VistaEnd::None) vista_fail_load(cpu);   // D20L2
    if(vista_end!=VistaEnd::Open || psx_mod_read_half(game_mode)!=1) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    savestate_check();
    if(vista_end!=VistaEnd::Open) return;
    // The held exit went away under the page (the console's level or goto
    // started another level, a death): the page and the vista go with it.
    // D20L2: a given-up stage's page, when Duke leaves the waiting state
    // (the console's level, a restart).
    if(level()!=vista_level || (vista_failed ? psx_mod_read_byte(player_state)!=state_waiting : psx_mod_read_byte(exit_state)!=7)) {
        std::fprintf(stderr,"[TTK vista] the held exit ended under the page (level %d, exit state %u, Duke %u): closed\n",level(),psx_mod_read_byte(exit_state),psx_mod_read_byte(player_state));
        vista_end_reset(true);level_end_vista(0);end_thumb_ok=false;++vista_aborts;sound_fade_clear();
        stats_open=false;stats_continue=false;owned=false;page=Page::Options;thumb_hide();layer_clear();
        return;
    }
    if(vista_failed && !vista_saving) {vista_keep();psx_mod_write_word(stage_timer,0);}   // no exit countdown calls vista_hold
    const uint32_t image=psx_mod_read_word(image_counter);
    if(image==vista_image) return;
    vista_image=image;
    {const uint64_t since=SDL_GetTicks()-vista_opened;stats_wait=since<vista_wait_ms ? int(vista_wait_ms-since) : 0;}
    // Play reads no menu keys (the pause list's dispatch is not running):
    // the page takes them here, as the title does during a blocking load.
    input_menu_poll();
    if(vista_end!=VistaEnd::Open) {busy=false;return;}
    psx_mod_write_word(player+0x398,vista_time);   // TIME TAKEN stops at the exit
    busy=true;
    const Geometry geo=read_geometry();
    LayerCapture cap;
    cap.begin();
    {
        Guest g(cpu);
        click_learn(g);
        if(pending_sound>=0) {g.call(fn_sound,counted_sound((uint32_t)pending_sound),0,0,0);pending_sound=-1;}
        hot_begin();
        switch(page) {   // D20L: SAVE GAME over the vista too
        case Page::Save: draw_load(g,geo,true);break;
        case Page::SaveAsk: draw_save_ask(g,geo);break;
        case Page::DeleteAsk: draw_delete_ask(g,geo);break;
        default: thumb_hide();draw_stats(g,geo);break;
        }
        hot_end(geo.x0,geo.y0,geo.w,geo.h);
    }
    layer_after_draw(cpu,geo,cap);
    if(stats_continue) {
        const bool failed=vista_failed;
        {Guest g(cpu);g.call(fn_sound,counted_sound(1),0,0,0);}   // the original's Cross
        ++stats_continues;
        vista_leave(VistaEnd::Continue);
        // D20L2: GIVE UP's own event now: play ends into the statistics mode,
        // passed unseen (stats_flip), and the stage's exit code runs as before.
        if(failed) {Guest g(cpu);g.call(fn_event,event_restart,0,0,0);}
    }
    busy=false;
    ++draws;++vista_draws;
}
// ---- D20L4: the stage's death list over the live level ----
void death_live_close() {
    death_live=false;death_live_flag.store(false);
    owned=false;page=Page::Options;screen=-1;return_item=Act::Resume;layer_clear();thumb_hide();
}
// E on a stage's death scene (death_update_entry, game tick, lock held).
bool death_live_open() {
    if(death_live) return true;
    if(layer_dev_off() || !layer_presenter() || psx_mod_read_half(paused)) return false;
    open_list(Page::Death,Act::Continue);owned=true;back_label="CANCEL";++entries;
    death_live=true;death_live_flag.store(true);++death_live_opens;
    death_prompt_clear();input_release_for_menu();
    return true;
}
// Each composition while it is up: the keys, the page, and its choices with
// what the original's death screen does for them (REPLAY LEVEL's event;
// GIVE UP leaves Duke in the waiting state the screen would have, and D20L2's
// FAILED page opens over a vista).
void death_live_draw(CPUState* cpu) {
    if(!death_live) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    savestate_check();
    if(!death_live) return;
    list_refresh();   // D08G10
    if(psx_mod_read_half(game_mode)!=1 || !challenge() || !duke_dead() || psx_mod_read_half(paused) ||
       !owned || (page!=Page::Death && page!=Page::Ask && page!=Page::Levels && page!=Page::LevelAsk)) {
        std::fprintf(stderr,"[TTK menu] the live death list closed (mode %u, level %d, dead %d, page %d)\n",psx_mod_read_half(game_mode),level(),duke_dead()?1:0,(int)page);
        death_live_close();return;
    }
    const uint32_t image=psx_mod_read_word(image_counter);
    if(image==last_image) return;
    last_image=image;
    input_menu_poll();
    if(pending_final!=Final::None) {
        const Final f=pending_final;pending_final=Final::None;
        ++death_live_acts;
        bool vista=false;
        busy=true;
        {
            Guest g(cpu);
            g.call(fn_sound,counted_sound(1),0,0,0);
            // REPLAY LEVEL and GIVE UP act from the waiting state the
            // original's death screen leaves Duke in (+0x15 0x19, +0x35 1).
            if(f==Final::DeathContinue || f==Final::DeathQuit) {psx_mod_write_byte(player_state,state_waiting);psx_mod_write_byte(continue_request,1);}
            if(f==Final::DeathContinue) {
                // As the death screen's REPLAY LEVEL and the main loop's
                // resume after it (the reset, the player's resume flag).
                g.call(fn_event,event_replay,0,0,0);psx_mod_write_half(death_reset,1);
                const uint32_t flags=player+player_size*psx_mod_read_half(controller_pad)+player_flags;
                psx_mod_write_word(flags,psx_mod_read_word(flags)|0x4000u);
            }
            if(f==Final::DeathQuit) vista=true;
            // D08G10: as dnscotty on the death scene, which death_update_entry then holds.
            if(f==Final::DeathTravel) {screen_fade_cut("level select");death_travel=level_travel_menu(travel_to);}
        }
        busy=false;
        death_live_close();death_live_release=true;
        if(f==Final::DeathScene) {death_scene=true;++death_returns;}
        if(vista && !vista_fail_open()) {
            // No page after all: GIVE UP's own event, as before.
            busy=true;
            {Guest g(cpu);g.call(fn_event,event_restart,0,0,0);}
            busy=false;
        }
        return;
    }
    if(pending_sound>=0) {Guest g(cpu);g.call(fn_sound,counted_sound((uint32_t)pending_sound),0,0,0);pending_sound=-1;}
    busy=true;
    const Geometry geo=read_geometry();
    LayerCapture cap;
    cap.begin();
    {
        Guest g(cpu);
        click_learn(g);
        hot_begin();
        draw_switch(g,geo);
        hot_end(geo.x0,geo.y0,geo.w,geo.h);
    }
    layer_after_draw(cpu,geo,cap);
    busy=false;
    ++draws;
}
void boss_bar_hide_now();   // below, with the boss bar
// teleport.inc, each game frame of an exit's countdown (exit state 7, after
// Duke's line): true while the countdown is to be held.
// Each frame the page is up: Duke unseen, untouchable and still.
void vista_keep() {
    if(!psx_mod_read_half(god_flag)) psx_mod_write_half(god_flag,1);
    // Duke waits out of the picture: the native idle countdown (player
    // +0x240, 0x80053038) stays full, so no holster, fidget or knuckle
    // crack (console_idle.inc keeps its own idle off meanwhile).
    if(psx_mod_read_half(player+0x240)<3000) psx_mod_write_half(player+0x240,3000);
    vista_unseen();
}
// The page can open (Modernized, one player in play, the authentic code)
// and this level has a spot: v.
bool vista_can_open(VistaPose& v) {
    if(!enabled() || psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail) return false;
    if(psx_mod_read_half(game_mode)!=1 || psx_mod_read_word(players)!=1) return false;
    ensure_init();
    if(!authentic()) return false;
    // The page is drawn by the presenter's menu layer, only.
    if(layer_dev_off() || !layer_presenter()) return false;
    return vista_spot_pick(level(),v);
}
void vista_open(const VistaPose& v,bool failed);
bool level_select_toggle() {const bool on=!level_select_on.load();level_select_on.store(on);return on;}   // D08G10
bool death_list_live() {return death_live_flag.load();}   // D20L4
bool vista_hold(int32_t left_ms) {
    if(vista_end==VistaEnd::Open && vista_saving) return true;
    if(vista_end==VistaEnd::Open) {vista_keep();return true;}
    if(vista_end!=VistaEnd::None || left_ms>vista_hold_ms) return false;
    if(psx_mod_read_half(paused)) return false;
    VistaPose v;
    if(!vista_can_open(v)) return false;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    savestate_check();
    vista_open(v,false);
    return true;
}
// D20L2: GIVE UP on a challenge stage (the death list's, after the time ran
// out or Duke died): our statistics page over one of the stage's spots,
// reading FAILED, in place of the original's on black. True when it opened;
// the caller then sends no event (CONTINUE sends it).
bool vista_fail_open() {
    if(!challenge() || vista_end!=VistaEnd::None || psx_mod_read_byte(player_state)!=state_waiting) return false;
    VistaPose v;
    if(!vista_can_open(v)) return false;
    vista_open(v,true);
    return true;
}
// A savestate taken on that page (Duke waiting in play, unpaused: no other
// screen leaves him so) opens it again.
// A save taken after a timeout carries the timer as it was, so the game's
// check may open the death screen before this composition: the pause
// dispatch then takes it (gameplay_tick, death_top) and gives up at once.
void vista_fail_load(CPUState*) {
    if(psx_mod_read_half(game_mode)==1 && psx_mod_read_half(paused) && psx_mod_read_half(pause_screen)==death_top) return;
    vista_fail_reopen=false;
    if(psx_mod_read_half(game_mode)!=1 || psx_mod_read_half(paused) || !challenge()) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    if(vista_fail_open()) std::fprintf(stderr,"[TTK vista] a given-up stage's page reopened after a load\n");
}
void vista_open(const VistaPose& v,bool failed) {
    vista_set(v);
    level_end_vista(1);
    vista_god=psx_mod_read_half(god_flag);psx_mod_write_half(god_flag,1);
    if(psx_mod_read_half(player+0x240)<3000) psx_mod_write_half(player+0x240,3000);
    vista_unseen();
    vista_time=psx_mod_read_word(player+0x398);
    stats_best_update(true);
    end_thumb_ok=savestate_grab_thumb(end_thumb)!=0;   // SAVE GAME's picture of play
    stats_after_load=false;stats_open=true;stats_continue=false;stats_wait=1;vista_opened=SDL_GetTicks();
    owned=true;page=Page::Stats;screen=-1;cursor=0;top=0;direct_open=false;load_note.clear();++entries;++stats_entries;
    vista_end=VistaEnd::Open;vista_image=0;vista_level=level();++vista_opens;
    vista_failed=failed;
    if(failed) {++vista_fail_opens;vista_fail_timer=(int32_t)psx_mod_read_word(stage_timer);psx_mod_write_word(stage_timer,0);}
    boss_bar_hide_now();
    // D73: the level's sounds carry on a moment (an elevator still going
    // down), then fade; the music plays on.
    sound_fade_all(vista_sound_hold_ms,vista_sound_fade_ms);
    input_release_for_menu();
    std::fprintf(stderr,"[TTK vista] %s over the vista at %.0f %.0f %.0f %.1f %.1f room %d (level %d)\n",
                 failed ? "given-up stage" : "level end",v.eye[0],v.eye[1],v.eye[2],v.yaw,v.pitch,v.room,level());
}

// ---- D19Z12: the game over screen is ours ----
// Mode 3's handler 0x800283a0 (owned SLUS-00583), each tick: a nonzero movie
// selector 0x800c3d80 plays that movie and returns. Otherwise a set leave
// flag 0x800beb1c is cleared and starts a 300-field wait 0x800d2674; the art
// is drawn (0x8001fe60); when the wait is over the CONTINUE prompt (prompt
// helper 0x8008411c, Cross, text 0x19) is drawn, and while the wait still
// reads 0 a Cross press from the pad records sets the flag and returns 1
// (leave: the title follows); the flip 0x8001fcbc ends the tick.
// Here (Modernized, the authentic code), as the statistics screen (D20B):
// our page opens at the flip, takes over the wait and holds the original's,
// so it never draws its prompt or reads the pad; should its prompt come
// first (no wait), its text is blanked and the held wait, read again right
// after, skips the pad read. Our page draws the same prompt (hover, the PC
// key) at the flip, and its CONTINUE returns the original's 1.
constexpr uint32_t over_flip_ra=0x8002856c, prompt_text_ra=0x800841a8;
constexpr uint32_t over_selector=0x800c3d80, over_flag=0x800beb1c, over_timer=0x800d2674;
constexpr uint16_t over_hold=0x7fff;
constexpr int text_continue_id=0x19;
bool over_prompt_blanked=false;
// The screen is drawn once into one buffer (draw context 2: VRAM area
// (0, 0), 512 x 240, never cleared), so whatever is drawn over the art stays:
// a prompt drawn differently (another device's button, the blue hover) would
// land on the last one. The art under the prompt is kept from VRAM when the
// page opens (before any prompt reaches it) and loaded back just before the
// prompt each image.
constexpr uint32_t over_context=0x800d1de8+2*0xd0;
constexpr int band_left=-104, band_top=76, band_w=208, band_h=30; // menu units
uint16_t over_band[band_w*band_h];
bool over_band_ok=false;
int over_band_x=0, over_band_y=0;
void over_band_keep(const Geometry& geo) {
    over_band_ok=false;
    over_band_x=(int16_t)psx_mod_read_half(over_context)+band_left-geo.x0;
    over_band_y=(int16_t)psx_mod_read_half(over_context+2)+band_top-geo.y0;
    if(over_band_x<0 || over_band_y<0 || over_band_x+band_w>1024 || over_band_y+band_h>512) return;
    for(int y=0;y<band_h;++y) for(int x=0;x<band_w;++x) over_band[y*band_w+x]=gpu_vram_peek(over_band_x+x,over_band_y+y);
    over_band_ok=true;
}
bool over_ours() {
    return enabled() && !psx_mod_replay_active() && !g_precise_mode && !g_ls_mode && !g_psx_call_bail
        && psx_mod_read_half(game_mode)==3 && !psx_mod_read_half(over_selector) && authentic();
}
// The original's own CONTINUE text (not ours: busy while our page draws).
void over_text_entry(CPUState* cpu) {
    if(cpu->gpr[31]!=prompt_text_ra || busy || psx_mod_read_half(game_mode)!=3 || !over_ours()) return;
    uint32_t end=cpu->gpr[4];
    for(int i=0;i<64 && psx_mod_read_byte(end);++i) ++end;
    if(!psx_mod_read_byte(end)) cpu->gpr[4]=end;
    psx_mod_write_half(over_timer,over_hold);
    if(!over_open) over_prompt_blanked=true;
}
void over_flip(CPUState* cpu) {
    if(cpu->gpr[31]!=over_flip_ra) return;
    ensure_init();
    if(!over_ours()) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    if(!over_open) {
        // The wait left after this tick (the handler has counted it down).
        over_wait=over_prompt_blanked ? 0 : std::max(0,(int)(int16_t)psx_mod_read_half(over_timer));
        over_prompt_blanked=false;
        over_open=true;over_continue=false;
        owned=true;page=Page::GameOver;screen=-1;cursor=0;top=0;direct_open=false;++entries;++over_entries;
        input_release_for_menu();
        over_band_keep(read_geometry());
    } else over_wait=std::max(0,over_wait-(int)psx_mod_read_word(tick_fields));
    if(page!=Page::GameOver) return;
    busy=true;
    {
        // D18F: over our own card (movie_player) the prompt is on the menu
        // layer, as the other pages; the picture under it is not the card.
        const bool layer=ttk::media::movie_card_up();
        const Geometry geo=read_geometry();
        LayerCapture cap;
        if(layer) cap.begin();
        {
            Guest g(cpu);
            hot_begin();
            if(over_wait<=0) g.prompt_id(icon_cross,0,-geo.y0-(geo.h>>4)-19,text_continue_id);
            hot_end(geo.x0,geo.y0,geo.w,geo.h);
            if(over_band_ok && !layer) g.vram_load(over_band,over_band_x,over_band_y,band_w,band_h); // linked after: loaded before
        }
        if(layer) layer_after_draw(cpu,geo,cap);
    }
    busy=false;
    ++draws;
    if(over_continue) {
        // The original's Cross: the flag, and the handler returns 1 (s1).
        psx_mod_write_half(over_flag,1);psx_mod_write_half(over_timer,0);
        cpu->gpr[17]=1;
        over_continue=false;over_open=false;owned=false;page=Page::Options;++over_continues;
        return;
    }
    psx_mod_write_half(over_timer,over_hold); // the original's wait never ends
}

// ---- D19N: the original pad layout and the profile's AUTO AIM ----
// Modernized keys send fixed pad buttons (Space Square, E Cross, ...), so play
// needs the original CONTROLLER's default layout; AUTO AIM is the profile's
// aim assist. Both are kept in the game every frame. The memory card keeps
// what Vanilla (or the card) had: the card's pack gets those values back for
// the save (the next frame restores ours), and a card load updates them.
namespace {
struct CardCopy {bool known=false;uint8_t layouts[2*layout_size];bool auto_aim=true;bool status_bars=true;uint16_t speed=50;};
CardCopy card;
uint64_t enforced=0, card_packs=0, card_loads=0;
void card_capture() {
    for(uint32_t i=0;i<2*layout_size;++i) card.layouts[i]=psx_mod_read_byte(pad_layouts+i);
    card.auto_aim=psx_mod_read_half(settings_word)&auto_aim_bit;
    card.status_bars=psx_mod_read_half(settings_word)&status_bars_bit;
    card.speed=psx_mod_read_half(game_speed);   // D19AD
    card.known=true;
}
bool want_auto_aim() {const char* v=ttk_live_env("DNTTK_AIM_ASSIST");return v && !std::strcmp(v,"original-lock");}
bool modern_settings_ready() {
    return enabled() && !psx_mod_replay_active() && !g_precise_mode && !g_ls_mode && !g_psx_call_bail && authentic();
}
void enforce_modern_settings() {
    if(!card.known) card_capture();
    bool wrote=false;
    for(uint32_t i=0;i<2*layout_size;++i) {
        const uint8_t want=psx_mod_read_byte(default_layout+i%layout_size);
        if(psx_mod_read_byte(pad_layouts+i)!=want) {psx_mod_write_byte(pad_layouts+i,want);wrote=true;}
    }
    const uint16_t w=psx_mod_read_half(settings_word);
    const uint16_t aim=want_auto_aim() ? (uint16_t)(w|auto_aim_bit) : (uint16_t)(w&~auto_aim_bit);
    const char* bars=ttk_live_env("DNTTK_STATUS_BARS");
    const uint16_t wanted=(bars && !std::strcmp(bars,"hidden")) || vista_end!=VistaEnd::None || vista_mode.on ? aim&~status_bars_bit : aim|status_bars_bit;   // D20L: no HUD over the vista
    if(wanted!=w) {psx_mod_write_half(settings_word,wanted);wrote=true;}
    if(wrote) ++enforced;
}
} // namespace
void card_pack_entry() {
    if(!modern_settings_ready() || !card.known) return;
    for(uint32_t i=0;i<2*layout_size;++i) psx_mod_write_byte(pad_layouts+i,card.layouts[i]);
    const uint16_t w=psx_mod_read_half(settings_word);
    const uint16_t aim=card.auto_aim ? w|auto_aim_bit : w&~auto_aim_bit;
    psx_mod_write_half(settings_word,(uint16_t)(card.status_bars ? aim|status_bars_bit : aim&~status_bars_bit));
    psx_mod_write_half(game_speed,card.speed);   // D19AD: the card keeps its own GAME SPEED
    ++card_packs;
}
// D19AD: GAME SPEED (0-100, 50 the original's default) only sets animation
// rates: 0x80089920 makes Duke's base 0x800c3c80 = 4600 + 14 (speed - 50) and
// the enemies' 0x800c3d14 = 5350 + 14 (speed - 50), doubled on difficulty 3
// and capped at 0x1c00. Modernized movement has its own pace and its
// animation-timed work is tuned at 50, so Modernized holds 50: when the
// setting or Duke's base differs (a memory card applies its own value through
// the same call), the original's call is made again with 50. The card keeps
// its value (card_pack_entry); Vanilla is untouched.
constexpr uint16_t speed_default=50, duke_rate_default=0x11f8;
constexpr uint32_t duke_rate_base=0x800c3c80;
uint64_t speed_holds=0;
void hold_game_speed(CPUState* cpu) {
    if(psx_mod_read_half(game_speed)==speed_default && psx_mod_read_half(duke_rate_base)==duke_rate_default) return;
    psx_mod_write_half(game_speed,speed_default);
    busy=true;
    {Guest g(cpu);g.call(fn_game_speed,speed_default,0,0,0);}
    busy=false;
    ++speed_holds;
}
void card_unpack_done(CPUState* cpu) {
    if(cpu->gpr[31]!=card_unpacked || !modern_settings_ready()) return;
    card_capture();enforce_modern_settings();++card_loads;
}

// D19Q4: saved VRAM can contain the overwrite dialog. Keep the previous
// window image until a complete unpaused gameplay composition has flipped.
// The next composition's different buffer index proves that flip completed.
struct LoadUi {
    bool holding=false, composed=false;
    uint32_t buffer=0;
    uint64_t deadline=0;
} load_ui;
static bool load_ui_trace() {return std::getenv("DNTTK_LOAD_UI_TRACE")!=nullptr;}

void apply_sound(CPUState* cpu) {
    ensure_init();
    if(sound_master_pending) {host_volume_set(sound_want[0]);sound_master_pending=false;}
    else if(sound_want[0]>=0 && sound_want[0]!=host_volume_get()) {
        // Numpad volume and the runtime UI share this owner. Persist their
        // changes too, so our launch preference never undoes them next time.
        sound_want[0]=host_volume_get();
        committed[4][0]=sound_want[0];
        write_settings();
    }
    bool stream_changed=false;
    for(int i=1;i<5;++i) if(sound_want[i]>=0) {
        const uint32_t address=0x800c39dcu+4*i;
        const uint32_t wanted=i==4 ? sound_want[i] : sound_want[i]*16383/100;
        if(psx_mod_read_word(address)!=wanted) {
            psx_mod_write_word(address,wanted);
            if(i==2)stream_changed=true;
        }
    }
    if(stream_changed) {
        Guest g(cpu);
        // Match the native MUSIC slider preview setter. SPEECH changes its
        // stored gain for the native voice owner, as on the original screen.
        g.call(0x8006acec,psx_mod_read_word(0x800c39e4),0,0,0);
    }
}

void game_menu_frame(CPUState* cpu) {
    title_vista_frame();   // D19AM
    if(revive_row && (psx_mod_read_half(game_mode)!=1 || !duke_dead())) {
        // D08G9: Duke is up; the checkpoint row is the level's again. No
        // CONTINUE invincibility on top of god mode.
        std::lock_guard<std::recursive_mutex> lock(mutex);
        if(psx_mod_read_half(game_mode)==1) {
            for(uint32_t i=0;i<0x30;++i) psx_mod_write_byte(revive_row+i,revive_saved[i]);
            psx_mod_write_half(player+0x8a0,0);
        }
        revive_row=0;
    }
    if(death_scene || death_prompt_shown[0]) {
        // D42: Duke up again (Continue, restart, load) or play left.
        std::lock_guard<std::recursive_mutex> lock(mutex);
        if(psx_mod_read_half(game_mode)!=1 || !duke_dead()) {death_scene=death_open=false;death_prompt_clear();}
    }
    if(!enabled() || psx_mod_replay_active() || g_precise_mode || g_ls_mode || g_psx_call_bail) {title_publish(nullptr,0);stats_publish(false);return;}
    {std::lock_guard<std::recursive_mutex> lock(mutex);savestate_check();quick_poll();}
    if(authentic()) {
        level_title_tick(); // D43
        enemy_extras_tick(); // D20I: before the stats read the total
        vista_mode_tick();   // D20L vista mode
        level_stats_tick();
        vista_draw(cpu);   // D20L
        death_live_draw(cpu);   // D20L4
        sound_fade_tick();   // D73
        fps_sync();
        enforce_modern_settings();apply_sound(cpu);
        {std::lock_guard<std::recursive_mutex> lock(mutex);hold_game_speed(cpu);}   // D19AD
        while(const int step=input_take_hud_step()) {
            if(psx_mod_read_half(game_mode)!=1 || psx_mod_read_half(paused)) continue;
            std::lock_guard<std::recursive_mutex> lock(mutex);
            ensure_init();
            for(size_t s=0;s<screens.size();++s) {
                const int i=row_of((int)s,"status_bars");
                if(i<0) continue;
                Row& r=screens[s].rows[i];
                const int before=choice_from_env(r,ttk_live_env("DNTTK_STATUS_BARS"));
                const int next=std::clamp(before-step,0,2);
                if(next==before) continue;
                committed[s][i]=draft[s][i]=next;
                apply_live(r,next);write_settings();
            }
        }
    }
    if(load_ui.holding && cpu->gpr[31]==0x800268f4 &&
       psx_mod_read_half(game_mode)==1 && !psx_mod_read_half(paused)) {
        const uint32_t buffer=psx_mod_read_word(image_counter);
        if(load_ui.composed && buffer!=load_ui.buffer) {
            load_ui.holding=false;
            if(load_ui_trace()) std::fprintf(stderr,"[TTK load UI] fresh gameplay frame ready\n");
        } else {load_ui.composed=true;load_ui.buffer=buffer;}
    }
    if(resumed) {
        // After our resume (or continue, restart, quit) the screen value goes
        // back to the original's 0, in whatever mode the game is in now.
        std::lock_guard<std::recursive_mutex> lock(mutex);
        const uint16_t v=psx_mod_read_half(pause_screen);
        if(!psx_mod_read_half(paused) && (v==ours_sub || v==death_sub)) psx_mod_write_half(pause_screen,0);
        resumed=false;
    }
    const MenuContext* c=current_context();
    if(!c) {
        std::lock_guard<std::recursive_mutex> lock(mutex);
        if(stats_open) return; // D20B: the statistics screen keeps its page
        if(over_open && psx_mod_read_half(game_mode)==3) return; // D19Z12: and the game over screen
        over_open=false;over_continue=false;
        owned=false;screen=-1;thumb_hide();layer_clear();
        return;
    }
    // D20L: the pause page's host overlay (its title line) leaves with the
    // menu: once play resumes the pause dispatch no longer draws the page, so
    // the overlay would linger until its 250 ms ran out.
    if(c->mode==1 && !psx_mod_read_half(paused) && vista_end==VistaEnd::None && !stats_open && !death_live) thumb_hide();   // D08G10: LEVEL SELECT over a live stage keeps its picture
    if(c->mode==1) return; // D19I: drawn at the pause dispatch (game_menu_tick)
    ensure_init();
    if(!authentic()) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    draw_page(cpu,c);
}
// D53E (developer): "option KEY VALUE" confirms one choice row as the
// OPTIONS screen would (apply_live, and the redraw worker refresh for the
// rows that need it) for this session; nothing is saved. Labs use it to
// change a live setting in play without driving the menu.
bool option_console_command(const char* line,void (*say)(const char*),bool& close) {
    // D19Z8 (developer): "menulayer 0" draws the menu pages in the picture again, "menulayer 1" as the layer.
    if(!std::strncmp(line,"menulayer ",10)) {
        layer_console.store(line[10]=='0' ? 0 : 1);
        say(line[10]=='0' ? "Menu layer: off (pages in the picture)" : "Menu layer: on");
        return true;
    }
    if(std::strncmp(line,"option ",7)) return false;
    char key[64]={},value[64]={};
    if(std::sscanf(line+7,"%63s %63s",key,value)!=2) {say("Option: option KEY VALUE (a settings key, one of its values)");return true;}
    if(screens.empty()) {say("Option: the menu is not ready yet");return true;}
    for(size_t s=0;s<screens.size();++s) {
        const int i=row_of((int)s,key);
        if(i<0) continue;
        Row& r=screens[s].rows[(size_t)i];
        if(r.slider || r.link || r.heading || !row_live(r)) {say("Option: that row is not a live choice");return true;}
        int v=-1;
        for(size_t c=0;c<r.choices.size();++c) if(!std::strcmp(r.choices[c].env,value)) v=(int)c;
        if(v<0) {say("Option: not one of that row's values");return true;}
        committed[s][(size_t)i]=draft[s][(size_t)i]=v;
        apply_live(r,v);
        // D19Z14: a style sets its rows; one of them alone gives its style.
        if(!std::strcmp(key,"play_style")) {if(play_style_apply(value,aim_rows())) psx_mod_replay_workers_refresh();}
        else if(style_key(key)) play_style_match();
        for(const char* k:{"model_shadows","glows","shadow_edges","dynamic_lights","draw_distance"})
            if(!std::strcmp(key,k)) psx_mod_replay_workers_refresh();
        char reply[160];std::snprintf(reply,sizeof reply,"Option %s: %s (this session, not saved)",key,r.choices[(size_t)v].label);
        say(reply);close=false;return true;
    }
    say("Option: no such settings key");return true;
}
// D26L2 (console_syntax.cpp): option keys and values for the highlighter,
// the rows option_console_command accepts.
static int console_word_match(const std::string& word,const char* name,bool prefix) {
    const size_t n=std::strlen(name);
    if(word.size()>n || std::strncmp(word.c_str(),name,word.size()))return 0;
    return word.size()==n ? 1 : prefix ? 2 : 0;
}
int console_option_key(const std::string& word,bool prefix) {
    int best=0;
    for(const Screen& sc:screens)for(const Row& r:sc.rows) {
        if(!r.key || r.slider || r.link || r.heading)continue;
        const int m=console_word_match(word,r.key,prefix);
        if(m==1)return 1;
        best=std::max(best,m);
    }
    return best;
}
int console_option_value(const std::string& key,const std::string& word,bool prefix) {
    int best=0;
    for(const Screen& sc:screens)for(const Row& r:sc.rows) {
        if(!r.key || key!=r.key || r.slider || r.link || r.heading)continue;
        for(const Choice& c:r.choices) {
            if(!c.env)continue;
            const int m=console_word_match(word,c.env,prefix);
            if(m==1)return 1;
            best=std::max(best,m);
        }
    }
    return best;
}
// D26L tab completion: the keys option accepts (live choice rows) and a key's values.
void console_option_keys(std::vector<std::string>& out) {
    for(const Screen& sc:screens)for(const Row& r:sc.rows)
        if(r.key && !r.slider && !r.link && !r.heading && row_live(r))out.push_back(r.key);
}
void console_option_values(const std::string& key,std::vector<std::string>& out) {
    for(const Screen& sc:screens)for(const Row& r:sc.rows) {
        if(!r.key || key!=r.key || r.slider || r.link || r.heading)continue;
        for(const Choice& c:r.choices)if(c.env)out.push_back(c.env);
    }
}
} // namespace ttk

namespace ttk {void hidden_look_after_load();}   // hidden_level_look.cpp
// Called synchronously after successful restore, before any restored present.
extern "C" void ttk_load_ui_restored() {
    using namespace ttk;
    costume_after_load();hidden_look_after_load();   // D22K1: pointers into the saving session's mod memory
    load_ui={};
    if(!enabled() || !authentic()) return;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    savestate_check();
    const uint16_t sub=psx_mod_read_half(pause_screen);
    if(psx_mod_read_half(game_mode)!=1 || duke_dead() || sub==death_top || sub==death_sub) return;
    load_ui.holding=true;load_ui.deadline=SDL_GetTicks()+1000;
    if(load_ui_trace()) std::fprintf(stderr,"[TTK load UI] waiting for fresh gameplay frame\n");
}
extern "C" int ttk_load_ui_present_ready() {
    using namespace ttk;
    if(!load_ui.holding) return 1;
    if(psx_mod_read_half(game_mode)!=1 || duke_dead()) {load_ui.holding=false;return 1;}
    if(SDL_GetTicks()>=load_ui.deadline) {
        load_ui.holding=false;
        std::fprintf(stderr,"[TTK load UI] fresh-frame wait timed out\n");
    }
    return !load_ui.holding;
}

extern "C" const char* ttk_game_menu_json() {
    using namespace ttk;
    static char buffer[3584];
    unsigned long long cursor_live=0,cursor_event=0,cursor_moves=0;input_menu_cursor_counts(cursor_live,cursor_event,cursor_moves); // D19Z7
    uint64_t cs[4];menu_click_stats(cs); // D19AJ
    uint64_t host_test[4];ttk::sound_test::stats(host_test); // D19AI1
    std::snprintf(buffer,sizeof buffer,"{\"settings\":{\"word\":%u,\"game_speed\":%u,\"enforced\":%llu,\"card_packs\":%llu,\"card_loads\":%llu,\"card_auto_aim\":%s},\"owned\":%s,\"page\":%d,\"screen\":%d,\"cursor\":%d,\"top\":%d,\"items\":%d,\"entries\":%llu,\"draws\":%llu,\"writes\":%llu,\"finals\":%llu,\"handoff\":%d,\"pending_state\":%d,\"loading\":%s,\"card\":[%llu,%llu,%llu],\"identity\":%s,\"drops\":%llu,\"drop\":[%d,%u,%u],\"skips\":[%llu,%llu,%llu,%llu],\"skip_ra\":\"%x\",\"quick\":[%d,%d,%d],\"stats\":[%d,%d,%llu,%llu],\"death\":[%d,%u,%llu,%llu,%llu,%llu,%llu,%d,%llu,%llu],\"death_prompt\":\"%s\",\"title\":[%llu,%.0f],\"glyph_wraps\":[%llu,%llu],\"tap_drops\":[%llu,%d,%d,%u,%u,%u],\"title_gap_taps\":%llu,\"start_exit_drops\":%llu,\"speed_holds\":%llu,\"pointer\":[%llu,%llu,%d,%d,%d,%d],\"menu_sounds\":[%llu,%llu],\"click\":[%llu,%llu,%llu,%llu,%llu,%llu],\"cursor_reads\":[%llu,%llu,%llu],\"layer\":[%llu,%llu,%llu,%llu,%u,%u,%d,%d,%u,%llu,%llu,%llu,%llu,%llu,%llu,%d,%u],\"sound_test\":[%d,%d,%d,%d,%llu,%llu,%d,%d,%d,%llu,%llu,%llu,%llu,%llu,%.3f,%u,%llu],\"sound_test_sel\":[%d,%d,%d]}",
        psx_mod_read_half(settings_word),psx_mod_read_half(game_speed),(unsigned long long)enforced,(unsigned long long)card_packs,(unsigned long long)card_loads,card.auto_aim?"true":"false",
        owned?"true":"false",(int)page,screen,cursor,top,(int)list.size(),(unsigned long long)entries,(unsigned long long)draws,(unsigned long long)writes,
        (unsigned long long)finals,(int)handoff,pending_state,loading?"true":"false",(unsigned long long)card_skips,(unsigned long long)card_hidden,(unsigned long long)psx_mod_unpaced_vblanks(),identity_checked?(identity_ok?"true":"false"):"null",(unsigned long long)drops,drop_why,drop_state,drop_sub,(unsigned long long)skip_owned,(unsigned long long)skip_screen,(unsigned long long)skip_image,(unsigned long long)drawn_calls,skip_ra,quick_slot,direct_open?1:0,(int)direct,stats_open?1:0,stats_wait,(unsigned long long)stats_entries,(unsigned long long)stats_continues,
        death_scene?1:0,(unsigned)death_state,(unsigned long long)death_holds,(unsigned long long)death_opens,(unsigned long long)death_returns,(unsigned long long)death_pad_opens,(unsigned long long)death_stage_holds,death_live?1:0,(unsigned long long)death_live_opens,(unsigned long long)death_live_acts,death_prompt_shown,
        (unsigned long long)level_card.shown,level_card.left,(unsigned long long)glyph_wraps[0],(unsigned long long)glyph_wraps[1],
        (unsigned long long)tap_drops,tap_drop_why,tap_drop_page,(unsigned)tap_drop_mode,(unsigned)tap_drop_state,(unsigned)tap_drop_sub,(unsigned long long)title_gap_taps,(unsigned long long)start_exit_drops,(unsigned long long)speed_holds,
        (unsigned long long)pointer_acts,(unsigned long long)pointer_hovers,pointer_active?1:0,hover_kind,hover_index,(int)hot_shown.size(),(unsigned long long)menu_sounds[0],(unsigned long long)menu_sounds[1],(unsigned long long)click_native,(unsigned long long)click_guest,(unsigned long long)cs[0],(unsigned long long)cs[1],(unsigned long long)cs[2],(unsigned long long)cs[3],cursor_live,cursor_event,cursor_moves,
        (unsigned long long)layer_captures,(unsigned long long)layer_fallbacks,(unsigned long long)layer_clears,(unsigned long long)layer_asks,layer_last_quads,layer_last_nodes,layer_fail_cmd,layer_presenter()?1:0,layer_variants,(unsigned long long)layer_variant_shows,(unsigned long long)layer_variant_us,(unsigned long long)layer_reuses,
        layer_asks ? (unsigned long long)(layer_ask_ticks*1000000ull/SDL_GetPerformanceFrequency()/layer_asks*1000ull) : 0ull,
        (unsigned long long)layer_misses,(unsigned long long)layer_resets,layer_miss_want,layer_miss_count,
        (int)test_sounds.size(),test_sort,test_playing>=0 ? (int)test_sounds[test_playing].id : -1,test_sound_live()?1:0,(unsigned long long)test_plays,(unsigned long long)test_stops,(int)test_items.size(),
        test_section,(int)test_view.size(),(unsigned long long)host_test[0],(unsigned long long)host_test[1],(unsigned long long)host_test[2],(unsigned long long)host_test[3],(unsigned long long)test_rereads,
        (double)spu_page_gain(),test_keep,(unsigned long long)test_keep_sets, // D19AI, D19AI1
        test_view.empty() ? -1 : (int)test_sounds[test_view[cursor]].id,test_view.empty() ? -1 : test_sounds[test_view[cursor]].group,ttk::sound_test::voice_pitch()); // D19AI2: the selection, the host voice's pitch
    // D20L lab (level_end_lab.py): the level-end page's state.
    const int used=(int)std::strlen(buffer);
    if(used>1 && used<(int)sizeof buffer-400)
        std::snprintf(buffer+used-1,sizeof buffer-used+1,",\"vista_lab\":{\"end\":%d,\"page\":%d,\"cursor\":%d,\"stats_open\":%d,\"wait_ms\":%d,\"opens\":%llu,\"aborts\":%llu,\"saving\":%d,\"god\":%u,\"god_before\":%u,\"unseen\":%d,\"bar_seen\":%u,\"bar_hidden\":%u,\"bar_odd\":%u,\"messages_hidden\":%llu,\"since_ms\":%llu,\"failed\":%d,\"fail_opens\":%llu}}",
            (int)vista_end,(int)page,cursor,stats_open?1:0,stats_wait,(unsigned long long)vista_opens,(unsigned long long)vista_aborts,vista_saving?1:0,
            psx_mod_read_half(god_flag),vista_god,(int16_t)psx_mod_read_half(player+duke_unseen),boss_bar_seen,boss_bar_hidden,boss_bar_odd,(unsigned long long)stage_messages_hidden,
            (unsigned long long)(vista_end==VistaEnd::Open?SDL_GetTicks()-vista_opened:0),vista_failed?1:0,(unsigned long long)vista_fail_opens);
    return buffer;
}

// D19Z8 diagnostics: {"shown":[[t,sel],..],"drawn":[..],"freq":f} (debug render_replay).
extern "C" const char* ttk_menu_layer_json() {
    using namespace ttk;
    static char b[1024];int n=std::snprintf(b,sizeof b,"{\"freq\":%llu,\"shown\":[",(unsigned long long)SDL_GetPerformanceFrequency());
    auto ring=[&](const SelMark* r,unsigned count) {
        for(unsigned i=count>8?count-8:0,first=1;i<count;++i,first=0) n+=std::snprintf(b+n,sizeof b-n,"%s[%llu,%d]",first?"":",",(unsigned long long)r[i%8].t,r[i%8].sel);
    };
    {std::lock_guard<std::mutex> lock(layer_mutex);ring(layer_shown_ring,layer_shown_n);}
    n+=std::snprintf(b+n,sizeof b-n,"],\"drawn\":[");
    ring(layer_drawn_ring,layer_drawn_n);
    std::snprintf(b+n,sizeof b-n,"]}");
    return b;
}
// D19Z8: the menu layer for the presenter (gpu_gl_renderer gl_draw_menu_layer),
// on every OpenGL present: the latest page while one is up (none once the guest
// has gone 30 fields without drawing it). The arrays stay valid until the next call.
extern "C" int ttk_menu_layer_quads(const float** quads,const uint32_t** atlas,int* atlas_w,int* atlas_h,uint32_t* gen) {
    using namespace ttk;
    const uint32_t now=SDL_GetTicks();
    layer_asked.store(now ? now : 1u);
    struct Timer {uint64_t t0=SDL_GetPerformanceCounter();~Timer() {layer_ask_ticks+=SDL_GetPerformanceCounter()-t0;}} timer;   // diagnostics
    // The selection to show: the row under pointer motion the menu has not
    // taken yet, else the menu's selection now (it may have moved since the
    // page was drawn).
    int want=-1;
    float fx=0,fy=0;
    const bool pending=input_menu_pending_pointer(fx,fy);
    {
        std::unique_lock<std::recursive_mutex> lock(mutex,std::try_to_lock);
        // Not inside a page draw: a present can run within its guest calls
        // (same thread), while a variant holds another selection.
        if(busy) want=layer_shown_last;   // keep what is on screen
        else if(lock.owns_lock() && owned && layout_current()) {
            want=coming_selection();
            int mx=0,my=0;
            if(pending && pointer_active && !wheel_turning() && pointer_units(fx,fy,mx,my))
                if(const Hotspot* h=hot_at(mx,my)) if(h->kind==Hot::Row || h->kind==Hot::Slider) want=h->index;
        }
    }
    static std::vector<float> tris;static std::vector<uint32_t> pixels;static int ah=0;static uint32_t shown_gen=0;
    {
        std::lock_guard<std::mutex> lock(layer_mutex);
        ++layer_asks;
        // D19AM: in the title (game mode 0) a page stays up to 150 fields
        // without a draw, as its overlay does (overlay_commit): the spinner's
        // ticks can be 45 fields apart. Never past a change of game mode.
        const uint16_t mode_now=psx_mod_read_half(game_mode);
        const uint64_t stale=layer_live.mode==0 && mode_now==0 ? 150 : 30;
        if(!layer_live.on || layer_live.pages.empty() || s_frame_count-layer_live.field>stale || mode_now!=layer_live.mode) {layer_thumb_mode=0;layer_thumb=nullptr;return 0;}
        size_t k=0;
        if(want>=0) for(size_t i=0;i<layer_live.pages.size();++i) if(layer_live.pages[i].selection==want) {k=i;break;}
        if(layer_live.blink && !press_blink_on())   // D19AM: the prompt's blink
            for(size_t i=0;i<layer_live.pages.size();++i) if(layer_live.pages[i].selection==press_blank_selection) {k=i;break;}
        if(k) ++layer_variant_shows;
        else if(want>=0 && want!=layer_live.pages[0].selection) {++layer_misses;layer_miss_want=want;layer_miss_count=(unsigned)layer_live.pages.size();}
        layer_thumb_mode=k && layer_live.pages[k].overlay ? 1 : 0;
        layer_thumb=layer_thumb_mode ? layer_live.pages[k].overlay : nullptr;
        const int sel=layer_live.pages[k].selection;
        if(sel!=layer_shown_last) {layer_shown_last=sel;layer_shown_ring[layer_shown_n++%8]={SDL_GetPerformanceCounter(),sel};}
        tris=layer_live.pages[k].tris;
        if(shown_gen!=layer_live.gen || pixels.empty()) {pixels=layer_live.atlas;ah=layer_live.ah;shown_gen=layer_live.gen;}
    }
    if(tris.empty() || pixels.empty()) return 0;
    *quads=tris.data();*atlas=pixels.data();*atlas_w=layer_atlas_w;*atlas_h=ah;*gen=shown_gen;
    return (int)(tris.size()/20);
}

// D19K: the LOAD GAME host image for the renderer (gl_swap_with_osd,
// host_osd_draw_sdl): its pixels (transparent around the thumbnail and text)
// and its rectangle (x, y, w, h) as fractions of the 4:3 menu area of the game
// picture. Valid until the next call.
// D43: the level title card's image (ARGB, alpha faded), 0 when none shows.
// From the presenter thread.
static constexpr int title_cap_w=1024,title_cap_h=48;
static uint32_t title_out[title_cap_w*title_cap_h];
namespace ttk {bool vista_mode_quiet() {return vista_mode_flag.load(std::memory_order_relaxed);}}
namespace ttk {
PSX_RL std::atomic<bool> vista_quiet_replayed{false};
PSX_RL_COPY(vista_quiet_replayed)
bool vista_picture_quiet() {
    if(psx_mod_replay_active()) return vista_quiet_replayed.load(std::memory_order_relaxed);
    return vista_mode_flag.load(std::memory_order_relaxed) || vista_end!=VistaEnd::None;
}
void vista_picture_quiet_replay(bool quiet) {vista_quiet_replayed.store(quiet,std::memory_order_relaxed);}
}
extern "C" int ttk_level_title_image(const uint32_t** pixels,int* width,int* height,int* screen_width) {
    using namespace ttk;
    if(vista_mode_quiet()) {*pixels=nullptr;*width=*height=0;return 0;}   // D20L vista mode
    constexpr int cap_w=title_cap_w,cap_h=title_cap_h;
    static uint32_t base[cap_w*cap_h];
    uint32_t* const out=title_out;
    static char drawn[64];static int drawn_alpha=-1,w=0,h=0;
    char text[64];int alpha,screen_w;
    {std::lock_guard<std::mutex> lock(title_mutex);std::memcpy(text,title_text,sizeof text);alpha=title_alpha;screen_w=title_screen_w;
     if(SDL_GetTicks()-title_published_at>title_stale_ms) alpha=0;}   // D43A: no longer published
    *pixels=nullptr;*width=*height=*screen_width=0;
    if(alpha<=0 || !text[0] || !screen_w) return 0;
    if(std::strcmp(text,drawn)) {
        const int tw=ttk_font_text_width(TTK_FONT_LEVEL_TITLE,text),th=ttk_font_line_height(TTK_FONT_LEVEL_TITLE);
        drawn_alpha=-1;w=h=0;std::snprintf(drawn,sizeof drawn,"%s",text);
        if(tw<=0 || th<=0 || tw+4>cap_w || th>cap_h) return 0;
        w=tw+4;h=th;
        std::fill(base,base+w*h,0u);
        ttk_font_draw(TTK_FONT_LEVEL_TITLE,text,base,w,h,0,0);
    }
    if(!w) return 0;
    if(alpha!=drawn_alpha) {
        for(int i=0;i<w*h;++i) out[i]=base[i] ? ((base[i]>>24)*(uint32_t)alpha/255u)<<24 | (base[i]&0xffffffu) : 0u;
        drawn_alpha=alpha;
    }
    *pixels=out;*width=w;*height=h;*screen_width=screen_w;return 1;
}
extern "C" int ttk_level_title_pixels(const uint32_t* pixels) {return pixels==title_out;}
// D20I: the LEVEL STATS image (ARGB, 1x font pixels in 720-line units) and
// whether the HUD shows (the presenter puts it over the HUD, else at the
// bottom); 0 when hidden. From the presenter thread. The canvas is always
// stats_canvas_w wide, so its scale on screen never changes (the presenter
// samples nearest: a width that followed the text redrew every letter a
// little differently whenever a digit changed), and digits sit in cells of
// the widest digit's width, so a ticking digit never moves the text after it.
static constexpr int stats_canvas_w=160,stats_cap_h=48;
static uint32_t stats_out[stats_canvas_w*stats_cap_h];
static void stats_draw_value(int set,const char* text,int x,int y,int h) {
    int cell=0;
    for(char d='0';d<='9';++d) {const char s[2]={d,0};cell=std::max(cell,ttk_font_text_width(set,s));}
    for(const char* c=text;*c;++c) {
        const char s[2]={*c,0};
        const int wd=ttk_font_text_width(set,s);
        if(wd<0) return;
        if(*c>='0' && *c<='9') {ttk_font_draw(set,s,stats_out,stats_canvas_w,h,x+(cell-wd)/2,y);x+=cell;}
        else {ttk_font_draw(set,s,stats_out,stats_canvas_w,h,x,y);x+=wd;}
    }
}
extern "C" int ttk_level_stats_image(const uint32_t** pixels,int* width,int* height,int* hud) {
    using namespace ttk;
    static uint32_t drawn=~0u;static int h=0,shown_hud=1;
    *pixels=nullptr;*width=*height=0;*hud=1;
    if(vista_mode_quiet()) return 0;   // D20L vista mode
    StatsLine lines[3];uint32_t serial;
    {
        std::lock_guard<std::mutex> lock(stats_mutex);
        if(!stats_shown || SDL_GetTicks()-stats_at>stats_stale_ms) return 0;
        std::memcpy(lines,stats_lines,sizeof lines);serial=stats_serial;shown_hud=stats_hud;
    }
    if(serial!=drawn) {
        drawn=serial;h=0;
        const int pitch=ttk_font_line_height(TTK_FONT_STATS_LABEL);
        int column=0;
        for(const StatsLine& l:lines) column=std::max(column,ttk_font_text_width(TTK_FONT_STATS_LABEL,l.label));
        column+=6; // the gap EDuke32 leaves after the letters
        if(pitch<=0 || column<=6 || 3*pitch>stats_cap_h) return 0;
        h=3*pitch;
        std::fill(stats_out,stats_out+stats_canvas_w*h,0u);
        for(int i=0;i<3;++i) {
            ttk_font_draw(TTK_FONT_STATS_LABEL,lines[i].label,stats_out,stats_canvas_w,h,0,i*pitch);
            stats_draw_value(lines[i].done?TTK_FONT_STATS_LABEL:TTK_FONT_STATS_VALUE,lines[i].value,column,i*pitch,h);
        }
    }
    if(!h) return 0;
    *pixels=stats_out;*width=stats_canvas_w;*height=h;*hud=shown_hud;return 1;
}
extern "C" int ttk_level_stats_pixels(const uint32_t* pixels) {return pixels==stats_out;}
// D78: the version, in the console's letters at the console's size, for the lower right corner of the
// picture: the presenter places it there in every window shape. Up exactly
// while the main menu's own image is.
namespace ttk {namespace {std::vector<uint32_t> version_px;int version_w=0,version_h=0;}}
extern "C" int ttk_version_image(const uint32_t** pixels,int* width,int* height) {
    using namespace ttk;
    std::lock_guard<std::mutex> lock(thumb_mutex);
    if(!overlay_valid || !overlay_shown.version || SDL_GetTicks()>overlay_until || psx_mod_read_half(game_mode)!=overlay_mode || !steel_text()) return 0;
    if(version_px.empty()) {
        const std::string text=std::string("v")+update::news_version;
        std::vector<uint32_t> room(512*64);   // drawn by the console's own code
        if(!ttk_font_rasterize_console(text.c_str(),3,room.data(),512,64,512,&version_w,&version_h,nullptr,0) || version_w<=0 || version_h<=0) return 0;
        version_px.assign(room.begin(),room.begin()+size_t(version_w)*version_h);
    }
    *pixels=version_px.data();*width=version_w;*height=version_h;
    return 1;
}
extern "C" int ttk_version_pixels(const uint32_t* pixels) {return pixels && pixels==ttk::version_px.data();}
extern "C" int ttk_menu_thumb_pixels(const uint32_t* pixels) {
    using namespace ttk;
    return pixels && pixels==overlay_out.data();
}
extern "C" int ttk_menu_thumb_image(const uint32_t** pixels,int* width,int* height,float* rect) {
    using namespace ttk;
    // D19Z8: the overlay of the menu-layer variant on screen, when it differs.
    std::shared_ptr<const OverlayImage> variant;int mode=0;
    if(layer_presenter()) {std::lock_guard<std::mutex> lock(layer_mutex);mode=layer_thumb_mode;variant=layer_thumb;}
    std::lock_guard<std::mutex> lock(thumb_mutex);
    const OverlayImage* img=&overlay_live;
    if(mode==1 && variant) {if(variant->w<=0) return 0;img=variant.get();}
    else if(!overlay_on || SDL_GetTicks()>overlay_until || psx_mod_read_half(game_mode)!=overlay_mode) return 0;
    overlay_out=img->px;
    *pixels=overlay_out.data();*width=img->w;*height=img->h;
    rect[0]=float(img->x)/canvas_w;rect[1]=float(img->y)/canvas_h;
    rect[2]=float(img->w)/canvas_w;rect[3]=float(img->h)/canvas_h;
    return 1;
}

// D19Z3: the approved menu cursor (D19Z2, note 597), drawn by the presenter
// over the picture (gpu_gl_renderer / host_osd) in menu texels, hotspot texel
// (0, 0) under the pointer. Hover: over any D19Z hotspot of our page; press:
// the left button held. The system cursor is hidden meanwhile (pc_input).
#include "menu_cursor_art.inc"
extern "C" int ttk_menu_cursor_image(const uint32_t** pixels,int* width,int* height,int* hot_x,int* hot_y,float* fx,float* fy) {
    using namespace ttk;
    float x=0,y=0;bool held=false,ours=false;
    if(!pixels || !width || !height || !hot_x || !hot_y || !fx || !fy || !input_menu_cursor(x,y,held,ours)) return 0;
    if(media::movie_preview_on()) return 0;   // D18F
    const bool hover=ours && pointer_active && hover_kind>=0 && layout_current();
    *pixels=held ? k_cursor_press : hover ? k_cursor_hover : k_cursor_normal;
    *width=k_cursor_w;*height=k_cursor_h;*hot_x=k_cursor_hot_x;*hot_y=k_cursor_hot_y;*fx=x;*fy=y;
    return 1;
}

// D19Q: the framework wrote a savestate slot (ttk_savestate_saved). A save
// taken while our pause menu is up gets the picture of play from when the
// pause opened. True when it is SAVE GAME's own save (it then resumes play
// when LOAD GAME restores it).
namespace ttk {
bool game_menu_saved(int slot) {
    if(!enabled()) return false;
    std::lock_guard<std::recursive_mutex> lock(mutex);
    if(pause_thumb_ok && owned && psx_mod_read_half(game_mode)==1 && psx_mod_read_half(paused) && psx_mod_read_half(pause_screen)==ours_sub)
        savestate_write_thumb(slot,pause_thumb);
    // D20B: a save on the statistics screen gets the picture of the level's end.
    else if(pause_thumb_ok && stats_open && psx_mod_read_half(game_mode)==2) savestate_write_thumb(slot,pause_thumb);
    else if(pause_thumb_ok && stats_open && vista_end==VistaEnd::Open) savestate_write_thumb(slot,pause_thumb);   // D20L
    const bool ours=saving && slot==save_slot;
    if(ours) save_written=true;
    quick_slot=slot; // D20: any save
    return ours;
}
}
// D50F: one notice for every save and load (F6, F9, F2, F7's menu; a page that
// stays open says it in its own line), shown when the framework reports the result: a save's file is
// complete on disk by then. It names the slot. Vanilla keeps the framework's text.
extern "C" int ttk_savestate_notice(int is_load,int slot,int ok) {
    using namespace ttk;
    if(!enabled()) return 0;
    {   // The page that asked and stays open says it itself (load_note): one message.
        std::lock_guard<std::recursive_mutex> lock(mutex);
        if(is_load ? (loading && !ok) : (saving && slot==save_slot && !(ok && direct_open))) return 1;
    }
    char text[64];
    std::snprintf(text,sizeof text,is_load ? (ok ? "GAME LOADED - SLOT %02d" : "SLOT %02d COULD NOT BE LOADED")
                                           : (ok ? "GAME SAVED - SLOT %02d" : "THE GAME COULD NOT BE SAVED TO SLOT %02d"),slot+1);
    input_notice(text,ok ? 3000 : 6000);
    return 1;
}

// D19K: CHECKING MEMORY CARD and CHECKING SAVE GAME FILE, drawn by states 1
// and 2 with the text call 0x8008b454: the call draws the string's empty end
// instead. The title above them stays, as on PRESS START that follows.
namespace ttk {
// D19F: the original's own prompts (the helper 0x8008411c on every menu page)
// call the text with the label right after their button; s0 is the record
// index * 16 there.
// D19F1: the title's PRESS START (text 0xdd) names Enter while the keyboard
// is the prompts' device. The string lives in the D19 sound slider object's
// memory, which our own sliders (D19F2) no longer use.
constexpr int text_press_start=0xdd;
void press_start_entry(CPUState* cpu) {
    if(!sound_slider || prompt_set()!=PromptSet::Keyboard) return;
    if(cpu->gpr[4]!=psx_mod_read_word(strings+4u*text_press_start)) return;
    static const char press_enter[]="PRESS ENTER";
    for(unsigned i=0;i<sizeof press_enter;++i) psx_mod_write_byte(sound_slider+i,(uint8_t)press_enter[i]);
    cpu->gpr[4]=sound_slider;
}
void prompt_text_entry(CPUState* cpu) {
    if(enabled()) {ensure_init();if(authentic()) press_start_entry(cpu);}
    if(cpu->gpr[31]!=0x800841a8u) return;
    ensure_init();
    if(!authentic() || !pc_prompts()) return;
    Guest g(cpu);g.pc_icon(cpu->gpr[16]>>4);
}
void card_text_entry(CPUState* cpu) {
    if(!enabled() || psx_mod_read_half(game_mode)!=0) return;
    const uint32_t ra=cpu->gpr[31];
    if(ra<card_states_begin || ra>=card_states_end) return;
    const uint16_t state=psx_mod_read_half(fe_state);
    if(state!=state_card && state!=state_save_file) return;
    ensure_init();
    if(!authentic()) return;
    const uint32_t s=cpu->gpr[4];
    if(s!=psx_mod_read_word(strings+4u*text_checking_card) && s!=psx_mod_read_word(strings+4u*text_checking_save)) return;
    uint32_t end=s;
    while(end<s+64 && psx_mod_read_byte(end)) ++end;
    if(psx_mod_read_byte(end)) return;
    cpu->gpr[4]=end;++card_hidden;
}
}

namespace ttk {
// D20L (third playtest): the boss levels' health bar stayed under the level-end
// page. The composition 0x80026164 draws it for one player in levels 27-30
// while the boss (*(*0x800de720 + 4)) lives, through 0x8002bc18: first the
// packet at 0x800be518 (returning to 0x80026ac0; two words, then a dark
// semi-transparent F4 box, corners +0x10 +0x14 +0x18 +0x1c), then the red G4
// fill at 0x800be538 (return 0x80026bb0; corners +8 +0x10 +0x18 +0x20, its
// tag linked to the box; its right X rewritten each frame from the boss's
// health +0x32 over its type's). The game links these packets themselves into
// the frame's list, so they are changed in place, never copied (a copy in mod
// memory cut the GPU list at THE REAPER's real kill: lines across the screen,
// 2 game frames a second): while the page is up both get no height (the
// bottom corners on the top row); once it is gone, the executable's rows
// come back (box 0x46/0x52, fill 0x49/0x4f). A bar seen with no height and
// the page down (a savestate taken under it) is restored the same way.
struct BossBarRows {uint32_t packet,ret,top[2],bottom[2];int16_t row_top,row_bottom;};
constexpr BossBarRows boss_bar_rows[2]={
    {0x800be518u,0x80026ac0u,{0x12u,0x16u},{0x1au,0x1eu},0x46,0x52},
    {0x800be538u,0x80026bb0u,{0x0au,0x12u},{0x1au,0x22u},0x49,0x4f}};
// Redraws (the 180 Hz in-betweens) replay the composition from the guest
// memory captured at its entry, in worker processes whose host state is
// older: they leave the rows as captured (fourth playtest: the hook there
// read the page as closed and put the bar back, two images in three). The
// rows are flattened the moment the page opens, so every capture after it
// has them so.
// Any rows (fourth playtest: the bar still showed on WING'ED DEATH and MOLOCH
// for the player, never in the lab): flattened onto its top row whatever
// they are, the bottom row kept (host, and the executable's own values as the
// fallback after a load), put back once the page is gone. Each page logs the
// draws it saw and any rows not the executable's.
struct BossBarKept {bool flat=false;int16_t bottom[2]{};};
BossBarKept boss_bar_kept[2];
bool boss_bar_flatten(const BossBarRows& b,bool hide) {
    BossBarKept& k=boss_bar_kept[&b-boss_bar_rows];
    auto row=[&](uint32_t o){return (int16_t)psx_mod_read_half(b.packet+o);};
    const int16_t t0=row(b.top[0]),t1=row(b.top[1]),b0=row(b.bottom[0]),b1=row(b.bottom[1]);
    if(t0!=t1) return false;   // not a bar (its top corners share a row)
    if(hide) {
        ++boss_bar_seen;
        if((t0!=b.row_top || b0!=b.row_bottom) && !(b0==t0 && b1==t0) && boss_bar_odd++<4)
            std::fprintf(stderr,"[TTK vista] boss bar %08x rows %d/%d %d/%d (not the executable's %d/%d): flattened\n",b.packet,t0,t1,b0,b1,b.row_top,b.row_bottom);
        if(b0!=t0 || b1!=t0) {
            k.flat=true;k.bottom[0]=b0;k.bottom[1]=b1;
            psx_mod_write_half(b.packet+b.bottom[0],(uint16_t)t0);psx_mod_write_half(b.packet+b.bottom[1],(uint16_t)t0);
        }
        ++boss_bar_hidden;
        static uint64_t logged_open=~0ull;
        if(logged_open!=(uint64_t)vista_opens) {
            logged_open=(uint64_t)vista_opens;
            std::fprintf(stderr,"[TTK vista] boss bar %08x hidden under the page (rows %d..%d)\n",b.packet,t0,k.flat?k.bottom[0]:b0);
        }
        return true;
    }
    if(b0==t0 && b1==t0) {   // left flat: put the bottom row back
        const int16_t r0=k.flat?k.bottom[0]:int16_t(t0+(b.row_bottom-b.row_top)),r1=k.flat?k.bottom[1]:int16_t(t0+(b.row_bottom-b.row_top));
        psx_mod_write_half(b.packet+b.bottom[0],(uint16_t)r0);psx_mod_write_half(b.packet+b.bottom[1],(uint16_t)r1);
    }
    k.flat=false;
    return true;
}
void boss_bar_hide_now() {
    const uint32_t lv=psx_mod_read_word(0x800be570u);
    if(lv<27 || lv>30) return;
    for(const BossBarRows& b:boss_bar_rows) boss_bar_flatten(b,true);
}
void boss_bar_entry(CPUState* cpu) {
    static const bool replays_too=[]{const char* t=std::getenv("DNTTK_BOSS_BAR_REPLAY");return t && !std::strcmp(t,"1");}();   // developer A/B: the old rule
    if(psx_mod_replay_active() && !replays_too) return;
    const uint32_t ra=cpu->gpr[31],prim=cpu->gpr[5];
    for(const BossBarRows& b:boss_bar_rows) {
        if(ra!=b.ret || prim!=b.packet) continue;
        boss_bar_flatten(b,input_modernized() && (level_end_vista_on() || vista_mode_flag.load()));
        return;
    }
}
}
TTK_REGISTER(register_ttk_game_menu, TTK_RANK_GAME_MENU) {
    psx_mod_register_function_entry_plugin("ttk.game.menu",0x8002bc18u,[](CPUState* cpu,uint32_t){ttk::boss_bar_entry(cpu);});
    ttk::input_set_menu_handler(ttk::game_menu_input);
    ttk::input_set_quick_handler(ttk::game_menu_quick);
    // Each context's tick, just before its screen dispatch: the frontend's
    // background 0x800220f4 and the pause menu dispatch 0x80025fb0.
    for(uint32_t a:{0x800220f4u,0x80025fb0u})
        psx_mod_register_function_entry_plugin("ttk.game.menu",a,[](CPUState* cpu,uint32_t){ttk::game_menu_tick(cpu);});
    // D19J: the frontend tick itself, before its pad read and state dispatch.
    psx_mod_register_function_entry_plugin("ttk.game.menu",0x80022324u,[](CPUState* cpu,uint32_t){ttk::title_entry(cpu);});
    // D19AM: the attract demo's start (its input buffer in a0).
    psx_mod_register_function_entry_plugin("ttk.game.menu",ttk::tv_demo_start,[](CPUState* cpu,uint32_t){ttk::title_vista_demo_start(cpu);});
    // D42: Duke's death updates (the death scene).
    for(uint32_t a:{ttk::fn_death_update,ttk::fn_death_update_alt})
        psx_mod_register_function_entry_plugin("ttk.game.menu",a,[](CPUState* cpu,uint32_t){ttk::death_update_entry(cpu);});
    // D19K: the startup memory card texts. D20B: the statistics screen's.
    psx_mod_register_function_entry_plugin("ttk.game.menu",ttk::fn_text,[](CPUState* cpu,uint32_t){ttk::card_text_entry(cpu);ttk::vista_text_entry(cpu);ttk::stats_text_entry(cpu);ttk::over_text_entry(cpu);ttk::prompt_text_entry(cpu);});
    // D20B: gameplay's exit (the level's last image) and the statistics screen's flip.
    psx_mod_register_function_entry_plugin("ttk.game.menu",ttk::gameplay_exit,[](CPUState*,uint32_t){ttk::gameplay_exit_entry();});
    psx_mod_register_function_entry_plugin("ttk.game.menu",ttk::flip,[](CPUState* cpu,uint32_t){ttk::stats_flip(cpu);ttk::over_flip(cpu);ttk::title_vista_flip(cpu);});
    // D19N: the memory card's settings pack and the end of its unpack.
    psx_mod_register_function_entry_plugin("ttk.game.menu",ttk::fn_card_pack,[](CPUState*,uint32_t){ttk::card_pack_entry();});
    psx_mod_register_function_entry_plugin("ttk.game.menu",ttk::fn_game_speed,[](CPUState* cpu,uint32_t){ttk::card_unpack_done(cpu);});
}
