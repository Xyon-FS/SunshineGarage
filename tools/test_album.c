/* Exercise both ends of the photo transfer against a synthetic Gallery. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include "proto.h"
#undef FB_APPS
#define FB_APPS "."
#include "copy_bounds.h"
#include "album_wire.h"
#define L(...) ((void)0)
#define TX_VT 42
static int g_pid=12,g_build_known=1,g_session=1,g_sock,g_host;
static double album_expiry;
static double phone_now(void){return 1;}
static int ot_game_ok(void){return 1;}
static int paused332(void){return 0;}
static int game_leaving(void){return 0;}
static int ot_store_key(uint64_t key,uint32_t *h){*h=1;return 1;}
static uint64_t ot_member_key(uint64_t k,uint32_t m,uint32_t h){return 1;}
static int txp(uint64_t t){return t==1;}
static unsigned char header[64];
static int ot_dr(uint64_t t,void *b,unsigned n){memcpy(b,header,n);return 0;}
static int fail,changed;
static int dr_pixels(uint64_t addr,void *b,size_t n){
    if(changed)header[24]++;
    memset(b,77,n);
    return fail;
}
#include "album_host.h"
static int phone_game_pid(void){return g_pid;}
static int phone_job_cancelled(void){return 0;}
static void hdr(struct ph_hdr *h,int t,size_t n){h->type=t;h->len=n;}
static int stale,truncate_reply;
static int deliver(const struct album_query *q){
    struct album_query copy=*q;
    if(stale)copy.serial--;
    album_export(&copy);
    if(truncate_reply)assert(!truncate(SUN_FRAME,sizeof copy+10));
    return sizeof copy;
}
#define sendto(s,q,n,f,a,l) deliver(q)
#define usleep(n) ((void)0)
#include "album_client.h"
int main(void){
    mkdir("garagename",0700);
    uint64_t image=FB_GPU_LO;
    memcpy(header+24,&image,8);
    header[0]=TX_VT;header[57]=header[59]=1;header[63]=0x62;
    unsigned char data[CAP_BYTES];
#define READ(n,e) sun_album_read(12,99,image,data,n,e)
    assert(READ(65536,0) && data[65535]==77);
    assert(!READ(SOURCE_BYTES,0));
    header[56]=header[58]=24;header[57]=header[59]=2;header[63]=0x47;
    assert(READ(SOURCE_BYTES,0) && data[SOURCE_BYTES-1]==77);
    assert(READ(CAP_BYTES-SOURCE_BYTES,1));
    for(unsigned y=0;y<134;y++)for(unsigned x=0;x<134;x++){
        unsigned off=offset64(x,y,5)*8;
        if(off>=SOURCE_BYTES)assert(data[off-SOURCE_BYTES]==77);
    }
    stale=1;assert(!READ(SOURCE_BYTES,0));stale=0;
    truncate_reply=1;assert(!READ(SOURCE_BYTES,0));truncate_reply=0;
    fail=1;assert(!READ(SOURCE_BYTES,0));fail=0;
    changed=1;assert(!READ(SOURCE_BYTES,0));
    assert(access(SUN_FRAME,F_OK) && access(SUN_FRAME ".reading",F_OK) && access(SUN_FRAME ".tmp",F_OK));
    puts("PASS Gallery import, M5 edges, stale/truncated/failed/changed replies");
}
