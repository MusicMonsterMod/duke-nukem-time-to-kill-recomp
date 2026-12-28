// D08A6 selected gadget on the HUD (approved design A, Modernized only). The
// gadget chosen with [ / ] (the one Enter / U uses) always has a box at the
// original item slot, the place the status bar 0x8008ba30 stacks the jetpack
// box over the ammo box. Everything is the original's own drawing: either the
// status bar draws the gadget there itself, or the box is drawn by the same
// calls it makes for a gadget box, from its entry (after the D14 shift):
//   0x8008b98c number to text (charge * 100 / capacity)
//   0x8008b454 text at x + 0x800d22a4/16, y + 2, flags 0x310 (red HUD digits)
//   0x8008b678 icon record at x + 1, y, then the 46x16 box record 0x800c44a4
// Original elements (layout 0x800dd778 + 8 * element, state 0x800dd7b8):
//   element 4 jetpack (169,69) while player+0x358 bit 1 is on;
//   element 5 Bio Mask / goggles (82,89), left of ammo, while +0x35c or +0x360
//   bit 1 is on (the two never are on together; the original turns the other
//   off). Their slide-in offsets are set from the layout when they appear.
// So: a selected gadget that is on is the original box, with element 5 moved to
// the slot when it is the Bio Mask or goggles; an off gadget, the medkit or
// held steroids (the original has no box for either) is drawn here, the medkit
// and steroids with their own icons (D08A7, D08A4, below). Running steroids
// (D08A8) are drawn here too, lit, in the slot when selected, else stacked above
// the slot after an unselected jetpack; element 2 then shows only armor.
// Running power-up coins (D08A17) stack above those, a row each. An off gadget's digits are the same glyph packets at color 0x31
// instead of 0x80 (38%: PSX texture modulation). A jetpack that is on but not
// selected moves one box row up (box height + 4, the original's own step);
// Bio Mask / goggles keep their own place left of ammo. Layout changes live in
// the widescreen_hud_begin/restore window, so saves never see them.
static constexpr uint32_t gadget_box=0x800c44a4,glyph_cursor=0x800d67a8;
// D08A21: every icon below is the user's 14x14 version inside the 16x16 cell
// (a 1-pixel transparent border, so no art touches the box frame), each reduced
// by tools/local/reduce_icon_15col.py. The earlier full-16x16 art is kept in
// assets/ui/items/16px/ for a future interface.
// D08A7 medkit icon: the user's own art, assets/ui/items/gadget-medkit-15col.png
// (tests/local/test_ui_art.py keeps these tables equal to it), as a 4bpp cell and
// palette in space the disc's HUD sheet (/DATA/FONTS.RAW at VRAM 960,0) leaves
// empty: the cell at (960,205), 4 VRAM words x 16 rows, and the palette row at
// (1008,206). Rows 205-222 stay empty in play; the game fills x 960-991 from
// row 223 down at run time (live VRAM survey, D08A7). The health box keeps the cross (record 0x800c44e4). The medkit
// record is the cross record with this cell and palette, on the saved stack.
// Each time the medkit box is drawn, the HUD ordering-table slot also gets a
// CPU-to-VRAM load of the cell and palette (GP0 A0, then a texture-cache clear),
// put in front of the icon. It goes through the game's own linked-list DMA, so
// it never interleaves with a transfer, and nothing has to survive a level load,
// a savestate (old or new) or a D17 replay worker: every drawn frame loads it.
static constexpr uint16_t medkit_cell_x=960,medkit_cell_y=205,medkit_clut_x=1008,medkit_clut_y=206;
static const uint16_t k_medkit_clut[16]={
    0x0000u,0x4653u,0x2539u,0x0018u,0x39f1u,0x677bu,0x633au,0x77dfu,
    0x423du,0x56d9u,0x6f9eu,0x6b7bu,0x675bu,0x31aeu,0x7bffu,0x6f9cu};
static const uint32_t k_medkit_cell[32]={  // 16 rows, 2 words a row, texel 0 lowest
    0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x32100000u,0x00000123u,0x34100000u,0x00000143u,
    0x98877650u,0x0567a88au,0x288ab650u,0x0566a888u,0x877c41b0u,0x0c1db7a8u,0x37eb1160u,0x0911fea3u,
    0x338f1160u,0x0611f833u,0x329f1150u,0x0611f923u,0x2eeb11c0u,0x0611cee2u,0x887b9990u,0x09996a88u,
    0x22a9d410u,0x014d9c28u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u};
// D08A4 steroids icon: the user's own art, assets/ui/items/hud-steroids-15col.png
// (tools/local/reduce_icon_15col.py from hud-steroids.png; test_ui_art.py keeps
// these tables equal to it), in the same empty band: the cell right of the
// medkit's at (964,205), the palette on the next row at (1008,207).
static const uint16_t k_steroids_clut[16]={
    0x0000u,0x4a31u,0x5694u,0x62f7u,0x35d1u,0x14ccu,0x3e15u,0x2130u,
    0x0008u,0x002eu,0x1936u,0x2d96u,0x0029u,0x046fu,0x002au,0x0028u};
static const uint32_t k_steroids_cell[32]={  // 16 rows, 2 words a row, texel 0 lowest
    0x00000000u,0x00000000u,0x32100000u,0x00000123u,0x33100000u,0x00000422u,0x33100000u,0x00000411u,
    0x64500000u,0x00000574u,0xa9800000u,0x0000089au,0xb7500000u,0x0000077bu,0x44700000u,0x00000444u,
    0x6b700000u,0x00000444u,0x6b700000u,0x00000446u,0x66700000u,0x00000644u,0xb7c00000u,0x0000057bu,
    0xa9c00000u,0x00000cdau,0xadc00000u,0x00000edau,0xade00000u,0x00000fdau,0x00000000u,0x00000000u};
// D08A17 power-up icons: the user's own art (D08A16), assets/ui/items/
// hud-invincibility-15col.png, hud-invisibility-15col.png and
// hud-double-duke-15col.png (test_ui_art.py keeps these tables equal to them),
// in the same empty band: cells right of the steroids' at (968,205), (972,205)
// and (976,205), palettes on rows 208-210 at x 1008.
static const uint16_t k_invincibility_clut[16]={
    0x0000u,0x0064u,0x00e8u,0x018du,0x0212u,0x01f1u,0x0234u,0x01d0u,
    0x012au,0x031bu,0x035eu,0x02d9u,0x279fu,0x0296u,0x139fu,0x3bbfu};
static const uint32_t k_invincibility_cell[32]={  // 16 rows, 2 words a row, texel 0 lowest
    0x00000000u,0x00000000u,0x43210000u,0x00001235u,0x65352000u,0x00023876u,0xa9816300u,0x002412b9u,
    0xadc71910u,0x01d13e6au,0xdafc2360u,0x0331ecadu,0x4fccb1b0u,0x041dcff6u,0xbeece160u,0x0d19eccbu,
    0x485b6270u,0x0d8d7735u,0xe399ad70u,0x06deac6eu,0xfbaeed70u,0x07dcfcafu,0xceaf9a10u,0x02aafaffu,
    0xab83d400u,0x007b789eu,0x11348000u,0x00026711u,0xa9410000u,0x0000169au,0x00000000u,0x00000000u};
static const uint16_t k_invisibility_clut[16]={
    0x0000u,0x0c01u,0x2405u,0x3408u,0x480au,0x440au,0x4c0bu,0x4009u,
    0x2806u,0x580du,0x680fu,0x7411u,0x640eu,0x1803u,0x7d76u,0x7c73u};
static const uint32_t k_invisibility_cell[32]={  // 16 rows, 2 words a row, texel 0 lowest
    0x00000000u,0x00000000u,0x43210000u,0x00001235u,0x65352000u,0x00023876u,0xba819300u,0x00d412cbu,
    0xb9e71ad0u,0x01913f6fu,0x9beed360u,0x033dfeb9u,0x4eeecdc0u,0x0419eee6u,0xcffef160u,0x091afeecu,
    0x685c6270u,0x09897735u,0xf3bab970u,0x069ffe6fu,0xecfff970u,0x079eeefeu,0xefbeabd0u,0x0dbfebeeu,
    0xfc839400u,0x007c78bfu,0x1d348000u,0x000267d1u,0xba4d0000u,0x0000d6abu,0x00000000u,0x00000000u};
static const uint16_t k_double_duke_clut[16]={
    0x0000u,0x0842u,0x18c7u,0x2d6cu,0x39f0u,0x254bu,0x2108u,0x4233u,
    0x31aeu,0x2109u,0x4e95u,0x5ad7u,0x1085u,0x6b7cu,0x739du,0x633au};
static const uint32_t k_double_duke_cell[32]={  // 16 rows, 2 words a row, texel 0 lowest
    0x00000000u,0x00000000u,0x43210000u,0x00001254u,0x74546000u,0x00023984u,0xba617500u,0x0024c2abu,
    0xb7d81ac0u,0x01713d7bu,0x7bedc370u,0x053cfdb7u,0x4eedaca0u,0x04c7dee4u,0xadfdf140u,0x071afddau,
    0x494a4280u,0x07978838u,0xf5bab780u,0x047ffd4fu,0xeafff780u,0x087dedbeu,0xdfbebbc0u,0x0cbfebeeu,
    0xfa637800u,0x008a86bfu,0x1c349000u,0x000648c1u,0xba4c0000u,0x0000c4abu,0x00000000u,0x00000000u};

// D08A20 option A: 14x14 challenge art in the box's left cell (divider as the
// right edge). Source: assets/ui/items/hud-challenge-15col.png. Next free
// cell/palette in the same HUD-sheet band: (980,205), (1008,211). The full
// 16x16 art stays under assets/ui/items/16px/ for comparison.
static const uint16_t k_challenge_clut[16]={
    0x0000u,0x0410u,0x109bu,0x316cu,0x18c8u,0x2528u,0x18c6u,0x1084u,
    0x0427u,0x14a5u,0x0c63u,0x8000u,0x0842u,0x0422u,0x0421u,0x18c5u};
static const uint32_t k_challenge_cell[32]={  // 16 rows, 2 words a row, texel 0 lowest
    0x00000000u,0x00000000u,0x00121000u,0x00012200u,0x33112200u,0x00221143u,0x53341220u,0x02218676u,
    0x96433180u,0x081457aau,0x655535b0u,0x0b969999u,0xddc745a0u,0x0c97adedu,0x181d9560u,0x0a7a8111u,
    0x111879a0u,0x0caa8111u,0x888a7ae0u,0x0bcc7188u,0xf656aab0u,0x0bee96ffu,0xeea7ce00u,0x00beacdcu,
    0xeedce000u,0x000eeeeeu,0xccce0000u,0x0000eeeeu,0xcaae0000u,0x0000ecccu,0x00000000u,0x00000000u};

// Gadgets whose box icon is the project's own art rather than a disc record.
struct GadgetArt {unsigned item;uint16_t cell_x,cell_y,clut_x,clut_y;const uint32_t* cell;const uint16_t* clut;};
static constexpr GadgetArt gadget_art[]={
    {5,medkit_cell_x,medkit_cell_y,medkit_clut_x,medkit_clut_y,k_medkit_cell,k_medkit_clut},
    {4,964,205,1008,207,k_steroids_cell,k_steroids_clut},
};
// D08A17: the three coins run timed effects with no on-screen countdown in the
// original. Each pickup case of the dispatcher 0x80081a48 writes 6000 (20 s at
// the drain's 300 a second) to its own player halfword: type 1047
// invincibility +0x8a0 (0x80082848), 1045 invisibility +0x89c (0x8008287c),
// 1046 Double Duke +0x89e (0x800828b8); a second coin sets it back to 6000.
// Duke's update drains each by the frame step 0x800d21fc and zeroes it at the
// end (0x80042208..0x80042294). Death and a level change zero all three (the
// reset 0x8003fd00..0x8003fd08); Continue then gives 1500 invincibility
// (0x80042f58), which shows as a 25% box. dnkroz is its own flag 0x800c3cc6.
// Item numbers here are the coin types, so own_art() never matches them.
struct PowerUp {uint16_t timer;GadgetArt art;};
static constexpr int32_t powerup_full=6000;
static constexpr PowerUp powerups[]={
    {0x8a0,{1047,968,205,1008,208,k_invincibility_cell,k_invincibility_clut}},
    {0x89c,{1045,972,205,1008,209,k_invisibility_cell,k_invisibility_clut}},
    {0x89e,{1046,976,205,1008,210,k_double_duke_cell,k_double_duke_clut}},
};
static constexpr GadgetArt challenge_art={633,980,205,1008,211,k_challenge_cell,k_challenge_clut};
static const GadgetArt* own_art(unsigned item) {
    for(const auto& art:gadget_art) if(art.item==item) return &art;
    return nullptr;
}
static uint32_t gadget_icon(unsigned item) {
    return item==1?0x800c44b4:item==2?0x800c44c4:item==3?0x800c4504:0;
}
// Own-art record: the cross record 0x800c44e4 (CLUT id, w, h, x, y, flags) with
// the art's cell and palette.
static void art_record_write(uint32_t record,const GadgetArt& art) {
    for(unsigned i=0;i<16;i+=4) psx_mod_write_word(record+i,psx_mod_read_word(0x800c44e4+i));
    psx_mod_write_half(record,(uint16_t)((art.clut_y<<6)|(art.clut_x>>4)));
    psx_mod_write_word(record+4,art.cell_x);
    psx_mod_write_word(record+8,art.cell_y);
}
// The load packet: tag, A0 cell (3 + 32 words), A0 palette (3 + 8), cache clear.
static constexpr unsigned art_load_words=1+35+11+1;
static uint32_t art_load_packet(const GadgetArt& art) {
    // Same ring as the HUD sprite packets 0x8008b678 takes: cursor, start, end;
    // back to the start when the packet would pass the end.
    uint32_t packet=psx_mod_read_word(glyph_cursor);
    const uint32_t start=psx_mod_read_word(glyph_cursor+4),end=psx_mod_read_word(glyph_cursor+8);
    if(end<packet+4*art_load_words) packet=start;
    if(packet<0x80010000 || packet+4*art_load_words>0x80200000 || end<start+4*art_load_words) return 0;
    psx_mod_write_word(glyph_cursor,packet+4*art_load_words);
    uint32_t a=packet;
    auto put=[&](uint32_t v) { psx_mod_write_word(a,v);a+=4; };
    put((art_load_words-1)<<24|0xffffffu);
    put(0xa0000000u);put((uint32_t)art.cell_y<<16|art.cell_x);put(16u<<16|4u);
    for(unsigned i=0;i<32;++i) put(art.cell[i]);
    put(0xa0000000u);put((uint32_t)art.clut_y<<16|art.clut_x);put(1u<<16|16u);
    for(unsigned i=0;i<16;i+=2) put((uint32_t)art.clut[i+1]<<16|art.clut[i]);
    put(0x01000000u);
    return packet;
}
// D19U2: Borderless icons without their square. The disc's HUD cells fill the
// background with an opaque black palette entry (0x8000; the box frame used to
// surround it); the ammo strip's background entry is 0x0000 and so already
// transparent. In Borderless each native icon below is drawn from a keyed copy
// of its cell: black texels connected to the cell edge become that palette's
// own transparent entry (the [ / ] switcher's rule, build_ttk_inv_icons.py), so
// black detail inside an icon stays. The air icon is a full water tile with no
// black and keeps its own cell; the project's own art is already transparent.
// Copies are built from live VRAM each frame (nothing retail-derived is stored)
// and loaded through OT slot 1, which the GPU walks just before the status
// bar's slot 0. Only while the load is queued do the records point at the
// copies; widescreen_hud_restore puts them back.
// A copy keeps its cell's column in the 64-word texture page: 0x8008b678 sets
// the right edge u = (x % 64) * 4 + width and takes one off at 256, so the cross
// and Bio Mask (x 1020) are drawn as 15 texel columns stretched over 16. Their
// copies go to x 1020 too, in the HUD sheet's blank stretches rows 46-71 and
// 95-120 (empty on the disc and in play: live survey), or they would draw one
// pixel narrower than in Full. The rest use the free band right of the
// D08A7/D08A17 cells (rows 205-220, empty in play).
struct KeyedIcon {uint32_t record,word0,cell_x,cell_y;uint16_t keyed_x,keyed_y;};
static constexpr KeyedIcon keyed_icons[]={
    {0x800c44e4,0x101039ffu,1020,189,1020,54},   // health cross
    {0x800c44f4,0x10103b3fu,1016,173,988,205},   // armor
    {0x800c44b4,0x1010397fu,1008,137,992,205},   // jetpack
    {0x800c44c4,0x10103affu,1020,173,1020,100},  // Bio Mask
    {0x800c4504,0x1010393fu,1008,121,1000,205},  // night-vision goggles
    {0x800c4554,0x0d1037ffu,1008,153,1004,205},  // counter (levels 21-26, multiplayer)
};
static constexpr unsigned keyed_count=sizeof keyed_icons/sizeof keyed_icons[0];
static PSX_RL bool keyed_icons_applied=false;
PSX_RL_COPY(keyed_icons_applied)
static PSX_RL unsigned keyed_loads;
PSX_RL_COPY(keyed_loads)
static bool keyed_record_original(const KeyedIcon& k) {
    return psx_mod_read_word(k.record)==k.word0 && psx_mod_read_word(k.record+4)==k.cell_x &&
           psx_mod_read_word(k.record+8)==k.cell_y;
}
// Keyed 4bpp rows (two words a row, texel 0 lowest), or false when the palette
// has no transparent entry to key to.
static bool keyed_cell(const KeyedIcon& k,uint32_t out[32]) {
    const uint16_t* vram=gpu_get_vram();
    if(!vram) return false;
    const unsigned w=16,h=k.word0>>24,clut=k.word0&0xffff;
    const uint16_t* palette=vram+(clut>>6)*1024+(clut&63)*16;
    int clear=-1;
    bool black[16];
    for(unsigned i=0;i<16;++i) {
        if(!palette[i] && clear<0) clear=(int)i;
        black[i]=!(palette[i]&0x7fff);  // 0x0000 or STP black
    }
    if(clear<0) return false;
    uint8_t t[16][16];
    for(unsigned y=0;y<h;++y) for(unsigned x=0;x<w;++x)
        t[y][x]=(vram[(k.cell_y+y)*1024+k.cell_x+x/4]>>(4*(x%4)))&15;
    bool seen[16][16]={};
    uint8_t stack[4*16*16+64][2];unsigned n=0;  // every texel pushes at most four
    for(unsigned x=0;x<w;++x) {stack[n][0]=x;stack[n++][1]=0;stack[n][0]=x;stack[n++][1]=h-1;}
    for(unsigned y=0;y<h;++y) {stack[n][0]=0;stack[n++][1]=y;stack[n][0]=w-1;stack[n++][1]=y;}
    while(n) {
        const unsigned x=stack[--n][0],y=stack[n][1];
        if(seen[y][x] || !black[t[y][x]]) continue;
        seen[y][x]=true;t[y][x]=(uint8_t)clear;
        if(x>0) {stack[n][0]=x-1;stack[n++][1]=y;}
        if(x+1<w) {stack[n][0]=x+1;stack[n++][1]=y;}
        if(y>0) {stack[n][0]=x;stack[n++][1]=y-1;}
        if(y+1<h) {stack[n][0]=x;stack[n++][1]=y+1;}
    }
    for(unsigned y=0;y<h;++y) for(unsigned word=0;word<2;++word) {
        uint32_t v=0;
        for(unsigned i=0;i<8;++i) v|=(uint32_t)t[y][word*8+i]<<(4*i);
        out[2*y+word]=v;
    }
    return true;
}
static void keyed_icons_begin(CPUState* source) {
    if(!hud_applied || !hud_borderless() || !identity()) return;
    const uint32_t top=source->gpr[29];
    if(guest_busy || top<0x801f4000 || top>0x801ffff0 || g_precise_mode || g_ls_mode || g_psx_call_bail) return;
    bool use[keyed_count]={};
    uint32_t cells[keyed_count][32];
    unsigned words=1+1;  // tag, cache clear
    for(unsigned i=0;i<keyed_count;++i)
        if(keyed_record_original(keyed_icons[i]) && keyed_cell(keyed_icons[i],cells[i])) {
            use[i]=true;words+=3+2*(keyed_icons[i].word0>>24);
        }
    if(words==2) return;
    // The HUD packet ring, as art_load_packet uses it.
    uint32_t packet=psx_mod_read_word(glyph_cursor);
    const uint32_t start=psx_mod_read_word(glyph_cursor+4),end=psx_mod_read_word(glyph_cursor+8);
    if(end<packet+4*words) packet=start;
    if(packet<0x80010000 || packet+4*words>0x80200000 || end<start+4*words) return;
    psx_mod_write_word(glyph_cursor,packet+4*words);
    uint32_t a=packet;
    auto put=[&](uint32_t v) { psx_mod_write_word(a,v);a+=4; };
    put((words-1)<<24|0xffffffu);
    for(unsigned i=0;i<keyed_count;++i) if(use[i]) {
        const unsigned h=keyed_icons[i].word0>>24;
        put(0xa0000000u);put((uint32_t)keyed_icons[i].keyed_y<<16|keyed_icons[i].keyed_x);put(h<<16|4u);
        for(unsigned j=0;j<2*h;++j) put(cells[i][j]);
    }
    put(0x01000000u);
    // 0x8002bc18 on a saved stack and scratchpad, as hud_box_draw calls it.
    uint32_t saved[1024],scratch[256];
    const uint32_t base=(top-4096)&~3u;
    for(unsigned i=0;i<1024;++i) saved[i]=psx_mod_read_word(base+4*i);
    for(unsigned i=0;i<256;++i) scratch[i]=psx_mod_read_word(0x1f800000+4*i);
    CPUState cpu=*source;cpu.pc=0;cpu.gpr[29]=top-0x100;cpu.gpr[31]=0x800000fc;
    cpu.gpr[4]=1;cpu.gpr[5]=packet;cpu.gpr[6]=0;cpu.gpr[7]=0;
    guest_busy=true;psx_mod_host_call_begin();psx_dispatch_call(&cpu,0x8002bc18,0x800000fc);psx_mod_host_call_end();guest_busy=false;
    const bool ok=cpu.pc==0 && !g_psx_call_bail;
    for(unsigned i=0;i<1024;++i) if(psx_mod_read_word(base+4*i)!=saved[i]) psx_mod_write_word(base+4*i,saved[i]);
    for(unsigned i=0;i<256;++i) if(psx_mod_read_word(0x1f800000+4*i)!=scratch[i]) psx_mod_write_word(0x1f800000+4*i,scratch[i]);
    if(!ok) return;
    ++keyed_loads;
    for(unsigned i=0;i<keyed_count;++i) if(use[i]) {
        psx_mod_write_word(keyed_icons[i].record+4,keyed_icons[i].keyed_x);
        psx_mod_write_word(keyed_icons[i].record+8,keyed_icons[i].keyed_y);
    }
    keyed_icons_applied=true;
}
static void keyed_icons_restore() {
    if(!keyed_icons_applied) return;
    // Only records still pointing at a copy (a restored state may differ).
    for(const auto& k:keyed_icons)
        if(psx_mod_read_word(k.record)==k.word0 && psx_mod_read_word(k.record+4)==k.keyed_x &&
           psx_mod_read_word(k.record+8)==k.keyed_y) {
            psx_mod_write_word(k.record+4,k.cell_x);psx_mod_write_word(k.record+8,k.cell_y);
        }
    keyed_icons_applied=false;
}
static bool gadget_owned(unsigned item) {
    if(item==4) return steroids_owned();  // D08A4 held, D08A8 running
    if(item!=1 && item!=2 && item!=3 && item!=5) return false;
    const unsigned v=psx_mod_read_half(player+0x354+4*item);
    return (v&1) && ((v&2) || (int16_t)psx_mod_read_half(player+0x356+4*item)>0);
}
// Original HUD calls on one saved stack and scratchpad (see original_call).
// The icon is a disc record, or the project's art when art is given.
// bare: icon alone. cell_only (D08A20 option A): icon plus the box's left
// cell only (width 19 = columns 0..18, the divider as the right edge); no digits.
static bool hud_box_draw(CPUState* source,uint32_t icon,const GadgetArt* art,int32_t value,int x,int y,bool lit,bool bare=false,bool cell_only=false) {
    const uint32_t top=source->gpr[29];
    if(guest_busy || top<0x801f4000 || top>0x801ffff0 || g_precise_mode || g_ls_mode || g_psx_call_bail) return false;
    uint32_t saved[1024],scratch[256];
    const uint32_t base=(top-4096)&~3u,text=top-0x80;
    for(unsigned i=0;i<1024;++i) saved[i]=psx_mod_read_word(base+4*i);
    for(unsigned i=0;i<256;++i) scratch[i]=psx_mod_read_word(0x1f800000+4*i);
    bool ok=true;
    auto call=[&](uint32_t address,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3) {
        if(!ok) return;
        CPUState cpu=*source;cpu.pc=0;cpu.gpr[29]=top-0x100;cpu.gpr[31]=0x800000fc;
        cpu.gpr[4]=a0;cpu.gpr[5]=a1;cpu.gpr[6]=a2;cpu.gpr[7]=a3;
        psx_mod_write_word(top-0x100+16,100);  // 0x8008b678 scale argument
        guest_busy=true;psx_mod_host_call_begin();psx_dispatch_call(&cpu,address,0x800000fc);psx_mod_host_call_end();guest_busy=false;
        ok=cpu.pc==0 && !g_psx_call_bail;
    };
    if(!bare && !cell_only) {
        call(0x8008b98c,text,(uint32_t)value,0,0);
        unsigned glyphs=0;
        for(unsigned i=0;i<12 && psx_mod_read_byte(text+i);++i) ++glyphs;
        uint32_t packet=psx_mod_read_word(glyph_cursor);
        const int16_t step=(int16_t)psx_mod_read_half(0x800d22a4);
        call(0x8008b454,text,(uint32_t)(x+step/16),(uint32_t)(y+2),0x310);
        if(ok && !lit) {
            // Same walk as the glyph writer 0x8008b210: 0x28-byte packets, wrapping
            // to the buffer start when the next one would pass its end.
            const uint32_t start=psx_mod_read_word(glyph_cursor+4),end=psx_mod_read_word(glyph_cursor+8);
            for(unsigned n=0;n<glyphs;++n) {
                if(end<packet+0x28) packet=start;
                if(packet<0x80010000 || packet>0x801fffd8 || psx_mod_read_byte(packet+7)!=0x2c) break;
                for(unsigned c=4;c<7;++c) psx_mod_write_byte(packet+c,0x31);
                packet+=0x28;
            }
        }
    }
    const uint32_t own_record=top-0x40;
    if(art) art_record_write(own_record,*art);
    call(0x8008b678,art?own_record:icon,(uint32_t)(x+(bare?0:1)),(uint32_t)y,0);
    if(!bare && !hud_borderless()) {
        if(cell_only) {
            // Disc box 0x800c44a4 is 46 wide; crop to the icon cell (DIV 18 + 1).
            const uint32_t box_record=top-0x50;
            for(unsigned i=0;i<16;i+=4) psx_mod_write_word(box_record+i,psx_mod_read_word(gadget_box+i));
            psx_mod_write_byte(box_record+2,19);
            call(0x8008b678,box_record,(uint32_t)x,(uint32_t)y,0);
        } else call(0x8008b678,gadget_box,(uint32_t)x,(uint32_t)y,0);
    }
    // The original's ordering-table add 0x8002bc18 (slot 0, the status bar's)
    // puts a packet at the head of its slot, so the load added last runs first.
    if(ok && art)
        if(const uint32_t load=art_load_packet(*art)) call(0x8002bc18,0,load,0,0);
    for(unsigned i=0;i<1024;++i) if(psx_mod_read_word(base+4*i)!=saved[i]) psx_mod_write_word(base+4*i,saved[i]);
    for(unsigned i=0;i<256;++i) if(psx_mod_read_word(0x1f800000+4*i)!=scratch[i]) psx_mod_write_word(0x1f800000+4*i,scratch[i]);
    return ok;
}
static bool gadget_box_draw(CPUState* source,unsigned item,int x,int y,bool lit) {
    const int16_t charge=(int16_t)psx_mod_read_half(player+0x356+4*item);
    const unsigned capacity=psx_mod_read_half(0x800c2712+4*item);
    const int32_t value=capacity?charge*100/(int32_t)capacity:charge;
    return hud_box_draw(source,gadget_icon(item),own_art(item),value,x,y,lit);
}
static PSX_RL unsigned powerup_draws,challenge_draws;
PSX_RL_COPY(powerup_draws) PSX_RL_COPY(challenge_draws)
static void challenge_hud(CPUState* cpu) {
    // Pickup type 633 sets this byte at 0x80082d08; original reset 0x8003ff34
    // clears it. Read guest state each draw, including savestate/replay copies.
    // No host latch and no change to the pickup message or inventory selection.
    // Option A: 14x14 icon in the box's left cell (19 wide; divider as the edge).
    if(!psx_mod_read_byte(player+0x85e) || !identity()) return;
    const int x=(int16_t)psx_mod_read_half(hud_layout+8);
    const int y=(int16_t)psx_mod_read_half(hud_layout+10);
    const int width=psx_mod_read_byte(gadget_box+2),height=psx_mod_read_byte(gadget_box+3);
    // 0x8008b7ec..0x8008b828 scales sprite widths by screen width / 320;
    // positions are already in screen units (512 in the player build).
    const int screen_width=(int16_t)psx_mod_read_half(0x800d22a4);
    constexpr int cell_w=19;
    const int right_offset=width*screen_width/320-cell_w*screen_width/320;
    // Match the ammo box's right edge, mirror its bottom inset at the top.
    // The layout is already shifted for the selected widescreen aspect.
    if(hud_box_draw(cpu,0,&challenge_art,0,x+right_offset,-y-height,true,false,true)) ++challenge_draws;
}
static void gadget_hud(CPUState* cpu) {
    steroids_hud_restore();
    if(!hud_applied || psx_mod_read_byte(player+0x233)!=0) return;
    challenge_hud(cpu);
    // The selection as the original menu's remembered ID (shortcuts.inc keeps
    // it equal to selected_item): high-refresh redraws replay this function in
    // worker processes on a copy of guest memory, where host state is stale.
    const unsigned item=psx_mod_read_half(0x800c3f94);
    const bool selected=gadget_owned(item);
    // D08A8: running steroids are drawn here (lit, the pill icon, the same
    // percent the original showed in the armor element), never by element 2.
    const bool steroids=steroids_running();
    if(steroids) steroids_hud_hide();
    const uint32_t jet=hud_layout+32,vision=hud_layout+40;
    const int16_t x=(int16_t)psx_mod_read_half(jet),y=(int16_t)psx_mod_read_half(jet+2);
    const int row=psx_mod_read_byte(gadget_box+3)+4;
    // Boxes for gadgets that are on but not selected stack upwards from the
    // slot, a box row each: the jetpack first (the original's own element),
    // then running steroids.
    const bool jet_on=psx_mod_read_half(player+0x358)&2;
    int rows=selected?1:0;  // the selected box takes the slot
    if(selected && item!=1 && jet_on) {
        psx_mod_write_half(jet+2,(uint16_t)(int16_t)(y-row));
        ++rows;
    } else if(!selected && jet_on) rows=1;  // the original jetpack box in the slot
    if(steroids && (!selected || item!=4)) gadget_box_draw(cpu,4,x,y-row*rows++,true);
    // D08A17: running power-ups, lit, a box row each above the rest, with the
    // percent of the full 20 s, as the steroids box shows its own.
    for(const auto& p:powerups) {
        const int32_t left=(int16_t)psx_mod_read_half(player+p.timer);
        if(left>0 && hud_box_draw(cpu,0,&p.art,left*100/powerup_full,x,y-row*rows++,true)) ++powerup_draws;
    }
    // D20J: the air box (element 3, above the health box in the original)
    // joins the countdowns on the right, a row above the rest, so the
    // bottom-left band stays free for LEVEL STATS. It shows on the original's
    // own condition (0x8008c4c0: +0x22c == 5 or air +0x236 < 12000), but it
    // appears in place like the other boxes (user, 2026-11-06): when it is
    // about to show, set its visible bit (state +24) first, so the status bar
    // never starts its rise (offset +26 = health y - air y), and keep the
    // offset 0.
    psx_mod_write_half(hud_layout+24,(uint16_t)x);
    psx_mod_write_half(hud_layout+26,(uint16_t)(int16_t)(y-row*rows));
    const uint32_t air_state=0x800dd7b8+24;
    if(psx_mod_read_byte(player+0x22c)==5 || (int16_t)psx_mod_read_half(player+0x236)<12000)
        psx_mod_write_half(air_state,(uint16_t)(psx_mod_read_half(air_state)|1));
    psx_mod_write_half(air_state+2,0);
    if(!selected) return;
    const bool on=item!=5 && (psx_mod_read_half(player+0x354+4*item)&2);
    if(item==1 && on) {
        // The original jetpack box is in the slot. Skip its rise out of the
        // ammo box (state +34, the slide offset; 0 is its resting value): the
        // dim box was already there, so the lit one replaces it in place.
        psx_mod_write_half(0x800dd7b8+34,0);
        return;
    }
    // Element 5 shows the goggles when they are on, else the Bio Mask.
    const unsigned vision_item=(psx_mod_read_half(player+0x360)&2)?3:2;
    if(on && item==vision_item) {
        psx_mod_write_half(vision,(uint16_t)x);
        psx_mod_write_half(vision+2,(uint16_t)y);
        return;
    }
    // The medkit and steroids (held or running) are always lit.
    gadget_box_draw(cpu,item,x,y,item==5 || item==4 || on);
}
static const char* powerups_debug_json() {
    static char buffer[320];
    std::snprintf(buffer,sizeof buffer,"{\"draws\":%u,\"invincibility\":%d,\"invisibility\":%d,\"double_duke\":%d,\"challenge_found\":%u,\"challenge_draws\":%u,\"keyed_icon_loads\":%u,\"tint_holds\":%u,\"tint\":\"%s\",\"pickup_skips\":%u,\"dead_frames\":%u}",powerup_draws,
        (int16_t)psx_mod_read_half(player+0x8a0),(int16_t)psx_mod_read_half(player+0x89c),(int16_t)psx_mod_read_half(player+0x89e),
        psx_mod_read_byte(player+0x85e),challenge_draws,keyed_loads,powerup_holds,powerup_held.kind,pickup_tint_skips,dead_flash_frames);
    return buffer;
}
