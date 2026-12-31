#pragma once
/* Shared, integer-only, qfpr-inspired two-stage meter. Original threshold/segmentation
 * adapted from qfpr gx9_steady_1a.inc; independent of framebuffer or firmware APIs. */
#define SHAKE_METER_W 24u
#define SHAKE_METER_H 136u
#define SHAKE_CUSTOM_X 12u
#define SHAKE_CUSTOM_Y 336u
#define SHAKE_NATIVE_X 8u /* 32-byte-aligned padded rectangle, meter starts at x=12 */
#define SHAKE_NATIVE_Y 172u
#define SHAKE_NATIVE_W 32u
#define SHAKE_VISIBLE 0x80000000u
#define SHAKE_MANUAL 0x20000u
static inline u32 shake_rgba(u32 r,u32 g,u32 b,u32 a){return (r<<24)|(g<<16)|(b<<8)|a;}
static inline u32 shake_nominal(u32 n,u32 mode){
    return n >= (mode==2?480u:mode==3?1080u:784u) ? 2u :
           n >= (mode==2?208u:mode==3?480u:336u) ? 1u : 0u;
}
static inline u32 shake_pack(u32 ema,u32 mode,u32 *state){
    u32 g2a=mode==2?240u:mode==3?544u:384u;
    u32 a2g=mode==2?176u:mode==3?400u:288u;
    u32 a2r=mode==2?544u:mode==3?1200u:880u;
    u32 r2a=mode==2?432u:mode==3?960u:704u;
    u32 max=mode==2?800u:mode==3?1760u:1280u;
    u32 st=*state,bar;
    if(st==0){if(ema>=a2r)st=2;else if(ema>=g2a)st=1;}
    else if(st==1){if(ema>=a2r)st=2;else if(ema<=a2g)st=0;}
    else {if(ema<=a2g)st=0;else if(ema<=r2a)st=1;}
    *state=st;
    if(st==0){
        bar=((ema*52u+g2a/2u)/g2a+1u)&~1u;
        if(bar<6u)bar=6u;
        if(bar>52u)bar=52u;
    }else{
        u32 lo=st==1?a2g:r2a,span=st==1?a2r-a2g:max-r2a;
        u32 n=ema>lo?ema-lo:0u;if(n>span)n=span;
        u32 up=(st==1?6u:30u)+(n*(st==1?22u:23u)+span/2u)/span;
        up=(up+1u)&~1u;if(up>53u)up=53u;
        bar=53u+up;
    }
    return SHAKE_VISIBLE|(st<<8)|bar;
}
/* Returns straight RGBA (transparent outside drawn elements). */
static inline u32 shake_pixel(u32 packed,u32 x,u32 y){
    if(!(packed&SHAKE_VISIBLE)||x>=24u||y>=136u)return 0u;
    u32 st=(packed>>8)&3u,bar=packed&255u;
    if(st>2u||bar>106u)return 0u;
    u32 white=shake_rgba(238,242,246,182),dim=shake_rgba(156,162,170,136);
    u32 red=shake_rgba(238,48,38,192),amber=shake_rgba(255,210,28,186);
    u32 color=st==2?red:st==1?amber:white;
    u32 cap=color;
    u32 outline=shake_rgba(8,10,12,128),inside=shake_rgba(14,16,20,112);
    if(y>=1&&y<7&&x>=7&&x<17)return (y>=2&&y<6&&x>=8&&x<16&&(!(packed&SHAKE_MANUAL)||x<11||x>=13))?cap:outline;
    if((y>=36&&y<40)||(y>=70&&y<74)){
        if(x<4||x>=20){
            if(y>=70) return (y==71||y==72)?white:outline;
            return (y==37||y==38)?dim:outline;
        }
    }
    if(x>=3&&x<21&&((y>=7&&y<70)||(y>=73&&y<134))){
        int up=y<70;
        u32 y0=up?8u:74u,y1=up?68u:132u;
        if(x<4||x>19||y<y0||y>y1)return outline;
        if(x==4||x==19||y==y0||y==y1)return up?(st?color:dim):white;
        u32 h=up?(st&&bar>53?bar-53:0):(bar>53?53:bar);
        u32 bottom=up?65u:129u;
        if(x>=7&&x<17&&y<=bottom&&bottom-y<h&&(bottom-y)%6u!=5u)
            return up?color:white;
        return inside;
    }
    return 0u;
}
/* The stock-mode rectangle is only owned if all pixels are exactly the same
 * blank background or match the last overlay on that background. */
static inline u32 shake_over_blank(u32 p,u32 bg){
    if(!p)return bg;
    if(!bg)return p;
    u32 a=p&255u;
    return shake_rgba((((p>>24)*a+127u)/255u),((((p>>16)&255u)*a+127u)/255u),
                      ((((p>>8)&255u)*a+127u)/255u),255u);
}
static inline u32 shake_native_pixel(u32 packed,u32 x,u32 y,u32 bg){
    return shake_over_blank(x>=4u&&x<28u?shake_pixel(packed,x-4u,y):0u,bg);
}
static inline int shake_check_rect(const volatile u32 *r,u32 stride,u32 prev,u32 bg){
    if(bg!=0u&&bg!=255u)return 0;
    for(u32 y=0;y<SHAKE_METER_H;y++)for(u32 x=0;x<SHAKE_NATIVE_W;x++){
        u32 v=r[y*stride+x];
        if(v!=bg && (!prev || v!=shake_native_pixel(prev,x,y,bg)))return 0;
    }
    return 1;
}
