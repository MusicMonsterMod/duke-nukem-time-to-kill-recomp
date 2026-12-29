#pragma once
// D24W6: POWER SAVER (OPTIONS > ADVANCED > PERFORMANCE) and the notice of a
// computer that brakes its processor. The system's own part is power_request.
namespace ttk {
// What the system does with the wish for a slower, cooler processor.
enum class PowerRequest {
    None,       // nothing here takes one
    Asked,      // under way
    Held,       // until power_request(false) or the end of this program, however it ends
};
void power_request(bool on);           // returns at once; asking again changes nothing
// D24W4: the game's window came to the front, or left it. Windows slows a
// program whose window is not in front; in front it is asked for full speed and
// exact timers again (or EcoQoS while power_request holds). Elsewhere: nothing.
void power_window(bool front);
PowerRequest power_request_state();
const char* power_request_way();       // for the log: who was asked
// A Windows program in Wine or Proton: the desktop's own setting is out of its reach.
bool power_request_beyond_reach();

// The processor's clock now, in MHz, measured by a fixed piece of arithmetic
// (about 4 us at 5 GHz). Close enough to tell 400 MHz from 2 GHz, on any system.
unsigned processor_mhz();
constexpr unsigned braked_mhz=700;     // at or below it the computer itself holds the processor back

void power_saver_start();              // the launcher's choice (DNTTK_POWER_SAVER)
void power_saver_set(bool on);         // the menu's
// Each judged second of play: did the game fall behind, and was the processor seen braked in it?
void power_saver_second(bool slow,bool braked);
}
