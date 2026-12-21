#pragma once
#include <cstdint>
struct CPUState;
namespace ttk {
// D74: the belfry bells (belfry_bells.cpp, note 667). The drawn pose of each
// bell and clapper of the newest live frame; it travels to the redraw
// workers in the render state (modern_controls.cpp RenderState).
struct BellView {
    struct Entry {
        uint32_t obj;
        float angle;          // radians about the axle
        float axle[2];        // the axle's world direction (x, z; level)
        float pivot_y;        // the pivot below the model origin (model y)
        float shift[3];       // a clapper: its hang point carried by the bell
    };
    Entry e[16];
    int n;
};
BellView& bell_view();
// 0x800292a0 entry, before the frame replay records or substitutes the
// transform: a bell's or clapper's swing in this draw's copy of its matrix.
void bell_pose(CPUState* cpu);
}
