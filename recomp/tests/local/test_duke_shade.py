"""D41AF: Duke's drawn light (src/ttk/duke_shade.h) on a synthetic level: a
row of lit floors, a deep shaft with a black floor, and a walled-off cell."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = r'''
#include "duke_shade.h"
#include <cstdio>
#include <vector>
#define CHECK(x) do{if(!(x)){std::printf("line %d: %s\n",__LINE__,#x);return 1;}}while(0)
using namespace ttk;
// One layer a cell, 8 x 8 cells from (0, 0), heights in 128 steps up from 4096.
struct Mem {
    uint8_t e[8][8][7]{};
    uint8_t u8(uint32_t a) const {
        if(a>=0x1000) {const uint32_t i=a-0x1000;return e[i/56%8][i%56/7][i%7];}
        const uint32_t i=(a-0x100)%16;return uint8_t(i/2);   // {Z cell, entry}: the same number
    }
    int16_t s16(uint32_t) const {return 0;}
    int32_t s32(uint32_t a) const {
        static const int32_t h[11]={0,0,0,0,8192,4096,8192,0,0,0,0};return a/4<11?h[a/4]:0;
    }
    bool column(int k,uint32_t* c,int* n,uint32_t* en) const {
        *n=k<8?8:0;*c=0x100+16*k;*en=0x1000+56*k;return true;
    }
    void set(int x,int z,int floor,int ceiling,int light) {
        uint8_t* p=e[x][z];p[0]=uint8_t((4096-floor)/128);p[2]=uint8_t((4096-ceiling)/128);p[5]=uint8_t(light);p[6]=1;
    }
};
int main() {
    Mem m;
    for(int x=0;x<8;++x) for(int z=0;z<8;++z) m.set(x,z,1024,0,20*x);
    m.set(6,4,4096,0,0);          // the shaft: black, 3072 under the floor
    m.set(2,6,1024,1024,200);     // solid (no space): bright, never counted
    colview::Collision<Mem> c(m,0);CHECK(c.sane());
    auto at=[&](int x,int y,int z) {const int32_t p[3]={x,y,z};return duke_shade::floors(c,p);};
    const int stand=1024-512;
    // A cell's center keeps its own value; the edge is halfway, from both sides.
    CHECK(std::fabs(at(2*1024+512,stand,2*1024+512).light-40)<1e-9);
    CHECK(std::fabs(at(3*1024-1,stand,2*1024+512).light-50)<0.1);
    CHECK(std::fabs(at(3*1024,stand,2*1024+512).light-50)<0.1);
    CHECK(at(2*1024+512,stand,2*1024+512).trust==1);
    // A bright cell without space beside him adds nothing.
    CHECK(at(2*1024+512,stand,6*1024-1).light<41);
    // High over the black floor, only the paint counts; on it, only the floor.
    duke_shade::Paint paint;
    const int32_t p[3]={6*1024+512,700,4*1024+512},v[3]={6*1024,700,4*1024};
    paint.add(p,v,0x102040);
    const auto high=at(p[0],1100,p[2]),low=at(p[0],4096-512,p[2]);
    CHECK(high.trust==0);CHECK(std::fabs(duke_shade::target(high,paint,0)-0x40)<1e-9);
    CHECK(low.trust==1 && low.light==0);CHECK(duke_shade::target(low,paint,0)==0);
    CHECK(duke_shade::target(high,duke_shade::Paint{},77)==77);
    // No jump anywhere on the way down.
    double was=duke_shade::target(at(p[0],1100,p[2]),paint,0);
    for(int y=1100;y<=4096-512;y+=16) {const double t=duke_shade::target(at(p[0],y,p[2]),paint,0);CHECK(std::fabs(t-was)<3);was=t;}
    // The ladder in the shaft: its top is lit as the floors beside it, a story
    // down it is dark, and the light only falls on the way.
    double head=-1;
    CHECK(duke_shade::ladder_top_light(c,p[0],p[2],1024,head));CHECK(head>=100 && head<=140);
    CHECK(duke_shade::ladder_light(0,head,0)==head);CHECK(duke_shade::ladder_light(0,head,1024)==0);
    for(int y=0;y<1024;y+=64) CHECK(duke_shade::ladder_light(0,head,y+64)<=duke_shade::ladder_light(0,head,y));
    CHECK(!duke_shade::ladder_top_light(c,p[0],p[2],-2000,head));   // it leads to no floor
    // Over time: the first tick is there at once, then it eases.
    duke_shade::Shown s;const int32_t q[3]={0,0,0},far[3]={9000,0,0};
    s.tick(q,40,0,0,false);CHECK(s.value()==40);
    s.tick(q,100,0,0,false);CHECK(s.value()==52);
    for(int i=0;i<40;++i) s.tick(q,100,0,0,false);
    CHECK(s.value()==100);
    // The game halving its byte toward a cell is no flash; a write is, and fades.
    int n=0;for(int i=0;i<10;++i) {n=(n+128)>>1;s.tick(q,100,n,128,false);CHECK(s.value()==100);}
    s.tick(q,100,255,128,false);CHECK(s.value()>200);
    n=255;for(int i=0;i<10;++i) {n=(n+128)>>1;s.tick(q,100,n,128,false);}
    CHECK(s.value()==100);
    s.tick(q,100,3,128,true);CHECK(s.value()==3);          // held by the game: as is
    s.tick(far,90,3,128,false);CHECK(s.value()==90);       // moved by a load or a teleport: at once
    return 0;
}
'''


class DukeShade(unittest.TestCase):
    def test_shade(self):
        with tempfile.TemporaryDirectory() as t:
            src, exe = Path(t) / 'shade.cpp', Path(t) / 'shade'
            src.write_text(SOURCE)
            subprocess.run(['c++', '-std=c++20', '-Wall', '-I', str(ROOT / 'src/ttk'), str(src), '-o', str(exe)], check=True)
            r = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stdout)


if __name__ == '__main__':
    unittest.main()
