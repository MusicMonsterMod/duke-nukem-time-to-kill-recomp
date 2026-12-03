#pragma once
// D08A19 / D22H1: when a mission item counts as used up at its lock, on one
// item's flag halfword (player+0x354 + 4 * item). Pure, so the native tests
// check it without the game.
//
// Bit 0 is the game's found bit, 0x4000 the host's used marker. The original
// clears bit 0 in two ways when a lock takes an item:
// - one item, taken in hand: animation 47 (8004e494) clears it as Duke takes
//   it (+0x3b8 = 1, +0x3b9 = item); every key, card, crystal and jewel lock.
// - several at once, never in hand: DUKE HILL's vault (type 546, LEVEL01
//   0x800cce10) clears the three papers (items 14-16) in one frame while the
//   use runs (+0x27d nonzero), with nothing in Duke's hand.
// Either way the item stays collected and shows USED. A use given back
// (91fc4) or a new pickup sets bit 0 again and drops the marker. During a
// FAMILY JEWEL lend (D60) the flags trade places, so only the held path
// applies there.
#include <cstdint>

namespace ttk::mission_used_rules {
constexpr uint16_t found_bit=1,used_bit=0x4000;

// The flag after one player update. prev: the flag at the previous update.
inline uint16_t track(uint16_t v,uint16_t prev,unsigned item,bool holding,unsigned held,
                      bool use_running,bool lend_active) {
    if((v&found_bit) && (v&used_bit))return (uint16_t)(v&~used_bit);
    if(v&(found_bit|used_bit))return v;
    const bool in_hand=holding && held==item;
    const bool taken_in_use=use_running && !lend_active && (prev&found_bit);
    return in_hand || taken_in_use?(uint16_t)(v|used_bit):v;
}
}
