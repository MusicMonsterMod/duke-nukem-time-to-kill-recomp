// D09F: the left stick's rebound past its center after a quick release.
#include "stick_spring.h"
#include <cassert>
#include <cstdio>
#include <vector>
using ttk::StickSpring;
static const double dz=0.15, tau=6.283185307179586;
struct P {double ms,v;};   // v along the flick, negative against it
// Plays reports along `deg`, reads every `step` ms from `phase`; returns the most negative read along the flick.
static double worst(const std::vector<P>& reports,double deg,double phase,double step=16.7,double end=600,double* least=nullptr) {
    StickSpring s;const double r=deg*tau/360,ux=std::sin(r),uy=std::cos(r);
    size_t i=0;double low=0;
    for(double t=phase;t<end;t+=step) {
        double last=reports.empty()?0:0;
        for(;i<reports.size() && reports[i].ms<=t;++i) s.feed(reports[i].ms,reports[i].v*ux,reports[i].v*uy,dz);
        if(i) last=reports[i-1].v;
        s.feed(t,last*ux,last*uy,dz);
        double x=0,y=0;s.read(t,x,y);
        const double along=x*ux+y*uy;
        if(std::hypot(x,y)>dz) low=std::min(low,along);
        if(least && std::hypot(x,y)>dz && along<0 && *least<0) *least=t;
    }
    return low;
}
int main() {
    // Flicks in every direction, at every phase of the input frame, with
    // rebounds up to two thirds of the push that swing back and forth.
    for(double deg=0;deg<360;deg+=15) for(double phase=0;phase<16.7;phase+=1)
        for(double over : {0.2,0.4,0.67}) for(double hold : {5.,30.,120.,900.}) for(double peak : {1.0,0.5}) {
            const double e=20+hold;
            const std::vector<P> flick={{0,.3*peak},{10,peak},{e,.4*peak},{e+10,-over*peak},{e+20,-over*.7*peak},{e+30,over*.4*peak},{e+40,-over*.3*peak},{e+50,0}};
            assert(worst(flick,deg,phase,16.7,1200)==0);
        }
    std::puts("PASS: D09F a rebound never reads as a push against the flick");
    // A flick that begins and ends between two input frames.
    assert(worst({{1,1},{8,.3},{14,-.4},{40,0}},0,15,16.7)==0);
    std::puts("PASS: D09F a flick shorter than an input frame");
    // Real reversals count from the first input frame that sees 80% of the push.
    for(double phase=0;phase<16.7;phase+=1) {
        double first=-1;
        assert(worst({{0,1},{100,.2},{110,-.85},{120,-1}},0,phase,16.7,400,&first)<-.8);
        assert(first>=110 && first<110+16.7);
        // A gentle pull back after a flick waits for the swinging to end, no longer.
        first=-1;assert(worst({{0,1},{100,.2},{110,-.4}},0,phase,16.7,400,&first)<0);
        assert(first>=110+StickSpring::ring_ms && first<110+StickSpring::ring_ms+16.7);
        // An unhurried one is never held.
        first=-1;assert(worst({{0,1},{100,.1},{200,-.3}},0,phase,16.7,400,&first)<0 && first>=200 && first<200+16.7);
        // A start from rest never waits.
        first=-1;assert(worst({{0,0},{100,-.2}},0,phase,16.7,400,&first)<0 && first>=100 && first<100+16.7);
    }
    std::puts("PASS: D09F reversals and starts");
    // Real reports of a PlayStation 3 pad: rebounds, then a quick reversal from a corner of its square gate.
    for(const auto& tail : std::vector<std::vector<double>>{{.78,-.67,.30,-.15,.07,0},{.99,-.31,-.55,.36,0,-.07},{1,-.2,-.53,.33,-.05},{1,-.24,-.39,.07,.07}}) {
        std::vector<P> r={{0,1}};double t=100;for(double v : tail) r.push_back({t+=10,v});
        for(double deg : {0.,90.,180.,235.}) for(double phase=0;phase<16.7;phase+=.5) assert(worst(r,deg,phase)==0);
    }
    {StickSpring s;double x=0,y=0;s.feed(0,.9,.9,dz);s.feed(100,.1,.1,dz);s.feed(110,-.2,-.3,dz);s.read(110,x,y);assert(x==0 && y==0);
     s.feed(120,-.3,-.9,dz);s.read(120,x,y);assert(y==-.9);}
    // Turning the stick round its rim, however fast, is never read as rest.
    for(double per_ms : {.5,2.,6.,18.}) {
        StickSpring s;
        for(double t=0;t<800;t+=10) {
            const double a=t*per_ms*tau/360;double x=0,y=0;
            s.feed(t,std::sin(a),std::cos(a),dz);s.read(t,x,y);assert(std::hypot(x,y)>.99);
        }
    }
    // Slow pushes and releases pass through untouched.
    {StickSpring s;for(double t=0;t<2000;t+=10) {const double v=std::sin(t/2000*tau)*.5;double x=0,y=0;s.feed(t,0,v,dz);s.read(t,x,y);assert(y==v);}}
    // Two flicks the same way in quick succession both count.
    {StickSpring s;double x=0,y=0;s.feed(0,0,1,dz);s.feed(50,0,0,dz);s.feed(60,0,-.3,dz);s.read(60,x,y);assert(y==0);s.feed(90,0,.9,dz);s.read(90,x,y);assert(y==.9);}
    std::puts("PASS: D09F rolls, slow pushes and double flicks pass unchanged");
}
