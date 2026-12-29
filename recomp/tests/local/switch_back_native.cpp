// D24W4: the window goes away and comes back, on a clock of the test's own.
#include "switch_back.cpp"
#include <string>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return 1; } } while (0)
static int renderer_told,timer_told,refills;
static double fill_share=1.0;
static std::string windows,pictures;   // what the system and the pictures' rate were told: F in front, b behind
extern "C" {
void gl_renderer_window_returned(void) {++renderer_told;}
void gl_renderer_swap_diag(uint64_t* waits,uint64_t* blanks,double* longest) {*waits=*blanks=0;*longest=0;}
void gl_renderer_replay_diag(uint64_t*,uint64_t*,uint64_t*,double*,uint64_t hist[8]) {for(int i=0;i<8;++i) hist[i]=0;}
void gl_renderer_replay_rates(uint64_t* p,uint64_t* d,uint64_t* f) {*p=*d=*f=0;}
void frame_pacer_forget_timer(void) {++timer_told;}
unsigned frame_pacer_timer_late_us(void) {return 0;}
int psx_audio_out_refill(double share) {if(fill_share>=share) return 0;fill_share=1;++refills;return 1;}
int psx_audio_out_stats(double* fill,double* target,uint64_t* dry,uint64_t* drops,double* c,int* legacy,int* rate) {*fill=180*fill_share;*target=180;*dry=*drops=0;*c=0;*legacy=0;*rate=48000;return 1;}
}
namespace ttk {
void replay_window(bool front) {pictures+=front?'F':'b';}
void power_window(bool front) {windows+=front?'F':'b';}
}
using ttk::WindowEvent;
static double now=100;
static void play(double seconds) {for(const double end=now+seconds;now<end;now+=1/59.94) ttk::window_update(now);}
static bool told(int n) {return renderer_told==n && timer_told==n && pictures==windows;}

int main() {
    // The events of a start mean nothing.
    ttk::window_event(WindowEvent::Shown,now);ttk::window_event(WindowEvent::Front,now);play(3);
    CHECK(told(0) && windows.empty() && !refills);
    // Behind another window and back: everything at once, the sound after the pacer has caught up.
    ttk::window_event(WindowEvent::NotFront,now);fill_share=.4;play(5);
    CHECK(told(0) && windows=="b" && !refills);
    ttk::window_event(WindowEvent::Front,now);
    CHECK(told(1) && windows=="bF" && !refills);
    play(.3);CHECK(!refills);
    play(.3);CHECK(refills==1);
    ttk::window_event(WindowEvent::Front,now);play(40);CHECK(told(1) && refills==1);   // once
    CHECK(ttk::told==ttk::watched);                                                      // the log ends by itself
    // Minimized: two events away, two back in either order; one return, when it is seen and in front.
    ttk::window_event(WindowEvent::Hidden,now);ttk::window_event(WindowEvent::NotFront,now);play(2);
    ttk::window_event(WindowEvent::Shown,now);CHECK(told(1));
    ttk::window_event(WindowEvent::Front,now);CHECK(told(2) && windows=="bFbF");
    ttk::window_event(WindowEvent::Shown,now);CHECK(told(2));
    // Covered without losing the keyboard, and shown again.
    ttk::window_event(WindowEvent::Hidden,now);ttk::window_event(WindowEvent::Shown,now);CHECK(told(3));
    // Away again before the sound was looked at: not then, but after the next return.
    fill_share=.4;ttk::window_event(WindowEvent::NotFront,now);play(3);CHECK(refills==1);
    ttk::window_event(WindowEvent::Front,now);play(1);CHECK(refills==2 && told(4));
    // A full enough buffer is left alone.
    fill_share=.8;ttk::window_event(WindowEvent::NotFront,now);ttk::window_event(WindowEvent::Front,now);play(2);CHECK(refills==2);
    std::puts("switch back test passed");
    return 0;
}
