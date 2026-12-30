// D19AO: the left stick as a menu's d-pad (menu_stick.h), fed with samples.
#include "menu_stick.h"
#include <cassert>
#include <cstdio>
#include <vector>
using ttk::MenuStick;
static const double tau=6.283185307179586;
struct P {double ms,x,y;};   // x right, y down
struct Steps {int up=0,down=0,left=0,right=0;bool only(int u,int d,int l,int r) const {return up==u && down==d && left==l && right==r;}};
// Plays the reports; the menu reads every `step` ms from `phase`. New directions are the steps a held one repeats from.
static Steps play(MenuStick& s,const std::vector<P>& reports,double phase,double step=16.7) {
    Steps out;size_t i=0;MenuStick::Dir was=MenuStick::none;
    for(double t=phase;t<reports.back().ms+200;t+=step) {
        for(;i<reports.size() && reports[i].ms<=t;++i) s.feed(reports[i].ms,reports[i].x,reports[i].y);
        if(!i) continue;
        s.feed(t,reports[i-1].x,reports[i-1].y);
        const auto d=s.take();
        if(d!=was) {out.up+=d==MenuStick::up;out.down+=d==MenuStick::down;out.left+=d==MenuStick::left;out.right+=d==MenuStick::right;}
        was=d;
    }
    return out;
}
static Steps play(const std::vector<P>& reports,double phase,double step=16.7) {MenuStick s;return play(s,reports,phase,step);}
// A push toward `deg` (0 up, 90 right): there in `rise` ms, held, back in `fall`, springing past the center by `over`.
static std::vector<P> push(double deg,double peak=1,double rise=40,double hold=120,double fall=30,double over=0,double rest_x=0,double rest_y=0) {
    const double a=deg*tau/360,ux=std::sin(a),uy=-std::cos(a);
    std::vector<P> p={{0,rest_x,rest_y}};double t=0;
    auto at=[&](double v) {p.push_back({t,rest_x+(ux-rest_x)*v,rest_y+(uy-rest_y)*v});};
    for(double k=5;k<=rise;k+=5) {t+=5;at(peak*k/rise);}
    for(double k=5;k<=hold;k+=5) {t+=5;at(peak);}
    for(double k=5;k<=fall;k+=5) {t+=5;at(peak*(1-k/fall));}
    if(over>0) {
        t+=5;p.push_back({t,-ux*over,-uy*over});t+=10;p.push_back({t,-ux*over*.7,-uy*over*.7});
        t+=10;p.push_back({t,ux*over*.4,uy*over*.4});t+=10;p.push_back({t,rest_x,rest_y});
    }
    return p;
}
static bool one(double deg,const Steps& s) {
    const int q=(int)std::lround(deg/90)&3;   // the nearest of the four
    return s.only(q==0,q==2,q==3,q==1);
}
int main() {
    double noise=.5;auto jitter=[&](double amp) {noise=std::fmod(noise*997.13+.317,1);return (noise*2-1)*amp;};
    // At every phase of the menu's reads: firm, slanted, slow and light pushes.
    for(double phase=0;phase<16.7;phase+=1.1) {
        for(double way : {0.,90.,180.,270.}) {
            for(double lean : {-35.,-20.,-10.,0.,10.,20.,35.}) {
                const double deg=std::fmod(way+lean+360,360);
                assert(one(way,play(push(deg),phase)));
                assert(one(way,play(push(deg,.7),phase)));
                assert(one(way,play(push(deg,1,600,200,600),phase)));
                assert(play(push(deg,.35,100,900,100),phase).only(0,0,0,0));
                for(double over : {.2,.4,.67}) for(double hold : {5.,30.,300.}) assert(one(way,play(push(deg,1,10,hold,10,over),phase)));
            }
        }
        // Up or down that leans as far as the diagonal never presses left or right, which would change a value.
        for(double deg : {40.,44.,136.,140.,220.,224.,316.,320.}) {
            const Steps s=play(push(deg),phase);
            assert(s.left==0 && s.right==0 && s.up+s.down==1);
        }
        assert(play(push(48),phase).only(0,0,0,0));   // too near the diagonal to change one
    }
    std::puts("PASS: D19AO light, slanted, slow and flicked pushes give the one step meant");
    // A flick that begins and ends between two reads (the title can be slow to read) is one step.
    assert(play({{0,0,0},{20,0,1},{40,0,0},{45,0,-.4},{60,0,0}},16,100).only(0,1,0,0));
    // Down held while the thumb wanders to either side, then let go.
    {std::vector<P> p={{0,0,0}};for(double t=10;t<1500;t+=10) p.push_back({t,.75*std::sin(t/150),.75});p.push_back({1510,0,0});assert(play(p,3).only(0,1,0,0));}
    // A stick held near either line, with noise, presses once or not at all.
    for(double level : {.10,.15,.30,.40,.5,.55,.8}) {
        std::vector<P> p={{0,0,0}};for(double t=30;t<3000;t+=4) p.push_back({t,jitter(.04),level+jitter(.04)});
        p.push_back({3010,0,0});const Steps s=play(p,1);
        assert(s.only(0,level>=.5,0,0));
    }
    // One that comes to rest near the release line lets go once.
    {std::vector<P> p={{0,0,1}};for(double t=100;t<3000;t+=4) p.push_back({t,0,.3+jitter(.05)});MenuStick s;s.feed(-10,0,0);assert(play(s,p,1).only(0,1,0,0));}
    // A worn stick resting at 15 percent in any direction does nothing, and still takes pushes.
    for(double rest=0;rest<360;rest+=30) {
        const double x=.15*std::sin(rest*tau/360),y=.15*std::cos(rest*tau/360);
        std::vector<P> p;for(double t=0;t<2000;t+=10) p.push_back({t,x+jitter(.02),y+jitter(.02)});
        assert(play(p,2).only(0,0,0,0));
        for(double way : {0.,90.,180.,270.}) assert(one(way,play(push(way,1,40,120,30,0,x,y),2)));
    }
    std::puts("PASS: D19AO noise at the lines, a wandering thumb and a worn stick");
    // Round the rim: each direction once a turn, in order, never two at a time.
    for(double ms : {300.,800.,3000.}) for(int way : {1,-1}) {
        std::vector<P> p={{0,0,0}};
        for(double t=20;t<=20+ms;t+=5) {const double a=way*(t-20)/ms*tau;p.push_back({t,std::sin(a),-std::cos(a)});}
        const Steps s=play(p,4);assert(s.down==1 && s.left==1 && s.right==1 && s.up>=1 && s.up<=2);
    }
    // A stick held as the menu opens does nothing until it was let go.
    for(double deg=0;deg<360;deg+=45) {
        MenuStick s;const double a=deg*tau/360,x=std::sin(a),y=-std::cos(a);
        s.feed(0,x,y);s.wait_for_rest();
        for(double t=10;t<1000;t+=10) {s.feed(t,x+jitter(.05),y+jitter(.05));assert(s.take()==MenuStick::none);}
        s.feed(1010,0,0);assert(s.take()==MenuStick::none);
        for(double t=1100;t<1140;t+=10) s.feed(t,0,1);
        assert(s.take()==MenuStick::down);
        s.wait_for_rest();assert(s.take()==MenuStick::none);
    }
    // Two sticks (both seats) do not touch each other.
    {MenuStick a,b;for(double t=0;t<200;t+=10) {const double v=t<50 ? 0 : 1;a.feed(t,0,v);b.feed(t,-v,0);}assert(a.take()==MenuStick::down && b.take()==MenuStick::left);}
    std::puts("PASS: D19AO circles, a stick held as the menu opens, two seats");
}
