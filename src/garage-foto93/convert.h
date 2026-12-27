#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

// M5 uses 32x16 tiles. Storage capacity here is local, not a read length.
enum { BLOCKS=134, SOURCE_BYTES=BLOCKS*BLOCKS*8, CAP_BLOCKS=160*144, CAP_BYTES=CAP_BLOCKS*8 };
static unsigned char source64[CAP_BYTES];
typedef struct { unsigned char c[3]; } rgb64;
static rgb64 color565(unsigned v){
    unsigned r=v>>11,g=(v>>5)&63,b=v&31;
    return (rgb64){{(r<<3)|(r>>2),(g<<2)|(g>>4),(b<<3)|(b>>2)}};
}
static rgb64 decode1(const unsigned char *b,int i){
    unsigned a=b[0]+256u*b[1],z=b[2]+256u*b[3];
    int idx=(b[4+i/4]>>(2*(i%4)))&3;
    rgb64 p=color565(a),q=color565(z);
    if(idx<2)return idx?q:p;
    for(int k=0;k<3;k++){
        int x=p.c[k],y=q.c[k];
        p.c[k]=a>z?((4-idx)*x+(idx-1)*y)/3:idx==2?(x+y)/2:0;
    }
    return p;
}
static unsigned tile7(unsigned x,unsigned y){
    return ((y>>4)*4+(x>>4))*256+(y&3)+((x&3)<<2)+
           ((y&4)<<2)+((x&4)<<3)+((y&8)<<3)+((x&8)<<4);
}
struct order64 {unsigned pitch; const char *bits;};
// Candidate order of low address bits. Rank by continuity across block edges.
static const struct order64 orders[]={
    {134,NULL},{136,NULL},{144,NULL},{160,NULL},
    {160,"xxyyxxyyx"},{160,"xyyxxyxyx"},{160,"xyxyxyxyx"},
    {144,"yyxxyxyx"},{144,"xxyyxyxy"},{144,"xyxyxyxy"},
    {136,"xxyyxy"},{136,"xyyxxy"},{136,"xyxyxy"},
    {160,"xxyyyxxyx"},{160,"xyyxyxxyx"},{160,"xxyyxyxyx"},
    {160,"yyxxyxyxx"},{160,"xyyxxyyxx"},{160,"xyyxyxyxx"}
};
static unsigned offset64(unsigned x,unsigned y,unsigned mode){
    const struct order64 *o=orders+mode;
    if(!o->bits)return y*o->pitch+x;
    unsigned nx=0,ny=0,v=0;
    for(int i=0;o->bits[i];i++){
        unsigned bit=o->bits[i]=='x'?x>>nx++:y>>ny++;
        v|=(bit&1)<<i;
    }
    return ((y>>ny)*o->pitch<<ny)+((x>>nx)<<(nx+ny))+v;
}
static unsigned delta64(rgb64 a,rgb64 b){
    unsigned d=0;
    for(int i=0;i<3;i++)d+=abs(a.c[i]-b.c[i]);
    return d;
}
static unsigned rank64(unsigned mode){
    unsigned sum=0;
    for(unsigned y=24;y<111;y++)for(unsigned x=24;x<111;x++){
        unsigned p=offset64(x,y,mode),r=offset64(x+1,y,mode),b=offset64(x,y+1,mode);
        if(p>=BLOCKS*BLOCKS || r>=BLOCKS*BLOCKS || b>=BLOCKS*BLOCKS)return UINT32_MAX;
        sum+=delta64(decode1(source64+p*8,7),decode1(source64+r*8,4));
        sum+=delta64(decode1(source64+p*8,13),decode1(source64+b*8,1));
    }
    return sum;
}
static void pack64(unsigned char *dst,unsigned *pos,unsigned v,unsigned n){
    for(unsigned i=0;i<n;i++,(*pos)++)dst[*pos/8]|=((v>>i)&1)<<(*pos%8);
}
// Opaque BC7 mode 6. Orient endpoints to fit the three-bit anchor.
static void encode7(rgb64 block[16],unsigned char *dst){
    static const unsigned weights[]={0,4,9,13,17,21,26,30,34,38,43,47,51,55,60,64};
    unsigned lo=0,hi=0,maxd=0,index[16]={0};
    for(int i=0;i<16;i++)for(int j=0;j<i;j++){
        unsigned d=delta64(block[i],block[j]);
        if(d>maxd){lo=j;hi=i;maxd=d;}
    }
    rgb64 a=block[lo],b=block[hi];
    for(int i=0;i<16;i++){
        unsigned best=UINT32_MAX;
        for(unsigned j=0;j<16;j++){
            unsigned err=0;
            for(int k=0;k<3;k++){
                int c=((64-weights[j])*(a.c[k]|1)+weights[j]*(b.c[k]|1)+32)>>6;
                int e=c-block[i].c[k];err+=e*e;
            }
            if(err<best){best=err;index[i]=j;}
        }
    }
    if(index[0]>7){
        rgb64 t=a;a=b;b=t;
        for(int i=0;i<16;i++)index[i]=15-index[i];
    }
    memset(dst,0,16);
    unsigned pos=0;
    pack64(dst,&pos,64,7);
    for(int k=0;k<3;k++){
        pack64(dst,&pos,a.c[k]>>1,7);pack64(dst,&pos,b.c[k]>>1,7);
    }
    pack64(dst,&pos,65535,16);
    for(int i=0;i<16;i++)pack64(dst,&pos,index[i],i?4:3);
}
static inline int detect_order(void){
    unsigned best=UINT32_MAX,mode=0;
    for(unsigned i=0;i<sizeof orders/sizeof orders[0];i++){
        unsigned score=rank64(i);
        if(score<best){best=score;mode=i;}
    }
    if(best==UINT32_MAX)return -1;
    return (int)mode;
}
// Each destination texel covers 536/256 by 301.5/256 source pixels.
// Integrate the exact centered 16:9 crop once, before BC7 encoding.
static rgb64 sample_wide(const unsigned char *src,unsigned x,unsigned y){
    enum { UNIT=512, DX=1072, DY=603, TOP=(536*UNIT-256*DY)/2 };
    unsigned left=x*DX,top=TOP+y*DY,right=left+DX,bottom=top+DY;
    unsigned sum[3]={0};
    for(unsigned v=top/UNIT;v*UNIT<bottom;v++){
        unsigned h=((v+1)*UNIT<bottom?(v+1)*UNIT:bottom)-(v*UNIT>top?v*UNIT:top);
        for(unsigned u=left/UNIT;u*UNIT<right;u++){
            unsigned w=((u+1)*UNIT<right?(u+1)*UNIT:right)-(u*UNIT>left?u*UNIT:left);
            rgb64 px=decode1(src+8*((v/4)*BLOCKS+u/4),(v%4)*4+u%4);
            for(int c=0;c<3;c++)sum[c]+=px.c[c]*w*h;
        }
    }
    rgb64 value;
    for(int c=0;c<3;c++)value.c[c]=(sum[c]+DX*DY/2)/(DX*DY);
    return value;
}
static inline int convert_full(unsigned char *dst,unsigned char *original,int mode){
    if(mode!=0 && mode!=5)return -1;
    for(unsigned y=0;y<BLOCKS;y++)for(unsigned x=0;x<BLOCKS;x++){
        unsigned offset=offset64(x,y,mode);
        if(offset>=CAP_BLOCKS)return -1;
        memcpy(original+8*(y*BLOCKS+x),source64+8*offset,8);
    }
    for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){
        rgb64 block[16];
        for(unsigned i=0;i<16;i++)
            block[i]=sample_wide(original,x*4+i%4,y*4+i/4);
        encode7(block,dst+16*tile7(x,y));
    }
    return mode;
}
