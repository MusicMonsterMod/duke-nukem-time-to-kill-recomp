// D12H: what Duke did, in the session log. A report of several weapons going off
// at once, with Duke unarmed, could not be checked: the log named no kick, shot
// or weapon change. Reads only, once per player update after the kicks.
// - A kick: ours in either view, or the original's 112..115.
// - A shot: a weapon record's ammunition went down (+0x2c6 + 4 * record).
// - A weapon change: equipment (0 none, 1 item, 2 weapon), drawn, selected.
// A repeat of the same kick or shot within a second is counted, not printed.
struct ActionLog {
    bool seen;
    uint64_t first,third;
    unsigned animation,equipment,drawn,selected,lines;
    int16_t ammo[32];
    double last[35];
    unsigned repeats[35];
};
static PSX_RL_OBJ ActionLog action_log;
PSX_RL_COPY(action_log)
static constexpr unsigned action_log_limit=3000;   // a session
static void action_log_line(const char* what,unsigned number,unsigned repeats) {
    if(++action_log.lines>action_log_limit) return;
    char more[40]="";
    if(repeats) std::snprintf(more,sizeof more,", %u more before it",repeats);
    std::fprintf(stderr,"[TTK action] %.2f s: %s %u%s; equipment %u drawn %u selected %u, view %s %.2f, animation %u/%u\n",
        input_clock_ms()/1000,what,number,more,action_log.equipment,action_log.drawn,action_log.selected,
        fp_policy.effective?"first":"third",fp_blend,(unsigned)psx_mod_read_half(player+0x60),(unsigned)psx_mod_read_half(player+0x74));
}
static void action_log_event(unsigned key,const char* what,unsigned number) {
    const double now=input_clock_ms();
    const bool repeat=action_log.last[key]>0 && now-action_log.last[key]<1000;
    action_log.last[key]=now;
    if(repeat) {++action_log.repeats[key];return;}
    action_log_line(what,number,action_log.repeats[key]);
    action_log.repeats[key]=0;
}
static void action_log_update() {
    auto& a=action_log;
    if(render_override || !input_modernized()) return;
    if(!player_identity_ready()) {a.seen=false;return;}
    const unsigned animation=psx_mod_read_half(player+0x60),equipment=psx_mod_read_byte(player+0x3b8),
        drawn=psx_mod_read_byte(player+0x3b9),selected=psx_mod_read_byte(player+0x3ba);
    const bool changed=a.seen && (equipment!=a.equipment || drawn!=a.drawn || selected!=a.selected);
    const bool original=animation>=112 && animation<=115 && animation!=a.animation;
    a.equipment=equipment;a.drawn=drawn;a.selected=selected;
    if(changed) action_log_line("weapon",selected,0);
    for(unsigned i=1;i<32;++i) {
        const int16_t ammo=(int16_t)psx_mod_read_half(player+0x2c6+4*i);
        if(a.seen && ammo<a.ammo[i]) action_log_event(3+i,"shot with",i);
        a.ammo[i]=ammo;
    }
    if(a.seen && kicks!=a.first) action_log_event(0,"first-person kick",unsigned(kicks));
    if(a.seen && tp_kicks!=a.third) action_log_event(1,"third-person kick",unsigned(tp_kicks));
    if(a.seen && original) action_log_event(2,"original kick",animation);
    a.first=kicks;a.third=tp_kicks;a.animation=animation;a.seen=true;
}
