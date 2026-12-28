// D45B: HOG HEAVEN's forecourt pieces (hog_forecourt.h). Included by
// sky_borrow.cpp after build_exit_tunnel; called from find_shafts.
//
// One world piece per group of ttk-court.pack and one daylit copy of
// each corridor piece, each at the caps block's end preceded by the 16-byte
// marker the D45A tunnel uses (exit_tunnel_magic, the room, the piece it stands
// for or 0): host visibility then leaves a copied original out and the lamp
// bake takes the new pieces as room 43's own (exit_tunnel.h).
struct CapVert {uint32_t w0,rgb;};
struct CapFace {unsigned n;uint8_t idx[4];int16_t tex;uint16_t flags;};
// Writes one piece (header from `header_from`) and its marker; false when it does not fit.
static bool write_marked_piece(uint32_t room,uint32_t stands_for,uint32_t header_from,const std::vector<CapVert>& verts,
                               const std::vector<CapFace>& faces,std::vector<std::pair<uint32_t,uint32_t>>& caps,uint32_t& block_end) {
    const unsigned nv=(unsigned)verts.size(),read_v=(nv+2)/3*3;
    if(!nv || read_v>255) return false;
    unsigned quads=0,tris=0;for(const CapFace& f:faces) (f.n==4?quads:tris)++;
    const uint32_t list_off=(0x1c+8*read_v+15)&~15u,bytes=list_off+(quads?4+8*quads:0)+(tris?4+8*tris:0)+4;
    if(caps.size()>=roof_cap_table_max || block_end+16+bytes>roof_cap_block_size) return false;
    const uint32_t mark=roof_cap_block+block_end,piece=mark+16;block_end=(block_end+16+bytes+15)&~15u;
    psx_mod_write_word(mark,exit_tunnel_magic);psx_mod_write_word(mark+4,room);psx_mod_write_word(mark+8,stands_for);psx_mod_write_word(mark+12,0);
    for(uint32_t k=0;k<0x1c;k+=4) psx_mod_write_word(piece+k,psx_mod_read_word(header_from+k));
    int32_t lo[3]={INT32_MAX,INT32_MAX,INT32_MAX},hi[3]={INT32_MIN,INT32_MIN,INT32_MIN};
    for(const CapVert& v:verts) {
        const int32_t p[3]={(int16_t)(((v.w0&0xff)<<10)&0xffff),(int16_t)((((v.w0>>8)&0xff)<<7)&0xffff),(int16_t)((((v.w0>>16)&0xff)<<10)&0xffff)};
        for(int k=0;k<3;++k) {lo[k]=std::min(lo[k],p[k]);hi[k]=std::max(hi[k],p[k]);}
    }
    for(int k=0;k<3;++k) {psx_mod_write_half(piece+4+2*k,(uint16_t)(int16_t)lo[k]);psx_mod_write_half(piece+12+2*k,(uint16_t)(int16_t)hi[k]);}
    psx_mod_write_half(piece+0x14,(uint16_t)read_v);psx_mod_write_word(piece+0x18,list_off);
    for(unsigned k=0;k<read_v;++k) {const CapVert& v=verts[k<nv?k:nv-1];psx_mod_write_word(piece+0x1c+8*k,v.w0);psx_mod_write_word(piece+0x20+8*k,v.rgb);}
    uint32_t out=piece+list_off;
    for(unsigned kind=4;kind>=3;--kind) {
        const unsigned n=kind==4?quads:tris;if(!n) continue;
        psx_mod_write_word(out,(kind==4?0x61u:0x60u)|n<<16);out+=4;
        for(const CapFace& f:faces) if(f.n==kind) {
            uint32_t word=0;for(unsigned j=0;j<kind;++j) word|=(uint32_t)f.idx[j]<<(8*j);
            psx_mod_write_word(out,word);psx_mod_write_half(out+4,(uint16_t)f.tex);psx_mod_write_half(out+6,f.flags);out+=8;
        }
    }
    psx_mod_write_word(out,0xffu);
    caps.push_back({room,piece});
    return true;
}
static bool build_hog_forecourt(uint32_t table,uint32_t rooms,std::vector<std::pair<uint32_t,uint32_t>>& caps,uint32_t& block_end,bool trace) {
    const Forecourt& fc=hog_forecourt;
    const ForecourtCourt& court=forecourt_court();
    auto say=[&](const char* why){if(trace) std::fprintf(stderr,"[TTK sky] D45B level %u room %u: forecourt not built (%s)\n",fc.level,fc.room,why);return false;};
    if(fc.room>=rooms) return say("no such room");
    const uint32_t a=table+88*fc.room;
    for(int k=0;k<3;++k) if((int32_t)psx_mod_read_word(a+4*k)!=fc.org[k] || (int32_t)psx_mod_read_word(a+0x20+4*k)!=fc.max[k]) return say("its box differs");
    const unsigned npieces=psx_mod_read_byte(a+0x32);
    const uint32_t list=psx_mod_read_word(a+0x40);
    if(npieces!=4 || list<0x80010000u || list>0x801ffffcu || (list&3)) return say("not its four pieces");
    // The texture entries the court uses must be in the level's table (the
    // level's own entries; a different table is a different level).
    int16_t top_tex=0;for(const ForecourtFace& f:court.faces) top_tex=std::max(top_tex,f.tex);
    uint32_t header_from=0;
    unsigned copied=0;
    // The corridor's pieces (every corner between the mouth and the room's
    // east end): copied, painted toward daylight from the trigger to the mouth.
    for(unsigned i=0;i<npieces;++i) {
        const uint32_t src=psx_mod_read_word(list+4*i);
        if(src<0x80010000u || src>0x801f0000u || (src&3)) return say("no piece");
        if(!header_from) header_from=src;
        const unsigned count=psx_mod_read_half(src+0x14);
        if(!count || count>255) return say("vertex count");
        bool corridor=true;
        std::vector<CapVert> verts(count);
        for(unsigned v=0;v<count;++v) {
            const uint32_t w0=psx_mod_read_word(src+0x1c+8*v),w1=psx_mod_read_word(src+0x20+8*v);
            const int32_t x=fc.org[0]+(int16_t)(((w0&0xff)<<10)&0xffff);
            corridor&=x>=fc.mouth_x;
            double t=std::clamp(double(x-fc.trigger_x)/double(fc.mouth_x-fc.trigger_x),0.0,1.0);
            t=std::pow(t,forecourt_day_curve)*forecourt_day_strength;
            uint32_t rgb=0;
            for(int c=0;c<3;++c) {const double base=(w1>>(8*c))&0xff;rgb|=(uint32_t)std::clamp((int)std::lround(base+(forecourt_day[c]-base)*t),0,255)<<(8*c);}
            verts[v]={w0,rgb};
        }
        if(!corridor) continue;
        std::vector<CapFace> faces;
        uint32_t cur=src+psx_mod_read_word(src+0x18);
        for(unsigned guard=0;guard<4;++guard) {
            const uint32_t h=psx_mod_read_word(cur);cur+=4;
            const uint32_t type=h&0xffff,m=h>>16;
            if(type==0xff) break;
            if((type!=0x60 && type!=0x61) || !m || m>512) return say("face list");
            for(uint32_t k=0;k<m;++k,cur+=8) {
                const uint32_t word=psx_mod_read_word(cur);
                CapFace f{type==0x61?4u:3u,{},(int16_t)psx_mod_read_half(cur+4),psx_mod_read_half(cur+6)};
                for(unsigned j=0;j<f.n;++j) {f.idx[j]=uint8_t(word>>(8*j));if(f.idx[j]>=count) return say("corner index");}
                faces.push_back(f);
            }
        }
        if(!write_marked_piece(fc.room,src,src,verts,faces,caps,block_end)) return say("caps block full (corridor)");
        ++copied;
    }
    if(copied!=2) return say("the corridor is not two pieces");
    // The court, piece by piece.
    unsigned built=0,nfaces=0;
    for(unsigned p=0;p<court.pieces;++p) {
        std::map<uint64_t,uint8_t> index;std::vector<CapVert> verts;std::vector<CapFace> faces;
        for(const ForecourtFace& f:court.faces) {
            if(f.piece!=p) continue;
            CapFace out{f.n,{},f.tex,f.flags};
            for(unsigned j=0;j<f.n;++j) {
                const uint32_t w0=uint32_t(uint8_t(f.x[j]&63))|uint32_t(f.y[j])<<8|uint32_t(uint8_t(f.z[j]&63))<<16;
                const uint64_t key=uint64_t(w0)<<32|f.rgb[j];
                auto it=index.find(key);
                if(it==index.end()) {
                    if(verts.size()>=255) return say("over one piece's corner bytes");
                    it=index.emplace(key,(uint8_t)verts.size()).first;verts.push_back({w0,f.rgb[j]});
                }
                out.idx[j]=it->second;
            }
            faces.push_back(out);
        }
        if(faces.empty()) continue;
        if(!write_marked_piece(fc.room,0,header_from,verts,faces,caps,block_end)) return say("caps block full (court)");
        ++built;nfaces+=(unsigned)faces.size();
    }
    if(trace) std::fprintf(stderr,"[TTK sky] D45B level %u room %u: forecourt built: %u court pieces, %u faces (entries up to %d), %u corridor pieces painted toward daylight; caps block %u of %u bytes\n",
                           fc.level,fc.room,built,nfaces,top_tex,copied,block_end,roof_cap_block_size);
    return true;
}
