// D57W: a light beam's top fits the opening it shines from. Included by
// prop_lights.cpp (after build_stands; same block, same swap).
//
// The game's light beam (prop type 574, model 1075 on GOLD AND GUNS: a
// translucent truncated pyramid, its top 2048 x 1062 at model y -1486, its
// foot 4136 x 3466 at +1486) hangs under the skylight of room 1. As placed,
// its top is 22 units off the shaft in x, 47 in z, 38 too wide in z and 84
// above the lowest rim, so the beam (depth-tested since D17BX) comes out of
// the sloping cave roof up to about 95 units outside the rim on two sides
// and on the rim on the others: an uneven light outline round the hole.
//
// The fit, from the level's own geometry: from the beam's axis, at its top's
// height (and up to 1024 above, for a beam hanging lower), the nearest
// vertical wall of the room in +x, -x, +z and -z bounds the shaft. Each top
// corner goes into that corner of the shaft, inset beam_inset units, at the
// height where the shaft's walls end at that corner (the rim), so the beam's
// cross-section at the mouth is the mouth. The foot moves with the top's
// center and keeps its size, so the beam stays upright. Accepted only when
// the shaft is within a quarter of the top's own size (a correction, not
// another hole). A model copy in the D57B block is drawn instead of the
// model (prop_mesh_swap, host path only); guest RAM, logic and Vanilla are
// unchanged. Developer: DNTTK_BEAM_FIT=0 keeps the beam as built;
// DNTTK_PROP_LIGHT_TRACE=1 reports the fit.
constexpr uint16_t beam_type=574;
constexpr int beam_inset=4;
bool beams_enabled() {const char* e=std::getenv("DNTTK_BEAM_FIT");return !(e && e[0]=='0');}
struct WallTri {double v[3][3];int axis;};   // axis 0: a wall in an x plane, 2: in a z plane
// The room's vertical, axis-aligned wall triangles.
void room_walls(uint32_t room,std::vector<WallTri>& out) {
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(room>=rooms) return;
    const uint32_t a=table+88*room;
    const double org[3]={(double)(int32_t)psx_mod_read_word(a),(double)(int32_t)psx_mod_read_word(a+4),(double)(int32_t)psx_mod_read_word(a+8)};
    const unsigned n=psx_mod_read_byte(a+0x32);const uint32_t list=psx_mod_read_word(a+0x40);
    if(!n || list<0x80010000u || list>0x80200000u-n*4 || (list&3)) return;
    for(unsigned i=0;i<n;++i) {
        const uint32_t piece=psx_mod_read_word(list+4*i);
        if(piece<0x80010000u || piece>0x801f0000u || (piece&3)) continue;
        const unsigned count=psx_mod_read_half(piece+0x14);
        if(!count || count>2048 || piece+0x1c+8*count>0x80200000u) continue;
        uint32_t cursor=piece+psx_mod_read_word(piece+0x18);
        if(cursor<0x80010000u || cursor>0x801ffff0u) continue;
        auto corner=[&](unsigned idx,double c[3]) {
            const uint32_t w0=psx_mod_read_word(piece+0x1c+8*idx);
            c[0]=org[0]+(int16_t)(((w0&0xff)<<10)&0xffff);c[1]=org[1]+(int16_t)((((w0>>8)&0xff)<<7)&0xffff);c[2]=org[2]+(int16_t)((((w0>>16)&0xff)<<10)&0xffff);
        };
        for(unsigned guard=0;guard<=256;++guard) {
            const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
            const uint32_t type=header&0xffff,m=header>>16;
            if(type==0xff || (type!=0x60 && type!=0x61) || !m || m>4096 || cursor+m*8>0x80200000u) break;
            for(uint32_t k=0;k<m;++k,cursor+=8) {
                const uint32_t word=psx_mod_read_word(cursor);const unsigned nc=type==0x60?3u:4u;
                unsigned idx[4];bool ok=true;
                for(unsigned j=0;j<nc;++j) {idx[j]=(word>>(8*j))&0xff;ok&=idx[j]<count;}
                if(!ok) continue;
                for(unsigned t=0;t<(nc==4?2u:1u);++t) {   // a GT4 is the triangles 0 1 2 and 1 3 2
                    WallTri w{};
                    const unsigned tri[2][3]={{idx[0],idx[1],idx[2]},{idx[1],idx[3],idx[2]}};
                    for(unsigned j=0;j<3;++j) corner(tri[t][j],w.v[j]);
                    const bool in_x=w.v[0][0]==w.v[1][0] && w.v[0][0]==w.v[2][0];
                    const bool in_z=w.v[0][2]==w.v[1][2] && w.v[0][2]==w.v[2][2];
                    if(in_x==in_z) continue;   // not a wall, or degenerate
                    w.axis=in_x?0:2;out.push_back(w);
                }
            }
        }
    }
}
// Does the wall triangle cover the point (u along the wall, y) in its plane?
bool wall_covers(const WallTri& w,double u,double y) {
    const int a=w.axis==0?2:0;
    auto side=[&](int p,int q) {return (u-w.v[q][a])*(w.v[p][1]-w.v[q][1])-(w.v[p][a]-w.v[q][a])*(y-w.v[q][1]);};
    const double d1=side(0,1),d2=side(1,2),d3=side(2,0);
    return !((d1<0 || d2<0 || d3<0) && (d1>0 || d2>0 || d3>0));
}
struct BeamFit {uint32_t mesh;int16_t top[4][3];int16_t foot_dx,foot_dz;int16_t top_y,foot_y;bool ok;};
// The fit of one beam object; false when its shaft is not found.
bool fit_beam(uint32_t o,uint32_t room,const std::vector<WallTri>& walls,BeamFit& f) {
    const uint32_t mesh=psx_mod_read_word(o+0x44);
    if(mesh<0x80010000u || mesh>0x801ffff0u || (mesh&3)) return false;
    const unsigned nv=psx_mod_read_byte(mesh+6);const uint32_t vp=psx_mod_read_word(mesh+0x10);
    if(nv!=8 || vp<0x80010000u || vp>0x801fff00u) return false;
    // Model space: the top is the four corners at the least y, the foot the four at the most.
    int16_t v[8][3];int16_t lo=INT16_MAX,hi=INT16_MIN;
    for(unsigned i=0;i<8;++i) {for(int k=0;k<3;++k) v[i][k]=(int16_t)psx_mod_read_half(vp+8*i+2*k);lo=std::min(lo,v[i][1]);hi=std::max(hi,v[i][1]);}
    int tops=0,feet=0;double tx0=1e9,tx1=-1e9,tz0=1e9,tz1=-1e9;
    for(auto& c:v) {
        if(c[1]==lo) {++tops;tx0=std::min<double>(tx0,c[0]);tx1=std::max<double>(tx1,c[0]);tz0=std::min<double>(tz0,c[2]);tz1=std::max<double>(tz1,c[2]);}
        else if(c[1]==hi) ++feet;
    }
    if(tops!=4 || feet!=4 || hi<=lo) return false;
    // Placement: axis-aligned yaws only (0 here; 2048 turns x and z).
    const int yaw=(int16_t)psx_mod_read_half(o+0x1c)&4095;
    if(yaw!=0 && yaw!=2048) return false;
    const double sgn=yaw?-1.0:1.0;
    double p[3];for(int k=0;k<3;++k) p[k]=(int32_t)psx_mod_read_word(o+4+4*k);
    const double top_y=p[1]+lo,w_half=(tx1-tx0)/2,d_half=(tz1-tz0)/2;
    // The shaft: the nearest wall each way from the axis, at the top's height or above.
    double bx0=0,bx1=0,bz0=0,bz1=0,ys=0;bool found=false;
    for(int step=0;step<=8 && !found;++step) {
        ys=top_y-128.0*step;
        double best[4]={-1e18,1e18,-1e18,1e18};   // -x, +x, -z, +z
        for(const WallTri& w:walls) {
            const double plane=w.v[0][w.axis];
            const double u=w.axis==0?p[2]:p[0],along=w.axis==0?p[0]:p[2];
            if(!wall_covers(w,u,ys)) continue;
            const int i=(w.axis==0?0:2)+(plane>along?1:0);
            if(plane>along) best[i]=std::min(best[i],plane); else best[i]=std::max(best[i],plane);
        }
        if(best[0]<-1e17 || best[1]>1e17 || best[2]<-1e17 || best[3]>1e17) continue;
        bx0=best[0];bx1=best[1];bz0=best[2];bz1=best[3];
        const double sw=(bx1-bx0)/2,sd=(bz1-bz0)/2;   // yaw 0 or 2048: the top's width stays along x
        found=std::fabs(sw-w_half)<=w_half/4 && std::fabs(sd-d_half)<=d_half/4;
    }
    if(!found) return false;
    // The rim at each corner: where the shaft's walls end, going down.
    auto rim_at=[&](double x,double z) {
        double y=-1e18;
        for(const WallTri& w:walls) {
            const double plane=w.v[0][w.axis];
            if(w.axis==0 ? (plane!=bx0 && plane!=bx1) : (plane!=bz0 && plane!=bz1)) continue;
            for(const auto& c:w.v) if(c[0]==x && c[2]==z && c[1]>=ys-4096 && c[1]<=ys+1024) y=std::max(y,c[1]);
        }
        return y>-1e17 ? y : top_y;
    };
    const double cx=(bx0+bx1)/2,cz=(bz0+bz1)/2;
    unsigned ti=0;
    for(unsigned i=0;i<8;++i) if(v[i][1]==lo) {
        // This corner's side of the shaft, by its model position turned into the world.
        const double wx=p[0]+sgn*v[i][0],wz=p[2]+sgn*v[i][2];
        const double x=wx<cx?bx0:bx1,z=wz<cz?bz0:bz1;
        const double y=rim_at(x,z);
        const double ix=x+(x<cx?beam_inset:-beam_inset),iz=z+(z<cz?beam_inset:-beam_inset);
        f.top[ti][0]=(int16_t)std::lround(sgn*(ix-p[0]));f.top[ti][1]=(int16_t)std::lround(y-p[1]);f.top[ti][2]=(int16_t)std::lround(sgn*(iz-p[2]));++ti;
    }
    // The foot follows the top's center (model space).
    const double mcx=(tx0+tx1)/2,mcz=(tz0+tz1)/2;
    f.foot_dx=(int16_t)std::lround(sgn*(cx-p[0])-mcx);f.foot_dz=(int16_t)std::lround(sgn*(cz-p[2])-mcz);
    f.mesh=mesh;f.top_y=lo;f.foot_y=hi;f.ok=true;
    if(std::getenv("DNTTK_PROP_LIGHT_TRACE"))
        std::fprintf(stderr,"[TTK prop light] light beam %08x room %u at %.0f %.0f %.0f: shaft x %.0f..%.0f z %.0f..%.0f (top was x %.0f..%.0f z %.0f..%.0f y %.0f), rim %.0f %.0f %.0f %.0f\n",
            o,room,p[0],p[1],p[2],bx0,bx1,bz0,bz1,p[0]+sgn*tx0,p[0]+sgn*tx1,p[2]+sgn*tz0,p[2]+sgn*tz1,top_y,
            p[1]+f.top[0][1],p[1]+f.top[1][1],p[1]+f.top[2][1],p[1]+f.top[3][1]);
    return true;
}
void build_beams(uint32_t& used,uint32_t& count) {
    if(!prop_stand_block || !beams_enabled()) return;
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    if(!rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3)) return;
    std::vector<BeamFit> fits;std::vector<uint32_t> bad;   // per model; a model two beams disagree on keeps its shape
    for(uint32_t r=0;r<rooms;++r) {
        std::vector<WallTri> walls;bool walls_read=false;
        for(uint32_t head_at:{0x48u,0x4cu}) {
            uint32_t node=psx_mod_read_word(table+88*r+head_at);
            for(unsigned guard=0;node && guard<1024;++guard) {
                if(node<0x80010000u || node>0x801ffff0u || (node&3)) break;
                const uint32_t o=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
                if(o<0x80010000u || o>0x801fff00u || (o&3) || psx_mod_read_byte(o+0x14)!=1 || psx_mod_read_half(o+0x2c)!=beam_type) continue;
                if(!walls_read) {room_walls(r,walls);walls_read=true;}
                BeamFit f{};
                if(!fit_beam(o,r,walls,f)) {bad.push_back(psx_mod_read_word(o+0x44));continue;}
                bool known=false;
                for(BeamFit& g:fits) if(g.mesh==f.mesh) {known=true;if(std::memcmp(g.top,f.top,sizeof f.top) || g.foot_dx!=f.foot_dx || g.foot_dz!=f.foot_dz) bad.push_back(f.mesh);}
                if(!known) fits.push_back(f);
            }
        }
    }
    for(const BeamFit& f:fits) {
        if(std::find(bad.begin(),bad.end(),f.mesh)!=bad.end() || count>=6) continue;
        const unsigned nv=psx_mod_read_byte(f.mesh+6);const uint32_t vp=psx_mod_read_word(f.mesh+0x10);
        const uint32_t bytes=0x18+nv*8+nv*4+16;   // header, corners, the color words after them
        if(used+bytes>prop_stand_block_size) break;
        const uint32_t copy=prop_stand_block+used,verts=copy+0x18;used+=(bytes+15)&~15u;
        for(uint32_t i=0;i<0x18;i+=4) psx_mod_write_word(copy+i,psx_mod_read_word(f.mesh+i));
        psx_mod_write_word(copy+0x10,verts);   // the face list stays the model's own
        for(uint32_t i=0;i<nv*12+16;i+=4) psx_mod_write_word(verts+i,psx_mod_read_word(vp+i));
        unsigned ti=0;
        for(unsigned i=0;i<nv;++i) {
            const int16_t y=(int16_t)psx_mod_read_half(vp+8*i+2);
            if(y==f.top_y && ti<4) {for(int k=0;k<3;++k) psx_mod_write_half(verts+8*i+2*k,(uint16_t)f.top[ti][k]);++ti;}
            else if(y==f.foot_y) {
                psx_mod_write_half(verts+8*i,(uint16_t)(int16_t)((int16_t)psx_mod_read_half(vp+8*i)+f.foot_dx));
                psx_mod_write_half(verts+8*i+4,(uint16_t)(int16_t)((int16_t)psx_mod_read_half(vp+8*i+4)+f.foot_dz));
            }
        }
        psx_mod_write_word(prop_stand_block+8+8*count,f.mesh);psx_mod_write_word(prop_stand_block+12+8*count,copy);++count;
        if(std::getenv("DNTTK_PROP_LIGHT_TRACE")) std::fprintf(stderr,"[TTK prop light] light beam model %08x fitted (copy %08x)\n",f.mesh,copy);
    }
}
