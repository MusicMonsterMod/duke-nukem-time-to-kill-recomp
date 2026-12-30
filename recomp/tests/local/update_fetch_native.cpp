// D24V: the platform layer alone: ADDRESS SECONDS PLAIN [AUTHORITY] [STOP_MS]
// against a server on this computer (test_update_check.py).
#include "update_fetch.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
int main(int n,char** a) {
    if(n<4) return 2;
    static const char* const names[]={"good","no library","no answer","refused","too big","stopped","not kept"};
    std::atomic<bool> stop{false};std::string out,why;
    std::thread stopper;
    if(n>5) stopper=std::thread([&]{std::this_thread::sleep_for(std::chrono::milliseconds(std::atoi(a[5])));stop=true;});
    const auto t=std::chrono::steady_clock::now();
    const auto r=ttk::update::fetch(a[1],16384,std::atoi(a[2]),stop,a[3][0]=='1',out,why,n>4 && a[4][0] ? a[4] : nullptr);
    const double s=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
    if(stopper.joinable()) stopper.join();
    std::printf("%s|%zu|%.1f|%s\n",names[(int)r],out.size(),s,why.c_str());
}
