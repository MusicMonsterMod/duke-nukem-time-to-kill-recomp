// D09C: the controller rumble mixer alone (rumble.h), with the time passed in.
#include "rumble.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace ttk;
static bool close_to(float a,float b) {return std::fabs(a-b)<.011f;}
int main() {
    // Every effect: rising times, levels in range, ends still, and long
    // enough at its first level for a motor to turn (20-50 ms).
    for(size_t i=0;i<(size_t)Rumble::count;++i) {
        const Rumble r=(Rumble)i;const RumbleSpec& s=rumble_spec(r);const unsigned n=rumble_keys(s);
        assert(n>=3 && s.keys[0].ms==0 && s.keys[n-1].low==0 && s.keys[n-1].high==0);
        for(unsigned k=0;k<n;++k) {
            assert(s.keys[k].low>=0 && s.keys[k].low<=1 && s.keys[k].high>=0 && s.keys[k].high<=1);
            if(k) assert(s.keys[k].ms>s.keys[k-1].ms);
        }
        assert(s.keys[1].ms>=40 && rumble_length(r)<=1600);
        const RumbleLevel a=rumble_envelope(r,0),z=rumble_envelope(r,rumble_length(r));
        assert(std::max(a.low,a.high)>0 && z.low==0 && z.high==0);
        assert(rumble_envelope(r,-1).low==0);
    }
    // The order of size: a bigger gun is a bigger effect; Duke hurt beats his own pistol.
    auto energy=[](Rumble r) {double e=0;for(int t=0;t<2000;++t) {const RumbleLevel l=rumble_envelope(r,(float)t);e+=l.low+l.high;}return e;};
    assert(energy(Rumble::item)<energy(Rumble::pistol) && energy(Rumble::pistol)<energy(Rumble::shotgun));
    assert(energy(Rumble::shotgun)<energy(Rumble::rifle) && energy(Rumble::rifle)<energy(Rumble::explosion));
    assert(energy(Rumble::land_soft)<energy(Rumble::land_firm) && energy(Rumble::land_firm)<energy(Rumble::land_hard));
    assert(energy(Rumble::hurt)>energy(Rumble::pistol) && energy(Rumble::crash)>energy(Rumble::explosion));
    // Silence is silence, and one effect starts at once and ends by itself.
    {RumbleMixer m;assert(m.mix(0,0).low==0 && m.mix(0,0).high==0);
     m.play(0,Rumble::shotgun,1000);
     assert(close_to(m.mix(0,1000).low,.90f) && close_to(m.mix(0,1000).high,.80f) && m.mix(1,1000).low==0);
     assert(m.mix(0,1200).low>0 && m.mix(0,1231).low==0 && m.mix(0,1231).high==0);}
    // The strongest wins on each motor; it is never the sum.
    {RumbleMixer m;m.play(0,Rumble::pistol,0);m.play(0,Rumble::land_firm,0);
     assert(close_to(m.mix(0,0).low,.50f) && close_to(m.mix(0,0).high,.70f));}
    // A hit on Duke comes through his own gunfire, which returns after it.
    {RumbleMixer m;m.play(0,Rumble::hurt,0,.45f);m.play(0,Rumble::rifle,0);
     assert(close_to(m.mix(0,0).low,.40f));
     assert(close_to(m.mix(0,100).high,std::max(rumble_envelope(Rumble::hurt,100).high*.45f,rumble_envelope(Rumble::rifle,100).high*.40f)));
     assert(close_to(m.mix(0,200).low,rumble_envelope(Rumble::rifle,200).low));}
    // The same event reported twice is one; a cooldown holds a scrape to a tap.
    {RumbleMixer m;m.play(0,Rumble::explosion,0,.4f);m.play(0,Rumble::explosion,20,.8f);
     assert(m.plays[(size_t)Rumble::explosion]==1 && close_to(m.mix(0,20).low,.8f));
     m.play(0,Rumble::bump,1000);for(int t=1060;t<1440;t+=33) m.play(0,Rumble::bump,t);
     assert(m.plays[(size_t)Rumble::bump]==1);m.play(0,Rumble::bump,1460);assert(m.plays[(size_t)Rumble::bump]==2);}
    // A far blast never cuts a near one short.
    {RumbleMixer m;m.play(0,Rumble::explosion,0,1);m.play(0,Rumble::explosion,60,.3f);
     assert(close_to(m.mix(0,60).low,1));}
    // Automatic fire: a pulse per shot, easing in a long burst, back after a pause.
    {RumbleMixer m;double t=0;m.play(0,Rumble::gatling,t);const float first=m.mix(0,t).high;
     for(;t<3000;t+=100) m.play(0,Rumble::gatling,t);
     m.play(0,Rumble::gatling,t);const float late=m.mix(0,t).high;
     assert(late<first*.75f && late>first*.65f);
     m.play(0,Rumble::gatling,t+1000);assert(close_to(m.mix(0,t+1000).high,first));}
    // A bed needs its calls, settles, and gives way to an event.
    {RumbleMixer m;m.bed(0,RumbleBed::flame,0);assert(m.mix(0,1).high>0 && m.mix(0,141).high==0);
     float early=0,late=0;
     for(int t=0;t<12000;t+=16) {m.bed(0,RumbleBed::flame,t);const float h=m.mix(0,t).high;if(t<500) early=std::max(early,h);if(t>11000) late=std::max(late,h);}
     assert(late<early*.6f && late>0);
     m.bed(0,RumbleBed::quake,20000);const float alone=m.mix(0,20000).low;
     m.play(0,Rumble::kick_wall,20000);assert(m.mix(0,20000).low<std::max(alone,.46f));}
    // Stops: everything, or all but what outlives play.
    {RumbleMixer m;m.play(0,Rumble::death,0);m.play(0,Rumble::shotgun,0);m.bed(0,RumbleBed::quake,0);
     m.stop(0,true);assert(close_to(m.mix(0,420).low,rumble_envelope(Rumble::death,420).low));
     m.stop(0);assert(m.mix(0,1).low==0);}
    // A delayed effect waits; more effects than voices never fail.
    {RumbleMixer m;m.play(0,Rumble::slip,0,1,1,500);assert(m.mix(0,499).low==0 && m.mix(0,990).low>.5f);
     for(size_t i=0;i<(size_t)Rumble::count;++i) m.play(0,(Rumble)i,1);
     m.play(9,Rumble::death,0);m.bed(9,RumbleBed::jet_climb,0);m.stop(9);
     assert(m.mix(9,0).low==0 && m.mix(0,2).low>.5f && m.mix(0,1e6).low==0);}
    // The strength setting: 0 is off, a low one is light but felt, 100 is full.
    assert(RumbleMixer::motor(1,0)==0 && RumbleMixer::motor(1,1)==65535 && RumbleMixer::motor(0,1)==0);
    uint16_t last=0;
    for(int p=10;p<=100;p+=10) {const uint16_t v=RumbleMixer::motor(.5f,p/100.f);assert(v>last && v>=(uint16_t)(65535*.08f));last=v;}
    // Hits scale with what they took; blasts with distance.
    assert(rumble_hit_size(100).gain<rumble_hit_size(1000).gain && close_to(rumble_hit_size(9000).gain,1) && rumble_hit_size(1).gain>=.45f);
    assert(rumble_falloff(0)==1 && rumble_falloff(1000)==1 && close_to(rumble_falloff(4500),.5f) && rumble_falloff(8000)==0 && rumble_falloff(1e9)==0);
    std::puts("rumble mixer: ok");
}
