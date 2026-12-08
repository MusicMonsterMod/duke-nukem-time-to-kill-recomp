#pragma once
// D08A56: when the use press at an item lock gets the original's refusal
// because the lock is already open and its item is gone. Pure, so the native
// tests check it without the game; opened_lock.inc reads the state.
//
// The use action 0x80051890 takes an item lock (type flag 0x01000000) only
// when none of 0x08000000 / 0x00400000 / 0x00800000 is set (those branches
// come first). Types 180-182, 728 and 1003 branch on the open byte +0x35 for
// their removal (0x80051aa0..0x80051ad4); every other item lock asks its
// handler's mode 0 alone, which LEVEL 7's reader type 971 answers with 0
// once open.
#include <cstdint>

namespace ttk::opened_lock_rules {
constexpr uint32_t item_lock=0x01000000u,earlier_paths=0x08c00000u;
constexpr uint16_t found_bit=1,used_bit=0x4000;   // the game's bit, D08A19's marker
constexpr unsigned first_item=6,last_item=16;

inline bool removal_type(unsigned type) {return (type>=180 && type<=182) || type==728 || type==1003;}
// An item lock on the action's generic path.
inline bool generic_lock(unsigned type,uint32_t flags) {
    return (flags&item_lock) && !(flags&earlier_paths) && !removal_type(type);
}
inline bool mission_item(int item) {return item>=int(first_item) && item<=int(last_item);}
// Used up at its lock: the marker set, the found bit clear.
inline bool used(uint16_t flag) {return (flag&used_bit) && !(flag&found_bit);}
// flags: the item flag halfwords of items 6..16, in order.
inline bool any_used(const uint16_t (&flags)[last_item-first_item+1]) {
    for(uint16_t v: flags)if(used(v))return true;
    return false;
}
// The press is refused: an open generic lock asking for a mission item that
// Duke neither owns (wanted_flag bit 0) nor holds (hand kind 1, that item).
inline bool refuses(bool open,bool generic,int wanted,uint16_t wanted_flag,unsigned hand_kind,unsigned hand_item) {
    if(!open || !generic || !mission_item(wanted))return false;
    if(wanted_flag&found_bit)return false;
    return !(hand_kind==1 && hand_item==unsigned(wanted));
}
}
