#pragma once
#include <stdint.h>

// Generic HID Digitizers / Touch Pad. One parallel report, four Finger
// collections, no report ID. Do not claim Apple vendor-specific usages.
#define POGO_FINGER \
  0x05,0x0d,0x09,0x22,0xa1,2, \
  0x09,0x42,0x09,0x32,0x09,0x47,0x15,0,0x25,1,0x75,1,0x95,3,0x81,2, \
  0x95,5,0x81,3,0x09,0x51,0x25,15,0x75,8,0x95,1,0x81,2, \
  0x05,1,0x09,0x30,0x09,0x31,0x26,0xff,0xff,0x75,16,0x95,2,0x81,2,0xc0
static const uint8_t pogoMtDescriptor[] = {
  0x05,0x0d,0x09,5,0xa1,1,
  POGO_FINGER,POGO_FINGER,POGO_FINGER,POGO_FINGER,
  0x05,0x0d,0x09,0x54,0x25,4,0x75,8,0x95,1,0x81,2,
  0x05,9,0x19,1,0x29,2,0x25,1,0x75,1,0x95,2,0x81,2,
  0x95,6,0x81,3,0xc0
};
#undef POGO_FINGER
struct PogoFrame { uint8_t b[26]; };

// Stable slots across UART reordering. A released slot keeps its last ID
// and coordinates for one report. Commit only after IOHID accepts the frame.
static inline bool pogoEncode(const PogoFrame &old, PogoFrame &out,
    unsigned count, const int8_t *ids, const int32_t *xs, const int32_t *ys,
    unsigned buttons) {
    if (count>4 || buttons>3 || (count && (!ids || !xs || !ys))) return false;
    out=PogoFrame{};
    unsigned seen=0, used=0;
    for (unsigned s=0;s<4;s++) {
        if (old.b[6*s]) for (unsigned j=1;j<6;j++) out.b[6*s+j]=old.b[6*s+j];
    }
    for (unsigned i=0;i<count;i++) {
        unsigned id=(unsigned)ids[i];
        if (id>15 || (seen & (1u<<id)) || (unsigned)xs[i]>65535 || (unsigned)ys[i]>65535) return false;
        seen|=1u<<id;
    }
    for (unsigned i=0;i<count;i++) {
        unsigned best=4, score=0;
        for (unsigned s=0;s<4;s++) {
            if (used & (1u<<s)) continue;
            unsigned rank=!old.b[6*s] ? 2u : old.b[6*s+1]==ids[i] ? 3u :
                (seen & (1u<<(old.b[6*s+1]&15))) ? 0u : 1u;
            if (rank>score) {score=rank; best=s;}
        }
        if (best==4) return false;
        used|=1u<<best;
        uint8_t *d=out.b+6*best;
        d[0]=7; d[1]=(uint8_t)ids[i];
        d[2]=(uint8_t)xs[i]; d[3]=(uint8_t)(xs[i]>>8);
        d[4]=(uint8_t)ys[i]; d[5]=(uint8_t)(ys[i]>>8);
    }
    out.b[24]=(uint8_t)count; out.b[25]=(uint8_t)buttons;
    return true;
}
