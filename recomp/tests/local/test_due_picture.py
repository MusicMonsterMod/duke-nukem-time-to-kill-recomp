"""D24: a due present shows a finished redraw nobody has seen when the newest one is still being drawn."""
import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]

CODE = r'''
#include <assert.h>
#include <stdio.h>
#include "due_picture.h"

/* Presents every `period` ms; the redraw for each is finished `late` ms after its present is due, or every other one in
 * time (`half`), or all in time from present `ends`. Every `live` presents the game's own picture is shown. A wait takes that long, out of a budget that gains 30 ms a second. Returns the repeated pictures; *held:
 * the longest run of them. */
static int run(double period,double late,int half,int live,int ends,int n,int with_rule,int* held,int* caught_up) {
    double shown=-1e9,budget=30;int repeats=0,row=0;*held=0;*caught_up=-1;
    for(int p=0;p<n;++p) {
        const double now=1000+p*period;
        double target[8];int ready[8];
        for(int k=0;k<8;++k) {
            target[k]=now-k*period;
            ready[k]=p>=k && target[k]+((half && (p-k)%2) || p-k>=ends?-1:late)<=now;
        }
        budget+=period*.030;if(budget>30) budget=30;
        if(live && p%live==0) {shown=due_picture_shown_now(now,period);row=0;continue;}
        const int unseen=with_rule?due_picture_unseen(target,ready,8,shown,now,period):-1;
        const int behind=due_picture_stays_behind(unseen,budget);
        double show=-1e9;
        if(behind) show=target[unseen];
        else if(ready[0]) show=target[0];
        else if(budget>=.25) {
            const double w=late<budget?late:budget;budget-=w;
            if(w>=late) show=target[0];
        }
        if(show<shown && unseen>=0) show=target[unseen];
        if(unseen>=0) assert(target[unseen]>shown);                  /* never a step back, after a live one either */
        if(p>=ends && show==target[0] && *caught_up<0) *caught_up=p-ends;
        if(show>shown) {shown=show;row=0;}
        else {++repeats;if(++row>*held) *held=row;}
    }
    return repeats;
}

int main(void) {
    /* The newest finished one that was not shown, before the newest due; none on screen again. */
    const double t[]={100,150,133,117,167};const int all[]={1,1,1,1,1},some[]={1,1,0,1,1};
    assert(due_picture_unseen(t,all,5,100,150,16.7)==2);
    assert(due_picture_unseen(t,some,5,100,150,16.7)==3);
    assert(due_picture_unseen(t,some,5,117,150,16.7)==-1);
    assert(due_picture_unseen(t,all,0,0,150,16.7)==-1);
    /* 60 a second: not one more than two and a half presents before the newest. */
    const double old[]={100,900,950,1000};
    assert(due_picture_unseen(old,all,4,0,1000,16.7)==-1 && due_picture_unseen(old,all,4,0,1000,33.4)==2);
    /* The game's own picture at 150, or a break there: none for a present up to it, the next one again. */
    const double l[]={117,133,150,167,183};
    assert(due_picture_unseen(l,all,5,due_picture_shown_now(150,16.7),167,16.7)==-1);
    assert(due_picture_unseen(l,all,5,due_picture_shown_now(150,16.7),183,16.7)==3);
    assert(!due_picture_stays_behind(-1,0) && due_picture_stays_behind(0,29) && !due_picture_stays_behind(0,30));

    const double rate[]={60,120,144,240};
    for(int half=0;half<2;++half) for(int r=0;r<4;++r) for(double late=.1;late<3;late+=.1) {
        int held,was,up;const int n=(int)(60*rate[r]);                  /* a minute */
        const int repeats=run(1000/rate[r],late,half,0,n,n,1,&held,&up),before=run(1000/rate[r],late,half,0,n,n,0,&was,&up);
        assert(held<=1 && repeats<=60 && repeats<=before);           /* never still; at most one repeat a second */
        if(rate[r]==60 && late>1.95 && late<2.05) assert(before>(half?800:1400));  /* as it was: every other one, or most */
        for(int live=2;live<40;live+=5) {run(1000/rate[r],late,half,live,n,n,1,&held,&up);assert(held<=1);}
        run(1000/rate[r],late,half,0,n/2,n,1,&held,&up);
        assert(up>=0 && up<=1.1*rate[r]);                            /* on time again within about a second of the load */
    }
    puts("ok");
    return 0;
}
'''


class DuePicture(unittest.TestCase):
    def test_rule(self):
        with tempfile.TemporaryDirectory() as t:
            c = pathlib.Path(t, 'due.c')
            c.write_text(CODE)
            exe = pathlib.Path(t, 'due')
            subprocess.run(['cc', '-std=c11', '-Wall', '-Werror', f'-I{ROOT / "src/ttk"}', str(c), '-o', str(exe), '-lm'], check=True)
            self.assertEqual(subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout, 'ok\n')


if __name__ == '__main__':
    unittest.main()
