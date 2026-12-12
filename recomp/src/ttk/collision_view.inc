// D17BT1 part A: the `collision` developer view (Modernized, Polymorph).
// Included by near_clip.cpp inside its namespace, after scene_glows.
//
// The game never collides with what it draws (note 617 1.9): faces can be
// drawn and not solid, or solid and not drawn. This view draws the level's
// collision over the picture, from the .COL in guest RAM (*0x800da348) with
// the D17BT decode (collision_view.h):
//   - walls: a red fence (Duke's feet to a step's height, 256) on every cell
//     edge a walking Duke cannot cross from that floor (no cell beyond, a
//     rise over 256); orange where only the headroom (880) stops him; split
//     cells' diagonals by the same rule;
//   - floors: each cell's outline at its floor height, by height against
//     Duke's floor (green level, toward pale white above, toward blue below);
//     the floor flags as a cross over the cell: trigger 0x02 magenta,
//     moving 0x08 cyan, the LEVEL 5 bits 0x10 orange and 0x20 white;
//   - the movement probe's last hit (player +0x184, normal +0x194): a
//     yellow cross with its normal.
// Thin ribbons (gouraud quads with host depth, test only: nearer scene
// geometry hides them, they never hide it) in a near ordering slot, so they
// draw after the world. Off by default; the console command is not saved,
// has no binding and is in no menu. It reads only: collision, movement and
// guest memory are untouched, and with the view off it costs one test an
// image.
//
// Console: collision [on|off|walls|floors|all]. Developer environment
// DNTTK_COLLISION_VIEW=walls|floors|all starts it on (offscreen tests).
// DNTTK_COLLISION_VIEW_TRACE=1: counts on stderr.

// The mode travels to the redraw workers as a live setting (live_env.h, in
// memory only, never saved): DNTTK_COLLISION_VIEW off|walls|floors|all.
int collision_view_mode() {
    const char* e=ttk_live_env("DNTTK_COLLISION_VIEW");
    if(!e) return 0;
    return !std::strcmp(e,"walls")?1:!std::strcmp(e,"floors")?2:(!std::strcmp(e,"all") || !std::strcmp(e,"on") || !std::strcmp(e,"1"))?3:0;
}
// The frame's camera, whatever the lighting and draw distance (host_visibility.inc).
bool cv_cam_valid=false;double cv_m[9],cv_eye[3];
uint32_t cv_serial=~0u;
uint64_t cv_images=0,cv_quads=0,cv_dropped=0;

struct GuestCol {
    bool column(int k,uint32_t* cells,int* n,uint32_t* entries) const {
        const uint32_t c=col+0x2c+8u*(uint32_t)k;
        const uint32_t p=psx_mod_read_word(c);const int nc=(int16_t)psx_mod_read_half(c+4);
        if(nc<=0) {*n=0;return true;}
        if(p<0x80010000u || p>0x801ffff0u || nc>256) return false;
        *cells=p;*n=nc;*entries=p+2u*(uint32_t)nc;return true;
    }
    uint8_t u8(uint32_t a) const {return psx_mod_read_byte(a);}
    int16_t s16(uint32_t a) const {return (int16_t)psx_mod_read_half(a);}
    int32_t s32(uint32_t a) const {return (int32_t)psx_mod_read_word(a);}
    uint32_t col=0;
};

struct CvSeg { double a[3],b[3]; uint32_t color; float width; double dist; };

void cv_world_to_view(const double w[3],double v[3]) {
    const double d[3]={w[0]-cv_eye[0],w[1]-cv_eye[1],w[2]-cv_eye[2]};
    for(int k=0;k<3;++k) v[k]=(cv_m[3*k]*d[0]+cv_m[3*k+1]*d[1]+cv_m[3*k+2]*d[2])/4096.0;
}
// One ribbon: the segment's two ends pushed apart on screen by width pixels.
bool cv_ribbon(Frame& f,const CvSeg& s) {
    double a[3],b[3];cv_world_to_view(s.a,a);cv_world_to_view(s.b,b);
    constexpr double near_z=24;
    if(a[2]<near_z && b[2]<near_z) return false;
    if(a[2]<near_z || b[2]<near_z) {   // cut at the near plane
        double* p=a[2]<near_z?a:b;const double* q=a[2]<near_z?b:a;
        const double t=(near_z-p[2])/(q[2]-p[2]);
        for(int k=0;k<3;++k) p[k]+=(q[k]-p[k])*t;
    }
    const double h=f.g.h;
    const double sa[2]={h*a[0]/a[2],h*a[1]/a[2]},sb[2]={h*b[0]/b[2],h*b[1]/b[2]};
    double dx=sb[0]-sa[0],dy=sb[1]-sa[1];const double len=std::hypot(dx,dy);
    if(len<1e-6) {dx=1;dy=0;} else {dx/=len;dy/=len;}
    const double nx=-dy*s.width*0.5,ny=dx*s.width*0.5;
    const double c[4][3]={{a[0]-nx*a[2]/h,a[1]-ny*a[2]/h,a[2]},{a[0]+nx*a[2]/h,a[1]+ny*a[2]/h,a[2]},
                          {b[0]-nx*b[2]/h,b[1]-ny*b[2]/h,b[2]},{b[0]+nx*b[2]/h,b[1]+ny*b[2]/h,b[2]}};
    const size_t first=f.verts.size();
    for(const auto& v:c) f.verts.push_back(project_view(f.g,v));
    Poly p{};p.count=4;p.actor=false;p.textured=false;p.two_sided=true;p.glow=true;
    p.command=0x30000000u;p.depth_test_only=true;p.depth_scale=0.996;
    p.native_order=true;p.native_slot=viewmodel_slot+1;
    for(unsigned j=0;j<4;++j) {p.idx[j]=(int)(first+j);p.colors[j]=s.color;}
    draw(f,p);
    return true;
}
uint32_t cv_height_color(int32_t floor,int32_t feet) {
    // y grows down: d > 0 above Duke's floor.
    const double d=std::clamp((feet-floor)/1536.0,-1.0,1.0);
    double r,g,b;
    if(d>=0) {r=40+170*d;g=150+80*d;b=40+170*d;}   // toward pale white above
    else {r=40;g=150+40*d;b=40-190*d;}             // toward blue below
    auto c=[](double v){return (uint32_t)std::clamp((int)std::lround(v),0,255);};
    return c(r)|c(g)<<8|c(b)<<16;
}
void collision_view(CPUState* cpu) {
    const int mode=collision_view_mode();
    if(!mode || cv_serial==image_serial) return;
    cv_serial=image_serial;
    static const bool why=std::getenv("DNTTK_COLLISION_VIEW_TRACE")!=nullptr;
    if(why) {static unsigned k;if(k++%120==0) std::fprintf(stderr,"[TTK collision view] image %u camera %d col %08x\n",image_serial,(int)cv_cam_valid,psx_mod_read_word(0x800da348u));}
    if(!cv_cam_valid || !input_modernized()) return;
    constexpr uint32_t player=0x800d7198u;
    const uint32_t at=psx_mod_read_word(0x800da348u);
    if(at<0x80010000u || at>0x801f0000u || (at&3)) return;
    GuestCol mem;mem.col=at;
    const colview::Collision<GuestCol> col(mem,at);
    if(!col.sane()) return;
    Frame f{};if(!begin(f,cpu,false)) return;
    f.scene=true;
    ++cv_images;
    const auto cv_t0=std::chrono::steady_clock::now();
    const int32_t feet=(int32_t)psx_mod_read_word(player+0x204);
    const double ex=cv_eye[0],ez=cv_eye[2];
    const int ecx=(int)std::floor((ex-col.lo[0])/1024.0),ecz=(int)std::floor((ez-col.lo[2])/1024.0);
    // The segments depend on the eye's cell, Duke's floor and the mode: they
    // are built again when one changes, else every 8 images (moving floors),
    // so redraws mostly only draw them.
    static std::vector<CvSeg> segs;
    static uint32_t key_at=0,key_age=0;static int key_cx=1<<30,key_cz=0,key_mode=0;static int32_t key_feet=0;
    const bool rebuild=key_at!=at || key_cx!=ecx || key_cz!=ecz || key_mode!=mode || key_feet!=feet || ++key_age>=8;
    if(rebuild) {
    key_at=at;key_cx=ecx;key_cz=ecz;key_mode=mode;key_feet=feet;key_age=0;
    segs.clear();
    auto add=[&](double ax,double ay,double az,double bx,double by,double bz,uint32_t color,float width) {
        CvSeg s{{ax,ay,az},{bx,by,bz},color,width,0};
        const double mx=(ax+bx)/2-ex,mz=(az+bz)/2-ez;s.dist=mx*mx+mz*mz;
        segs.push_back(s);
    };
    constexpr int wall_r=7,floor_r=5;
    constexpr double lift=6;      // off the surface, toward the open side
    constexpr uint32_t red=0x2020ff,orange=0x1890ff;
    colview::Layer la[16];
    // Walls: each cell's four edges in quarter pieces, each piece tested
    // from every standable layer of this side; equal neighbors merged.
    if(mode&1) for(int cz=ecz-wall_r;cz<=ecz+wall_r;++cz) for(int cx=ecx-wall_r;cx<=ecx+wall_r;++cx) {
        if(!col.stack(cx,cz)) continue;
        const int32_t x0=col.lo[0]+cx*1024,z0=col.lo[2]+cz*1024;
        // edges: 0 low z, 1 high z, 2 low x, 3 high x; t along the edge.
        for(int edge=0;edge<4;++edge) {
            struct Run {bool on=false;colview::Block kind;int32_t y0,y1;int t0,t1;uint32_t entry;} run;
            auto flush=[&](){
                if(!run.on) return;
                const bool zedge=edge<2;
                const double fixed=zedge?(z0+(edge==1?1024:0)+(edge==1?-lift:lift)):(x0+(edge==3?1024:0)+(edge==3?-lift:lift));
                const uint32_t c=run.kind==colview::Block::low?orange:red;
                auto P=[&](int t,double y,double* o){if(zedge){o[0]=x0+t;o[2]=fixed;}else{o[0]=fixed;o[2]=z0+t;}o[1]=y;};
                double a[3],b[3],a2[3],b2[3];
                P(run.t0,run.y0-lift,a);P(run.t1,run.y1-lift,b);P(run.t0,run.y0-colview::step_up,a2);P(run.t1,run.y1-colview::step_up,b2);
                add(a[0],a[1],a[2],b[0],b[1],b[2],c,1.0f);
                add(a2[0],a2[1],a2[2],b2[0],b2[1],b2[2],c,0.7f);
                add(a[0],a[1],a[2],a2[0],a2[1],a2[2],c,0.7f);
                add(b[0],b[1],b[2],b2[0],b2[1],b2[2],c,0.7f);
                run.on=false;
            };
            for(int layer=0;layer<16;++layer) {
                run.on=false;
                bool any=false;
                for(int piece=0;piece<4;++piece) {
                    const int t=piece*256+128;
                    int32_t ix,iz,ox,oz;
                    if(edge<2) {ix=x0+t;ox=ix;iz=edge?z0+1023:z0;oz=edge?z0+1024:z0-1;}
                    else {iz=z0+t;oz=iz;ix=edge==3?x0+1023:x0;ox=edge==3?x0+1024:x0-1;}
                    const int n=col.layers(ix,iz,la,16);
                    if(layer>=n) {flush();continue;}
                    any=true;
                    const colview::Layer& L=la[layer];
                    if(L.floor-L.ceiling<colview::headroom) {flush();continue;}
                    const colview::Block k=col.walk(ox,oz,L.floor);
                    if(k==colview::Block::open) {flush();continue;}
                    // the floor at the piece's two ends, on this side of the edge
                    const int ta=piece*256,tb=piece*256+256;
                    auto fl=[&](int tt){const int c=std::clamp(tt,1,1022);
                        return edge<2?col.height(x0+c,iz,L.entry,true):col.height(ix,z0+c,L.entry,true);};
                    const int32_t ya=fl(ta),yb=fl(tb);
                    // one fence along a flat run of equal pieces; sloped pieces stay apart
                    if(run.on && run.kind==k && run.entry==L.entry && run.t1==ta && run.y0==run.y1 && run.y1==ya && ya==yb) {run.t1=tb;continue;}
                    flush();
                    run.on=true;run.kind=k;run.entry=L.entry;run.y0=ya;run.y1=yb;run.t0=ta;run.t1=tb;
                }
                flush();
                if(!any) break;
            }
        }
        // The diagonal of a split cell: each triangle's layers toward the other.
        const uint32_t e0=col.stack(cx,cz);
        if(psx_mod_read_byte(e0+6)&0x80) {
            const bool anti=(psx_mod_read_byte(e0+6)>>5)&1;   // split on x + z = 1024
            for(int side=0;side<2;++side) {
                for(int piece=0;piece<4;++piece) {
                    const int t=piece*256+128;
                    // a point on the diagonal, nudged into this side's triangle and across
                    const int32_t dx=x0+t,dz=anti?z0+1024-t:z0+t;
                    const int s1=side?-1:1;
                    const int32_t ix=anti?dx-2*s1:dx+2*s1,iz=dz-2*s1;
                    const int32_t ox=anti?dx+2*s1:dx-2*s1,oz=dz+2*s1;
                    const int n=col.layers(ix,iz,la,16);
                    for(int l=0;l<n;++l) {
                        const colview::Layer& L=la[l];
                        if(L.floor-L.ceiling<colview::headroom) continue;
                        const colview::Block k=col.walk(ox,oz,L.floor);
                        if(k==colview::Block::open) continue;
                        const int32_t ax=x0+piece*256,bx=ax+256;
                        const int32_t az=anti?z0+1024-piece*256:z0+piece*256,bz=anti?az-256:az+256;
                        const uint32_t c=k==colview::Block::low?orange:red;
                        const double y=L.floor-lift;
                        add(ax,y,az,bx,y,bz,c,1.0f);
                        add(ax,L.floor-colview::step_up,az,bx,L.floor-colview::step_up,bz,c,0.7f);
                    }
                }
            }
        }
    }
    // Floors: outlines by height and flag crosses.
    if(mode&2) for(int cz=ecz-floor_r;cz<=ecz+floor_r;++cz) for(int cx=ecx-floor_r;cx<=ecx+floor_r;++cx) {
        uint32_t e=col.stack(cx,cz);
        if(!e) continue;
        const int32_t x0=col.lo[0]+cx*1024,z0=col.lo[2]+cz*1024;
        const uint8_t first=psx_mod_read_byte(e+6);
        const bool split=first&0x80,anti=(first>>5)&1;
        for(int guard=0;guard<64;++guard,e+=7) {
            const uint8_t fl=psx_mod_read_byte(e+6),flags=psx_mod_read_byte(e+4);
            const int tri=split?((fl>>5)&3):-1;
            // the corners of this layer's piece (cell or triangle), just inside
            int32_t cxs[4]={x0+1,x0+1022,x0+1022,x0+1},czs[4]={z0+1,z0+1,z0+1022,z0+1022};
            int corners[4]={0,1,2,3},nc=4;
            if(split) {
                nc=3;
                if(!anti) {if(tri==0) {corners[0]=0;corners[1]=1;corners[2]=2;} else {corners[0]=0;corners[1]=2;corners[2]=3;}}
                else {if(tri==1) {corners[0]=0;corners[1]=1;corners[2]=3;} else {corners[0]=1;corners[1]=2;corners[2]=3;}}
            }
            double P[4][3];
            for(int k=0;k<nc;++k) {
                const int c=corners[k];
                const int32_t hx=cxs[c],hz=czs[c];
                P[k][0]=(c==0||c==3)?x0:x0+1024;P[k][2]=(c<2)?z0:z0+1024;
                P[k][1]=col.height(hx,hz,e,true)-lift;
            }
            const uint32_t color=cv_height_color(col.height(x0+512,z0+512,e,true),feet);
            for(int k=0;k<nc;++k) {const int j=(k+1)%nc;add(P[k][0],P[k][1],P[k][2],P[j][0],P[j][1],P[j][2],color,0.6f);}
            static const struct {uint8_t bit;uint32_t color;} marks[]={{colview::flag_trigger,0xff30ff},{colview::flag_moving,0xffff30},
                                                                       {colview::flag_10,0x2080ff},{colview::flag_20,0xffffff}};
            int mi=0;
            for(const auto& mk:marks) {
                if(!(flags&mk.bit)) continue;
                // crosses inset a little more for each further flag
                const double in=96+64*mi++;
                double c0[3],c1[3],c2[3],c3[3];
                auto at=[&](double x,double z,double* o){o[0]=x;o[2]=z;o[1]=col.height((int32_t)x,(int32_t)z,e,true)-lift*2;};
                at(x0+in,z0+in,c0);at(x0+1024-in,z0+1024-in,c1);at(x0+1024-in,z0+in,c2);at(x0+in,z0+1024-in,c3);
                add(c0[0],c0[1],c0[2],c1[0],c1[1],c1[2],mk.color,1.2f);
                add(c2[0],c2[1],c2[2],c3[0],c3[1],c3[2],mk.color,1.2f);
            }
            if(fl&1) break;
        }
    }
    }   // rebuild
    // The movement probe's last hit, every image (drawn first).
    std::vector<CvSeg> marks;
    auto mark=[&](double ax,double ay,double az,double bx,double by,double bz,uint32_t color,float width) {
        marks.push_back(CvSeg{{ax,ay,az},{bx,by,bz},color,width,0});
    };
    {
        const int32_t hp[3]={(int32_t)psx_mod_read_word(player+0x184),(int32_t)psx_mod_read_word(player+0x188),(int32_t)psx_mod_read_word(player+0x18c)};
        const int32_t hn[3]={(int32_t)psx_mod_read_word(player+0x194),(int32_t)psx_mod_read_word(player+0x198),(int32_t)psx_mod_read_word(player+0x19c)};
        if((hp[0]||hp[1]||hp[2]) && std::abs(hn[0])+std::abs(hn[1])+std::abs(hn[2])>0 && std::abs(hn[0])<=4096 && std::abs(hn[1])<=4096 && std::abs(hn[2])<=4096) {
            constexpr uint32_t yellow=0x20ffff,white=0xffffff;constexpr double r=48;
            mark(hp[0]-r,hp[1],hp[2],hp[0]+r,hp[1],hp[2],yellow,1.4f);
            mark(hp[0],hp[1]-r,hp[2],hp[0],hp[1]+r,hp[2],yellow,1.4f);
            mark(hp[0],hp[1],hp[2]-r,hp[0],hp[1],hp[2]+r,yellow,1.4f);
            mark(hp[0],hp[1],hp[2],hp[0]+hn[0]*192.0/4096,hp[1]+hn[1]*192.0/4096,hp[2]+hn[2]*192.0/4096,white,1.0f);
        }
    }
    // Nearest first from where the eye is now, within a byte allowance that
    // leaves the rest of the frame what it needs (a ribbon is one or two
    // packets of 36 bytes).
    for(CvSeg& sg:segs) {const double mx=(sg.a[0]+sg.b[0])/2-ex,mz=(sg.a[2]+sg.b[2])/2-ez;sg.dist=mx*mx+mz*mz;}
    std::sort(segs.begin(),segs.end(),[](const CvSeg& a,const CvSeg& b){return a.dist<b.dist;});
    const auto cv_t1=std::chrono::steady_clock::now();
    static const uint32_t cap=1024u*(uint32_t)env_int("DNTTK_COLLISION_VIEW_KB",48,8,160);
    const uint32_t start=frame_host_bytes;
    for(const CvSeg& s:marks) if(cv_ribbon(f,s)) ++cv_quads;
    for(const CvSeg& s:segs) {
        if(frame_host_bytes-start>cap || budget(f)<96*1024) {++cv_dropped;continue;}
        if(cv_ribbon(f,s)) ++cv_quads;
    }
    if(static const bool tr=std::getenv("DNTTK_COLLISION_VIEW_TRACE")!=nullptr;tr && cv_images%120==1)
        std::fprintf(stderr,"[TTK collision view] images %llu segments %zu ribbons %llu dropped %llu bytes %u build %.3f ms draw %.3f ms\n",
            (unsigned long long)cv_images,segs.size(),(unsigned long long)cv_quads,(unsigned long long)cv_dropped,frame_host_bytes-start,
            std::chrono::duration<double,std::milli>(cv_t1-cv_t0).count(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-cv_t1).count());
}
