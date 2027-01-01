"""D17BS: the stray fin's shape rule; D17BV: the vault seam's corner moves
(stray_faces.h). No guest code or disc."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class StrayFinShape(unittest.TestCase):
    def test_fin_matches_in_any_corner_order_and_near_misses_do_not(self):
        root = Path(__file__).resolve().parents[2]
        source = r'''
#include "stray_faces.h"
#include <algorithm>
#include <cassert>
#include <cstring>
using ttk::stray_fin_shape;
static bool shape(const uint8_t (&c)[3][3]) {uint8_t b[3][3];std::memcpy(b,c,sizeof b);return stray_fin_shape(b);}
int main() {
    // LEVEL 6 room 3 (origin -28672, -2048, 3072): corners 47, 34, 32 as
    // grid bytes: (-21504, 10240, 9216), (-22528, 10240, 9216), (-22528, 8192, 9216).
    uint8_t fin[3][3]={{7,96,6},{6,96,6},{6,80,6}};
    int order[3]={0,1,2};
    do {
        uint8_t b[3][3];
        for(int k=0;k<3;++k) std::memcpy(b[k],fin[order[k]],3);
        assert(stray_fin_shape(b));
    } while(std::next_permutation(order,order+3));
    // Mirrored across the wall (one cell the other way) is the same shape.
    {const uint8_t b[3][3]={{5,96,6},{6,96,6},{6,80,6}};assert(shape(b));}
    // Near misses: corners in two z planes, off corner two cells out, wall
    // one cell tall, off corner at the upper height, a floor triangle.
    {const uint8_t b[3][3]={{7,96,7},{6,96,6},{6,80,6}};assert(!shape(b));}
    {const uint8_t b[3][3]={{8,96,6},{6,96,6},{6,80,6}};assert(!shape(b));}
    {const uint8_t b[3][3]={{7,96,6},{6,96,6},{6,88,6}};assert(!shape(b));}
    {const uint8_t b[3][3]={{7,80,6},{6,96,6},{6,80,6}};assert(!shape(b));}
    {const uint8_t b[3][3]={{7,96,6},{6,96,6},{6,96,7}};assert(!shape(b));}
    static_assert(ttk::stray_fin_texture==415 && ttk::stray_fin_level==6);
}
'''
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 'test.cpp').write_text(source)
            subprocess.run(['c++', '-std=c++17', '-I', str(root / 'src/ttk'), str(p / 'test.cpp'), '-o', str(p / 'test')], check=True)
            subprocess.run([str(p / 'test')], check=True)


    def test_vault_join_moves_stay_on_grid_and_meet_their_neighbors(self):
        root = Path(__file__).resolve().parents[2]
        source = r'''
#include "stray_faces.h"
int main() {
    int vault=0,lintel=0,pillars=0;
    for(const auto& m:ttk::vault_join_moves) {
        if(!ttk::vertex_move_on_grid(m) || m.x%1024 || m.z%1024) return 1;
        if(m.level==6) {
            // D17BV: one 128 step down, on the crown line z 47104, onto the
            // northern row's height there (5760).
            if(m.to_y-m.y!=128 || m.z!=47104 || m.to_y!=5760) return 2;
            if(m.room!=7 && m.room!=41) return 3;
            ++vault;
        } else if(m.level==21) {
            // D17BU: the passage ceilings' front edges (x +-10240) two steps up,
            // onto the wall's lower edge (-2048), over the passage's two cells.
            if(m.room!=0 || (m.x!=10240 && m.x!=-10240) || m.y!=-1792 || m.to_y!=-2048) return 4;
            if(m.z<-6144 || m.z>-4096) return 5;
            ++lintel;
        } else if(m.level==26) {
            // D17CR: the gate pillars' upper boxes one step down onto their ledge.
            if(m.y!=-4224 || m.to_y!=-4096 || m.x<8192 || m.x>12288) return 8;
            if(m.room==3?m.z!=-2048 && m.z!=-1024:m.room!=8 || (m.z!=-29696 && m.z!=-28672)) return 9;
            ++pillars;
        } else return 6;
    }
    static_assert(ttk::vault_join_level(6) && ttk::vault_join_level(21) && ttk::vault_join_level(26) && !ttk::vault_join_level(5));
    static_assert(!ttk::vertex_move_on_grid({6,7,0,5632,0,5700}) && !ttk::vertex_move_on_grid({6,7,0,5632,0,5632}));
    static_assert(ttk::vault_join_most>=8);
    return vault==3 && lintel==6 && pillars==16?0:7;
}
'''
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 'test.cpp').write_text(source)
            subprocess.run(['c++', '-std=c++17', '-I', str(root / 'src/ttk'), str(p / 'test.cpp'), '-o', str(p / 'test')], check=True)
            subprocess.run([str(p / 'test')], check=True)

    def test_two_sided_box_is_on_the_grid(self):
        """D17CI: MOLOCH's dais box (stray_faces.h) lies on the level grid."""
        root = Path(__file__).resolve().parents[2]
        source = r'''
#include "stray_faces.h"
int main() {
    int n=0;
    for(const auto& b:ttk::two_sided_boxes) {
        if(b.x0%1024 || b.x1%1024 || b.z0%1024 || b.z1%1024 || b.y0%128 || b.y1%128) return 1;
        if(b.x0>=b.x1 || b.y0>=b.y1 || b.z0>=b.z1) return 2;
        if(b.level==29) {
            if(b.room!=6) return 3;
            ++n;
        }
    }
    return n==1?0:6;
}
'''
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 'test.cpp').write_text(source)
            subprocess.run(['c++', '-std=c++17', '-I', str(root / 'src/ttk'), str(p / 'test.cpp'), '-o', str(p / 'test')], check=True)
            subprocess.run([str(p / 'test')], check=True)


if __name__ == '__main__':
    unittest.main()
