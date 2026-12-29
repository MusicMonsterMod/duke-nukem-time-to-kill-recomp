"""D24W5: when a held direction becomes a climb (src/ttk/auto_climb.h), and what
keeps AUTO CLIMB to its own setting. The game side runs in ttk-controls-test."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
TTK = ROOT / 'src/ttk'
SOURCE = r'''
#include "auto_climb.h"
#include <cassert>
using ttk::AutoClimb;
using Step=AutoClimb::Step;
static Step walking() {Step s;s.active=s.pushed=s.grounded=true;return s;}
static Step standing() {Step s=walking();s.pushed=false;return s;}
// Updates of pushing into one thing until he climbs, 0: never within n.
static unsigned until(AutoClimb& a,const Step& s,int n=60,double x=0,double floor=0,double top=-512) {
    for(int i=1;i<=n;++i) {a.step(s);if(a.contact(x,0,floor,top))return i;}
    return 0;
}
static AutoClimb fresh() {AutoClimb a;for(int i=0;i<20;++i)a.step(standing());return a;}
int main() {
    const unsigned hold=AutoClimb::hold;
    // Pushed on: after the hold, no sooner and at once then.
    {AutoClimb a=fresh();assert(until(a,walking())==hold+1);}
    // A brush shorter than the hold, then somewhere else: nothing, and it starts again.
    {AutoClimb a=fresh();assert(!until(a,walking(),hold));for(unsigned i=0;i<=AutoClimb::gap;++i)a.step(walking());assert(!a.held && !until(a,walking(),hold) && until(a,walking(),1));}
    // A contact may be missing for a few updates.
    {AutoClimb a=fresh();until(a,walking(),3);for(unsigned i=0;i+1<AutoClimb::gap;++i)a.step(walking());assert(a.held && until(a,walking())<=hold);}
    // Sliding along the face, however long.
    {AutoClimb a=fresh();for(int i=0;i<200;++i) {a.step(walking());assert(!a.contact(i*40.0,0,0,-512));}}
    // Riding a lift past a ledge, with the ledge, or a block that moves.
    {AutoClimb a=fresh();for(int i=0;i<200;++i) {a.step(walking());assert(!a.contact(0,0,-8*i,-512));}}
    {AutoClimb a=fresh();for(int i=0;i<200;++i) {a.step(walking());assert(!a.contact(0,0,-8*i,-512-8*i));}}
    {AutoClimb a=fresh();for(int i=0;i<200;++i) {a.step(walking());assert(!a.contact(0,0,0,-512-8*i));}}
    // Held through a menu, a load or a new level, or from before play: only after it was let go.
    {AutoClimb a;assert(!until(a,walking()));a.step(standing());assert(until(a,walking())==hold+1);}
    for(int k=0;k<2;++k) {
        AutoClimb a=fresh();until(a,walking(),3);Step s=walking();(k?s.active:s.stale)=!k;a.step(s);
        assert(!until(a,walking()));a.step(standing());assert(until(a,walking())==hold+1);
    }
    // Let go of a ledge with the direction held: he drops, and does not go up again.
    {AutoClimb a=fresh();Step s=walking();s.grounded=false;s.dropped=true;a.step(s);assert(!until(a,walking()));a.step(standing());assert(until(a,walking()));}
    // Landing, and the end of a climb, wait; so do fire, aiming and a grab.
    {AutoClimb a=fresh();Step s=walking();s.grounded=false;a.step(s);assert(!a.contact(0,0,0,-512) || !a.held);assert(until(a,walking())==AutoClimb::rest_landed);}
    {AutoClimb a=fresh();Step s=walking();s.busy=true;assert(!until(a,s,100));assert(until(a,walking())==AutoClimb::rest_busy);}
    // No direction, no climb.
    {AutoClimb a=fresh();Step s=standing();assert(!until(a,s,100));}
}
'''


class AutoClimb(unittest.TestCase):
    def test_push(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 't.cpp').write_text(SOURCE)
            subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', '-I', str(TTK), str(p / 't.cpp'), '-o', str(p / 't')], check=True)
            subprocess.run([str(p / 't')], check=True)

    def test_only_with_the_setting(self):
        ledge = (TTK / 'high_ledge.inc').read_text()
        self.assertIn('static bool grab_climb() {return stand_setting("DNTTK_GRAB","climb");}', ledge)
        self.assertIn('stand_setting("DNTTK_GRAB","auto") || grab_climb()', ledge)
        text = (TTK / 'auto_climb.inc').read_text()
        update = text.split('static void auto_climb_update() {', 1)[1].split('\n}', 1)[0]
        self.assertLess(update.index('if(!grab_climb())'), update.index('input_snapshot'))
        action = text.split('static void auto_climb_action(', 1)[1].split('\n}', 1)[0]
        self.assertLess(action.index('!grab_climb()'), action.index('auto_climb_probe'))

    def test_the_test_is_the_one_e_uses(self):
        text = (TTK / 'auto_climb.inc').read_text()
        probe = text.split('static bool auto_climb_probe(', 1)[1].split('\n}', 1)[0]
        self.assertIn('original_call(cpu,0x80051cf0', probe)
        self.assertLess(probe.index('PlayerKeep keep'), probe.index('original_call'))
        self.assertLess(probe.index('original_call'), probe.index('keep.restore()'))


if __name__ == '__main__':
    unittest.main()
