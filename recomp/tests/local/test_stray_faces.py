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


    def test_vault_join_moves_stay_on_grid_and_meet_the_northern_row(self):
        root = Path(__file__).resolve().parents[2]
        source = r'''
#include "stray_faces.h"
int main() {
    int n=0;
    for(const auto& m:ttk::vault_join_moves) {
        if(!ttk::vertex_move_on_grid(m)) return 1;
        // Only heights move, one 128 step down, on the crown line z 47104,
        // onto the northern row's height there (5760).
        if(m.to_y-m.y!=128 || m.z!=47104 || m.to_y!=5760 || m.x%1024) return 2;
        if(m.room!=7 && m.room!=41) return 3;
        ++n;
    }
    static_assert(ttk::vault_join_level==6);
    static_assert(!ttk::vertex_move_on_grid({7,0,5632,0,5700}) && !ttk::vertex_move_on_grid({7,0,5632,0,5632}));
    return n==3?0:4;
}
'''
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 'test.cpp').write_text(source)
            subprocess.run(['c++', '-std=c++17', '-I', str(root / 'src/ttk'), str(p / 'test.cpp'), '-o', str(p / 'test')], check=True)
            subprocess.run([str(p / 'test')], check=True)


if __name__ == '__main__':
    unittest.main()
