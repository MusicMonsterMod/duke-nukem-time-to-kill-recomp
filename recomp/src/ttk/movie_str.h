#pragma once
// D18F: the disc's STR movie streams, demultiplexed on the host (note 657).
//
// An STR file interleaves Mode 2 sectors read at double speed (150 a second):
// video sectors (Form 1, 2048 bytes: a 32-byte header, 0x0160 0x8001, then
// 2016 bytes of one frame's MDEC bitstream; a frame spans several) and XA
// audio sectors (Form 2, submode 0x64: ADPCM, one in eight for 37.8 kHz
// stereo). Frames and audio keep their sector positions, which are the
// original's clock: a sector arrives at index / 150 seconds after the seek.
// Pure computation over raw 2352-byte sectors; no runtime state.
#include <cstdint>
#include <vector>

namespace ttk::media {

constexpr int str_sectors_per_second=150;   // double speed
constexpr int raw_sector_bytes=2352;

struct StrFrame {
    uint32_t number=0;       // the stream's frame number (1-based)
    int width=0,height=0;
    int first_sector=0;      // relative sector of its first and last chunk
    int last_sector=0;
    std::vector<uint8_t> data;   // the MDEC bitstream (frame header first)
};

enum class StrSector {Other,Video,Audio,Corrupt};
struct StrAudioInfo {int file=0,channel=0,coding=0;};
// The kind of one raw sector (and its XA identity when audio).
StrSector str_classify(const uint8_t* raw,StrAudioInfo* audio=nullptr);

class StrDemux {
public:
    void reset() {frame_=StrFrame{}; have_=0; expect_=0; size_=0;}
    // Feeds one raw sector at relative index rel. Returns true when it
    // completed a frame (moved into out). Chunks out of order or from a
    // different frame restart the frame being assembled.
    bool feed(const uint8_t* raw,int rel,StrFrame& out);
private:
    StrFrame frame_; uint32_t have_=0,expect_=0,size_=0;
};

}  // namespace ttk::media
