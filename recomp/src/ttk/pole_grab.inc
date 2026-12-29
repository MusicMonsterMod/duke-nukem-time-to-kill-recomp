// D08AH10 for chains, poles and climbing walls: with GRAB AUTO or AUTO CLIMB a direction held at one in the air
// catches it as it does a ladder (air_grab.inc, whose rules these are). With E held the original acquisition
// 0x80055208 always took them (type flags 0x400 and 0x100, note 122); AUTO never asked it, since its look only knew
// plain ladders. The catch stays the original's; this finds the target. HOLD KEY does not come here.
//  * The object Duke has just let go of is no target until he lands or holds another, so a leap from one chain to
//    the next needs no wait and never takes the first again. Nothing behind it is asked for either: the original
//    would take the nearer one.
//  * A climbing wall is built of many panels: after letting go of one, no panel is a target until the direction has
//    been let go or turned off the wall, or Duke has landed.
struct GrabColumn {GrabFace face;double side=0;bool wall=false;double left=1e9;};   // left: how far the one just let go of is, if pushed at
static PSX_RL uint32_t grab_column_object; PSX_RL_COPY(grab_column_object)   // asked for by the last look
static PSX_RL uint32_t grab_left_object; PSX_RL_COPY(grab_left_object)       // the last one held, this flight
static PSX_RL bool grab_wall_left; PSX_RL_COPY(grab_wall_left)
static bool climb_wall_object(uint32_t flags);   // climb_catch.inc
// Does it reach down to a floor beside it?
static bool pole_foot(const colview::Collision<GuestCol>& col,double x,double z,double bottom,double half) {
    colview::Layer l[16];
    for(const double side:{-1.0,1.0})for(const bool across:{false,true}) {
        const double d=side*(half+160);const int n=col.layers(int32_t(across?x:x+d),int32_t(across?z+d:z),l,16);
        for(int i=0;i<n;++i)if(l[i].floor<=bottom+256 && l[i].floor>=bottom-512)return true;
    }
    return false;
}
// D08AK8: a pole that stands on the ground can be walked up to, so by itself (own) it is caught only
// when he goes at it, not by it; one over a drop as before.
static constexpr double pole_near_edge=60;
// D08AK9: one already asked for this flight stays asked for while the weapon goes away (0.2 s and
// more for a two-handed one, he is beside the pole by then): the wider edge, and up to 70 degrees off.
static constexpr double pole_kept_facing=0.35;
static PSX_RL uint32_t grab_column_kept; PSX_RL_COPY(grab_column_kept)
static bool grab_column(const GrabScan& s,Vec2 dir,double reach,GrabColumn& out,bool other,bool own) {
    bool found=false;
    const uint32_t left=grab_left_object;
    const colview::Collision<GuestCol> col(s.mem,s.at);
    if(!col.sane())return false;
    const double y=(int32_t)psx_mod_read_word(player+8);
    auto clear=[&](double x,double z) {
        const double a[3]={s.px,y,s.pz},b[3]={x,y,z};double t;
        return col.ray(a,b,t)==0;
    };
    auto keep=[&](uint32_t object,Vec2 toward,double dist,double side,double top,double bottom,bool wall) {
        out.face={};out.face.toward=toward;out.face.dist=out.face.along=dist;out.face.top=top;out.face.bottom=bottom;out.face.object=object;
        out.side=side;out.wall=wall;found=true;
    };
    for(const uint32_t object:s.columns) {
        const uint32_t flags=object_type_flags(object);
        if(pole_object(flags)) {
            PoleAxis axis;int16_t b[8];
            if(!pole_axis(object,axis) || !ladder_box(object,b))continue;
            const double half=std::min(b[4]-b[0],b[6]-b[2])/2.0,yaw=(psx_mod_read_half(object+0x1c)&4095)*tau/4096;
            const bool kept=object==grab_column_kept,street=own && !kept && axis.bottom>=(int32_t)psx_mod_read_word(player+0x1c8)-256 && pole_foot(col,axis.x,axis.z,axis.bottom,half);
            const PoleAim aim=pole_aim(axis.x-s.px,axis.z-s.pz,dir.x,dir.z,half,yaw,other,street?pole_near_edge:pole_aim_edge,kept?pole_kept_facing:pole_aim_facing);
            if(street) {
                const double vx=(int32_t)psx_mod_read_word(player+0x1f4),vz=(int32_t)psx_mod_read_word(player+0x1fc),v=std::hypot(vx,vz);
                if(v>1500 && !pole_aim(axis.x-s.px,axis.z-s.pz,vx/v,vz/v,half,yaw,other,pole_aim_edge).ok)continue;
            }
            if(aim.ok && object==left) {out.left=aim.dist;continue;}
            if(!aim.ok || aim.dist>reach || (found && aim.dist>=out.face.dist))continue;
            const double k=(half+48)/(aim.dist+half);        // to just before it
            if(aim.dist>112 && !clear(axis.x+(s.px-axis.x)*k,axis.z+(s.pz-axis.z)*k))continue;
            keep(object,{aim.x,aim.z},aim.dist,0,axis.top,axis.bottom,false);
        } else if(climb_wall_object(flags) && object!=left) {
            // The face of its box that looks at Duke: a flat panel has two, the corner blocks of level 7 four.
            int16_t b[8];if(!ladder_box(object,b))continue;
            const double a=(psx_mod_read_half(object+0x1c)&4095)*tau/4096,wx=b[4]-b[0],wz=b[6]-b[2];
            const Vec2 u{std::cos(a),-std::sin(a)},v{std::sin(a),std::cos(a)};
            const double lx=(b[0]+b[4])/2.0,lz=(b[2]+b[6])/2.0,oy=(int32_t)psx_mod_read_word(object+8);
            const double cx=(int32_t)psx_mod_read_word(object+4)+lx*u.x+lz*v.x,cz=(int32_t)psx_mod_read_word(object+12)+lx*u.z+lz*v.z;
            const double top=oy+std::min(b[1],b[5]),bottom=oy+std::max(b[1],b[5]);
            for(int f=0;f<4;++f) {
                const Vec2 axis=f<2?v:u;const double sign=f&1?-1:1,width=f<2?wx:wz,depth=(f<2?wz:wx)/2;
                if(width<128)continue;
                const Vec2 in{axis.x*sign,axis.z*sign};
                const double fx=cx-in.x*depth,fz=cz-in.z*depth;
                const WallAim aim=wall_aim(fx-s.px,fz-s.pz,dir.x,dir.z,in.x,in.z,width/2);
                if(!aim.ok || aim.dist>reach || (found && aim.dist>out.face.dist+1))continue;
                if(found && aim.dist>=out.face.dist-1) {
                    // The next panel of the same wall: one from top to bottom.
                    if(out.wall && std::abs(aim.side)<=std::abs(out.side)+1) {
                        out.face.top=std::min(out.face.top,top);out.face.bottom=std::max(out.face.bottom,bottom);
                    }
                    continue;
                }
                const double x=s.px+in.z*aim.side,z=s.pz-in.x*aim.side;
                if(aim.dist>64 && !clear(x+in.x*(aim.dist-48),z+in.z*(aim.dist-48)))continue;
                keep(object,in,aim.dist,aim.side,top,bottom,true);
            }
        }
    }
    return found;
}
// Once per player update: what he holds, and in the air (mode 9) what he held last.
static void grab_column_left(unsigned mode,unsigned last) {
    if(mode!=9)grab_column_kept=0;
    if(mode!=9) {grab_left_object=mode==3?psx_mod_read_word(player+0x17c):0;grab_wall_left=false;}
    else if(last==3 && grab_left_object && climb_wall_object(object_type_flags(grab_left_object)))grab_wall_left=true;
}
