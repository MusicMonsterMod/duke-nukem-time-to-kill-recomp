"""D08AH2: the shared air control step (src/ttk/air_drive.h), and the jetpack
fall's gates in the source. Independent of guest code or an owned disc."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
SOURCE = r'''
#include "air_drive.h"
#include <cassert>
using namespace ttk;
static double len(Vec2 v) {return std::hypot(v.x,v.z);}
int main() {
    const double pace=9520,t90=0.37;
    // 90 percent of the gap in t90, at any frame rate, from rest and turning.
    for(int rate: {15,30,60,180}) {
        const int steps=int(std::lround(1000.0*t90/1000*rate*100))/100;
        Vec2 v{0,0},b{0,-pace};
        for(int i=0;i<steps;++i) {v=air_drive(v,{0,1},pace,t90,t90/steps,true);b=air_drive(b,{0,1},pace,t90,t90/steps,true);}
        assert(std::abs(v.z/pace-0.9)<0.002 && v.x==0);
        assert(std::abs((b.z+pace)/(2*pace)-0.9)<0.002);
        // No key: the same rate down, or kept without the brake.
        Vec2 s{3000,-4000},k=s;
        for(int i=0;i<steps;++i) {s=air_drive(s,{0,0},pace,t90,t90/steps,true);k=air_drive(k,{0,0},pace,t90,t90/steps,false);}
        assert(std::abs(len(s)/5000-0.1)<0.002 && k.x==3000 && k.z==-4000);
    }
    // One step equals two half steps.
    Vec2 one=air_drive({100,200},{0.6,0.8},pace,t90,0.05,true);
    Vec2 two=air_drive(air_drive({100,200},{0.6,0.8},pace,t90,0.025,true),{0.6,0.8},pace,t90,0.025,true);
    assert(std::abs(one.x-two.x)<1e-6 && std::abs(one.z-two.z)<1e-6);
    // Never above the pace from inside it, whatever the keys do.
    Vec2 v{0,0};
    for(int i=0;i<2000;++i) {v=air_drive(v,movement(i*0.37,(i/7)%3-1,(i/5)%3-1),pace,t90,1/30.0,true);assert(len(v)<=pace+1e-6);}
    // Walk pace from a run slows down to it; steering at pace changes nothing.
    Vec2 w{0,pace};for(int i=0;i<200;++i)w=air_drive(w,{0,1},2030,t90,1/30.0,true);
    assert(std::abs(w.z-2030)<1e-3);
    // Degenerate steps.
    Vec2 z=air_drive({5,6},{1,0},pace,t90,0,true);assert(z.x==5 && z.z==6);
    z=air_drive({5,6},{1,0},pace,t90,-1,true);assert(z.x==5 && z.z==6);
    z=air_drive({5,6},{1,0},pace,0,0.01,true);assert(z.x==pace && z.z==0);
}
'''


class AirDrive(unittest.TestCase):
    def test_step(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 't.cpp').write_text(SOURCE)
            subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', '-I', str(ROOT / 'src/ttk'),
                            str(p / 't.cpp'), '-o', str(p / 't')], check=True)
            subprocess.run([str(p / 't')], check=True)

    def test_jetpack_fall_gates(self):
        """Unset, any other value, Classic and Vanilla keep the straight drop."""
        c = (ROOT / 'src/ttk/modern_controls.cpp').read_text()
        gate = c.split('static bool jet_fall_steer() {', 1)[1].split('}', 1)[0]
        for part in ('ttk_live_env("DNTTK_JETPACK_FALL")', '"steer"', 'input_modernized()', '!jetpack_classic()'):
            self.assertIn(part, gate)
        steered = c.split('static bool jet_fall_steered() {', 1)[1].split('}', 1)[0]
        for part in ('jet_fall_grace', '==108', '==9', 'jet_fall_steer()'):
            self.assertIn(part, steered)
        j = (ROOT / 'src/ttk/jetpack.inc').read_text()
        self.assertIn('const Vec2 carry=jet_fall_steer() ? jet_carry_read() : Vec2{0,0};', j)
        self.assertIn('Vec2 carry{0,0};\n    if(mode==9 && jet_fall_steer()) {', j)
        # Never an owned run-off: that would allow a jump in mid-air (terrain.inc).
        drive = j.split('static bool jet_fall_drive(', 1)[1].split('\n}', 1)[0]
        self.assertNotIn('short_fall', drive)
        self.assertNotIn('0x1f8,', drive.replace('read_word(player+0x1f8)', ''))


if __name__ == '__main__':
    unittest.main()
