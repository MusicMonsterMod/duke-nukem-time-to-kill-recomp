// D18F developer tool: decode the owned disc's STR movies and .BS stills with
// the recomp's own decoder (src/ttk/movie_codec.cpp), for review and for the
// bit-exact comparison with the original's MDEC output (tools/local/movie_lab.py,
// note 657). Output stays local (research/, analysis/): retail-derived.
//
//   ttk-movie-dump str <image.bin> <lba> <sectors> <outdir> [png-every-N]
//       frames.tsv: number, first and last sector, bytes, size, status and the
//       SHA-256 of the 15-bit picture (the MDEC's own rounding) and of the
//       24-bit picture, plus a PNG
//       of every Nth frame (0: none) and of the first and last.
//   ttk-movie-dump bs <file.bs> <width> <height> <out.png>
#include "movie_codec.h"
#include "movie_str.h"
#include "png_write.h"
#include "psx_sha256.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace ttk::media;

// SHA-256 of the 15-bit picture: one byte a channel, each the MDEC's 5-bit
// rounding (rgb_to_555), rows top down; the lab hashes a grab the same way.
static std::string sha(const std::vector<uint8_t>& b) {
    uint8_t d[32]; psx_sha256_compute(b.data(),b.size(),d);
    char hex[65]; for(int i=0;i<32;++i) std::snprintf(hex+2*i,3,"%02x",d[i]);
    return std::string(hex,64);
}
static std::string hash555(const std::vector<uint8_t>& rgb) {
    std::vector<uint8_t> five(rgb.size());
    for(size_t i=0;i<rgb.size();++i) five[i]=(uint8_t)rgb_to_555(rgb[i]);
    return sha(five);
}
// The 24-bit picture as is (the clips the game shows in 24-bit mode).
static std::string hash888(const std::vector<uint8_t>& rgb) {return sha(rgb);}
static bool write_png(const std::string& path,const std::vector<uint8_t>& rgb,int w,int h) {
    FILE* f=std::fopen(path.c_str(),"wb");
    if(!f) return false;
    const int ok=png_write_rgb(f,rgb.data(),(uint32_t)w,(uint32_t)h);
    std::fclose(f);
    return ok;
}

int main(int argc,char** argv) {
    if(argc>=6 && std::string(argv[1])=="bs") {
        FILE* f=std::fopen(argv[2],"rb");
        if(!f) {std::perror(argv[2]); return 1;}
        std::vector<uint8_t> d; uint8_t buf[65536]; size_t n;
        while((n=std::fread(buf,1,sizeof buf,f))>0) d.insert(d.end(),buf,buf+n);
        std::fclose(f);
        const int w=std::atoi(argv[3]),h=std::atoi(argv[4]);
        std::vector<uint8_t> rgb((size_t)w*h*3);
        const char* err=bs_decode(d.data(),d.size(),w,h,rgb.data());
        BsHeader hd; bs_header(d.data(),d.size(),hd);
        std::printf("%s q=%d v=%d %dx%d hash555=%s hash888=%s %s\n",argv[2],hd.qscale,hd.version,w,h,
                    hash555(rgb).c_str(),hash888(rgb).c_str(),err?err:"ok");
        return write_png(argv[5],rgb,w,h) && !err ? 0 : 2;
    }
    if(argc<6 || std::string(argv[1])!="str") {
        std::fprintf(stderr,"usage: %s str <image.bin> <lba> <sectors> <outdir> [png-every-N]\n"
                            "       %s bs <file.bs> <width> <height> <out.png>\n",argv[0],argv[0]);
        return 1;
    }
    FILE* img=std::fopen(argv[2],"rb");
    if(!img) {std::perror(argv[2]); return 1;}
    const long lba=std::atol(argv[3]),count=std::atol(argv[4]);
    const std::string out=argv[5];
    const int every=argc>6 ? std::atoi(argv[6]) : 0;
    FILE* tsv=std::fopen((out+"/frames.tsv").c_str(),"w");
    if(!tsv) {std::perror("frames.tsv"); return 1;}
    std::fprintf(tsv,"number\tfirst_sector\tlast_sector\tbytes\twidth\theight\tstatus\thash555\thash888\n");
    StrDemux dm; StrFrame fr; uint8_t raw[raw_sector_bytes];
    int frames=0,bad=0,audio=0; uint32_t last_number=0;
    std::vector<uint8_t> rgb,last_rgb; int last_w=0,last_h=0;
    for(long i=0;i<count;++i) {
        if(std::fseek(img,(lba+i)*(long)raw_sector_bytes,SEEK_SET) || std::fread(raw,1,sizeof raw,img)!=sizeof raw) break;
        if(str_classify(raw)==StrSector::Audio) {++audio; continue;}
        if(!dm.feed(raw,(int)i,fr)) continue;
        rgb.assign((size_t)fr.width*fr.height*3,0);
        const char* err=bs_decode(fr.data.data(),fr.data.size(),fr.width,fr.height,rgb.data());
        ++frames; if(err) ++bad;
        std::fprintf(tsv,"%u\t%d\t%d\t%zu\t%d\t%d\t%s\t%s\t%s\n",fr.number,fr.first_sector,fr.last_sector,
                     fr.data.size(),fr.width,fr.height,err?err:"ok",hash555(rgb).c_str(),hash888(rgb).c_str());
        if(fr.number==1 || (every>0 && fr.number%every==0)) {
            char name[64]; std::snprintf(name,sizeof name,"/frame%05u.png",fr.number);
            write_png(out+name,rgb,fr.width,fr.height);
        }
        last_rgb=rgb; last_w=fr.width; last_h=fr.height; last_number=fr.number;
    }
    if(!last_rgb.empty()) {
        char name[64]; std::snprintf(name,sizeof name,"/frame%05u.png",last_number);
        write_png(out+name,last_rgb,last_w,last_h);
    }
    std::fclose(tsv); std::fclose(img);
    std::printf("frames %d (malformed %d), audio sectors %d, last frame %u\n",frames,bad,audio,last_number);
    return bad?2:0;
}
