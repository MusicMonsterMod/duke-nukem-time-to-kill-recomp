// D24L: no graphics driver (OpenGL drawn by the processor): a plain notice
// from the first picture until a key or button is pressed, once per start.
// The game can then draw less than one picture a second, so nothing here
// counts time. Modernized only, as D17BG; Vanilla has the log line alone.
#include "driver_notice.h"
#include "host_osd.h"
#include "pc_input.h"
#include <cstdint>

extern "C" int gl_renderer_is_software(void);
extern "C" int gl_renderer_replay_available(void);  // OpenGL draws the game (it did not fall back)
extern "C" uint64_t gl_renderer_pres_total(void);

namespace ttk {
static const char driver_notice_text[]="NO GRAPHICS DRIVER WAS FOUND. THE GAME WILL BE VERY SLOW UNTIL YOU INSTALL ONE. PRESS ANY KEY OR BUTTON TO CLOSE THIS MESSAGE.";
static enum class DriverNotice {Unasked,Up,Over} driver_notice=DriverNotice::Unasked;
static uint64_t driver_notice_from;   // pictures shown before it

// Once per event pump, before the picture that follows it.
void driver_notice_frame() {
    if(driver_notice==DriverNotice::Over) return;
    if(driver_notice==DriverNotice::Unasked) {
        if(!input_modernized() || !gl_renderer_is_software() || !gl_renderer_replay_available()) {driver_notice=DriverNotice::Over;return;}
        driver_notice=DriverNotice::Up;
        driver_notice_from=gl_renderer_pres_total();
    }
    if(!host_osd_text_centered()) host_osd_push_centered(driver_notice_text,2000000000);   // again after another notice took its place
}

// The press still does what it does in the game. One made before the notice
// was in a picture does not close it.
void driver_notice_event(const SDL_Event& e) {
    if(driver_notice!=DriverNotice::Up || gl_renderer_pres_total()==driver_notice_from) return;
    if(!(e.type==SDL_KEYDOWN && !e.key.repeat) && e.type!=SDL_MOUSEBUTTONDOWN && e.type!=SDL_CONTROLLERBUTTONDOWN) return;
    driver_notice=DriverNotice::Over;
    if(host_osd_text_is(driver_notice_text)) host_osd_push(" ",1);
}
}
