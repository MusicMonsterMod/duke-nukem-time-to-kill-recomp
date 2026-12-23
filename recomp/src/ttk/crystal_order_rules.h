#pragma once
// D22H7: the energy crystal puzzles take the crystals in any order
// (crystal_order.inc, note 611). Pure, so the native tests check them without
// the game.
//
// The game's three crystals (read from the main executable): item 11 red
// (crystal type 176, holder state 1), item 12 blue (177, state 3), item 13
// green (178, state 2). Every crystal holder and receptacle in TIME TO KILL,
// OBEY OR DIE and PIG FACTORY is the generic holder (handler 0x80092e98, kind
// 17), whose own type names the one crystal it takes: 180 red, 181 blue, 182
// green. The three types share one type row and one mesh.
#include <cstdint>
#include <initializer_list>

namespace ttk::crystal_rules {
constexpr int first_item=11,last_item=13;
constexpr unsigned first_holder_type=180,last_holder_type=182;

inline bool is_crystal(int item) {return item>=first_item && item<=last_item;}
inline bool is_holder_type(unsigned type) {return type>=first_holder_type && type<=last_holder_type;}
// The holder type that takes item (180 + item - 11), and back.
inline unsigned holder_type(int item) {return first_holder_type+unsigned(item-first_item);}
inline int holder_item(unsigned type) {return is_holder_type(type)?first_item+int(type-first_holder_type):-1;}
// The state a holder stores for item (the holder's mode 1) and its crystal.
inline unsigned state_of(int item) {return item==11?1u:item==13?2u:item==12?3u:0u;}
inline int item_of_state(unsigned state) {return state==1?11:state==2?13:state==3?12:-1;}

// The crystal Duke puts into an empty holder: the one in his hand; else the
// holder's own when found (the original's choice, so play that never needed
// another order is unchanged); else the first found in the device order red,
// green, blue (D08A43's crystal device). found[i] is item 11 + i's bit 0.
// -1: no crystal.
inline int choice(const bool found[3],int hand,int own) {
    if(is_crystal(hand))return hand;
    if(is_crystal(own) && found[own-first_item])return own;
    for(int item:{11,13,12}) if(found[item-first_item])return item;
    return -1;
}

// The holders each level's exit test reads (the overlay's own test wants
// exactly the state of each holder's original type there):
// TIME TO KILL (LEVEL00 0x800cc0e0): slots 7, 5, 8 at states 1, 2, 3.
// OBEY OR DIE (LEVEL05 0x800cd80c): slots 7, 11, 10 at 1, 2, 3.
// PIG FACTORY (LEVEL09 0x800cd188): slots 2, 4, 3 at 1, 2, 3, and slot 7 at
// slot 2's state (1); slot 7 is set by the socket's targets.
struct ExitSet {unsigned level;uint8_t slots[3];int extra_slot;uint8_t extra_state;};
constexpr ExitSet exit_sets[]={{0,{7,5,8},-1,0},{5,{7,11,10},-1,0},{9,{2,4,3},7,1}};
inline const ExitSet* exit_set(unsigned level) {
    for(const ExitSet& e:exit_sets) if(e.level==level)return &e;
    return nullptr;
}
// Any order: every exit holder holds a crystal, no crystal twice.
inline bool exit_filled(const uint8_t states[3]) {
    for(int i=0;i<3;++i) {
        if(states[i]<1 || states[i]>3)return false;
        for(int k=0;k<i;++k) if(states[k]==states[i])return false;
    }
    return true;
}
// The original's exact test (one arrangement).
inline bool exit_original(const uint8_t states[3]) {return states[0]==1 && states[1]==2 && states[2]==3;}

// TIME TO KILL's line as a crystal goes into any generic holder (0x80092dfc,
// called by the holder's mode 1 before it stores the crystal): Duke's line 10
// when no receptacle holds a crystal yet, line 185 when two do. The original
// counts receptacles holding their own crystal, which in its fixed order is
// the number filled; in any order the number filled is what the lines mean.
inline unsigned filled(const uint8_t states[3]) {
    unsigned n=0;
    for(int i=0;i<3;++i) n+=states[i]>=1 && states[i]<=3;
    return n;
}
inline int hint_line(unsigned filled_before) {return filled_before==0?10:filled_before==2?0xb9:-1;}

// D22H3: what the mission inventory says about a crystal (Modernized). The
// game's flag halfword per item (player+0x354 + 4 * item): bit 0 found, the
// host's 0x4000 used marker (D08A19), and the host's 0x2000 seen marker set
// here: an untaken crystal seated in a portal holder that Duke has come near
// (PIG FACTORY's crystals start in the time machine). The original only
// tests, sets and clears bit 0, so the markers ride in savestates and card
// saves and a new level clears them. 0x1000 never reaches the game: the
// strip's own copy of the flags uses it for "in a socket".
constexpr uint16_t found_bit=1,used_bit=0x4000,seen_bit=0x2000,socket_view_bit=0x1000;
// The strip's view of one crystal flag. in_exit: the crystal is seated in one
// of the level's portal holders (the exit holders above).
//   found                       -> FOUND (as the game has it)
//   in a portal holder, used or seen -> IN THE MACHINE (seen_bit; the tick)
//   used anywhere else          -> IN A SOCKET (socket_view_bit; the socket mark)
//   otherwise                   -> NOT FOUND YET
inline uint16_t mission_view(uint16_t v,bool in_exit) {
    const uint16_t bare=uint16_t(v&~(seen_bit|socket_view_bit));
    if(v&found_bit)return bare;
    if(in_exit && (v&(used_bit|seen_bit)))return uint16_t(bare|seen_bit);
    if(v&used_bit)return uint16_t(bare|socket_view_bit);
    return bare;
}
// Collected for the strip's found/total and the statistics: held, used up
// or seen in the machine (a crystal in a socket is used).
inline bool counts(uint16_t v) {return (v&(found_bit|used_bit|seen_bit))!=0;}
// Seen: Duke comes within about two grid cells across and one and a half up
// or down of any portal holder (the machine); then every crystal there that
// was never taken is seen.
constexpr int32_t seen_reach=2048,seen_height=1536;
inline bool near_holder(int32_t dx,int32_t dy,int32_t dz) {
    if(dy<-seen_height || dy>seen_height)return false;
    return int64_t(dx)*dx+int64_t(dz)*dz<=int64_t(seen_reach)*seen_reach;
}
inline bool unseen(uint16_t v) {return !(v&(found_bit|used_bit|seen_bit));}
// Enter on a crystal Duke does not hold: where it is, or nullptr for the
// original answer (NOT FOUND YET / ALREADY USED). wall_socket: it sits in
// PIG FACTORY's wall socket (type 1003).
inline const char* mission_notice(uint16_t v,bool in_exit,bool wall_socket) {
    if(v&found_bit)return nullptr;
    if(in_exit && (v&(used_bit|seen_bit)))return "IN THE MACHINE";
    if(v&used_bit)return wall_socket?"IN THE WALL SOCKET":"IN A SOCKET";
    return nullptr;
}
constexpr const char* empty_holder_notice="THE MACHINE NEEDS A CRYSTAL";
constexpr unsigned wall_socket_type=1003;
}
