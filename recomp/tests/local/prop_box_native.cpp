// D10J: prop_box.h on a synthetic prop (no retail data): the box as the game
// places it, which props hide Duke, and which panels stop the lens.
#include <cassert>
#include <cstdio>
#include <cstring>
#include "prop_box.h"
static uint8_t ram[0x200000];
static uint32_t at(uint32_t a) {return a&0x1fffff;}
extern "C" {
uint32_t psx_mod_read_word(uint32_t a){uint32_t v;std::memcpy(&v,ram+at(a),4);return v;}
uint16_t psx_mod_read_half(uint32_t a){uint16_t v;std::memcpy(&v,ram+at(a),2);return v;}
uint8_t psx_mod_read_byte(uint32_t a){return ram[at(a)];}
}
static void w(uint32_t a,uint32_t v){std::memcpy(ram+at(a),&v,4);}
static void h(uint32_t a,int v){const int16_t x=(int16_t)v;std::memcpy(ram+at(a),&x,2);}
constexpr uint32_t O=0x80100000,M=0x80101000,V=0x80101100,L=0x80101200;
static void prop(int x,int y,int z,int yaw,int hx,int hy,int hz,int pitch=0) {
    w(O+4,x);w(O+8,y);w(O+12,z);h(O+0x1c,yaw);h(O+0x1e,pitch);h(O+0x20,0);h(O+0x22,4096);
    h(O+0x4c,-hx);h(O+0x4e,-hy);h(O+0x50,-hz);h(O+0x52,0);h(O+0x54,hx);h(O+0x56,hy);h(O+0x58,hz);
}
static ttk::PropBox box() {ttk::PropBox b;assert(ttk::prop_box(O,b));return b;}
static bool near(double a,double b){return std::abs(a-b)<1e-3;}
int main() {
    // A door across the view: hit at its near face, missed beside it, and
    // turned a quarter it lies along the view.
    const double from[3]={0,0,0},to[3]={0,0,2000};
    prop(0,0,1000,0,512,700,60);assert(near(ttk::prop_box_enter(box(),from,to),0.47));
    const double beside[3]={2400,0,2000};assert(ttk::prop_box_enter(box(),from,beside)==2);
    const double behind[3]={0,0,900};assert(ttk::prop_box_enter(box(),from,behind)==2);
    prop(0,0,1000,1024,512,700,60);assert(near(ttk::prop_box_enter(box(),from,to),0.244));
    const double inside[3]={0,0,1000};assert(ttk::prop_box_enter(box(),inside,to)==0);
    // An off-center model (a hinged door) turns about its origin: yaw 1024 takes +x to -z.
    prop(0,0,1000,1024,512,700,60);h(O+0x4c,0);h(O+0x54,1024);
    {const auto b=box();assert(near(b.center[0],0) && near(b.center[2],488));}
    h(O+0x22,2048);assert(near(box().half[1],350));h(O+0x22,0);{ttk::PropBox b;assert(!ttk::prop_box(O,b));}

    // The hatch by Duke's feet: nearer than he is and over his place on
    // screen, but on no line to him. A door between hides him, one beside does not.
    const double lens[3]={0,-1500,-3200},duke[3]={0,-505,0};
    prop(0,0,-1100,0,1024,0,1024);assert(!ttk::occluder_hides_body(box(),lens,duke));
    prop(0,0,0,0,1024,0,1024);assert(!ttk::occluder_hides_body(box(),lens,duke));   // standing on it
    prop(0,-800,-1500,0,1024,800,64);assert(ttk::occluder_hides_body(box(),lens,duke));
    prop(1500,-800,-1500,0,1024,800,64);assert(!ttk::occluder_hides_body(box(),lens,duke));
    prop(0,-800,600,0,1024,800,64);assert(!ttk::occluder_hides_body(box(),lens,duke));   // behind him
    prop(0,-300,-600,0,300,300,300);assert(ttk::occluder_hides_body(box(),lens,duke));   // a crate over his legs
    prop(0,-1500,-3200,0,300,300,300);assert(ttk::occluder_hides_body(box(),lens,duke));  // the lens inside one

    // Shapes: doors, shutters and hatches are panels; crates, posts, tables are not.
    auto axis=[&](int x,int y,int z){prop(0,0,0,0,x,y,z);return ttk::panel_axis(box());};
    assert(axis(512,700,64)==2 && axis(1024,0,1024)==1 && axis(64,1024,1024)==0);
    assert(axis(512,512,512)<0 && axis(60,700,60)<0 && axis(500,30,350)<0);

    // A quad with a 4-bit texture: solid, half bars, blended, untextured, unreadable.
    static uint16_t vram[1024*512];
    prop(0,0,0,0,512,512,0);
    w(O+0x44,M);ram[at(M+6)]=4;w(M+0x10,V);w(M+0x14,L);
    const int c[4][2]={{-512,-512},{512,-512},{-512,512},{512,512}};
    for(int i=0;i<4;++i) {h(V+8*i,c[i][0]);h(V+8*i+2,c[i][1]);h(V+8*i+4,0);}
    w(L,0x0001002c);w(L+4,0x03020100);w(L+8,0x40000000u);w(L+12,0x0000003fu);w(L+16,0x3f3f3f00u);w(L+20,0xff);
    // palette 0x4000 is row 256, column 0: entry 0 see-through, 1 solid.
    vram[256*1024+1]=0x1234;
    auto fill=[&](auto on){for(int v=0;v<64;++v) for(int u=0;u<64;++u) {uint16_t& t=vram[v*1024+u/4];t=(uint16_t)((t&~(0xf<<(4*(u&3))))|((on(u,v)?1:0)<<(4*(u&3))));}};
    fill([](int,int){return true;});assert(ttk::panel_solid_share(O,2,vram)==1);
    fill([](int u,int){return (u&8)!=0;});
    {const double s=ttk::panel_solid_share(O,2,vram);assert(s>0.4 && s<0.6 && s<ttk::panel_solid_least);}
    fill([](int u,int v){return u+v>12;});assert(ttk::panel_solid_share(O,2,vram)>=ttk::panel_solid_least);   // an arched corner
    fill([](int,int){return true;});
    w(L,0x0001002e);assert(ttk::panel_solid_share(O,2,vram)==0);   // glass
    w(L,0x00010028);w(L+12,0xff);w(L+8,0);assert(ttk::panel_solid_share(O,2,vram)>=0);
    w(L,0x00010077);assert(ttk::panel_solid_share(O,2,vram)==-1);
    assert(ttk::panel_solid_share(O,2,nullptr)==-1);
    std::puts("PASS: D10J prop box, body lines, panel shapes and see-through share");
}
