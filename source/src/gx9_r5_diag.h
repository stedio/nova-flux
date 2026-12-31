#pragma once
/* Recording elapsed-time state and display formatting. */
typedef struct { u32 seen, prev, start, last, known; } r5_timer_t;
extern volatile u32 g_r5_rec_display;
#define R5_UNKNOWN 0xffffffffu
static inline u32 r5_timer_step(r5_timer_t *s,u32 now,u32 rec)
{
    rec=!!rec;
    if(rec){
        if(!s->seen || now<s->last || now-s->last>1000u)s->known=0;
        else if(!s->prev){s->start=now;s->known=1;}
    } else s->known=0;
    s->seen=1;s->prev=rec;s->last=now;
    return !rec?0u:!s->known?R5_UNKNOWN:1u+(now-s->start)/1000u;
}
static inline void r5_time_text(u32 display,char *s)
{
    if(display==R5_UNKNOWN){s[0]='-';s[1]='-';s[2]=':';s[3]='-';s[4]='-';s[5]=0;return;}
    u32 t=display?display-1u:0u,h=t/3600u,m=t/60u%60u,v=t%60u;
    if(h>99u){s[0]='-';s[1]='-';s[2]=':';s[3]='-';s[4]='-';s[5]=0;return;}
    if(h){if(h>=10u)*s++='0'+h/10u;*s++='0'+h%10u;*s++=':';}
    *s++='0'+m/10u;*s++='0'+m%10u;*s++=':';*s++='0'+v/10u;*s++='0'+v%10u;*s=0;
}
