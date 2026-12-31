#pragma once
/* Shared by renderer, hit testing and input handler. No mutable allocation. */
enum { ED_STRENGTH, ED_TONE, ED_CONTRAST, ED_SHADOWS, ED_HIGHLIGHTS, ED_BLACKS, ED_WHITES, ED_ROLL,
       ED_SAT, ED_DENSITY, ED_WB, ED_HSL, ED_WHEEL, ED_GRAIN, ED_ENGINE, ED_HDF, ED_CNR, ED_VIGNETTE, ED_COOL };
#define ED_TABS 3u
#define ED_VISIBLE 6u
#define ED_Y 100
#define ED_H 44
#define ED_STEP 47
#define ED_X 468
#define ED_W 372
#define ED_SAVE 390
#define ED_BUTTON_W ((ED_W-12)/2)
#define ED_BUTTON_STEP (ED_BUTTON_W+12)
#define ED_TAB_Y 53
#define ED_TAB_H 39
/* Physical front dial is the row-navigation (RDIAL) channel on the tested GX9. */
#define CAP_X 352
#define CAP_W 494
#define CAP_Y ED_Y
#define CAP_H 58
#define CAP_STEP 64
#define CAP_CNR_ID 12u
#define CAP_FRAME_W 61
#define CAP_FRAME_STEP 67
#define CAP_FRAME_H 34
#define CAP_FRAME_X (CAP_X+CAP_W-18-3*CAP_FRAME_STEP+6)
#define EDIT_LV_X 48
#define EDIT_LV_Y 250
#define EDIT_LV_W 406
#define EDIT_LV_H 184
static __attribute__((noinline)) u32 menu_tab_step(u32 current,int step,u32 count){
    if(count!=2u && count!=3u)return 0;
    int n=((int)(current%count)+step%(int)count)%(int)count;
    return (u32)(n<0?n+(int)count:n);
}
extern u32 g_edit_tab,g_edit_row,g_edit_scroll,g_capture_tab;
static inline u32 ed_count(u32 t){return t==0?8u:5u;}
static inline u32 ed_id(u32 t,u32 r){return (t==0?ED_STRENGTH:t==1?ED_SAT:ED_GRAIN)+r+(t==2u&&r>=3u);}
static inline int ed_slider(u32 id){return id==ED_STRENGTH||(id>=ED_CONTRAST&&id<=ED_DENSITY)||id==ED_HDF||id==ED_VIGNETTE;}
static inline int ed_bipolar(u32 id){return (id>=ED_CONTRAST&&id<=ED_WHITES)||id==ED_SAT||id==ED_DENSITY||id==ED_VIGNETTE;}
static inline int ed_max(u32 id){return id==ED_STRENGTH?100:9;}
#define CAP_VISIBLE 5u
static inline u32 cap_count(u32 t){return t?3u:7u;}
static inline u32 cap_id(u32 t,u32 row){static const u8 photo[]={4,CAP_CNR_ID,7,6,9,10,11};return t?(row==2u?8u:2u+row):photo[row<7u?row:0u];}
static inline u32 cap_scroll(u32 tab,u32 selected){u32 n=cap_count(tab);if(selected>=n)selected=0;return !tab&&selected>=5u?2u:0u;}
extern volatile u32 g_ae_min,g_ae_iso,g_ae_is;
