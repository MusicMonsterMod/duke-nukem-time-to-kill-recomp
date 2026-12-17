#pragma once
// D18F: the recomp's own decoder for the PlayStation MDEC bitstream ("BS"),
// the picture format of the disc's STR movies and of its .BS stills.
//
// The original decodes in two halves: MOVIE.OVR's software VLC (0x800cb07c)
// turns the bitstream into MDEC run-level halfwords, and the MDEC chip
// dequantizes, runs the IDCT and converts YCbCr to RGB. This decoder does
// both on the host: the VLC as the game's, the rest exactly as the runtime's
// Beetle-faithful MDEC (psxrecomp/runtime/src/mdec.c: the same dequantize
// rounding, the IDCT's 9-bit wrap and the reduced-precision green), with the
// tables the game uploads (MOVIE.OVR 0x800cb4bc, 0x800cb540: the standard
// PsyQ quantizer and IDCT matrix). It keeps the MDEC's 8 bits a channel; the
// game asks the chip for 15-bit pixels, (c + 4) >> 3 of these (rgb_to_555),
// so a 15-bit comparison with the original is exact. Note 657.
//
// Version 2 frames only (the game's: every STR frame and .BS still on the
// disc); versions 1 and 3 and the IKI and FF7 variants are refused (an
// authored replacement is MPEG-1, note 657). Pure computation, no runtime
// state, no retail data: the tables are the standard PsyQ ones, the codes
// MPEG-1's (ISO/IEC 11172-2 table B.14) with the PSX escape.
#include <cstddef>
#include <cstdint>

namespace ttk::media {

struct BsHeader {
    uint32_t halfwords=0;   // run-level halfwords the frame needs, rounded up to 32 bytes (header word 0 x 16)
    int qscale=0;           // frame quantizer scale (1..63)
    int version=0;          // 2
};
// The 8-byte frame header: u16 size in 32-byte units, u16 0x3800, u16
// quantizer scale, u16 version. False when it is not a frame this decodes.
bool bs_header(const uint8_t* data,size_t size,BsHeader& out);

// One frame of w x h pixels (multiples of 16) into rgb (w*h*3, rows top
// down). Macroblocks run down each 16-pixel column, then across, as the game
// uploads them. Returns nullptr, or why the frame was refused (the picture
// then holds what decoded before the fault; the rest is black).
const char* bs_decode(const uint8_t* data,size_t size,int w,int h,uint8_t* rgb);

// The MDEC's 15-bit rounding of one 8-bit channel (Beetle RGB_to_RGB555).
inline int rgb_to_555(uint8_t c) {const int v=(c+4)>>3;return v>31?31:v;}

// Diagnostics for tests: the run-level halfwords of one frame (the game's
// VLC output), at most max; returns the count, or -1 when malformed.
int bs_vlc(const uint8_t* data,size_t size,int macroblocks,uint16_t* out,int max);

// Test support: encode one block's run-level pairs (not the DC) with the
// MPEG-1 AC codes and the PSX escape, appending bits to a writer. Returns
// false for a pair the format cannot hold.
struct BitWriter {
    uint8_t* out=nullptr; size_t cap=0,bytes=0; uint32_t acc=0; int n=0; bool full=false;
    void put(uint32_t v,int bits);
    void flush();   // pad to a 16-bit word
};
bool bs_put_ac(BitWriter& w,int run,int level);
void bs_put_eob(BitWriter& w);

}  // namespace ttk::media
