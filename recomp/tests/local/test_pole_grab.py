"""D08AH10 for chains, poles and climbing walls: what counts as pushing toward one
(src/ttk/pole_grab.h), and that only GRAB AUTO and AUTO CLIMB look for them. The
game side runs in ttk-controls-test."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
TTK = ROOT / 'src/ttk'
SOURCE = r'''
#include "pole_grab.h"
#include <cassert>
#include <cmath>
using namespace ttk;
static constexpr double deg=0.017453292519943295;
static double angle(double a,double b) {return std::abs(std::remainder(a-b,360*deg));}
// Duke far from the axis, which lies straight ahead (+z) turned by at; the push turned by off from it.
static PoleAim pole(double far,double off,double at=0,double yaw=0,bool other=false) {
    return pole_aim(far*std::sin(at),far*std::cos(at),std::sin(at+off),std::cos(at+off),69,yaw,other);
}
int main() {
    // Straight at it: the distance is to its surface, the heading at the axis.
    {const PoleAim a=pole(569,0);assert(a.ok && std::abs(a.dist-500)<1e-6 && std::abs(a.x)<1e-9 && a.z>0.999);}
    // Its line passes the pole by more than its half width and 120: flying past. The same angle from close is at it.
    assert(pole(600,18*deg).ok && !pole(600,19*deg).ok && !pole(1000,12*deg).ok && pole(300,38*deg).ok);
    // Never more than 45 degrees off, from however close, and never away from it.
    assert(pole(200,45*deg).ok && !pole(200,46*deg).ok && !pole(200,180*deg).ok && !pole(600,90*deg).ok);
    assert(!pole(90,0).ok);                                 // in it
    // From all round, however the box is turned: the heading is within 45 degrees of a face with room for the
    // game's 4096 steps, meets the pole (69 to each side) from where he is caught, and other gives the second face.
    for(int yaw=0;yaw<360;yaw+=15)for(int k=0;k<3600;++k) {
        const double at=k*0.1*deg;double got[2];
        for(int o=0;o<2;++o) {
            const PoleAim a=pole(569,0,at,yaw*deg,o);assert(a.ok);
            const double h=std::atan2(a.x,a.z);got[o]=h;
            assert(angle(h,at)<3.1*deg && 569*std::sin(angle(h,at))<60);
            double best=9;for(int f=0;f<4;++f)best=std::min(best,angle(h,(yaw+90*f)*deg));
            const double corner=45-std::abs(std::remainder(k*0.1-yaw,90.0));
            if(!o)assert(best<44.95*deg);
            if(corner>2.1)assert(o==0 || got[0]==got[1]);
            if(corner<1.9 && o)assert(angle(got[0],got[1])>5.8*deg);
        }
    }
    // A wall 1024 wide straight ahead.
    auto wall=[](double x,double z,double off) {return wall_aim(-x,-z,std::sin(off),std::cos(off),0,1,512);};
    {const WallAim a=wall(0,-500,0);assert(a.ok && a.dist==500 && a.side==0);}
    assert(wall(0,-500,44*deg).ok && !wall(0,-500,46*deg).ok && !wall(0,-500,180*deg).ok && !wall(0,20,0).ok);
    assert(wall(600,-500,0).ok && !wall(700,-500,0).ok && wall(700,-500,-30*deg).ok);
    // Beside its edge: he moves across, 60 inside it.
    {const WallAim a=wall(600,-500,0);assert(std::abs(a.side+148)<1e-6);}
    {const WallAim a=wall(-600,-500,0);assert(std::abs(a.side-148)<1e-6);}
}
'''


class PoleGrab(unittest.TestCase):
    def test_aim(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 't.cpp').write_text(SOURCE)
            subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', '-I', str(TTK), str(p / 't.cpp'), '-o', str(p / 't')], check=True)
            subprocess.run([str(p / 't')], check=True)

    def test_only_with_grab_automatic(self):
        air = (TTK / 'air_grab.inc').read_text()
        look = air[air.index('static void air_grab_look'):]
        self.assertIn('const bool push=by_itself && pushed && !f.held[fire] && !f.held[crouch],may=push && !grab_left;', look)
        self.assertRegex(look, r'if\(may \|\| leap\) \{\s+const bool seen=grab_column\(')


    def test_the_one_let_go_of_is_left_alone(self):
        text = (TTK / 'pole_grab.inc').read_text()
        self.assertIn('const uint32_t left=grab_left_object;', text)
        self.assertIn('if(aim.ok && object==left) {out.left=aim.dist;continue;}', text)
        self.assertIn('climb_wall_object(flags) && object!=left', text)


if __name__ == '__main__':
    unittest.main()
