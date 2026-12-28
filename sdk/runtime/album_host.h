#include "photo_name.h"
#include "photo_order.h"
enum { BLOCKS=134, SOURCE_BYTES=BLOCKS*BLOCKS*8, CAP_BLOCKS=160*144, CAP_BYTES=CAP_BLOCKS*8 };
#include "photo_edges.h"

// Only a Gallery ID crosses the request boundary. Resolve the texture here,
// check its format, and use the same guarded pixel path as the display.
static uint64_t album_surface(const struct album_query *q){
    struct photo_name name;
    if(!g_session || !g_build_known || g_pid!=q->pid || !ot_game_ok() || paused332() ||
       game_leaving() || !make_photo_name(q->photo,&name))return 0;
    uint32_t h;
    uint64_t key=name.lower;
    int hit=ot_store_key(key,&h);
    if(!hit){ key=name.upper; hit=ot_store_key(key,&h); }
    if(hit!=1)return 0;
    uint64_t t=ot_member_key(key,name.member,h);
    if(!t)t=ot_member_key(key,name.other,h);
    uint8_t header[64];
    if(!txp(t) || ot_dr(t,header,sizeof header))return 0;
    uint64_t type,image;
    uint16_t w,height;
    memcpy(&type,header,8); memcpy(&image,header+24,8);
    memcpy(&w,header+56,2); memcpy(&height,header+58,2);
    if(type!=TX_VT || w!=height || image<FB_GPU_LO || image>FB_GPU_HI-CAP_BYTES)return 0;
    if(w==536 && header[63]==0x47 && q->length==(q->edges?CAP_BYTES-SOURCE_BYTES:SOURCE_BYTES))return image;
    if(w==256 && header[63]==0x62 && !q->edges && q->length==65536)return image;
    return 0;
}
static int album_run(uint64_t a,void *b,unsigned n){return dr_pixels(a,b,n);}
static void album_export(const struct album_query *q){
    static unsigned char pixels[CAP_BYTES];
    if(q->edges>1)return;
    uint64_t image=album_surface(q);
    int ok=image && (q->edges?read_edges(image,pixels,album_run):!dr_pixels(image,pixels,q->length))
           && album_surface(q)==image;
    if(!ok){L("MG394 album surface unavailable edges=%u resolved=%d",q->edges,image!=0);image=0;}
    unlink(SUN_FRAME ".tmp");
    int fd=open(SUN_FRAME ".tmp",O_WRONLY|O_CREAT|O_EXCL,0600);
    FILE *f=fd<0?NULL:fdopen(fd,"wb");
    if(fd>=0 && !f){close(fd);unlink(SUN_FRAME ".tmp");}
    if(!f){L("MG394 album staging unavailable");return;}
    int written=fwrite(q,1,sizeof *q,f)==sizeof *q && fwrite(&image,1,sizeof image,f)==sizeof image &&
        (!ok || fwrite(pixels+(q->edges?SOURCE_BYTES:0),1,q->length,f)==q->length);
    if(fclose(f) || !written || rename(SUN_FRAME ".tmp",SUN_FRAME)){
        unlink(SUN_FRAME ".tmp"); L("MG394 album staging failed");
    }else album_expiry=phone_now()+2.0;
}
