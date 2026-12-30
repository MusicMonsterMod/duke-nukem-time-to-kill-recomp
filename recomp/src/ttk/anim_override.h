#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace ttk {
// D08K1/D08K4: the merged frame range of an extra animation clip (pack entry
// group 0xffff, host id) in the tables now loaded; false when the override is
// not applied (no pack, Vanilla, before the first gameplay update of a level).
bool anim_extra_clip(unsigned id, uint32_t& first, uint32_t& count);
// D08AL: a clip only the host reads (pack entry group 0xfffe). It stays out of
// the game's tables, so it moves no frame number, takes none of their room and
// is in no savestate. nullptr without the pack. Joint quaternions by ROT id
// (game order x, y, z, w, unit), the root's place in the frame, and the
// distance one cycle travels (0: not a walk) and the phase the left boot lands at.
struct HostKey {std::array<int16_t,3> root;uint32_t mask;std::array<std::array<float,4>,17> q;};
struct HostClip {double cycle,lands;std::vector<HostKey> keys;};
const HostClip* anim_host_clip(unsigned id);
}
