// SLUS-00583 debug level select (D26A). Lists the levels the original
// title-screen level-select cheat offers, with the game's own names, and
// travels by ending the current level through the original restart code.
// Contract: documentation/101-d26a-level-select.md. D26D numbers the levels
// from the game's own progression: documentation/628-d26d-level-numbering.md.
//
// Game mode machine 8001BB84: mode 800BCBB0, phase 800CE1B0 (2 = running),
// handler table 800BCBB4. Mode 1 is gameplay: its running handler 8002666C
// ends the level once end code 800BE55E leaves 1; exit 800270E8 sends code
// 0xFD (the pause menu's restart) back into mode 1, whose init 80025438
// loads level index 800BE570 through 80024FDC.
//
// The index must not change while the old level still runs: the main loop
// calls the per-level player routine 800C5580[index], which lives in the
// resident level overlay. So the command only sets 0xFD; the index changes at
// the init's own teardown call (8002B9F4 from 8002546C), after its saved-game
// check and before 800254D0 reads the index for the loader.
#include "level_select.h"
#include "hidden_titles.h"
#include "ttk_register.h"
#include "cpu_state.h"
#include "mod_plugins.h"
#include "code_identity.h"
#include "pc_input.h"
#include "console_syntax.h"
#include "movie_player.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace ttk {
const char* level_era(unsigned level);   // savestate_panel.cpp
namespace {
struct Guard {uint32_t address,size;const char* digest;};
// Read-only digests of the owned executable's bytes.
const Guard guards[]={
    {0x8001bb70u,0x188u,"86fe7995b23089e443f8bd26b13682d75b138a95d83861ef1e8083d560ce0a21"}, // set_mode, mode machine
    {0x800bcbb4u,0x40u,"b9bfeae05a1c7d9213d5f68ab6d417b01b9ca4700c448dda0a06e36ea89dbd98"},  // mode handler table
    {0x80025438u,0x11cu,"6d52a2e1a54040f0764c68d5b4ceea2b955598037e8799681703df2153de9576"}, // mode 1 init, level load
    {0x8002666cu,0x7cu,"4d1b0a54acc03e10da0f5eda5cecd9f3e83ad3da0bf160f95f4726268651243d"},  // mode 1 end-code check
    {0x800270e8u,0xe8u,"eb6e3fbd7db19271a49d47b0767dafd6f9ff9d4035320933519db031d8d0ffe2"},  // mode 1 exit
    {0x80024fdcu,0x38u,"10397f6c68df68de25734e699c51273876cc72f5da5c9db1e3a23e99146545d3"},  // level loader entry
    {0x80022d48u,0x120u,"2e3f62a402a91439969465169b283075636400217c370bc3f3e629d6652ed1ba"}, // title level-select cycle
    {0x800c3d2cu,0x40u,"c9ef39aacbbd3027c182f6bdb255613e0794c223519cfcda97ce4a45a604c513"},  // level name string ids
};
std::array<std::vector<uint32_t>,sizeof guards/sizeof guards[0]> expected;
// D26D: the next-level routine and its jump table (29 cases), which the
// numbering below ports.
const Guard order_guards[]={
    {0x80027fc0u,0x164u,"36c00bf548534e2e2b2229e7fd4affbab6e50980c1b56490c3b9bcc358302c74"}, // next level (80027FC0)
    {0x800135c4u,0x74u,"3a89582bc9603a039179a1936d479fa49c112262154a5ff85277fd66dddbc7e5"},  // its jump table
};
std::array<std::vector<uint32_t>,sizeof order_guards/sizeof order_guards[0]> order_expected;

constexpr uint32_t mode=0x800bcbb0, phase=0x800ce1b0, level=0x800be570;
constexpr uint32_t end_code=0x800be55e, load_request=0x800be560, dying=0x800be55c;
constexpr uint32_t menu=0x800be56a, players=0x800c27bc;
constexpr uint32_t names=0x800c3d2c, strings=0x800c60f4;
constexpr uint8_t playing=1, restart=0xfd, level_complete=4;
constexpr uint32_t init_teardown_return=0x80025474;

long pending=-1;
uint32_t pending_loads;

// The title cheat's left/right cycle (80022D48) covers 0-31 and skips 4,
// 13-20 (unused, animation test, two-player arenas) and 30-31.
bool selectable(long n) {return n>=0 && n<30 && n!=4 && (n<13 || n>20);}

bool authentic() {return code_identity(guards,expected);}

// D26D: the game's next-level routine 80027FC0 as the statistics screen's exit
// (80028124) calls it (second argument 0), an exact port. challenge stands for
// the challenge item flag 800D79F6 that the routine reads.
long game_next(long n,bool challenge) {
    switch(n) {
    case 0: return challenge?21:1;
    case 2: return challenge?22:3;
    case 3: return 27;
    case 5: return challenge?23:6;
    case 7: return challenge?24:8;
    case 8: return 28;
    case 9: return challenge?25:10;
    case 11: return challenge?26:12;
    case 12: return 29;
    case 21: return 1;
    case 22: return 3;
    case 23: return 6;
    case 24: return 8;
    case 25: return 10;
    case 26: return 12;
    case 27: return 5;
    case 28: return 9;
    default: return n+1;   // every other case of 0-28, and 29 up (sltiu 0x1d)
    }
}
// The campaign in play order (a new game starts at index 0 and every level
// goes on to next(n) until the one whose next is past the levels: 29, the
// ending), and the challenge stages in the order their levels come, with the
// level that leads to each. Built once the routine's bytes are verified.
// D26D option E (user 2026-12-08): Duke 3D style episodes. Each boss closes an
// episode (E1L5 THE REAPER), so episode e, level l is E<e>L<l>; a challenge
// stage is E<e>C<k>, the k-th one found in episode e.
struct Order {std::vector<int> campaign,challenge,from,episode,place,stage;std::vector<std::vector<int>> episodes;};
int position(const std::vector<int>& v,unsigned n);
const Order* order() {
    static Order built;static bool ready=false;
    if(ready)return &built;
    if(!code_identity(order_guards,order_expected))return nullptr;
    for(long n=0;n<30 && built.campaign.size()<32;n=game_next(n,false)) built.campaign.push_back(int(n));
    for(int c:built.campaign) {
        const long d=game_next(c,true);
        if(d!=game_next(c,false)) {built.challenge.push_back(int(d));built.from.push_back(c);}
    }
    built.episodes.emplace_back();
    for(int c:built.campaign) {
        if(built.episodes.back().size()>=8)built.episodes.emplace_back();   // no boss for long: keep rows short
        built.episodes.back().push_back(c);
        built.episode.push_back(int(built.episodes.size()));built.place.push_back(int(built.episodes.back().size()));
        if(!std::strcmp(level_era(unsigned(c)),"BOSS") && c!=built.campaign.back())built.episodes.emplace_back();
    }
    std::vector<int> count(built.episodes.size()+1,0);
    for(int f:built.from) {
        const int e=built.episode[size_t(position(built.campaign,unsigned(f))-1)];
        built.stage.push_back(++count[size_t(e)]);
    }
    ready=true;
    return &built;
}
int position(const std::vector<int>& v,unsigned n) {
    for(size_t i=0;i<v.size();++i) if(unsigned(v[i])==n) return int(i)+1;
    return 0;
}

std::string name(unsigned n) {
    if(const char* hidden=ttk::hidden_level_title(n)) return hidden;   // D61B
    const int id=int16_t(psx_mod_read_half(names+2*n));
    if(id<=0 || id>400)return {};
    const uint32_t text=psx_mod_read_word(strings+4u*unsigned(id));
    if(text<0x80010000u || text>=0x800ca968u)return {};
    std::string s;
    for(uint32_t a=text;s.size()<40;++a) {
        const uint8_t c=psx_mod_read_byte(a);
        if(!c)return s;
        if(c<32 || c>126)return {};
        s+=char(c);
    }
    return {};
}

bool in_play() {
    return psx_mod_read_half(mode)==1 && psx_mod_read_half(phase)==2;
}

const char* travel_refusal(bool dead_ok=false) {
    if(!in_play())return "Start or load a game first";
    if(psx_mod_read_byte(end_code)!=playing || psx_mod_read_word(load_request) || (!dead_ok && psx_mod_read_half(dying)))
        return "The level is already ending";
    if(psx_mod_read_half(menu))return "Close the pause menu first";
    if(psx_mod_read_word(players)!=1)return "One-player games only";
    return nullptr;
}

void init_hook(CPUState* cpu,uint32_t address) {
    // The ending level tears down first (from 800270D0); wait for the init's call.
    if(pending<0 || address!=0x8002b9f4 || cpu->gpr[31]!=init_teardown_return)return;
    const long n=pending;pending=-1;
    // Only the restart this command started: not a death, a saved-game load
    // or a savestate loaded meanwhile.
    if(cpu->gpr[4]!=1 || psx_mod_savestate_loads()!=pending_loads ||
       psx_mod_read_half(mode)!=1 || psx_mod_read_byte(end_code)!=restart || psx_mod_read_word(load_request) ||
       !authentic()) {
        std::fprintf(stderr,"[TTK level] travel to %ld dropped (a0=%u ra=%08x mode=%u end=%02x load=%u states=%u/%u)\n",
                     n,cpu->gpr[4],cpu->gpr[31],psx_mod_read_half(mode),psx_mod_read_byte(end_code),
                     psx_mod_read_word(load_request),psx_mod_savestate_loads(),pending_loads);
        return;
    }
    psx_mod_write_word(level,uint32_t(n));
}

// D26L4: the list as a grid (user 2026-11-27: the list read as a wall of
// text). Tabs separate the cells; the console lines a block of tabbed rows up
// (elastic tab stops) and colors the label, numbers and names. D26D: the
// campaign in play order, one row per run of the same era (level_era, the
// savestate panel's), each cell "number NAME #index".
struct Row {const char* label;std::array<int,3> levels;};
const Row hidden[]={
    {"CUT LEVELS",{4,13,30}},{"TEST MAPS",{14,31,-1}},
    {"2-PLAYER ARENAS",{15,16,17}},{"",{18,19,20}},
};
std::string cell(unsigned n,bool here,unsigned current,const char* extra) {
    char label[16];level_label(n,label,sizeof label);
    std::string title=name(n);
    if(title.empty())title="?";
    char out[96];
    std::snprintf(out,sizeof out,"\t%s%s %s%s%s",here && n==current?"*":"",label,title.c_str(),*extra?" ":"",extra);
    return out;
}
void list(void (*say)(const char*)) {
    const bool here=in_play();
    const uint32_t current=psx_mod_read_word(level);
    if(const Order* o=order()) {
        // D26D option E, laid out as the design canvas draws it (user
        // 2026-12-08: the whitespace matters): a header line per episode
        // ("EPISODE 1   OLD WEST"), its levels three to a row under it, the
        // episode's challenge stages last, a blank line between blocks. Rows
        // start with a tab (an empty label cell, so the cells are colored as
        // entries) and cells are padded for wider columns. A line of one space
        // draws as a blank row (an empty one has no height) and, untabbed,
        // does not split a tabbed block (host_osd.c).
        // goto list is the same levels by internal index (goto takes those).
        say(here ? "Levels: type level e1l4; level e1c1 for a challenge stage (* is this level; by index: goto list)"
                 : "Levels: type level e1l4; level e1c1 for a challenge stage (by index: goto list)");
        for(size_t e=0;e<o->episodes.size();++e) {
            const std::vector<int>& ep=o->episodes[e];
            std::vector<std::string> cells;
            for(int n:ep) cells.push_back(cell(unsigned(n),here,current,!std::strcmp(level_era(unsigned(n)),"BOSS")?"boss":""));
            std::string stages;
            for(size_t k=0;k<o->challenge.size();++k) {
                if(std::find(ep.begin(),ep.end(),o->from[k])==ep.end())continue;
                char label[16];level_label(unsigned(o->challenge[k]),label,sizeof label);
                stages+=std::string(stages.empty()?"\t":" ")+(here && unsigned(o->challenge[k])==current?"*":"")+label;
            }
            if(!stages.empty())cells.push_back(stages+" challenge");
            const char* era=ep.size()>1 ? level_era(unsigned(ep[1])) : "";
            char head[48];std::snprintf(head,sizeof head,"EPISODE %u   %s",unsigned(e+1),era);
            say(" ");
            say(head);
            for(size_t i=0;i<cells.size();i+=3) {
                std::string line;
                for(size_t k=i;k<i+3 && k<cells.size();++k)line+=cells[k]+"   ";
                say(line.c_str());
            }
        }
    } else {
        say("Levels: the game's level order was not recognized; type level force #N (the internal index)");
        std::string line="LEVELS";int k=0;
        for(unsigned n=0;n<30;++n) {
            if(!selectable(long(n)))continue;
            line+=cell(n,here,current,"");
            if(++k%3==0){say(line.c_str());line="";}
        }
        if(k%3)say(line.c_str());
    }
    // D61: the indices the title cheat skips (note 101) load too (developer);
    // D26D: only "level force #N" opens them, in either profile.
    say(" ");
    say("Hidden levels: type level force #N (developer: unfinished maps the campaign never visits)");
    for(const Row& r:hidden) {
        std::string line=r.label;
        for(int n:r.levels) if(n>=0) line+=cell(unsigned(n),here,current,"")+"   ";
        say(line.c_str());
    }
}
}

void level_label(unsigned n, char* out, unsigned cap) {
    if(!out || !cap)return;
    const Order* o=n<32 ? order() : nullptr;
    if(int k=o?position(o->campaign,n):0) std::snprintf(out,cap,"E%dL%d",o->episode[size_t(k-1)],o->place[size_t(k-1)]);
    else if(int c=o?position(o->challenge,n):0)
        std::snprintf(out,cap,"E%dC%d",o->episode[size_t(position(o->campaign,unsigned(o->from[size_t(c-1)]))-1)],o->stage[size_t(c-1)]);
    else std::snprintf(out,cap,"#%u",n);
}

long level_parse(const char* word) {
    // D26D: an episode code only, "e1l4" or "e1c1" (user 2026-12-08: level is
    // for the codes; level force takes an index, goto a plain index).
    if(!word || !*word)return -1;
    auto digits=[](const char*& p,long& v) {
        if(!std::isdigit((unsigned char)*p))return false;
        char* end=nullptr;v=std::strtol(p,&end,10);p=end;return true;
    };
    const char* p=word;long a=0,b=0;
    const Order* o=order();
    if(!o || std::tolower((unsigned char)*p)!='e')return -1;
    ++p;
    if(!digits(p,a))return -1;
    const char kind=char(std::tolower((unsigned char)*p));
    if(kind!='l' && kind!='c')return -1;
    ++p;
    if(!digits(p,b) || *p)return -1;
    if(kind=='l') {
        for(size_t i=0;i<o->campaign.size();++i) if(o->episode[i]==a && o->place[i]==b) return o->campaign[i];
    } else {
        for(size_t i=0;i<o->challenge.size();++i)
            if(o->stage[i]==b && o->episode[size_t(position(o->campaign,unsigned(o->from[i]))-1)]==a) return o->challenge[i];
    }
    return -1;
}

void level_index_list(void (*say)(const char*)) {
    // D26D: "goto list", the D26L4 grid by internal index (one row per era),
    // the numbers goto takes.
    struct IndexRow {const char* label;std::array<int,3> levels;};
    static const IndexRow rows[]={
        {"PRESENT DAY",{0,5,9}},{"OLD WEST",{1,2,3}},{"MEDIEVAL",{6,7,8}},{"ANCIENT ROME",{10,11,12}},
        {"BOSSES",{27,28,29}},{"CHALLENGE STAGES",{21,22,23}},{"",{24,25,26}},
    };
    static const IndexRow hidden_rows[]={
        {"CUT LEVELS",{4,13,30}},{"TEST MAPS",{14,31,-1}},
        {"2-PLAYER ARENAS",{15,16,17}},{"",{18,19,20}},
    };
    const bool here=in_play();
    const uint32_t current=psx_mod_read_word(level);
    auto grid=[&](const IndexRow* r,size_t count) {
        for(size_t i=0;i<count;++i) {
            std::string line=r[i].label;
            for(int n:r[i].levels) {
                if(n<0)continue;
                std::string title=name(unsigned(n));
                if(title.empty())title="?";
                if(n>=21 && n<=26 && !title.compare(0,10,"CHALLENGE "))title.erase(0,10);
                char out[80];std::snprintf(out,sizeof out,"\t%s%d %s   ",here && unsigned(n)==current?"*":"",n,title.c_str());
                line+=out;
            }
            say(line.c_str());
        }
    };
    say(here ? "Levels by index: type goto N (* is this level)" : "Levels by index: type goto N");
    grid(rows,sizeof rows/sizeof rows[0]);
    say(" ");
    say("Hidden levels: type level force #N (developer: unfinished maps the campaign never visits)");
    grid(hidden_rows,sizeof hidden_rows/sizeof hidden_rows[0]);
}

const char* level_travel(long n, bool any_index, bool dead_ok) {
    // D61: the travel of "level N" for goto and the atlas. any_index (developer
    // "level force N") also takes the indices the title cheat skips (4, 13-20,
    // 30, 31: note 101), for the cut-content survey; they may not be levels.
    if(!authentic())return "Level select unavailable: unrecognized game code";
    if(any_index ? (n<0 || n>31) : !selectable(n))return "Unknown level - type levels for the list";
    if(!any_index && name(unsigned(n)).empty())return "Level select unavailable: level names not found";
    if(const char* refusal=travel_refusal(dead_ok))return refusal;
    pending=n;pending_loads=psx_mod_savestate_loads();
    psx_mod_write_byte(end_code,restart);
    const std::string title=name(unsigned(n));
    std::fprintf(stderr,"[TTK level] travel to %ld %s%s\n",n,title.empty()?"(unnamed)":title.c_str(),any_index?" (forced)":"");
    return nullptr;
}

bool level_travel_menu(long n) {
    if(!authentic() || !selectable(n) || name(unsigned(n)).empty())return false;
    pending=n;pending_loads=psx_mod_savestate_loads();
    psx_mod_write_byte(end_code,restart);
    std::fprintf(stderr,"[TTK level] LEVEL SELECT: travel to %ld %s\n",n,name(unsigned(n)).c_str());
    return true;
}
int level_select_rows(int* rows,int cap) {
    const Order* o=authentic()?order():nullptr;
    if(!o)return 0;
    int n=0;
    auto add=[&](int v) {if(n<cap)rows[n++]=v;};
    for(size_t e=0;e<o->episodes.size();++e) {
        add(-int(e)-1);
        for(int l:o->episodes[e])if(selectable(l))add(l);
        for(size_t k=0;k<o->challenge.size();++k)
            if(std::find(o->episodes[e].begin(),o->episodes[e].end(),o->from[k])!=o->episodes[e].end())add(o->challenge[k]);
    }
    return n;
}

long level_current() {return in_play() ? long(psx_mod_read_word(level)) : -1;}

bool level_title(unsigned n, char* out, unsigned cap) {
    if(!out || !cap)return false;
    out[0]=0;
    if(n>=32 || !authentic())return false;
    const std::string title=name(n);
    if(title.empty())return false;
    std::snprintf(out,cap,"%s",title.c_str());
    return true;
}

bool goto_busy();   // goto.inc (modern_controls.cpp)
bool goto_exit_request();   // D20L1, goto.inc
bool console_chain_ready() {return pending<0 && !goto_busy() && !travel_refusal();}

bool level_console_command(const char* line, void (*say)(const char*), bool& close) {
    close=false;
    if(spawn_console_command(line,say,close))return true;
    if(!std::strcmp(line,"cheats")) {console_cheats(say);return true;} // D08G10
    if(cheat_console_command(line,say,close))return true; // D26N
    if(earthquake_console_command(line,say,close))return true;
    if(rumble_console_command(line,say,close))return true; // D09C
    if(lights_console_command(line,say,close))return true;
    if(automap_console_command(line,say,close))return true; // D70
    if(blast_audio_console_command(line,say,close))return true; // D41U
    if(lamp_console_command(line,say,close))return true; // D41D
    if(option_console_command(line,say,close))return true; // D53E
    if(beat_console_command(line,say,close))return true;
    if(crouch_console_command(line,say,close))return true;
    if(fov_console_command(line,say,close))return true;
    if(pad_console_command(line,say,close))return true; // D36P
    if(fp_idle_console_command(line,say,close))return true; // D53G
    if(fp_grip_console_command(line,say,close))return true; // D36N
    if(armed_hang_console_command(line,say,close))return true; // D08J11
    if(point_blank_console_command(line,say,close))return true;
    if(shot_view_console_command(line,say,close))return true;
    if(beam_follow_console_command(line,say,close))return true;
    if(bolt_launch_console_command(line,say,close))return true;
    if(bolt_barrel_console_command(line,say,close))return true;
    if(beam_anim_console_command(line,say,close))return true;
    if(shoot_seen_console_command(line,say,close))return true;
    if(auto_aim_console_command(line,say,close))return true;
    if(test_move_console_command(line,say,close))return true;
    if(round_follow_console_command(line,say,close))return true;
    if(hostvis_console_command(line,say,close))return true;
    if(smoothquads_console_command(line,say,close))return true;
    if(redraw_only_console_command(line,say,close))return true;
    if(present_grid_console_command(line,say,close))return true;
    if(renderer_console_command(line,say,close))return true;
    if(flash_console_command(line,say,close))return true;
    if(media::movie_console_command(line,say,close))return true; // D18F
    // D20: EDuke32's quicksave / quickload, the F6 / F9 keys' own action.
    if(!std::strcmp(line,"quicksave") || !std::strcmp(line,"quickload")) {
        const bool save=line[5]=='s';
        if(input_quick(save ? Quick::Save : Quick::Load)==QuickResult::Ignored)
            say(save ? "Can't quicksave while not in a game." : "Can't quickload while not in a game.");
        else close=true;
        return true;
    }
    // D20B (testing): end the level as reaching its exit does (end code 4):
    // the statistics screen, then the next level.
    if(!std::strcmp(line,"endlevel")) {
        if(!authentic()) {say("endlevel unavailable: unrecognized game code");return true;}
        if(const char* refusal=travel_refusal()) {
            char reply[96];std::snprintf(reply,sizeof reply,"Cannot end the level now: %s",refusal);
            say(reply);return true;
        }
        // D20L1: Modernized takes the level's own exit (the vista and a
        // stage's COMPLETED follow); Vanilla keeps the raw end code.
        if(input_modernized()) {
            if(!goto_exit_request()) {say("Cannot end the level now: The level is already ending");return true;}
        } else psx_mod_write_byte(end_code,level_complete);
        say("Level complete");
        close=true;
        return true;
    }
    // D61 (developer): "level force N" travels to any index 0-31, the ones the
    // title cheat skips too, for the cut-content survey (documentation/559).
    if(!std::strncmp(line,"level force ",12)) {
        // D26D: the index written as #N, so it is never typed by accident.
        const char* v=line+12;
        if(*v!='#') {say("Usage: level force #N (the internal index 0-31; developer: hidden levels may not be finished)");return true;}
        ++v;
        char* end=nullptr;const long n=std::strtol(v,&end,10);
        if(end==v || *end) {say("Usage: level force #N (the internal index 0-31; developer: hidden levels may not be finished)");return true;}
        if(const char* refusal=level_travel(n,true)) {
            char reply[96];std::snprintf(reply,sizeof reply,"Cannot travel now: %s",refusal);say(reply);return true;
        }
        char reply[96];std::snprintf(reply,sizeof reply,"Opening #%ld %s...",n,name(unsigned(n)).empty()?"(unnamed)":name(unsigned(n)).c_str());say(reply);
        close=true;return true;
    }
    if(!std::strcmp(line,"level force")) {say("Usage: level force #N (the internal index 0-31; developer: hidden levels may not be finished)");return true;}
    const bool all=!std::strcmp(line,"levels") || !std::strcmp(line,"level");
    if(!all && std::strncmp(line,"level ",6)) {
        // D26L4: every other line gets an answer here: a known command's usage,
        // or the nearest command to a typo.
        if(!*line)return false;
        if(!console_usage(line,say))console_unknown(line,say);
        return true;
    }
    if(!authentic()) {say("Level select unavailable: unrecognized game code");return true;}
    if(all) {list(say);return true;}
    // D26D: level e1l4, level e1c1 (episode codes only).
    const char* word=line+6;
    while(*word==' ')++word;
    const long n=level_parse(word);
    if(n<0) {
        char reply[128];
        if(!order())std::snprintf(reply,sizeof reply,"Level: the game's level order was not recognized; type level force #N (the internal index)");
        else std::snprintf(reply,sizeof reply,"Level: no such level %.24s. Type a code like level e1l4 (levels for the list)",word);
        say(reply);return true;
    }
    char label[16];level_label(unsigned(n),label,sizeof label);
    if(!selectable(n)) {
        // D26D (user 2026-12-08): a hidden level opens only with the
        // deliberate "level force #N", never by accident from level or goto.
        const std::string title=name(unsigned(n));
        char reply[128];
        std::snprintf(reply,sizeof reply,"Level #%ld%s%s is hidden: type level force #%ld to open it",n,title.empty()?"":" ",title.c_str(),n);
        say(reply);return true;
    }
    const std::string title=name(unsigned(n));
    if(title.empty()) {say("Level select unavailable: level names not found");return true;}
    if(const char* refusal=travel_refusal()) {
        char reply[96];std::snprintf(reply,sizeof reply,"Cannot travel now: %s",refusal);
        say(reply);return true;
    }
    pending=n;pending_loads=psx_mod_savestate_loads();
    psx_mod_write_byte(end_code,restart);
    std::fprintf(stderr,"[TTK level] travel to %ld %s (level %s)\n",n,title.c_str(),label);
    char reply[96];std::snprintf(reply,sizeof reply,"Traveling to %s %s...",label,title.c_str());
    say(reply);
    close=true;
    return true;
}
}

TTK_REGISTER(register_ttk_level_select, TTK_RANK_LEVEL_SELECT) {
    psx_mod_register_function_entry_plugin("ttk.level.select",0x8002b9f4,ttk::init_hook);
}
