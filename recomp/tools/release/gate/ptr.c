/* Lets gdb look at the stacks of a frozen game (freeze.py): preloaded into it. */
#include <sys/prctl.h>
__attribute__((constructor)) static void a(void){prctl(PR_SET_PTRACER,PR_SET_PTRACER_ANY,0,0,0);}
