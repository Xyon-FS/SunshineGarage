#pragma once
// Only request the additional BC1 blocks that belong to the visible M5 frame.
// Every requested run is compared across both reads before saving a preview.
static int read_edges(uint64_t image,unsigned char *dst,int (*read_run)(uint64_t,void *,unsigned)){
    static unsigned char needed[CAP_BLOCKS];
    memset(needed,0,sizeof needed);
    for(unsigned y=0;y<BLOCKS;y++)for(unsigned x=0;x<BLOCKS;x++){
        unsigned p=offset64(x,y,5);
        if(p>=CAP_BLOCKS || needed[p])return 0;
        needed[p]=1;
    }
    memset(dst+SOURCE_BYTES,0,CAP_BYTES-SOURCE_BYTES);
    for(unsigned p=BLOCKS*BLOCKS;p<CAP_BLOCKS;){
        if(!needed[p]){p++;continue;}
        unsigned start=p;
        while(p<CAP_BLOCKS && needed[p] && p-start<512)p++;
        if(read_run(image+start*8,dst+start*8,(p-start)*8))return 0;
    }
    return 1;
}
