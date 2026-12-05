// D70: the level map's floors and lines from a level's own room meshes. The
// layout is described in automap.cpp's header and note 612; pure (no game
// state), so tests/local/automap_native.cpp runs it on a synthetic level.
#include "automap_build.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <functional>
#include <unordered_map>

namespace ttk {
namespace {
constexpr uint32_t rooms_ptr=0x800da454u,rooms_count=0x800da47cu,room_size=88,context=0x800d67a8u;
struct Mem {
    const uint8_t* m;
    bool ok(uint32_t a,uint32_t n=4) const {return a>=0x80010000u && a+n<=0x80200000u;}
    uint32_t w(uint32_t a) const {if(!ok(a))return 0;uint32_t v;std::memcpy(&v,&m[a&0x1fffff],4);return v;}
    uint16_t h(uint32_t a) const {if(!ok(a,2))return 0;uint16_t v;std::memcpy(&v,&m[a&0x1fffff],2);return v;}
    uint8_t b(uint32_t a) const {return ok(a,1)?m[a&0x1fffff]:0;}
    int32_t i(uint32_t a) const {return (int32_t)w(a);}
};
inline int s16(unsigned x) {return x>=0x8000?int(x)-0x10000:int(x);}
struct V3 {int x,y,z;};
inline uint64_t vkey(const V3& v) {
    return (uint64_t(uint32_t(v.x+(1<<20))&0x1fffff)<<42)|(uint64_t(uint32_t(v.y+(1<<20))&0x1fffff)<<21)|uint64_t(uint32_t(v.z+(1<<20))&0x1fffff);
}
struct EdgeKey {uint64_t a,b;bool operator==(const EdgeKey& o)const{return a==o.a&&b==o.b;}};
struct EdgeHash {size_t operator()(const EdgeKey& k)const{return std::hash<uint64_t>()(k.a*0x9e3779b97f4a7c15ull^k.b);}};
struct EdgeInfo {V3 p0{},p1{};int floors=0;int room[2]={-1,-1};bool up=false,down=false;};

}   // namespace

std::shared_ptr<AutomapGeo> automap_build(const uint8_t* ram,uint32_t level,double step_height) {
    const auto t0=std::chrono::steady_clock::now();
    Mem r{ram};
    auto g=std::make_shared<AutomapGeo>();
    g->level=level;g->table=r.w(rooms_ptr);g->count=r.w(rooms_count);
    if(!g->count || g->count>256 || !r.ok(g->table,g->count*room_size)) return nullptr;
    const uint32_t textures=r.w(context+0x58);
    std::unordered_map<EdgeKey,EdgeInfo,EdgeHash> edges;edges.reserve(1<<17);
    g->portals.resize(g->count);
    auto edge=[&](const V3& a,const V3& b)->EdgeInfo& {
        uint64_t ka=vkey(a),kb=vkey(b);
        EdgeInfo& e=edges[ka<kb?EdgeKey{ka,kb}:EdgeKey{kb,ka}];
        if(!e.floors && !e.up && !e.down) {e.p0=ka<kb?a:b;e.p1=ka<kb?b:a;}
        return e;
    };
    for(uint32_t k=0;k<g->count;++k) {
        const uint32_t a=g->table+k*room_size;
        const int ox=r.i(a),oy=r.i(a+4),oz=r.i(a+8);
        const unsigned pc=r.b(a+0x30);const uint32_t pl=r.w(a+0x38);
        if(pc && pc<=64 && r.ok(pl,pc*36) && !(pl&3))
            for(unsigned p=0;p<pc;++p) {
                const int t=s16(r.h(pl+p*36+14));
                if(t>=0 && uint32_t(t)<g->count && uint32_t(t)!=k) g->portals[k].push_back(uint16_t(t));
            }
        const unsigned pieces=r.b(a+0x32);const uint32_t list=r.w(a+0x40);
        for(unsigned pi=0;pi<pieces && r.ok(list+4*pi);++pi) {
            const uint32_t piece=r.w(list+4*pi);
            if(!r.ok(piece,0x1c) || piece>0x801f0000u) continue;
            const unsigned count=r.h(piece+0x14);
            if(!count || count>256 || !r.ok(piece+0x1c,8*count)) continue;
            V3 v[256];uint32_t col[256];
            for(unsigned j=0;j<count;++j) {
                const uint32_t w0=r.w(piece+0x1c+8*j);
                v[j]={ox+s16(((w0&0xff)<<10)&0xffff),oy+s16((((w0>>8)&0xff)<<7)&0xffff),oz+s16((((w0>>16)&0xff)<<10)&0xffff)};
                col[j]=r.w(piece+0x1c+8*j+4)&0xffffff;
            }
            uint32_t cur=piece+r.w(piece+0x18);
            for(unsigned guard=0;guard<257;++guard) {
                const uint32_t hd=r.w(cur);cur+=4;
                const unsigned type=hd&0xffff,n=hd>>16;
                if(type==0xff || (type!=0x60 && type!=0x61) || !n || n>4096 || !r.ok(cur,8*n)) break;
                const unsigned corners=type==0x60?3:4;
                for(unsigned q=0;q<n;++q,cur+=8) {
                    const uint32_t word=r.w(cur);
                    unsigned idx[4];bool bad=false;
                    for(unsigned j=0;j<corners;++j) {idx[j]=(word>>(8*j))&0xff;bad|=idx[j]>=count;}
                    if(bad) continue;
                    const int tex=s16(r.h(cur+4));
                    const uint32_t entry=textures+uint32_t(tex*12);
                    const uint32_t t1=r.w(entry),t2=r.w(entry+4),t3=r.w(entry+8);
                    const unsigned uv[4]={t1&0xffff,t2&0xffff,t3&0xffff,t3>>16};
                    const unsigned clut=t1>>16,page=t2>>16;
                    const unsigned tris[2][3]={{0,1,2},{1,3,2}};
                    unsigned lu0=255,lv0=255,lu1=0,lv1=0;
                    for(unsigned j=0;j<corners;++j) {lu0=std::min(lu0,uv[j]&0xff);lu1=std::max(lu1,uv[j]&0xff);lv0=std::min(lv0,uv[j]>>8);lv1=std::max(lv1,uv[j]>>8);}
                    for(unsigned t=0;t<(corners==4?2u:1u);++t) {
                        const V3& A=v[idx[tris[t][0]]];const V3& B=v[idx[tris[t][1]]];const V3& C=v[idx[tris[t][2]]];
                        if(vkey(A)==vkey(B) || vkey(B)==vkey(C) || vkey(A)==vkey(C)) continue;
                        const double ux=B.x-A.x,uy=B.y-A.y,uz=B.z-A.z,vx=C.x-A.x,vy=C.y-A.y,vz=C.z-A.z;
                        const double nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
                        const double ln=std::sqrt(nx*nx+ny*ny+nz*nz);
                        if(ln<1) continue;
                        const double up=ny/ln;
                        ++g->faces;
                        const V3* P[3]={&A,&B,&C};
                        if(up>=0.45) {
                            ++g->floor_tris;
                            for(unsigned j=0;j<3;++j) {
                                const unsigned c=tris[t][j];
                                const uint32_t rgb=col[idx[c]];
                                const float f[TTK_AUTOMAP_FLOOR_FLOATS]={
                                    float(P[j]->x),float(P[j]->y),float(P[j]->z),float(uv[c]&0xff),float(uv[c]>>8),float(k),
                                    float(rgb&0xff),float((rgb>>8)&0xff),float((rgb>>16)&0xff),
                                    float((clut&0x3f)*16),float((clut>>6)&0x1ff),float((page&0xf)*64),float(((page>>4)&1)*256),float((page>>7)&3),
                                    float(lu0),float(lv0),float(lu1),float(lv1)};
                                g->floors.insert(g->floors.end(),f,f+TTK_AUTOMAP_FLOOR_FLOATS);
                            }
                            for(unsigned j=0;j<3;++j) {
                                EdgeInfo& e=edge(*P[j],*P[(j+1)%3]);
                                if(e.floors<2) e.room[e.floors]=int(k);
                                ++e.floors;
                            }
                        } else if(up>-0.45) {
                            ++g->walls;
                            // A wall face rising above an edge, or falling below it.
                            for(unsigned j=0;j<3;++j) {
                                const V3& a2=*P[j];const V3& b2=*P[(j+1)%3];const V3& o=*P[(j+2)%3];
                                EdgeInfo& e=edge(a2,b2);
                                const int ey=(a2.y+b2.y)/2;
                                if(o.y<ey-1) e.up=true;
                                if(o.y>ey+1) e.down=true;
                            }
                        } else ++g->ceilings;
                    }
                }
            }
        }
    }
    // Boundary edges, merged where an upper floor's edge lies over a lower one's.
    struct Seg {int y0,y1;int top,bottom;int kind;int room;};
    struct XZ {int x0,z0,x1,z1;bool operator==(const XZ& o)const{return x0==o.x0&&z0==o.z0&&x1==o.x1&&z1==o.z1;}};
    struct XZHash {size_t operator()(const XZ& k)const{return std::hash<uint64_t>()((uint64_t(uint32_t(k.x0))*73856093u)^(uint64_t(uint32_t(k.z0))<<21)^(uint64_t(uint32_t(k.x1))*19349663u)^(uint64_t(uint32_t(k.z1))<<42));}};
    struct Group {V3 a{},b{};int top=1<<30,bottom=-(1<<30);int count=0;bool ledge=false;int room=-1;};
    std::unordered_map<XZ,Group,XZHash> groups;
    auto push_line=[&](const V3& a,const V3& b,int kind,int room,int other) {
        const float f[TTK_AUTOMAP_LINE_FLOATS]={float(a.x),float(a.y),float(a.z),float(b.x),float(b.y),float(b.z),float(kind),float(room),float(other)};
        g->lines.insert(g->lines.end(),f,f+TTK_AUTOMAP_LINE_FLOATS);
    };
    for(auto& [key,e]:edges) {
        if(e.floors==2 && e.room[0]!=e.room[1] && e.room[0]>=0 && e.room[1]>=0) {
            push_line(e.p0,e.p1,TTK_AUTOMAP_LINE_FRONTIER,e.room[0],e.room[1]);++g->frontier_lines;continue;
        }
        if(e.floors!=1) continue;
        V3 a=e.p0,b=e.p1;
        if(a.x>b.x || (a.x==b.x && a.z>b.z)) std::swap(a,b);
        Group& gr=groups[XZ{a.x,a.z,b.x,b.z}];
        const int y=std::min(a.y,b.y);
        if(y<gr.top) {gr.top=y;gr.a=a;gr.b=b;gr.room=e.room[0];}
        gr.bottom=std::max(gr.bottom,std::max(a.y,b.y));
        ++gr.count;
        gr.ledge|=e.down && !e.up;
    }
    for(auto& [key,gr]:groups) {
        int kind=TTK_AUTOMAP_LINE_WALL;
        const int drop=gr.bottom-gr.top;
        if(gr.count>1 && drop>0) kind=drop<step_height?TTK_AUTOMAP_LINE_STEP:TTK_AUTOMAP_LINE_LEDGE;
        else if(gr.ledge) kind=TTK_AUTOMAP_LINE_LEDGE;
        push_line(gr.a,gr.b,kind,gr.room,-1);
        (kind==TTK_AUTOMAP_LINE_WALL?g->wall_lines:kind==TTK_AUTOMAP_LINE_STEP?g->step_lines:g->ledge_lines)++;
    }
    g->build_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    return g;
}

// A scan of every floor triangle (a level has a few thousand; once a game
// frame, only while Duke is off his floor): a bounding-box reject, then the
// point's barycentric weights on the x/z plane give the height under it.
bool automap_floor_under(const AutomapGeo& g,double x,double z,double top,double& y,int& room) {
    constexpr size_t F=TTK_AUTOMAP_FLOOR_FLOATS;
    bool found=false;
    const float* f=g.floors.data();
    for(size_t i=0;i+3*F<=g.floors.size();i+=3*F) {
        const float* A=f+i;const float* B=A+F;const float* C=B+F;
        if(x<std::min({A[0],B[0],C[0]}) || x>std::max({A[0],B[0],C[0]}) ||
           z<std::min({A[2],B[2],C[2]}) || z>std::max({A[2],B[2],C[2]})) continue;
        const double d=double(B[0]-A[0])*(C[2]-A[2])-double(C[0]-A[0])*(B[2]-A[2]);
        if(std::abs(d)<1) continue;   // seen edge-on from above
        const double u=((x-A[0])*(C[2]-A[2])-(C[0]-A[0])*(z-A[2]))/d;
        const double v=((B[0]-A[0])*(z-A[2])-(x-A[0])*(B[2]-A[2]))/d;
        constexpr double e=1e-6;
        if(u<-e || v<-e || u+v>1+e) continue;
        const double h=A[1]+u*(B[1]-A[1])+v*(C[1]-A[1]);
        if(h<top || (found && h>=y)) continue;
        y=h;room=int(A[5]);found=true;
    }
    return found;
}

}   // namespace ttk
