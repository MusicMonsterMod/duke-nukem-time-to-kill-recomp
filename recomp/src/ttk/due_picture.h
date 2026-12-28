// The redraw a due present shows when they finish late (D24). The presenter
// used to look at the newest due one only: once the render thread finished
// each a little late and the wait budget was used up, every present found the
// newest one unfinished and repeated the screen, while finished redraws nobody
// had seen lay behind it. The picture stood still until redraw-only gave up
// (250 ms, about 17 presents at 60). Now an unseen finished one is shown, and
// the presents stay one behind until there is time to wait again: one refresh
// late, moving evenly.
// Pure functions, tested by tests/local/test_due_picture.py.
#pragma once

// The newest finished redraw between what is on screen and the newest due, or
// -1. Times in ms: each redraw's present, theirs, and the time between two.
// None far behind the newest: those are left over from before a break.
static inline int due_picture_unseen(const double* target,const int* ready,int n,double shown,double newest,double period) {
    int best=-1;
    for(int i=0;i<n;++i)
        if(ready[i] && target[i]>shown+period*.1 && target[i]<newest && target[i]>=newest-period*2.5 && (best<0 || target[i]>target[best])) best=i;
    return best;
}
// What is on screen after the game's own picture, or a break in the presents
// (a load, a movie, a new rate, a computer that slept): newer than every redraw
// made for a present up to now.
static inline double due_picture_shown_now(double now,double period) {return now+period*.25;}
// Show the unseen one before the newest rather than the newest, even when that
// is ready? Until the wait budget (30 ms a second) is full again. Often the
// first of a game step's two redraws is late and the second is not: going to
// the newest whenever it was ready repeated every other picture, since each
// change back to late repeats one.
static inline int due_picture_stays_behind(int unseen,double budget_ms) {return unseen>=0 && budget_ms<30.0;}
