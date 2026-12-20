// D22J: a freed sound node never keeps a live state (Modernized).
//
// The sound system keeps its sound nodes in one pool (*0x800c39bc,
// *0x800c39c0 nodes of 0x78 bytes): the playing ones on a doubly linked list
// (0x800da5b8, +0 next, +4 previous), the free ones on a singly linked list
// (0x800da5b0). +8 is the node's state; the free (0x800685ec) clears it to 0,
// and a stop by handle (0x8006af44) stops only a node whose state is not 0.
//
// The original has a stray write: the sound update's per-node step
// (0x80069acc, called from the update loop 0x8006a85c) runs a fading sound's
// fade (0x80068d84), which frees the node when the fade ends (0x80068f9c,
// 0x80068fb4), and then writes the state it read on entry back to the node
// (0x80069b68: sh flags & 0xcfff, 8(node)). The freed node sits on the free
// list looking live. Whoever still holds a handle to it and stops it frees it
// a second time: 0x8009ba6c unlinks it again through its stale previous link,
// which joins the playing list to the free list, and the free list's head
// links to itself. From then on the update walks free nodes as playing
// sounds and no new sound gets a voice: the music plays on and every sound
// effect is gone until the level is loaded again.
//
// THE REAPER (level 27) holds its arena loop's handle (0x800cbfb4, the level
// code's state changes at 0x800cb0e8-) and stops it before playing the next
// loop. When Duke dies the loop fades out and ends; with our death scene
// (D42) the boss's state changes on while Duke lies there, so its stop met
// the freed node (MEASURED: the free list's head 0x11000 at state 0x8103
// right after the death, then the double free at the boss's next play
// 0x8006b270, ra 0x800cb1c0).
//
// The repair: at every frame's flip (0x8001fcbc, which the main loop calls
// right after the sound update, 0x80023524), every node on the free list
// gets the free state (0) again, as 0x800685ec left it. Nothing reads a free
// node's state but a stale stop, which now finds it stopped. Vanilla keeps
// the original's behavior.
// Developer DNTTK_SOUND_LIST_CHECK=1: at each flip, before the repair, the
// two lists must share the pool (every node on exactly one, no playing node
// free); the first time they do not, both lists are printed once.
static uint64_t sound_nodes_repaired=0;
static bool sound_nodes_checked_bad=false;
static void sound_nodes_check(uint32_t base,uint32_t count) {
    static const bool on=[]{const char* v=std::getenv("DNTTK_SOUND_LIST_CHECK");return v && !std::strcmp(v,"1");}();
    if(!on || sound_nodes_checked_bad) return;
    uint8_t seen[256]={};bool ok=true;unsigned total=0;
    for(int pass=0;pass<2;++pass) {
        std::string text;
        for(int list=0;list<2;++list) {
            uint32_t node=psx_mod_read_word(list?0x800da5b0u:0x800da5b8u);
            for(unsigned n=0;node && n<count+2;++n) {
                const bool fits=node>=base && node<base+0x78u*count && (node-base)%0x78u==0;
                if(pass) {char t[64];std::snprintf(t,sizeof t," %s%08x(id %x state %04x)",n?"":list?"| free ":"",node,fits?psx_mod_read_word(node+0x5c):0,fits?psx_mod_read_half(node+8):0);text+=t;}
                if(!fits) {ok=false;break;}
                const unsigned i=(node-base)/0x78u;
                if(!pass && seen[i]++) {ok=false;break;}
                if(!pass) ++total;
                if(!list && !psx_mod_read_half(node+8)) ok=false;
                node=psx_mod_read_word(node);
            }
        }
        if(!pass && ok && total==count) return;
        if(pass) {sound_nodes_checked_bad=true;std::fprintf(stderr,"[TTK sound nodes] the sound lists are broken (level %u):%s\n",psx_mod_read_word(0x800be570u),text.c_str());}
    }
}
static void sound_nodes_flip() {
    if(!input_modernized() || psx_mod_read_word(0x800c39b4)==0) return;
    const uint32_t base=psx_mod_read_word(0x800c39bc),count=psx_mod_read_word(0x800c39c0);
    if(base<0x80010000u || count==0 || count>256 || base+0x78u*count>0x80200000u) return;
    sound_nodes_check(base,count);
    uint32_t node=psx_mod_read_word(0x800da5b0);
    for(uint32_t n=0;node && n<count;++n) {
        if(node<base || node>=base+0x78u*count || (node-base)%0x78u) return;   // not a pool node: leave the list alone
        if(const uint16_t state=psx_mod_read_half(node+8)) {
            psx_mod_write_half(node+8,0);
            if(!sound_nodes_repaired++)
                std::fprintf(stderr,"[TTK sound nodes] a freed sound node kept its state (id %x, state %04x): cleared (D22J)\n",
                             psx_mod_read_word(node+0x5c),state);
        }
        const uint32_t next=psx_mod_read_word(node);
        if(next==node) return;
        node=next;
    }
}
