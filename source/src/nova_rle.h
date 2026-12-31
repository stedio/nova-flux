/* Luxix fontpack nibble stream (code/ui/fontpack.h, mkassets_gx9.py,
 * SPDX-License-Identifier: GPL-3.0-or-later). Adaptation to the xwx
 * packed high-nibble-first row layout. No resident decoded cache.
 * RLE record: u16 LE byte length, then low-nibble-first stream.
 * 0/15 followed by run length minus 1, 1..14 literal. */
#ifndef NOVA_RLE_H
#define NOVA_RLE_H
#define NOVA_RLE_MAX_RAW 325u
#define NOVA_RLE_ASCII_RAW 253u
#define NOVA_RLE_FLAG 3u
static u32 nova_rle_rd16(const u8 *p) {return (u32)p[0]|((u32)p[1]<<8);}
int nova_rle_decode(const u8 *src,u32 len,u32 w,u32 h,u8 *dst,u32 cap);
/* Only called on a master record after full pack validation. */
static int nova_rle_expand(const u8 *record,u32 w,u32 h,u8 *dst,u32 cap)
{
    return nova_rle_decode(record+2,nova_rle_rd16(record),w,h,dst,cap);
}
#endif /* NOVA_RLE_H */

/* Exactly one implementation in gx9_ui.c; HUD and UI both call this same
 * linked function, so the exact-image glyph oracle also covers HUD decode.
 * This second guard intentionally supports the host amalgamated C build. */
#if defined(NOVA_RLE_IMPLEMENTATION) && !defined(NOVA_RLE_DEFINED)
#define NOVA_RLE_DEFINED
#if defined(__GNUC__) && !defined(__clang__)
#define NOVA_RLE_OUT_OF_LINE __attribute__((noipa))
#else
#define NOVA_RLE_OUT_OF_LINE __attribute__((noinline))
#endif
NOVA_RLE_OUT_OF_LINE int nova_rle_decode(const u8 *src,u32 len,u32 w,u32 h,u8 *dst,u32 cap)
{
    if(w>26u||h>29u||!w||!h||!len)return 0;
    u32 rb=(w+1u)>>1,raw=rb*h;
    if(raw>cap||len>=raw||raw-len<=2u)return 0;
    u32 total=w*h, ni=0, x=0, y=0;
    u8 *row=dst;
    while(total){
        if(ni>=len*2u)return 0;
        u32 v=(src[ni>>1]>>((ni&1u)*4u))&15u;
        ++ni;
        u32 run=1;
        if(!v||v==15u){
            if(ni>=len*2u)return 0;
            run=1u+((src[ni>>1]>>((ni&1u)*4u))&15u);
            ++ni;
        }
        if(run>total)return 0;
        total-=run;
        /* Fill complete byte pairs for long runs, but never cross row pad. */
        while(run){
            u32 take=run<w-x?run:w-x;
            run-=take;
            if(x&1u){row[x>>1]=(u8)(row[x>>1]|v);++x;--take;}
            while(take>=2u){row[x>>1]=(u8)(v*17u);x+=2;take-=2;}
            if(take){row[x>>1]=(u8)(v<<4);++x;}
            if(x==w){x=0;++y;row+=rb;}
        }
    }
    return y==h && x==0 && ((ni+1u)>>1)==len &&
           (!(ni&1u)||!(src[ni>>1]&0xf0u));
}
#undef NOVA_RLE_OUT_OF_LINE
#endif
