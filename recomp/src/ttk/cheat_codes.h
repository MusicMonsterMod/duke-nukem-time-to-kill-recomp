#pragma once
#include <cstdint>
#include <cstring>
namespace ttk {
enum class Cheat { None, Monsters, God, Stuff, Keys, Weapons, Inventory, Items, Ammo, Health, Unlimited, Hyper, Upgrade, Tlod, ShowMap, Scotty, Unlock,
    BigHead, TinyHead, BigEnemy, TinyEnemy, Invisible, DoubleDuke, Invincible, Levels };   // D08G10
struct CheatCode {const char* text;Cheat action;};
inline constexpr CheatCode cheat_codes[]={
    {"dnmonsters",Cheat::Monsters},{"dnkroz",Cheat::God},{"dncornholio",Cheat::God},
    {"dnstuff",Cheat::Stuff},{"dnkeys",Cheat::Keys},{"dnweapons",Cheat::Weapons},
    {"dninventory",Cheat::Inventory},{"dnitems",Cheat::Items},
    {"dnammo",Cheat::Ammo},{"dnhealth",Cheat::Health},{"dnunlimited",Cheat::Unlimited},
    {"dnhyper",Cheat::Hyper},{"dnupgrade",Cheat::Upgrade},
    {"dntlod",Cheat::Tlod},{"dnshowmap",Cheat::ShowMap},
    {"dnunlock",Cheat::Unlock},   // D26O
    // D08G10: the original's pad cheats that had no word. A word must not
    // begin with another one: typing acts on the first whole word.
    {"dnbighead",Cheat::BigHead},{"dntinyhead",Cheat::TinyHead},
    {"dnbigenemy",Cheat::BigEnemy},{"dntinyenemy",Cheat::TinyEnemy},
    {"dninvisible",Cheat::Invisible},{"dndouble",Cheat::DoubleDuke},{"dninvincible",Cheat::Invincible},
    {"dnlevels",Cheat::Levels}};
// D08G10: the original's pause-screen pad codes (table 0x800c3d8c, read by
// 0x80083680), entered on our menus. U D L R the d-pad, S Select, 1 L1, 2 L2,
// 3 R1, 4 R2. Each runs its word's cheat. Left out: 99 continues (ours are
// unlimited) and the four movie selectors (the console plays them). The last
// row is the tiny enemy code most cheat lists print; the disc has no such code.
struct PadCode {const char* text;Cheat action;};
inline constexpr unsigned pad_code_length=10;
inline constexpr PadCode pad_codes[]={
    {"2314UDUDSS",Cheat::God},{"12U12D3R4L",Cheat::Weapons},{"3333322222",Cheat::Inventory},
    {"URULDURLRD",Cheat::Keys},{"LRLRSLRLRS",Cheat::Unlimited},{"34213421SS",Cheat::Upgrade},
    {"DDDDDDDDDU",Cheat::Levels},{"333333333U",Cheat::BigHead},{"333333333D",Cheat::TinyHead},
    {"333333333L",Cheat::BigEnemy},{"333111444R",Cheat::TinyEnemy},{"1313131313",Cheat::Invisible},
    {"2424242424",Cheat::DoubleDuke},{"3212313212",Cheat::Invincible},
    {"333333333R",Cheat::TinyEnemy}};
// The last ten presses are compared, so a slip needs no clean start (the
// original drops what was entered at the first press no code has).
struct PadTyping {
    char text[pad_code_length+1]{};
    void reset() {text[0]=0;}
    // pressed: this poll's new presses (PS1 bits, set = pressed); one counts,
    // in the original's order.
    Cheat press(uint16_t pressed) {
        struct Key {uint16_t bit;char c;};
        static constexpr Key keys[]={
            {0x10,'U'},{0x20,'R'},{0x40,'D'},{0x80,'L'},{0x100,'2'},{0x200,'4'},{0x400,'1'},{0x800,'3'},{0x1,'S'}};
        if(pressed&0xf008) {reset();return Cheat::None;}   // a face button or Start is in no code
        for(const auto& k:keys) {
            if(!(pressed&k.bit)) continue;
            size_t n=std::strlen(text);
            if(n==pad_code_length) {std::memmove(text,text+1,n);--n;}
            text[n]=k.c;text[n+1]=0;
            for(const auto& code:pad_codes) if(!std::strcmp(text,code.text)) {reset();return code.action;}
            break;
        }
        return Cheat::None;
    }
};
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
