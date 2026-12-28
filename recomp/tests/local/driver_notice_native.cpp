// D24L: when the notice that no graphics driver was found comes and goes.
#include "driver_notice.cpp"
#include <cstdio>
#include <string>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return 1; } } while (0)
static int software, opengl;
static bool modern;
static uint64_t pictures;
static std::string toast;
static unsigned pushes;
extern "C" int gl_renderer_is_software(void) {return software;}
extern "C" int gl_renderer_replay_available(void) {return opengl;}
extern "C" uint64_t gl_renderer_pres_total(void) {return pictures;}
extern "C" void host_osd_push_centered(const char* s,int) {toast=s;++pushes;}
extern "C" void host_osd_push(const char*,int) {toast.clear();}
extern "C" int host_osd_text_centered(void) {return !toast.empty();}
extern "C" int host_osd_text_is(const char* s) {return toast==s;}
namespace ttk {bool input_modernized() {return modern;}}

static void start(int soft,int gl,bool modernized) {
    ttk::driver_notice=ttk::DriverNotice::Unasked;
    software=soft;opengl=gl;modern=modernized;pictures=0;toast.clear();pushes=0;
}
static void press(Uint32 type,bool repeat=false) {
    SDL_Event e{};e.type=type;
    if(type==SDL_KEYDOWN) e.key.repeat=repeat;
    ttk::driver_notice_event(e);
}
static bool up() {return toast==ttk::driver_notice_text;}

int main() {
    for(Uint32 type:{(Uint32)SDL_KEYDOWN,(Uint32)SDL_MOUSEBUTTONDOWN,(Uint32)SDL_CONTROLLERBUTTONDOWN}) {
        start(1,1,true);
        ttk::driver_notice_frame();CHECK(up() && pushes==1);
        press(type);CHECK(up());                               // no picture has shown it yet
        pictures=1;
        for(int i=0;i<1000;++i) ttk::driver_notice_frame();
        CHECK(up() && pushes==1);                              // it waits, however long
        press(SDL_KEYDOWN,true);press(SDL_KEYUP);press(SDL_MOUSEMOTION);CHECK(up());
        press(type);CHECK(toast.empty());                      // one press
        ttk::driver_notice_frame();press(type);ttk::driver_notice_frame();CHECK(toast.empty() && pushes==1);   // never twice
    }
    start(1,1,true);ttk::driver_notice_frame();pictures=1;
    toast="ANOTHER NOTICE";ttk::driver_notice_frame();CHECK(!up());
    toast.clear();ttk::driver_notice_frame();CHECK(up());      // back when the other one ends
    toast="ANOTHER NOTICE";press(SDL_KEYDOWN);CHECK(toast=="ANOTHER NOTICE");   // which a press does not touch
    toast.clear();ttk::driver_notice_frame();CHECK(toast.empty());
    start(0,1,true);ttk::driver_notice_frame();software=1;ttk::driver_notice_frame();CHECK(!pushes);   // a graphics card
    start(1,0,true);ttk::driver_notice_frame();CHECK(!pushes);  // OpenGL did not start: the game draws by itself, at full speed
    start(1,1,false);ttk::driver_notice_frame();CHECK(!pushes); // Vanilla
    std::puts("PASS: driver notice from the first picture, one press closes it, once per start, only for OpenGL without a driver, not in Vanilla");
}
