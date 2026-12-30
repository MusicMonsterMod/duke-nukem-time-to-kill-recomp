// D08AH8 high jump by itself (DNTTK_HIGH_LEDGES=auto, Modernized with JUMP
// manual only; unset or "original" is the original).
// A walking or running jump leaves the ground low (98, 103, 104: apexes 463 and
// 590) and only the standing jump 97 is high (1076). Pushing at a ledge, crate
// or ladder that the low jump's hands cannot reach and the high jump's can,
// with E held (or GRAB automatic), Duke takes the high jump with the push
// (D08AH3) instead. Every other jump keeps its own arc: no such target ahead,
// a lower one first, a gap in the floor on the way, or no E.
//
// The level is read from its own collision (note 617: columns of floor and
// ceiling layers), and the crates and ladders from the room lists. Nothing is
// written here; whether Duke really catches is the original's decision.

// Hands above the feet at a catch: the root (507 above the feet), the reach's
// probe point (200 above that) and the D08X retry's lift (480).
static constexpr double reach_hands=1187;
static constexpr double reach_mantle_top=0x4c0;     // ledge_reach_mantle: a crate's top over the feet
enum class GrabStop {none,gap,solid,face};   // what the look along dir met first
struct GrabFace {
    GrabStop stop=GrabStop::none;
    double along=0;       // to there along dir
    double dist=0;        // to the face, square on
    Vec2 toward{0,0};     // square at the face
    double top=0,bottom=0;
    bool crate=false;
    uint32_t object=0;    // the ladder, or the crate
};
// The room lists' solid objects near Duke, read once per scan.
struct GrabBlock {PushBounds box;uint32_t object;bool climb;};
// columns: the chains, poles and climbing walls among them (a wall panel is flat, so it is no block).
static void grab_blocks(double px,double pz,double reach,std::vector<GrabBlock>& out,std::vector<uint32_t>& columns) {
    out.clear();columns.clear();
    const uint32_t rooms=psx_mod_read_word(0x800da454),count=psx_mod_read_word(0x800da47c);
    if(!count || count>256 || rooms<0x80010000u || rooms>0x80200000u-count*88)return;
    for(unsigned room=0;room<count;++room) {
        uint32_t node=psx_mod_read_word(rooms+88*room+0x48);
        for(unsigned n=0;node && n<1024;++n) {
            if(node<0x80010000u || node>0x801ffff0u || (node&3))break;
            const uint32_t other=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            if(other<0x80010000u || other>0x801ffff0u || (other&3) || other==player)continue;
            if(std::abs((int32_t)psx_mod_read_word(other+4)-px)>reach+2048 || std::abs((int32_t)psx_mod_read_word(other+12)-pz)>reach+2048)continue;
            const uint32_t flags=object_type_flags(other);
            if(flags&0x500u)columns.push_back(other);
            if(!flags || (flags&8))continue;
            for(unsigned i=0,boxes=object_box_count(other);i<boxes;++i) {
                PushBounds q;if(push_bounds(other,q,i))out.push_back({q,other,(flags&object_mantle)!=0});
            }
        }
    }
}
struct GrabScan {
    GuestCol mem;
    uint32_t at=0;
    double px=0,pz=0,feet=0;
    double step=256;      // a rise up to this is walked over, not a face
    double low=0;         // a top no higher than this over the floor before it is no face either (D08AK8)
    std::vector<GrabBlock> blocks;
    std::vector<uint32_t> columns;
    bool open(double reach) {
        at=psx_mod_read_word(0x800da348);
        if(at<0x80010000u || at>0x801ff000u || (at&3))return false;
        mem.col=at;
        px=(int32_t)psx_mod_read_word(player+4);pz=(int32_t)psx_mod_read_word(player+12);
        feet=(int32_t)psx_mod_read_word(player+8)+stand_offset;
        grab_blocks(px,pz,reach,blocks,columns);
        return true;
    }
};
enum class GrabSpot {open,gap,face,solid};
// What Duke's body meets at (x, z) with his feet where they are: open space, a
// floor more than 768 below (D08L's large drop), a face with a top to grab, or
// something with none. floor and ceiling: the open layer's.
static GrabSpot grab_spot(const GrabScan& s,const colview::Collision<GuestCol>& col,double x,double z,double& top,const GrabBlock** crate,double& floor) {
    *crate=nullptr;
    colview::Layer l[16];const int n=col.layers(int32_t(x),int32_t(z),l,16);
    if(!n)return GrabSpot::solid;
    floor=1e9;
    for(int i=0;i<n;++i)if(l[i].ceiling<=s.feet-880 && l[i].floor>=s.feet-s.step) {floor=l[i].floor;break;}
    if(floor>1e8) {
        // Lowest first: the first floor above the feet with standing room.
        for(int i=0;i<n;++i)if(l[i].floor<s.feet-s.step && l[i].floor-l[i].ceiling>=1000) {top=l[i].floor;return GrabSpot::face;}
        return GrabSpot::solid;
    }
    for(const GrabBlock& b:s.blocks) {
        if(x<b.box.x0 || x>b.box.x1 || z<b.box.z0 || z>b.box.z1)continue;
        if(b.box.y0>=s.feet-s.step || b.box.y1<=s.feet-880) {if(b.box.y0>=s.feet-s.step && b.box.y0<floor)floor=b.box.y0;continue;}
        if(!b.climb)return GrabSpot::solid;
        top=b.box.y0;*crate=&b;return GrabSpot::face;
    }
    return floor>s.feet+768?GrabSpot::gap:GrabSpot::open;
}
// The first face along dir within reach (measured along dir), its top and the
// way square at it. gaps: a gap on the way ends the search.
static bool grab_face(const GrabScan& s,Vec2 dir,double reach,bool gaps,GrabFace& out) {
    const colview::Collision<GuestCol> col(s.mem,s.at);
    if(!col.sane())return false;
    double start=1e9;   // the floor under Duke
    // Distance along dir from a start moved sideways, -1 without a face.
    auto along=[&](double side,double limit,double& top,const GrabBlock*& crate)->double {
        const double ox=s.px+dir.z*side,oz=s.pz-dir.x*side;
        // The floor before each place: a top hardly over it (a curb, a stair, a
        // low box) is ground to come. What stands behind it is measured from
        // there once it is deep enough to stand on.
        double last=0,floor=1e9,ground=1e9,ledge=1e9,ledge_at=0;
        auto low=[&](double t) {return s.low>0 && ground<1e8 && ground-t<=s.low;};
        auto spot=[&](double at,double& t,const GrabBlock** c) {
            const double x=ox+dir.x*at,z=oz+dir.z*at;
            GrabSpot k=grab_spot(s,col,x,z,t,c,floor);
            if(k!=GrabSpot::face || !low(t))return k;
            // What stands on the low top is in his way as anything else is.
            for(int again=0;again<4;++again) {
                const GrabBlock* on=nullptr;
                for(const GrabBlock& b:s.blocks)
                    if(x>=b.box.x0 && x<=b.box.x1 && z>=b.box.z0 && z<=b.box.z1 && b.box.y0<t-s.step && b.box.y1>t-880 && (!on || b.box.y0>on->box.y0))on=&b;
                if(!on)break;
                if(!on->climb)return GrabSpot::solid;
                t=on->box.y0;*c=on;
                if(!low(t))return GrabSpot::face;
            }
            floor=t;*c=nullptr;return GrabSpot::open;
        };
        auto advance=[&](double d) {
            if(ground>1e8 || floor>=ground) {ground=floor;ledge=1e9;return;}
            if(std::abs(floor-ledge)>2) {ledge=floor;ledge_at=d;}
            if(d-ledge_at>=160)ground=ledge;
        };
        if(s.low>0) {
            // Coming down across a curb his feet are under its top for an update:
            // he is over it already, and it is the ground here, not a face.
            const GrabSpot k=spot(0,top,&crate);
            if(k==GrabSpot::open || k==GrabSpot::gap)ground=floor;
            else if(k==GrabSpot::face && s.feet-top<=s.low)ground=top;
            else ground=start;
            if(!side)start=ground;
        }
        for(double d=48;d<=limit;d+=48) {
            const GrabSpot k=spot(d,top,&crate);
            if(k==GrabSpot::solid || (k==GrabSpot::gap && gaps)) {
                if(!side)out.stop=k==GrabSpot::gap?GrabStop::gap:GrabStop::solid,out.along=d;
                return -1;
            }
            if(k==GrabSpot::face) {
                double a=last,b=d;
                for(int i=0;i<4;++i) {
                    const double m=(a+b)/2;double t=0;const GrabBlock* c=nullptr;
                    const GrabSpot q=spot(m,t,&c);
                    if(q==GrabSpot::face || q==GrabSpot::solid)b=m;else a=m;
                }
                return b;
            }
            last=d;advance(d);
        }
        return -1;
    };
    double top=0;const GrabBlock* crate=nullptr;
    const double d=along(0,reach,top,crate);
    if(d<0)return false;
    out.stop=GrabStop::face;out.along=d;
    // The face's own direction from a second point beside the first.
    Vec2 toward=dir;
    for(double side:{96.0,-96.0}) {
        double t=0;const GrabBlock* c=nullptr;const double e=along(side,reach+200,t,c);
        if(e<0 || std::abs(e-d)>400 || std::abs(t-top)>200)continue;
        const double tx=dir.x*(e-d)+dir.z*side,tz=dir.z*(e-d)-dir.x*side,len=std::hypot(tx,tz);
        Vec2 nrm{tz/len,-tx/len};
        if(nrm.x*dir.x+nrm.z*dir.z<0)nrm={-nrm.x,-nrm.z};
        toward=nrm;break;
    }
    const double facing=toward.x*dir.x+toward.z*dir.z;
    if(facing<0.7)return false;                         // within 45 degrees
    out.toward=toward;out.dist=d*facing;out.top=top;out.crate=crate!=nullptr;out.object=crate?crate->object:0;out.bottom=s.feet;
    return true;
}
// The nearest plain ladder along dir: its panel within reach (square on), the
// way there within 45 degrees of dir, Duke in front of its width, and nothing
// of the level between them at his height.
static bool grab_ladder(const GrabScan& s,Vec2 dir,double reach,GrabFace& out) {
    bool found=false;
    auto test=[&](uint32_t object) {
        int16_t b[8];LadderPanel pa;
        if(!ladder_box(object,b) || !ladder_panel(object,b,pa) || pa.half<64 || pa.half>1024)return false;
        const double rx=s.px-pa.cx,rz=s.pz-pa.cz,normal=rx*pa.nx+rz*pa.nz,side=normal>0?-1:1,dist=std::abs(normal);
        const Vec2 toward{side*pa.nx,side*pa.nz};
        const double facing=toward.x*dir.x+toward.z*dir.z;
        if(dist>reach || dist<40 || facing<0.7 || (found && dist>=out.dist))return false;
        // Where dir meets the panel, or, from close, where he is.
        const double lateral=rx*pa.tx+rz*pa.tz,drift=dist/facing*(dir.x*pa.tx+dir.z*pa.tz);
        if(std::min(std::abs(lateral),std::abs(lateral+drift))>pa.half+120)return false;
        const colview::Collision<GuestCol> col(s.mem,s.at);
        const double inside=std::clamp(lateral,-pa.half,pa.half),y=(int32_t)psx_mod_read_word(player+8);
        const double a[3]={s.px,y,s.pz},b0[3]={pa.cx+pa.tx*inside-toward.x*48,y,pa.cz+pa.tz*inside-toward.z*48};
        double t;
        if(dist>64 && (!col.sane() || col.ray(a,b0,t)!=0))return false;
        out.along=dist/facing;
        out.toward=toward;out.dist=dist;out.top=pa.top;out.bottom=pa.bottom;out.crate=false;out.object=object;found=true;
        return false;
    };
    uint32_t node=psx_mod_read_word(player+0x220);
    for(int guard=0;node && guard<64;++guard) {
        if(node<0x80010000u || node>=0x80200000u || (node&3))break;
        const uint32_t object=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
        if(plain_ladder(object_type_flags(object)))test(object);
    }
    if(!found)ladder_far_rooms(test);
    return found;
}
static bool grab_climb() {return stand_setting("DNTTK_GRAB","climb");}   // D24W5: auto, and from the ground
static bool grab_auto() {return stand_setting("DNTTK_GRAB","auto") || grab_climb();}
static bool high_ledges_auto() {return stand_setting("DNTTK_HIGH_LEDGES","auto");}
static constexpr double high_reach=1200,high_apex=1076,high_climb=0.73,high_low_walk=463,high_low_run=590,high_margin=60;
static unsigned high_jumps,high_checks;
static double high_last_rise,high_last_dist;
static bool high_last_ladder;
// Would the low jump (its apex) miss what the high one can take?
static bool high_ledge_ahead(Vec2 dir,double low) {
    GrabScan s;if(!s.open(high_reach))return false;
    s.feet=(int32_t)psx_mod_read_word(player+0x1c8);   // the floor he leaves: the takeoff crouch lowers his root
    GrabFace face,ladder;
    const bool wall=grab_face(s,dir,high_reach,true,face);
    const bool rungs=grab_ladder(s,dir,high_reach,ladder);
    bool take=false,panel=false;double rise=0,dist=0;
    if(wall) {
        const double hands=face.crate?reach_mantle_top:reach_hands;
        rise=s.feet-face.top;dist=face.dist;
        take=rise>low+hands-high_margin && rise<=high_apex+hands-high_margin;
    }
    // A gap, a wall or a face before the ladder: not its jump.
    const bool open=grab_way_open(face.stop!=GrabStop::none,face.along,ladder.along,high_reach);
    if(rungs && !take && open) {
        rise=s.feet-ladder.bottom;dist=ladder.dist;panel=true;
        take=rise>low+reach_hands-high_margin && rise<=high_apex+reach_hands-high_margin;
    }
    if(std::getenv("DNTTK_TRAVERSAL_TRACE"))
        std::fprintf(stderr,"ttk-high-ledge wall=%d top=%.0f dist=%.0f ladder=%d rise=%.0f low=%.0f take=%d\n",wall,s.feet-face.top,face.dist,rungs,rise,low,take);
    if(take) {high_last_rise=rise;high_last_dist=dist;high_last_ladder=panel;}
    return take;
}
// First airborne update of a directional or running jump (0x8003ebf4, ra
// 0x80055934, mode 9 after 0): the high jump instead, by its own initializer,
// with this flight's heading at no more than the push's speed.
static void high_ledge_takeoff(CPUState* cpu,const InputFrame& f) {
    const unsigned animation=psx_mod_read_half(player+0x60);
    if(!high_ledges_auto() || (animation!=98 && animation!=103 && animation!=104) || !f.active || f.held[original_aim] ||
       f.held[crouch] || !(f.move_x || f.move_y) || !(f.held[interact] || grab_auto()) || walk_hold || delayed_takeoff ||
       (psx_mod_read_word(player+0x224)&0x241u))return;
    ++high_checks;
    const Vec2 wish=momentum_steers(f)?takeoff_intent:movement(view_yaw(),f.move_x,f.move_y);   // D08AM: the way it left
    const double length=std::hypot(wish.x,wish.z);
    if(length<0.3)return;
    const Vec2 dir{wish.x/length,wish.z/length};
    if(!high_ledge_ahead(dir,animation==98?high_low_walk:high_low_run))return;
    const double vx=(int32_t)psx_mod_read_word(player+0x1f4),vz=(int32_t)psx_mod_read_word(player+0x1fc);
    // From a stand he pushes off from rest, as every standing jump does.
    double speed=animation==98?0:std::min(std::hypot(vx,vz),stand_push_pace);
    // Nothing stops him at a ladder's panel: not past it before his hands are up.
    // The original arc takes longer to bring them there than the quick one.
    const double share=std::clamp((high_last_rise-reach_hands)/high_apex,0.0,1.0);
    const double secs=standing_jump_quick()?0.3:std::max(0.3,0.05+high_climb*(1-std::sqrt(1-share)));
    if(high_last_ladder)speed=std::min(speed,stand_approach_speed(high_last_dist,200,secs,stand_push_pace*stand_ticks/1024,stand_push_t90)*1024/stand_ticks);
    if(!original_call(cpu,0x8003e2d0,97))return;
    psx_mod_write_half(player+0x60,97);psx_mod_write_half(player+0x68,0);psx_mod_write_half(player+0x6a,0);
    psx_mod_write_word(player+0x224,psx_mod_read_word(player+0x224)&~reach_armed);
    flight_valid=false;
    stand_jump_begin(dir.x*speed,dir.z*speed,true);stand.high=true;
    ++high_jumps;
}
static const char* high_ledge_debug_json() {
    static char buffer[192];
    std::snprintf(buffer,sizeof buffer,"{\"auto\":%s,\"checks\":%u,\"jumps\":%u,\"rise\":%.0f,\"dist\":%.0f}",high_ledges_auto()?"true":"false",
        high_checks,high_jumps,high_last_rise,high_last_dist);
    return buffer;
}
