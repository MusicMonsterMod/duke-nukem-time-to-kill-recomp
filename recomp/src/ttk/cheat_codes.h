#pragma once
#include <cstdint>
#include <cstring>
namespace ttk {
enum class Cheat { None, Monsters, God, Stuff, Keys, Weapons, Inventory, Items, Ammo, Health, Unlimited, Hyper, Upgrade, Tlod, ShowMap, Scotty, Unlock };
struct CheatCode {const char* text;Cheat action;};
inline constexpr CheatCode cheat_codes[]={
    {"dnmonsters",Cheat::Monsters},{"dnkroz",Cheat::God},{"dncornholio",Cheat::God},
    {"dnstuff",Cheat::Stuff},{"dnkeys",Cheat::Keys},{"dnweapons",Cheat::Weapons},
    {"dninventory",Cheat::Inventory},{"dnitems",Cheat::Items},
    {"dnammo",Cheat::Ammo},{"dnhealth",Cheat::Health},{"dnunlimited",Cheat::Unlimited},
    {"dnhyper",Cheat::Hyper},{"dnupgrade",Cheat::Upgrade},
    {"dntlod",Cheat::Tlod},{"dnshowmap",Cheat::ShowMap},
    {"dnunlock",Cheat::Unlock}};   // D26O
// Physical letters match the existing PC action layer. D alone remains normal
// strafing; DN enters cheat typing and consumes the remaining gameplay keys.
// D26D: Duke 3D's level warp, "dnscotty" then three digits: the episode, then
// the level in two (dnscotty103 is E1L3; 06 and 07 are the episode's
// challenge stages). EDuke32 cheats.cpp reads "scotty###" the same way.
inline constexpr const char* scotty_code="dnscotty";
// The three digits of a whole "dnscotty###" as a number, or -1.
inline int scotty_number(const char* text) {
    const size_t n=std::strlen(scotty_code);
    if(std::strncmp(text,scotty_code,n))return -1;
    const char* d=text+n;
    for(int i=0;i<3;++i)if(d[i]<'0' || d[i]>'9')return -1;
    if(d[3])return -1;
    return (d[0]-'0')*100+(d[1]-'0')*10+(d[2]-'0');
}
struct CheatTyping {
    char text[24]{};unsigned length=0;uint64_t deadline=0;
    int warp=-1;   // D26D: the dnscotty number of the last Cheat::Scotty
    void reset(){length=0;text[0]=0;deadline=0;}
    bool active()const{return length>=2;}
    Cheat feed(char c,uint64_t tick) {
        if(tick>deadline)reset();
        if(length==0) {if(c=='d'){text[0]='d';text[1]=0;length=1;deadline=tick+60;}return Cheat::None;}
        if(length+1>=sizeof text){reset();return Cheat::None;}
        text[length++]=c;text[length]=0;deadline=tick+180;
        bool prefix=false;
        // D26D: dnscotty takes its three digits after the letters.
        const unsigned scotty_n=unsigned(std::strlen(scotty_code));
        if(length<=scotty_n+3 && !std::strncmp(text,scotty_code,length<scotty_n?length:scotty_n)) {
            bool digits=true;
            for(unsigned i=scotty_n;i<length;++i)digits&=text[i]>='0' && text[i]<='9';
            if(digits) {
                if(length==scotty_n+3) {warp=scotty_number(text);reset();return Cheat::Scotty;}
                prefix=true;
            }
        }
        for(auto code:cheat_codes) {
            if(!std::strcmp(text,code.text)){auto result=code.action;reset();return result;}
            if(!std::strncmp(text,code.text,length))prefix=true;
        }
        if(!prefix){reset();if(c=='d'){text[0]='d';text[1]=0;length=1;deadline=tick+60;}}
        return Cheat::None;
    }
};
}
