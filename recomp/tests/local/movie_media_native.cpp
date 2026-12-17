// D18F: the recomp's movie decoder and STR demultiplexer on synthetic data
// (note 657). No retail data: frames are written with the test encoder
// (BitWriter, bs_put_ac) and sectors are built here.
#include "movie_codec.h"
#include "movie_str.h"
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace ttk::media;

namespace {
// A version 2 frame: header, then blocks (Cr, Cb, Y0..Y3 a macroblock).
struct Block {int dc;std::vector<std::pair<int,int>> ac;};
std::vector<uint8_t> frame(int qscale,const std::vector<Block>& blocks) {
    std::vector<uint8_t> out(8+4096,0);
    BitWriter w;w.out=out.data()+8;w.cap=4096;
    for(const Block& b:blocks) {
        w.put((uint32_t)b.dc&0x3ff,10);
        for(auto [run,level]:b.ac) assert(bs_put_ac(w,run,level));
        bs_put_eob(w);
    }
    w.flush();
    assert(!w.full);
    out.resize(8+w.bytes+64);   // the decoder's read-ahead stays in the buffer
    const uint32_t units=(uint32_t)((w.bytes*8/16+31)/32);
    out[0]=(uint8_t)units;out[1]=(uint8_t)(units>>8);out[2]=0x00;out[3]=0x38;
    out[4]=(uint8_t)qscale;out[5]=0;out[6]=2;out[7]=0;
    return out;
}
std::vector<Block> gray_macroblock(int ydc) {return {{0,{}},{0,{}},{ydc,{}},{ydc,{}},{ydc,{}},{ydc,{}}};}
int px(const std::vector<uint8_t>& rgb,int w,int x,int y,int c) {return rgb[3*((size_t)y*w+x)+c];}

void header() {
    BsHeader h;
    const std::vector<uint8_t> f=frame(7,gray_macroblock(0));
    assert(bs_header(f.data(),f.size(),h) && h.qscale==7 && h.version==2);
    std::vector<uint8_t> bad=f;bad[6]=3;
    assert(!bs_header(bad.data(),bad.size(),h));   // version 3 is refused
    bad=f;bad[3]=0x37;
    assert(!bs_header(bad.data(),bad.size(),h));
    assert(!bs_header(f.data(),7,h));
}
// The run-level halfwords the game's VLC would hand the MDEC.
void vlc_round_trip() {
    const std::vector<std::pair<int,int>> ac={{0,1},{0,-1},{1,2},{5,-3},{0,40},{2,-127},{62,1},{20,300},{0,-511}};
    std::vector<Block> blocks=gray_macroblock(-5);
    blocks[0]={100,ac};
    const std::vector<uint8_t> f=frame(9,blocks);
    uint16_t rl[256];
    const int n=bs_vlc(f.data(),f.size(),1,rl,256);
    assert(n==(int)(6+ac.size()+6));
    assert(rl[0]==(uint16_t)((9<<10)|100));
    for(size_t i=0;i<ac.size();++i) assert(rl[1+i]==(uint16_t)((ac[i].first<<10)|(ac[i].second&0x3ff)));
    assert(rl[1+ac.size()]==0xfe00);
    assert(rl[2+ac.size()]==(uint16_t)((9<<10)|0));
    assert(rl[n-2]==(uint16_t)((9<<10)|((-5)&0x3ff)));
    assert(rl[n-1]==0xfe00);
}
// A flat block decodes flat and gray; brighter with its DC.
void gray_levels() {
    int last=-1;
    for(int dc:{-60,-20,0,20,60}) {
        const std::vector<uint8_t> f=frame(2,gray_macroblock(dc));
        std::vector<uint8_t> rgb(16*16*3);
        assert(!bs_decode(f.data(),f.size(),16,16,rgb.data()));
        const int v=px(rgb,16,0,0,0);
        for(int y=0;y<16;++y) for(int x=0;x<16;++x) for(int c=0;c<3;++c) assert(std::abs(px(rgb,16,x,y,c)-v)<=1);
        assert(v>last);
        last=v;
    }
}
// Macroblocks run down each 16-pixel column, then across.
void macroblock_order() {
    std::vector<Block> blocks;
    for(int dc:{-60,60,0,0}) {auto m=gray_macroblock(dc);blocks.insert(blocks.end(),m.begin(),m.end());}
    const std::vector<uint8_t> f=frame(2,blocks);
    std::vector<uint8_t> rgb(32*32*3);
    assert(!bs_decode(f.data(),f.size(),32,32,rgb.data()));
    const int top_left=px(rgb,32,4,4,1),bottom_left=px(rgb,32,4,20,1),top_right=px(rgb,32,20,4,1);
    assert(top_left<top_right && bottom_left>top_right);   // second macroblock is below the first
}
// Chroma: Cr alone makes red the strongest channel.
void chroma() {
    std::vector<Block> blocks=gray_macroblock(0);
    blocks[0].dc=40;   // Cr
    const std::vector<uint8_t> f=frame(2,blocks);
    std::vector<uint8_t> rgb(16*16*3);
    assert(!bs_decode(f.data(),f.size(),16,16,rgb.data()));
    assert(px(rgb,16,8,8,0)>px(rgb,16,8,8,1) && px(rgb,16,8,8,0)>px(rgb,16,8,8,2));
}
void malformed() {
    std::vector<uint8_t> f=frame(2,gray_macroblock(10));
    std::vector<uint8_t> rgb(32*16*3);
    assert(bs_decode(f.data(),f.size(),32,16,rgb.data()));   // a second macroblock that is not there
    assert(bs_decode(f.data(),f.size(),15,16,rgb.data()));   // not a multiple of 16
    std::fill(f.begin()+8,f.end(),0);                          // no valid codes at all
    assert(bs_decode(f.data(),f.size(),16,16,rgb.data()));
}
void rounding() {
    assert(rgb_to_555(0)==0 && rgb_to_555(3)==0 && rgb_to_555(4)==1 && rgb_to_555(255)==31 && rgb_to_555(251)==31);
}

// ---- STR sectors ----
std::vector<uint8_t> video_sector(uint32_t frame_no,int chunk,int chunks,uint32_t bytes,int w,int h,uint8_t fill) {
    std::vector<uint8_t> raw(raw_sector_bytes,0);
    raw[15]=2;                                   // Mode 2
    raw[16]=1;raw[17]=1;raw[18]=0x08;raw[19]=0;  // subheader: data
    std::memcpy(raw.data()+20,raw.data()+16,4);
    uint8_t* d=raw.data()+24;
    d[0]=0x60;d[1]=0x01;d[2]=0x01;d[3]=0x80;
    d[4]=(uint8_t)chunk;d[6]=(uint8_t)chunks;
    std::memcpy(d+8,&frame_no,4);std::memcpy(d+12,&bytes,4);
    d[16]=(uint8_t)w;d[17]=(uint8_t)(w>>8);d[18]=(uint8_t)h;d[19]=(uint8_t)(h>>8);
    std::memset(d+32,fill,2016);
    return raw;
}
void demux() {
    StrDemux dm;StrFrame out;
    const uint32_t bytes=3000;
    auto a=video_sector(7,0,2,bytes,320,240,0xaa),b=video_sector(7,1,2,bytes,320,240,0xbb);
    assert(str_classify(a.data())==StrSector::Video);
    assert(!dm.feed(a.data(),10,out));
    assert(dm.feed(b.data(),11,out));
    assert(out.number==7 && out.width==320 && out.height==240 && out.first_sector==10 && out.last_sector==11);
    assert(out.data.size()==bytes && out.data[0]==0xaa && out.data[2015]==0xaa && out.data[2016]==0xbb);
    // A chunk of another frame restarts the one being assembled.
    auto c=video_sector(8,0,2,bytes,320,240,0x11),d=video_sector(9,1,2,bytes,320,240,0x22);
    assert(!dm.feed(c.data(),20,out));
    assert(!dm.feed(d.data(),21,out));
    // Audio: Form 2 with submode 0x64.
    std::vector<uint8_t> au(raw_sector_bytes,0);
    au[15]=2;au[16]=1;au[17]=1;au[18]=0x64;au[19]=1;std::memcpy(au.data()+20,au.data()+16,4);
    StrAudioInfo ai;
    assert(str_classify(au.data(),&ai)==StrSector::Audio && ai.file==1 && ai.channel==1);
    std::vector<uint8_t> m1(raw_sector_bytes,0);m1[15]=1;
    assert(str_classify(m1.data())==StrSector::Other);
}
}  // namespace

int main() {
    header();vlc_round_trip();gray_levels();macroblock_order();chroma();malformed();rounding();demux();
    std::puts("movie media: 8 groups passed");
    return 0;
}
