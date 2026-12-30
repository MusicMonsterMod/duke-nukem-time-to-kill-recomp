"""D08AM: JUMP MOMENTUM KEEP's rule (src/ttk/jump_momentum.h) and its gate in
the source. Independent of guest code or an owned disc."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
SOURCE = r'''
#include "jump_momentum.h"
#undef NDEBUG
#include <cassert>
#include <initializer_list>
using namespace ttk;
static double len(Vec2 v) {return std::hypot(v.x,v.z);}
static bool near(double a,double b,double e) {return std::fabs(a-b)<=e;}
static bool same(Vec2 a,Vec2 b) {return near(a.x,b.x,1e-6) && near(a.z,b.z,1e-6);}
int main() {
    const double cap=10438,accel=2700;
    // Which pushes: a side alone, with some room for a stick.
    assert(momentum_side(1,0) && momentum_side(-1,0) && momentum_side(-0.95,0.3));
    assert(!momentum_side(0,1) && !momentum_side(0,0) && !momentum_side(1,1) && momentum_side(0.87,0.5) && !momentum_side(-0.707,0.707) && !momentum_side(0.87,-0.5) && !momentum_side(0.1,0));
    for(double yaw:{0.0,0.7,2.9,-1.6}) for(double side:{-1.0,1.0}) {
        const Vec2 f=movement(yaw,0,1),r=movement(yaw,side,0);
        auto ahead=[&](Vec2 v){return v.x*f.x+v.z*f.z;};auto across=[&](Vec2 v){return v.x*r.x+v.z*r.z;};
        const Vec2 run{f.x*cap,f.z*cap};
        // Forward let go: the same flight as forward and the side held, at the same speed.
        Vec2 v=run;
        for(int i=0;i<40;++i) {const double was=ahead(v);v=momentum_steer(v,yaw,side,0,cap,accel,cap);assert(len(v)<=cap+1e-6 && len(v)>0.999*cap && ahead(v)<=was+1e-6);}
        assert(near(ahead(v),cap*momentum_lean_share,1) && near(across(v),cap*momentum_lean_share,1));
        // The other side: over, and forward again on the way; never past the speed he had.
        for(int i=0;i<40;++i) {v=momentum_steer(v,yaw,-side,0,cap,accel,cap);assert(len(v)<=cap+1e-6 && ahead(v)>=cap*momentum_lean_share-1);}
        assert(near(across(v),-cap*momentum_lean_share,1));
        // From a stand it is the side and nothing else, up to the full speed; from side to side makes no way forward.
        v={0,0};for(int i=0;i<40;++i)v=momentum_steer(v,yaw,side,0,cap,accel,0);
        assert(near(across(v),cap,1) && near(ahead(v),0,1e-6));
        for(int i=0;i<400;++i)v=momentum_steer(v,yaw,(i/9)%2?side:-side,0,cap,accel,cap);
        assert(near(ahead(v),0,1e-6));
        // Backward motion is kept the same way.
        v={-run.x,-run.z};for(int i=0;i<40;++i)v=momentum_steer(v,yaw,side,0,cap,accel,cap);
        assert(near(ahead(v),-cap*momentum_lean_share,1));
        // A slow flight gains to the side and nothing forward.
        v={f.x*2000,f.z*2000};for(int i=0;i<40;++i)v=momentum_steer(v,yaw,side,0,cap,accel,2000);
        assert(ahead(v)<=2000+1e-6 && len(v)<=cap+1e-6);
        // Half a push is half the way over.
        v=run;for(int i=0;i<40;++i)v=momentum_steer(v,yaw,side*0.5,0,cap,accel,cap);
        assert(near(across(v),cap*momentum_lean_share*0.5,1) && near(len(v),cap,1));
        // The standing jump's push: today's from rest, forward kept, never more than all of it.
        assert(same(momentum_wish({0,0},yaw,side,0,5000),movement(yaw,side,0)));
        assert(same(momentum_wish(run,yaw,side,0,5000),movement(yaw,side,1)));
        for(double s:{0.0,900.0,2500.0,9000.0})assert(len(momentum_wish({f.x*s,f.z*s},yaw,side,0,5000))<=1+1e-9);
        // Stopped by a wall he presses on the way he was going; a push back off it is no bounce.
        const Vec2 on=momentum_toward({-f.x*128,-f.z*128},run,run,cap,accel);
        assert(near(across(on),0,1) && ahead(on)>accel-200 && same(momentum_toward(run,run,{r.x*cap,r.z*cap},cap,accel),{r.x*cap,r.z*cap}));
        assert(!momentum_bounced({-f.x*128,-f.z*128},run) && momentum_bounced({-f.x*5000,-f.z*5000},run) && !momentum_bounced({r.x*5000,r.z*5000},run));
        assert(same(momentum_kept({0,0},{f.x*7000-r.x*5000,f.z*7000-r.z*5000},yaw,side),{f.x*7000,f.z*7000}));
        // Where the ledge search looks: the keys' side from rest, the lean of a flight that leans.
        assert(same(momentum_heading({0,0},yaw,side,0,1024),movement(yaw,side,0)));
        const Vec2 lean=momentum_heading({f.x*7000+r.x*7000,f.z*7000+r.z*7000},yaw,side,0,1024),both=movement(yaw,side,1);
        assert(same(lean,both));
        // A stick from straight sideways up to the diagonal: never less way forward than sideways alone,
        // and from a stand as much forward as it is pushed.
        for(double deg:{0.0,5.0,15.0,21.0,25.0,35.0,43.0}) {
            const double x=std::cos(deg*0.017453292519943)*side,y=std::sin(deg*0.017453292519943);
            v=run;double way=0;for(int i=0;i<23;++i) {v=momentum_steer(v,yaw,x,y,cap,accel,cap);way+=ahead(v);assert(len(v)<=cap+1e-6);}
            assert(way>=23*cap*momentum_lean_share-1 && near(across(v),cap*momentum_lean_share,cap*0.02));
            v={0,0};for(int i=0;i<40;++i)v=momentum_steer(v,yaw,x,y,cap,accel,0);
            assert(near(ahead(v),cap*y,cap*0.02));
            assert(near(len(momentum_wish({0,0},yaw,x,y,5000)),1,1e-6));
        }
    }
    return 0;
}
'''


class JumpMomentum(unittest.TestCase):
    def test_rule(self):
        with tempfile.TemporaryDirectory() as d:
            src, exe = Path(d)/'t.cpp', Path(d)/'t'
            src.write_text(SOURCE)
            subprocess.run(['c++', '-std=c++20', '-O1', '-Wall', '-Wextra', '-Werror', '-I', str(ROOT/'src/ttk'), str(src), '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

    def test_only_with_the_setting(self):
        s = {n: (ROOT/'src/ttk'/n).read_text() for n in ('jump_momentum.inc', 'manual_jump.inc', 'standing_jump.inc', 'air_grab.inc', 'high_ledge.inc', 'source_move.inc')}
        self.assertIn('static bool momentum_keep() {return stand_setting("DNTTK_JUMP_MOMENTUM","keep");}', s['jump_momentum.inc'])
        self.assertIn('return momentum_side(f.move_x,f.move_y) && momentum_keep();', s['jump_momentum.inc'])
        for name, use in (('jump_momentum.inc', 'if(!momentum_keep())return air_steer(v,wish,cap,accel);'), ('standing_jump.inc', 'momentum_steers(f)?momentum_wish('),
                          ('high_ledge.inc', 'momentum_steers(f)?takeoff_intent:'), ('source_move.inc', 'if(momentum_steers(f) && pace>0.5*run)')):
            self.assertIn(use, s[name], name)


if __name__ == '__main__':
    unittest.main()
