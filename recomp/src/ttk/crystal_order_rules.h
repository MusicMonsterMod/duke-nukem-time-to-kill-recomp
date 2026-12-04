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
}
