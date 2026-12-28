// D20M: the challenge stages' countdown in the HUD (Modernized only).
// The game draws it in the view composition, not in the status bar
// (0x80026bf4..0x80026e00, levels 21-26, one or two players): the time
// (0x800d82e0 frames when 0x800c3dfe > 0) as "%02d:%02d" into 0x800dd358,
// then the text 0x8008b454(text, x + 5, y + 3, 0x310: red HUD digits) and one
// sprite record 0x800beb08 (the frame and its dark box in one 46 x 16 cell)
// 0x8008b678(record, x, y, 0, scale 100). One player: x is the view
// rectangle's left + w/32 + 5 = -235, the 4:3 picture's top-left corner
// (0x800d2658/0x800d265c hold x and y). So in widescreen it stayed in the
// 4:3 corner while the status bar's left elements move out by the margin
// (widescreen_hud_begin), and with STATUS BARS BORDERLESS or HIDDEN it kept
// its frame and box.
// The text call is taken at its entry (0x8008b454 is a mod entry point; the
// sprite routine is not, and adding one would change the code hash): the
// digits move left by the widescreen margin, as the status bar's left
// elements do, and so does the box, through its x global 0x800d2658, which
// the box call reads right after. With BORDERLESS or HIDDEN the box's y
// global 0x800d265c is put far above the picture (-600) for that call, so
// only the digits show. Both globals are written afresh every frame before
// use.
// Two-player split screen and Vanilla keep the original.
// DNTTK_CHALLENGE_TIMER=original (diagnostics) keeps it all.
// D20M (2026-12-07): the challenge icon (D08A20's art) leads the timer, as
// every HUD box leads with its icon: its cell (the box's left cell, the
// divider as its edge, hud_box_draw cell_only) stands where the timer's box
// began and the timer's box and digits move right by the cell's width. With
// STATUS BARS BORDERLESS the icon stands alone before the digits; with HIDDEN
// nothing shows (the empty HUD).
static constexpr uint32_t challenge_timer_text_ra=0x80026de4u;
static constexpr int challenge_timer_cell=18;   // the icon cell's 19 columns, sharing its divider with the box's left edge
static PSX_RL unsigned challenge_timer_moves,challenge_timer_bares,challenge_timer_icons;
PSX_RL_COPY(challenge_timer_moves) PSX_RL_COPY(challenge_timer_bares) PSX_RL_COPY(challenge_timer_icons)
// D20L1: the console's vista mode leaves nothing over the picture, the
// timer included, in the redraws too (vista_picture_quiet). Under the
// level-end page the stage's timer has already stopped and is not drawn.
static bool challenge_timer_hidden() {
    if(ttk::vista_picture_quiet()) return true;
    const char* mode=ttk_live_env("DNTTK_STATUS_BARS");
    return mode && !std::strcmp(mode,"hidden");
}
static bool challenge_timer_owned() {
    static const bool original=[]{const char* v=std::getenv("DNTTK_CHALLENGE_TIMER");return v && !std::strcmp(v,"original");}();
    if(original || !input_modernized() || psx_mod_read_word(0x800c27bc)!=1 || !identity()) return false;
    const uint32_t level=psx_mod_read_word(0x800be570);
    return level>=21 && level<=26;
}
static bool challenge_timer_bare() {
    if(ttk::vista_picture_quiet()) return true;
    const char* mode=ttk_live_env("DNTTK_STATUS_BARS");
    return hud_borderless() || (mode && !std::strcmp(mode,"hidden"));
}
static int32_t challenge_timer_margin() {
    const int32_t m=psx_mod_widescreen_x_margin();
    return m>0 && m<=512 ? m : 0;
}
// Entry of 0x8008b454 (the timer's text call, ra 0x80026de4).
static void challenge_timer_entry(CPUState* cpu,uint32_t) {
    if(cpu->gpr[31]!=challenge_timer_text_ra || !challenge_timer_owned()) return;
    // The left edge lines up with the status bar's left column (element 0,
    // the health box), moved out by the widescreen margin as that box is;
    // the 4:3 corner sat 16 further in.
    const int32_t m=challenge_timer_margin();
    const int32_t was=(int32_t)psx_mod_read_word(0x800d2658u);
    const int32_t health=(int16_t)((hud_applied?hud_saved[0]:psx_mod_read_word(hud_layout))&0xffffu)-m;
    const int32_t to=health<was-m-64 || health>was+64 ? was-m : health;
    if(to!=was) {
        cpu->gpr[5]=(uint32_t)((int32_t)cpu->gpr[5]+(to-was));
        psx_mod_write_word(0x800d2658u,(uint32_t)to);
        ++challenge_timer_moves;
    }
    if(static const bool trace=std::getenv("DNTTK_CHALLENGE_TIMER_TRACE")!=nullptr;trace) {
        static int32_t last=~0;
        if(to!=last) {last=to;std::fprintf(stderr,"[TTK challenge timer] box x %d -> %d (health column %d, margin %d)\n",was,to,health,m);}
    }
    if(!challenge_timer_hidden()) {
        // The icon's cell at the box's place; the timer after it. Widths
        // scale by screen width / 320 (0x8008b7ec), positions do not.
        const int32_t bx=(int32_t)psx_mod_read_word(0x800d2658u),by=(int32_t)psx_mod_read_word(0x800d265cu);
        const int sw=(int16_t)psx_mod_read_half(0x800d22a4);
        const int32_t cell=challenge_timer_cell*(sw>0 && sw<=1024?sw:320)/320;
        if(hud_box_draw(cpu,0,&challenge_art,0,bx,by,true,false,true)) {
            cpu->gpr[5]=(uint32_t)((int32_t)cpu->gpr[5]+cell);
            psx_mod_write_word(0x800d2658u,(uint32_t)(bx+cell));
            ++challenge_timer_icons;
        }
    }
    if(challenge_timer_bare()) {psx_mod_write_word(0x800d265cu,(uint32_t)-600);++challenge_timer_bares;}
    // HIDDEN: no timer at all, so the empty HUD gives clean screenshots
    // (2026-12-07): the text is made empty for this call (the game writes it
    // afresh every frame).
    if(challenge_timer_hidden() && cpu->gpr[4]>=0x80010000u && cpu->gpr[4]<0x80200000u) psx_mod_write_byte(cpu->gpr[4],0);
}
