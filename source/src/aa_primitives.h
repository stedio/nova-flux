/* Native menu analytic rounded shapes. 4x4 coverage only at edge pixels.
 * Coordinates use eighths of a pixel; no heap, glyph mask, LUT or new frame. */
typedef struct { int first, full; } ds_aa_span_t;
static inline int ds_aa_max(int a,int b){return a>b?a:b;}
static inline int ds_aa_min(int a,int b){return a<b?a:b;}
static inline int ds_aa_axis(int s,int n,int r,int scale){
    return ds_aa_max(0,r*6-scale*ds_aa_min(s,n*8-s));
}
/* Closest/farthest distances of the 4 subpixel centers in one pixel. */
static inline void ds_aa_dist(int p,int n,int r,int scale,int *near,int *far){
    p=ds_aa_min(p,n-1-p);
    int a=ds_aa_axis(p*8+1,n,r,scale),b=ds_aa_axis(p*8+7,n,r,scale);
    *far=ds_aa_max(a,b);
    *near=ds_aa_min(a,b);
    if(p*2+1==n)*near=ds_aa_axis(p*8+3,n,r,scale);
}
static ds_aa_span_t ds_aa_span(int w,int h,int y,int r){
    int yn,yf;ds_aa_dist(y,h,r,6,&yn,&yf);
    if(yf==0||r==0)return (ds_aa_span_t){0,0};
    int half=(w+1)/2,hi=ds_aa_min(half,(r*6+39)/40),lo=0,lim=hi;
    while(lo<hi){
        int p=(lo+hi)/2,xn,xf;ds_aa_dist(p,w,r,5,&xn,&xf);
        if(xn*xn+yn*yn>36*r*r)lo=p+1;else hi=p;
    }
    int first=lo;hi=lim;
    while(lo<hi){
        int p=(lo+hi)/2,xn,xf;ds_aa_dist(p,w,r,5,&xn,&xf);
        if(xf*xf+yf*yf>36*r*r)lo=p+1;else hi=p;
    }
    return (ds_aa_span_t){first,lo};
}
static int ds_aa_cov(int x,int y,int w,int h,int r){
    if(x<0||y<0||x>=w||y>=h)return 0;
    int xn,xf,yn,yf;ds_aa_dist(x,w,r,5,&xn,&xf);ds_aa_dist(y,h,r,6,&yn,&yf);
    if(xn*xn+yn*yn>36*r*r)return 0;
    if(xf*xf+yf*yf<=36*r*r)return 16;
    int c=0;
    for(int sy=1;sy<8;sy+=2){
        int d=ds_aa_axis(y*8+sy,h,r,6);int rem=36*r*r-d*d;
        for(int sx=1;sx<8;sx+=2){int a=ds_aa_axis(x*8+sx,w,r,5);c+=a*a<=rem;}
    }
    return c;
}
static inline void ds_aa_pair(cv_t *cv,int x,int y,int w,int p,int coverage,u32 col){
    if(coverage<=0)return;
    u32 a=((col&255u)*(u32)coverage+8u)/16u;
    u32 c=(col&0xffffff00u)|a;
    put_px(cv,x+p,y,c);
    if(p!=w-1-p)put_px(cv,x+w-1-p,y,c);
}
/* The stroke is outer coverage MINUS inner coverage, avoiding repeated
 * alpha application on corner pixels. Straight fully-covered runs use fill_rect. */
static void ds_aa_shape(cv_t *cv,int x,int y,int w,int h,int r,int t,u32 col){
    if(w<=0||h<=0||!(col&255u))return;
    r=ds_aa_min(r,ds_aa_min(w*20/6,h*4));
    int y0=ds_aa_max(0,cv->ry-y-cv->y_slide),y1=ds_aa_min(h,cv->ry+cv->rh-y-cv->y_slide);
    int half=(w+1)/2,iw=w-2*t,ih=h-2*t,ir=ds_aa_max(0,r-t*8);
    for(int p=y0;p<y1;p++){
        ds_aa_span_t o=ds_aa_span(w,h,p,r);
        int hole=t>0&&iw>0&&ih>0&&p>=t&&p<h-t;
        ds_aa_span_t i={half,half};
        if(hole){i=ds_aa_span(iw,ih,p-t,ir);i.first+=t;i.full+=t;}
        for(int q=o.first;q<o.full;q++){
            int cover=ds_aa_cov(q,p,w,h,r);
            if(hole&&q>=i.first)cover-=ds_aa_cov(q-t,p-t,iw,ih,ir);
            ds_aa_pair(cv,x,y+p,w,q,cover,col);
        }
        if(!hole){
            if(w-2*o.full>0)fill_rect(cv,x+o.full,y+p,w-2*o.full,1,col);
        }else{
            int end=ds_aa_min(i.first,half);
            if(end>o.full){fill_rect(cv,x+o.full,y+p,end-o.full,1,col);
                int right=ds_aa_max(end,w-end);
                if(w-o.full>right)fill_rect(cv,x+right,y+p,w-o.full-right,1,col);}
            for(int q=ds_aa_max(o.full,i.first);q<ds_aa_min(i.full,half);q++)
                ds_aa_pair(cv,x,y+p,w,q,16-ds_aa_cov(q-t,p-t,iw,ih,ir),col);
        }
    }
}
