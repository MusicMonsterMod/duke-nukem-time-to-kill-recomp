// D61 goto (backtick console, Modernized): put Duke anywhere in any level,
// standing on the floor, ready to play. Contract: documentation/559-d61-level-atlas.md.
//
//   goto [LEVEL] room R [DEGREES] [quiet]    a standing point in room R
//   goto [LEVEL] object N [DIST] [DEGREES] [quiet]
//                                            beside level object N (table
//                                            800D2550, as warp object), facing it
//   goto X Y Z [DEGREES] [quiet]             the floor nearest that point
//   goto LEVEL at X Y Z [DEGREES] [quiet]    the same in another level
//   goto NAME [quiet]                        a landmark (assets/atlas/landmarks.txt)
//   goto LEVEL                               the start of a level (hidden ones too)
//   ... face DEG, quiet, safe                in any order after a target
//   goto X Y Z air                          exactly that point, no floor search
//                                            (D08Q13: a jetpack hover for tests)
//   goto here | goto landmarks | goto face [+|-]DEGREES | goto rooms | goto fix | goto help
//
// LEVEL is a level number from "levels": another level is entered first with
// level select's own travel (the restart path, so a normal pistol start), and
// Duke is placed once that level has been in play for a second. Within the
// current level Duke keeps everything he has.
//
// Placement (game thread, the player update): the target's room becomes Duke's
// cell (+0x2e) so the game's own segment query (0x8006D980, weapon_aim.cpp's
// trace) is seeded there, then vertical rays find every surface in the column
// from the room's top down. Duke stands on the lowest one with STAND headroom
// above it (what play uses, and never inside a block, the D53D LEVEL09 case),
// his position 498 above it as when standing (+0x1c8, the ground under him,
// is that surface). A room target tries a grid of columns from the room's
// center outward. Facing: the given compass angle (0 = +Z, 90 = +X), else
// towards the object, else (a room) the longest clear view at eye height,
// else (a point) as Duke faced; the view yaw follows.
// quiet: the game's own invisibility timer (+0x89c, enemy AI 0x800A5CBC)
// for goto_quiet_ticks (2400: 8 s at the drain of 300 a second, note 132), so enemies ignore Duke while a shot is framed (Duke
// is drawn translucent and the gadget timer shows while it runs). safe:
// the invincibility timer (+0x8A0) for 20 s, as its pickup, so a lava floor or an enemy
// already at Duke does no harm (the gadget timer shows).
// Results are logged as "[TTK goto] arrived ..." or "[TTK goto] refused ..."
// (tools/local/atlas.py waits on them).
struct GotoRequest {
    enum Kind {Room,Object,Point,Beside,End} kind=Room;
    bool on=false,face=false,quiet=false,safe=false,air=false,stage_done=false;
    long level=-1;int room=-1,n=0,distance=600,degrees=0;int32_t x=0,y=0,z=0;
    char label[40]={};
};
static std::mutex goto_mutex;static GotoRequest goto_request;
static int goto_settle=0;static unsigned goto_wait=0;
static std::atomic<int> goto_turn{INT32_MIN};
static std::atomic<bool> goto_fix_request{false};
// D17CB lab (developer): "goto setpiece N CLASS" starts level object N
// (table 0x800d2550) as a level script does: its class byte +0x15 set and the
// object put on the active list (head 0x800c5694) with the game's list routine
// 0x8001c6dc, as the LEVEL00 panel code at 0x800cc594 does; the class's own
// controller then runs it from its current state. Nothing the script would
// check first (keys, switches, level state) is tested: the atlas sweep uses it
// to see what each set piece moves and hits. Modernized (goto) only.
static std::atomic<int> goto_setpiece_n{-1},goto_setpiece_class{0};
static bool swim_teleport_exit(CPUState* cpu);   // swim.inc (D61: out of the water)
static constexpr int goto_stand=0x500,goto_offset=498,goto_quiet_ticks=2400,goto_safe_ticks=6000,goto_wait_frames=60*60;
static constexpr uint32_t goto_rooms=0x800da454,goto_room_count=0x800da47c,goto_level_index=0x800be570;
static std::atomic<unsigned> goto_arrivals{0},goto_refusals{0};
// The indices the level select skips (note 101): developer "level force" only.
// D26M: a goto still waiting to place Duke (the console chain waits for it).
bool goto_busy() {std::lock_guard<std::mutex> lock(goto_mutex);return goto_request.on;}
// D20L1: console endlevel (Modernized) ends the level through the game's own
// exit call 0x80094a38(3), as goto end does for a boss level, so the exit
// countdown runs: the level-end vista holds, and a challenge stage is marked
// done as its exit pad does (the raw end code skipped both: a stage read
// FAILED on black).
bool goto_exit_request() {
    if(psx_mod_read_byte(0x800c5684)>=6) return false;
    GotoRequest g;g.on=true;g.kind=GotoRequest::End;g.stage_done=true;
    std::snprintf(g.label,sizeof g.label,"the level (endlevel)");
    std::lock_guard<std::mutex> lock(goto_mutex);goto_wait=0;goto_settle=0;goto_request=g;
    return true;
}
static bool goto_hidden_level(long n) {return n==4 || (n>=13 && n<=20) || n>=30;}
// Where goto may stand Duke: authenticated Modernized gameplay, or (developer,
// a hidden index whose overlay is not authenticated) plain one-player
// gameplay with Duke's camera linked, not paused.
static bool goto_ready() {
    if(player_identity_ready())return true;
    return goto_hidden_level(ttk::level_current()) && gameplay_context() &&
        psx_mod_read_word(camera+0xa4)==player && psx_mod_read_word(player+0x7d4)==camera;
}

static bool goto_room_box(int room,int32_t lo[3],int32_t hi[3]) {
    const uint32_t table=psx_mod_read_word(goto_rooms),rooms=psx_mod_read_word(goto_room_count);
    if(room<0 || !rooms || rooms>256 || unsigned(room)>=rooms || table<0x80010000u || table>0x80200000u-rooms*88)return false;
    const uint32_t a=table+88u*unsigned(room);
    for(int k=0;k<3;++k){lo[k]=(int32_t)psx_mod_read_word(a+4*k);hi[k]=(int32_t)psx_mod_read_word(a+0x20+4*k);}
    return hi[0]>lo[0] && hi[1]>lo[1] && hi[2]>lo[2];
}
// Solid placed objects (a platform block, a crate, a dumpster: not world to
// the segment query, the D53D LEVEL09 case) stand on the floor too: when one
// whose box covers Duke's spot (with his radius) overlaps the space he would
// stand in, he stands on its top instead, again for one stacked on it. The
// rule for solid is spawn_objects_clear's (type flags set, no flag 8).
// False when that leaves less than goto_stand below the ceiling.
static bool goto_props(double x,double z,double& floor,int& headroom) {
    const double ceiling=floor-headroom,radius=160;
    const uint32_t rooms=psx_mod_read_word(goto_rooms),count=psx_mod_read_word(goto_room_count);
    if(!count || count>256 || rooms<0x80010000u || rooms>0x80200000u-count*88)return true;
    for(int pass=0;pass<4;++pass) {
        double top=floor;
        for(unsigned room=0;room<count;++room) {
            uint32_t node=psx_mod_read_word(rooms+88*room+0x48);
            for(unsigned n=0;node && n<1024;++n) {
                if(node<0x80010000u || node>0x801ffff0u || (node&3))break;
                const uint32_t other=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
                const uint32_t flags=object_type_flags(other);
                if(other==player || !flags || (flags&8))continue;
                for(unsigned i=0,boxes=object_box_count(other);i<boxes;++i) {
                    PushBounds q;if(!push_bounds(other,q,i))continue;
                    if(x+radius<q.x0 || x-radius>q.x1 || z+radius<q.z0 || z-radius>q.z1)continue;
                    if(q.y0>=floor-1 || q.y1<=floor-goto_stand)continue;   // below his feet, or above his head
                    top=std::min(top,double(q.y0));
                }
            }
        }
        if(top>=floor)break;
        floor=top;
    }
    headroom=int(floor-ceiling);
    return headroom>=goto_stand;
}
// Every surface in the column (x, z) of room, top down, seeded in that room.
// Returns the lowest with goto_stand clear above it nearest `near` (or the
// lowest of all when near is NaN); false when none.
static bool goto_column(CPUState* cpu,int room,double x,double z,double near,double& floor,int& headroom) {
    int32_t lo[3],hi[3];
    if(!goto_room_box(room,lo,hi))return false;
    const uint8_t cell=psx_mod_read_byte(player+0x2e);
    psx_mod_write_byte(player+0x2e,uint8_t(room));
    double from=lo[1]+16,prev=lo[1];bool found=false;double best_score=1e30;
    for(int k=0;k<128 && from<hi[1];++k) {
        const double a[3]={x,from,z},b[3]={x,double(hi[1])+256,z};double hit[3];int kind=0;
        if(!atlas_segment_query(cpu,a,b,hit,kind) || kind!=1 || hit[1]<from-1)break;
        const double y=hit[1];
        // A hit at the ray's start: it began inside solid (a room box can
        // reach above the real ceiling; the query reports the boundary at
        // once). Step down through it; open space begins below.
        if(y<from+2){from+=128;prev=from;continue;}
        if(y-prev>=goto_stand) {
            const double score=std::isnan(near)?-y:std::fabs(y-near);
            if(score<best_score){best_score=score;floor=y;headroom=int(y-prev);found=true;}
        }
        prev=y;from=y+48;
    }
    psx_mod_write_byte(player+0x2e,cell);
    return found && goto_props(x,z,floor,headroom);
}
// The room whose actor list (+0x4C) holds Duke, or -1: what the game draws
// and hears him by. His cell (+0x2E) alone is not enough.
static int goto_listed_room() {
    const uint32_t rooms=psx_mod_read_word(goto_rooms),count=psx_mod_read_word(goto_room_count);
    if(!count || count>256 || rooms<0x80010000u || rooms>0x80200000u-count*88)return -1;
    for(unsigned r=0;r<count;++r) {
        uint32_t node=psx_mod_read_word(rooms+88*r+0x4c);
        for(unsigned n=0;node && n<2048;++n) {
            if(node<0x80010000u || node>0x801ffff0u || (node&3))break;
            if(psx_mod_read_word(node+8)==player)return int(r);
            node=psx_mod_read_word(node+4);
        }
    }
    return -1;
}
// hull_call with a second argument.
static bool goto_call2(CPUState* source,uint32_t address,uint32_t a0,uint32_t a1,uint32_t* result=nullptr) {
    const uint32_t top=source->gpr[29];
    if(guest_busy || top<0x801f4000 || top>0x801ffff0 || g_precise_mode || g_ls_mode || g_psx_call_bail)return false;
    uint32_t saved[1024],scratch[256];
    const uint32_t base=(top-4096)&~3u;
    for(unsigned i=0;i<1024;++i)saved[i]=psx_mod_read_word(base+4*i);
    for(unsigned i=0;i<256;++i)scratch[i]=psx_mod_read_word(0x1f800000+4*i);
    CPUState cpu=*source;cpu.pc=0;cpu.gpr[29]=top-0x100;cpu.gpr[31]=0x800000fc;cpu.gpr[4]=a0;cpu.gpr[5]=a1;
    guest_busy=true;psx_mod_host_call_begin();psx_dispatch_call(&cpu,address,0x800000fc);psx_mod_host_call_end();guest_busy=false;
    for(unsigned i=0;i<1024;++i)if(psx_mod_read_word(base+4*i)!=saved[i])psx_mod_write_word(base+4*i,saved[i]);
    for(unsigned i=0;i<256;++i)if(psx_mod_read_word(0x1f800000+4*i)!=scratch[i])psx_mod_write_word(0x1f800000+4*i,scratch[i]);
    if(result)*result=cpu.gpr[2];
    return cpu.pc==0 && !g_psx_call_bail;
}
// D61 fix (user report 2026-11-25, UI slot 5, "goto room 17"): writing Duke's
// position and cell left him in his old room's actor list, so the game drew
// and heard him by that room: turning away from it hid his body and weapon,
// and his shots sounded far off. The game's own actor relink 0x80095D9C
// (actor, position*) finds the room at the position (0x8005D790, the cell as
// hint), takes the actor out of its cell's list (+0x4C, 0x8001C9AC) and into
// the new room's (0x8001C6DC), cell included. It moves an actor only when
// that room differs from the cell, so the cell is first set back to the room
// whose list holds Duke. (0x80095CB0 is the placed-object version, list
// +0x48: not Duke's.)
static bool goto_relink(CPUState* cpu,const char* why) {
    const int before=goto_listed_room(),want=psx_mod_read_byte(player+0x2e);
    if(before>=0)psx_mod_write_byte(player+0x2e,uint8_t(before));
    const bool ok=goto_call2(cpu,0x80095d9c,player,player+4);
    const int after=goto_listed_room(),cell=psx_mod_read_byte(player+0x2e);
    if(!ok || after<0)psx_mod_write_byte(player+0x2e,uint8_t(want));
    std::fprintf(stderr,"[TTK goto] relink (%s): listed in room %d -> %d, cell %d%s\n",why,before,after,cell,ok && after==cell?"":" (MISMATCH)");
    return ok && after==cell;
}
// D49H (user report 2026-12-01, level 9 room 25 horde, killed, dnkroz to go
// on): Duke was alive but in no list the object pass draws, neither his
// room's actor list (+0x4C, the first object loop of 0x800374CC) nor the
// draw list *0x800C5698 (the second loop, where a dying Duke is drawn). His
// list entry (the game's 1024 12-byte entries at 0x800CE418, free count
// 0x800D141A: 442 at the lowest, so never exhausted) still held him but no
// list reached it. Undrawn, his skeleton points stopped at the death: the
// muzzle +0xBC every round starts from (rounds flew from where he died, the
// Laser Gatling and the Combat Shotgun alike), and the held gun drawn with
// his body was gone. Not reproduced in the lab (killed by hurt=, revived by
// dnkroz after 2, 6 and 10 s, 40 pig cops, at the reported spot: relinked
// each time), so what detached the entry is unknown; DNTTK_DUKE_LINK_TRACE=1
// logs every list unlink and entry free of Duke with its caller.
// Repair, each of Duke's updates while he is alive (Modernized): when his
// own room's list does not hold him, look in every room's and in the draw
// list; when none does, link him into his room's list with the game's own
// link 0x8001C6DC(head, actor), the new head stored as the game does.
static uint64_t duke_link_repairs=0,duke_link_checks=0;
static bool duke_link_listed(uint32_t head_word) {
    uint32_t node=psx_mod_read_word(head_word);
    for(unsigned n=0;node && n<2048;++n) {
        if(node<0x80010000u || node>0x801ffff0u || (node&3))return false;
        if(psx_mod_read_word(node+8)==player)return true;
        node=psx_mod_read_word(node+4);
    }
    return false;
}
static bool duke_link_call(CPUState* source,uint32_t address,uint32_t a0,uint32_t a1,uint32_t& v0) {
    const uint32_t top=source->gpr[29];
    if(guest_busy || top<0x801f4000 || top>0x801ffff0 || g_precise_mode || g_ls_mode || g_psx_call_bail)return false;
    uint32_t saved[1024],scratch[256];
    const uint32_t base=(top-4096)&~3u;
    for(unsigned i=0;i<1024;++i)saved[i]=psx_mod_read_word(base+4*i);
    for(unsigned i=0;i<256;++i)scratch[i]=psx_mod_read_word(0x1f800000+4*i);
    CPUState cpu=*source;cpu.pc=0;cpu.gpr[29]=top-0x100;cpu.gpr[31]=0x800000fc;cpu.gpr[4]=a0;cpu.gpr[5]=a1;
    guest_busy=true;psx_mod_host_call_begin();psx_dispatch_call(&cpu,address,0x800000fc);psx_mod_host_call_end();guest_busy=false;
    for(unsigned i=0;i<1024;++i)if(psx_mod_read_word(base+4*i)!=saved[i])psx_mod_write_word(base+4*i,saved[i]);
    for(unsigned i=0;i<256;++i)if(psx_mod_read_word(0x1f800000+4*i)!=scratch[i])psx_mod_write_word(0x1f800000+4*i,scratch[i]);
    v0=cpu.gpr[2];
    return cpu.pc==0 && !g_psx_call_bail;
}
static void duke_link_repair(CPUState* cpu) {
    if(!input_modernized() || !goto_ready() || psx_mod_read_word(0x800c27bc)!=1)return;
    if((psx_mod_read_word(player)&2) || (int16_t)psx_mod_read_half(player+0x32)<=0)return;   // dying: the draw list holds him
    const uint32_t rooms=psx_mod_read_word(goto_rooms),count=psx_mod_read_word(goto_room_count);
    const int room=(int8_t)psx_mod_read_byte(player+0x2e);
    if(!count || count>256 || rooms<0x80010000u || rooms>0x80200000u-count*88 || room<0 || unsigned(room)>=count)return;
    ++duke_link_checks;
    const uint32_t entry=rooms+88*uint32_t(room);
    if(duke_link_listed(entry+0x4c) || goto_listed_room()>=0 || duke_link_listed(0x800c5698))return;
    uint32_t head=0;
    const bool ok=duke_link_call(cpu,0x8001c6dc,psx_mod_read_word(entry+0x4c),player,head) && head>=0x80010000u && head<=0x801ffff0u && !(head&3) && psx_mod_read_word(head+8)==player;
    if(ok)psx_mod_write_word(entry+0x4c,head);
    ++duke_link_repairs;
    std::fprintf(stderr,"[TTK duke link] Duke was in no drawn list: %s room %d's actor list (entry %08x, free entries %d)\n",
        ok?"linked into":"COULD NOT link into",room,head,(int16_t)psx_mod_read_half(0x800d141a));
}
// DNTTK_DUKE_LINK_TRACE=1: every unlink of Duke (0x8001C918 / 0x8001C9AC,
// a1 the object) and every free of an entry holding him (0x8001C6AC, a0).
static bool duke_link_trace() {static const bool on=[]{const char* t=std::getenv("DNTTK_DUKE_LINK_TRACE");return t && !std::strcmp(t,"1");}();return on;}
static void duke_link_trace_hook(CPUState* cpu,uint32_t address) {
    if(!duke_link_trace())return;
    const bool unlink=(address==0x8001c918u || address==0x8001c9acu) && cpu->gpr[5]==player;
    const bool freed=address==0x8001c6acu && cpu->gpr[4]>=0x80010000u && cpu->gpr[4]<=0x801ffff0u && !(cpu->gpr[4]&3) && psx_mod_read_word(cpu->gpr[4]+8)==player;
    if(!unlink && !freed)return;
    std::fprintf(stderr,"[TTK duke link] %s %08x a0 %08x ra %08x frame %u hp %d flags %x room %d\n",freed?"free":"unlink",address,cpu->gpr[4],cpu->gpr[31],
        psx_mod_read_word(0x800bcba4),(int16_t)psx_mod_read_half(player+0x32),psx_mod_read_word(player),(int8_t)psx_mod_read_byte(player+0x2e));
}
// D61 (user report 2026-11-25, TIME TO KILL: the club music went on playing
// after goto room 17). Walking, Duke's update (0x800412A4) relinks him and,
// when his room changes, calls the room-transition handler 0x8006C138(old,
// new): the new room's ambience (flags 0x20/0x10, its ambient zone +0x34),
// then the level's own cues keyed on the rooms left and entered (music,
// sounds). A teleport crossed no boundary, so nothing left the old room. The
// game's own teleport, the respawn at a re-entry point (0x80042DE8), ends
// with 0x8006C138(0, new room) and the music reset 0x8003C240: goto and warp
// end the same way (not its invincibility or ammo).
static void goto_arrival_events(CPUState* cpu,const char* why) {
    if(std::getenv("DNTTK_GOTO_EVENTS") && !std::strcmp(std::getenv("DNTTK_GOTO_EVENTS"),"0"))return;   // developer A/B
    const int room=psx_mod_read_byte(player+0x2e);
    const bool a=goto_call2(cpu,0x8006c138,0,uint32_t(room));
    const bool b=goto_call2(cpu,0x8003c240,0,0);
    std::fprintf(stderr,"[TTK goto] arrival events (%s): room %d%s\n",why,room,a && b?"":" (a call failed)");
}
static void goto_place(CPUState* cpu,const char* what,int room,double x,double floor,double z,double facing,int headroom,bool quiet,bool safe) {
    psx_mod_write_word(player+4,uint32_t(int32_t(std::lround(x))));
    psx_mod_write_word(player+8,uint32_t(int32_t(std::lround(floor-goto_offset))));
    psx_mod_write_word(player+12,uint32_t(int32_t(std::lround(z))));
    psx_mod_write_word(player+0x1c8,uint32_t(int32_t(std::lround(floor))));
    psx_mod_write_byte(player+0x2e,uint8_t(room));
    yaw=facing;
    psx_mod_write_half(player+0x1c,uint16_t(int(std::lround(facing/(2*3.14159265358979)*4096))&4095));
    goto_relink(cpu,"goto");
    room=psx_mod_read_byte(player+0x2e);
    swim_teleport_exit(cpu);   // out of the swim state (it drops him onto this floor)
    goto_arrival_events(cpu,"goto");
    psx_mod_write_word(player+4,uint32_t(int32_t(std::lround(x))));
    psx_mod_write_word(player+8,uint32_t(int32_t(std::lround(floor-goto_offset))));
    psx_mod_write_word(player+12,uint32_t(int32_t(std::lround(z))));
    if(quiet && (int16_t)psx_mod_read_half(player+0x89c)<goto_quiet_ticks)psx_mod_write_half(player+0x89c,goto_quiet_ticks);
    // safe: the game's own invincibility timer (+0x8A0, Duke's damage handler
    // 0x800A4510, note 132) for 6000 units, 20 s, as the invincibility pickup
    // (lava kills in about a second: time to walk out), a fall, an enemy at Duke.
    if(safe && (int16_t)psx_mod_read_half(player+0x8a0)<goto_safe_ticks)psx_mod_write_half(player+0x8a0,goto_safe_ticks);
    const int degrees=(int(std::lround(facing*180/3.14159265358979))%360+360)%360;
    ++goto_arrivals;
    std::fprintf(stderr,"[TTK goto] arrived level %ld room %d at %.0f %.0f %.0f facing %d floor %.0f headroom %d%s%s (%s)\n",
                 ttk::level_current(),room,x,floor-goto_offset,z,degrees,floor,headroom,quiet?" quiet":"",safe?" safe":"",what);
    char text[48];std::snprintf(text,sizeof text,"ROOM %d",room);input_notice(text);
}
static void goto_refuse(const char* why) {
    ++goto_refusals;
    std::fprintf(stderr,"[TTK goto] refused %s\n",why);
    char text[80];std::snprintf(text,sizeof text,"Goto: %s",why);input_notice(text);
}
static double goto_compass(int degrees) {return degrees*3.14159265358979/180.0;}
// The longest clear view at eye height from a standing point (16 directions):
// a room arrival faces into the room, not into the nearest wall.
static double goto_open_view(CPUState* cpu,int room,double x,double floor,double z,double fallback) {
    const uint8_t cell=psx_mod_read_byte(player+0x2e);
    psx_mod_write_byte(player+0x2e,uint8_t(room));
    double best=-1,facing=fallback;
    for(int k=0;k<16;++k) {
        const double a=k*3.14159265358979/8,eye=floor-900;
        const double from[3]={x,eye,z},to[3]={x+std::sin(a)*12000,eye,z+std::cos(a)*12000};double hit[3];int kind=0;
        if(!atlas_segment_query(cpu,from,to,hit,kind))continue;
        const double d=kind?std::hypot(hit[0]-x,hit[2]-z):12000;
        if(d>best+1){best=d;facing=a;}
    }
    psx_mod_write_byte(player+0x2e,cell);
    return facing;
}
static void goto_resolve(CPUState* cpu,const GotoRequest& g) {
    if(g.kind==GotoRequest::End) {   // D20L: the level's own exit call, as its boss kill makes it
        if(psx_mod_read_byte(0x800c5684)>=6){goto_refuse("the level is already ending");return;}
        if(!goto_call2(cpu,0x80094a38u,3,0)){goto_refuse("the exit call failed");return;}
        // D20L1: a challenge stage's pad routine (0x8009501c) marks the stage
        // done after its exit call: 0x800d79f7 |= 1 << (level - 21).
        const uint32_t lv=psx_mod_read_word(0x800be570);
        if(g.stage_done && lv>=21 && lv<=26)
            psx_mod_write_byte(0x800d79f7,uint8_t(psx_mod_read_byte(0x800d79f7)|(1u<<(lv-21))));
        std::fprintf(stderr,"[TTK goto] arrived: ended %s (exit state %u)\n",g.label,psx_mod_read_byte(0x800c5684));
        ++goto_arrivals;return;
    }
    if(g.kind==GotoRequest::Beside) {
        // D20L: just outside exit room g.room, facing into it: rings around
        // its box, nearest first; a point with a clear line to the room's
        // middle first.
        int32_t lo[3],hi[3];
        if(!goto_room_box(g.room,lo,hi)){goto_refuse("the exit room is not in this level");return;}
        const double cx=(lo[0]+hi[0])/2.0,cy=(lo[1]+hi[1])/2.0,cz=(lo[2]+hi[2])/2.0;
        struct Spot {int room;double x,floor,z;int head;};
        std::vector<Spot> seen,clear;
        for(const int out:{384,768,1280,2048}) {
            for(double t=0;t<4;t+=1.0/16) {
                const int side=int(t);const double f=t-side;
                double x=0,z=0;
                if(side==0){x=lo[0]-out+(hi[0]-lo[0]+2*out)*f;z=lo[2]-out;}
                else if(side==1){x=hi[0]+out;z=lo[2]-out+(hi[2]-lo[2]+2*out)*f;}
                else if(side==2){x=hi[0]+out-(hi[0]-lo[0]+2*out)*f;z=hi[2]+out;}
                else {x=lo[0]-out;z=hi[2]+out-(hi[2]-lo[2]+2*out)*f;}
                for(const double y:{(double)hi[1],cy,(double)lo[1]}) {
                    const int room=warp_cell(int32_t(x),int32_t(y),int32_t(z));
                    if(room<0 || room==g.room) continue;
                    double floor;int head;
                    if(!goto_column(cpu,room,x,z,y,floor,head) || floor<lo[1]-1024 || floor>hi[1]+1024) continue;
                    const Spot s{room,x,floor,z,head};
                    seen.push_back(s);
                    const double from[3]={x,floor-900,z},to[3]={cx,std::min(floor-900,(double)hi[1]-600),cz};double hit[3];int kind=0;
                    if(atlas_segment_query(cpu,from,to,hit,kind) && (!kind || std::hypot(hit[0]-cx,hit[2]-cz)<std::max(hi[0]-lo[0],hi[2]-lo[2])/2.0)) clear.push_back(s);
                    break;
                }
            }
            if(!clear.empty()) break;
        }
        const std::vector<Spot>& from=!clear.empty()?clear:seen;
        if(from.empty()){goto_refuse("no floor beside the exit room");return;}
        const Spot& s=from[0];
        goto_place(cpu,g.label,s.room,s.x,s.floor,s.z,std::atan2(cx-s.x,cz-s.z),s.head,g.quiet,g.safe);return;
    }
    if(g.kind==GotoRequest::Object) {
        const uint32_t o=(g.n>=0 && g.n<64)?psx_mod_read_word(0x800d2550+4*g.n):0;
        if(o<0x80010000u || o>=0x801fff00u){goto_refuse("no such object");return;}
        const double ox=(int32_t)psx_mod_read_word(o+4),oy=(int32_t)psx_mod_read_word(o+8),oz=(int32_t)psx_mod_read_word(o+12);
        // The given side first, then every 30 degrees around the object, at the
        // given distance, then half and double it.
        for(const int dist:{g.distance,g.distance/2,g.distance*2}) for(int turn=0;turn<360;turn+=30) {
            const double a=goto_compass((g.face?g.degrees:0)+turn);
            const double x=ox+std::sin(a)*dist,z=oz+std::cos(a)*dist;
            const int room=warp_cell(int32_t(x),int32_t(oy),int32_t(z));
            double floor;int head;
            if(room>=0 && goto_column(cpu,room,x,z,oy,floor,head)) {
                goto_place(cpu,g.label,room,x,floor,z,std::atan2(ox-x,oz-z),head,g.quiet,g.safe);return;
            }
        }
        // Else the standing point of the object's own room nearest it, facing it.
        const int home=warp_cell(int32_t(ox),int32_t(oy),int32_t(oz));
        int32_t lo[3],hi[3];
        if(home>=0 && goto_room_box(home,lo,hi)) {
            std::vector<std::pair<double,std::pair<double,double>>> cols;
            for(double x=lo[0]+512;x<hi[0];x+=1024) for(double z=lo[2]+512;z<hi[2];z+=1024)
                cols.push_back({(x-ox)*(x-ox)+(z-oz)*(z-oz),{x,z}});
            std::sort(cols.begin(),cols.end());
            for(auto& c:cols) {
                double floor;int head;const double x=c.second.first,z=c.second.second;
                if(goto_column(cpu,home,x,z,oy,floor,head)) {
                    goto_place(cpu,g.label,home,x,floor,z,std::atan2(ox-x,oz-z),head,g.quiet,g.safe);return;
                }
            }
        }
        goto_refuse("no floor beside that object");return;
    }
    if(g.kind==GotoRequest::Point && g.air) {
        const int room=warp_cell(g.x,g.y,g.z);
        if(room<0){goto_refuse("that point is outside every room");return;}
        const double facing=g.face?goto_compass(g.degrees):yaw;
        goto_place(cpu,g.label,room,g.x,g.y+goto_offset,g.z,facing,0,g.quiet,g.safe);return;
    }
    if(g.kind==GotoRequest::Point) {
        // That column, then rings around it (a pickup or a ledge edge can
        // leave the exact column without a standing surface).
        bool inside=false;
        for(const int r:{0,256,512,768,1024,1536}) for(int k=0;k<(r?8:1);++k) {
            const double a=k*3.14159265358979/4,x=g.x+std::sin(a)*r,z=g.z+std::cos(a)*r;
            const int room=warp_cell(int32_t(x),g.y,int32_t(z));
            if(room<0)continue;
            inside=true;
            double floor;int head;
            if(!goto_column(cpu,room,x,z,g.y,floor,head) || std::fabs(floor-g.y)>4096)continue;
            const double facing=g.face?goto_compass(g.degrees):yaw;
            goto_place(cpu,g.label,room,x,floor,z,facing,head,g.quiet,g.safe);return;
        }
        goto_refuse(inside?"no floor near that point":"that point is outside every room");return;
    }
    int32_t lo[3],hi[3];
    if(!goto_room_box(g.room,lo,hi)){goto_refuse("no such room in this level (goto rooms)");return;}
    const double cx=(lo[0]+hi[0])/2.0,cz=(lo[2]+hi[2])/2.0;
    // Columns on the world grid (1024), nearest the center first.
    std::vector<std::pair<double,std::pair<double,double>>> cols;
    for(double x=lo[0]+512;x<hi[0];x+=1024) for(double z=lo[2]+512;z<hi[2];z+=1024)
        cols.push_back({(x-cx)*(x-cx)+(z-cz)*(z-cz),{x,z}});
    std::sort(cols.begin(),cols.end());
    if(cols.size()>48)cols.resize(48);
    for(auto& c:cols) {
        double floor;int head;const double x=c.second.first,z=c.second.second;
        if(goto_column(cpu,g.room,x,z,std::nan(""),floor,head)) {
            const double facing=g.face?goto_compass(g.degrees):goto_open_view(cpu,g.room,x,floor,z,yaw);
            goto_place(cpu,g.label,g.room,x,floor,z,facing,head,g.quiet,g.safe);return;
        }
    }
    goto_refuse("no standing point found in that room");
}
static void goto_update(CPUState* cpu) {
    duke_link_repair(cpu);   // D49H
    if(goto_fix_request.exchange(false) && goto_ready()) {
        const int before=goto_listed_room();
        const bool ok=goto_relink(cpu,"fix");
        char text[64];std::snprintf(text,sizeof text,ok?"Goto fix: Duke in room %d (was %d)":"Goto fix failed",psx_mod_read_byte(player+0x2e),before);
        input_notice(text);
    }
    if(const int n=goto_setpiece_n.exchange(-1);n>=0 && goto_ready()) {
        const uint32_t o=n<64?psx_mod_read_word(0x800d2550+4*n):0,cls=uint32_t(goto_setpiece_class.load());
        uint32_t head=0;
        if(o<0x80010000u || o>=0x801fff00u || !cls || cls>=128) std::fprintf(stderr,"[TTK goto] setpiece %d: no such object or class\n",n);
        else {
            const uint8_t was=psx_mod_read_byte(o+0x15);
            psx_mod_write_byte(o+0x15,uint8_t(cls));
            const bool ok=goto_call2(cpu,0x8001c6dc,psx_mod_read_word(0x800c5694),o,&head);
            if(ok && head)psx_mod_write_word(0x800c5694,head);
            std::fprintf(stderr,"[TTK goto] setpiece %d: object %08x type %u at %d %d %d class %u -> %u, state %u, listed %s\n",n,o,psx_mod_read_half(o+0x2c),
                (int32_t)psx_mod_read_word(o+4),(int32_t)psx_mod_read_word(o+8),(int32_t)psx_mod_read_word(o+12),was,cls,psx_mod_read_byte(o+0x35),ok && head?"yes":"no");
        }
    }
    const int turn=goto_turn.exchange(INT32_MIN);
    if(turn!=INT32_MIN && goto_ready()) {
        // "goto face": absolute compass degrees, or a relative turn (encoded +100000).
        const double a=turn>=100000-720 && turn<=100000+720?yaw+goto_compass(turn-100000):goto_compass(turn);
        yaw=std::remainder(a,2*3.14159265358979);
        psx_mod_write_half(player+0x1c,uint16_t(int(std::lround(yaw/(2*3.14159265358979)*4096))&4095));
        std::fprintf(stderr,"[TTK goto] facing %d\n",(int(std::lround(yaw*180/3.14159265358979))%360+360)%360);
    }
    GotoRequest g;
    {
        std::lock_guard<std::mutex> lock(goto_mutex);
        if(!goto_request.on){goto_settle=0;return;}
        if(goto_request.level>=0 && ttk::level_current()!=goto_request.level) {
            goto_settle=0;
            if(++goto_wait>goto_wait_frames){goto_request.on=false;goto_wait=0;goto_refuse("the level did not load");}
            return;
        }
        // A level just entered: let it run a second first (its objects and
        // enemies start, Duke lands at the level start).
        if(goto_request.level>=0 && ++goto_settle<60)return;
        g=goto_request;goto_request.on=false;goto_settle=0;goto_wait=0;
    }
    if(psx_mod_read_half(0x800be55c)){goto_refuse("Duke is dying");return;}
    if(!goto_ready() || psx_mod_read_word(0x800c27bc)!=1){goto_refuse("unavailable here (one-player gameplay only)");return;}
    goto_resolve(cpu,g);
    // A level entered for this goto starts as the game starts it: a pistol
    // start (Desert Eagle ammo +0x2d6, 200 from a new game, a savestate load
    // or another level, D61 tests). Say so loudly if one ever arrives without
    // it (the D53D lab arrivals, from a copy of a player save, did; not
    // reproduced here).
    if(g.level>=0 && !(int16_t)psx_mod_read_half(player+0x2d6)) {
        std::fprintf(stderr,"[TTK goto] warning: arrived in level %ld without pistol ammo\n",g.level);
        input_notice("Goto: arrived without the pistol");
    }
}

// Landmarks: "name level x y z [degrees]" or "name level room R [degrees]",
// '#' comments (recomp/assets/atlas/landmarks.txt; DNTTK_ATLAS_DIR overrides).
struct GotoLandmark {std::string name;long level=-1;bool room=false,none=false;int32_t x=0,y=0,z=0;int r=0,degrees=0;bool face=false;std::string note;};
static std::string goto_atlas_dir() {
    if(const char* e=std::getenv("DNTTK_ATLAS_DIR"); e && *e) return e;
    std::error_code ec;
    if(*TTK_ATLAS_DIR && std::filesystem::is_directory(TTK_ATLAS_DIR,ec)) return TTK_ATLAS_DIR;
    std::string dir="atlas";
    if(auto base=SDL_GetBasePath()) {
        dir=std::string(base)+"atlas";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    }
    return dir;
}
static std::vector<GotoLandmark> goto_landmarks() {
    std::vector<GotoLandmark> out;
    std::FILE* f=std::fopen((goto_atlas_dir()+"/landmarks.txt").c_str(),"r");
    if(!f)return out;
    char line[256];
    while(std::fgets(line,sizeof line,f)) {
        std::string note;
        if(char* h=std::strchr(line,'#')){note=h+1;*h=0;while(!note.empty() && (note.back()=='\n' || note.back()=='\r'))note.pop_back();
            while(!note.empty() && note.front()==' ')note.erase(0,1);}
        char name[40];long level;char a[16];
        GotoLandmark m;int used=0;
        if(std::sscanf(line,"%39s %ld %15s%n",name,&level,a,&used)<3)continue;
        m.name=name;m.level=level;m.note=note;
        if(!std::strcmp(a,"none")) {m.none=true;out.push_back(m);continue;}   // D61Y: a level with no end point
        if(!std::strcmp(a,"room")) {
            m.room=true;int deg;const int got=std::sscanf(line+used,"%d %d",&m.r,&deg);
            if(got<1)continue;
            if(got==2){m.face=true;m.degrees=deg;}
        } else {
            m.x=std::atoi(a);int deg;const int got=std::sscanf(line+used,"%d %d %d",&m.y,&m.z,&deg);
            if(got<2)continue;
            if(got==3){m.face=true;m.degrees=deg;}
        }
        out.push_back(m);
    }
    std::fclose(f);
    return out;
}

// A level's name for replies: the game's own, or for the hidden indices the
// community's (documentation/559): True Grit and Modern 4 are named XXX.
static std::string goto_level_name(long n) {
    switch(n) {
    case 4: return "TRUE GRIT (hidden)";
    case 13: return "MODERN 4 (hidden)";
    case 30: return "BOSS 4 (hidden)";
    default: break;
    }
    char title[48]={};ttk::level_title(unsigned(n),title,sizeof title);
    std::string t=title;
    if(goto_hidden_level(n))t+=" (hidden)";
    return t;
}
// D26D (user 2026-12-08): goto works by the game's internal index, plain
// numbers only ("goto 3"; goto list shows them); level takes the episode codes.
static std::string goto_label(long n) {return std::to_string(n);}
static bool goto_level_word(const std::string& s) {
    if(s.empty())return false;
    for(char c:s) if(!std::isdigit((unsigned char)c)) return false;
    return true;
}
static void goto_help(void (*say)(const char*)) {
    // D26L4: tabbed rows; the console lines them up (elastic tab stops).
    say("GOTO puts Duke anywhere, standing and ready. Examples:");
    say("  goto room 12\troom 12 of this level (goto rooms: how many)");
    say("  goto 3 room 12\troom 12 of level 3 (goto list: the levels by number)");
    say("  goto 3\tthe start of level 3 (goto list: the levels by number)");
    say("  goto gag-lava-south\ta saved spot (goto landmarks: the list)");
    say("  goto object 17\tbeside level object 17");
    say("  goto 45000 -300 -20600\ta map point x y z (goto 3 at x y z: in level 3)");
    say("Add to any of them:");
    say("  face 90\tface that compass direction (0 to 359)");
    say("  quiet\tinvisible for 8 seconds");
    say("  safe\tinvincible for 20 seconds");
    say("  air\twith x y z: exactly that point, in the air (for jetpack tests)");
    say("  goto end\tbeside this level's exit, facing it (a boss level: ends it)");
    say("Also: goto here (where Duke is), goto face 90 (turn now), goto fix");
    say("Hidden levels (cut levels, test maps, 2-player arenas): level force #N opens one; goto list shows them");
}
// D20L (second playtest): goto end finds the exit in the level's own code,
// so a level without a landmark (a later or custom one) needs no entry. Every
// exit is the game's exit call 0x80094a38(3) (note 620) in the level's
// overlay (loaded at 0x800ca968; its code ends before the object handler
// table, whose address the overlay stores at 0x800dd84c: what follows may be
// another level's leftover code). What gates the call says where the exit is:
// - Duke's room byte (+0x2e) against a number: an exit room (goto stands Duke
//   just outside it, facing in);
// - Duke's standing object (+0x17c) against an object slot (0x800d2550 + 4n):
//   an exit pad (beside it);
// - the enemies-left count (0x800d253c): the level ends when every enemy is
//   down (a boss level): goto end ends the level as that call does;
// - an object's own handler (table[object +0x19], which switches on the
//   object's slot, +0x34): an exit switch or object (beside it).
// Anything else found in the code but not placed: goto end ends the level.
struct GotoExit {enum Kind {None,Room,Pad,Object,Kill,Other} kind=None;int n=-1;};
static constexpr uint32_t goto_overlay=0x800ca968,goto_exit_call=0x80094a38,goto_objects=0x800d2550;
static bool goto_exit_jal(uint32_t a) {
    return psx_mod_read_word(a)==(0x0c000000u|((goto_exit_call&0x0fffffffu)>>2)) && psx_mod_read_word(a+4)==0x24040003u;   // jal; addiu a0,zero,3
}
static uint32_t goto_code_end() {
    const uint32_t t=psx_mod_read_word(0x800dd84c);
    return t>goto_overlay && t<0x800dd000u && !(t&3) ? t : 0;
}
// What gates the exit call at a: up to 16 instructions back.
static GotoExit goto_exit_gate(uint32_t a) {
    GotoExit e;e.kind=GotoExit::Other;
    bool standing=false,enemies=false;int room_reg=-1,slot=-1;int imm[32];for(int& v:imm)v=-1;
    for(uint32_t b=a-4,k=0;k<16 && b>=goto_overlay;b-=4,++k) {
        const uint32_t i=psx_mod_read_word(b),op=i>>26,rt=(i>>16)&31,rs=(i>>21)&31,lo=i&0xffff;
        if((op==0x20 || op==0x24) && lo==0x2e && room_reg<0) room_reg=int(rt);       // lb/lbu rt,0x2e(Duke)
        if(op==0x23 && lo==0x17c) standing=true;                                       // lw ,0x17c(Duke)
        if(op==0x23 && lo>=0x2550 && lo<0x2650 && slot<0) slot=int((lo-0x2550)/4);    // lw ,objects+4n
        if((op==0x21 || op==0x25) && lo==0x253c) enemies=true;                         // lh/lhu enemies left
        if(op==9 && rs==0 && imm[rt]<0) imm[rt]=int(lo);                               // addiu rt,zero,N
    }
    if(enemies) {e.kind=GotoExit::Kill;return e;}
    if(standing && slot>=0) {e.kind=GotoExit::Pad;e.n=slot;return e;}
    if(room_reg>=0) for(uint32_t b=a-4,k=0;k<16;b-=4,++k) {
        const uint32_t i=psx_mod_read_word(b),op=i>>26,rt=(i>>16)&31,rs=(i>>21)&31;
        if(op!=4 && op!=5) continue;   // beq/bne Duke's room, N
        const int other=int(rs)==room_reg?int(rt):int(rt)==room_reg?int(rs):-1;
        if(other>0 && imm[other]>=0) {e.kind=GotoExit::Room;e.n=imm[other];return e;}
    }
    return e;
}
// Whether handler h, for the object in slot `slot`, makes the exit call:
// the slot's case when the handler switches on +0x34 (lbu ,0x34; addiu ,-K;
// sltiu ,N; a jump table), else the whole function (to jr ra).
static bool goto_handler_exits(uint32_t h,uint32_t end,int slot) {
    if(h<goto_overlay || h>=end || (h&3)) return false;
    uint32_t from=h;int k_off=-1,count=-1;uint32_t table_hi=0,table=0;
    for(uint32_t b=h,k=0;k<40;b+=4,++k) {
        const uint32_t i=psx_mod_read_word(b),op=i>>26,lo=i&0xffff;
        if(op==0x24 && lo==0x34) k_off=0;
        else if(k_off==0 && op==9 && (lo&0x8000)) k_off=int(0x10000-lo);
        else if(k_off>0 && op==0x0b && count<0) count=int(lo);
        else if(count>0 && op==0x0f) table_hi=lo<<16;
        else if(table_hi && op==9) {table=table_hi+uint32_t(int32_t(int16_t(lo)));break;}
    }
    if(table && count>0 && k_off>0) {
        const int c=slot-k_off;
        if(c<0 || c>=count) return false;
        from=psx_mod_read_word(table+4u*uint32_t(c));
        if(from<goto_overlay || from>=end) return false;
        for(uint32_t b=from,k=0;k<160 && b<end;b+=4,++k) {
            const uint32_t i=psx_mod_read_word(b);
            if(goto_exit_jal(b)) return true;
            if((i>>26)==2 || i==0x03e00008u) return false;   // the case's j to the end, or jr ra
        }
        return false;
    }
    for(uint32_t b=from,k=0;k<800 && b<end;b+=4,++k) {
        if(goto_exit_jal(b)) return true;
        if(psx_mod_read_word(b)==0x03e00008u) return false;
    }
    return false;
}
static GotoExit goto_find_exit() {
    GotoExit best;
    const uint32_t end=goto_code_end();
    if(!end) return best;
    for(uint32_t a=goto_overlay;a<end;a+=4) {
        if(!goto_exit_jal(a)) continue;
        const GotoExit e=goto_exit_gate(a);
        if(best.kind==GotoExit::None || (best.kind==GotoExit::Other && e.kind!=GotoExit::Other) || (best.kind==GotoExit::Kill && (e.kind==GotoExit::Room || e.kind==GotoExit::Pad))) best=e;
    }
    if(best.kind==GotoExit::Room || best.kind==GotoExit::Pad) return best;
    const uint32_t table=end;
    for(int n=0;n<64;++n) {
        const uint32_t o=psx_mod_read_word(goto_objects+4u*uint32_t(n));
        if(o<0x80010000u || o>=0x801fff00u) continue;
        const uint32_t h=psx_mod_read_word(table+4u*psx_mod_read_byte(o+0x19));
        if(goto_handler_exits(h,end,psx_mod_read_byte(o+0x34))) {GotoExit e;e.kind=GotoExit::Object;e.n=n;return e;}
    }
    return best;
}
// D61Y developer: goto end open sets what a level's exit waits for, from the
// level's own state, before Duke goes there. Never gives a mission item.
// Null when done (what it set in `done`), else why it cannot.
static const char* goto_end_open(long level,std::string& done) {
    if(level>=21 && level<=26) {
        // Challenge stages: any exit pad works once enemies-left <= 0
        // (0x8009501c reads 0x800d253c; note 620).
        psx_mod_write_half(0x800d253c,0);done="the stage's enemies-left count (0)";return nullptr;
    }
    return "this level's exit conditions are not known to goto yet (goto end alone works)";
}
// D20L developer vista camera: frame a level-end (and title) shot from
// anywhere, above Duke's eye height too. The redraws draw the level from it
// (frame_replay.cpp, vista_camera.h) while the game runs on unchanged; Duke
// is left out of the picture. Moves are in world units, turns in degrees.
//
//   vista here                  start from Duke's own view
//   vista up|down|forward|back|left|right N
//   vista turn [+|-]DEG         yaw (compass, as goto face)
//   vista pitch DEG             absolute; positive looks down
//   vista at X Y Z YAW PITCH [ROOM]
//   vista sway on|off           Quake's idle sway (default on)
//   vista off | vista           off, or the current pose as a `vista at` line
//
// The eye's room: the smallest room box holding it (the camera's own room
// for `vista here`); `vista at` with a ROOM uses that one.
static int vista_room_at(const double e[3],int fallback) {
    const uint32_t count=psx_mod_read_word(goto_room_count);
    int best=-1;double volume=0;
    for(int r=0;count<=256 && r<int(count);++r) {
        int32_t lo[3],hi[3];
        if(!goto_room_box(r,lo,hi))continue;
        if(e[0]<lo[0] || e[0]>hi[0] || e[1]<lo[1] || e[1]>hi[1] || e[2]<lo[2] || e[2]>hi[2])continue;
        const double v=double(hi[0]-lo[0])*double(hi[1]-lo[1])*double(hi[2]-lo[2]);
        if(best<0 || v<volume){best=r;volume=v;}
    }
    return best>=0?best:fallback;
}
static void vista_say_pose(void (*say)(const char*),const ttk::VistaPose& v) {
    char text[200];
    std::snprintf(text,sizeof text,"vista at %.0f %.0f %.0f %.1f %.1f %d (level %d%s)",
        v.eye[0],v.eye[1],v.eye[2],v.yaw,v.pitch,v.room,ttk::level_current(),v.sway?"":", no sway");
    say(text);std::fprintf(stderr,"[TTK vista] %s\n",text);
}
// D20L: the level-end screen's spots, vistas.txt beside landmarks.txt: one
// line "level x y z yaw pitch room", '#' comments. Read at each use (a
// developer edits it while the game runs). D19AM: the title's own shots in
// title_vistas.txt, the same format.
static std::vector<ttk::VistaPose> vista_spots(int level,const char* file="vistas.txt") {
    std::vector<ttk::VistaPose> out;
    std::FILE* f=std::fopen((goto_atlas_dir()+"/"+file).c_str(),"r");
    if(!f)return out;
    char text[256];
    while(std::fgets(text,sizeof text,f)) {
        if(char* hash=std::strchr(text,'#'))*hash=0;
        int lv=-1,room=-1;double x,y,z,yaw,pitch;
        if(std::sscanf(text,"%d %lf %lf %lf %lf %lf %d",&lv,&x,&y,&z,&yaw,&pitch,&room)!=7 || lv!=level || room<0)continue;
        ttk::VistaPose v;v.on=true;v.eye[0]=x;v.eye[1]=y;v.eye[2]=z;v.yaw=yaw;v.pitch=std::clamp(pitch,-89.0,89.0);v.room=room;
        out.push_back(v);
    }
    std::fclose(f);
    return out;
}
// One of the level's spots at random (Quake picks among its first four);
// DNTTK_VISTA_SPOT=N (developer) takes spot N. False: the level has none.
bool vista_spot_pick(int level,VistaPose& out) {
    const auto spots=vista_spots(level);
    if(spots.empty())return false;
    static uint64_t seed=(uint64_t)std::chrono::steady_clock::now().time_since_epoch().count()|1;
    seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;
    size_t k=size_t(seed%spots.size());
    if(const char* e=std::getenv("DNTTK_VISTA_SPOT"); e && *e) k=size_t(std::clamp(std::atoi(e),0,int(spots.size())-1));
    out=spots[k];out.sway=true;
    return true;
}
// D19AM: every title shot of a level (title_vistas.txt), in the file's order.
std::vector<VistaPose> title_spot_list(int level) {
    auto spots=vista_spots(level,"title_vistas.txt");
    for(auto& v:spots) v.sway=true;
    return spots;
}
static bool vista_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strcmp(line,"vista") && std::strncmp(line,"vista ",6))return false;
    close=false;
    if(!input_modernized()) {say("Vista: Modernized profile only");return true;}
    if(!gameplay_context()) {say("Vista: start or load a game first");return true;}
    ttk::VistaPose v=ttk::vista_get();
    std::istringstream in(line+5);
    std::string w;in>>w;
    auto norm=[](double d){d=std::fmod(d,360.0);return d<0?d+360:d;};
    if(w.empty()) {
        if(!v.on){say("Vista off. vista here starts from Duke's view (help: vista help)");return true;}
        vista_say_pose(say,v);return true;
    }
    if(w=="help") {
        say("vista here | up/down/forward/back/left/right N | turn DEG | pitch DEG");
        say("vista at X Y Z YAW PITCH [ROOM] | sway on/off | off | vista (prints the pose)");
        say("vista spot [N]: this level's level-end spots (assets/atlas/vistas.txt)");
        say("vista title [N]: this level's title shots (assets/atlas/title_vistas.txt)");
        return true;
    }
    if(w=="off") {v.on=false;ttk::vista_set(v);say("Vista off");return true;}
    if(w=="spot" || w=="title") {
        const bool title=w=="title";
        const auto spots=vista_spots(ttk::level_current(),title?"title_vistas.txt":"vistas.txt");
        if(spots.empty()){say(title?"Vista: this level has no title shots in assets/atlas/title_vistas.txt"
                                   :"Vista: this level has no spots in assets/atlas/vistas.txt");return true;}
        int k=0;
        if(!(in>>k)) {
            char text[96];std::snprintf(text,sizeof text,"This level has %d %s: vista %s 0 to %d",int(spots.size()),
                title?"title shots":"level-end spots",title?"title":"spot",int(spots.size())-1);
            say(text);return true;
        }
        if(k<0 || k>=int(spots.size())){say("Vista: no such spot (vista spot or vista title lists them)");return true;}
        v=spots[size_t(k)];v.sway=true;ttk::vista_set(v);close=true;vista_say_pose(say,v);return true;
    }
    if(w=="sway") {
        std::string o;in>>o;
        if(o!="on" && o!="off"){say("Try: vista sway on (or off)");return true;}
        v.sway=o=="on";ttk::vista_set(v);if(v.on)vista_say_pose(say,v);else say(v.sway?"Vista sway on":"Vista sway off");return true;
    }
    if(w=="here") {
        for(int i=0;i<3;++i) v.eye[i]=(int32_t)psx_mod_read_word(camera+0x14+4*i);
        double f[3];for(int i=0;i<3;++i) f[i]=(int16_t)psx_mod_read_half(camera+12+2*i)/4096.0;
        v.yaw=norm(std::atan2(f[0],f[2])*180/3.14159265358979);
        v.pitch=std::asin(std::clamp(f[1],-1.0,1.0))*180/3.14159265358979;
        v.room=int(psx_mod_read_word(camera+0x90));
        if(v.room<0 || v.room>255) v.room=vista_room_at(v.eye,-1);
        v.on=v.room>=0;ttk::vista_set(v);
        if(!v.on){say("Vista: the eye's room is not known");return true;}
        close=true;vista_say_pose(say,v);return true;
    }
    if(w=="at") {
        double x,y,z,yaw,pitch;int room=-1;
        if(!(in>>x>>y>>z>>yaw>>pitch)){say("Try: vista at X Y Z YAW PITCH [ROOM]");return true;}
        if(!(in>>room)) room=-1;
        v.eye[0]=x;v.eye[1]=y;v.eye[2]=z;v.yaw=norm(yaw);v.pitch=std::clamp(pitch,-89.0,89.0);
        v.room=room>=0?room:vista_room_at(v.eye,-1);
        if(v.room<0){say("Vista: that point is in no room (give the room: vista at X Y Z YAW PITCH ROOM)");return true;}
        v.on=true;ttk::vista_set(v);close=true;vista_say_pose(say,v);return true;
    }
    if(!v.on){say("Vista off: vista here or vista at first");return true;}
    double n=0;
    if(!(in>>n)){say("Try: vista up 512 (help: vista help)");return true;}
    const double a=v.yaw*3.14159265358979/180,fx=std::sin(a),fz=std::cos(a);
    if(w=="up") v.eye[1]-=n;
    else if(w=="down") v.eye[1]+=n;
    else if(w=="forward"){v.eye[0]+=fx*n;v.eye[2]+=fz*n;}
    else if(w=="back"){v.eye[0]-=fx*n;v.eye[2]-=fz*n;}
    else if(w=="right"){v.eye[0]+=fz*n;v.eye[2]-=fx*n;}
    else if(w=="left"){v.eye[0]-=fz*n;v.eye[2]+=fx*n;}
    else if(w=="turn") v.yaw=norm(v.yaw+n);
    else if(w=="pitch") v.pitch=std::clamp(n,-89.0,89.0);
    else {say("Vista: not understood (vista help)");return true;}
    v.room=vista_room_at(v.eye,v.room);
    ttk::vista_set(v);vista_say_pose(say,v);return true;
}
static bool goto_console_command(const char* line,void (*say)(const char*),bool& close) {
    if(std::strcmp(line,"goto") && std::strncmp(line,"goto ",5))return false;
    if(!input_modernized()) {say("Goto: Modernized profile only (Vanilla is unchanged)");return true;}
    const char* rest=line[4]?line+5:"";
    while(*rest==' ')++rest;
    char reply[192];
    if(!*rest || !std::strcmp(rest,"help")) {goto_help(say);return true;}
    if(!std::strcmp(rest,"list")) {ttk::level_index_list(say);return true;}   // D26D: the levels by index
    if(!std::strcmp(rest,"landmarks")) {
        const auto marks=goto_landmarks();
        if(marks.empty()){say("No landmarks (assets/atlas/landmarks.txt)");return true;}
        say("Landmarks (goto NAME):");
        // D26L4: grouped by level, one aligned block (level, name, note).
        long last=-1;
        for(const auto& m:marks) {
            if(m.none)continue;
            char label[64]="";
            if(m.level!=last) {
                char title[48];
                if(ttk::level_title(unsigned(m.level),title,sizeof title))std::snprintf(label,sizeof label,"%s %s",goto_label(m.level).c_str(),title);
                else std::snprintf(label,sizeof label,"LEVEL %s",goto_label(m.level).c_str());
                last=m.level;
            }
            std::snprintf(reply,sizeof reply,"%s\t%s\t%s",label,m.name.c_str(),m.note.c_str());say(reply);
        }
        return true;
    }
    const long current=ttk::level_current();
    if(current<0) {say("Goto: start or load a game first");return true;}
    if(psx_mod_read_half(0x800be55c)) {say("Goto: Duke is dying - wait for the level to restart");return true;}   // identity is checked on arrival (the console pauses gameplay)
    if(!std::strcmp(rest,"here")) {
        const int32_t x=(int32_t)psx_mod_read_word(player+4),y=(int32_t)psx_mod_read_word(player+8),z=(int32_t)psx_mod_read_word(player+12);
        const int deg=(int(std::lround(yaw*180/3.14159265358979))%360+360)%360;
        const int listed=goto_listed_room(),cell=psx_mod_read_byte(player+0x2e);
        std::snprintf(reply,sizeof reply,"level %ld room %d at %d %d %d facing %d (landmark line: NAME %ld %d %d %d %d)%s",
                      current,cell,x,y,z,deg,current,x,y,z,deg,listed==cell?"":" - drawn by another room: type goto fix");
        say(reply);std::fprintf(stderr,"[TTK goto] here %s\n",reply);return true;
    }
    // D61Y: goto end - beside this level's exit, facing it (landmark end-N).
    if(!std::strcmp(rest,"end") || !std::strncmp(rest,"end ",4)) {
        bool open=false,quiet=false,safe=false;
        {char buf[96];std::snprintf(buf,sizeof buf,"%s",rest+3);
         for(char* t=std::strtok(buf," ");t;t=std::strtok(nullptr," ")) {
             if(!std::strcmp(t,"open"))open=true;else if(!std::strcmp(t,"quiet"))quiet=true;else if(!std::strcmp(t,"safe"))safe=true;
             else {say("Try: goto end, or goto end open (also sets the exit's conditions)");return true;}
         }}
        char key[24];std::snprintf(key,sizeof key,"end-%ld",current);
        const GotoLandmark* hit=nullptr;const auto marks=goto_landmarks();
        for(const auto& m:marks) if(spawn_same(m.name.c_str(),key)){hit=&m;break;}
        if(!hit || hit->none) {
            // D20L: no landmark: the exit as the level's own code has it.
            const GotoExit e=goto_find_exit();
            GotoRequest g;g.on=true;g.quiet=quiet;g.safe=safe;
            const char* what="";
            switch(e.kind) {
            case GotoExit::Room: g.kind=GotoRequest::Beside;g.room=e.n;what="outside the exit room";break;
            case GotoExit::Pad: g.kind=GotoRequest::Object;g.n=e.n;g.distance=900;what="beside the exit pad";break;
            case GotoExit::Object: g.kind=GotoRequest::Object;g.n=e.n;what="beside the exit (use it)";break;
            case GotoExit::Kill: g.kind=GotoRequest::End;what="the level ends when every enemy is down: ending it";break;
            case GotoExit::Other: g.kind=GotoRequest::End;what="its exit could not be placed: ending it";break;
            default: break;
            }
            if(e.kind==GotoExit::None) {
                std::snprintf(reply,sizeof reply,"Goto end: %s has no end point%s%s",goto_level_name(current).c_str(),
                              hit && !hit->note.empty()?": ":"",hit?hit->note.c_str():"");
                say(reply);return true;
            }
            std::snprintf(g.label,sizeof g.label,"the end of %s",goto_level_name(current).c_str());
            {std::lock_guard<std::mutex> lock(goto_mutex);goto_wait=0;goto_settle=0;goto_request=g;}
            std::snprintf(reply,sizeof reply,"Going to the end of %s (%s)",goto_level_name(current).c_str(),what);
            say(reply);
            std::fprintf(stderr,"[TTK goto] request end of level %ld: found exit kind %d n %d\n",current,int(e.kind),e.n);
            close=true;return true;
        }
        std::string opened;
        if(open) {
            const char* why=goto_end_open(current,opened);
            if(why){std::snprintf(reply,sizeof reply,"Goto end open: %s",why);say(reply);return true;}
        }
        GotoRequest g;g.on=true;g.quiet=quiet;g.safe=safe;g.face=hit->face;g.degrees=hit->degrees;
        if(hit->room){g.kind=GotoRequest::Room;g.room=hit->r;}
        else {g.kind=GotoRequest::Point;g.x=hit->x;g.y=hit->y;g.z=hit->z;}
        std::snprintf(g.label,sizeof g.label,"the end of %s",goto_level_name(current).c_str());
        {std::lock_guard<std::mutex> lock(goto_mutex);goto_wait=0;goto_settle=0;goto_request=g;}
        std::snprintf(reply,sizeof reply,"Going to the end of %s%s%s%s",goto_level_name(current).c_str(),
                      !hit->note.empty()?" (":"",hit->note.c_str(),!hit->note.empty()?")":"");
        say(reply);
        if(!opened.empty()){std::snprintf(reply,sizeof reply,"Opened: %s",opened.c_str());say(reply);}
        std::fprintf(stderr,"[TTK goto] request end of level %ld%s\n",current,open?" (open)":"");
        close=true;return true;
    }
    if(!std::strncmp(rest,"setpiece ",9)) {   // D17CB lab (developer): start level object N with class C
        int n=-1,c=0;
        if(std::sscanf(rest+9,"%d %d",&n,&c)!=2 || n<0 || n>=64 || c<=0 || c>=128){say("Usage: goto setpiece N CLASS (developer: start level object N as a script does)");return true;}
        goto_setpiece_class.store(c);goto_setpiece_n.store(n);say("Starting the set piece (see the log)");close=true;return true;
    }
    if(!std::strcmp(rest,"fix")) {   // relink Duke into the room he stands in (a save from an old warp)
        goto_fix_request.store(true);say("Relinking Duke to the room he stands in");close=true;return true;
    }
    if(!std::strcmp(rest,"rooms")) {
        const uint32_t rooms=psx_mod_read_word(goto_room_count);
        std::snprintf(reply,sizeof reply,"Level %s has rooms 0-%u (goto room R); Duke is in room %u",goto_label(current).c_str(),rooms?rooms-1:0,psx_mod_read_byte(player+0x2e));
        say(reply);return true;
    }
    if(!std::strncmp(rest,"face ",5)) {   // "goto face N": turn now (with a target after it, a goto)
        const char* v=rest+5;char* end=nullptr;const long d=std::strtol(v,&end,10);
        if(end!=v && !*end) {
            if(d<-720 || d>720){say("Try: goto face 90 (a compass direction), or goto face +45 to turn");return true;}
            goto_turn.store(*v=='+' || *v=='-'?int(100000+d):int(d));
            say("Turning");return true;
        }
    }
    // Words: optional level number, then room/object/point/landmark; face N,
    // quiet and safe anywhere.
    char buf[160];std::snprintf(buf,sizeof buf,"%s",rest);
    std::vector<std::string> w;
    for(char* t=std::strtok(buf," ");t;t=std::strtok(nullptr," "))w.push_back(t);
    GotoRequest g;g.on=true;
    auto number=[](const std::string& s,long& v){char* e=nullptr;v=std::strtol(s.c_str(),&e,10);return !s.empty() && !*e;};
    long v;
    // The extras may stand anywhere in the line: face N, quiet, safe.
    for(size_t k=0;k<w.size();) {
        if(w[k]=="air"){g.air=true;w.erase(w.begin()+long(k));continue;}
        if(w[k]=="quiet" || w[k]=="safe"){(w[k]=="quiet"?g.quiet:g.safe)=true;w.erase(w.begin()+long(k));continue;}
        if(w[k]=="face" && k+1<w.size() && number(w[k+1],v)){g.face=true;g.degrees=int(v);w.erase(w.begin()+long(k),w.begin()+long(k)+2);continue;}
        if(w[k]=="face"){say("Try: goto room 12 face 90 (a compass direction, 0 to 359)");return true;}
        ++k;
    }
    const bool facing_word=g.face;
    size_t i=0;
    if(w.empty()) {say("Goto: where to? Type goto help for examples");return true;}
    if(!w.empty() && (w[0][0]=='#' || ttk::level_parse(w[0].c_str())>=0)) {   // D26D: a level code or #N here
        say("Goto takes a level number: goto 3 (goto list shows them). Codes go to level: level e1l4");return true;
    }
    // "goto N": the start of level N (its internal index), as level select.
    if(w.size()==1 && goto_level_word(w[0])) {
        number(w[0],v);
        if(v<0 || v>31){say("Goto: no such level. Type goto list for the numbers");return true;}
        if(v==current){std::snprintf(reply,sizeof reply,"Already in level %s. Try goto room 12, or goto rooms",goto_label(v).c_str());say(reply);return true;}
        if(goto_hidden_level(v)) {   // D26D: hidden levels open only with level force #N
            std::snprintf(reply,sizeof reply,"Goto: %ld %s: type level force #%ld to open it",v,goto_level_name(v).c_str(),v);say(reply);return true;
        }
        if(const char* refusal=ttk::level_travel(v,false)) {
            std::snprintf(reply,sizeof reply,"Goto: cannot travel now: %s",refusal);say(reply);return true;
        }
        std::snprintf(reply,sizeof reply,"Traveling to level %s %s...",goto_label(v).c_str(),goto_level_name(v).c_str());say(reply);
        std::fprintf(stderr,"[TTK goto] request level %ld start\n",v);
        close=true;return true;
    }
    const bool lead=w.size()>=2 && goto_level_word(w[0]) && (w[1]=="room" || w[1]=="object" || w[1]=="at");
    if(lead) {
        number(w[0],g.level);i=1;
        if(g.level<0 || g.level>31){say("Goto: no such level. Type goto list for the numbers");return true;}
    }
    if(i<w.size() && w[i]=="at")++i;   // "goto L at X Y Z": a point in another level
    std::snprintf(g.label,sizeof g.label,"%s",rest);
    if(i<w.size() && w[i]=="room") {
        if(i+1>=w.size() || !number(w[i+1],v)){say("Try: goto room 12, or goto 3 room 12 (goto rooms: how many)");return true;}
        g.kind=GotoRequest::Room;g.room=int(v);
        if(i+2<w.size()){if(!number(w[i+2],v) || facing_word){say("Try: goto room 12 face 90");return true;}g.face=true;g.degrees=int(v);}
    } else if(i<w.size() && w[i]=="object") {
        if(i+1>=w.size() || !number(w[i+1],v)){say("Try: goto object 17, or goto 3 object 17");return true;}
        g.kind=GotoRequest::Object;g.n=int(v);
        if(i+2<w.size() && number(w[i+2],v))g.distance=int(std::clamp(v,200L,4000L));
        if(i+3<w.size() && number(w[i+3],v) && !facing_word){g.face=true;g.degrees=int(v);}
    } else if(w.size()-i>=3 && number(w[i],v)) {
        long x,y,z;
        if(!number(w[i],x) || !number(w[i+1],y) || !number(w[i+2],z)){say("Try: goto 45000 -300 -20600 (x y z)");return true;}
        g.kind=GotoRequest::Point;g.x=int32_t(x);g.y=int32_t(y);g.z=int32_t(z);
        if(i+3<w.size() && number(w[i+3],v) && !facing_word){g.face=true;g.degrees=int(v);}
    } else if(w.size()-i==1) {
        bool found=false;
        for(const auto& m:goto_landmarks()) if(spawn_same(m.name.c_str(),w[i].c_str())) {
            found=true;g.level=m.level;
            if(!facing_word){g.face=m.face;g.degrees=m.degrees;}
            if(m.room){g.kind=GotoRequest::Room;g.room=m.r;}
            else {g.kind=GotoRequest::Point;g.x=m.x;g.y=m.y;g.z=m.z;}
            break;
        }
        if(!found){std::snprintf(reply,sizeof reply,"Goto: no landmark '%s'. Type goto landmarks for the list",w[i].c_str());say(reply);return true;}
    } else {say("Goto: not understood. Type goto help for examples");return true;}
    if(g.level==current)g.level=-1;
    if(g.level>=0) {
        if(goto_hidden_level(g.level)) {   // D26D: open it with level force #N first, then goto inside it
            std::snprintf(reply,sizeof reply,"Goto: %ld %s: type level force #%ld first, then goto inside it",g.level,goto_level_name(g.level).c_str(),g.level);say(reply);return true;
        }
        if(const char* refusal=ttk::level_travel(g.level,false)) {
            std::snprintf(reply,sizeof reply,"Goto: cannot travel now: %s",refusal);say(reply);return true;
        }
        std::snprintf(reply,sizeof reply,"Traveling to level %s %s, then %s...",goto_label(g.level).c_str(),goto_level_name(g.level).c_str(),g.label);say(reply);
    } else {
        std::snprintf(reply,sizeof reply,"Going to %s...",g.label);say(reply);
    }
    {std::lock_guard<std::mutex> lock(goto_mutex);goto_wait=0;goto_settle=0;goto_request=g;}
    std::fprintf(stderr,"[TTK goto] request %s\n",rest);
    close=true;
    return true;
}
// D26L2 (console_syntax.cpp): the run-time names the highlighter colors. A
// word only begins a name while it is still being typed (prefix).
static int console_name_match(const std::string& word,const char* name,bool prefix) {
    const size_t n=std::strlen(name);
    if(word.size()>n)return 0;
    for(size_t i=0;i<word.size();++i)if(std::tolower((unsigned char)word[i])!=std::tolower((unsigned char)name[i]))return 0;
    return word.size()==n ? 1 : prefix ? 2 : 0;
}
int console_spawn_name(const std::string& rest,bool prefix) {
    int best=0;
    for(const auto& item:spawn_items)best=std::max(best,console_name_match(rest,item.name,prefix)==1?3:console_name_match(rest,item.name,prefix));
    for(const auto& c:spawn_crystals)best=std::max(best,console_name_match(rest,c.name,prefix)==1?3:console_name_match(rest,c.name,prefix));
    return best==3 ? 1 : best;
}
// D26L tab completion: what spawn can create here, as the items list shows it
// (level keys, loaded models); outside play, every name.
void console_spawn_names(std::vector<std::string>& out) {
    const bool play=input_modernized() && psx_mod_read_half(0x800bcbb0)==1 && psx_mod_read_half(0x800ce1b0)==2;
    const unsigned level=play ? psx_mod_read_word(0x800be570) : 0;
    for(const auto& item:spawn_items)
        if(!play || ((item.level<0 || unsigned(item.level)==level) && spawn_model_ready(item.type)))out.push_back(item.name);
    for(const auto& c:spawn_crystals)
        if(!play || (spawn_crystal_level(level) && spawn_model_ready(c.type)))out.push_back(c.name);
}
void console_landmark_names(std::vector<std::string>& out) {
    for(const auto& m:goto_landmarks())out.push_back(m.name);
}
int console_landmark_name(const std::string& word,bool prefix) {
    // landmarks.txt is read again at most every two seconds (the console
    // classifies every visible row each time it redraws).
    static std::vector<std::string> names;
    static uint32_t read_at;
    static bool read;
    const uint32_t now=SDL_GetTicks();
    if(!read || now-read_at>2000) {
        names.clear();
        for(const auto& m:goto_landmarks())names.push_back(m.name);
        read=true;read_at=now;
    }
    int best=0;
    for(const auto& n:names){const int m=console_name_match(word,n.c_str(),prefix);if(m==1)return 1;best=std::max(best,m);}
    return best;
}
