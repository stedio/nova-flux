/* Included in gx9_ldr.c. Adapted from qfpr gx9_steady_1a.inc and gx9_plat.c.
 * No qfpr fixed veneers, mailbox, full-screen framebuffer, new allocation or Flash writes.
 * Feature options are volatile session settings. All cold defaults zero.
 */
volatile u32 g_ext_modes, g_ext_native_level, g_ext_shake_display;
u32 g_ext_row;
static volatile u32 ext_grain_ready, ext_jpeg_ready;
static volatile u32 ext_br_owned[2]; /* 0 stock/unowned, otherwise last validated group state */
static volatile u32 ext_br_error;
static volatile u32 ext_br_cookie;
static volatile u32 ext_reset_request;
static u32 ext_front_shake;

typedef struct {
    u32 last_clk, ema, focal;
    u8 cursor, valid, full_seen, blocked;
    u32 hud_state, hud_mode, manual;
} ext_gyro_t;
static ext_gyro_t g_ext_gyro;
_Static_assert(sizeof(ext_gyro_t)==28,"read-only HUD state");

static void ext_key_reset(void)
{
    /* Suppress only the HUD while held across wake/menu, not the shutter. */
    g_ext_gyro.valid=0;g_ext_gyro.full_seen=0;g_ext_gyro.blocked=1;
    g_ext_gyro.ema=0;g_ext_gyro.hud_mode=0;g_ext_gyro.cursor=255;g_ext_shake_display=0;
}
static void ext_gyro_reset(void)
{
    ext_reset_request=1u;g_ext_shake_display=0;
}
static u32 ext_sqrt(u32 n)
{
    u32 r=0, bit=1u<<30;
    while(bit>n) bit>>=2;
    while(bit){ if(n>=r+bit){n-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2; }
    return r;
}
static int ext_clamp_component(int n)
{
    /* qfpr pixel velocity Q4; saturate before squaring to avoid overflow on corrupt slots. */
    if(n>32767) return 32767;
    if(n< -32767) return -32767;
    return n;
}
/* Keep invalidation a separate, bounded leaf and prevent the stale
 * sample path from sharing the observer's conditional store sequence. */
static __attribute__((noinline,noclone,optimize("no-if-conversion","no-if-conversion2")))
int ext_gyro_invalid(void)
{
    g_ext_gyro.valid=0;
    return 0;
}
static __attribute__((noinline,noclone,optimize("no-if-conversion","no-if-conversion2")))
int ext_gyro_sample(u32 clk)
{
    ext_gyro_t *s=&g_ext_gyro;
    volatile const u8 *cursor=(volatile const u8*)0x05fa2e5du;
    u8 cur=*cursor;
    if(cur>=30u)return ext_gyro_invalid();
    u32 manual=0,fl=ae_focal(&manual);
    if(!fl)return ext_gyro_invalid();
    if(fl<8u)fl=8u;
    if(fl>1200u)fl=1200u;
    if(s->focal!=fl||s->manual!=manual)s->valid=0;
    if(cur==s->cursor){
        if(s->last_clk-clk>168750u)return ext_gyro_invalid();
        return s->valid;
    }
    const volatile i16 *src=(const volatile i16*)0x05fa2e60u+19u*(cur?cur-1u:29u);
    i16 r[19];
    for(u32 i=0;i<19u;i++) r[i]=src[i];
    if(*cursor!=cur || !((u16)r[12]|(u16)r[13]|(u16)r[14]))return ext_gyro_invalid();
    s->manual=manual;
    s->focal=fl;
    u32 v[4];
    for(u32 i=0;i<4;i++){
        /* Divide before factor 16 without overflow for arbitrary signed 16-bit samples. */
        int x=ext_clamp_component(((int)r[i]-r[12])*(int)fl*16/70);
        int y=ext_clamp_component(((int)r[4+i]-r[13])*(int)fl*16/70);
        int z=ext_clamp_component(((int)r[8+i]-r[14])*346/70);
        v[i]=ext_sqrt((u32)(x*x)+(u32)(y*y)+(u32)(z*z));
    }
    u32 raw=(v[0]+v[1]+v[2]+v[3]+2u)/4u;
    u32 hud=ext_get(EXT_SHAKE);
    if(!s->valid||s->hud_mode!=hud){s->ema=raw;s->hud_state=shake_nominal(raw,hud);s->hud_mode=hud;}
    else if(hud==2u) s->ema=raw>s->ema?(s->ema*5u+raw*3u+4u)/8u:(s->ema*13u+raw*3u+8u)/16u;
    else s->ema=raw>s->ema?(s->ema*3u+raw+2u)/4u:(s->ema*7u+raw+4u)/8u;
    s->cursor=cur;s->last_clk=clk;s->valid=1;
    return 1;
}
static int ext_recording(void)
{
    return gx9_st_recording() || *(volatile const u8*)0x061381b6u ||
        *(volatile const u8*)0x05ec984au || *(volatile const u8*)0x06352de0u;
}
static int ext_hud_env(void)
{
    return !g_ldr.disabled_session && !g_ldr.open && !g_ctrl.active && !g_drag.active &&
        !g_hud_native_modal && !g_hud_qmenu_req && gx9_st_plain_liveview() && !ext_recording();
}
/* Observer only: never alters, copies, delays, or masks the key record. */
static __attribute__((noinline,noclone,optimize("no-if-conversion","no-if-conversion2")))
void ext_hud_observe(u32 raw)
{
    ext_gyro_t *s=&g_ext_gyro;
    u32 hud=ext_get(EXT_SHAKE);
    int half=(raw&1u)!=0,full=(raw&2u)!=0;
    if(!half&&!full){ext_key_reset();s->blocked=0;return;}
    if(!hud||s->blocked||!ext_hud_env()||
       *(volatile const u32*)0x05eca9f4u!=0x7f020020u){ext_key_reset();return;}
    u32 clk=*(volatile const u32*)0x7f020024u;
    /* Preserve prior HUD-only sampling convention: stop after first full
       press poll, hide while full, resume sampling on half-only. */
    int valid=(!s->full_seen||!full)&&ext_gyro_sample(clk);
    s->full_seen=(u8)full;
    g_ext_shake_display=(valid&&half&&!full)?
        (shake_pack(s->ema,hud,&s->hud_state)|(s->manual?SHAKE_MANUAL:0u)):0u;
}
void gx9_ext_key_pack(u32 *out,u32 *raw,u32 fast)
{
    typedef void (*pack_fn)(u32*,u32*,u32);
    pack_fn pack=(pack_fn)0x041b5151u;
    if((u32)raw==0x062191a8u&&(u32)out==0x062191f8u&&ext_get(EXT_SHAKE)){
        if(ext_reset_request){ext_reset_request=0;ext_key_reset();}
        ext_hud_observe(*(volatile const u32*)raw);
    }else g_ext_shake_display=0;
    /* Exactly one stock call, with all original arguments. */
    pack(out,raw,fast);
}
static int ext_other_post_active(void)
{
    return g_wm.enabled || gx9_fx.value[FX_HDF] || g_tex.vignette || g_tex.cool_edge;
}
/* Descriptor path: original builder first, no Creative Control or competing kind=2.
 * Native has separate level setting; software grain mode remains intact.
 */
static u32 ext_native_grain(u8 *desc)
{
    typedef u32 (*prep_fn)(u8*);
    u32 ret=((prep_fn)0x041d4d53u)(desc);
    u32 a=(u32)desc, level=g_ext_native_level;
    /* Dynamic = High base, qfpr standard ISO attenuation, never changes global tables.
       qfpr uses current ISO (not yet proven to be per-shot during burst on xwx). */
    if(!ext_grain_ready || !ext_get(EXT_NATIVE) || level<1u || level>4u || !g_ldr.lut_enabled ||
       g_ldr.disabled_session || ext_other_post_active() || ext_recording() ||
       a<0x05000000u || a>0x1dffffffu-0x72cu || (a&3u) ||
       *(volatile const u8*)GX9_ST_S2_QUAL==3u) return ret;
    if(level==4u){
        u32 iso=*(volatile const u32*)0x06138210u;
        if(iso<100u||iso>25600u)level=1u; /* conservative invalid-ISO fallback */
        else level=iso>=6400u?0u:iso>=3200u?1u:iso>=1600u?2u:3u;
        if(!level)return ret;
    }
    volatile u32 *d=(volatile u32*)desc;
    u32 cc=d[0x6d0/4]|d[0x6dc/4]|d[0x6e4/4]|d[0x6f8/4]|d[0x70c/4]|d[0x714/4];
    if(cc || d[0x71c/4]>1u) return ret;
    d[0x720/4]=level;d[0x724/4]=0;d[0x728/4]=0;
    __asm__ volatile("dmb sy" ::: "memory");
    d[0x71c/4]=1;
    return ret;
}
/* Stock Q-table routine consumes 64-byte tables synchronously as halfwords
 * into encoder MMIO; private per-call scratch avoids shared-buffer races. */
static void ext_jpeg_qtbl(u32 *desc)
{
    typedef void (*qt_fn)(u32*);
    qt_fn orig=(qt_fn)0x04095ecdu;
    u32 mode=ext_get(EXT_JPEG), a=(u32)desc;
    if(!ext_jpeg_ready || mode!=2u || g_ldr.disabled_session){goto pass;}
    if(ext_recording() || *(volatile const u8*)GX9_ST_S2_QUAL==3u){goto pass;}
    if(a<0x05000000u || a>0x1dffffffu-24u || a&3u){goto pass;}
    u32 loc[6]; for(u32 i=0;i<6;i++) loc[i]=((volatile u32*)desc)[i];
    /* OEM mode 3 takes the same three-table path as mode 0 (mode 1 alone has a fourth table). */
    if(loc[0]>1u || (loc[1]>1u && loc[1]!=3u)){goto pass;}
    u32 base=loc[0]?0x7c074000u:0x7c064000u;
    u32 w=*(volatile const u16*)(base+0x34u), h=*(volatile const u16*)(base+0x36u);
    if(w<1600u || h<1200u || w>6000u || h>6000u){goto pass;}
    u32 def=loc[1]==1u?0x04334c98u:0x04334d98u;
    u16 qt[3][32];u8 *dst=(u8*)qt;
    for(u32 t=0;t<3;t++){
        u32 p=loc[t+2];
        if(!p) p=def+t*64u;
        if((p&1u) || p<0x03e80000u || p>0x0fffffffu-64u){goto pass;}
        const volatile u8 *src=(const volatile u8*)p;
        for(u32 i=0;i<64u;i++){
            u32 v=src[i];
            v=(v*25u+50u)/100u;
            dst[t*64u+i]=(u8)(v?v:1u);
        }
        loc[t+2]=(u32)&qt[t][0];
    }
    orig(loc);return;
pass:
    orig(desc);
}
/* Only the eight exact stock encoder-table records; no class/level changes. */
static const u32 ext_br_sites[8]={
 0x0435f620u,0x0435f694u,0x0435f7f0u,0x0435f864u,0x0435faa8u,0x0435fcecu,
 0x043601e8u,0x0436025cu
};
static const u32 ext_peaks[6]={100000000u,125000000u,150000000u,200000000u,28000000u,42000000u};
static const u32 ext_targets[6]={96000000u,120000000u,144000000u,192000000u,27000000u,40320000u};
static int ext_br_idle(void)
{
    return !ext_recording() && gx9_st_plain_liveview() &&
        !(*(volatile const u32*)0x062191a8u & 3u);
}
static int ext_br_group(u32 group,u32 want)
{
    if(group>1u || (!group && want)) return 0;
    u32 start=group?6u:0u, end=group?8u:6u, offset=group?4u:0u;
    u32 old=ext_br_owned[group]; /* r6: pause all 4K increases */
    if(want>(group?1u:3u)||old>(group?1u:3u)) return 0;
    if(!want && !old) return 1;
    if(old && ext_br_cookie!=0x42523132u)return 0;
    /* Check every record before any store. Only uniform stock or our previous
       mode accepted. Mixed/foreign group is never repaired blindly. */
    u32 observed=99;
    for(u32 i=start;i<end;i++){
        volatile const u32 *p=(volatile const u32*)ext_br_sites[i];
        u32 peak=p[5], target=p[17], cls=p[19], v;
        if(cls!=(group?1u:2u)) return 0;
        if(peak==ext_peaks[offset] && target==ext_targets[offset]) v=0;
        else if(old && peak==ext_peaks[offset+old] && target==ext_targets[offset+old]) v=old;
        else return 0;
        if(observed==99) observed=v;
        if(observed!=v) return 0;
    }
    if(observed!=want){
        if(!ext_br_idle())return 0;
        /* All sites aligned. Existing xwx cache-sync helper; no encoder class change. */
        for(u32 i=start;i<end;i++){
            patch_u32(ext_br_sites[i]+0x14u,ext_peaks[offset+want]);
            patch_u32(ext_br_sites[i]+0x44u,ext_targets[offset+want]);
        }
    }
    ext_br_cookie=0x42523132u;
    ext_br_owned[group]=want;
    return 1;
}
#define EXT_GRAIN_SITE 0x041d443au
#define EXT_GRAIN_ORIG 0xfc8af000u
#define EXT_JPEG_SITE  0x0408c344u
#define EXT_JPEG_ORIG  0xfdc2f009u
/* Linked functions are direct Thumb BL targets; never use qfpr's 0x04760200 veneers. */
static void ext_heal(void)
{
    if((g_ae_min||g_ae_iso)&&ext_br_idle())ae_heal();
    if(!(g_ext_modes & 0x3f0u) && !ext_br_owned[0] && !ext_br_owned[1])return;
    if(g_ldr.disabled_session || !ext_br_idle())return;
    if(ext_get(EXT_NATIVE))
        ext_grain_ready=gx9_ensure_hook(EXT_GRAIN_SITE,EXT_GRAIN_ORIG,(void(*)(void))ext_native_grain);
    if(ext_get(EXT_JPEG)==2u)
        ext_jpeg_ready=gx9_ensure_hook(EXT_JPEG_SITE,EXT_JPEG_ORIG,(void(*)(void))ext_jpeg_qtbl);
    else { ext_jpeg_ready=0; g_ext_modes &= ~(3u << EXT_JPEG); }
    /* Previous owned table drives restoration on mode=0. */
    u32 fail=0;
    if(ext_br_owned[0]){if(!ext_br_group(0,0))fail|=1u;}
    if(!(fail&1u))g_ext_modes &= ~(3u << EXT_BR4K);
    if(ext_get(EXT_BRFHD)||ext_br_owned[1]){if(!ext_br_group(1,ext_get(EXT_BRFHD)))fail|=2u;}
    ext_br_error=fail;
}
static void ext_unpatch(void)
{
    ae_unpatch();
    ext_grain_ready=ext_jpeg_ready=0;
    gx9_unpatch_site_if_ours(EXT_GRAIN_SITE,EXT_GRAIN_ORIG,(void(*)(void))ext_native_grain);
    gx9_unpatch_site_if_ours(EXT_JPEG_SITE,EXT_JPEG_ORIG,(void(*)(void))ext_jpeg_qtbl);
}
static int ext_disable(void)
{
    if(!mf_disable())return 0;
    if(ext_br_owned[0] && !ext_br_group(0,0)) return 0;
    if(ext_br_owned[1] && !ext_br_group(1,0)) return 0;
    g_ext_modes=0;g_ext_native_level=0;g_ae_min=g_ae_iso=g_ae_is=0;ext_gyro_reset();
    ext_unpatch();return 1;
}
static void ext_step(u32 row,int step)
{
    if(row==1u||row==2u||row==8u||row==CAP_CNR_ID)return; /* Focus-only, no native reads/writes. */
    if(row==10u){mf_mode_step(step);return;}
    if(row==11u){mf_step(step);return;}
    static const u8 shifts[6]={EXT_SHAKE,0u,EXT_BR4K,EXT_BRFHD,EXT_JPEG,EXT_NATIVE};
    static const u8 counts[6]={4,1,4,2,3,2};
    if(row>=6u){if(ext_br_idle()&&(row!=9u||g_ae_min))ae_step(row,step);return;}
    if(row==2u || !step || g_ldr.disabled_session || !ext_br_idle()) return;
    u32 sh=shifts[row], count=counts[row], mask=(count==2u?1u:3u);
    int val=((int)ext_get(sh)+(step>0?1:-1)+(int)count)%(int)count;
    /* Preserve the validated mode ID 2; 1 and 3 never select Fine+. */
    if(row==4u)val=ext_get(EXT_JPEG)==2u?0:2;
    /* Applying during explicit menu edit, not mid-recording. Refuse mismatched
       preimages before advertising new bitrate or gate installation. */
    if(row==2u || row==3u){
        if(!ext_br_group(row-2u,(u32)val)){ext_br_error|=1u<<(row-2u);return;}
        ext_br_error&=~(1u<<(row-2u));
    }
    if(row==4u && val && !gx9_ensure_hook(EXT_JPEG_SITE,EXT_JPEG_ORIG,(void(*)(void))ext_jpeg_qtbl))return;
    if(row==5u && val && !gx9_ensure_hook(EXT_GRAIN_SITE,EXT_GRAIN_ORIG,(void(*)(void))ext_native_grain))return;
    if(row==4u)ext_jpeg_ready=val!=0;
    if(row==5u)ext_grain_ready=val!=0;
    g_ext_modes=(g_ext_modes&~(mask<<sh))|((u32)val<<sh);
    if(row==0u)ext_gyro_reset();
}
