#pragma once
#include "../garage-foto93/convert.h"
#include "../probe148/unpack_thumb.h"

enum { THUMB_BYTES=128*128 };
// Two 16-block tiles per row instead of four on the HD surfaces.
static unsigned thumb_tile(unsigned x,unsigned y){
    return tile7(x,y)-(y>>4)*512;
}
// Average 4x2 pixels in the final cropped pair. Works for GF66 and GF67.
static void make_thumb(const unsigned char *left,const unsigned char *right,unsigned char *out){
    for(unsigned y=0;y<32;y++)for(unsigned x=0;x<32;x++){
        rgb64 small[16],block[16];
        for(unsigned i=0;i<4;i++)for(unsigned j=0;j<2;j++){
            unpack_preview((x<16?left:right)+16*tile7((x%16)*4+i,y*2+j),block);
            for(unsigned row=0;row<2;row++)for(unsigned c=0;c<3;c++){
                unsigned sum=0;
                for(unsigned n=0;n<8;n++)sum+=block[row*8+n].c[c];
                small[j*8+row*4+i].c[c]=(sum+4)/8;
            }
        }
        encode7(small,out+16*thumb_tile(x,y));
    }
}

// One 512 x 256 image spanning two independent BC7 surfaces. Use the same
// 536 x 301.5 source crop as sample_wide, with half the horizontal step.
// Keep x global so the filter remains continuous at the 256-pixel seam.
static rgb64 hd_sample(const unsigned char *src,unsigned x,unsigned y){
    enum { UNIT=512, DX=536, DY=603, TOP=(536*UNIT-256*DY)/2 };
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

// GF66 input already passed preview_wide (BC7 mode 6, opaque endpoints).
// Double the width by replicating each source index. Reuse both endpoints
// without recompression. A new anchor above 7 requires reversing the palette.
static int hd_expand(const unsigned char *src,unsigned char *left,unsigned char *right){
    for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){
        const unsigned char *in=src+16*tile7(x,y);
        uint64_t endpoints,indices;
        memcpy(&endpoints,in,8);
        memcpy(&indices,in+8,8);
        if((endpoints&127)!=64 || (endpoints>>49)!=32767 || !(indices&1))return 0;
        for(unsigned half=0;half<2;half++){
            unsigned char *out=(x<32?left:right)+16*tile7((x%32)*2+half,y);
            unsigned flip=half && (indices&(1u<<11));
            uint64_t palette=endpoints,packed=1;
            if(flip){
                // Mode 6 stores two adjacent 7-bit endpoint values per channel.
                for(unsigned pos=7;pos<49;pos+=14){
                    uint64_t diff=((endpoints>>pos)^(endpoints>>(pos+7)))&127;
                    palette^=(diff|(diff<<7))<<pos;
                }
            }
            for(unsigned i=0;i<16;i++){
                unsigned j=(i/4)*4+2*half+(i%4)/2;
                unsigned v=j?(indices>>(4*j))&15:(indices>>1)&7;
                if(flip)v=15-v;
                packed|=(uint64_t)v<<(i?4*i:1);
            }
            memcpy(out,&palette,8);
            memcpy(out+8,&packed,8);
        }
    }
    return 1;
}

// Call only after archive_read has verified the car, file length and digest.
static int hd_pair(const struct vehicle_copy *src,unsigned char *left,unsigned char *right){
    _Static_assert(BYTES==64*64*16 && ORIGINAL_BYTES==134*134*8,"Unexpected photo layout");
    if(!src || !left || !right || left==right)return 0;
    if(!has_original(src))return !memcmp(src->magic,"GF66",4) && hd_expand(src->pixels,left,right);
    for(unsigned y=0;y<64;y++)for(unsigned x=0;x<128;x++){
        rgb64 block[16];
        for(unsigned i=0;i<16;i++)
            block[i]=hd_sample(src->original,x*4+i%4,y*4+i/4);
        encode7(block,(x<64?left:right)+16*tile7(x%64,y));
    }
    return 1;
}
