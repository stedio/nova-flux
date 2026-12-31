/* Included before stage12; uses existing GXLD lifecycle, no new RAM region.
 * Exactly three aligned B.W sites, preserving native branches and clamps. */
#include "gx9_ae_policy.h"
volatile u32 g_ae_min,g_ae_iso,g_ae_is;
static volatile u32 g_ae_ready;
extern void gx9_ae_min1_tramp(void),gx9_ae_min2_tramp(void),gx9_ae_iso_tramp(void);
#define AE_MIN1 0x041fbaf4u
#define AE_MIN2 0x041fc5b8u
#define AE_ISO  0x0419a18cu
#define AE_MIN1_ORIG 0xd001290bu
#define AE_MIN2_ORIG 0x0147f890u
#define AE_ISO_ORIG  0x282b7d68u
static ae_focal_t ae_focal_read(void){
    ae_focal_t s;
    s.flag=*(volatile const u8*)0x063501abu;
    s.physical=*(volatile const u16*)0x063507e4u;
    s.eq=*(volatile const u16*)0x063501b4u;
    s.manual10=*(volatile const u16*)0x06352e26u;
    return s;
}
static u32 ae_focal(u32 *manual){
    ae_focal_t a=ae_focal_read(),b=ae_focal_read();
    return ae_focal_decode(a,b,manual);
}
/* Same validated fixed RAM fields as ISD v0.1; no servo/MMIO access.
 * Read only in opt-in Auto mode, from the existing P/A AE paths. */
static ae_is_t ae_is_read(void){
    ae_is_t s;
    s.selector=*(volatile const u8*)0x06352e24u;
    s.flags=*(volatile const u16*)0x05fa2dc8u;
    s.mask=*(volatile const u16*)0x05fa2dd0u;
    s.mode=*(volatile const u32*)0x05fa2dd4u;
    s.enable=*(volatile const u32*)0x05fa2de4u;
    s.lens_id=*(volatile const u16*)0x063501b8u;
    return s;
}
static int ae_photo(u32 mode){
    return ae_psam(mode) && !g_ldr.disabled_session &&
       gx9_st_plain_liveview() && *(volatile const u8*)GX9_ST_S2_MODE==mode &&
       !gx9_st_recording() && !*(volatile const u8*)0x061381b6u &&
       !*(volatile const u8*)0x05ec984au && !*(volatile const u8*)0x06352de0u;
}
/* No setters, firmware API calls, locks, storage or global writes in these hot helpers. */
__attribute__((noinline,used)) u32 gx9_ae_min_enum(u32 mode,u32 video_setting,u32 native_video){
    u32 pref=g_ae_min,man;
    if(!pref || video_setting || native_video==1u || !(g_ae_ready&1u) || !ae_pa(mode) || !ae_photo(mode))return 0;
    u32 ev=g_ae_is,eq;
    if(ev==AE_IS_AUTO){
        ae_focal_t a=ae_focal_read();
        ae_is_t x=ae_is_read(),y=ae_is_read();
        ae_focal_t b=ae_focal_read();
        eq=ae_focal_decode(a,b,&man);
        ev=ae_is_auto(&a,eq,man,&x,&y);
        /* Reject a mode/setting transition during the sample. No cache to
         * survive a lens swap, OFF toggle or suspend/resume. */
        if(g_ae_is!=AE_IS_AUTO || g_ae_min!=pref ||
           !(g_ae_ready&1u) || !ae_photo(mode))return 0;
    }else{
        eq=ae_focal(&man);
    }
    return ae_min_policy(mode,eq,pref,ev);
}
__attribute__((noinline,used)) u32 gx9_ae_iso_enum(u32 stock,u32 lower,u32 iso,u32 mode){
    u32 pref=g_ae_iso;
    if(!pref || !(g_ae_ready&2u) || !ae_photo(mode))return stock;
    return ae_iso_policy(stock,lower,iso,pref,mode);
}
static int ae_site_ok(u32 site,u32 orig,void(*fn)(void)){
    u32 insn;
    if(!encode_thumb2_bw(site,(u32)fn,&insn))return 0;
    u32 cur=*(volatile const u32*)site;
    return cur==orig||cur==insn;
}
static void ae_unpatch(void){
    g_ae_ready=0;
    gx9_unpatch_branch_if_ours(AE_MIN1,AE_MIN1_ORIG,gx9_ae_min1_tramp);
    gx9_unpatch_branch_if_ours(AE_MIN2,AE_MIN2_ORIG,gx9_ae_min2_tramp);
    gx9_unpatch_branch_if_ours(AE_ISO,AE_ISO_ORIG,gx9_ae_iso_tramp);
}
static void ae_heal(void){
    if(g_ldr.disabled_session)return;
    if(g_ae_min){
        if(!ae_site_ok(AE_MIN1,AE_MIN1_ORIG,gx9_ae_min1_tramp)||
           !ae_site_ok(AE_MIN2,AE_MIN2_ORIG,gx9_ae_min2_tramp))g_ae_ready&=~1u;
        else if(gx9_ensure_branch_hook(AE_MIN1,AE_MIN1_ORIG,gx9_ae_min1_tramp) &&
                gx9_ensure_branch_hook(AE_MIN2,AE_MIN2_ORIG,gx9_ae_min2_tramp))g_ae_ready|=1u;
        else g_ae_ready&=~1u;
    }
    if(g_ae_iso){
        if(ae_site_ok(AE_ISO,AE_ISO_ORIG,gx9_ae_iso_tramp) &&
           gx9_ensure_branch_hook(AE_ISO,AE_ISO_ORIG,gx9_ae_iso_tramp))g_ae_ready|=2u;
        else g_ae_ready&=~2u;
    }
}
static void ae_step(u32 id,int step){
    if(!step||g_ldr.disabled_session)return;
    if(id==6u){
        u32 old=g_ae_min,next=(old+(step>0?1u:3u))%4u;
        g_ae_min=next;ae_heal();if(next && !(g_ae_ready&1u))g_ae_min=old;
    }else if(id==9u){
        u32 old=g_ae_is; if(old>AE_IS_AUTO)old=0;
        g_ae_is=(old+(step>0?1u:5u))%6u;
    }else if(id==7u){
        u32 old=g_ae_iso,next=(old+(step>0?1u:16u))%17u;
        g_ae_iso=next;ae_heal();if(next && !(g_ae_ready&2u))g_ae_iso=old;
    }
}
