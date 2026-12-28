// The program closes during a level's lamp bake (lamp_bake_give_up): the bake
// returns false within moments, and so does a later one. ttk-lamp-bake-test.
#include "../../src/ttk/lamp_bake.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <future>
#include <thread>

using Clock=std::chrono::steady_clock;

// A floor of quads under a layer of small lids, and lamps over both: seconds of work.
static ttk::BakeInput scene(int n,int lamps) {
    ttk::BakeInput in;
    auto quad=[&](float x,float z,float y,float s){
        const float v[18]={x,y,z,x+s,y,z,x,y,z+s,x+s,y,z,x,y,z+s,x+s,y,z+s};
        in.faces.push_back({(uint32_t)(in.tris.size()/9),2});in.tris.insert(in.tris.end(),v,v+18);
    };
    for(int i=0;i<n;++i) for(int j=0;j<n;++j) {quad(i*1024.f,j*1024.f,0,1024);quad(i*1024.f+300,j*1024.f+300,-400,200);}
    for(int i=0;i<lamps;++i) {
        ttk::BakeLamp l{};l.p[0]=(float)(i*977%(n*1024));l.p[1]=-900;l.p[2]=(float)(i*613%(n*1024));
        l.rgb[0]=l.rgb[1]=l.rgb[2]=1;l.radius=6000;l.mean=1;in.lamps.push_back(l);
    }
    in.threads=2;
    return in;
}

int main() {
    std::string error;ttk::BakeOutput a,b,c;
    const auto small=scene(2,3);
    assert(ttk::lamp_bake(small,a,error) && ttk::lamp_bake(small,b,error));
    assert(!a.steady.empty() && a.steady==b.steady && a.channels==b.channels && a.charts==b.charts);
    auto job=std::async(std::launch::async,[&]{return ttk::lamp_bake(scene(24,200),c,error);});
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    assert(job.wait_for(std::chrono::seconds(0))==std::future_status::timeout);
    const auto t=Clock::now();
    ttk::lamp_bake_give_up();
    assert(!job.get());
    const double s=std::chrono::duration<double>(Clock::now()-t).count();
    std::printf("gave up after %.3f s\n",s);
    assert(s<2);
    assert(!ttk::lamp_bake(small,b,error));
    std::puts("PASS lamp bake stop");
}
