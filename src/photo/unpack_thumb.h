#ifndef SUNSHINE_UNPACK_THUMB
#define SUNSHINE_UNPACK_THUMB
static void unpack_preview(const unsigned char *src,rgb64 block[16]){
    static const unsigned weights[]={0,4,9,13,17,21,26,30,34,38,43,47,51,55,60,64};
    uint64_t endpoints,indices;
    memcpy(&endpoints,src,8);
    memcpy(&indices,src+8,8);
    unsigned a[3],b[3];
    for(unsigned c=0;c<3;c++){
        a[c]=((endpoints>>(7+14*c))&127)*2+(endpoints>>63);
        b[c]=((endpoints>>(14+14*c))&127)*2+(indices&1);
    }
    for(unsigned i=0;i<16;i++){
        unsigned w=weights[i?((indices>>(4*i))&15):((indices>>1)&7)];
        for(int c=0;c<3;c++)block[i].c[c]=((64-w)*a[c]+w*b[c]+32)>>6;
    }
}
#endif
