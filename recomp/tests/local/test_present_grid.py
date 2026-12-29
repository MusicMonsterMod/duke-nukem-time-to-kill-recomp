"""D23AG1: the refresh grid a fixed FRAME RATE presents on when it does not divide the display's refresh rate."""
import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]

CODE = r'''
#include <assert.h>
#include <stdlib.h>
#include "present_grid.h"
int main(void) {
    /* Whole fractions (within 2%), the display's own rate and faster ones keep their own placement. */
    const double off[][2]={{180,60},{180,90},{180,180},{240,120},{239.76,120},{239.76,60},{239.76,80},{119.88,60},{59.94,60},{60,120},{0,60},{144,0}};
    for(unsigned i=0;i<sizeof off/sizeof *off;++i) assert(present_grid_share(off[i][0],off[i][1])==0.0);
    const double on[][2]={{180,120},{180,144},{180,165},{239.76,144},{239.76,165},{239.76,180},{144,120},{144,60},{165,120},{165,60},{100,60},{75,60},{239.76,100},{180,40}};
    const uint64_t f=1000000000u;
    for(unsigned i=0;i<sizeof on/sizeof *on;++i) {
        const double host=on[i][0],rate=on[i][1];
        PresentGrid g={5*f,1000,(uint64_t)(f/host),present_grid_share(host,rate)};
        assert(fabs(g.share-rate/host)<1e-12);
        const int least=(int)floor(host/rate);
        uint64_t t=g.blank; int n=0; int64_t last=present_grid_refresh_at(&g,present_grid_next(&g,t));
        t=present_grid_next(&g,t);
        const uint64_t end=t+60*f;
        while(t<end) {
            const uint64_t next=present_grid_next(&g,t);
            /* from anywhere in the shown refresh: the same next slot */
            assert(present_grid_next(&g,t+g.refresh/2-1)==next && present_grid_next(&g,t-g.refresh/2)==next);
            const int64_t r=present_grid_refresh_at(&g,next);
            assert(r-last==least || r-last==least+1);          /* gaps one refresh apart at most */
            assert((next-g.blank)%g.refresh==g.refresh/2);       /* the middle of a refresh */
            last=r;t=next;++n;
        }
        assert(abs(n-(int)(60*rate+0.5))<=1);                   /* the label is the count */
    }
    /* 120 on 180 Hz: one, two, one, two refreshes. */
    PresentGrid g={f,0,(uint64_t)(f/180.0),present_grid_share(180,120)};
    int64_t s[5];uint64_t t=f;for(int i=0;i<5;++i) {t=present_grid_next(&g,t);s[i]=present_grid_refresh_at(&g,t);}
    assert(s[1]-s[0]+s[2]-s[1]==3 && s[3]-s[2]+s[4]-s[3]==3 && s[1]-s[0]!=s[2]-s[1]);
    /* A new blank estimate, a little early or late, keeps every slot's number. */
    for(int d=-1;d<=1;++d) {
        PresentGrid m=g;present_grid_move(&m,g.blank+777*g.refresh+(int64_t)d*(int64_t)(g.refresh/4));
        assert(m.number==777);
        assert(present_grid_refresh_at(&m,present_grid_next(&m,m.blank))==present_grid_refresh_at(&g,present_grid_next(&g,g.blank+777*g.refresh)));
    }
    /* A time before the known blank counts back. */
    assert(present_grid_refresh_at(&g,g.blank-1)==-1 && present_grid_refresh_at(&g,g.blank-g.refresh)==-1 && present_grid_refresh_at(&g,g.blank-g.refresh-1)==-2);
    /* The first estimate starts the numbering. */
    PresentGrid z={0,0,0,0};present_grid_move(&z,f);assert(z.blank==f && z.number==0);
    /* D24W4: a blank measured 40% of a refresh from the estimate. A quarter of the way each time takes many
     * measurements; the first one after the window was away counts whole. The numbering stands both ways. */
    for(int afresh=0;afresh<2;++afresh) {
        PresentGrid b={f,0,(uint64_t)(f/240.0),0};int needed=0;
        for(int i=1;i<=50;++i) {
            const uint64_t end=f+b.refresh*2/5+(uint64_t)i*240*b.refresh;
            present_grid_measured(&b,end,afresh && i==1);
            if(b.blank+b.refresh/50>=end) {needed=i;break;}
        }
        assert(afresh ? needed==1 : needed>=8);
        assert(b.number==(int64_t)needed*240);
    }
    return 0;
}
'''


class PresentGridTest(unittest.TestCase):
    def test_slots(self):
        with tempfile.TemporaryDirectory() as temp:
            path = pathlib.Path(temp)
            (path / 'test.c').write_text(CODE)
            subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-I', str(ROOT / 'psxrecomp/runtime/include'),
                            str(path / 'test.c'), '-lm', '-o', str(path / 'test')], check=True)
            subprocess.run([str(path / 'test')], check=True, capture_output=True)

    def test_pictures_are_planned_at_the_presents(self):
        source = (ROOT / 'src/ttk/frame_replay.cpp').read_text()
        self.assertEqual(source.count('due=psx_mod_present_after(due)'), 2)


if __name__ == '__main__':
    unittest.main()
