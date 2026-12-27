#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "photo_key.h"

struct photo_name {uint32_t id,member,other; uint64_t lower,upper;};
static void gallery_label(char out[40],uint32_t id){
    snprintf(out,40,"GALLERY_APP_%d",(int32_t)id);
}
static uint32_t member_key(const char *text){
    uint32_t h=0;
    for(;*text;++text){
        h+=(unsigned char)*text;
        h+=h<<10;
        h^=h>>6;
    }
    h+=h<<3;
    h^=h>>11;
    return h+(h<<15);
}
static int make_photo_name(uint32_t id,struct photo_name *out){
    if(!id || id==UINT32_MAX)return 0;
    char upper[40],lower[40];
    gallery_label(upper,id);
    snprintf(lower,sizeof lower,"gallery_app_%d",(int32_t)id);
    *out=(struct photo_name){id,member_key(lower),member_key(upper),tex_key(lower),tex_key(upper)};
    return 1;
}
