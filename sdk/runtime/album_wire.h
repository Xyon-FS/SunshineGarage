#pragma once
#define SUN_ALBUM 231
#define SUN_FRAME FB_APPS "/garagename/.capture"
struct album_query {
    struct ph_hdr h;
    uint32_t photo, serial, length, edges;
    int32_t pid;
};
