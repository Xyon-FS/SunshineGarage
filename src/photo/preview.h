#pragma once
// The app's photo slot is square. Expand the central 256x144 region vertically
// before the UI draws it into the catalog rectangle with Stretch FILL.
// Reuse the same tiled BC7 mode 6 codec as the archive writer.
#include "unpack_thumb.h"
int preview_wide(unsigned char *pixels){
    // Each column is independent. Decode the crop before overwriting that column.
    rgb64 strip[144][4],block[16];
    for(unsigned x=0;x<64;x++){
        for(unsigned y=0;y<36;y++){
            const unsigned char *src=pixels+16*tile7(x,y+14);
            if((src[0]&127)!=64)return 0;
            unpack_preview(src,block);
            memcpy(strip+4*y,block,sizeof block);
        }
        for(unsigned y=0;y<64;y++){
            for(int j=0;j<4;j++){
                int pos=(4*(int)y+j)*18-7;
                if(pos<0)pos=0;
                if(pos>143*32)pos=143*32;
                int row=pos/32,t=pos%32,next=row+(t!=0);
                for(int i=0;i<4;i++)for(int c=0;c<3;c++)
                    block[4*j+i].c[c]=((32-t)*strip[row][i].c[c]+t*strip[next][i].c[c]+16)/32;
            }
            encode7(block,pixels+16*tile7(x,y));
        }
    }
    return 1;
}
