// D41AF: Duke drawn in the light where he is (duke_shade.h; note 687).
// Presentation only: his brightness byte (player+0x1b) is replaced for the
// length of his own draw and put back. The game reads it elsewhere (enemies
// notice him by it), so its value never changes. The redraw workers get the
// shown value with the render state. Developer: DNTTK_DUKE_SHADE=0.
static duke_shade::Shown duke_shade_now;
static PSX_RL int duke_shade_shown=-1;               // -1: the original's byte
PSX_RL_COPY(duke_shade_shown)
static PSX_RL bool duke_shade_put=false; PSX_RL_COPY(duke_shade_put)
static PSX_RL uint8_t duke_shade_saved;
PSX_RL_COPY(duke_shade_saved)
static double duke_shade_goal,duke_shade_floor,duke_shade_trust;
struct ShadeVertex {uint32_t paint;int32_t at[3];};   // paint: guest address of its color
static std::vector<ShadeVertex> duke_shade_verts;
static uint64_t duke_shade_key[4]={~0ull,0,0,0};
static bool duke_shade_on() {static const bool on=[] {const char* e=std::getenv("DNTTK_DUKE_SHADE");return !(e && e[0]=='0');}();return on;}
static bool shade_ram(uint32_t a) {return a>=0x80010000u && a<0x801ffff0u && !(a&3);}

// The corners of the faces of one room (note 617, 1.3 to 1.7).
static void duke_shade_room(uint32_t rec) {
    const uint32_t list=psx_mod_read_word(rec+0x40);const unsigned pieces=psx_mod_read_byte(rec+0x32);
    if(!pieces || pieces>16 || !shade_ram(list)) return;
    int32_t o[3];for(int k=0;k<3;++k) o[k]=(int32_t)psx_mod_read_word(rec+4*k);
    const bool flat=psx_mod_read_word(rec+0x0c)&2;
    for(unsigned i=0;i<pieces;++i) {
        const uint32_t mesh=psx_mod_read_word(list+4*i);if(!shade_ram(mesh)) continue;
        const unsigned count=psx_mod_read_half(mesh+0x14);if(!count || count>256) continue;
        bool used[256]={};
        uint32_t g=mesh+psx_mod_read_word(mesh+0x18);
        for(int guard=0;guard<64 && shade_ram(g);++guard) {
            const uint32_t head=psx_mod_read_word(g);const unsigned type=head&0xff,n=head>>16;
            if(type!=0x60 && type!=0x61) break;
            for(unsigned f=0;f<n && shade_ram(g+4+8*f);++f) for(unsigned c=0;c<(type==0x61?4u:3u);++c) used[psx_mod_read_byte(g+4+8*f+c)]=true;
            g+=4+8*n;
        }
        for(unsigned v=0;v<count;++v) if(used[v]) {
            const uint32_t a=mesh+0x1c+8*v,w=psx_mod_read_word(a);
            duke_shade_verts.push_back({flat?rec+0x54:a+4,{o[0]+(int16_t)((w&0xff)<<10),o[1]+(int16_t)(((w>>8)&0xff)<<7),o[2]+(int16_t)(((w>>16)&0xff)<<10)}});
        }
    }
}
// Duke's room and the rooms its portals open to; kept until he changes room.
static void duke_shade_collect(unsigned room) {
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    const uint64_t key[4]={uint64_t(table)<<32|rooms,room,psx_mod_read_word(0x800be570),psx_mod_savestate_loads()};
    if(std::equal(key,key+4,duke_shade_key)) return;
    std::copy(key,key+4,duke_shade_key);duke_shade_verts.clear();
    if(!shade_ram(table) || rooms>256 || room>=rooms || table>0x801fff00u-88*rooms) return;
    const uint32_t rec=table+88*room,portals=psx_mod_read_word(rec+0x38);
    unsigned list[33]={room},n=1;
    const unsigned doors=std::min<unsigned>(32,psx_mod_read_byte(rec+0x30));
    if(shade_ram(portals)) for(unsigned i=0;i<doors;++i) {
        const int to=(int16_t)psx_mod_read_half(portals+36*i+0x0e);
        if(to>=0 && (unsigned)to<rooms && std::find(list,list+n,(unsigned)to)==list+n) list[n++]=(unsigned)to;
    }
    for(unsigned i=0;i<n;++i) duke_shade_room(table+88*list[i]);
}
static void duke_shade_restore() {
    if(!duke_shade_put) return;
    psx_mod_write_byte(player+0x1b,duke_shade_saved);duke_shade_put=false;
}
// Entry of Duke's update, once a game tick.
static void duke_shade_tick() {
    duke_shade_restore();
    const uint32_t at=psx_mod_read_word(0x800da348);
    if(!duke_shade_on() || !input_modernized() || !identity() || !shade_ram(at)) {duke_shade_now.reset();duke_shade_shown=-1;return;}
    GuestCol mem;mem.col=at;
    const colview::Collision<GuestCol> col(mem,at);
    if(!col.sane()) {duke_shade_now.reset();duke_shade_shown=-1;return;}
    int32_t p[3];for(int k=0;k<3;++k) p[k]=(int32_t)psx_mod_read_word(player+4+4*k);
    const int native=psx_mod_read_byte(player+0x1b);
    const uint32_t entry=psx_mod_read_word(player+0x48);
    const int cell=entry>=0x80010000u && entry<0x801ffff0u?psx_mod_read_byte(entry+5):0x80;
    const auto floor=duke_shade::floors(col,p);
    duke_shade::Paint paint;
    if(floor.trust<0.999) {
        duke_shade_collect(psx_mod_read_byte(player+0x2e));
        for(const ShadeVertex& v:duke_shade_verts) paint.add(p,v.at,psx_mod_read_word(v.paint));
    }
    // 0x80041f38: the update leaves the byte alone in these two cases.
    const bool held=(psx_mod_read_word(player)&0x20000000u) || psx_mod_read_byte(0x800c5684);
    duke_shade_floor=floor.light;duke_shade_trust=floor.trust;
    duke_shade_goal=duke_shade::target(floor,paint,native);
    duke_shade_now.tick(p,duke_shade_goal,native,cell,held);
    duke_shade_shown=duke_shade_now.value();
}
// Entry of an actor's draw: Duke's own (the scene's or a mirror's).
static void duke_shade_draw(bool duke) {
    duke_shade_restore();
    if(!duke || duke_shade_shown<0) return;
    duke_shade_saved=psx_mod_read_byte(player+0x1b);
    psx_mod_write_byte(player+0x1b,(uint8_t)duke_shade_shown);duke_shade_put=true;
}
static const char* duke_shade_debug_json() {
    static char text[160];
    std::snprintf(text,sizeof text,"{\"shown\":%d,\"goal\":%.1f,\"floor\":%.1f,\"trust\":%.2f,\"flash\":%.1f,\"native\":%d}",
        duke_shade_shown,duke_shade_goal,duke_shade_floor,duke_shade_trust,duke_shade_now.flash,duke_shade_now.last);
    return text;
}
