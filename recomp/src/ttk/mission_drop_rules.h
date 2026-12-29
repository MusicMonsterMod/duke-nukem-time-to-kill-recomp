#pragma once
// D24W2: what to do about a mission item whose carrier (an enemy) is dead.
// Pure, so the native tests check it without the game; mission_drops.inc
// reads the game state and acts.
//
// The original creates the dropped item once, as the carrier dies (80096b98),
// from a pool of 32 free objects. With the pool empty nothing is created and
// nothing tries again; a drop that finds no floor is freed as it lands. Either
// way the item is gone and its lock can never be opened.
#include <cstdint>

namespace ttk::mission_drop_rules {
constexpr uint16_t found_bit=1,used_bit=0x4000,seen_bit=0x2000;
// Scans are about a second apart.
constexpr unsigned missing_scans=2;    // longer than any hand-over between lists
constexpr unsigned deep_scans=20;      // time to go down there on foot first
constexpr unsigned near_scans=12;      // so long close to it without getting it
constexpr int32_t close_range=1536;          // close, on each axis; a touch is 256
constexpr int32_t deep=2048;           // below the place of death; the carrier's origin is 330-540 above its floor

struct Drop {
    bool carrier_dead=false;
    uint16_t flag=0;            // the item's flag halfword (player+0x354 + 4 * item)
    bool in_hand=false;         // Duke is putting it into its lock
    bool present=false;         // an object of its type is in the level
    bool resting=false;         // and no longer falling
    int32_t rest_y=0,death_y=0; // y grows down
    unsigned missing=0,sunk=0;  // scans in a row without it / with it far below
    unsigned close=0;           // scans it lay at rest with Duke close by
    unsigned restored=0;        // times put back at the place of death
};
enum class Step : uint8_t {
    None,
    Restore,   // drop it again where the carrier died
    Bring,     // put it where Duke stands: a place that can be reached
};
// Duke has had it: held, used, or laid into a machine. Never given back.
inline bool had(const Drop& d) {return (d.flag&(found_bit|used_bit|seen_bit)) || d.in_hand;}
inline bool sunk(const Drop& d) {return d.present && d.resting && (int64_t)d.rest_y-d.death_y>deep;}
// Duke is close to it. In all, not in a row: he walks about looking for it.
// A drop falls through doors, lifts and other objects, and a corpse slides
// through a closed door, so it can lie where he cannot touch it.
inline bool close_by(int64_t dx,int64_t dy,int64_t dz) {
    return dx>=-close_range && dx<=close_range && dy>=-close_range && dy<=close_range && dz>=-close_range && dz<=close_range;
}
inline Step step(const Drop& d) {
    if(!d.carrier_dead || had(d))return Step::None;
    if(!d.present)return d.missing<missing_scans?Step::None:d.restored?Step::Bring:Step::Restore;
    if(d.resting && d.close>=near_scans)return Step::Bring;
    return sunk(d) && d.sunk>=deep_scans?Step::Bring:Step::None;
}
}
