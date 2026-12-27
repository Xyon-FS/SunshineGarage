#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "sha256.h"
struct key { uint32_t id[4],item; };
#define PHOTO_CAR struct key
#include "../garage-foto93/photo_archive.h"
#include "hd_pair.h"
#include "../photo/preview.h"
static struct vehicle_copy src,before;
static unsigned char a[BYTES+2],b[BYTES+2];

int main(void){
    memset(a,0x55,sizeof a);
    memset(b,0x55,sizeof b);
    memcpy(src.magic,"GF66",4);
    assert(!hd_pair(&src,a+1,b+1));
    for(unsigned i=0;i<sizeof a;i++)assert(a[i]==0x55 && b[i]==0x55);
    for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){
        rgb64 block[16];
        for(unsigned i=0;i<16;i++)for(unsigned c=0;c<3;c++)
            block[i].c[c]=(x*55+y*9+i*91+c*11)%256;
        encode7(block,src.pixels+16*tile7(x,y));
    }
    assert(preview_wide(src.pixels));
    before=src;
    assert(hd_pair(&src,a+1,b+1));
    assert(!memcmp(&before,&src,sizeof src));
    for(unsigned y=0;y<64;y++)for(unsigned x=0;x<128;x++){
        rgb64 in[16],out[16];
        unpack_preview(src.pixels+16*tile7(x/2,y),in);
        unpack_preview((x<64?a:b)+1+16*tile7(x%64,y),out);
        for(unsigned i=0;i<16;i++)assert(!delta64(out[i],in[4*(i/4)+2*(x%2)+(i%4)/2]));
    }
    memcpy(src.magic,"GF67",4);
    assert(!hd_pair(&src,a+1,a+1));
    // Red outside the crop. Inside, green on the left and blue on the right.
    for(unsigned y=0;y<134;y++)for(unsigned x=0;x<134;x++){
        unsigned char *p=src.original+8*(y*134+x);
        unsigned color=(y<29 || y>104)?0xf800:x<67?0x07e0:0x001f;
        p[0]=color&255;p[1]=color>>8;
    }
    before=src;
    assert(hd_pair(&src,a+1,b+1));
    assert(!memcmp(&before,&src,sizeof src));
    for(int k=0;k<2;k++){
        unsigned char *out=k?b:a;
        assert(out[0]==0x55 && out[BYTES+1]==0x55);
        for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){
            rgb64 block[16];
            unsigned char *p=out+1+16*tile7(x,y);
            assert((p[0]&127)==64);
            unpack_preview(p,block);
            for(int i=0;i<16;i++)assert(block[i].c[0]<=1 && block[i].c[1+k]==255 && block[i].c[2-k]<=1);
        }
    }
    unsigned char thumb[THUMB_BYTES+2]={0};
    make_thumb(a+1,b+1,thumb+1);
    assert(!thumb[0] && !thumb[THUMB_BYTES+1]);
    for(unsigned y=0;y<32;y++)for(unsigned x=0;x<32;x++){
        rgb64 block[16];
        unpack_preview(thumb+1+16*thumb_tile(x,y),block);
        for(unsigned i=0;i<16;i++)assert(block[i].c[x<16?1:2]==255 && block[i].c[0]<=1);
    }
    puts("PASS PhotoB4 thumbnail crop, both halves and bounds");
    // Both halves together must sample the same area as the archived preview.
    for(unsigned i=0;i<sizeof src.original;i++)src.original[i]=(i*199+17*i/7)%251;
    for(unsigned y=0;y<256;y++)for(unsigned x=0;x<256;x++){
        rgb64 l=hd_sample(src.original,x*2,y),r=hd_sample(src.original,x*2+1,y);
        rgb64 ref=sample_wide(src.original,x,y);
        for(int c=0;c<3;c++)assert(abs(l.c[c]+r.c[c]-2*ref.c[c])<=2);
    }
    puts("PASS HD pair: both BC7 surfaces, seam, centered crop, preservation and GF66 fallback");
}
