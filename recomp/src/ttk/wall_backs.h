// D17CQ: a room is not seen through the back of a wall
// (documentation/730-d17cq-wall-backs.md).
//
// World faces are single-sided. Of a tall room beyond the camera room's wall
// the near side is culled and the inside of its far side shows, standing in
// the sky over the wall. The over-the-walls rule (draw_distance.inc,
// host_visibility.inc) asks here for each piece it would show: does a sight
// line reach any face of it without crossing the back of a wall?
//
// Upright faces and sloped roofs block; level ceilings and floors do not. The
// upright rectangles (nearly all walls) are looked up by the grid lines the
// sight line crosses, the rest one by one. A piece whose
// top is not above the eye is never hidden. A stray face alone does not show a
// piece: one that goes on in its own plane as a wall turned the other way, left
// on the outside of a closed room (LET THE GAMES BEGIN, room 30's shaft).
#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace ttk {
struct RoomWalls {
    struct Span {uint16_t at;int8_t out;int32_t top,bottom;};   // at: axis, line, cell; out: the side it shows on that axis
    struct Face {uint16_t piece;uint8_t n;bool stray;double p[4][3],normal[3];};
    // A sloped face with what the crossing test needs of it: its plane, the two
    // axes it is seen along best and its limits on them.
    struct Slope {uint8_t n,u,w;double normal[3],plane,lo[2],hi[2],p[4][2];};
    int32_t lo[3]{},hi[3]{};
    std::vector<Span> spans;          // sorted by `at`
    uint16_t first[2*33*33+1]{};
    std::vector<Face> faces;          // sorted by piece
    std::vector<Slope> slopes;        // sloped roofs and gables, tested one by one
    double slope_lo[3]{},slope_hi[3]{};
    std::vector<uint8_t> lines;       // grid lines with an upright wall: axis*33+line
    bool ok=false;
};
constexpr unsigned wall_at(unsigned axis,unsigned line,unsigned cell) {return (axis*33+line)*33+cell;}

// Mem: u8, u16, u32 over guest addresses. `record`: the 88-byte room record.
// `ok` stays false for anything malformed.
template<class Mem> void read_room_walls(const Mem& m,uint32_t record,RoomWalls& out) {
    out.ok=false;out.spans.clear();out.faces.clear();out.slopes.clear();
    for(unsigned k=0;k<3;++k) {out.slope_lo[k]=1e18;out.slope_hi[k]=-1e18;}
    const auto valid=[](uint32_t a,uint32_t bytes) {return a>=0x80010000u && !(a&3) && bytes<=0x1f0000u && a<=0x80200000u-bytes;};
    for(unsigned k=0;k<3;++k) {out.lo[k]=(int32_t)m.u32(record+4*k);out.hi[k]=(int32_t)m.u32(record+0x20+4*k);}
    const unsigned pieces=m.u8(record+0x32);
    const uint32_t list=m.u32(record+0x40);
    if(!pieces || !valid(list,4*pieces)) return;
    for(unsigned p=0;p<pieces;++p) {
        const uint32_t piece=m.u32(list+4*p);
        if(!valid(piece,0x1c)) return;
        const unsigned count=m.u16(piece+0x14);
        const uint32_t groups=m.u32(piece+0x18);
        if(!count || count>256 || groups>0x10000u || !valid(piece+groups,4)) return;
        uint32_t at=piece+groups;
        for(unsigned group=0;;++group) {
            if(group>8 || !valid(at,4)) return;
            const uint32_t head=m.u32(at);at+=4;
            const unsigned type=head&0xffff,number=head>>16;
            if(type==0xff) break;
            if((type!=0x60 && type!=0x61) || !valid(at,8*number)) return;
            const unsigned n=type==0x61?4:3;
            for(unsigned f=0;f<number;++f,at+=8) {
                int v[4][3];
                RoomWalls::Face face{};face.piece=(uint16_t)p;face.n=(uint8_t)n;
                for(unsigned k=0;k<n;++k) {
                    const unsigned i=m.u8(at+k);
                    if(i>=count) return;
                    const uint32_t w=m.u32(piece+0x1c+8*i);
                    v[k][0]=w&0xff;v[k][1]=w>>8&0xff;v[k][2]=w>>16&0xff;
                    if(v[k][0]>32 || v[k][2]>32) return;
                    face.p[k][0]=out.lo[0]+v[k][0]*1024.0;face.p[k][1]=out.lo[1]+v[k][1]*128.0;face.p[k][2]=out.lo[2]+v[k][2]*1024.0;
                }
                // The side it shows: against the corner order's normal (note 617, 1.7).
                for(unsigned t=0;t+2<n;++t) {
                    double a[3],b[3];
                    for(unsigned k=0;k<3;++k) {a[k]=face.p[t+1][k]-face.p[t][k];b[k]=face.p[t+2][k]-face.p[t][k];}
                    const double s=t?1:-1;   // a strip's second triangle turns the other way
                    face.normal[0]=s*(a[1]*b[2]-a[2]*b[1]);face.normal[1]=s*(a[2]*b[0]-a[0]*b[2]);face.normal[2]=s*(a[0]*b[1]-a[1]*b[0]);
                    if(face.normal[0]!=0 || face.normal[1]!=0 || face.normal[2]!=0) break;
                }
                out.faces.push_back(face);
                const bool double_sided=m.u16(at+6)&0x200;
                bool slope=face.normal[1]>0 && (face.normal[0]!=0 || face.normal[2]!=0);
                for(unsigned axis=0;axis<2 && !double_sided;++axis) {
                    const unsigned k=axis?2:0,o=axis?0:2;
                    int c0=INT_MAX,c1=INT_MIN;bool flat=true;
                    for(unsigned q=0;q<n;++q) {flat=flat && v[q][k]==v[0][k];c0=std::min(c0,v[q][o]);c1=std::max(c1,v[q][o]);}
                    if(!flat || c1<=c0 || face.normal[k]==0) continue;
                    int top=0,bottom=0;bool whole=n==4;
                    for(const int c:{c0,c1}) {
                        int t=INT_MAX,b=INT_MIN;
                        for(unsigned q=0;q<n;++q) if(v[q][o]==c) {t=std::min(t,v[q][1]);b=std::max(b,v[q][1]);}
                        if(c!=c0 && (t!=top || b!=bottom)) whole=false;
                        top=t;bottom=b;
                    }
                    if(!whole) {slope=true;continue;}
                    if(top>=bottom) continue;
                    for(int c=c0;c<c1;++c)
                        out.spans.push_back({(uint16_t)wall_at(axis,(unsigned)v[0][k],(unsigned)c),(int8_t)(face.normal[k]>0?1:-1),
                                             out.lo[1]+top*128,out.lo[1]+bottom*128});
                }
                if(slope && !double_sided) {
                    RoomWalls::Slope l{};l.n=face.n;
                    const double n0=std::fabs(face.normal[0]),n1=std::fabs(face.normal[1]),n2=std::fabs(face.normal[2]);
                    l.u=n0>=n1 && n0>=n2?1:0;l.w=n2>n0 && n2>n1?1:2;
                    for(unsigned k=0;k<3;++k) {l.normal[k]=face.normal[k];l.plane+=face.normal[k]*face.p[0][k];}
                    for(unsigned q=0;q<n;++q) {
                        l.p[q][0]=face.p[q][l.u];l.p[q][1]=face.p[q][l.w];
                        for(unsigned k=0;k<2;++k) {l.lo[k]=q?std::min(l.lo[k],l.p[q][k]):l.p[q][k];l.hi[k]=q?std::max(l.hi[k],l.p[q][k]):l.p[q][k];}
                        for(unsigned k=0;k<3;++k) {out.slope_lo[k]=std::min(out.slope_lo[k],face.p[q][k]);out.slope_hi[k]=std::max(out.slope_hi[k],face.p[q][k]);}
                    }
                    out.slopes.push_back(l);
                }
            }
        }
    }
    // Stray: an edge shared with a wall of the same plane that looks the other way.
    const auto upright=[](const RoomWalls::Face& f) {return f.normal[1]==0 && (f.normal[0]!=0)!=(f.normal[2]!=0);};
    for(size_t a=0;a<out.faces.size();++a) for(size_t b=a+1;b<out.faces.size();++b) {
        RoomWalls::Face &f=out.faces[a],&g=out.faces[b];
        const unsigned k=f.normal[0]!=0?0:2;
        if(f.p[0][k]!=g.p[0][k] || f.normal[k]*g.normal[k]>=0 || !upright(f) || !upright(g)) continue;
        unsigned shared=0;
        for(unsigned c=0;c<f.n;++c) for(unsigned d=0;d<g.n;++d)
            shared+=f.p[c][0]==g.p[d][0] && f.p[c][1]==g.p[d][1] && f.p[c][2]==g.p[d][2];
        if(shared==2) f.stray=g.stray=true;
    }
    std::sort(out.spans.begin(),out.spans.end(),[](const auto& a,const auto& b) {
        return a.at!=b.at?a.at<b.at:a.out!=b.out?a.out<b.out:a.top<b.top;
    });
    size_t kept=0;                    // walls standing on each other are one
    for(const auto& w:out.spans) {
        if(kept && out.spans[kept-1].at==w.at && out.spans[kept-1].out==w.out && w.top<=out.spans[kept-1].bottom)
            out.spans[kept-1].bottom=std::max(out.spans[kept-1].bottom,w.bottom);
        else out.spans[kept++]=w;
    }
    out.spans.resize(kept);
    out.lines.clear();
    for(const auto& w:out.spans) if(const auto l=(uint8_t)(w.at/33);out.lines.empty() || out.lines.back()!=l) out.lines.push_back(l);
    size_t s=0;
    for(unsigned i=0;i<2*33*33;++i) {
        out.first[i]=(uint16_t)s;
        while(s<out.spans.size() && out.spans[s].at==i) ++s;
    }
    out.first[2*33*33]=(uint16_t)s;
    out.ok=s<65535;
}

// The line from the eye to a point, with what every box and wall test needs of it.
struct SightLine {
    double eye[3],d[3],inverse[3];
    SightLine(const double from[3],const double to[3]) {
        for(unsigned k=0;k<3;++k) {eye[k]=from[k];d[k]=to[k]-from[k];inverse[k]=d[k]!=0?1/d[k]:0;}
    }
    template<class T> bool meets(const T lo[3],const T hi[3]) const {
        double t0=0,t1=1;
        for(unsigned k=0;k<3;++k) {
            if(d[k]==0) {if(eye[k]<lo[k] || eye[k]>hi[k]) return false;continue;}
            const double u=(lo[k]-eye[k])*inverse[k],v=(hi[k]-eye[k])*inverse[k];
            t0=std::max(t0,std::min(u,v));t1=std::min(t1,std::max(u,v));
        }
        return t0<=t1;
    }
};
inline bool crosses_slope(const RoomWalls::Slope& f,const SightLine& l) {
    const double a=f.plane-(f.normal[0]*l.eye[0]+f.normal[1]*l.eye[1]+f.normal[2]*l.eye[2]);
    if(a<=0) return false;                        // from its back to its front only
    const double b=f.normal[0]*l.d[0]+f.normal[1]*l.d[1]+f.normal[2]*l.d[2];
    if(b<=0 || a<=b*0.0001 || a>=b*0.999) return false;
    const double t=a/b,x=l.eye[f.u]+t*l.d[f.u],z=l.eye[f.w]+t*l.d[f.w];
    if(x<f.lo[0] || x>f.hi[0] || z<f.lo[1] || z>f.hi[1]) return false;
    for(unsigned q=0;q+2<f.n;++q) {
        bool plus=false,minus=false;
        for(unsigned e=0;e<3;++e) {
            const double* i=f.p[q+e];const double* j=f.p[q+(e+1)%3];
            const double side=(j[0]-i[0])*(z-i[1])-(j[1]-i[1])*(x-i[0]);
            plus|=side>0;minus|=side<0;
        }
        if(!(plus && minus)) return true;
    }
    return false;
}
// Does the line cross the back of one of the room's walls? `slope`: the sloped
// face to ask first, set to the one that was crossed.
inline bool crosses_wall_back(const RoomWalls& r,const SightLine& l,unsigned& slope) {
    if(!r.ok || !l.meets(r.lo,r.hi)) return false;
    if(slope<r.slopes.size() && crosses_slope(r.slopes[slope],l)) return true;
    for(unsigned axis=0;axis<2;++axis) {
        const unsigned k=axis?2:0,o=axis?0:2;
        const double d=l.d[k],from=(l.eye[k]-r.lo[k])/1024.0,to=from+d/1024.0;
        if(std::fabs(d)<1) continue;
        const int a=(int)std::ceil(std::max(std::min(from,to),0.0)),b=(int)std::floor(std::min(std::max(from,to),32.0));
        for(int line=a;line<=b;++line) {
            const double t=(r.lo[k]+line*1024.0-l.eye[k])*l.inverse[k];
            if(t<=0.0001 || t>=0.999) continue;       // the wall the point itself is on
            const double across=(l.eye[o]+t*l.d[o]-r.lo[o])/1024.0;
            if(across<0 || across>=33) continue;
            const double y=l.eye[1]+t*l.d[1];
            const unsigned at=wall_at(axis,(unsigned)line,(unsigned)across);
            for(unsigned s=r.first[at];s<r.first[at+1];++s) {
                const auto& w=r.spans[s];
                if(y>=w.top && y<=w.bottom && (d>0)==(w.out>0)) return true;
            }
        }
    }
    if(!r.slopes.empty() && l.meets(r.slope_lo,r.slope_hi))
        for(unsigned s=0;s<r.slopes.size();++s) if(crosses_slope(r.slopes[s],l)) {slope=s;return true;}
    return false;
}
inline bool crosses_wall_back(const RoomWalls& r,const double eye[3],const double to[3]) {
    unsigned slope=~0u;
    return crosses_wall_back(r,SightLine(eye,to),slope);
}

// One wall of the room, seen from behind, covers the whole box: the box's outline
// on the wall's plane lies on it.
inline bool wall_back_covers(const RoomWalls& r,const double eye[3],const double lo[3],const double hi[3]) {
    if(!r.ok) return false;
    for(const unsigned l:r.lines) {
        const unsigned axis=l/33,k=axis?2:0,o=axis?0:2;
        const double plane=r.lo[k]+(l%33)*1024.0,reach=plane-eye[k];
        const bool up=reach>0;
        if(up?lo[k]<=plane+16:hi[k]>=plane-16) continue;   // wholly beyond the wall
        if(std::fabs(reach)<1) continue;
        const double t0=reach/(lo[k]-eye[k]),t1=reach/(hi[k]-eye[k]);
        double range[2][2];
        for(unsigned q=0;q<2;++q) {
            const unsigned c=q?1:o;
            const double a=lo[c]-eye[c],b=hi[c]-eye[c];
            range[q][0]=eye[c]+std::min(a*t0,a*t1);range[q][1]=eye[c]+std::max(b*t0,b*t1);
        }
        const double c0=(range[0][0]-r.lo[o])/1024.0,c1=(range[0][1]-r.lo[o])/1024.0;
        if(c0<0 || c1>=33) continue;
        bool all=true;
        for(unsigned c=(unsigned)c0;all && c<=(unsigned)c1;++c) {
            const unsigned at=wall_at(axis,l%33,c);
            all=false;
            for(unsigned s=r.first[at];s<r.first[at+1] && !all;++s) {
                const auto& w=r.spans[s];
                all=up==(w.out>0) && w.top<=range[1][0] && w.bottom>=range[1][1];
            }
        }
        if(all) return true;
    }
    return false;
}

// True when the piece cannot be seen: every face turned to the eye, but at most
// one stray one, lies at its middle and near each corner behind the back of a
// wall of `through`.
template<class Rooms> bool piece_behind_walls(const RoomWalls& room,unsigned piece,const double eye[3],const Rooms& through) {
    if(!room.ok) return false;
    auto f=std::lower_bound(room.faces.begin(),room.faces.end(),piece,[](const auto& a,unsigned p) {return a.piece<p;});
    double lo[3]={1e18,1e18,1e18},hi[3]={-1e18,-1e18,-1e18};
    for(auto q=f;q!=room.faces.end() && q->piece==piece;++q) for(unsigned c=0;c<q->n;++c)
        for(unsigned k=0;k<3;++k) {lo[k]=std::min(lo[k],q->p[c][k]);hi[k]=std::max(hi[k],q->p[c][k]);}
    if(lo[1]>=eye[1]) return false;
    for(const RoomWalls* w:through) if(w && wall_back_covers(*w,eye,lo,hi)) return true;
    bool stray=false;
    unsigned slope=~0u;
    const RoomWalls* last=nullptr;    // the next point is mostly behind the same room's walls
    for(;f!=room.faces.end() && f->piece==piece;++f) {
        double facing=0,middle[3]={0,0,0};
        for(unsigned k=0;k<3;++k) {
            facing+=f->normal[k]*(eye[k]-f->p[0][k]);
            for(unsigned c=0;c<f->n;++c) middle[k]+=f->p[c][k]/f->n;
        }
        if(facing<=0) continue;
        for(unsigned c=0;c<=f->n;++c) {
            double to[3];
            for(unsigned k=0;k<3;++k) to[k]=c<f->n?f->p[c][k]+(middle[k]-f->p[c][k])*0.1:middle[k];
            const SightLine line(eye,to);
            bool blocked=last && crosses_wall_back(*last,line,slope);
            if(!blocked) for(const RoomWalls* w:through) if(unsigned s=~0u;w && w!=last && crosses_wall_back(*w,line,s)) {blocked=true;last=w;slope=s;break;}
            if(blocked) continue;
            if(!f->stray || stray) return false;
            stray=true;break;
        }
    }
    return true;
}
}
