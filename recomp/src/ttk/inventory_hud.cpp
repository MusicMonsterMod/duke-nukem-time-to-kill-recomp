#include "vista_camera.h"
#include "base_path.h"
#include "inventory_hud.h"
#include "hud_frame.h"
#include "ttk_font.h"
#include "pc_input.h"
#include "mod_plugins.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
namespace {
constexpr int capacity=1024, max_height=160;
uint32_t pixels[capacity*max_height];
uint16_t flags[6],charge_capacity[6];int16_t amount[6];unsigned selected;
uint64_t epoch,sequence,expires;
uint32_t inventory_loads;
constexpr unsigned order[]={5,4,1,2,3}; // D08A4: steroids after the medkit, as in EDuke32
struct Sprite {int w,h;std::vector<uint32_t> rgba;};
Sprite icons[6], cursor /* the pre-D08A60 frame, still in the pack */, digits[10], percent_glyph;
bool icons_loaded, digits_loaded;
// D08A5 mission row (shipped design F). The level's mission items are the
// original Select inventory's own list: its name function 0x80087d4c returns a
// name for inventory item i (flag halfword player+0x354+4*i, bit 0 = held) per
// level, or its "none" string. Decoded for levels 0-31; only these have any.
struct MissionDef {unsigned level,item;const char* name;};
constexpr MissionDef mission_table[]={
    {0,6,"SUBWAY SECURITY KEY"},{0,7,"TRANSPORT ROOM ID"},{0,11,"RED ENERGY CRYSTAL"},
    {0,12,"BLUE ENERGY CRYSTAL"},{0,13,"GREEN ENERGY CRYSTAL"},
    {1,6,"SKELETON KEY"},{1,14,"SCRAP OF PAPER"},{1,15,"OLD NOTE"},{1,16,"TORN PAPER"},
    {2,6,"SKELETON KEY"},{2,7,"SKELETON KEY"},
    {3,6,"SKELETON KEY"},
    {5,6,"WAREHOUSE KEY"},{5,11,"RED ENERGY CRYSTAL"},{5,12,"BLUE ENERGY CRYSTAL"},{5,13,"GREEN ENERGY CRYSTAL"},
    {6,7,"SKELETON KEY"},{6,8,"SKELETON KEY"},{6,14,"FAMILY JEWEL"},{6,15,"FAMILY JEWEL"},{6,16,"FAMILY JEWEL"},
    {7,6,"GANTRY KEY"},{7,7,"VALVE KEY"},
    {9,6,"LAB KEY"},{9,7,"VALVE ROOM KEY"},{9,11,"RED ENERGY CRYSTAL"},{9,12,"BLUE ENERGY CRYSTAL"},
    {9,13,"GREEN ENERGY CRYSTAL"},
    {10,6,"SKELETON KEY"},{10,7,"SKELETON KEY"},
    {11,6,"SKELETON KEY"},
};
constexpr int max_slots=8;
const MissionDef* slots[max_slots];
int slot_count;
unsigned mission_level=~0u;
uint16_t mission_flags[17];
// Comma/Period presses from the input thread: count and net direction.
std::atomic<unsigned> browse_presses{0};
std::atomic<int> browse_steps{0};
int announce_item=-1;   // D22H3A: emulation thread only
int browse;
uint64_t mission_expires;
uint32_t card_pixels[ttk::hud_frame::card_w*ttk::hud_frame::card_h*4];
struct MissionArt {std::string name;Sprite icon,missing;};
std::vector<MissionArt> mission_art;
Sprite used_tick,socket_mark;
bool mission_loaded;
bool found(const MissionDef& d){return mission_flags[d.item]&1;}
// D22H3: a crystal seated in the time machine (seen there or put back), and
// one in a socket it must come back out of (the strip's copy of the flags).
bool in_machine(const MissionDef& d){return !(mission_flags[d.item]&1) && (mission_flags[d.item]&ttk::mission_seen_bit);}
bool in_socket(const MissionDef& d){return !(mission_flags[d.item]&1) && !in_machine(d) && (mission_flags[d.item]&ttk::mission_socket_view_bit);}
// D08A19: used up at its lock (see ttk::mission_used_bit); it stays collected.
bool used(const MissionDef& d){return (mission_flags[d.item]&(ttk::mission_used_bit|1))==ttk::mission_used_bit && !in_machine(d) && !in_socket(d);}
bool collected(const MissionDef& d){return found(d) || used(d) || in_machine(d) || in_socket(d);}
// D08A48: the items the level can give (bit i), once its objects were scanned.
unsigned givable_level=~0u;
uint32_t givable_items;
// Listed: the level can give it, or Duke has or used it (the flags given), or
// the level was not scanned yet. GOLD AND GUNS's named key has no giver and no
// lock (note 517), so it is not listed.
bool listed(const MissionDef& d,const uint16_t* f){
    return givable_level!=d.level || ((givable_items>>d.item)&1) || (f[d.item]&(1|ttk::mission_used_bit|ttk::mission_seen_bit));
}
const char* mission_kind(const char* name){
    if(std::strstr(name,"CRYSTAL"))return "CRYSTAL";
    if(std::strstr(name,"JEWEL"))return "JEWEL";
    if(std::strstr(name,"PAPER") || std::strstr(name,"NOTE"))return "COMBO PIECE";
    if(!std::strcmp(name,"SKELETON KEY"))return "KEY";
    return "KEY CARD";
}
bool available(unsigned item){return (flags[item]&1) && ((flags[item]&2)||amount[item]>0);}
unsigned percent(unsigned item){
    unsigned charge=std::max(0,int(amount[item]));
    return charge_capacity[item]?charge*100/charge_capacity[item]:charge;
}
void blit(const uint32_t* src,int sw,int sh,int dx,int dy,int width,int height,int scale=2){
    for(int y=0;y<sh;++y)for(int x=0;x<sw;++x){
        uint32_t c=src[y*sw+x];if(!(c>>24))continue;
        for(int sy=0;sy<scale;++sy)for(int sx=0;sx<scale;++sx){
            int px=dx+x*scale+sx,py=dy+y*scale+sy;
            if(px>=0 && py>=0 && px<width && py<height)pixels[py*width+px]=c;
        }
    }
}
uint32_t argb(const unsigned char* b){
    return (uint32_t(b[3])<<24)|(uint32_t(b[0])<<16)|(uint32_t(b[1])<<8)|uint32_t(b[2]);
}
bool read_sprite(Sprite& s,const unsigned char* pack,size_t& o,size_t size,int max_dim=64){
    if(o+4>size)return false;
    int w=pack[o]|unsigned(pack[o+1])<<8;o+=2;
    int h=pack[o]|unsigned(pack[o+1])<<8;o+=2;
    if(w<=0 || h<=0 || w>max_dim || h>max_dim || o+size_t(w*h*4)>size)return false;
    s.w=w;s.h=h;s.rgba.resize(w*h);
    for(int p=0;p<w*h;++p)s.rgba[p]=argb(&pack[o+size_t(p)*4]);
    o+=size_t(w*h*4);return true;
}
bool load_icons(){
    if(icons_loaded)return icons[5].w>0 && cursor.w>0;
    icons_loaded=true;
    const char* override_path=std::getenv("DNTTK_INV_ICONS");
    std::string path;
    if(override_path)path=override_path;
    else {
        auto base=ttk_base_path();if(!base)return false;
        path=std::string(base)+"ttk-inv-icons.pack";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    }
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()<16 || file.tellg()>256*1024)return false;
    std::vector<unsigned char> pack(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(pack.data()),pack.size()))return false;
    if(std::memcmp(pack.data(),"TTKICO2\0",8))return false;
    unsigned count=pack[8]|unsigned(pack[9])<<8|unsigned(pack[10])<<16|unsigned(pack[11])<<24;
    size_t o=12;
    for(unsigned n=0;n<count;++n){
        if(o+10>pack.size())return false;
        unsigned kind=pack[o]|unsigned(pack[o+1])<<8;o+=2;
        unsigned item=pack[o]|unsigned(pack[o+1])<<8;o+=2;
        o+=2; // source tile
        if(kind==0){
            if(item>5 || !read_sprite(icons[item],pack.data(),o,pack.size()))return false;
        } else if(kind==1){
            if(!read_sprite(cursor,pack.data(),o,pack.size()))return false;
        } else return false;
    }
    return icons[5].w>0 && cursor.w>0;
}
bool load_digits(){
    if(digits_loaded)return digits[0].w>0 && percent_glyph.w>0;
    digits_loaded=true;
    const char* override_path=std::getenv("DNTTK_INV_DIGITS");
    std::string path;
    if(override_path)path=override_path;
    else {
        auto base=ttk_base_path();if(!base)return false;
        path=std::string(base)+"ttk-inv-digits.pack";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    }
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()<16 || file.tellg()>64*1024)return false;
    std::vector<unsigned char> pack(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(pack.data()),pack.size()))return false;
    if(std::memcmp(pack.data(),"TTKDIG3\0",8))return false;
    unsigned count=pack[8]|unsigned(pack[9])<<8|unsigned(pack[10])<<16|unsigned(pack[11])<<24;
    if(count!=11)return false;
    size_t o=12;
    for(unsigned i=0;i<10;++i){
        if(o+2>pack.size())return false;
        unsigned tile=pack[o]|unsigned(pack[o+1])<<8;o+=2;
        if(tile!=3010+i || !read_sprite(digits[i],pack.data(),o,pack.size(),16))return false;
    }
    if(o+2>pack.size())return false;
    unsigned tile=pack[o]|unsigned(pack[o+1])<<8;o+=2;
    return tile==3076 && read_sprite(percent_glyph,pack.data(),o,pack.size(),16);
}
bool load_mission(){
    if(mission_loaded)return !mission_art.empty();
    mission_loaded=true;
    const char* override_path=std::getenv("DNTTK_MISSION_ITEMS");
    std::string path;
    if(override_path)path=override_path;
    else {
        auto base=ttk_base_path();if(!base)return false;
        path=std::string(base)+"ttk-mission-items.pack";
#if !defined(PSX_SDL3)
        SDL_free(base);
#endif
    }
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()<16 || file.tellg()>256*1024)return false;
    std::vector<unsigned char> pack(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(pack.data()),pack.size()))return false;
    if(std::memcmp(pack.data(),"TTKMIS1\0",8))return false;
    unsigned count=pack[8]|unsigned(pack[9])<<8|unsigned(pack[10])<<16|unsigned(pack[11])<<24;
    size_t o=12;
    std::vector<MissionArt> art;
    for(unsigned n=0;n<count;++n){
        if(o+4>pack.size())return false;
        unsigned kind=pack[o]|unsigned(pack[o+1])<<8,length=pack[o+2]|unsigned(pack[o+3])<<8;o+=4;
        if(length>64 || o+length>pack.size())return false;
        std::string name(reinterpret_cast<const char*>(&pack[o]),length);o+=length;
        Sprite sprite;
        if(!read_sprite(sprite,pack.data(),o,pack.size()))return false;
        if(kind<=1){
            auto it=std::find_if(art.begin(),art.end(),[&](const MissionArt& a){return a.name==name;});
            if(it==art.end()){art.push_back({name,{},{}});it=art.end()-1;}
            (kind?it->missing:it->icon)=std::move(sprite);
        } else if(kind>=2 && kind<=4)continue;   // the frames before D08A60 (hud_frame.h draws them)
        else if(kind==5 && sprite.w<=16 && sprite.h<=16)used_tick=std::move(sprite);
        else if(kind==6 && sprite.w<=16 && sprite.h<=16)socket_mark=std::move(sprite);   // D22H3
        else return false;
    }
    mission_art=std::move(art);
    return !mission_art.empty();
}
// D08A46: the key cards of mission slot 7 are red in the Duke 3D colors; with
// them off they show the blue card's icon, as in the world.
std::atomic<bool> keycard_colours{true};
// D08A45: the Family Jewels (items 14, 15, 16) are blue, green and red in the
// world; their icons follow. Off, all three show the original pink drawing.
std::atomic<bool> jewel_colours{true};
const MissionArt* art_for(const char* name,unsigned item){
    if(jewel_colours.load(std::memory_order_relaxed) && !std::strcmp(name,"FAMILY JEWEL") && item>=14 && item<=16)
        name=item==14?"FAMILY JEWEL BLUE":item==15?"FAMILY JEWEL GREEN":"FAMILY JEWEL RED";
    if(!keycard_colours.load(std::memory_order_relaxed))
        for(const char* red:{"TRANSPORT ROOM ID","VALVE KEY","VALVE ROOM KEY"})
            if(!std::strcmp(name,red)) {name="SUBWAY SECURITY KEY";break;}
    for(const auto& a:mission_art)if(a.name==name && a.icon.w && a.missing.w)return &a;
    return nullptr;
}
// Non-premultiplied ARGB "over": the mission panel is translucent, so icons,
// silhouettes and frames composite onto it instead of replacing its alpha.
uint32_t over(uint32_t dst,uint32_t src){
    const unsigned sa=src>>24;if(sa==255)return src;if(!sa)return dst;
    const unsigned da=dst>>24,oa=sa+da*(255-sa)/255;if(!oa)return 0;
    auto mix=[&](int s){return (((src>>s)&255)*sa+((dst>>s)&255)*da*(255-sa)/255)/oa;};
    return oa<<24|mix(16)<<16|mix(8)<<8|mix(0);
}
struct Canvas {
    uint32_t* px;int w,h;
    void set(int x,int y,uint32_t c){if(x>=0 && y>=0 && x<w && y<h)px[y*w+x]=over(px[y*w+x],c);}
    void sprite(const Sprite& s,int x,int y,int scale){
        for(int yy=0;yy<s.h*scale;++yy)for(int xx=0;xx<s.w*scale;++xx)set(x+xx,y+yy,s.rgba[(yy/scale)*s.w+xx/scale]);
    }
    // One D08A60 frame texel (2x2 pixels) at texel tx,ty from pixel ox,oy.
    void texel(int ox,int oy,int tx,int ty,uint32_t c){
        for(int j=0;j<2;++j)for(int i=0;i<2;++i){
            const int x=ox+tx*2+i,y=oy+ty*2+j;
            if(x>=0 && y>=0 && x<w && y<h)px[y*w+x]=c;
        }
    }
};
// One mission slot's 16x16 icon at 2x, a dim silhouette while the item is
// missing. D08A19: a used item keeps its icon with the user's tick on the
// icon's bottom-right corner. The cell around it is hud_frame.h's (D08A60).
void slot_icon(Canvas& c,const MissionDef& d,int x,int y){
    if(const MissionArt* a=art_for(d.name,d.item))c.sprite(collected(d)?a->icon:a->missing,x,y,2);
    // D22H3: a crystal in the time machine keeps the tick; one in a socket
    // shows the socket mark (Console steel up arrow) in the same corner.
    const Sprite& mark=in_socket(d)?socket_mark:used_tick;
    if((used(d) || in_machine(d) || in_socket(d)) && mark.w)c.sprite(mark,x+(16-mark.w)*2,y+(16-mark.h)*2,2);
}
unsigned found_count(){unsigned n=0;for(int i=0;i<slot_count;++i)n+=collected(*slots[i]);return n;}
// The panel's width in pixels. D08A39: the panel is at least as wide as "MISSION", a gap and the widest
// count this level can show ("N/N" in either color), so the label and the
// count never overlap (one-item levels 3 and 11 were 58 px wide); the icons
// stay centered in it.
int mission_panel_width(int max_width){
    char widest[16];std::snprintf(widest,sizeof widest,"%d/%d",slot_count,slot_count);
    if(!slot_count)std::snprintf(widest,sizeof widest,"NONE"); // D08A48: empty panel
    const int lw=std::max(0,ttk_font_text_width(TTK_FONT_MISSION_LABEL,"MISSION"));
    const int cw=std::max({0,ttk_font_text_width(TTK_FONT_MISSION_COUNT,widest),
                           ttk_font_text_width(TTK_FONT_MISSION_COMPLETE,widest)});
    constexpr int margin=8,gap=10;
    // Whole texels (D08A60).
    const int texels=std::max(ttk::hud_frame::strip_width(slot_count),(margin+lw+gap+cw+margin+1)/2);
    return std::min(max_width/2,texels)*2;
}
void draw_mission_row(uint32_t* px,int w,int h,int y0){
    namespace frame=ttk::hud_frame;
    Canvas c{px,w,h};
    const int pw=mission_panel_width(w),x0=(w-pw)/2;
    auto put=[&](int x,int y,uint32_t color){c.texel(x0,y0,x,y,color);};
    // D08A48: a level without mission items answers Comma/Period with one
    // empty slot and MISSION / NONE, so the press is never silent.
    frame::strip(put,slot_count,pw/2,slot_count?browse:-1);
    if(load_mission())for(int i=0;i<slot_count;++i)
        slot_icon(c,*slots[i],x0+(frame::strip_cell(slot_count,pw/2,i)+2)*2,y0+(frame::rim+3)*2);
    char text[16]="NONE";
    int set=TTK_FONT_MISSION_COUNT;
    if(slot_count) {
        const unsigned got=found_count();
        std::snprintf(text,sizeof text,"%u/%d",got,slot_count);
        if(int(got)==slot_count)set=TTK_FONT_MISSION_COMPLETE;
    }
    const int text_y=y0+(2*frame::rim+frame::cell+3)*2,margin=(frame::rim+3)*2;
    ttk_font_draw(TTK_FONT_MISSION_LABEL,"MISSION",px,w,h,x0+margin,text_y);
    const int tw=ttk_font_text_width(set,text);
    if(tw>0)ttk_font_draw(set,text,px,w,h,x0+pw-tw-margin+2,text_y);   // +2: the last glyph's spacing
}
void draw_percent(unsigned value,int center_x,int top,int width,int height){
    if(!load_digits())return;
    char text[8];std::snprintf(text,sizeof text,"%u",value);
    int total=percent_glyph.w;
    for(const char* p=text;*p;++p)if(*p>='0'&&*p<='9')total+=digits[*p-'0'].w+1;
    // 2x green THREEBYFIVE digits (palette 22) including %.
    int x=center_x-(total*2)/2;
    for(const char* p=text;*p;++p){
        if(*p<'0'||*p>'9')continue;
        const Sprite& d=digits[*p-'0'];
        blit(d.rgba.data(),d.w,d.h,x,top,width,height,2);
        x+=(d.w+1)*2;
    }
    blit(percent_glyph.rgba.data(),percent_glyph.w,percent_glyph.h,x,top,width,height,2);
}
}
namespace {
// Shared gates: Modernized, captured live gameplay, no menu or pause.
bool overlay_ready() {
    const auto& f=ttk::input_snapshot(ttk::Context::Gameplay);
    return inventory_loads==psx_mod_savestate_loads() && ttk::input_modernized() && f.active && epoch==f.epoch && f.sequence>=sequence &&
        f.sequence-sequence<=4 &&
        psx_mod_read_half(0x800bcbb0)==1 && !psx_mod_read_half(0x800be568) && !psx_mod_read_half(0x800d2540);
}
}
namespace ttk {
bool inventory_visible() {return overlay_ready() && SDL_GetTicks()<expires;}
// D08A5 mission inventory: its own view on Comma/Period, never with the gadgets.
bool mission_visible() {return overlay_ready() && SDL_GetTicks()<mission_expires;}
void mission_close() {mission_expires=0;}
int mission_browsed_item() {return mission_visible() && browse<slot_count?int(slots[browse]->item):-1;}
void inventory_update(unsigned item,const uint16_t* f,const int16_t* a,const uint16_t* capacity_values,bool announce) {
    const auto& input=input_snapshot(Context::Gameplay);
    const uint32_t loads=psx_mod_savestate_loads();
    if(loads!=inventory_loads) {
        inventory_loads=loads;expires=mission_expires=0;
        browse_presses=0;browse_steps=0;browse=0;
        announce=false; // Restored contents are not a new selection/pickup.
    }
    if(epoch!=input.epoch)expires=mission_expires=0;
    epoch=input.epoch;sequence=input.sequence;selected=item;
    std::memcpy(charge_capacity,capacity_values,sizeof charge_capacity);
    std::memcpy(flags,f,sizeof flags);std::memcpy(amount,a,sizeof amount);
    unsigned count=0;for(unsigned i:order)count+=available(i);
    if(announce && count && input.active){expires=SDL_GetTicks()+2000;mission_expires=0;}
}
void mission_keycard_colours(bool on) {keycard_colours.store(on,std::memory_order_relaxed);}
void mission_jewel_colours(bool on) {jewel_colours.store(on,std::memory_order_relaxed);}
void mission_update(unsigned level,const uint16_t* mission) {
    if(level!=mission_level){browse=0;mission_expires=0;}
    mission_level=level;
    std::memcpy(mission_flags,mission,sizeof mission_flags);
    slot_count=0;
    for(const auto& d:mission_table)if(d.level==level && listed(d,mission_flags) && slot_count<max_slots)slots[slot_count++]=&d;
    if(browse>=slot_count)browse=0;
    // D22H3A: a newly acquired item opens the strip on its slot.
    if(announce_item>=0) {
        const int item=announce_item;announce_item=-1;
        for(unsigned i=0;i<slot_count;++i)if(int(slots[i]->item)==item && input_snapshot(Context::Gameplay).active) {
            browse=i;mission_expires=SDL_GetTicks()+2500;expires=0;break;
        }
    }
    const unsigned presses=browse_presses.exchange(0);
    const int steps=browse_steps.exchange(0);
    if(!presses || !input_snapshot(Context::Gameplay).active)return;
    // The first press opens on the item last shown; later presses step
    // (wrapping). D08A48: with no items it opens the empty panel.
    if(slot_count && mission_visible())browse=((browse+steps)%slot_count+slot_count)%slot_count;
    mission_expires=SDL_GetTicks()+2500;
    expires=0;
}
void mission_tally(unsigned level,const uint16_t* flags,int& got,int& total) {
    got=total=0;
    for(const auto& d:mission_table) {
        if(d.level!=level || !listed(d,flags))continue;
        ++total;
        const unsigned v=flags[d.item];
        if(v&(1u|mission_used_bit|mission_seen_bit))++got;   // D22H3: seen in the machine counts
    }
}
void mission_browse_press(int direction) {browse_steps.fetch_add(direction);browse_presses.fetch_add(1);}
void mission_announce(int item) {announce_item=item;}
bool mission_named(unsigned level,int item) {
    for(const auto& d:mission_table)if(d.level==level && int(d.item)==item)return true;
    return false;
}
void mission_givable(unsigned level,uint32_t items) {givable_level=level;givable_items=items;}
}
extern "C" int ttk_inventory_pixels(const uint32_t* p){return p==pixels || p==card_pixels;}
// D08A5 item card at the top of the screen with the mission inventory: the
// D08A60 glass box, 592x50.
extern "C" int ttk_mission_card_image(const uint32_t** out,int* width,int* height,int available_width) {
    if(ttk::vista_mode_quiet()) {*out=nullptr;*width=*height=0;return 0;}   // D20L vista mode
    *out=nullptr;*width=*height=0;
    namespace frame=ttk::hud_frame;
    constexpr int w=frame::card_w*2,h=frame::card_h*2,text_x=(frame::box+5)*2,right=w-(frame::rim+5)*2;
    if(!ttk::mission_visible() || available_width<w || !load_mission())return 0;
    if(slot_count && browse>=slot_count)return 0;
    Canvas c{card_pixels,w,h};
    std::fill(card_pixels,card_pixels+w*h,0u);
    auto put=[&](int x,int y,uint32_t color){c.texel(0,0,x,y,color);};
    frame::card(put);
    *out=card_pixels;*width=w;*height=h;
    if(!slot_count) {
        // D08A48: the empty panel's card: an empty steel cell and the heading
        // alone, centered on it (user, 2026-11-20: no second line).
        ttk_font_draw(TTK_FONT_PANEL_SLOT_SELECTED,"NO MISSION ITEMS",card_pixels,w,h,text_x,18);
        return 1;
    }
    const MissionDef& d=*slots[browse];
    const bool got=collected(d);
    slot_icon(c,d,(frame::rim+3)*2,(frame::rim+3)*2);
    ttk_font_draw(got?TTK_FONT_PANEL_SLOT:TTK_FONT_PANEL_SLOT_SELECTED,d.name,card_pixels,w,h,text_x,11);
    ttk_font_draw(TTK_FONT_PANEL_DIM,mission_kind(d.name),card_pixels,w,h,text_x+2,29);
    const char* status=in_machine(d)?"IN THE MACHINE":in_socket(d)?"IN A SOCKET":used(d)?"USED":got?"FOUND":"NOT FOUND YET";
    const int set=in_machine(d)||used(d)?int(TTK_FONT_MISSION_USED):in_socket(d)?int(TTK_FONT_MISSION_SOCKET):
                  got?int(TTK_FONT_MISSION_FOUND):int(TTK_FONT_PANEL_DIM);
    const int sw=ttk_font_text_width(set,status);
    if(sw>0)ttk_font_draw(set,status,card_pixels,w,h,right-sw,21);
    return 1;
}
extern "C" int ttk_inventory_image(const uint32_t** out,int* width,int* height,int available_width) {
    if(ttk::vista_mode_quiet()) {*out=nullptr;*width=*height=0;return 0;}   // D20L vista mode
    *out=nullptr;*width=*height=0;
    // D08A5: the mission inventory is its own surface at the switcher's place:
    // the panel plus 2 transparent lines under its rim.
    if(ttk::mission_visible()) {
        const int w=std::min(available_width,304),h=ttk::hud_frame::strip_h*2+2;
        if(w<240)return 0;
        std::fill(pixels,pixels+w*h,0u);
        draw_mission_row(pixels,w,h,0);
        *out=pixels;*width=w;*height=h;return 1;
    }
    if(!ttk::inventory_visible())return 0;
    unsigned count=0;for(unsigned i:order)count+=available(i);
    if(!count)return 0;
    // Every owned gadget with charge: the icon above, its % on one baseline.
    // The D08A60 frame (54x62) is drawn first, so it never covers either.
    int w=std::min(available_width,304),h=68;
    if(w<240)return 0;
    std::fill(pixels,pixels+w*h,0u);
    constexpr int cell_w=50,cell_top=8,icon_box=36;
    int pct_top=cell_top+icon_box+2;
    int slot=std::min(72,w/int(count)),left=(w-slot*count)/2,index=0;
    const bool have_icons=load_icons();
    for(unsigned i:order)if(available(i)) {
        int x=left+index++*slot;
        int cell_x=x+(slot-cell_w)/2;
        if(selected==i) {
            Canvas c{pixels,w,h};
            auto put=[&](int tx,int ty,uint32_t color){c.texel(cell_x-2,1,tx,ty,color);};
            ttk::hud_frame::gadget(put);
        }
        if(have_icons && icons[i].w) {
            int iw=icons[i].w*2,ih=icons[i].h*2;
            blit(icons[i].rgba.data(),icons[i].w,icons[i].h,
                 cell_x+(cell_w-iw)/2,cell_top+(icon_box-ih)/2,w,h,2);
        }
        if(flags[i]&2)for(int d=-2;d<=2;++d) {
            int mx=cell_x+cell_w-4,my=cell_top+4;
            if(mx>=0 && mx<w && my>=0 && my<h) {
                if(mx+d>=0 && mx+d<w)pixels[my*w+mx+d]=0xffffd050u;
                if(my+d>=0 && my+d<h)pixels[(my+d)*w+mx]=0xffffd050u;
            }
        }
        draw_percent(percent(i),x+slot/2,pct_top,w,h);
    }
    *out=pixels;*width=w;*height=h;return 1;
}
