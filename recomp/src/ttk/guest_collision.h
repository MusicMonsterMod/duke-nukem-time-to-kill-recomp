// The level collision in guest RAM (*0x800da348) for collision_view.h: the
// `collision` view (D17BT1) and the drawn camera's wall check (D10J).
#pragma once
#include "collision_view.h"
#include "mod_plugins.h"
namespace ttk {
struct GuestCol {
    bool column(int k,uint32_t* cells,int* n,uint32_t* entries) const {
        const uint32_t c=col+0x2c+8u*(uint32_t)k;
        const uint32_t p=psx_mod_read_word(c);const int nc=(int16_t)psx_mod_read_half(c+4);
        if(nc<=0) {*n=0;return true;}
        if(p<0x80010000u || p>0x801ffff0u || nc>256) return false;
        *cells=p;*n=nc;*entries=p+2u*(uint32_t)nc;return true;
    }
    uint8_t u8(uint32_t a) const {return psx_mod_read_byte(a);}
    int16_t s16(uint32_t a) const {return (int16_t)psx_mod_read_half(a);}
    int32_t s32(uint32_t a) const {return (int32_t)psx_mod_read_word(a);}
    uint32_t col=0;
};
}
