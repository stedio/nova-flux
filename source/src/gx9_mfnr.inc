/* GX9 V1.5 / FLUX R11 Digital ND v0.12 on MFNR v1.5.
 * Stock M5 <=6 images. ND-only local blend/crop descriptors, no allocator, image buffer, iris or Flash writes.
 * No AE override or per-frame offset; stock alignment and ghost
 * suppression remain authoritative in NR; ND deliberately integrates motion.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#define MF_COOKIE 0x4d464e36u
#define MF_TYPE 0x700u
#define MF_SINGLE 0x100u
#define MF_LIST 0x06322530u
#define MF_INPUT 0x06351078u
#define MF_RESULT 0x06351004u
#define MF_POLICY_NR 1u
#define MF_POLICY_ND_TRIPOD 4u
#define MF_POLICY_ND_HAND 5u
#define MF_POLICY_ND_BACKGROUND 6u
#define ND_BG_VETO_SHIFT 22u
#define ND_X2_APPLIED (1u<<24)
#define ND_SELECTED (1u<<9)
#define ND_ACTIVE (1u<<10)
#define ND_ARMED (1u<<11)
#define ND_ERROR (1u<<12)
#define ND_FALLBACK (1u<<13)
#define ND_WEAK (1u<<14)
#define ND_RANGE (1u<<15)
/* High half of sample_mask reused only in ND: 5 weak pairs, 6 shifted
 * frame indices, 5 curve edits before native submit. No new BSS. */
#define ND_WEAK_SHIFT 16u
#define ND_SHIFT_SHIFT 21u
#define ND_BLEND_SHIFT 27u
#define MF_IDLE 0u
#define MF_CAPTURE 1u
#define MF_MERGE 2u
#define MF_DRAIN 3u
#define MF_ALT_SEEN 256u
typedef struct { u32 policy, frames, phase, seq, start, last; u32 mode, flags, selector_n, track_n, sample_mask;
    u32 tv[6], av[6], sv[6]; } mf_group_t;
static volatile mf_group_t g_mf;
static volatile u32 g_mf_ready, g_mf_cookie, g_mf_sequence;
extern volatile u32 g_mf_ready_ui;
volatile u32 g_mf_ready_ui;
#ifdef MF_HOST_TEST
#define mf_addr mf_mock_addr
#define mf_byte mf_mock_byte
#define mf_half mf_mock_half
#define mf_word mf_mock_word
#define mf_type_stock mf_mock_type
#define mf_limit_stock mf_mock_limit
#define mf_motion_stock mf_mock_motion
#define mf_select_stock mf_mock_select
#define mf_merge_stock mf_mock_merge
#define mf_weight_stock mf_mock_weight
#define mf_submit_stock mf_mock_submit
#else
static inline u32 mf_addr(const void *p){return (u32)(__UINTPTR_TYPE__)p;}
static inline u32 mf_byte(u32 a){return *(const volatile u8*)a;}
static inline u32 mf_half(u32 a){return *(const volatile u16*)a;}
static inline u32 mf_word(u32 a){return *(const volatile u32*)a;}
static inline u32 mf_type_stock(void){return ((u32(*)(void))0x04238ebfu)();}
static inline u32 mf_limit_stock(u32 t){return ((u32(*)(u32))0x041921bfu)(t);}
static inline u32 mf_motion_stock(void){return ((u32(*)(void))0x03ff547bu)();}
static inline u32 mf_select_stock(u8 *p,void *r){return ((u32(*)(u8*,void*))0x041c6bf9u)(p,r);}
static inline u32 mf_merge_stock(u32 *l,u8 *p,u32 *r){return ((u32(*)(u32*,u8*,u32*))0x041e8995u)(l,p,r);}
static inline u32 mf_weight_stock(const u8 *p,void *q,void *c){return ((u32(*)(const u8*,void*,void*))0x040eb177u)(p,q,c);}
static inline u32 mf_submit_stock(u32 *j,void *q,void *c){return ((u32(*)(u32*,void*,void*))0x040eeb51u)(j,q,c);}
#endif
static inline int mf_hand_policy(u32 p){return p==MF_POLICY_ND_HAND||p==MF_POLICY_ND_BACKGROUND;}
static inline int mf_is_nd(void){return g_mf.policy==MF_POLICY_ND_TRIPOD||mf_hand_policy(g_mf.policy); }
static inline u32 mf_policy(void){u32 x=ext_get(EXT_DND);return x==0u?MF_POLICY_NR:x==1u?MF_POLICY_ND_TRIPOD:x==2u?MF_POLICY_ND_HAND:x==3u?MF_POLICY_ND_BACKGROUND:0u;}
/* Physical count latched once: HAND 3/5/6 -> effective 2/4/5.
 * NR/TRIPOD 2/4/6 unchanged; no seventh tracker/image slot. */
static inline u32 mf_frames(void){
    u32 n=g_mf.frames;
    if(mf_hand_policy(g_mf.policy))return n==3u||n==5u||n==6u?n:0u;
    return (g_mf.policy==MF_POLICY_NR||g_mf.policy==MF_POLICY_ND_TRIPOD)&&(n==2u||n==4u||n==6u)?n:0u;
}
static inline u32 mf_first_keep(void){return mf_hand_policy(g_mf.policy)?1u:0u;}
/* Spare sample_mask bits 6,7,14 hold the merge-local adaptive count.
 * Bits 0..5/8..13 remain sample/unstable, upper half remains ND telemetry.
 * Zero means the original requested count; capture and stock scopes unchanged. */
static inline u32 mf_effective(void){
    u32 n=mf_frames();
    if(mf_hand_policy(g_mf.policy)&&(g_mf.flags&ND_ACTIVE)){
        u32 k=((g_mf.sample_mask>>6)&3u)|((g_mf.sample_mask>>12)&4u);
        if(k&&k<n)return k;
    }
    return n?n-mf_first_keep():0u;
}
static inline u32 mf_requested(void){
    u32 n=2u*ext_get(EXT_MFNR);
    return mf_hand_policy(mf_policy())&&n&&n<6u?n+1u:n;
}
static inline u32 mf_slots(void){
    u32 mask=0;for(u32 i=0;i<6u;i++)if(mf_word(0x061e53dcu+i*4u))mask|=1u<<i;
    return mask;
}
/* Initializer can run after normal shutter pending is set. Only require
 * the M5 fusion resources themselves free for a new group. The stronger
 * all-idle proof remains mandatory for installing/uninstalling/healing. */
static inline int mf_fusion_idle(void){
    return !mf_word(0x05ecdf8cu)&&!mf_word(MF_LIST)&&mf_word(0x05eca7f8u)==6u&&!mf_slots();
}
static inline int mf_native_idle(void){return !mf_word(0x05ec985cu)&&mf_fusion_idle();}
static inline int mf_fs_busy(void){
    return g_mf.phase!=MF_IDLE||(mf_requested()&&(mf_word(0x05ec985cu)||mf_word(0x05ecdf8cu)||mf_word(MF_LIST)));
}
static inline int mf_scope(void){return mf_frames()&&g_mf.phase!=MF_IDLE&&!(g_mf.flags&MF_ALT_SEEN)&&
    mf_word(0x05ec75d0u)==MF_TYPE&&mf_word(0x06144438u)==MF_TYPE&&mf_byte(GX9_ST_S2_MODE)==g_mf.mode;}
static inline int mf_io_busy(void){return g_mf.phase!=MF_IDLE;}
static inline int mf_photo_mode(u32 m){return ext_mfnr_mode(m);}
/* Flags/reasons only, no pointers in telemetry. */
enum { MF_CLAMP_LAST=1u, MF_FALLBACK=2u, MF_SHORT=4u, MF_EXCESS=8u, MF_SELECTOR_ODD=16u, MF_CANCEL=32u, MF_EXPOSURE_CHANGE=64u, MF_PARTIAL_HOOK=128u };
static inline void mf_ready(u32 n){g_mf_ready=n;g_mf_ready_ui=n;}
static inline int mf_hook_live(void);
/* Kind 4: admission audit; no raw pointers, never any filesystem I/O here.
 * Separate throttles for primary/alternate/install/setting. A repeated
 * decision is limited to one every 2s; different outcomes remain observable. */
enum { MF_D_PRIMARY=0, MF_D_ALT=1, MF_D_INSTALL=2, MF_D_SETTING=3 };
enum { MR_MODE=1u, MR_TYPE=2u, MR_OFF=4u, MR_NOT_READY=8u, MR_DISABLED=16u,
       MR_BUSY=32u, MR_DRIVE=64u, MR_QUALITY=128u, MR_MEXP=256u,
       MR_VIDEO=512u, MR_UI=1024u, MR_CARD=2048u, MR_FLASH=4096u,
       MR_OEM=8192u, MR_FUSION=16384u, MR_HOOK=32768u, MR_VERSION=65536u,
       MR_LIVE=131072u, MR_KEYS=262144u, MR_PENDING=524288u, MR_SHUTTER=1048576u };
/* v0.3 camera logs seq 3/5/6/8/9/10/11/16: stock 0x100,
 * hardware flash byte FE, user/effective mode 0/0, remap 5,
 * mirror zero for BOTH electronic and mechanical shutter.
 * 0x041faf6a/6e writes explicit AE request+2; native chooser
 * 0x04000632 returns 1 for request 1, 2 for request 2, and
 * the native AE worker stores actual selection at 0x05f800cc.
 * The two live fields tracked actual shutter type in camera.
 * GX9 stock ESHTR does not support flash (OEM manual pp201,328).
 * Never force ESHTR or disable a native flash veto. Require coherent
 * AUTO/OFF stored flash choices (0/1 or 6), refuse explicit forced
 * flash modes 2..5 and unknown/inconsistent choices even in ESHTR.
 * Raw hardware byte and stale UI mirror remain diagnostic only;
 * no particular raw byte is a magic no-flash value. */
#define MF_AE_SHUTTER_REQUEST 0x05f6288au
#define MF_AE_SHUTTER_CHOSEN  0x05f800ccu
#define MF_AE_SHUTTER_MIRROR  0x06127298u
#define MF_DIAG_V12 0x434e464du
/* Existing AE records retain v1.2 ABI. New kinds 8/9 use their own marker. */
#define MF_MERGE_DIAG_V13 0x444e464du
#define MF_SHUTTER_BAD_SHIFT 16u
#define MF_WEIGHT_COUNT_SHIFT 22u
#define MF_WEIGHT_ODD (1u<<25)
#define MF_WEIGHT_FAILURE (1u<<26)
#define MF_NEXT_MASK_SHIFT 27u
#define MF_CHOOSER_RESULT 0x05ec2b00u
#define MF_LIVE_ISO 0x05f800b0u
#define MF_UNSTABLE_SHIFT 8u
/* Native AE calculation observations, NOT sensor-latched values.
 * 0400152A..3A: Tv(+92) + Av(+9A) - Sv-like(+EE).
 * 04001348..66 -> 040010C4: 1e6 / 2^(Tv/256), split into a
 * period quotient (+A4, high bit is a flag) and residual (+118).
 * 040D6364/6C also write the legacy Sv field (+C0) and companion
 * (+C8) on a separate native path; do not equate either to analog gain.
 * 040022AE loads AE base; 04002354 adds 0x84; 04002422/26
 * stores converted Tv at base+0x148 (AE, not a sensor ack).
 * All reads are fixed, aligned, bounded ordinary RAM. */
#define MF_SOLVER_TV       0x05f7db22u
#define MF_SOLVER_AV       0x05f7db2au
#define MF_SOLVER_SV       0x05f7db7eu
#define MF_TIMING_QUOTIENT 0x05f7db34u
#define MF_TIMING_RESIDUAL 0x05f7dba8u
#define MF_SV_COMPANION    0x05f7db58u
#define MF_CONVERTED_TV    0x05f7dbd8u
/* The settings/phase inputs of the separate legacy-Sv writer.
 * 040D621E..24/6268 and 041975EC..1A, 040D637C: follow the
 * exact original literals, not inferred pointers. */
#define MF_SV_WRITER_MODE  0x06350c6cu
#define MF_SV_WRITER_ARG   0x06350c70u
#define MF_SV_WRITER_SEL   0x06350c61u
#define MF_SV_WRITER_PHASE 0x05ec2a54u
typedef struct { u32 hw, modes, request, chosen, mirror; } mf_admit_state_t;
static inline void mf_admit_sample(mf_admit_state_t *a)
{
    a->hw=mf_byte(GX9_HW_FLASH_STAT);
    a->modes=mf_byte(GX9_U_FLASH)|(mf_byte(GX9_ST_S_FLASH)<<8)|
             (mf_byte(GX9_ST_FLASH_REMAP)<<16);
    a->request=mf_byte(MF_AE_SHUTTER_REQUEST);
    a->chosen=mf_word(MF_AE_SHUTTER_CHOSEN);
    a->mirror=mf_half(MF_AE_SHUTTER_MIRROR);
}
static inline u32 mf_admit_reasons(const mf_admit_state_t *a)
{
    const u32 user=a->modes&255u, effective=(a->modes>>8)&255u;
    const u32 expected=(a->modes>>16)&&user<6u?(user&1u):user;
    u32 r=0;
    /* AUTO/OFF is only a stored menu choice, not evidence of physical
     * flash state. The independent stock explicit-ESHTR guard is mandatory.
     * Keep a conservative refusal for forced-on/slow-sync, mismatches and
     * unknown modes. Do not waive this for raw FE or a closed flash claim. */
    if(user>6u||effective>6u||effective!=expected||
       (user>=2u&&user<=5u)||(effective>=2u&&effective<=5u))r|=MR_FLASH;
    if(a->request!=1u||a->chosen!=1u)r|=MR_SHUTTER;
    return r;
}
#define MF_SAMPLE_MASK 63u
static inline void mf_clear(void){
    /* Clear payload before publishing IDLE; a new primary cannot race
       with the final scalar resets. Only called after native quiet. */
    g_mf.frames=0u;g_mf.policy=0u;
    __atomic_store_n(&g_mf.phase,MF_IDLE,__ATOMIC_RELEASE);
}
static __attribute__((noinline)) void mf_begin(u32 n,u32 mode,u32 policy)
{
    g_mf.policy=policy;g_mf.frames=n;g_mf.mode=mode;g_mf.flags=0;
    g_mf.seq=++g_mf_sequence;g_mf.start=g_mf.last=sys_ticks();g_mf.sample_mask=0;
    g_mf.selector_n=g_mf.track_n=0;
    for(u32 i=0;i<6u;i++)g_mf.tv[i]=g_mf.av[i]=g_mf.sv[i]=0xffffffffu;
    __atomic_store_n(&g_mf.phase,MF_CAPTURE,__ATOMIC_RELEASE);
}
/* PASM still preparer: preserve stock's native classification
 * and its possible 0x101 conversion. Do not demand pre-shutter idle at
 * the native preparation call itself: ordinary pending work may exist.
 * Repeated preparation of an owned, in-flight group is idempotent. */
static __attribute__((noinline)) u32 mf_primary_type(void)
{
    u32 stock=mf_type_stock(),n=mf_requested(),m=mf_byte(GX9_ST_S2_MODE);
    if(!n)return stock;
    u32 r=0,phase=g_mf.phase,policy=mf_policy();
    if(stock!=MF_SINGLE)r|=MR_TYPE;
    if(!mf_photo_mode(m)||!policy||(policy!=MF_POLICY_NR&&m!=0x10u))r|=MR_MODE;
    if(n>6u||!g_mf_ready)r|=MR_NOT_READY;
    if(g_ldr.disabled_session)r|=MR_DISABLED;
    if(mf_byte(0x0613811eu))r|=MR_DRIVE;
    if(mf_byte(GX9_ST_S2_QUAL)>1u)r|=MR_QUALITY;
    if(mf_byte(0x06138220u))r|=MR_MEXP;
    if(ext_recording())r|=MR_VIDEO;
    if(g_ldr.open||g_hud_native_modal||g_hud_qmenu_req||g_ctrl.active||g_drag.active)r|=MR_UI;
    if(!mf_byte(GX9_ST_CARD_STATE_RAW)||gx9_st_card_protected())r|=MR_CARD;
    mf_admit_state_t a;mf_admit_sample(&a);r|=mf_admit_reasons(&a);
    if(mf_byte(0x05ec6952u)&&(mf_half(0x0613b598u)&0x100u))r|=MR_OEM;
    /* Do not take over a foreign live fusion job. Allow <=2 already
       queued native shutter requests (observed on stock M5), with all
       fusion descriptors free, not a second or foreign M5 job. */
    if(phase==MF_IDLE){
        if(!mf_fusion_idle())r|=MR_FUSION;
        if(mf_word(0x05ec985cu)>2u)r|=MR_PENDING;
    }else if(phase!=MF_CAPTURE||mf_frames()!=n||g_mf.mode!=m||g_mf.policy!=policy||
             (g_mf.flags&MF_ALT_SEEN)||!mf_scope())r|=MR_BUSY;
    if(!r&&!mf_hook_live()){mf_ready(0);r|=MR_HOOK;}
    /* Re-sample immediately before redirect, after the other eligibility
     * checks. Reject changed/ambiguous state; never force a setting. */
    if(!r){
        mf_admit_state_t b;mf_admit_sample(&b);
        r|=mf_admit_reasons(&b);
        if(a.hw!=b.hw||a.modes!=b.modes)r|=MR_FLASH;
        if(a.request!=b.request||a.chosen!=b.chosen)r|=MR_SHUTTER;
        a=b;
        if(policy!=mf_policy()||n!=mf_requested()||m!=mf_byte(GX9_ST_S2_MODE)||phase!=g_mf.phase)r|=MR_BUSY;
    }
    if(r){return stock;}
    if(phase==MF_IDLE)mf_begin(n,m,policy);

    return MF_TYPE;
}
/* Alternate preparer can explicitly demote certain native bursts. As in
 * QFPR, never upgrade this entry. Trace the stock result and disarm the
 * custom scope if it replaces an owned group, without clearing busy state. */
static __attribute__((noinline)) u32 mf_alternate_type(void)
{
    u32 stock=mf_type_stock();
    if(g_mf.phase==MF_CAPTURE&&stock!=MF_TYPE){
        g_mf.flags|=MF_ALT_SEEN;g_mf.last=sys_ticks();
    }

    return stock;
}
static __attribute__((noinline)) u32 mf_limit(u32 t)
{
    u32 stock=mf_limit_stock(t),n=mf_frames();
    if(t==MF_TYPE&&stock==6u&&mf_scope()&&g_mf.phase==MF_CAPTURE&&n){
        /* One sample per completed physical index, duplicate comparison
         * calls don't replace the first observation. */
        u32 i=mf_byte(0x05ec984cu);
        if(i>=1u&&i<=6u&&!(g_mf.sample_mask&(1u<<(i-1u)))){
            u32 j=i-1u;
            /* Read-only observations at completed-index limit check.
             * Preserve the low 16-bit APEX values. Reuse high bits for
             * cached request, AE selected, final chooser return and ISO
             * table result. These are NOT latched sensor metadata. */
            u32 rq=mf_byte(MF_AE_SHUTTER_REQUEST),ch=mf_word(MF_AE_SHUTTER_CHOSEN);
            u32 choice=mf_word(MF_CHOOSER_RESULT),iso=mf_word(MF_LIVE_ISO);
            u32 tv=mf_half(0x05f7db24u),av=mf_half(0x05f7db2cu),sv=mf_half(0x05f7db50u);
            /* Two sequential observations detect changes during this read;
             * not an atomic latch and not a sensor command. Also require
             * the same completed index before publishing the sample. */
            u32 stable=tv==mf_half(0x05f7db24u)&&av==mf_half(0x05f7db2cu)&&sv==mf_half(0x05f7db50u)&&
                iso==mf_word(MF_LIVE_ISO)&&choice==mf_word(MF_CHOOSER_RESULT)&&
                ch==mf_word(MF_AE_SHUTTER_CHOSEN)&&rq==mf_byte(MF_AE_SHUTTER_REQUEST)&&
                i==mf_byte(0x05ec984cu);
            g_mf.tv[j]=tv|(rq<<16)|((ch<=255u?ch:255u)<<24);
            g_mf.av[j]=av|((choice<=255u?choice:255u)<<16);
            g_mf.sv[j]=sv|((iso<=65535u?iso:65535u)<<16);
            if(!stable)g_mf.sample_mask|=1u<<(MF_UNSTABLE_SHIFT+j);
            u32 previous=j&&((g_mf.sample_mask>>(j-1u))&1u)&&
                !((g_mf.flags>>(MF_SHUTTER_BAD_SHIFT+j-1u))&1u);
            if(!stable||ch!=1u||choice!=1u||(rq!=1u&&!(rq==3u&&previous)))
                g_mf.flags|=1u<<(MF_SHUTTER_BAD_SHIFT+j);
            g_mf.sample_mask|=1u<<j;

        }
        g_mf.last=sys_ticks();
        return n;
    }
    return stock;
}
/* 041905F6 executes after 04238332 (next native preparation).
 * Distinguish it from the first check, never relabel it as captured exposure.
 * No extra static storage. No native state writes. */
static __attribute__((noinline)) u32 mf_limit_next(u32 t)
{
    u32 stock=mf_limit_stock(t),n=mf_frames();
    if(t==MF_TYPE&&stock==6u&&mf_scope()&&g_mf.phase==MF_CAPTURE&&n){
        u32 i=mf_byte(0x05ec984cu);
        if(i>=1u&&i<n&&(g_mf.sample_mask&(1u<<(i-1u)))){
            u32 j=i-1u,rq=mf_byte(MF_AE_SHUTTER_REQUEST),ch=mf_word(MF_AE_SHUTTER_CHOSEN);
            g_mf.av[j]=(g_mf.av[j]&0x00ffffffu)|((rq<15u?rq:15u)<<24)|((ch<15u?ch:15u)<<28);
            g_mf.flags|=1u<<(MF_NEXT_MASK_SHIFT+j);
        }
        g_mf.last=sys_ticks();return n;
    }
    return stock;
}
/* Original 040EB176 owns six transient job tuples. The only modified
 * data are the first eight u32 points of its freshly built 0x84-byte
 * parameter block. The pointer is armed exclusively around the exact M5
 * weight call, then immediately retired. No sensor/lens/IPC protocol change. */
static __attribute__((noinline)) u32 mf_nd_submit(u32 *job,void *q,void *c)
{
    u32 slot=mf_addr(job)-0x061e5274u, a=g_mf.last, stage=(g_mf.flags>>MF_WEIGHT_COUNT_SHIFT)&7u;
    if(g_mf.phase==MF_MERGE&&mf_is_nd()&&mf_scope()&&g_mf.mode==0x10u&&
       (g_mf.flags&(ND_ACTIVE|ND_ARMED|ND_ERROR))==(ND_ACTIVE|ND_ARMED)&&
       slot<72u&&slot%12u==0u&&mf_addr(q)==0x061e52bcu+(slot/12u)*32u&&
       mf_addr(c)==0x061e537cu+(slot/12u)*8u&&a>=0x03e80000u&&a<=0x1dffffffu-0x134u&&
       !(a&3u)&&job[2]==a&&job[1]==a+0xd0u){
        volatile u32 *p=(volatile u32 *)(__UINTPTR_TYPE__)a;
        int valid=stage>=1u&&stage<mf_effective()&&p[9]==256u&&p[10]==256u-256u/(stage+1u)&&
            p[11]==4u&&p[31]==0u&&p[32]==1u;
        for(u32 j=0;j<18u;j++)if(p[12u+j]!=(j<8u?j*32u:256u))valid=0;
        g_mf.flags&=~ND_ARMED;
        if(valid&&mf_hook_live()){
            for(u32 j=0;j<8u;j++)p[12u+j]=256u;
            g_mf.sample_mask|=1u<<(ND_BLEND_SHIFT+stage-1u);
        }else g_mf.flags|=ND_ERROR;
    }
    return mf_submit_stock(job,q,c);
}
/* 041E8E10 passes a task-local stack descriptor at sp+0x220.
 * 040EB1D0 reads its +0x44 u16; 040EB250 builds the native curve.
 * Observe source weight, preserving stock submission. ND alone may arm
 * the descriptor-local curve edit at its original submit call.
 * Store up to five Q8 observations in unused high bits of counts. */
static __attribute__((noinline)) u32 mf_weight(const u8 *p,void *q,void *c)
{
    u32 a=mf_addr(p),observed=0,rc;
    u32 slot=(g_mf.flags>>MF_WEIGHT_COUNT_SHIFT)&7u;
    if(g_mf.phase==MF_MERGE&&mf_scope()&&a>=0x03e80000u&&a<=0x1dffffffu-0x46u&&!(a&3u)&&q&&c){
        u32 w=mf_half(a+0x44u);
        if(slot<5u){
            u32 v=w<=255u?w:255u;
            if(slot<3u)g_mf.selector_n|=v<<(8u+slot*8u);
            else g_mf.track_n|=v<<(16u+(slot-3u)*8u);
            g_mf.flags=(g_mf.flags&~(7u<<MF_WEIGHT_COUNT_SHIFT))|((slot+1u)<<MF_WEIGHT_COUNT_SHIFT);
            if(w!=256u-256u/(slot+2u))g_mf.flags|=MF_WEIGHT_ODD;
        }else g_mf.flags|=MF_WEIGHT_ODD;
        observed=1;
    }
    u32 saved=g_mf.last,armed=0;
    if(observed&&mf_is_nd()&&(g_mf.flags&(ND_ACTIVE|ND_ERROR))==ND_ACTIVE){
        if(slot+1u<mf_effective()&&!(g_mf.flags&MF_WEIGHT_ODD)&&
           a<=0x1dffffffu-0x26cu&&mf_word(a+8u)==a+0x124u&&mf_word(a+4u)==a+0x1f4u&&
           mf_addr(q)==a+0x248u&&mf_addr(c)==a+0x264u&&mf_hook_live()){
            g_mf.last=a+0x124u;g_mf.flags|=ND_ARMED;armed=1;
        }else g_mf.flags|=ND_ERROR;
    }
    rc=mf_weight_stock(p,q,c);
    if(armed){
        if(rc||(g_mf.flags&ND_ARMED))g_mf.flags|=ND_ERROR;
        g_mf.flags&=~ND_ARMED;g_mf.last=saved;
    }
    if(observed&&rc)g_mf.flags|=MF_WEIGHT_FAILURE;
    return rc;
}
static __attribute__((noinline)) u32 mf_motion(void)
{
    u32 stock=mf_motion_stock();if(stock)return stock;
    return mf_scope()&&g_mf.phase==MF_CAPTURE&&
        (mf_word(0x05ec985cu)||mf_word(0x05ecdf8cu));
}
/* Selector output is a fixed 0x72-byte native result, copied by the
 * original caller into its later 0x68-byte merge params. Capture only
 * non-pointer fields after successful stock selector return. Unused slots
 * can be stale; do not treat them as observations of captured frames.
 * Original caller may subsequently substitute a stock debug interval. */
static void mf_bg_sample(u32 slot,u32 n);
static u32 mf_bg_decide(u32 n,u32 hash,u32 early,u32 trusted,u32 recovered,volatile int shifts[6][2]);
/* Original 041BB37C invokes 041F01CC with caller-stack 384 bytes
 * (12 regions x 32). 041BB3A0..3D8 copies exactly halfwords 4,5,8..14
 * into the compact table, slot 1..5. Slot 0 establishes the reference.
 * Observe successful callbacks before compacting; never alter return,
 * buffer, counter, capture count or protocol. Reuse the two existing
 * count/weight words before selector; no new static state. */
#define ND_HASH_INIT 2166136261u
#define ND_EARLY_PROOF (1u<<24)
/* Early provenance reasons (stored only in unused count/weight high bits). */
enum {NDE_NONE,NDE_PROVED,NDE_SEQUENCE,NDE_CALLBACK,NDE_INCOMPLETE,NDE_COMPACT,NDE_SELECTOR_DRIFT,NDE_REPEAT};
static inline u32 mf_nd_hash_step(u32 h,u32 v){return (h^v)*16777619u;}
#ifdef MF_HOST_TEST
#define mf_tracker_stock mf_mock_tracker
#else
static inline u32 mf_tracker_stock(const u16 *raw,u32 count){return ((u32(*)(const u16*,u32))0x041f01cdu)(raw,count);}
#endif
static __attribute__((noinline)) u32 mf_tracker(const u16 *raw,u32 count)
{
    u32 seq=g_mf.seq,start=g_mf.start,phase=g_mf.phase;
    u32 rc=mf_tracker_stock(raw,count);
    if(phase!=MF_CAPTURE||g_mf.seq!=seq||g_mf.start!=start||!mf_hand_policy(g_mf.policy)||g_mf.phase!=MF_CAPTURE||
       (g_mf.flags&ND_SELECTED)||!mf_scope())return rc;
    u32 n=mf_frames(),slot=mf_half(0x05ecdf88u),seen=g_mf.track_n;
    if(seen&0x80000000u)return rc;
    if(slot>=n&&seen==n)return rc; /* stock trailing drain */
    if(slot!=seen||slot>=n||count!=12u||!mf_word(0x05ecdf8cu)||!raw||
       ((u32)(__UINTPTR_TYPE__)raw&1u)||(!rc&&slot)){
        g_mf.track_n=seen|0x80000000u|((!rc&&slot?NDE_CALLBACK:NDE_SEQUENCE)<<8);return rc;
    }
    if(g_mf.policy==MF_POLICY_ND_BACKGROUND)mf_bg_sample(slot,n);
    u32 h=slot?g_mf.selector_n:ND_HASH_INIT;
    if(slot)for(u32 j=0;j<12u;j++){
        const volatile u16 *r=raw+j*16u;
        h=mf_nd_hash_step(h,r[4]);h=mf_nd_hash_step(h,r[5]);
        for(u32 k=8;k<15u;k++)h=mf_nd_hash_step(h,r[k]);
    }
    if(g_mf.seq==seq&&g_mf.start==start&&g_mf.phase==MF_CAPTURE&&
       g_mf.track_n==seen&&!(g_mf.flags&ND_SELECTED)){
        g_mf.selector_n=h;g_mf.track_n=seen+1u;
    }
    return rc;
}
static u32 mf_nd_compact_hash(u32 n)
{
    u32 h=ND_HASH_INIT;
    for(u32 i=16u;i<16u+216u*(n-1u);i+=2u)h=mf_nd_hash_step(h,mf_half(MF_INPUT+i));
    return h;
}
static u32 mf_nd_input_hash(u32 n)
{
    u32 h=ND_HASH_INIT;
    for(u32 i=0;i<16u+216u*(n-1u);i+=2u)h=mf_nd_hash_step(h,mf_half(MF_INPUT+i));
    return h;
}
static __attribute__((noinline)) u32 mf_select(u8 *p,void *r)
{
    u32 n=mf_frames(),seq=g_mf.seq,start=g_mf.start,observe=0,bound_used=0,early=0,prehash=0,early_reason=NDE_NONE;
    if(mf_scope()&&g_mf.phase==MF_CAPTURE&&n&&
       mf_addr(p)==MF_INPUT&&mf_addr(r)==MF_RESULT){
        /* The caller initializes byte 14 to six and byte 15 to zero.
         * Use actual available motion count when known. Never touch
         * coordinates/zoom/selection result or other scratch bytes. */
        u32 tracked=mf_half(0x05ecdf88u);
        if(mf_hand_policy(g_mf.policy)){
            u32 seen=g_mf.track_n;
            if(g_mf.flags&ND_SELECTED)early_reason=NDE_REPEAT;
            else if(seen&0x80000000u)early_reason=(seen>>8)&15u;
            else if(seen!=n||tracked!=n)early_reason=NDE_INCOMPLETE;
            else if(g_mf.selector_n!=mf_nd_compact_hash(n))early_reason=NDE_COMPACT;
            else {early=1;early_reason=NDE_PROVED;}
        }
        if(mf_is_nd())g_mf.flags&=~ND_SELECTED;
        g_mf.track_n=tracked;
        u32 bound=(tracked&&tracked<n)?tracked:n;
        if(p[14]==6u&&p[15]==0u){p[14]=(u8)bound;g_mf.selector_n=bound;observe=1;bound_used=bound;}
        else g_mf.flags|=MF_SELECTOR_ODD;
        if(observe&&early)prehash=mf_nd_input_hash(n);
        g_mf.last=sys_ticks();
    }
    u32 rc=mf_select_stock(p,r);
    if(!rc&&observe&&bound_used>=2u&&bound_used<=6u&&mf_scope()&&
       g_mf.phase==MF_CAPTURE&&g_mf.seq==seq&&g_mf.start==start&&
       p[14]==bound_used&&p[15]==0u){
        if(mf_is_nd()&&bound_used==n&&(g_mf.track_n&65535u)==n){
            g_mf.flags|=ND_SELECTED;
            if(mf_hand_policy(g_mf.policy)){
                u32 h=mf_nd_input_hash(n);
                g_mf.selector_n=bound_used|(h<<8);
                if(early&&prehash!=h){early=0;early_reason=NDE_SELECTOR_DRIFT;}
                g_mf.track_n=n|((h>>24)<<16)|(early?ND_EARLY_PROOF:0u)|(early_reason<<25);
            }
        }

    }
    return rc;
}
/* Native reducer remains the first choice. If its median fails the
 * joint vote, independently estimate a unique dominant 2D translation
 * from the same verified pre-selector vectors (not neighboring motion).
 * No X-only guesses, no empirical X multiplier, no forced alignment. */
enum { ND_R_TRIPOD=1,ND_R_NATIVE,ND_R_PARTIAL,ND_R_PROVENANCE,
       ND_R_RANGE,ND_R_NO_MARGIN,ND_R_PAIR_PARTIAL,ND_R_PAIR_FULL,
       ND_R_ADMISSION=16,ND_R_AE,ND_R_HANDLE,ND_R_GEOMETRY,ND_R_LATE };
enum { NDP_NONE,NDP_TRUSTED,NDP_NO_EARLY,NDP_NATIVE_RC,NDP_COUNT,
       NDP_RANGE,NDP_CONSENSUS,NDP_AMBIGUOUS,NDP_NATIVE,NDP_CLUSTER,NDP_UNANIMOUS,NDP_CORE_MARGIN,NDP_ISOLATED_CORE,NDP_WIDE_NATIVE_CORE };
/* Merge-local reducer scratch (native XY retained for corroboration). */
static inline int mf_nd_abs(int x){return x<0?-x:x;}
static inline u32 mf_nd_xy(int x,int y){return (u16)x|((u32)(u16)y<<16);}
static inline int mf_nd_near(int x,int y,int a,int b){return mf_nd_abs(x-a)<=96&&mf_nd_abs(y-b)<=96;}
static int mf_nd_median(short *a,u32 n)
{
    for(u32 i=1;i<n;i++){int v=a[i];u32 j=i;while(j&&a[j-1]>v){a[j]=a[j-1];j--;}a[j]=(short)v;}
    return (a[(n-1u)/2u]+a[n/2u])/2;
}
static __attribute__((noinline)) int mf_nd_pair_reduce(u32 i,int *dx,int *dy)
{
    u16 raw[116] __attribute__((aligned(4))),scratch[156] __attribute__((aligned(4)));
    u16 *v=raw,*w=scratch;
    for(u32 j=0;j<8u;j++)v[j]=mf_half(MF_INPUT+2u*j);
    for(u32 j=0;j<108u;j++)v[8u+j]=mf_half(MF_INPUT+16u+i*216u+2u*j);
    v[7]=2u;

    for(u32 j=0;j<156u;j++)scratch[j]=0;
#ifdef MF_HOST_TEST
    u32 rc=mf_mock_reduce(v,w);
#else
    u32 rc=((u32(*)(const void*,void*,void*))0x041c6683u)(raw,0,scratch);
#endif
    if(rc){return 0;}
    int x=(short)w[9],y=(short)w[10],native_x=x,native_y=y;
    u32 count=((u8 *)scratch)[280],valid=0,agree=0,mask=0,support=0;
    for(u32 j=0;j<12u;j++){
        u16 *r=v+8u+j*9u;int a=(short)r[0],b=(short)r[1],q=(short)r[2],cost=(short)r[3];
        if(a==4095||b==4095||q<320||cost<0||23*cost>8*q||
           ((short)(r[5]-cost)<9&&(short)(r[6]-cost)<9)||
           ((short)(r[7]-cost)<18&&(short)(r[8]-cost)<18))continue;
        mask|=1u<<j;valid++;
        if(mf_nd_near(a,b,x,y)){agree++;support|=1u<<j;}
    }
    
    if(count!=valid||count<4u||count>12u)return 0;
    int range=mf_nd_abs(x)<768&&mf_nd_abs(y)<384;
    if(range&&agree>=4u&&2u*agree>valid){goto accept;}
    
    /* Strong independent consensus. Search actual measured centers, require
     * a unique region set with >=2/3 support and no second coherent layer.
     * A larger vertical step ordinarily needs >=9 regions and >=80%.
     * v0.6 preserves prior recovery and adds two narrow, measured
     * high-confidence alternatives: unanimous core+margin and isolated
     * outliers outside a tight dominant cluster.
     * Reject even plausible motion rather than invent a missing component. */
    if(valid<7u)return 0;
    u32 best=0,votes=0,tied=0;
    for(u32 j=0;j<12u;j++)if(mask&(1u<<j)){
        u32 m=0,k=0;int a=(short)v[8u+9u*j],b=(short)v[9u+9u*j];
        for(u32 l=0;l<12u;l++)if((mask&(1u<<l))&&mf_nd_near(a,b,(short)v[8u+9u*l],(short)v[9u+9u*l])){m|=1u<<l;k++;}
        if(k>votes){best=m;votes=k;tied=0;}else if(k==votes&&m!=best)tied=1;
    }
    if(tied||votes<5u||3u*votes<2u*valid){return 0;}
    /* Native result already copied; reuse its scratch for bounded cluster medians. */
    short *xx=(short*)scratch,*yy=xx+12;u32 k=0;
    for(u32 j=0;j<12u;j++)if(best&(1u<<j)){xx[k]=(short)v[8u+9u*j];yy[k]=(short)v[9u+9u*j];k++;}
    else if(mask&(1u<<j)){
        u32 other=0;for(u32 l=0;l<12u;l++)if((mask&~best&(1u<<l))&&mf_nd_near((short)v[8u+9u*j],(short)v[9u+9u*j],(short)v[8u+9u*l],(short)v[9u+9u*l]))other++;
        if(other>=3u){return 0;}
    }
    x=mf_nd_median(xx,k);y=mf_nd_median(yy,k);
    /* Absolute per-pair cap is unchanged. Group crop feasibility is
     * independently checked in mf_nd_prepare after accumulation. */
    if(mf_nd_abs(x)>=768||mf_nd_abs(y)>=768){return 0;}
    u32 strong_y=mf_nd_abs(y)>=384&&(votes<9u||5u*votes<4u*valid),isolated=0;
    /* The existing high-motion gate remains the default. Exceptions must
     * agree with the native result on the SAME support set, not just its
     * count. No spatial layout assumptions or blind outlier removal. */
    if(strong_y){
        if(support!=best||agree!=votes||
           mf_nd_abs(x-native_x)>48||
           mf_nd_abs(y-native_y)>48){
            /* v0.8: a unique, already measured 2D cluster can straddle the
             * 96-unit re-centering edge. Only one FAR outlier, moderate
             * vertical motion, native median corroboration and a tight
             * majority core. No expanded absolute cap, X-only inference,
             * saturated search-edge acceptance or neighboring prediction.
             * 6/7 field pair g7/p3: median (-172,445), 4 within 64,
             * two within 112; native (-162,403), five native supporters. */
            if(votes>=6u&&votes+1u==valid&&agree+1u>=votes&&!(support&~best)&&
               mf_nd_abs(x)<192&&mf_nd_abs(y)<512&&
               mf_nd_abs(x-native_x)<=48&&
               mf_nd_abs(y-native_y)<=48){
                u32 core=0,ok=1;
                for(u32 j=0;j<12u;j++)if(mask&(1u<<j)){
                    int a=mf_nd_abs((short)v[8u+9u*j]-x),b=mf_nd_abs((short)v[9u+9u*j]-y);
                    if(best&(1u<<j)){
                        if(a>112||b>112)ok=0;
                        if(a<=64&&b<=64)core++;
                    }else if(a<=224&&b<=224)ok=0;
                }
                if(ok&&3u*core>=2u*votes){goto accept;}
            }
            return 0;
        }
        if(votes!=valid){
            /* At most two far-separated outliers, >=7 core votes, >=75%.
             * Even a coherent SECOND TWO-region layer is a veto here. */
            if(votes<7u||valid-votes>2u||4u*votes<3u*valid){return 0;}
            isolated=1;
            for(u32 j=0;j<12u;j++)if(mask&~best&(1u<<j)){
                int a=(short)v[8u+9u*j],b=(short)v[9u+9u*j];
                if(mf_nd_abs(a-x)<144&&mf_nd_abs(b-y)<144){return 0;}
                for(u32 l=j+1u;l<12u;l++)if((mask&~best&(1u<<l))&&
                   mf_nd_near(a,b,(short)v[8u+9u*l],(short)v[9u+9u*l])){return 0;}
            }
        }else if(valid>8u){return 0;}
    }
    u32 near=0,margin64=0;
    for(u32 j=0;j<12u;j++)if(mask&(1u<<j)){
        int a=mf_nd_abs((short)v[8u+9u*j]-x),b=mf_nd_abs((short)v[9u+9u*j]-y);
        if((a<=96&&b<=96)!=!!(best&(1u<<j))){return 0;}
        if(a<=48&&b<=48)near++;
        if(a<=64&&b<=64)margin64++;
    }
    if(2u*near<=votes){return 0;}
    if(strong_y){
        /* Field [645,-564], 7/7: 6 inside 48, 1 at 53. Permit ONE
         * such edge region, only in a unanimous unique cluster.
         * Isolated-outlier mode is stricter: every core vote <=48. */
        if(isolated){
            if(near!=votes){return 0;}
        }else if(!(near==votes||(near+1u==votes&&margin64==votes)))return 0;
    }
    
accept:
    *dx=x;*dy=y;return 1;
}
/* Exact v0.11 crop inequalities, applied only to an actually retained
 * contiguous interval. No clipping, no stock list edits; selected first
 * exposure defines the new relative origin. A single frame needs no shift. */
static __attribute__((noinline)) int mf_nd_axis(volatile int shifts[6][2],u32 f,u32 l,u32 j,
                                               int zoom,int src,int dst,u32 veto,u32 apply)
{
    if(f==l){if(apply)shifts[f][j]=0;return 1;}
    int expanded=(dst*zoom>>12)&~1,margin=(expanded-dst)/2,gain=(expanded<<10)/src;
    if(!margin||!gain)return 0;
    int origin=shifts[f][j],factor=j?1:2,lo=0,hi=0;
    for(u32 i=f;i<=l;i++){
        int v=(veto&(1u<<j))?0:(shifts[i][j]-origin)*factor;
        if(v<lo)lo=v;if(v>hi)hi=v;
    }
    int lower=-(margin*4096/gain),upper=((margin+1)*4096+gain-1)/gain-1,offset=0;
    if(lower-lo>upper-hi)return 0;
    if(lo<lower)offset=lower-lo;else if(hi>upper)offset=upper-hi;
    for(u32 i=f;i<=l;i++){
        int v=((veto&(1u<<j))?0:(shifts[i][j]-origin)*factor)+offset;
        int d=(v*gain)>>12;
        if(v<-32768||v>32767||d< -margin||d>margin)return 0;
        if(apply)shifts[i][j]=v;
    }
    return 1;
}
/* Exhaustive <=5 retained frames, contiguous intervals only.
 * Maximize safely aligned count; ties prefer stock-trusted edges, then
 * earliest interval. No pair -> just the second physical exposure.
 * High byte 16 records whether crop constraints forced shorter retention. */
static __attribute__((noipa)) u32 mf_nd_choose(u32 n,u32 trusted,u32 recovered,volatile int shifts[6][2],
                                                int zoom,const int *src,const int *dst,u32 veto)
{
    u32 best=0x101u,best_len=1u,best_native=0u,unbounded=1u,ok=trusted|recovered;
    for(u32 f=1u;f<n;f++){
        u32 native=0;
        for(u32 l=f+1u;l<n;l++){
            u32 bit=1u<<(l-1u);
            if(!(ok&bit))break;
            if(trusted&bit)native++;
            u32 len=l-f+1u;if(len>unbounded)unbounded=len;
            if(len<best_len||(len==best_len&&native<=best_native))continue;
            if(!mf_nd_axis(shifts,f,l,0u,zoom,src[0],dst[0],veto,0u)||
               !mf_nd_axis(shifts,f,l,1u,zoom,src[1],dst[1],veto,0u))continue;
            best=f|(l<<8);best_len=len;best_native=native;
        }
    }
    return best|((unbounded>best_len)?1u<<16:0u);
}
static __attribute__((noinline)) int mf_nd_prepare(u32 *list,u8 *p,u32 n,u32 pair,u32 hash,u32 early,u32 *decision,u32 *evidence)
{
    *decision=ND_R_ADMISSION;
    if(n!=mf_frames()||!n)return 0;
    u32 keep=mf_first_keep(),a=mf_addr(p),mask=(1u<<n)-1u;
    if(!mf_is_nd()||g_mf.mode!=0x10u||!mf_scope()||g_mf.phase!=MF_MERGE||
       list[0]!=n||mf_addr(list)!=MF_LIST||(pair&255u)>(pair>>8)||(pair>>8)>=n||
       !(g_mf.flags&ND_SELECTED)||(g_mf.flags&(MF_SELECTOR_ODD|MF_ALT_SEEN|MF_PARTIAL_HOOK))||
       !mf_hook_live()||(g_mf.selector_n&255u)!=n||(g_mf.track_n&65535u)!=n||
       mf_byte(MF_INPUT+14u)!=n||mf_byte(MF_INPUT+15u))return 0;
    *decision=ND_R_AE;
    if((g_mf.sample_mask&MF_SAMPLE_MASK)!=mask||((g_mf.sample_mask>>MF_UNSTABLE_SHIFT)&mask)||
       ((g_mf.flags>>MF_SHUTTER_BAD_SHIFT)&mask))return 0;
    for(u32 i=0;i<n;i++){
        /* Keep v0.1 cached AE guard; legacy first-frame Sv may differ. */
        if((u16)g_mf.tv[i]!=(u16)g_mf.tv[0]||(u16)g_mf.av[i]!=(u16)g_mf.av[0]||
           (g_mf.sv[i]>>16)!=(g_mf.sv[0]>>16)||(g_mf.sv[i]>>16)<50u||
           (g_mf.sv[i]>>16)>51200u||(u16)g_mf.tv[i]==65535u||(u16)g_mf.av[i]==65535u)return 0;
    }
    *decision=ND_R_HANDLE;
    for(u32 i=0;i<n;i++){
        u32 h=mf_word(MF_LIST+0x44u+0xecu*i);
        if(!h)return 0;
        for(u32 j=0;j<i;j++)if(h==mf_word(MF_LIST+0x44u+0xecu*j))return 0;
    }
    *decision=ND_R_GEOMETRY;
    int zoom=mf_half(a+0x22u),dst[2]={mf_half(a+0x6cu),mf_half(a+0x6eu)},
        src[2]={mf_half(MF_LIST+0x60u),mf_half(MF_LIST+0x62u)};
    if(zoom<4096||zoom>8192||dst[0]!=5184||dst[1]!=3888)return 0;
    for(u32 j=0;j<2u;j++)if(src[j]<dst[j]||src[j]>8192)return 0;
    volatile int shifts[6][2];
    for(u32 i=0;i<6u;i++)for(u32 j=0;j<2u;j++)shifts[i][j]=0;
    u32 reason=ND_R_TRIPOD,weak=0,first=keep,last=n-1u,crop_reduced=0;
    if(mf_hand_policy(g_mf.policy)){
        u32 f=pair&255u,l=pair>>8;
        /* Never use the first->second step, even if stock selected it.
         * Second physical exposure is the logical reference. */
        if(f<keep)f=keep;
        if(l<keep)l=keep;
        reason=ND_R_NATIVE;
        u32 trusted=0,recovered=0,all=((1u<<(n-1u))-1u)&~((1u<<keep)-1u),raw_ok=0;
        if(mf_half(MF_RESULT)!=pair||mf_half(0x03f189d4u))reason=ND_R_PROVENANCE;
        else{
            for(u32 i=0;i<n;i++)for(u32 j=0;j<2u;j++){
                u32 off=0x0au+4u*i+2u*j;u16 v=mf_half(a+off);
                if(v!=mf_half(MF_RESULT+off)||v!=mf_half(a+off))reason=ND_R_PROVENANCE;
                shifts[i][j]=(short)v;
            }
            if(mf_half(MF_RESULT)!=pair||mf_half(0x03f189d4u))reason=ND_R_PROVENANCE;
        }
        u32 bg_veto=0,x2=0;
        if(reason==ND_R_NATIVE){
            for(u32 i=f;i<l;i++)trusted|=1u<<i;
            if(f!=keep||l!=n-1u){
                /* Outside the selected interval, native offsets are merely
                 * frozen/extrapolated. Only independently accepted adjacent
                 * raw pairs extend it. Weak edges break candidate continuity;
                 * zero relative step is temporary, never blended across. */
                int step[5][2];for(u32 i=0;i<5u;i++)step[i][0]=step[i][1]=0;
                u32 scale_x=mf_half(MF_INPUT+10u),scale_y=mf_half(MF_INPUT+12u);
                raw_ok=mf_half(MF_INPUT)==5200u&&mf_half(MF_INPUT+2u)==3888u&&
                       scale_x==2u&&scale_y==2u&&mf_nd_input_hash(n)==hash;
                if(raw_ok&&early){
                    for(u32 i=keep;i<n-1u;i++)if(!(trusted&(1u<<i))){
                        if(mf_nd_pair_reduce(i,&step[i][0],&step[i][1]))recovered|=1u<<i;
                    }
                    if(mf_nd_input_hash(n)!=hash||mf_half(MF_RESULT)!=pair||mf_half(0x03f189d4u)){
                        raw_ok=0;recovered=0;
                    }
                }
                /* Native 041c6a6e..a82: sum of raw deltas / (16 / scale).
                 * At scale 2, divide by 8 on each axis. Keep native units until the final per-axis calibration.
                 * Extend on either side of the trusted interval with a single
                 * cumulative origin, preserving relative offsets inside. */
                for(u32 j=0;j<2u;j++){
                    int sum=0;
                    for(u32 i=f;i>keep;i--){
                        if(recovered&(1u<<(i-1u)))sum-=step[i-1u][j];
                        shifts[i-1u][j]=shifts[f][j]+sum/8;
                    }
                    sum=0;
                    for(u32 i=l;i<n-1u;i++){
                        if(recovered&(1u<<i))sum+=step[i][j];
                        shifts[i+1u][j]=shifts[l][j]+sum/8;
                    }
                }
                weak=all&~(trusted|recovered);
                reason=(trusted|recovered)?(weak?ND_R_PAIR_PARTIAL:ND_R_PAIR_FULL):ND_R_PARTIAL;
            }
            if(g_mf.policy==MF_POLICY_ND_BACKGROUND)
                bg_veto=mf_bg_decide(n,hash,early,trusted,recovered,shifts);
        }
        /* Recheck original native provenance before selecting any interval.
         * All selected edges have proof; uncertain edges are never blended. */
        if(mf_half(MF_RESULT)!=pair||mf_half(0x03f189d4u))reason=ND_R_PROVENANCE;
        for(u32 i=0;i<2u*n;i++)if(mf_half(MF_RESULT+0x0au+2u*i)!=mf_half(a+0x0au+2u*i))reason=ND_R_PROVENANCE;
        if(reason==ND_R_PROVENANCE){trusted=recovered=0;bg_veto=0;}
        weak=all&~(trusted|recovered);
        u32 chosen=mf_nd_choose(n,trusted,recovered,shifts,zoom,src,dst,bg_veto);
        first=chosen&255u;last=(chosen>>8)&255u;crop_reduced=chosen>>16;
        if(crop_reduced)reason=(zoom==4096)?ND_R_NO_MARGIN:ND_R_RANGE;
        if(first==last){bg_veto=0;shifts[first][0]=shifts[first][1]=0;}
        else if(mf_nd_axis(shifts,first,last,0u,zoom,src[0],dst[0],bg_veto,1u)&&
                mf_nd_axis(shifts,first,last,1u,zoom,src[1],dst[1],bg_veto,1u))x2=1;
        else{first=last=keep;shifts[keep][0]=shifts[keep][1]=0;bg_veto=0;crop_reduced=1;reason=ND_R_RANGE;}
        /* Only selected physical frames have a transform. Unused frames
         * still belong to the stock list and are released by native cleanup. */
        for(u32 i=0;i<6u;i++)if(i<first||i>last)shifts[i][0]=shifts[i][1]=0;
        *evidence=trusted|(recovered<<8)|(raw_ok<<16)|(early<<17)|(bg_veto<<ND_BG_VETO_SHIFT)|(x2?ND_X2_APPLIED:0u);
    }
    /* Stock crop builder indexes physical records; slot zero unused.
     * Do not change list count, move records, follow or release handles. */
    for(u32 i=0;i<keep;i++)shifts[i][0]=shifts[i][1]=0;
    *decision=ND_R_LATE;
    if(!mf_scope()||!mf_hook_live()||list[0]!=n){*evidence=0;return 0;}
    /* Only the same local interval and 12 halfwords as v0.1 are written.
     * Preserve physical indexing and original release ownership. */
    volatile u16 *out=(volatile u16 *)(p+0x0au);
    for(u32 i=0;i<6u;i++){for(u32 j=0;j<2u;j++)out[i*2u+j]=(u16)shifts[i][j];if(shifts[i][0]||shifts[i][1])g_mf.sample_mask|=1u<<(ND_SHIFT_SHIFT+i);}
    if(weak){g_mf.flags|=ND_WEAK;g_mf.sample_mask|=weak<<ND_WEAK_SHIFT;}
    if(reason==ND_R_RANGE||crop_reduced)g_mf.flags|=ND_RANGE;
    if(mf_hand_policy(g_mf.policy)){u32 selected=last-first+1u;g_mf.sample_mask|=((selected&3u)<<6)|((selected&4u)<<12);}
    p[0]=(u8)first;p[1]=(u8)last;
    *decision=reason;g_mf.flags|=ND_ACTIVE;return 1;
}
/* Keep diagnostic arrays out of the live original merge stack. The helper
 * returns before the native ISP merger runs. */
static __attribute__((noinline)) u32 mf_nd_apply(u32 *list,u8 *p,u32 n,u32 pair,u32 count)
{
    u32 nd_reason=0;
    (void)count;
    u32 hash=(g_mf.selector_n>>8)|((g_mf.track_n>>16)<<24),evidence=0;
    u32 early=!!(g_mf.track_n&ND_EARLY_PROOF);
    /* retire temporary fingerprint before Q8 observer sees these words */
    if(mf_hand_policy(g_mf.policy)){g_mf.selector_n&=255u;g_mf.track_n&=65535u;}
    if(!mf_nd_prepare(list,p,n,pair,hash,early,&nd_reason,&evidence))g_mf.flags|=ND_FALLBACK;
    return nd_reason;
}
/* Stock call site 041dc192 uses stack params at sp+0x1f0, out at sp+0x370,
 * both word aligned; exact list fixed. Only guard unsafe selected interval
 * when stock accepted fewer frames. ND alone may select a full validated
 * interval and replace its bounded crop displacements. */
static __attribute__((noinline)) u32 mf_merge(u32 *list,u8 *p,u32 *out)
{
    u32 n=mf_frames(),a=mf_addr(p),b=mf_addr(out);
    if(!mf_scope()||g_mf.phase!=MF_CAPTURE||!n||
       mf_addr(list)!=MF_LIST||a<0x03e80000u||a>0x1dffffffu-0x1b0u||(a&3u)||b!=a+0x180u||
       p[0x78]!=1u)return mf_merge_stock(list,p,out);
    __atomic_store_n(&g_mf.phase,MF_MERGE,__ATOMIC_RELEASE);
    u32 count=list[0],first=p[0],last=p[1],pair=first|(last<<8);
    if(count&&count<=6u){
        if(first>=count||first>last){p[0]=p[1]=0;}
        else if(last>=count){p[1]=(u8)(count-1u);}
    }
    if(mf_is_nd())(void)mf_nd_apply(list,p,n,pair,count);
    u32 rc=mf_merge_stock(list,p,out);
    /* Caller supplies 48-byte output; count at +0x2c on success. */
    u32 used=rc?0u:out[11];
    u32 effective=mf_effective();
    if((g_mf.flags&ND_ACTIVE)&&(rc||used!=effective||((g_mf.flags>>MF_WEIGHT_COUNT_SHIFT)&7u)!=effective-1u||(g_mf.sample_mask>>ND_BLEND_SHIFT)!=((1u<<(effective-1u))-1u)))g_mf.flags|=ND_ERROR;

    g_mf.last=sys_ticks();
    __atomic_store_n(&g_mf.phase,MF_DRAIN,__ATOMIC_RELEASE);
    return rc;
}
/* Verified original BL callsites; primary enabled LAST. No native M5 code
 * or data patched other than these dispatch calls. */
static const gx9_hook_desc_t mf_sites[]={
    {0x041905d4u,0xfdf3f001u,(void(*)(void))mf_limit},
    {0x041905f6u,0xfde2f001u,(void(*)(void))mf_limit_next},
    {0x041e8e10u,0xf9b1f702u,(void(*)(void))mf_weight},
    {0x041bb2b4u,0xfca0f00bu,(void(*)(void))mf_select},
    {0x041dc192u,0xfbfff00cu,(void(*)(void))mf_merge},
    {0x040ae064u,0xfa09f747u,(void(*)(void))mf_motion},
    {0x0402d4ccu,0xffd5f7c7u,(void(*)(void))mf_motion},
    {0x040d4de6u,0xfb48f720u,(void(*)(void))mf_motion},
    {0x040a6502u,0xffbaf74eu,(void(*)(void))mf_motion},
    {0x041bb25eu,0xf90cf63au,(void(*)(void))mf_motion},
    {0x0423928au,0xfe18f7ffu,(void(*)(void))mf_alternate_type},
    {0x040eb238u,0xfc8af003u,(void(*)(void))mf_nd_submit},
    {0x041bb37cu,0xff26f034u,(void(*)(void))mf_tracker},
    {0x04239056u,0xff32f7ffu,(void(*)(void))mf_primary_type},
};
#define MF_SITE_COUNT (sizeof(mf_sites)/sizeof(mf_sites[0]))
/* Retired AE callsites must remain stock. Never overwrite or adopt an
 * earlier payload's live hooks; power-cycle before changing builds. */
static const u32 mf_retired_ae[][2]={
    {0x040012f6u,0xff17f7ffu},
    {0x04002320u,0xff02f7feu},
    {0x040025deu,0xfda3f7feu},
    {0x040029b8u,0xfbb6f7feu},
    {0x040029fau,0xfb95f7feu},
    {0x04000732u,0xff1df7ffu},
    {0x04001326u,0xf923f7ffu},
    {0x04002350u,0xf90ef7feu},
    {0x04002a84u,0xfd74f7fdu},
};
static inline int mf_retired_stock(void){
    for(u32 i=0;i<sizeof(mf_retired_ae)/sizeof(mf_retired_ae[0]);i++){
        u32 a=mf_retired_ae[i][0],w=mf_retired_ae[i][1];
        if(mf_half(a)!=(w&65535u)||mf_half(a+2u)!=(w>>16))return 0;
    }
    return 1;
}
static inline int mf_hook_live(void){
    if(!mf_retired_stock())return 0;
    for(u32 i=0;i<MF_SITE_COUNT;i++){
        const gx9_hook_desc_t *s=&mf_sites[i];
        if(gx9_site_is_orig_or_ours(s->site,s->orig,s->tramp)!=2)return 0;
    }
    return 1;
}
static void mf_unpatch(void)
{
    mf_ready(0);
    for(u32 i=MF_SITE_COUNT;i;i--){
        const gx9_hook_desc_t *s=&mf_sites[i-1u];
        gx9_unpatch_site_if_ours(s->site,s->orig,s->tramp);
    }
}
static __attribute__((noinline)) int mf_install(void)
{
    mf_ready(0);u32 r=0;
    if(mf_half(GX9_VERSION_WORD_ADDR)!=0x0151u)r|=MR_VERSION;
    if(g_ldr.disabled_session)r|=MR_DISABLED;
    if(g_mf.phase!=MF_IDLE)r|=MR_BUSY;
    if(!mf_native_idle())r|=MR_FUSION;
    if(ext_recording())r|=MR_VIDEO;
    if(!gx9_st_plain_liveview())r|=MR_LIVE;
    if(mf_word(0x062191a8u)&3u)r|=MR_KEYS;
    if(r){return 0;}
    if(!mf_retired_stock()){return 0;}
    /* All original/own preimages before any write, primary LAST. */
    for(u32 i=0;i<MF_SITE_COUNT;i++){
        const gx9_hook_desc_t *s=&mf_sites[i];u32 want;
        if(!encode_thumb2_bl(s->site,(u32)(__UINTPTR_TYPE__)s->tramp,&want)||
           !gx9_site_is_orig_or_ours(s->site,s->orig,s->tramp)){
            return 0;
        }
    }
    for(u32 i=0;i<MF_SITE_COUNT;i++){
        const gx9_hook_desc_t *s=&mf_sites[i];
        if(!gx9_ensure_hook(s->site,s->orig,s->tramp)){mf_unpatch();return 0;}
    }
    if(!mf_hook_live()){mf_unpatch();return 0;}
    g_mf_cookie=MF_COOKIE;mf_ready(1);return 1;
}
/* UI menu only: preserve the processing count encoding and all native guards. */
static __attribute__((noinline)) void mf_menu_set(u32 next,u32 policy)
{
    u32 r=0,prev=ext_get(EXT_MFNR),remember=ext_get(EXT_RESERVED_MF);
    if(next>3u||policy>3u)return;
    /* Menu only: keep stored mode/count untouched while non-electronic. */
    if(mf_byte(MF_AE_SHUTTER_REQUEST)!=1u||mf_word(MF_AE_SHUTTER_CHOSEN)!=1u)return;
    if(g_ldr.disabled_session)r|=MR_DISABLED;
    if(ext_recording())r|=MR_VIDEO;
    if(mf_word(0x062191a8u)&3u)r|=MR_KEYS;
    if(mf_io_busy())r|=MR_BUSY;
    if(!mf_photo_mode(mf_byte(GX9_ST_S2_MODE))||(next&&policy&&mf_byte(GX9_ST_S2_MODE)!=0x10u))r|=MR_MODE;
    if(r){return;}
    if(!next){remember=prev?prev:remember;if(!remember)remember=1u;}
    else remember=0u;
    g_ext_modes=(g_ext_modes&~((3u<<EXT_MFNR)|(3u<<EXT_RESERVED_MF)|(3u<<EXT_DND)))|
        (next<<EXT_MFNR)|(remember<<EXT_RESERVED_MF)|(policy<<EXT_DND);
    if(next){if(!mf_hook_live()||!g_mf_ready)(void)mf_install();}
    else{mf_ready(0);if(mf_native_idle())mf_unpatch();}

}
static void mf_count_set(u32 next){if(ext_get(EXT_MFNR)&&next>=1u&&next<=3u)mf_menu_set(next,ext_get(EXT_DND));}
static __attribute__((noinline)) void mf_step(int step){
    u32 prev=ext_get(EXT_MFNR);if(!step||!prev)return;
    mf_count_set(1u+(prev-1u+(step>0?1u:2u))%3u);
}
static __attribute__((noinline)) void mf_mode_step(int step){
    if(!step)return;
    u32 count=ext_get(EXT_MFNR),prev=count?ext_get(EXT_DND)+1u:0u;
    u32 max=mf_byte(GX9_ST_S2_MODE)==0x10u?5u:2u;
    if(prev>=max)prev=1u;
    u32 next=(prev+(step>0?1u:max-1u))%max;
    if(!next){mf_menu_set(0u,count?ext_get(EXT_DND):0u);return;}
    if(!count)count=ext_get(EXT_RESERVED_MF);
    mf_menu_set(count?count:1u,next-1u);
}
static int mf_disable(void)
{
    if(!mf_requested()&&!g_mf_ready&&!mf_io_busy()){g_ext_modes&=~(3u<<EXT_DND);return 1;}
    if(mf_io_busy()||!mf_native_idle())return 0;
    mf_unpatch();g_ext_modes&=~((3u<<EXT_MFNR)|(3u<<EXT_RESERVED_MF)|(3u<<EXT_DND));return 1;
}
/* Quiet proof: no pending/native tracker/list or occupied descriptor, no
 * shutter held and minimum dwell. A sleeping/blocked group is never forcibly
 * cleared. After failed/short capture the timeout only clears our latch. */
static __attribute__((noinline)) void mf_tick(u32 now)
{
    u32 phase=__atomic_load_n(&g_mf.phase,__ATOMIC_ACQUIRE);
    if(phase==MF_CAPTURE||phase==MF_DRAIN){
        if(!(mf_word(0x062191a8u)&3u)&&!ext_recording()&&gx9_st_plain_liveview()&&mf_native_idle()&&
           (u32)(now-g_mf.last)>=3000u){
            mf_clear();
        }
    }
}
static void mf_heal(void)
{
    if(mf_io_busy())return;
    if(!mf_requested()){
        if(g_mf_cookie==MF_COOKIE&&mf_native_idle()&&gx9_st_plain_liveview()&&!ext_recording()&&
           !(mf_word(0x062191a8u)&3u)){mf_unpatch();g_mf_cookie=0;}
        return;
    }
    if(!mf_hook_live()||!g_mf_ready)(void)mf_install();
}
