/* Runtime Background arbitration and recording timer. No telemetry or filesystem I/O.
 * QFPR calibration concepts; original credit and license in THIRD-PARTY-NOTICES. */
enum { BG_WATCH=1,BG_UNSUPPORTED,BG_GAP,BG_MOVING,BG_QUIET,BG_NO_VISUAL,BG_CANDIDATE };
/* Runtime-only Background group state; never serialized. A stale
 * group cannot match both sequence and start tick. One try-lock,
 * no forced unlock on wake. */
static struct {u32 valid,seq,start,d[23];} bg_state;
static volatile u32 bg_lock;
static inline int r5_try(volatile u32 *p)
{
    u32 zero=0;return __atomic_compare_exchange_n(p,&zero,1u,1,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
static inline void r5_release(volatile u32 *p){__atomic_store_n(p,0u,__ATOMIC_RELEASE);}
static int mf_bg_current(void)
{
    return bg_state.valid&&bg_state.seq==g_mf.seq&&bg_state.start==g_mf.start;
}
static r5_timer_t r5_timer;
static volatile u32 r5_task_lock;
static __attribute__((noinline)) void r5_poll(u32 now)
{
    if(!r5_try(&r5_task_lock))return;
    g_r5_rec_display=r5_timer_step(&r5_timer,now,!!gx9_st_recording());
    r5_release(&r5_task_lock);
}
static inline void mf_bg_span(u32 *d,u32 axis,int v,int first,u32 limit)
{
    if(first||v<(int)d[14u+axis])d[14u+axis]=(u32)v;
    if(first||v>(int)d[17u+axis])d[17u+axis]=(u32)v;
    if((u32)d[17u+axis]-d[14u+axis]>limit)d[3]=BG_MOVING;
}
static __attribute__((noinline)) void mf_bg_sample(u32 slot,u32 n)
{
    if(g_mf.policy!=MF_POLICY_ND_BACKGROUND||g_mf.phase!=MF_CAPTURE||slot>=n||
       !r5_try(&bg_lock))return;
    if(!mf_bg_current()&&slot==0u){
        bg_state.valid=0;
        for(u32 j=0;j<23u;j++)bg_state.d[j]=0;
        bg_state.seq=g_mf.seq;bg_state.start=g_mf.start;
        bg_state.d[3]=BG_WATCH;bg_state.d[22]=n;bg_state.valid=1;
    }
    if(!mf_bg_current())goto done;
    u32 *d=bg_state.d;
    if(d[3]!=BG_WATCH)goto done;
    if(d[4]!=slot||d[22]!=n){d[3]=BG_GAP;goto done;}
    d[4]=slot+1u;
    u32 focal=mf_half(0x063501b4u),lens=mf_half(0x063501b8u);
    d[20]=lens;d[21]=mf_byte(0x06352e24u);
    if(g_mf.mode!=0x10u||d[21]!=1u||lens!=0x1033u||
       focal<24u||focal>70u||(slot&&focal!=d[10])||
       mf_word(0x05eca9f4u)!=0x7f020020u){d[3]=BG_UNSUPPORTED;goto done;}
    u32 cur=mf_byte(0x05fa2e5du),now=mf_word(0x7f020024u);
    if(cur>=30u){d[3]=BG_GAP;goto done;}
    if(slot){
        u32 count=(cur+30u-d[8])%30u,dt=d[9]-now;
        if(!count||count>24u||dt<54000u||dt>1350000u||
           mf_nd_abs((int)dt-(int)(count*54000u))>108000){d[3]=BG_GAP;goto done;}
        /* Completed slots only; 19 signed halfwords per stock slot. */
        for(u32 j=0;j<count;j++){
            u32 addr=0x05fa2e60u+38u*((d[8]+j)%30u);
            int b[3];for(u32 axis=0;axis<3u;axis++)b[axis]=(short)mf_half(addr+24u+2u*axis);
            if(!(b[0]|b[1]|b[2])){d[3]=BG_UNSUPPORTED;goto done;}
            for(u32 axis=0;axis<3u;axis++){
                int sum=0;
                for(u32 i=0;i<4u;i++){
                    int v=(short)mf_half(addr+8u*axis+2u*i)-b[axis];
                    u32 m=(u32)mf_nd_abs(v);
                    if(m>d[7])d[7]=m;
                    d[6]+=m;sum+=v;
                }
                d[11u+axis]+=(u32)sum;
            }
            mf_bg_span(d,2,(short)mf_half(addr+36u),!d[5],2u);
            d[5]++;
        }
        if(cur!=mf_byte(0x05fa2e5du)){d[3]=BG_GAP;goto done;}
    }
    for(u32 axis=0;axis<2u;axis++)mf_bg_span(d,axis,(int)mf_word(0x06350228u+4u*axis),slot==0u,128u);
    d[8]=cur;d[9]=now;d[10]=focal;
done:r5_release(&bg_lock);
}
/* At merge only: compare verified original native pair path to measured
 * compact XY medians; require all retained pairs trusted, >=8 valid zones
 * each and >=2 common almost-stationary zone IDs on the affected axis.
 * No guess from a neighboring pair; no veto if evidence is missing. */
static __attribute__((noinline)) u32 mf_bg_decide(u32 n,u32 hash,u32 early,u32 trusted,u32 recovered,volatile int shifts[6][2])
{
    if(g_mf.policy!=MF_POLICY_ND_BACKGROUND||g_mf.phase!=MF_MERGE||
       n<3u||n>6u||!r5_try(&bg_lock))return 0;
    u32 veto=0;
    if(!mf_bg_current())goto done;
    u32 *d=bg_state.d;
    /* Consume once; no stale group retained for a later merge. */
    bg_state.valid=0;
    if(d[3]!=BG_WATCH||d[4]!=n||d[22]!=n)goto done;
    u32 slots=d[5];
    if(slots<5u||slots>120u||!d[6]){d[3]=BG_GAP;goto done;}
    if(d[7]>6u||d[6]>12u*slots){d[3]=BG_MOVING;goto done;}
    for(u32 a=0;a<3u;a++)if(mf_nd_abs((int)d[11u+a])>(int)(2u*slots+8u)){d[3]=BG_MOVING;goto done;}
    d[3]=BG_QUIET;
    u32 all=((1u<<(n-1u))-1u)&~1u;
    if(n<5u||!early||trusted!=all||recovered||mf_half(MF_INPUT)!=5200u||
       mf_half(MF_INPUT+2u)!=3888u||mf_half(MF_INPUT+10u)!=2u||mf_half(MF_INPUT+12u)!=2u||
       mf_nd_input_hash(n)!=hash)goto no_visual;
    u32 common[2]={0xfffu,0xfffu},axis=2u,directions=0,uniform=1;
    int first=0;
    for(u32 i=1;i<n-1u;i++){
        short xs[12],ys[12],vx[12],vy[12];u32 count=0,valid=0;
        for(u32 j=0;j<12u;j++){
            u32 addr=MF_INPUT+16u+216u*i+18u*j;
            int x=(short)mf_half(addr),y=(short)mf_half(addr+2u),q=(short)mf_half(addr+4u),cost=(short)mf_half(addr+6u);
            if(x==4095||y==4095||q<320||cost<0||23*cost>8*q||
              ((short)((short)mf_half(addr+10u)-cost)<9&&(short)((short)mf_half(addr+12u)-cost)<9)||
              ((short)((short)mf_half(addr+14u)-cost)<18&&(short)((short)mf_half(addr+16u)-cost)<18))continue;
            vx[count]=xs[count]=(short)x;vy[count]=ys[count]=(short)y;count++;valid|=1u<<j;
        }
        if(count<8u)goto no_visual;
        int x=mf_nd_median(xs,count),y=mf_nd_median(ys,count);
        /* Marginal medians are diagnostic only. Require agreement with
         * stock cumulative path to within one native descriptor unit. */
        if(mf_nd_abs(x-8*(shifts[i+1u][0]-shifts[i][0]))>8||
           mf_nd_abs(y-8*(shifts[i+1u][1]-shifts[i][1]))>8)goto no_visual;
        u32 a=(mf_nd_abs(x)>=192&&mf_nd_abs(y)<=96)?0u:
              (mf_nd_abs(y)>=192&&mf_nd_abs(x)<=96)?1u:2u;
        if(a>1u||mf_nd_abs(x)>=768||mf_nd_abs(y)>=768||(axis<2u&&axis!=a))goto no_visual;
        axis=a;int primary=a?y:x;
        if(i==1u)first=primary;
        if(mf_nd_abs(primary-first)>96)uniform=0;
        directions|=primary>0?1u:2u;
        u32 fixed=0,bits=valid;
        for(u32 j=0;j<count;j++){
            u32 bit=bits&(~bits+1u);bits^=bit;
            int v=a?vy[j]:vx[j],other=a?vx[j]:vy[j];
            if(mf_nd_abs(v)<=32&&mf_nd_abs(other)<=192)fixed|=bit;
        }
        common[a]&=fixed;
    }
    if(axis>1u||!(common[axis]&(common[axis]-1u))||
       (!uniform&&!(n>=5u&&directions==3u))||mf_nd_input_hash(n)!=hash)goto no_visual;
    d[3]=BG_CANDIDATE;veto=1u<<axis;goto done;
no_visual:d[3]=BG_NO_VISUAL;
done:r5_release(&bg_lock);return veto;
}
