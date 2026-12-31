// D17BW: where a see-through grille floor meets a wall, the band closed; a
// thin stone slab set into a grille, drawn as grille
// (documentation/625-d17bw-grille-bands.md). Included by sky_borrow.cpp.
//
// A grille floor is a thin slab: an up-facing and a down-facing flat face
// over the same footprint (a 1024 cell, or half of one cut on its diagonal),
// with the same texture page and palette, 128-512 apart, whose texture has
// see-through texels (palette color 0). Where the slab runs into a wall, the
// level's walls stop at its top and start again at its underside: the band
// between (the slab's thickness) has no face, so through the grille's holes
// the eye looks past the wall. Behind most walls there is nothing and the band
// shows the clear color (black); where another room lies behind it shows that
// room (LEVEL 7 room 7: room 10 past the wall). A slab edge may run along x,
// along z or on a cell's diagonal (LEVEL 7 room 17: the triangle halves at
// the corners of its grille walkways, against the room's cut corners).
//
// Each such band (open over its whole edge, with a wall face on its line just
// above or below it) is closed with one GT4 on the game's grid in the wall's
// own stone: an existing texture entry of the level on that wall's page and
// palette, cut to the band's height at the wall's texel density, laid as the
// wall is (its corner order and winding; mirrored along the wall when only a
// mirrored entry winds the same way), with the painted colors of the corners
// it shares.
//
// A thin slab of solid texture at the same heights as a grille slab it shares
// an edge with is a piece of that grille built in the wrong texture (LEVEL 7
// room 17: the stone triangle halves at the corners of the lowest walkway,
// where the walkway above has grille triangles). Its top and underside are
// drawn as grille instead: the neighbor's own grille entry laid per cell
// position (an existing entry of the level with those texel corners, in the
// face's winding), and the stone faces are left out of the host's world draw
// and the live-shadow mesh (stray_world_face). Its edges are then closed like
// any grille's.
//
// The new faces form mesh pieces in the roof caps' block (sky_borrow.h),
// drawn with their room by host visibility; the stone faces left out are
// listed there too. Guest RAM of the level is not changed (savestates, logic
// and collision see it as built). Modernized only, every level (later and
// custom levels included); it needs the level's VRAM snapshot
// (near_clip_vram) for the see-through test, so it runs a moment after each
// load. Solid thin slabs with no grille beside them are left alone (their band
// is inside them, never seen).
// Developer: DNTTK_GRILLE_BANDS=0 leaves the bands open and the stone as
// built; DNTTK_GRILLE_BAND_TRACE=1 (2: every face built).
namespace grille_bands {
struct P {int32_t x,y,z;bool operator==(const P& o) const {return x==o.x && y==o.y && z==o.z;}};
struct Face {std::array<P,4> c;std::array<uint32_t,4> rgb;unsigned nc;int16_t tex;uint32_t room,rec;};
struct Entry {uint32_t w0,w1,w2;uint16_t clut() const {return (uint16_t)(w0>>16);} uint16_t page() const {return (uint16_t)(w1>>16);}
              int u(int k) const {return (int)((k==0?w0:k==1?w1:k==2?w2:(w2>>16))&0xff);} int v(int k) const {return (int)(((k==0?w0:k==1?w1:k==2?w2:(w2>>16))>>8)&0xff);}};
struct Tile {uint32_t room;std::array<P,4> c;unsigned nc;int16_t tex;std::array<uint32_t,4> rgb;};
PSX_RL uint32_t done_level=~0u,done_loads=~0u,frame=0; PSX_RL_COPY(done_level) PSX_RL_COPY(done_loads) PSX_RL_COPY(frame)
PSX_RL bool pending=false;
PSX_RL_COPY(pending)
PSX_RL unsigned built_tiles=0,unpainted=0;
PSX_RL_COPY(built_tiles) PSX_RL_COPY(unpainted)
// Developer DNTTK_GRILLE_BAND_PROBE=<entry>: every band in that texture entry, to find them on screen.
int probe_tex() {static const int v=std::getenv("DNTTK_GRILLE_BAND_PROBE")?std::atoi(std::getenv("DNTTK_GRILLE_BAND_PROBE")):-1;return v;}
bool off() {static const bool v=std::getenv("DNTTK_GRILLE_BANDS") && !std::strcmp(std::getenv("DNTTK_GRILLE_BANDS"),"0");return v;}

// A block of guest words: one copy when the runtime allows it, else word by word.
void read_words(uint32_t a,uint32_t* out,uint32_t n) {if(!psx_mod_read_words(a,out,n)) for(uint32_t i=0;i<n;++i) out[i]=psx_mod_read_word(a+4*i);}
Entry entry(uint32_t textures,int16_t tex) {const uint32_t e=textures+(uint32_t)(tex*12);return {psx_mod_read_word(e),psx_mod_read_word(e+4),psx_mod_read_word(e+8)};}
// The share of the entry's texels (its first nc corners' box) that are see-through (palette color 0).
double clear_share(const Entry& t,unsigned nc,const std::vector<uint16_t>& vram) {
    auto at=[&vram](int x,int y){return vram[(size_t)(y&511)*1024+(x&1023)];};
    const uint16_t page=t.page(),clut=t.clut();
    const int px=(page&0xf)*64,py=((page>>4)&1)*256,depth=(page>>7)&3,cx=(clut&0x3f)*16,cy=(clut>>6)&0x1ff;
    int u0=255,u1=0,v0=255,v1=0;for(unsigned k=0;k<nc;++k) {u0=std::min(u0,t.u(k));u1=std::max(u1,t.u(k));v0=std::min(v0,t.v(k));v1=std::max(v1,t.v(k));}
    unsigned n=0,clear=0;
    for(int v=v0;v<=v1;v+=2) for(int u=u0;u<=u1;u+=2) {
        uint16_t c;
        if(depth==0) c=at(cx+((at(px+u/4,py+v)>>(4*(u&3)))&0xf),cy);
        else if(depth==1) c=at(cx+((at(px+u/2,py+v)>>(8*(u&1)))&0xff),cy);
        else c=at(px+u,py+v);
        ++n;clear+=c==0;
    }
    return n?(double)clear/n:0;
}
// Newell normal of a face outline (a GT4 runs 0 1 3 2). Its front is the other side
// (a floor's normal points down, +y).
std::array<double,3> normal(const std::array<P,4>& c,unsigned nc) {
    const unsigned ring[4]={0,1,nc==4?3u:2u,2};std::array<double,3> n{0,0,0};
    for(unsigned i=0;i<nc;++i) {
        const P& a=c[ring[i]];const P& b=c[ring[(i+1)%nc]];
        n[0]+=(double)(a.y-b.y)*(a.z+b.z);n[1]+=(double)(a.z-b.z)*(a.x+b.x);n[2]+=(double)(a.x-b.x)*(a.y+b.y);
    }
    return n;
}
std::array<double,3> normal(const Face& f) {return normal(f.c,f.nc);}
// A vertical line in plan (a wall's or an edge's): direction (dx, dz) reduced, sign fixed, and offset.
struct Line {int32_t dx,dz;int64_t off;bool operator<(const Line& o) const {return std::tie(dx,dz,off)<std::tie(o.dx,o.dz,o.off);}};
Line line_of(int32_t ax,int32_t az,int32_t bx,int32_t bz) {
    int32_t dx=bx-ax,dz=bz-az;const int32_t g=std::gcd(std::abs(dx),std::abs(dz));dx/=g;dz/=g;
    if(dx<0 || (dx==0 && dz<0)) {dx=-dx;dz=-dz;}
    return {dx,dz,(int64_t)dx*az-(int64_t)dz*ax};
}
// The face's outline (GT4 ring 0 1 3 2) in (along, height) over an edge from A in direction (ux, uz):
// is (s, y) inside it?
bool covers(const Face& f,double ax,double az,double ux,double uz,double s,double y) {
    const unsigned ring[4]={0,1,f.nc==4?3u:2u,2};bool in=false;
    for(unsigned i=0;i<f.nc;++i) {
        const P& p=f.c[ring[i]];const P& q=f.c[ring[(i+1)%f.nc]];
        const double ps=(p.x-ax)*ux+(p.z-az)*uz,qs=(q.x-ax)*ux+(q.z-az)*uz;
        if((p.y>y)!=(q.y>y) && s<ps+(y-p.y)*(qs-ps)/(double)(q.y-p.y)) in=!in;
    }
    return in;
}

void build(uint32_t level,const std::vector<uint16_t>& vram,int trace) {
    const auto t0=std::chrono::steady_clock::now();
    const uint32_t table=psx_mod_read_word(0x800da454),rooms=psx_mod_read_word(0x800da47c);
    const uint32_t textures=psx_mod_read_word(0x800d67a8u+0x58);
    if(!rooms || rooms>256 || table<0x80010000u || table>0x80200000u-rooms*88 || (table&3) || textures<0x80010000u || textures>0x801ffff0u) return;
    std::vector<Face> faces;std::vector<int16_t> level_tex;std::vector<bool> seen(65536,false);
    std::vector<std::array<int32_t,3>> org(rooms);std::vector<uint32_t> header_from(rooms,0);
    for(uint32_t r=0;r<rooms;++r) {
        const uint32_t a=table+88*r;
        org[r]={(int32_t)psx_mod_read_word(a),(int32_t)psx_mod_read_word(a+4),(int32_t)psx_mod_read_word(a+8)};
        const unsigned n=psx_mod_read_byte(a+0x32);const uint32_t list=psx_mod_read_word(a+0x40);
        if(!n || list<0x80010000u || list>0x80200000u-n*4 || (list&3)) continue;
        for(unsigned i=0;i<n;++i) {
            const uint32_t piece=psx_mod_read_word(list+4*i);
            if(piece<0x80010000u || piece>0x801f0000u || (piece&3)) continue;
            const unsigned count=psx_mod_read_half(piece+0x14);
            if(!count || count>2048 || piece+0x1c+8*count>0x80200000u) continue;
            if(!header_from[r]) header_from[r]=piece;
            uint32_t cursor=piece+psx_mod_read_word(piece+0x18);
            if(cursor<0x80010000u || cursor>0x801ffff0u) continue;
            std::vector<uint32_t> verts(2*count);   // bulk reads: one call per block (load cost)
            read_words(piece+0x1c,verts.data(),2*count);
            std::vector<uint32_t> list;
            for(unsigned guard=0;guard<=256;++guard) {
                const uint32_t header=psx_mod_read_word(cursor);cursor+=4;
                const uint32_t type=header&0xffff,m=header>>16;
                if(type==0xff || (type!=0x60 && type!=0x61) || !m || m>4096 || cursor+m*8>0x80200000u) break;
                list.resize(2*m);
                read_words(cursor,list.data(),2*m);
                for(uint32_t k=0;k<m;++k,cursor+=8) {
                    const uint32_t word=list[2*k];const unsigned nc=type==0x60?3u:4u;
                    Face f{};f.nc=nc;f.room=r;f.rec=cursor;f.tex=(int16_t)(list[2*k+1]&0xffff);bool ok=true;
                    for(unsigned j=0;j<nc;++j) {
                        const unsigned idx=(word>>(8*j))&0xff;
                        if(idx>=count) {ok=false;break;}
                        const uint32_t w0=verts[2*idx];
                        f.c[j]={org[r][0]+(int16_t)(((w0&0xff)<<10)&0xffff),org[r][1]+(int16_t)((((w0>>8)&0xff)<<7)&0xffff),org[r][2]+(int16_t)((((w0>>16)&0xff)<<10)&0xffff)};
                        f.rgb[j]=verts[2*idx+1]&0xffffffu;
                    }
                    if(!ok) continue;
                    faces.push_back(f);
                    if(!seen[(uint16_t)f.tex]) {seen[(uint16_t)f.tex]=true;level_tex.push_back(f.tex);}
                }
            }
        }
    }
    // The level's texture entries, read once (the searches below run over them).
    std::vector<std::pair<int16_t,Entry>> lev;lev.reserve(level_tex.size());for(int16_t k:level_tex) lev.push_back({k,entry(textures,k)});
    std::map<int16_t,double> share;
    auto clear=[&](const Face& f){auto it=share.find(f.tex);if(it==share.end()) it=share.emplace(f.tex,clear_share(entry(textures,f.tex),f.nc,vram)).first;return it->second>=0.05;};
    // Flats on one cell (a whole cell or a half on its diagonal), grouped by footprint; walls by line.
    using Foot=std::vector<std::pair<int32_t,int32_t>>;   // sorted plan corners
    struct Flat {int32_t y;bool up;uint32_t key;unsigned face;};
    std::map<Foot,std::vector<Flat>> flats;
    std::map<Line,std::vector<unsigned>> walls;
    for(unsigned i=0;i<faces.size();++i) {
        const Face& f=faces[i];
        int32_t x0=INT32_MAX,x1=INT32_MIN,z0=INT32_MAX,z1=INT32_MIN,y0=INT32_MAX,y1=INT32_MIN;
        for(unsigned k=0;k<f.nc;++k) {x0=std::min(x0,f.c[k].x);x1=std::max(x1,f.c[k].x);z0=std::min(z0,f.c[k].z);z1=std::max(z1,f.c[k].z);y0=std::min(y0,f.c[k].y);y1=std::max(y1,f.c[k].y);}
        // a wall: every corner on one plan line (two distinct plan points)
        bool line=true;int32_t bx=f.c[0].x,bz=f.c[0].z;unsigned far=0;
        for(unsigned k=1;k<f.nc;++k) if(f.c[k].x!=bx || f.c[k].z!=bz) {far=k;break;}
        if(far) {
            for(unsigned k=1;k<f.nc;++k) line&=(int64_t)(f.c[far].x-bx)*(f.c[k].z-bz)==(int64_t)(f.c[far].z-bz)*(f.c[k].x-bx);
            if(line && y1>y0) {walls[line_of(bx,bz,f.c[far].x,f.c[far].z)].push_back(i);continue;}
        }
        if(y0!=y1 || x1-x0!=1024 || z1-z0!=1024 || ((x0|z0)&1023)) continue;
        if(f.nc==3) {   // a half cell: its three corners are corners of the cell
            bool cell=true;for(unsigned k=0;k<3;++k) cell&=(f.c[k].x==x0 || f.c[k].x==x1) && (f.c[k].z==z0 || f.c[k].z==z1);
            if(!cell) continue;
        }
        Foot foot;for(unsigned k=0;k<f.nc;++k) foot.push_back({f.c[k].x,f.c[k].z});
        std::sort(foot.begin(),foot.end());foot.erase(std::unique(foot.begin(),foot.end()),foot.end());
        if(foot.size()!=f.nc) continue;
        const Entry e=entry(textures,f.tex);
        flats[foot].push_back({y0,normal(f)[1]>0,(uint32_t)e.page()<<16|e.clut(),i});
    }
    // Slabs: a top (front up: Newell +y) and an underside 128-512 below, same footprint, page and palette.
    struct Slab {Foot foot;int32_t top,bottom;unsigned top_face,bottom_face;bool see;bool regrilled=false;int16_t shown=-1;};   // shown: the grille entry drawn over a stone top
    std::vector<Slab> slabs;
    for(const auto& [foot,list]:flats)
        for(const Flat& a:list) for(const Flat& b:list) {
            if(!a.up || b.up || b.y-a.y<128 || b.y-a.y>512 || a.key!=b.key) continue;
            bool dup=false;for(const Slab& s:slabs) dup|=s.foot==foot && s.top==a.y && s.bottom==b.y;
            if(!dup) slabs.push_back({foot,a.y,b.y,a.face,b.face,clear(faces[a.face])});
        }
    // Plan edges of a slab, in its top face's outline order.
    auto edges_of=[&](const Slab& s){
        const Face& f=faces[s.top_face];const unsigned ring[4]={0,1,f.nc==4?3u:2u,2};
        std::vector<std::pair<P,P>> e;
        for(unsigned i=0;i<f.nc;++i) e.push_back({f.c[ring[i]],f.c[ring[(i+1)%f.nc]]});
        return e;
    };
    auto edge_key=[](const P& a,const P& b){auto p=std::make_pair(a.x,a.z),q=std::make_pair(b.x,b.z);if(q<p) std::swap(p,q);return std::make_tuple(p.first,p.second,q.first,q.second);};
    std::map<std::tuple<int32_t,int32_t,int32_t,int32_t,int32_t,int32_t>,std::vector<unsigned>> by_edge;   // (edge, top, bottom) -> slabs
    for(unsigned i=0;i<slabs.size();++i) for(const auto& [a,b]:edges_of(slabs[i])) {
        const auto k=edge_key(a,b);by_edge[std::tuple_cat(k,std::make_tuple(slabs[i].top,slabs[i].bottom))].push_back(i);
    }
    unpainted=0;
    std::vector<Tile> tiles;std::vector<uint32_t> skips;unsigned partly=0,no_entry=0,regrilled=0,regrill_failed=0;
    auto paint=[&](Tile& t,const std::vector<unsigned>& from){
        for(unsigned j=0;j<t.nc;++j) {
            t.rgb[j]=0x808080u;bool got=false;
            for(unsigned fi:from) {const Face& g=faces[fi];for(unsigned q=0;q<g.nc && !got;++q) if(g.c[q]==t.c[j]) {t.rgb[j]=g.rgb[q];got=true;} if(got) break;}
            unpainted+=!got;
        }
    };
    // 1. A solid slab beside a grille slab at the same heights: drawn as grille.
    for(Slab& s:slabs) {
        if(s.see) continue;
        const Slab* g=nullptr;
        for(const auto& [a,b]:edges_of(s)) {
            auto it=by_edge.find(std::tuple_cat(edge_key(a,b),std::make_tuple(s.top,s.bottom)));
            if(it!=by_edge.end()) for(unsigned o:it->second) if(slabs[o].see && faces[slabs[o].top_face].nc==4) {g=&slabs[o];break;}
            if(g) break;
        }
        if(!g) continue;
        bool ok=true;std::vector<Tile> made;
        for(int side=0;side<2 && ok;++side) {
            const Face& S=faces[side==0?s.top_face:s.bottom_face];const Face& G=faces[side==0?g->top_face:g->bottom_face];
            const Entry ge=entry(textures,G.tex);
            // the grille's texel corner at each cell position (dx, dz in 0/1)
            int gu[2][2],gv[2][2];bool have[2][2]={};
            const int32_t gx=G.c[0].x&~1023,gz=G.c[0].z&~1023;
            int32_t gx0=INT32_MAX,gz0=INT32_MAX;for(unsigned k=0;k<4;++k) {gx0=std::min(gx0,G.c[k].x);gz0=std::min(gz0,G.c[k].z);}
            (void)gx;(void)gz;
            for(unsigned k=0;k<4;++k) {const int i=(G.c[k].x-gx0)/1024,j=(G.c[k].z-gz0)/1024;gu[i][j]=ge.u(k);gv[i][j]=ge.v(k);have[i][j]=true;}
            int32_t sx0=INT32_MAX,sz0=INT32_MAX;for(unsigned k=0;k<S.nc;++k) {sx0=std::min(sx0,S.c[k].x);sz0=std::min(sz0,S.c[k].z);}
            std::vector<std::pair<int,int>> need;
            for(unsigned k=0;k<S.nc;++k) {const int i=(S.c[k].x-sx0)/1024,j=(S.c[k].z-sz0)/1024;if(!have[i][j]) ok=false;else need.push_back({gu[i][j],gv[i][j]});}
            if(!ok) break;
            const auto sn=normal(S);bool found=false;int best_err=INT32_MAX;Tile best{};
            for(const auto& [k,c]:lev) {

                if(c.page()!=ge.page() || c.clut()!=ge.clut()) continue;
                // the entry's first nc texel corners must be the needed ones (within a texel), in some order
                Tile t{};t.room=S.room;t.nc=S.nc;t.tex=k;bool match=true;std::array<bool,4> used{};int err=0;
                for(unsigned j=0;j<S.nc && match;++j) {
                    bool hit=false;
                    for(unsigned q=0;q<S.nc;++q) {
                        const int e=std::abs(need[q].first-c.u(j))+std::abs(need[q].second-c.v(j));
                        if(!used[q] && std::abs(need[q].first-c.u(j))<=1 && std::abs(need[q].second-c.v(j))<=1) {used[q]=true;t.c[j]=S.c[q];hit=true;err+=e;break;}
                    }
                    match=hit;
                }
                if(!match || err>=best_err) continue;
                const auto n=normal(t.c,t.nc);
                if(n[0]*sn[0]+n[1]*sn[1]+n[2]*sn[2]<=0) continue;   // the stone face's winding
                best=t;best_err=err;found=true;
            }
            if(found) {std::vector<unsigned> from={side==0?s.top_face:s.bottom_face};paint(best,from);made.push_back(best);}
            ok=found;
        }
        if(!ok) {++regrill_failed;if(trace) std::fprintf(stderr,"[TTK grille] level %u room %u: stone slab at %d..%d beside a grille: no grille entry fits, left as built\n",level,faces[s.top_face].room,s.top,s.bottom);continue;}
        for(const Tile& t:made) tiles.push_back(t);
        skips.push_back(faces[s.top_face].rec);skips.push_back(faces[s.bottom_face].rec);
        s.see=true;s.regrilled=true;s.shown=made[0].tex;++regrilled;
    }
    // 1b. A grille slab's edge panel whose grille is stretched (a few texel rows over its
    // height): redrawn at the grille's own density, in stacked tiles of an existing entry.
    unsigned panels=0,panel_failed=0;std::vector<bool> panel_done(faces.size(),false);
    for(const Slab& s:slabs) {
        if(!s.see) continue;
        // the grille as drawn: a stone top drawn as grille (1) reads its grille entry;
        // a half cell's three texel corners span the cell's rows like a whole cell's four
        const Face& T=faces[s.top_face];
        const Entry te=entry(textures,s.shown>=0?s.shown:T.tex);
        int tv0=255,tv1=0;for(unsigned k=0;k<T.nc;++k) {tv0=std::min(tv0,te.v(k));tv1=std::max(tv1,te.v(k));}
        const double rows_per_unit=(double)(tv1-tv0)/1024;   // the grille's own density
        for(const auto& [A,B]:edges_of(s)) {
            auto wi=walls.find(line_of(A.x,A.z,B.x,B.z));if(wi==walls.end()) continue;
            const double L=std::sqrt((double)(B.x-A.x)*(B.x-A.x)+(double)(B.z-A.z)*(B.z-A.z));
            const double ux=(B.x-A.x)/L,uz=(B.z-A.z)/L;
            auto along=[&](const P& p){return (p.x-A.x)*ux+(p.z-A.z)*uz;};
            for(unsigned w:wi->second) {
                const Face& R=faces[w];
                if(panel_done[w] || R.nc!=4 || !clear(R)) continue;
                const Entry re=entry(textures,R.tex);
                if(re.page()!=te.page() || re.clut()!=te.clut()) continue;
                double a0=1e18,a1=-1e18;int32_t top=INT32_MAX,bot=INT32_MIN;
                for(const P& p:R.c) {a0=std::min(a0,along(p));a1=std::max(a1,along(p));top=std::min(top,p.y);bot=std::max(bot,p.y);}
                if(std::fabs(a0)>1 || std::fabs(a1-L)>1 || top!=s.top || bot!=s.bottom) continue;
                int umin=255,umax=0,vmin=255,vmax=0;for(int k=0;k<4;++k) {umin=std::min(umin,re.u(k));umax=std::max(umax,re.u(k));vmin=std::min(vmin,re.v(k));vmax=std::max(vmax,re.v(k));}
                const int h=bot-top;
                if(vmax-vmin>=0.6*rows_per_unit*h) continue;   // drawn at about the grille's density already
                bool ra[4],ry[4],ru[4],rv[4];
                for(int k=0;k<4;++k) {ra[k]=along(R.c[k])>L/2;ry[k]=R.c[k].y!=top;ru[k]=re.u(k)*2>umax+umin;rv[k]=re.v(k)*2>vmax+vmin;}
                bool su=true,sv=true;for(int k=1;k<4;++k) {su&=(ra[k]==ru[k])==(ra[0]==ru[0]);sv&=(ry[k]==rv[k])==(ry[0]==rv[0]);}
                if(!su || !sv) continue;
                const bool u_high_at_a1=ra[0]==ru[0],v_high_at_bottom=ry[0]==rv[0];
                const auto rn=normal(R);
                // the panel's painted color at an end (along high?) and height, between its own corners
                auto colour=[&](bool hi,int32_t y){
                    uint32_t ct=0x808080u,cb=0x808080u;
                    for(int k=0;k<4;++k) if(ra[k]==hi) (ry[k]?cb:ct)=R.rgb[k];
                    const double f=(double)(y-top)/h;uint32_t out=0;
                    for(int sh=0;sh<24;sh+=8) out|=(uint32_t)std::lround(((ct>>sh)&0xff)*(1-f)+((cb>>sh)&0xff)*f)<<sh;
                    return out;
                };
                // tiles of height hb (128 steps, dividing h) whose entry has the grille's rows for hb
                bool made=false;
                for(int hb=h;hb>=128 && !made;hb-=128) {
                    if(h%hb) continue;
                    const double want=rows_per_unit*hb;
                    for(const auto& [k,c]:lev) {

                        if(c.page()!=te.page() || c.clut()!=te.clut()) continue;
                        int cu0=255,cu1=0,cv0=255,cv1=0;for(int j=0;j<4;++j) {cu0=std::min(cu0,c.u(j));cu1=std::max(cu1,c.u(j));cv0=std::min(cv0,c.v(j));cv1=std::max(cv1,c.v(j));}
                        if(std::abs((cu1-cu0)-(umax-umin))>2 || std::fabs((cv1-cv0)-want)>1.5) continue;
                        std::vector<Tile> stack;
                        for(int mirror=0;mirror<2 && stack.empty();++mirror) {
                            for(int32_t y=top;y<bot;y+=hb) {
                                Tile t{};t.room=R.room;t.nc=4;t.tex=k;
                                for(int j=0;j<4;++j) {
                                    const bool hu=c.u(j)*2>cu1+cu0,hv=c.v(j)*2>cv1+cv0;
                                    const bool at_hi=(hu==u_high_at_a1)!=(mirror==1),at_bottom=hv==v_high_at_bottom;
                                    const P& e=at_hi?B:A;const int32_t ty=at_bottom?y+hb:y;
                                    t.c[j]={e.x,ty,e.z};t.rgb[j]=colour(at_hi,ty);
                                }
                                const auto n=normal(t.c,4);
                                if(n[0]*rn[0]+n[1]*rn[1]+n[2]*rn[2]<=0) {stack.clear();break;}
                                stack.push_back(t);
                            }
                        }
                        if(stack.empty()) continue;
                        for(const Tile& t:stack) tiles.push_back(t);
                        skips.push_back(R.rec);panel_done[w]=true;made=true;++panels;break;
                    }
                }
                if(!made) {
                    ++panel_failed;
                    if(trace) std::fprintf(stderr,"[TTK grille] level %u room %u: stretched grille panel (%d,%d)-(%d,%d) %d..%d: no entry at the grille's density, left as built\n",level,R.room,A.x,A.z,B.x,B.z,top,bot);
                }
            }
        }
    }
    // 2. The band at each grille edge against a wall.
    unsigned see_slabs=0;
    for(const Slab& s:slabs) {
        if(!s.see) continue;
        ++see_slabs;
        for(const auto& [A,B]:edges_of(s)) {
            auto it=by_edge.find(std::tuple_cat(edge_key(A,B),std::make_tuple(s.top,s.bottom)));
            if(it!=by_edge.end() && it->second.size()>1) continue;   // shared with a slab at the same heights: inside
            auto wi=walls.find(line_of(A.x,A.z,B.x,B.z));if(wi==walls.end()) continue;
            const double L=std::sqrt((double)(B.x-A.x)*(B.x-A.x)+(double)(B.z-A.z)*(B.z-A.z));
            const double ux=(B.x-A.x)/L,uz=(B.z-A.z)/L;
            auto along=[&](const P& p){return (p.x-A.x)*ux+(p.z-A.z)*uz;};
            std::vector<unsigned> near;   // the line's walls over this edge, from above the slab to below it
            for(unsigned w:wi->second) {
                const Face& f=faces[w];double a0=1e18,a1=-1e18;int32_t fy0=INT32_MAX,fy1=INT32_MIN;
                for(unsigned k=0;k<f.nc;++k) {const double a=along(f.c[k]);a0=std::min(a0,a);a1=std::max(a1,a);fy0=std::min(fy0,f.c[k].y);fy1=std::max(fy1,f.c[k].y);}
                if(a1>1 && a0<L-1 && fy1>s.top-64 && fy0<s.bottom+64) near.push_back(w);
            }
            if(near.empty()) continue;
            unsigned cov=0,tot=0;
            for(int i=0;i<8;++i) for(int32_t y=s.top+16;y<s.bottom;y+=32) {
                const double a=L*(i+0.5)/8;
                ++tot;bool c=false;for(unsigned w:near) if(covers(faces[w],A.x,A.z,ux,uz,a,y)) {c=true;break;}
                cov+=c;
            }
            if(cov==tot) continue;
            std::vector<unsigned> refs;   // walls just below, then just above
            for(int pass=0;pass<2;++pass) for(unsigned w:near) {
                const int32_t y=pass==0?s.bottom+64:s.top-64;unsigned hits=0;
                for(int i=0;i<8;++i) hits+=covers(faces[w],A.x,A.z,ux,uz,L*(i+0.5)/8,y);
                if(hits>=4) refs.push_back(w);
            }
            if(refs.empty()) continue;
            if(cov) {++partly;continue;}
            const int32_t y1=s.top,y2=s.bottom;
            bool made=false;
            for(unsigned w:refs) {
                const Face& R=faces[w];if(R.nc!=4) continue;
                const Entry te=entry(textures,R.tex);
                int umin=255,umax=0,vmin=255,vmax=0;for(int k=0;k<4;++k) {umin=std::min(umin,te.u(k));umax=std::max(umax,te.u(k));vmin=std::min(vmin,te.v(k));vmax=std::max(vmax,te.v(k));}
                double a0=1e18,a1=-1e18;int32_t top=INT32_MAX,bot=INT32_MIN;
                for(const P& p:R.c) {a0=std::min(a0,along(p));a1=std::max(a1,along(p));top=std::min(top,p.y);bot=std::max(bot,p.y);}
                if(std::fabs(a0)>1 || std::fabs(a1-L)>1 || bot==top) continue;   // the wall spans the edge exactly
                // R's corners: along high end?, at the bottom?, u high?, v high?
                bool ra[4],ry[4],ru[4],rv[4];
                for(int k=0;k<4;++k) {ra[k]=along(R.c[k])>L/2;ry[k]=R.c[k].y!=top;ru[k]=te.u(k)*2>umax+umin;rv[k]=te.v(k)*2>vmax+vmin;}
                bool su=true,sv=true;for(int k=1;k<4;++k) {su&=(ra[k]==ru[k])==(ra[0]==ru[0]);sv&=(ry[k]==rv[k])==(ry[0]==rv[0]);}
                if(!su || !sv) continue;   // a turned tile: not this wall
                const bool u_high_at_a1=ra[0]==ru[0],v_high_at_bottom=ry[0]==rv[0];
                const double rw=umax-umin,rh=(double)(vmax-vmin)*(y2-y1)/(bot-top);
                const auto rn=normal(R);
                for(const auto& [k,c]:lev) {

                    if(c.page()!=te.page() || c.clut()!=te.clut()) continue;
                    int cu0=255,cu1=0,cv0=255,cv1=0;for(int j=0;j<4;++j) {cu0=std::min(cu0,c.u(j));cu1=std::max(cu1,c.u(j));cv0=std::min(cv0,c.v(j));cv1=std::max(cv1,c.v(j));}
                    if(std::fabs((cu1-cu0)-rw)>3 || cv1-cv0<rh-1 || cv1-cv0>rh+2) continue;
                    for(int mirror=0;mirror<2 && !made;++mirror) {
                        Tile t{};t.room=faces[s.top_face].room;t.nc=4;t.tex=k;
                        for(int j=0;j<4;++j) {
                            const bool hu=c.u(j)*2>cu1+cu0,hv=c.v(j)*2>cv1+cv0;
                            const bool at_hi=(hu==u_high_at_a1)!=(mirror==1),at_bottom=hv==v_high_at_bottom;
                            const P& e=at_hi?B:A;t.c[j]={e.x,at_bottom?y2:y1,e.z};
                        }
                        bool distinct=true;for(int i=0;i<4;++i) for(int j=i+1;j<4;++j) distinct&=!(t.c[i]==t.c[j]);
                        const auto n=normal(t.c,4);
                        if(!distinct || n[0]*rn[0]+n[1]*rn[1]+n[2]*rn[2]<=0) continue;
                        // painted colors: the corner's own vertex on the walls over this edge or the slab's faces
                        std::vector<unsigned> from=near;from.push_back(s.top_face);from.push_back(s.bottom_face);
                        paint(t,from);
                        tiles.push_back(t);made=true;
                    }
                    if(made) break;
                }
                if(made) break;
            }
            if(!made) {
                ++no_entry;
                if(trace) std::fprintf(stderr,"[TTK grille] level %u room %u: band (%d,%d)-(%d,%d), height %d..%d: no stone entry fits, left open\n",level,faces[s.top_face].room,A.x,A.z,B.x,B.z,y1,y2);
            }
        }
    }
    if(trace>=2) for(const Tile& t:tiles) {
        std::fprintf(stderr,"[TTK grille] face level %u room %u tex %d corners",level,t.room,t.tex);
        for(unsigned j=0;j<t.nc;++j) std::fprintf(stderr," %d,%d,%d",t.c[j].x,t.c[j].y,t.c[j].z);
        std::fprintf(stderr,"\n");
    }
    // The pieces: per room, quads then triangles, up to 252 corners each.
    std::map<uint32_t,std::vector<const Tile*>> by_room;for(const Tile& t:tiles) by_room[t.room].push_back(&t);
    for(auto& [room,list]:by_room) std::stable_sort(list.begin(),list.end(),[](const Tile* a,const Tile* b){return a->nc>b->nc;});
    // After the caps this level already has (built on its first frame, before the bands).
    uint32_t used=0x100;
    if(psx_mod_read_word(roof_cap_block)==level) for(unsigned i=0,n=roof_cap_count(level);i<n;++i) {
        const uint32_t piece=roof_cap_piece(i);if(!roof_cap_owns(piece)) continue;
        uint32_t cur=piece+psx_mod_read_word(piece+0x18);
        for(unsigned guard=0;guard<16 && roof_cap_owns(cur);++guard) {const uint32_t h=psx_mod_read_word(cur);cur+=4;if((h&0xffff)==0xff) break;cur+=8*(h>>16);}
        used=std::max(used,((cur-roof_cap_block)+15)&~15u);
    }
    unsigned count=psx_mod_read_word(roof_cap_block)==level?std::min<unsigned>(psx_mod_read_word(roof_cap_block+4),roof_cap_table_max):0;
    if(psx_mod_read_word(roof_cap_block)!=level) {psx_mod_write_word(roof_cap_block,level);psx_mod_write_word(roof_cap_block+4,0);}
    unsigned pieces=0;built_tiles=0;std::vector<uint32_t> skipped_rooms;
    for(const auto& [room,list]:by_room) for(size_t from=0;from<list.size();) {
        size_t to=from;unsigned nv=0;
        while(to<list.size() && nv+list[to]->nc<=252) nv+=list[to++]->nc;
        const unsigned read_v=(nv+2)/3*3;
        std::vector<uint32_t> w0s,rgbs;bool ok=true;
        for(size_t t=from;t<to;++t) for(unsigned k=0;k<list[t]->nc;++k) {
            const P& q=list[t]->c[k];
            const int32_t rx=q.x-org[room][0],ry=q.y-org[room][1],rz=q.z-org[room][2];
            const uint32_t xb=((uint32_t)rx>>10)&0xff,yb=((uint32_t)ry>>7)&0xff,zb=((uint32_t)rz>>10)&0xff;
            ok&=(int16_t)((xb<<10)&0xffff)==rx && (int16_t)((yb<<7)&0xffff)==ry && (int16_t)((zb<<10)&0xffff)==rz;
            w0s.push_back(xb|yb<<8|zb<<16);rgbs.push_back(list[t]->rgb[k]);
        }
        const size_t first=from;from=to;
        if(!ok) {if(trace) std::fprintf(stderr,"[TTK grille] level %u room %u: a corner off the room's grid, left as built\n",level,room);skipped_rooms.push_back(room);continue;}
        unsigned quads=0,tris=0;for(size_t t=first;t<to;++t) (list[t]->nc==4?quads:tris)++;
        const uint32_t list_off=(0x1c+8*read_v+15)&~15u,bytes=list_off+(quads?4+8*quads:0)+(tris?4+8*tris:0)+4;
        if(count>=roof_cap_table_max || used+bytes>roof_cap_block_size) {if(trace) std::fprintf(stderr,"[TTK grille] level %u: the caps block is full, %zu faces left out\n",level,to-first);skipped_rooms.push_back(room);break;}
        const uint32_t piece=roof_cap_block+used;used=(used+bytes+15)&~15u;
        for(uint32_t k=0;k<0x1c;k+=4) psx_mod_write_word(piece+k,header_from[room]?psx_mod_read_word(header_from[room]+k):0);
        int32_t lo3[3]={INT32_MAX,INT32_MAX,INT32_MAX},hi3[3]={INT32_MIN,INT32_MIN,INT32_MIN};
        for(size_t t=first;t<to;++t) for(unsigned k=0;k<list[t]->nc;++k) {const P& q=list[t]->c[k];const int32_t v[3]={q.x-org[room][0],q.y-org[room][1],q.z-org[room][2]};for(int i=0;i<3;++i) {lo3[i]=std::min(lo3[i],v[i]);hi3[i]=std::max(hi3[i],v[i]);}}
        for(int k=0;k<3;++k) {psx_mod_write_half(piece+4+2*k,(uint16_t)(int16_t)lo3[k]);psx_mod_write_half(piece+12+2*k,(uint16_t)(int16_t)hi3[k]);}
        psx_mod_write_half(piece+0x14,(uint16_t)nv);psx_mod_write_word(piece+0x18,list_off);
        for(unsigned k=0;k<read_v;++k) {const unsigned src=k<nv?k:nv-1;psx_mod_write_word(piece+0x1c+8*k,w0s[src]);psx_mod_write_word(piece+0x20+8*k,rgbs[src]);}
        uint32_t cur=piece+list_off,b=0;
        for(unsigned kind=4;kind>=3;--kind) {
            const unsigned n=kind==4?quads:tris;if(!n) continue;
            psx_mod_write_word(cur,(kind==4?0x61u:0x60u)|n<<16);cur+=4;
            for(size_t t=first;t<to;++t) if(list[t]->nc==kind) {
                uint32_t word=0;for(unsigned k=0;k<kind;++k) word|=(b+k)<<(8*k);
                psx_mod_write_word(cur,word);psx_mod_write_half(cur+4,(uint16_t)(probe_tex()>=0?probe_tex():list[t]->tex));psx_mod_write_half(cur+6,0);cur+=8;b+=kind;
            }
        }
        psx_mod_write_word(cur,0xffu);
        psx_mod_write_word(roof_cap_block+8+8*count,room);psx_mod_write_word(roof_cap_block+12+8*count,piece);
        ++count;psx_mod_write_word(roof_cap_block+4,count);++pieces;built_tiles+=(unsigned)(to-first);
        if(trace) std::fprintf(stderr,"[TTK grille] level %u room %u: %zu faces built (piece %08x)\n",level,room,to-first,piece);
    }
    // The stone faces drawn as grille, left out of the host's draw (stray_world_face), only
    // when their room's grille faces were all built.
    std::vector<uint32_t> skip_now;
    for(size_t i=0;i<skips.size();++i) {
        uint32_t room=~0u;for(const Face& f:faces) if(f.rec==skips[i]) {room=f.room;break;}
        if(std::find(skipped_rooms.begin(),skipped_rooms.end(),room)==skipped_rooms.end()) skip_now.push_back(skips[i]);
    }
    psx_mod_write_word(roof_cap_block+grille_skip_level_at,~0u);psx_mod_write_word(roof_cap_block+grille_skip_list_at,0);
    if(!skip_now.empty() && used+4*skip_now.size()<=roof_cap_block_size) {
        for(size_t i=0;i<skip_now.size();++i) psx_mod_write_word(roof_cap_block+used+4*(uint32_t)i,skip_now[i]);
        psx_mod_write_word(roof_cap_block+grille_skip_list_at,(uint32_t)skip_now.size()<<16|used);
        psx_mod_write_word(roof_cap_block+grille_skip_level_at,level);
        used+=4*(uint32_t)skip_now.size();
    }
    if(trace) std::fprintf(stderr,"[TTK grille] level %u: %u see-through slabs (%u stone slabs drawn as grille, %u left as built; %u stretched panels redrawn, %u left), %u faces built in %u pieces, %u bands partly closed and %u without a stone entry left open, %u corners without a painted color (%.2f ms)\n",
        level,see_slabs,regrilled,regrill_failed,panels,panel_failed,built_tiles,pieces,partly,no_entry,unpainted,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
}

// Each frame of the live game thread (sky_borrow hook, after find_shafts).
// caps: this level builds roof caps (find_shafts rewrites the table on each load); otherwise
// the table still holds this level's faces from before a reload, so it starts empty.
void tick(uint32_t level,bool caps) {
    if(!roof_cap_block || psx_mod_replay_active() || !input_modernized() || off()) return;
    ++frame;
    const uint32_t loads=psx_mod_savestate_loads();
    if(level!=done_level || loads!=done_loads) {
        done_level=level;done_loads=loads;pending=true;frame=0;
        if(!caps) {psx_mod_write_word(roof_cap_block,~0u);psx_mod_write_word(roof_cap_block+4,0);}
        psx_mod_write_word(roof_cap_block+grille_skip_level_at,~0u);psx_mod_write_word(roof_cap_block+grille_skip_list_at,0);
    }
    if(!pending || frame<30) return;   // half a second for the level to settle
    static const int trace=std::getenv("DNTTK_GRILLE_BAND_TRACE")?std::atoi(std::getenv("DNTTK_GRILLE_BAND_TRACE")):0;
    // Until the snapshot is there, however long that takes: it is only taken in play, and a
    // game paused for 20 seconds as the level began had its bands left open for good.
    if(!near_clip_has_vram(level)) return;
    const auto vram=near_clip_vram(level);
    if(!vram || vram->size()<1024*512) return;
    pending=false;
    build(level,*vram,trace);
}
}
