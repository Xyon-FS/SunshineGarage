#include <assert.h>
#include "sha256.h"
#include "convert.h"
struct key { uint32_t id[4],item; };
#define PHOTO_CAR struct key
#include "photo_archive.h"
static struct vehicle_copy a,b;
static unsigned char reference[ORIGINAL_BYTES];
static void write_test(size_t n){
    FILE *f=fopen("photo.test","wb");
    assert(f && fwrite(&a,1,n,f)==n && !fclose(f));
}
int main(void){
    a.id=12;a.car.item=17;
    memcpy(a.magic,"GF66",4);
    digest(&a,a.digest);
    write_test(FILE_BYTES);
    assert(archive_read("photo.test",&b,&a.car) && same_copy(&a,&b));
    memcpy(a.magic,"GF67",4);
    for(int mode=0;mode<=5;mode+=5){
        for(unsigned y=0;y<BLOCKS;y++)for(unsigned x=0;x<BLOCKS;x++){
            unsigned char *p=reference+8*(y*BLOCKS+x);
            // Red outside the crop, blue inside. Vary unused endpoints.
            p[0]=y<29 || y>104?0:31;p[1]=p[0]?0:248;
            p[2]=x;p[3]=y;
            memcpy(source64+8*offset64(x,y,mode),p,8);
        }
        assert(convert_full(a.pixels,a.original,mode)==mode);
        assert(!memcmp(reference,a.original,sizeof reference));
        for(unsigned i=0;i<BYTES;i+=16)assert((a.pixels[i]&127)==64);
        for(unsigned i=0;i<256;i++){
            assert(sample_wide(a.original,i,0).c[2]==255);
            assert(sample_wide(a.original,i,255).c[2]==255);
        }
        digest(&a,a.digest);
        write_test(archive_bytes(&a));
        assert(archive_read("photo.test",&b,&a.car) && same_copy(&a,&b));
        struct key wrong={0};
        assert(!archive_read("photo.test",&b,&wrong));
        write_test(archive_bytes(&a)-1);
        assert(!archive_read("photo.test",&b,&a.car));
        a.original[ORIGINAL_BYTES-1]^=1;
        write_test(archive_bytes(&a));
        assert(!archive_read("photo.test",&b,&a.car));
    }
    remove("photo.test");
    puts("PASS original BC1 blocks M0/M5, centered crop, GF66/GF67, identity, truncation and corruption");
}
