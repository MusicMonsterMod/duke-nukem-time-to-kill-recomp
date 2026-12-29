// D24W6: when the game tells the player about POWER SAVER, and that the clock is measured.
#include "power_saver.cpp"
#include <string>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return 1; } } while (0)
static std::string toast;
static unsigned pushes;
static bool beyond, asked;
static int saving;
static ttk::PowerRequest state;
extern "C" void host_osd_push_centered(const char* s,int) {toast=s;++pushes;}
extern "C" void frame_pacer_set_saving(int on) {saving=on;}
namespace ttk {
void power_request(bool on) {asked=on;state=on && !beyond ? PowerRequest::Held : PowerRequest::None;}
PowerRequest power_request_state() {return state;}
const char* power_request_way() {return "test";}
bool power_request_beyond_reach() {return beyond;}
}
static void start(bool out_of_reach) {
    ttk::braked_slow_seconds=0;ttk::braked_told=false;
    toast.clear();pushes=0;beyond=out_of_reach;asked=false;state=ttk::PowerRequest::None;
}

int main() {
    start(false);
    for(int i=0;i<100;++i) {ttk::power_saver_second(true,false);ttk::power_saver_second(false,true);}
    CHECK(!pushes);                                   // slow without a brake, a brake nobody feels
    ttk::power_saver_second(true,true);ttk::power_saver_second(true,true);CHECK(!pushes);
    ttk::power_saver_second(true,true);CHECK(pushes==1 && toast.find("OPTIONS")!=std::string::npos);
    for(int i=0;i<100;++i) ttk::power_saver_second(true,true);
    CHECK(pushes==1 && !asked);                       // once, and nothing is switched by itself
    start(false);ttk::power_saver_set(true);CHECK(asked && saving && !pushes);
    for(int i=0;i<10;++i) ttk::power_saver_second(true,true);
    CHECK(!pushes);                                   // it is on already
    ttk::power_saver_set(false);CHECK(!asked && !saving);
    start(true);
    for(int i=0;i<3;++i) ttk::power_saver_second(true,true);
    CHECK(pushes==1 && toast.find("YOUR DESKTOP")!=std::string::npos && toast.find("OPTIONS")==std::string::npos);
    ttk::power_saver_set(true);CHECK(pushes==2 && toast.find("PROTON")==0);   // the row says what it cannot do
    unsigned fastest=0;                               // a busy test computer may give one slow reading
    for(int i=0;i<200;++i) fastest=std::max(fastest,ttk::processor_mhz());
    CHECK(fastest>ttk::braked_mhz && fastest<20000);
    std::printf("PASS: power saver notice after three braked slow seconds, once, never by itself; clock about %u MHz\n",fastest);
}
