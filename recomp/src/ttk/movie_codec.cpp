// D18F: the recomp's own MDEC bitstream decoder (movie_codec.h, note 657).
#include "movie_codec.h"
#include <algorithm>
#include <cstring>
#include <mutex>

namespace ttk::media {
namespace {

// The tables the game uploads (MOVIE.OVR 0x800cb4bc: SET_QUANT with the same
// table for luma and chroma, in zigzag order; 0x800cb540: SET_SCALE, the
// IDCT matrix row by row). Both are the standard PsyQ DecDCTReset tables.
constexpr uint8_t quant[64]={
    0x02,0x10,0x10,0x13,0x10,0x13,0x16,0x16,0x16,0x16,0x16,0x16,0x1a,0x18,0x1a,0x1b,
    0x1b,0x1b,0x1a,0x1a,0x1a,0x1a,0x1b,0x1b,0x1b,0x1d,0x1d,0x1d,0x22,0x22,0x22,0x1d,
    0x1d,0x1d,0x1b,0x1b,0x1d,0x1d,0x20,0x20,0x22,0x22,0x25,0x26,0x25,0x23,0x23,0x22,
    0x23,0x26,0x26,0x28,0x28,0x28,0x30,0x30,0x2e,0x2e,0x38,0x38,0x3a,0x45,0x45,0x53};
constexpr uint16_t scale_rows[64]={
    0x5a82,0x5a82,0x5a82,0x5a82,0x5a82,0x5a82,0x5a82,0x5a82,
    0x7d8a,0x6a6d,0x471c,0x18f8,0xe707,0xb8e3,0x9592,0x8275,
    0x7641,0x30fb,0xcf04,0x89be,0x89be,0xcf04,0x30fb,0x7641,
    0x6a6d,0xe707,0x8275,0xb8e3,0x471c,0x7d8a,0x18f8,0x9592,
    0x5a82,0xa57d,0xa57d,0x5a82,0x5a82,0xa57d,0xa57d,0x5a82,
    0x471c,0x8275,0x18f8,0x6a6d,0x9592,0xe707,0x7d8a,0xb8e3,
    0x30fb,0x89be,0x7641,0xcf04,0xcf04,0x7641,0x89be,0x30fb,
    0x18f8,0xb8e3,0x6a6d,0x8275,0x7d8a,0x9592,0x471c,0xe707};
// Zigzag position to the MDEC's coefficient index (Beetle's column-major
// order, paired with its transposed matrix; mdec.c zigzag_to_linear).
constexpr uint8_t zigzag[64]={
    0x00,0x08,0x01,0x02,0x09,0x10,0x18,0x11,0x0a,0x03,0x04,0x0b,0x12,0x19,0x20,0x28,
    0x21,0x1a,0x13,0x0c,0x05,0x06,0x0d,0x14,0x1b,0x22,0x29,0x30,0x38,0x31,0x2a,0x23,
    0x1c,0x15,0x0e,0x07,0x0f,0x16,0x1d,0x24,0x2b,0x32,0x39,0x3a,0x33,0x2c,0x25,0x1e,
    0x17,0x1f,0x26,0x2d,0x34,0x3b,0x3c,0x35,0x2e,0x27,0x2f,0x36,0x3d,0x3e,0x37,0x3f};

// MPEG-1 AC codes (ISO/IEC 11172-2 table B.14) as "code run level", the sign
// bit following; "10" ends a block, "11" is run 0 level 1 (never first in
// these intra blocks), "000001" escapes to 6 bits of run and 10 of level.
struct Code {const char* bits; int8_t run,level;};
constexpr Code codes[]={
    {"11",0,1},{"011",1,1},{"0100",0,2},{"0101",2,1},{"00101",0,3},{"00110",4,1},{"00111",3,1},
    {"000100",7,1},{"000101",6,1},{"000110",1,2},{"000111",5,1},{"0000100",2,2},{"0000101",9,1},
    {"0000110",0,4},{"0000111",8,1},{"00100000",13,1},{"00100001",0,6},{"00100010",12,1},
    {"00100011",11,1},{"00100100",3,2},{"00100101",1,3},{"00100110",0,5},{"00100111",10,1},
    {"0000001000",16,1},{"0000001001",5,2},{"0000001010",0,7},{"0000001011",2,3},{"0000001100",1,4},
    {"0000001101",15,1},{"0000001110",14,1},{"0000001111",4,2},{"000000010000",0,11},
    {"000000010001",8,2},{"000000010010",4,3},{"000000010011",0,10},{"000000010100",2,4},
    {"000000010101",7,2},{"000000010110",21,1},{"000000010111",20,1},{"000000011000",0,9},
    {"000000011001",19,1},{"000000011010",18,1},{"000000011011",1,5},{"000000011100",3,3},
    {"000000011101",0,8},{"000000011110",6,2},{"000000011111",17,1},{"0000000010000",10,2},
    {"0000000010001",9,2},{"0000000010010",5,3},{"0000000010011",3,4},{"0000000010100",2,5},
    {"0000000010101",1,7},{"0000000010110",1,6},{"0000000010111",0,15},{"0000000011000",0,14},
    {"0000000011001",0,13},{"0000000011010",0,12},{"0000000011011",26,1},{"0000000011100",25,1},
    {"0000000011101",24,1},{"0000000011110",23,1},{"0000000011111",22,1},{"00000000010000",0,31},
    {"00000000010001",0,30},{"00000000010010",0,29},{"00000000010011",0,28},{"00000000010100",0,27},
    {"00000000010101",0,26},{"00000000010110",0,25},{"00000000010111",0,24},{"00000000011000",0,23},
    {"00000000011001",0,22},{"00000000011010",0,21},{"00000000011011",0,20},{"00000000011100",0,19},
    {"00000000011101",0,18},{"00000000011110",0,17},{"00000000011111",0,16},{"000000000010000",0,40},
    {"000000000010001",0,39},{"000000000010010",0,38},{"000000000010011",0,37},{"000000000010100",0,36},
    {"000000000010101",0,35},{"000000000010110",0,34},{"000000000010111",0,33},{"000000000011000",0,32},
    {"000000000011001",1,14},{"000000000011010",1,13},{"000000000011011",1,12},{"000000000011100",1,11},
    {"000000000011101",1,10},{"000000000011110",1,9},{"000000000011111",1,8},{"0000000000010000",1,18},
    {"0000000000010001",1,17},{"0000000000010010",1,16},{"0000000000010011",1,15},{"0000000000010100",6,3},
    {"0000000000010101",16,2},{"0000000000010110",15,2},{"0000000000010111",14,2},{"0000000000011000",13,2},
    {"0000000000011001",12,2},{"0000000000011010",11,2},{"0000000000011011",31,1},{"0000000000011100",30,1},
    {"0000000000011101",29,1},{"0000000000011110",28,1},{"0000000000011111",27,1}};

enum Kind : uint8_t {Bad=0,Coeff,Eob,Escape};
struct Entry {uint8_t len=0,kind=Bad; int8_t run=0,level=0;};
Entry lut[1<<16];   // indexed by the next 16 bits
int16_t idct_scale[64];   // as the runtime: transposed, >> 3

void build_tables() {
    auto put=[](const char* bits,Entry e) {
        uint32_t v=0; int n=0;
        for(const char* p=bits;*p;++p,++n) v=v<<1|(*p=='1');
        e.len=(uint8_t)n;
        const uint32_t first=v<<(16-n),count=1u<<(16-n);
        for(uint32_t i=0;i<count;++i) lut[first+i]=e;
    };
    for(const auto& c:codes) put(c.bits,{0,Coeff,c.run,c.level});
    put("10",{0,Eob,0,0});
    put("000001",{0,Escape,0,0});
    for(int i=0;i<64;++i) idct_scale[((i&7)<<3)|((i>>3)&7)]=(int16_t)((int16_t)scale_rows[i]>>3);
}
std::once_flag tables_once;
void tables() {std::call_once(tables_once,build_tables);}

// 16-bit little-endian words, bits taken from the top of each.
struct Bits {
    const uint8_t* p; size_t n,pos=0; uint32_t buf=0; int cnt=0;
    Bits(const uint8_t* d,size_t s):p(d),n(s) {fill();}
    void fill() {
        while(cnt<=16) {
            const uint32_t w=pos+1<n ? (uint32_t)p[pos]|(uint32_t)p[pos+1]<<8 : 0;
            pos+=2; buf|=w<<(16-cnt); cnt+=16;
        }
    }
    uint32_t peek16() const {return buf>>16;}
    void skip(int k) {buf<<=k; cnt-=k; fill();}
    uint32_t get(int k) {const uint32_t v=buf>>(32-k); skip(k); return v;}
    bool overrun() const {return pos>n+4;}   // the fill reads up to two words ahead
};
inline int sext10(uint32_t v) {return (int)((int32_t)(v<<22)>>22);}
inline int mask9_clamp(int v) {v=(int)((int32_t)((uint32_t)v<<23)>>23); return v<-128?-128:v>127?127:v;}

// One block: the run-level pairs of the VLC, dequantized as the MDEC
// (mdec.c decode_rle_block), into coefficient order. Returns false when the
// stream is malformed.
bool read_block(Bits& b,int qscale,int16_t* blk,uint16_t* rl,int& nrl,int rlmax) {
    std::memset(blk,0,64*sizeof(int16_t));
    const int dc=sext10(b.get(10));
    if(rl && nrl<rlmax) rl[nrl++]=(uint16_t)((qscale<<10)|(dc&0x3ff));
    {
        const int q=quant[0];
        const int t=q ? ((dc*q)<<4)+(dc ? (dc<0?8:-8) : 0) : (dc*2)<<4;
        blk[0]=(int16_t)std::clamp(t,-0x4000,0x3fff);
    }
    int k=0;
    for(int guard=0;guard<=64;++guard) {
        const Entry e=lut[b.peek16()];
        if(e.kind==Bad || b.overrun()) return false;
        b.skip(e.len);
        if(e.kind==Eob) {if(rl && nrl<rlmax) rl[nrl++]=0xfe00; return true;}
        int run,level;
        if(e.kind==Escape) {run=(int)b.get(6); level=sext10(b.get(10));}
        else {run=e.run; level=b.get(1) ? -e.level : e.level;}
        if(rl && nrl<rlmax) rl[nrl++]=(uint16_t)((run<<10)|(level&0x3ff));
        k+=run+1;
        if(k>=64) continue;   // the MDEC drops it (and stops the block); the VLC reads on to the end code
        const int q=qscale*quant[k];
        const int t=q ? ((((level*q)>>3)<<4)+(level ? (level<0?8:-8) : 0)) : (level*2)<<4;
        blk[zigzag[k]]=(int16_t)std::clamp(t,-0x4000,0x3fff);
    }
    return false;
}

// The runtime's IDCT (mdec.c idct_block_scalar / idct_block_dc_only).
void idct(int16_t* block) {
    int ac=0;
    for(int i=1;i<64;++i) ac|=block[i];
    if(!ac) {
        int16_t t0[8];
        for(int x=0;x<8;++x) t0[x]=(int16_t)((block[0]*(int)idct_scale[x*8]+0x4000)>>15);
        for(int c=0;c<8;++c) for(int x=0;x<8;++x)
            block[c*8+x]=(int16_t)mask9_clamp(((int)t0[c]*(int)idct_scale[x*8]+0x4000)>>15);
        return;
    }
    int16_t tmp[64];
    for(int c=0;c<8;++c) {
        const int16_t* s=block+c*8;
        if(!(s[0]|s[1]|s[2]|s[3]|s[4]|s[5]|s[6]|s[7])) {for(int x=0;x<8;++x) tmp[x*8+c]=0; continue;}
        for(int x=0;x<8;++x) {
            int sum=0; const int16_t* sc=idct_scale+x*8;
            for(int u=0;u<8;++u) sum+=(int)s[u]*(int)sc[u];
            tmp[x*8+c]=(int16_t)((sum+0x4000)>>15);
        }
    }
    for(int c=0;c<8;++c) {
        const int16_t* s=tmp+c*8;
        if(!(s[0]|s[1]|s[2]|s[3]|s[4]|s[5]|s[6]|s[7])) {for(int x=0;x<8;++x) block[c*8+x]=0; continue;}
        for(int x=0;x<8;++x) {
            int sum=0; const int16_t* sc=idct_scale+x*8;
            for(int u=0;u<8;++u) sum+=(int)s[u]*(int)sc[u];
            block[c*8+x]=(int16_t)mask9_clamp((sum+0x4000)>>15);
        }
    }
}

// One macroblock to RGB888 (mdec.c emit_rgb_pixel, unsigned output).
void put_macroblock(const int16_t* cr,const int16_t* cb,const int16_t y[4][64],uint8_t* rgb,int stride,int x0,int y0) {
    for(int py=0;py<16;++py) {
        uint8_t* o=rgb+(size_t)(y0+py)*stride+(size_t)x0*3;
        for(int px=0;px<16;++px) {
            const int yy=y[(py>=8?2:0)+(px>=8?1:0)][(px&7)+(py&7)*8];
            const int c=(px>>1)+(py>>1)*8, vr=cr[c], vb=cb[c];
            const int r=mask9_clamp(yy+(((359*vr)+0x80)>>8));
            const int g=mask9_clamp(yy+((((-88*vb)&~0x1f)+((-183*vr)&~0x07)+0x80)>>8));
            const int b=mask9_clamp(yy+(((454*vb)+0x80)>>8));
            o[0]=(uint8_t)(r+128); o[1]=(uint8_t)(g+128); o[2]=(uint8_t)(b+128); o+=3;
        }
    }
}

}  // namespace

bool bs_header(const uint8_t* d,size_t n,BsHeader& out) {
    if(!d || n<8) return false;
    const uint16_t size=(uint16_t)(d[0]|d[1]<<8), magic=(uint16_t)(d[2]|d[3]<<8);
    const uint16_t q=(uint16_t)(d[4]|d[5]<<8), v=(uint16_t)(d[6]|d[7]<<8);
    if(magic!=0x3800 || v!=2 || q==0 || q>63) return false;
    out.halfwords=(uint32_t)size*16u; out.qscale=q; out.version=v;
    return true;
}

const char* bs_decode(const uint8_t* d,size_t n,int w,int h,uint8_t* rgb) {
    tables();
    if(!rgb || w<=0 || h<=0 || w%16 || h%16) return "picture size is not a multiple of 16";
    std::memset(rgb,0,(size_t)w*h*3);
    BsHeader hd;
    if(!bs_header(d,n,hd)) return "not a version 2 MDEC frame";
    Bits b(d+8,n-8);
    const int rows=h/16,cols=w/16;
    int16_t cr[64],cb[64],y[4][64];
    int nrl=0;
    for(int m=0;m<rows*cols;++m) {
        if(!read_block(b,hd.qscale,cr,nullptr,nrl,0) || !read_block(b,hd.qscale,cb,nullptr,nrl,0)) return "malformed bitstream";
        for(auto& blk:y) if(!read_block(b,hd.qscale,blk,nullptr,nrl,0)) return "malformed bitstream";
        idct(cr); idct(cb); for(auto& blk:y) idct(blk);
        put_macroblock(cr,cb,y,rgb,w*3,(m/rows)*16,(m%rows)*16);
    }
    return nullptr;
}

int bs_vlc(const uint8_t* d,size_t n,int macroblocks,uint16_t* out,int max) {
    tables();
    BsHeader hd;
    if(!bs_header(d,n,hd)) return -1;
    Bits b(d+8,n-8);
    int16_t blk[64]; int nrl=0;
    for(int i=0;i<macroblocks*6;++i) if(!read_block(b,hd.qscale,blk,out,nrl,max)) return -1;
    return nrl;
}

void BitWriter::put(uint32_t v,int bits) {
    for(int i=bits-1;i>=0;--i) {
        acc=acc<<1|((v>>i)&1u);
        if(++n==16) {
            if(bytes+2>cap) {full=true; return;}
            out[bytes++]=(uint8_t)acc; out[bytes++]=(uint8_t)(acc>>8);
            acc=0; n=0;
        }
    }
}
void BitWriter::flush() {if(n) put(0,16-n);}

bool bs_put_ac(BitWriter& w,int run,int level) {
    if(run<0 || run>63 || level==0 || level<-512 || level>511) return false;
    const int mag=level<0 ? -level : level;
    for(const auto& c:codes) if(c.run==run && c.level==mag) {
        for(const char* p=c.bits;*p;++p) w.put(*p=='1',1);
        w.put(level<0,1);
        return true;
    }
    w.put(1,6); w.put((uint32_t)run,6); w.put((uint32_t)level&0x3ffu,10);
    return true;
}
void bs_put_eob(BitWriter& w) {w.put(2,2);}

}  // namespace ttk::media
