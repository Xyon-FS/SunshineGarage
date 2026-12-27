#pragma once
#include <stddef.h>
// GF66 contains the original square BC7 photo or an older downsample.
// GF67 contains a ready-to-display BC7 crop followed by every original
// 536x536 BC1 block in row order, excluding GPU padding.
enum { BYTES=65536, ORIGINAL_BYTES=134*134*8 };
struct vehicle_copy {
    char magic[4];
    uint32_t id;
    PHOTO_CAR car;
    char digest[65];
    unsigned char pixels[BYTES], original[ORIGINAL_BYTES];
};
#undef PHOTO_CAR
#define FILE_BYTES offsetof(struct vehicle_copy,original)
_Static_assert(FILE_BYTES==65629,"Garage Foto v66 archive");
static int has_original(const struct vehicle_copy *c){
    return !memcmp(c->magic,"GF67",4);
}
static inline size_t archive_bytes(const struct vehicle_copy *c){
    return FILE_BYTES+(has_original(c)?ORIGINAL_BYTES:0);
}
static inline int same_copy(const struct vehicle_copy *a,const struct vehicle_copy *b){
    return archive_bytes(a)==archive_bytes(b) && !memcmp(a,b,archive_bytes(a));
}
static void digest(const struct vehicle_copy *c,char hex[65]){
    struct sha256 sha;
    sha256_init(&sha);sha256_update(&sha,&c->id,sizeof c->id);
    sha256_update(&sha,&c->car,sizeof c->car);
    sha256_update(&sha,c->pixels,BYTES);
    if(has_original(c))sha256_update(&sha,c->original,ORIGINAL_BYTES);
    sha256_hex(&sha,hex);
}
static int archive_read(const char *path,struct vehicle_copy *c,const void *car){
    FILE *f=fopen(path,"rb");
    if(!f)return 0;
    int ok=fread(c,1,FILE_BYTES,f)==FILE_BYTES;
    if(ok && has_original(c))
        ok=fread(c->original,1,ORIGINAL_BYTES,f)==ORIGINAL_BYTES;
    else if(ok)ok=!memcmp(c->magic,"GF66",4);
    ok=ok && fgetc(f)==EOF && !ferror(f);
    if(fclose(f)||!ok||memcmp(car,&c->car,sizeof c->car)||!c->id)return 0;
    char hex[65];digest(c,hex);
    return !memcmp(hex,c->digest,sizeof hex);
}
