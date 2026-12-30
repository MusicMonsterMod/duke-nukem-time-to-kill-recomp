"""D08AK3: the SOURCE play style's ground rule and jump time step
(src/ttk/ground_drive.h), and its gates in the source. Independent of guest
code or an owned disc. The targets are note 710's."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
SOURCE = r'''
#include "ground_drive.h"
#undef NDEBUG
#include <cassert>
#include <initializer_list>
using namespace ttk;
static double len(Vec2 v) {return std::hypot(v.x,v.z);}
static bool near(double a,double b,double e) {return std::abs(a-b)<=e;}
// Ticks and distance until done(v).
template<class F> static int until(Vec2& v,Vec2 dir,double speed,Vec2& moved,F done) {
    moved={0,0};int n=0;
    for(;!done(v) && n<3000;++n) {const Vec2 m=ground_drive(v,dir,speed,1);moved.x+=m.x;moved.z+=m.z;}
    return n;
}
int main() {
    const double run=source_run_speed,walk=source_walk_speed;
    const Vec2 f{0,1},b{0,-1},r{1,0},none{0,0};Vec2 m;
    // From rest: 90 percent in 0.12 s, all of it in 0.14 s, and it stays there.
    Vec2 v{0,0};assert(near(until(v,f,run,m,[&](Vec2 q){return q.z>=0.9*run;})/300.0,0.12,0.01));
    v={0,0};assert(near(until(v,f,run,m,[&](Vec2 q){return q.z>=run-1e-6;})/300.0,0.14,0.01));
    for(int i=0;i<900;++i) {ground_drive(v,f,run,1);assert(near(v.z,run,1e-6));}
    // Let go: a real stop in 0.17 s and about 212 units. The longest wait of the
    // original release is 0.23 s and 743 units, all of it at full speed.
    v={0,run};assert(near(until(v,none,0,m,[](Vec2 q){return len(q)==0;})/300.0,0.17,0.01) && near(m.z,212,12));
    // The opposite key: standing in 0.05 s, full speed back within 0.2 s.
    v={0,run};assert(until(v,b,run,m,[](Vec2 q){return q.z<=0;})<=16 && m.z<70);
    v={0,run};assert(until(v,b,run,m,[&](Vec2 q){return q.z<=-run+1e-6;})<=60);
    // Sideways: a tenth of the old direction is left after 0.23 s; never faster than the run.
    v={0,run};for(int i=0;i<150;++i) {if(i==69)assert(v.z<0.1*run && v.x>0.9*run);ground_drive(v,r,run,1);assert(len(v)<=run*1.0001);}
    assert(near(v.x,run,1) && near(v.z,0,20));
    // Walking: up in 0.11 s, a stop in 0.05 s; a run slows to it and stays.
    v={0,0};assert(until(v,f,walk,m,[&](Vec2 q){return q.z>=walk-1e-6;})<=33);
    assert(until(v,none,0,m,[](Vec2 q){return len(q)==0;})<=15);
    v={0,run};ground_drive(v,f,walk,60);assert(near(v.z,walk,1e-6));
    // The same path however the ticks fall into updates.
    Vec2 a{100,2000},c=a,pa{0,0},pc{0,0};
    for(int i=0;i<6;++i) {const Vec2 q=ground_drive(a,{0.6,0.8},run,10);pa.x+=q.x;pa.z+=q.z;}
    for(int i=0;i<4;++i) {const Vec2 q=ground_drive(c,{0.6,0.8},run,15);pc.x+=q.x;pc.z+=q.z;}
    assert(near(a.x,c.x,1e-9) && near(a.z,c.z,1e-9) && near(pa.x,pc.x,1e-6) && near(pa.z,pc.z,1e-6));
    // No input ever goes over the wish, no matter how the keys change.
    v={0,0};for(int i=0;i<5000;++i) {const Vec2 d=movement(i*0.37,(i/7)%3-1,(i/5)%3-1);const double n=len(d);ground_drive(v,d,n*run,10);assert(len(v)<=run*1.0001);}
    // Along a wall: the wish's share, no more; with no key what is left of the slide.
    const Vec2 slant{0.6,0.8};
    assert(near(ground_wall_speed({0,run},slant,f,run),0.8*run,1e-6) && ground_wall_speed({0,run},slant,b,run)==0);
    assert(ground_wall_speed({2*run,2*run},slant,f,run)<=0.8*run+1e-6 && near(ground_wall_speed({0,1000},slant,none,0),800,1e-6));
    // Held by something: the speed goes too. A step up, rounding or a stand still does not.
    assert(ground_kept({0,98},{0,97})==1 && ground_kept({0,98},{0,49})==1 && ground_kept({1,2},{0,0})==1);
    assert(ground_kept({0,98},{0,0})==0 && ground_kept({0,98},{0,-9})==0 && near(ground_kept({0,98},{0,24.5}),0.25,1e-9));
    // The jump's time: even whole ticks, none lost; an update's second round takes
    // one, and the next gives it back.
    for(double ticks:{12.0,13.2,16.7,14.0}) {
        double carry=0;int sum=0;
        for(int i=0;i<500;++i) {const int n=source_air_ticks(ticks,carry);assert(std::abs(n-ticks)<1.01 && carry>=-1e-6 && carry<1);sum+=n;}
        assert(near(sum+carry,ticks*500,1e-3));
        const double had=carry;int two=source_air_ticks(0,carry);two+=source_air_ticks(ticks,carry);assert(near(two+carry,ticks+had,1e-6));
    }
    // Heights: the original's two jumps at the ends, never above, never below.
    assert(source_jump_height(0)==1076 && source_jump_height(1)==590 && source_jump_height(3)==590 && near(source_jump_height(0.5),833,1e-9));
    assert(source_fall_tempo(1)==1 && near(source_fall_tempo(0),std::sqrt(1.36),1e-9));
    // JUMP WEIGHT SOURCE: Half-Life 2's 600 units, 12.45 of ours each; 0.79 s for a running jump, 1.07 s for a standing one.
    const double g=600*12.45;
    assert(near(source_tempo_full*source_tempo_full,600/325.0,1e-9));
    assert(near(2*std::sqrt(2*source_low/g),0.79,0.01) && near(2*std::sqrt(2*source_high/g),1.07,0.01));
}
'''


def body(text, head):
    return text.split(head, 1)[1].split('\n}', 1)[0]


class SourceGround(unittest.TestCase):
    def test_rule(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 't.cpp').write_text(SOURCE)
            subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', '-I', str(ROOT / 'src/ttk'),
                            str(p / 't.cpp'), '-o', str(p / 't')], check=True)
            subprocess.run([str(p / 't')], check=True)

    def test_gates(self):
        """Unset, any other value, Classic's controls and Vanilla change nothing."""
        s = (ROOT / 'src/ttk/source_move.inc').read_text()
        ground = body(s, 'static bool source_ground_on() {')
        for part in ('ttk_live_env("DNTTK_GROUND")', '"source"', 'input_modernized()', 'independent_camera()'):
            self.assertIn(part, ground)
        self.assertIn('static bool source_weight_on() {return stand_setting("DNTTK_JUMP_WEIGHT","heavy") || source_weight_full();}', s)
        self.assertIn('static bool source_weight_full() {return stand_setting("DNTTK_JUMP_WEIGHT","source");}', s)
        self.assertIn('const bool ready=source_ground_on() &&', body(s, 'static void source_dispatch('))
        self.assertIn('if(!source.gait)return false;', body(s, 'static bool source_handler_step('))
        self.assertIn('!source_moving()', body(s, 'static void source_clip_rate('))
        self.assertIn('if(!source_ground_on() || n<1)return;', body(s, 'static void source_departure('))
        # D08AL: out of a walk of WALK's the jump is as high as out of the original's; a run and a hop go by speed.
        share = body(s, 'static double source_jump_share(')
        self.assertIn('if(!input_running() && !source.landed && speed<=pace*1.02)speed*=source_walk_speed*rate/pace;', share)
        # D08AL3: only the time of the flight is SOURCE's own; steering keeps HEAVY's numbers, so the path is the same.
        for name in ('source_air_accel', 'source_air_floor'):
            line = next(q for q in s.splitlines() if q.startswith(f'static double {name}('))
            self.assertNotIn('full', line)
        self.assertIn('source.over=full?pace/heavy:0;', s)
        # The only writes in the flight hook are behind this flight's own flag.
        air = body(s, 'static void source_air_time(')
        self.assertEqual(air.count('psx_mod_write'), 2)
        self.assertLess(air.index('if(source.tempo) {'), air.index('psx_mod_write'))


if __name__ == '__main__':
    unittest.main()
