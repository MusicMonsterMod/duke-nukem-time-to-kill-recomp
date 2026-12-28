// D08Z14 a flight wedged inside a solid object never ends (user's UI slot 12,
// TIME TO KILL street, the parked car type 227). The car stands on its body
// boxes (bottom 379 above the road); Duke ended a jump with his feet on the
// road under it and his body inside its box. Every update the flight sweep
// 0x8007a98c then answers 3 (a ceiling: the car above his head), never 2
// (the floor), so the airborne handler (97: 0x80055b68) reruns the ballistic
// step down 331 and the floor puts him back: mode 9 forever, nothing he
// presses acts. Vanilla loops the same from that save. Duke 3D never leaves
// the player inside a sprite (pushmove); here, in Modernized: when Duke is
// airborne (+0x22c 9) and has not moved at all for unwedge_ticks updates
// while a solid object's box overlaps his body, place him beside it by the
// shortest way out (his radius clear of every solid box), on the floor of the
// same room nearest his feet, falling gently so the original lands him.
// Nothing happens without an overlapping object (level geometry, a ledge he
// hangs on, a slow lift); DNTTK_UNWEDGE=off for A/B.
static constexpr unsigned unwedge_ticks=8;
static constexpr double unwedge_radius=400,unwedge_body=880,unwedge_reach=1400;
static PSX_RL unsigned unwedge_still,unwedge_moves,unwedge_fails;
PSX_RL_COPY(unwedge_still) PSX_RL_COPY(unwedge_moves) PSX_RL_COPY(unwedge_fails)
static PSX_RL int32_t unwedge_last[3];
PSX_RL_COPY(unwedge_last)
static bool unwedge_off() {
    const char* v=std::getenv("DNTTK_UNWEDGE");
    return v && !std::strcmp(v,"off");
}
// World boxes of the solid objects (goto_props' rule) overlapping a column of
// Duke's size at (x, z) between top and bottom.
static void unwedge_boxes(double x,double z,double radius,double top,double bottom,std::vector<PushBounds>& out) {
    out.clear();
    const uint32_t rooms=psx_mod_read_word(goto_rooms),count=psx_mod_read_word(goto_room_count);
    if(!count || count>256 || rooms<0x80010000u || rooms>0x80200000u-count*88)return;
    for(unsigned room=0;room<count;++room) {
        uint32_t node=psx_mod_read_word(rooms+88*room+0x48);
        for(unsigned n=0;node && n<1024;++n) {
            if(node<0x80010000u || node>0x801ffff0u || (node&3))break;
            const uint32_t other=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            const uint32_t flags=object_type_flags(other);
            if(other==player || !flags || (flags&8))continue;
            for(unsigned i=0,boxes=object_box_count(other);i<boxes;++i) {
                PushBounds q;if(!push_bounds(other,q,i))continue;
                if(x+radius<=q.x0 || x-radius>=q.x1 || z+radius<=q.z0 || z-radius>=q.z1)continue;
                if(q.y1<=top || q.y0>=bottom)continue;
                out.push_back(q);
            }
        }
    }
}
static void unwedge_update(CPUState* cpu) {
    if(unwedge_off() || psx_mod_read_byte(player+0x22c)!=9 || !player_identity_ready() ||
       psx_mod_read_word(0x800c27bc)!=1 || psx_mod_read_half(0x800be55c) ||
       (int32_t)psx_mod_read_word(player+0x1f8)<=0) {unwedge_still=0;return;}   // falling only (a jetpack hover holds still)
    const int32_t now[3]={(int32_t)psx_mod_read_word(player+4),(int32_t)psx_mod_read_word(player+8),(int32_t)psx_mod_read_word(player+12)};
    if(std::memcmp(now,unwedge_last,sizeof now)) {std::memcpy(unwedge_last,now,sizeof now);unwedge_still=0;return;}
    if(++unwedge_still<unwedge_ticks)return;
    unwedge_still=0;
    const double x=now[0],z=now[2],feet=(int32_t)psx_mod_read_word(player+0x1c8);
    const double bottom=std::max(feet,double(now[1])),top=bottom-unwedge_body;
    std::vector<PushBounds> hit;unwedge_boxes(x,z,1,top,bottom,hit);
    if(hit.empty())return;
    // Candidate exits: each overlapping box's four sides, radius clear, nearest first.
    std::vector<std::pair<double,std::pair<double,double>>> exits;
    for(const PushBounds& q:hit) {
        exits.push_back({0,{q.x0-unwedge_radius,z}});exits.push_back({0,{q.x1+unwedge_radius,z}});
        exits.push_back({0,{x,q.z0-unwedge_radius}});exits.push_back({0,{x,q.z1+unwedge_radius}});
    }
    for(auto& e:exits)e.first=std::hypot(e.second.first-x,e.second.second-z);
    std::sort(exits.begin(),exits.end(),[](const auto& a,const auto& b){return a.first<b.first;});
    const int room=psx_mod_read_byte(player+0x2e);
    std::vector<PushBounds> block;
    for(const auto& e:exits) {
        if(e.first>unwedge_reach)break;
        const double ex=e.second.first,ez=e.second.second;
        double floor=0;int headroom=0;
        if(!goto_column(cpu,room,ex,ez,feet,floor,headroom) || std::fabs(floor-feet)>0x200)continue;
        unwedge_boxes(ex,ez,unwedge_radius-1,floor-unwedge_body,floor-1,block);
        if(!block.empty())continue;
        psx_mod_write_word(player+4,uint32_t(int32_t(std::lround(ex))));
        psx_mod_write_word(player+8,uint32_t(int32_t(std::lround(floor-goto_offset))));
        psx_mod_write_word(player+12,uint32_t(int32_t(std::lround(ez))));
        psx_mod_write_word(player+0x1c8,uint32_t(int32_t(std::lround(floor))));
        // Falling gently (the original's own bounce speed off a ceiling,
        // 0x91a): the original flight lands him, no hard landing.
        psx_mod_write_word(player+0x1f4,0);psx_mod_write_word(player+0x1f8,0x91a);psx_mod_write_word(player+0x1fc,0);
        ++unwedge_moves;
        std::fprintf(stderr,"[TTK unwedge] flight stuck at %d %d %d in %zu object boxes: out to %.0f %.0f %.0f (room %d, %.0f away)\n",
                     now[0],now[1],now[2],hit.size(),ex,floor-goto_offset,ez,room,e.first);
        return;
    }
    if(!unwedge_fails++ || std::getenv("DNTTK_TRAVERSAL_TRACE"))
        std::fprintf(stderr,"[TTK unwedge] flight stuck at %d %d %d in %zu object boxes: no clear floor beside them\n",now[0],now[1],now[2],hit.size());
}
static const char* unwedge_debug_json() {
    static char buffer[96];
    std::snprintf(buffer,sizeof buffer,"{\"on\":%s,\"moves\":%u,\"fails\":%u}",unwedge_off()?"false":"true",unwedge_moves,unwedge_fails);
    return buffer;
}
