// D08AK3 developer trace (DNTTK_MOTION_TRACE=1): one line per player update, at
// its first hook, so the position is what the update before left. Reads only.
static void motion_trace(const InputFrame& f) {
    static const bool on=std::getenv("DNTTK_MOTION_TRACE")!=nullptr;
    if(!on)return;
    auto w=[](uint32_t o){return (int32_t)psx_mod_read_word(player+o);};
    auto h=[](uint32_t o){return (int)(int16_t)psx_mod_read_half(player+o);};
    std::fprintf(stderr,"[TTK motion] seq=%llu frame=%llu p=%d,%d,%d a=%d,%d,%d dt=%d d=%d,%d,%d v=%d,%d,%d m=%d,%d yaw=%d view=%.4f mv=%.3f,%.3f run=%d w=%08x fl=%08x j=%d age=%.1f t=%.2f room=%d\n",
        (unsigned long long)f.sequence,(unsigned long long)s_frame_count,w(4),w(8),w(12),h(0x60),h(0x68),h(0x6a),h(0xba),h(0xfc),h(0xfe),h(0x100),
        w(0x1f4),w(0x1f8),w(0x1fc),psx_mod_read_byte(player+0x22c),psx_mod_read_byte(player+0x22d),h(0x1c)&4095,view_yaw(),f.move_x,f.move_y,
        input_running()?1:0,(unsigned)w(0x20c),(unsigned)w(0x224),(f.held[jump]?1:0)|(input_jump_pending()?2:0),input_sample_age_ms(),input_clock_ms(),psx_mod_read_byte(player+0x2e));
}
