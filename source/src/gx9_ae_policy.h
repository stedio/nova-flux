#pragma once
/* Native photo AE enum policy, no allocation or writes to stock settings. */
typedef struct {u32 flag,physical,eq,manual10;} ae_focal_t;
static inline u32 ae_focal_decode(ae_focal_t a,ae_focal_t b,u32 *manual){
    *manual=0;
    if(a.flag!=b.flag || a.physical!=b.physical || a.eq!=b.eq || a.manual10!=b.manual10)return 0;
    if(a.flag==1u && a.physical>=4u && a.physical<=1000u && a.eq>=8u && a.eq<=2000u &&
       a.eq+2u>=2u*a.physical && a.eq<=2u*a.physical+2u)return a.eq;
    if(a.flag==0u && !a.physical && !a.eq && a.manual10>=10u && a.manual10<=10000u){
        *manual=1;return (a.manual10+2u)/5u;
    }
    return 0;
}
/* Auto is opt-in. Only exact, stable states seen in ISD v0.1 are eligible.
 * Lens ID alone is stale after detach; ae_focal_decode must also succeed.
 * No assumed compensation for panning or untested electronic lenses. */
#define AE_IS_AUTO 5u
typedef struct {u32 selector,flags,mask,mode,enable,lens_id;} ae_is_t;
static inline u32 ae_is_auto(const ae_focal_t *f,u32 eq,u32 manual,
                            const ae_is_t *a,const ae_is_t *b){
    if(!eq || a->selector!=b->selector || a->flags!=b->flags ||
       a->mask!=b->mask || a->mode!=b->mode || a->enable!=b->enable ||
       a->lens_id!=b->lens_id || a->enable!=1u)return 0;
    if(manual && !f->flag && !f->physical && !f->eq &&
       a->selector==4u && a->mask==7u && a->mode==0u &&
       (a->flags&0x40u) && !(a->flags&~0x442u))return 2u;
    if(!manual && f->flag==1u && f->physical>=12u && f->physical<=35u &&
       a->lens_id==0x1033u && a->selector==1u){
        if(a->mode==0u && ((a->mask==4u && !(a->flags&~2u)) ||
                          (a->mask==7u && a->flags==2u)))return 3u;
        if(a->mode==2u && a->mask==7u && a->flags==0x282u)return 3u;
    }
    return 0;
}
static inline u32 ae_pa(u32 mode){return mode==11u || mode==16u;}
static inline u32 ae_psam(u32 mode){return ae_pa(mode)||mode==17u||mode==18u;}
/* 1/2x, 1x, 2x reciprocal equivalent focal length, snap upward to a native step.
 * Native Tv converter 0x419763a: enum 7..10,13..18,20..38; gaps are NOT valid.
 * Denominators are standard displayed shutter labels; cap at 1/4000. */
static inline u32 ae_min_policy(u32 mode,u32 eq,u32 pref,u32 ev){
    static const u16 den[]={4,8,15,30,40,50,60,80,100,125,160,200,250,320,400,500,640,800,1000,1250,1600,2000,2500,3200,4000};
    static const u8 en[]={8,9,10,13,14,15,16,17,18,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35};
    if(!ae_pa(mode)|| !eq || eq>2000u || pref<1u || pref>3u)return 0;
    /* Manual IS allowance: 0..4 stops. Unknown/invalid value falls back to 0.
     * Integer ceil of scaled reciprocal, then faster native shutter step.
     * Keep original slow-limit 1/4s; native later clamps still take priority. */
    if(ev>4u)ev=0;
    u32 num=eq<<(pref-1u),div=2u<<ev;
    u32 want=(num+div-1u)/div;
    for(u32 i=0;i<sizeof(en);i++)if(den[i]>=want)return en[i];
    return 35u;
}
/* Only conventional ISO AUTO (raw enum 0) in native photo path. Native
 * converter has enum 8=200, 9=250 ... 23=6400; lower bound wins. */
static inline u32 ae_iso_policy(u32 stock,u32 lower,u32 iso,u32 pref,u32 mode){
    if(iso!=0u || !ae_psam(mode) || pref<1u || pref>16u ||
       stock<8u || (stock>23u && stock!=43u) || lower<8u || lower>23u)return stock;
    u32 want=pref+7u;
    return want<lower?lower:want;
}
