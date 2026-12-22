#include "inventory_hud.h"
#include "pc_input.h"
#include "ttk_font.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string>
#include <cstdlib>
#include <initializer_list>
namespace ttk {
bool modern=true;InputFrame input;
const char* input_binding_name(Action){return "L";}
bool input_modernized(){return modern;}
const InputFrame& input_snapshot(Context){return input;}
}
static bool menu;
static uint32_t loads;
extern "C" uint32_t psx_mod_savestate_loads(){return loads;}
namespace ttk {bool vista_mode_quiet(){return false;}}   // D20L level-end vista (vista_camera.cpp)
extern "C" uint16_t psx_mod_read_half(uint32_t a){return a==0x800bcbb0?1:menu;}
int main(int argc,char**argv) {
    assert(argc>=3);setenv("DNTTK_FONT_PACK",argv[1],1); // unused by strip now, kept for link
    setenv("DNTTK_INV_ICONS",argv[2],1);
    if(argc>=4)setenv("DNTTK_INV_DIGITS",argv[3],1);
    if(argc>=5)setenv("DNTTK_MISSION_ITEMS",argv[4],1);
    const char* dump=argc>=6?argv[5]:nullptr; // optional review PPMs (composited on gray)
    ttk::input.active=true;ttk::input.epoch=1;ttk::input.sequence=10;
    uint16_t flags[6]{},capacities[6]={0,9000,13500,18000,9000,10000};int16_t amount[6]{};
    const uint32_t* pixels=nullptr;int w,h;
    auto visible=[&](int width=304){auto v=ttk_inventory_image(&pixels,&w,&h,width);assert(bool(v)==(ttk::inventory_visible() || ttk::mission_visible()));return v;};
    ttk::inventory_update(0,flags,amount,capacities,false);assert(!visible());
    ttk::inventory_update(0,flags,amount,capacities,true);assert(!visible());
    for(unsigned i:{1u,2u,3u,5u}){flags[i]=1;amount[i]=100;}
    for(unsigned selected:{1u,2u,3u,5u}) {
        ttk::inventory_update(selected,flags,amount,capacities,true);
        for(int width:{240,304,624,1008}) {
            assert(visible(width) && w<=width && h==68);
            unsigned opaque=0,transparent=0;
            for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
                auto c=pixels[y*w+x];opaque+=(c>>24)==255;transparent+=c==0;
            }
            assert(opaque>100 && transparent);
        }
    }
    // A successful restore hides the old overlay even before the next update;
    // restored selection announcements stay silent, deliberate browsing works.
    ++loads;assert(!visible());
    ttk::inventory_update(2,flags,amount,capacities,true);assert(!visible());
    ttk::inventory_update(3,flags,amount,capacities,true);assert(visible());
    menu=true;assert(!visible());menu=false;
    ttk::input.active=false;assert(!visible());ttk::input.active=true;
    ++ttk::input.epoch;assert(!visible());--ttk::input.epoch;
    ttk::input.sequence+=5;assert(!visible());ttk::input.sequence-=5;
    ttk::modern=false;assert(!visible());ttk::modern=true;
    SDL_Delay(2010);assert(!visible());
    if(argc<5)return 0;
    // D08A5 mission row: level 6 (two skeleton keys, three jewels), key 2 and a jewel found.
    auto save=[&](const char* name,const uint32_t* px,int pw,int ph){
        if(!dump)return;
        std::string path=std::string(dump)+"/"+name+".ppm";
        FILE* f=std::fopen(path.c_str(),"wb");std::fprintf(f,"P6 %d %d 255\n",pw,ph);
        for(int i=0;i<pw*ph;++i){unsigned a=px[i]>>24;for(int s:{16,8,0}){unsigned c=(px[i]>>s)&255;std::fputc((c*a+96*(255-a))/255,f);}}
        std::fclose(f);
    };
    uint16_t mission[17]{};mission[8]=1;mission[15]=1;
    const uint32_t* card=nullptr;int cw,ch;
    // [ / ] show only the gadgets, even in a level with mission items.
    ttk::mission_update(6,mission);
    ttk::inventory_update(2,flags,amount,capacities,true);ttk::mission_update(6,mission);
    assert(visible() && w==304 && h==68 && !ttk::mission_visible());
    assert(!ttk_mission_card_image(&card,&cw,&ch,624));
    save("gadgets-level6",pixels,w,h);
    // Comma/Period open the mission inventory instead (the gadgets close), on the
    // first item; the card shows with it.
    ttk::mission_browse_press(1);ttk::mission_update(6,mission);
    assert(ttk::mission_visible() && !ttk::inventory_visible());
    assert(visible() && w==304 && h==76);
    unsigned translucent=0;for(int i=0;i<w*h;++i)translucent+=(pixels[i]>>24)>0 && (pixels[i]>>24)<255;
    assert(translucent>1000); // the gray panel
    for(int x=0;x<w;++x)assert(!pixels[(h-1)*w+x]); // margin under the outline
    save("mission-level6-key1",pixels,w,h);
    {   // D08A45: the found second jewel (item 15) shows the green icon, no pink.
        int green=0,pink=0;
        for(int i=0;i<w*h;++i) {
            const int r=(pixels[i]>>16)&255,g=(pixels[i]>>8)&255,b=pixels[i]&255;
            green+=g>r+60 && g>b+60;pink+=r>180 && b>150 && g+40<r;
        }
        assert(green>40 && !pink);
        ttk::mission_jewel_colours(false);ttk::mission_update(6,mission);
        visible();green=pink=0;
        for(int i=0;i<w*h;++i) {
            const int r=(pixels[i]>>16)&255,g=(pixels[i]>>8)&255,b=pixels[i]&255;
            green+=g>r+60 && g>b+60;pink+=r>180 && b>150 && g+40<r;
        }
        assert(!green && pink>40);   // off: the original pink drawing
        ttk::mission_jewel_colours(true);ttk::mission_update(6,mission);visible();
    }
    assert(ttk_mission_card_image(&card,&cw,&ch,624) && cw==592 && ch==50);
    save("card-key1-missing",card,cw,ch);
    assert(!ttk_mission_card_image(&card,&cw,&ch,500)); // needs the full width
    ttk::mission_browse_press(1);ttk::mission_update(6,mission);
    ttk_mission_card_image(&card,&cw,&ch,624);save("card-key2-found",card,cw,ch);
    visible();save("mission-level6-key2",pixels,w,h);
    ttk::mission_browse_press(-1);ttk::mission_browse_press(-1);ttk::mission_update(6,mission); // wraps to the last jewel
    visible();save("mission-level6-last",pixels,w,h);
    // [ / ] close the mission inventory and show the gadgets.
    ttk::inventory_update(2,flags,amount,capacities,true);ttk::mission_update(6,mission);
    assert(!ttk::mission_visible() && ttk::inventory_visible() && visible() && h==68);
    // Reopening shows the item last browsed; closing (Enter / U) hides both surfaces.
    ttk::mission_browse_press(1);ttk::mission_update(6,mission);assert(ttk::mission_visible());
    ttk::mission_close();assert(!ttk::mission_visible() && !ttk_mission_card_image(&card,&cw,&ch,624));
    // Restores also discard a mission overlay and pre-load browse presses.
    ttk::mission_browse_press(1);ttk::mission_update(6,mission);assert(ttk::mission_visible());
    ttk::mission_browse_press(1);++loads;assert(!ttk::mission_visible());
    ttk::inventory_update(2,flags,amount,capacities,false);ttk::mission_update(6,mission);
    assert(!ttk::mission_visible());
    ttk::mission_browse_press(1);ttk::mission_update(6,mission);assert(ttk::mission_visible());
    // D08A48: levels without mission items answer Comma/Period with the empty
    // panel (one empty slot, MISSION / NONE) and the "NO MISSION ITEMS" card;
    // nothing is browsed, so Enter has no item.
    ttk::mission_close();ttk::mission_update(8,mission);assert(!ttk::mission_visible());
    ttk::mission_browse_press(1);ttk::mission_update(8,mission);
    assert(ttk::mission_visible() && visible() && h==76 && ttk::mission_browsed_item()==-1);
    save("mission-empty",pixels,w,h);
    assert(ttk_mission_card_image(&card,&cw,&ch,624) && cw==592 && ch==50);save("card-empty",card,cw,ch);
    ttk::mission_browse_press(-1);ttk::mission_update(8,mission);assert(ttk::mission_visible() && ttk::mission_browsed_item()==-1);
    ttk::mission_close();
    // All found turns the count green; works without gadgets.
    uint16_t all[17]{};for(unsigned i:{6u,7u,11u,12u,13u})all[i]=1;
    uint16_t none[6]{};
    ttk::inventory_update(5,none,amount,capacities,false);ttk::mission_update(0,all);
    ttk::mission_browse_press(1);ttk::mission_update(0,all);
    assert(visible() && h==76);save("mission-level0-complete",pixels,w,h);
    // D08A19: the subway key used (marker, bit 0 clear), the Transport Room ID
    // found. The used key keeps its icon with the tick and counts as collected.
    auto ticked=[&](const uint32_t* px,int stride){ // tick area: icon pixels 8..15 at 2x (icon at 10,10)
        int green=0;for(int y=26;y<42;++y)for(int x=26;x<42;++x){const uint32_t c=px[y*stride+x];
            const int r=(c>>16)&255,g=(c>>8)&255,b=c&255;green+=(c>>24)>128 && g>r+30 && g>b+30;}
        return green;};
    uint16_t used[17]{};used[6]=ttk::mission_used_bit;used[7]=1;
    ttk::mission_update(0,used); // still open on the first slot
    assert(ttk::mission_browsed_item()==6 && visible() && h==76);save("mission-level0-used",pixels,w,h);
    assert(ttk_mission_card_image(&card,&cw,&ch,624));save("card-key-used",card,cw,ch);
    assert(ticked(card,cw)>8);
    // Found again (a use given back): bit 0 wins, FOUND without a tick.
    used[6]=ttk::mission_used_bit|1;ttk::mission_update(0,used);
    assert(ttk_mission_card_image(&card,&cw,&ch,624) && ticked(card,cw)==0);save("card-key-found",card,cw,ch);
    // Never found: no tick either.
    used[6]=0;ttk::mission_update(0,used);
    assert(ttk_mission_card_image(&card,&cw,&ch,624) && ticked(card,cw)==0);
    // D08A39: one-item levels (3, 11) and a two-item level (2): the panel holds
    // "MISSION", a gap and the count without overlap, missing and found.
    auto panel_width=[&](){int l=w,r=-1;for(int x=0;x<w;++x)if((pixels[30*w+x]>>24)==255){l=std::min(l,x);r=std::max(r,x);}return r-l+1;};
    for(unsigned level:{3u,11u,2u})for(int found=0;found<2;++found) {
        uint16_t f[17]{};if(found){f[6]=1;f[7]=1;}
        ttk::mission_update(level,f);ttk::mission_browse_press(1);ttk::mission_update(level,f);
        assert(visible() && h==76);
        const int items=level==2?2:1;char widest[8];std::snprintf(widest,sizeof widest,"%d/%d",items,items);
        const int need=8+ttk_font_text_width(TTK_FONT_MISSION_LABEL,"MISSION")+10+
            std::max(ttk_font_text_width(TTK_FONT_MISSION_COUNT,widest),ttk_font_text_width(TTK_FONT_MISSION_COMPLETE,widest))+8;
        if(level==3){char n[32];std::snprintf(n,sizeof n,"mission-level3-%s",found?"found":"missing");save(n,pixels,w,h);}
        assert(ttk_font_text_width(TTK_FONT_MISSION_LABEL,"MISSION")>0 && panel_width()>=need);
    }
    // D08A48: the type map is the dispatcher's (note 517).
    static_assert(ttk::mission_item_for_type(153)==6 && ttk::mission_item_for_type(862)==6 && ttk::mission_item_for_type(154)==7 &&
                  ttk::mission_item_for_type(746)==8 && ttk::mission_item_for_type(157)==10 && ttk::mission_item_for_type(177)==12 &&
                  ttk::mission_item_for_type(855)==15 && ttk::mission_item_for_type(549)==16 && ttk::mission_item_for_type(33)==0);
    {
        int got=0,total=0;uint16_t f[17]{};
        // Level 3 scanned with nothing to give: its named key is not listed, the
        // panel is the empty one and the tally has no items.
        ttk::mission_givable(3,0);ttk::mission_tally(3,f,got,total);assert(total==0);
        ttk::mission_close();ttk::mission_update(3,f);ttk::mission_browse_press(1);ttk::mission_update(3,f);
        assert(ttk::mission_visible() && ttk::mission_browsed_item()==-1);visible();save("mission-level3-scanned",pixels,w,h);
        // Found or used (a cheat, an old save): listed again.
        f[6]=1;ttk::mission_update(3,f);assert(ttk::mission_browsed_item()==6);
        ttk::mission_tally(3,f,got,total);assert(got==1 && total==1);
        f[6]=ttk::mission_used_bit;ttk::mission_tally(3,f,got,total);assert(got==1 && total==1);
        // Level 2 gives only item 6: one slot; level 6 gives 7 and the jewels: four.
        f[6]=0;ttk::mission_givable(2,1u<<6);ttk::mission_tally(2,f,got,total);assert(total==1);
        ttk::mission_givable(6,(1u<<7)|(7u<<14));ttk::mission_tally(6,f,got,total);assert(total==4);
        // A level not scanned (another level's scan is held) lists every named item.
        ttk::mission_tally(0,f,got,total);assert(total==5);
        ttk::mission_givable(0,(3u<<6)|(7u<<11));ttk::mission_tally(0,f,got,total);assert(total==5);
    }
    SDL_Delay(2510);ttk::mission_update(0,all);assert(!visible() && !ttk_mission_card_image(&card,&cw,&ch,624));
    std::puts("PASS: inventory strip, D08A5 mission inventory, browsing, card, D08A19 used, D08A48 listing and empty panel, timeout");
}
