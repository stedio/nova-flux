#pragma once
/* Session-only settings. Zero is stock/off; no changes to GX9CFG.BIN format. */
extern volatile u32 g_ext_modes, g_ext_native_level, g_ext_shake_display;
extern u32 g_ext_row;
static inline u32 ext_grain_ui_level(void){u32 n=g_ext_native_level;return n<=4u?n:0u;}
static inline void ext_grain_step(int direction){
    u32 n=ext_grain_ui_level();
    if(direction>0)n=(n+1u)%5u;else if(direction<0)n=(n+4u)%5u;
    g_ext_native_level=n;
}
enum { EXT_SHAKE=0, /* bits 2..3 reserved, never interpreted */ EXT_BR4K=4, EXT_BRFHD=6, EXT_JPEG=7, EXT_NATIVE=9, EXT_MFNR=10, EXT_RESERVED_MF=12, EXT_DND=14 };
static inline u32 ext_get(u32 shift) { return (g_ext_modes >> shift) & ((shift==EXT_BRFHD || shift==EXT_NATIVE)?1u:3u); }

extern volatile u32 g_mf_ready_ui;
static inline int ext_mfnr_mode(u32 m){return m==0x0bu||m==0x10u||m==0x11u||m==0x12u;}
