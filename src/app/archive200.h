static int details368;
#pragma once
#include <errno.h>
#include <sys/stat.h>
#ifdef INTEGRATION_TEST
#define ARCHIVE_DIR "photos"
#elif defined(IDS_TEST)
#define ARCHIVE_DIR "."
#else
#define ARCHIVE_DIR FB_APPS "/garagefoto/photos"
#endif
struct photo_key {uint32_t id[4],item;};
#define PHOTO_CAR struct photo_key
#include "../garage-foto93/photo_archive.h"
#include "hd_pair.h"
static unsigned char decoded_pair[2][BYTES],decoded_thumb[THUMB_BYTES];
static struct photo_key target_car;
static struct vehicle_copy saved;
static struct photo_key wanted;
static unsigned revision,loading_revision;
static int pair_displayed,holding_pair;
static int personal_visible,preview_wait,preview_failed;
static char visible_digest[65];
static int photo_pending,photo_busy,photo_pid,missing;
enum { CATALOG, PERSONAL, PENDING, CACHE_SIZE=16 };
static struct preview_entry { struct photo_key car; char digest[65]; unsigned char pixels[2][BYTES],thumb[THUMB_BYTES]; } cache[CACHE_SIZE];
static unsigned cached, cursor;
enum { WAIT_HD=1, WAIT_THUMB, WAIT_COVER, COVER=4, WAIT_FREE=7 };
static int covered;
static const int preview_slots[]={PIC_THUMB,PIC_THUMB_B,PIC_THUMB_C};
static struct thumb_state {
    double reuse_at;
    struct photo_key key;
    char digest[65];
    int valid,disabled;
} thumbs[3];
static int next_thumb,requested_thumb,resident_hit;
static void set_layer(int layer){
    if(covered>=COVER && covered!=layer)thumbs[covered-COVER].reuse_at=phone_now()+0.067;
    covered=layer;
}
static double cover_at;
static const struct preview_entry *deferred;
static void send_pair(const struct preview_entry *copy);
double thumb_due(void){
    if(!visible || mg_paused() || phone_shown()!=1 ||
       (preview_wait!=WAIT_COVER && preview_wait!=WAIT_THUMB && preview_wait!=WAIT_FREE))return -1;
    double left=cover_at-phone_now();
    return left>0?left:0;
}
static double preview_start314,preview_sent314,preview_done314;
static int preview_hit314,reading314;
// Only shorten the socket wait while a foreground file read is outstanding.
// App, camera and inventory ticks retain their original cadence.
int mg_reading314(void){
    return reading314 && visible && !mg_paused() && phone_shown()==1;
}
static void load_photo(void);
// Cache only confirmed absent files, never a decoding error or canceled read.
static struct photo_key absent[CACHE_SIZE];
static unsigned absent_count,absent_cursor;
static unsigned warm_epoch;
static int warm_busy,warm_direction=1;
static unsigned warm_tried;
static double warm_next;
static void forget_absent(void){absent_count=absent_cursor=0;warm_epoch++;warm_tried=0;}
static void reset_cache(void){
    forget_absent();
    cached=cursor=0;
    for(int i=0;i<3;i++)thumbs[i].valid=thumbs[i].disabled=0;
}
// This delay only covers a vehicle change. Never delay camera or quote availability.
static int moving318;
static double catalog_at318;
static unsigned catalog_rev318;
static const char *catalog_caption318;
double mg_catalog_due318(void){
    if(!catalog_caption318 || mg_paused() || !visible || !phone_live())return -1;
    double left=catalog_at318-phone_now();
    return left>0?left:0;
}
static void reveal318(void){
    if(mg_catalog_due318()!=0)return;
    const char *caption=catalog_caption318;
    catalog_caption318=NULL;
    if(catalog_rev318!=revision || personal_visible || preview_wait)return;
    if(!details368)phone_text(TXT_R3,caption);
    set_layer(0);holding_pair=pair_displayed=0;phone_int(INT_PERSONAL,CATALOG);
    phone_log("PhotoB4 catalog page=%d delay_ms=%d",page,(int)((phone_now()-preview_start314)*1000));
}
static void show_catalog(const char *caption){
    if(!personal_visible && catalog_rev318==revision && catalog_at318>phone_now()){
        catalog_caption318=caption;
        return;
    }
    catalog_caption318=NULL;
    preview_wait=0;personal_visible=0;
    if(!details368)phone_text(TXT_R3,caption);
    set_layer(0);holding_pair=pair_displayed=0;phone_int(INT_PERSONAL,CATALOG);
}
// Only reveal the current generation, including on an archive cache hit.

#ifdef IDS_TEST
int hold_preview313,hold_right_b1,hold_thumb_b4;
#endif
// Keep the last three thumbnails in their actual display slots. Never overwrite
// a visible slot, even if a selection changes before the previous ACK arrives.
static void schedule_thumb(void){
    double now=phone_now(),earliest=now+0.067;
    int slot=-1,available=0;
    resident_hit=0;
    for(int j=0;j<3;j++){
        int i=(next_thumb+j)%3;
        struct thumb_state *t=&thumbs[i];
        if(t->disabled)continue;
        if(t->valid && !memcmp(&t->key,&deferred->car,sizeof t->key) &&
           !memcmp(t->digest,deferred->digest,sizeof t->digest) &&
           phone_picture_shown(preview_slots[i])){
            slot=i;resident_hit=1;break;
        }
        if(covered==COVER+i)continue;
        available=1;
        if(t->reuse_at<earliest)earliest=t->reuse_at;
        if(slot<0 && t->reuse_at<=now)slot=i;
    }
    if(slot<0 && !available){
        // Only the visible slot is usable. Preserve the stable cover until HD.
        preview_wait=WAIT_COVER;cover_at=now+0.067;
        return;
    }
    if(slot<0){cover_at=earliest;return;}
    requested_thumb=slot;
    if(!resident_hit){
        struct thumb_state *t=&thumbs[slot];
        t->valid=0;
        if(phone_picture(preview_slots[slot],deferred->thumb,THUMB_BYTES)){
            if(slot)thumbs[slot].disabled=1;
            set_layer(PENDING);holding_pair=pair_displayed=0;
            phone_int(INT_PERSONAL,PENDING);
            preview_wait=WAIT_COVER;cover_at=now+0.067;
            return;
        }
        t->key=deferred->car;
        memcpy(t->digest,deferred->digest,sizeof t->digest);
        t->valid=1;
        next_thumb=(slot+1)%3;
    }
    preview_wait=WAIT_THUMB;
    cover_at=now+0.150;
}
static void reveal313(void){
    // A delayed packet must not leave the previous car visible indefinitely.
    if(holding_pair && !preview_wait && !covered && !catalog_caption318 && visible && phone_now()-preview_start314>=0.100){
        set_layer(0);holding_pair=pair_displayed=0;
        phone_int(INT_PERSONAL,PENDING);
    }
    if(!preview_wait || !visible)return;
#ifdef IDS_TEST
    if(hold_preview313)return;
#endif
    if(preview_wait==WAIT_FREE){
        if(thumb_due()!=0)return;
        schedule_thumb();
        if(preview_wait!=WAIT_THUMB)return;
    }
    if(preview_wait==WAIT_THUMB || preview_wait==WAIT_COVER){
        if(mg_paused() || phone_shown()!=1)return;
        if(preview_wait==WAIT_THUMB){
            int ready=phone_picture_shown(preview_slots[requested_thumb]);
#ifdef IDS_TEST
            if(hold_thumb_b4)ready=0;
#endif
            if(!ready && thumb_due()!=0)return;
            // Host ACK confirms texture contents, not a rendered frame.
            // Cover the pair for two frame intervals before touching either half.
            phone_log("PreviewABC page=%d ram=%d slot=%d resident=%d ready=%d ms=%d",page,
                      preview_hit314,requested_thumb,resident_hit,ready,(int)((phone_now()-preview_start314)*1000));
            if(!ready){
                thumbs[requested_thumb].valid=0;
                if(requested_thumb)thumbs[requested_thumb].disabled=1;
            }
            int replacing_hd=holding_pair;
            set_layer(ready?COVER+requested_thumb:PENDING);
            holding_pair=pair_displayed=0;
            phone_int(INT_PERSONAL,covered);
            cover_at=phone_now()+0.067;
            // A resident thumbnail has no transfer delay. Budget three frames
            // from selection for the UI to hide the HD pair before rewriting it.
            if(replacing_hd && cover_at<preview_start314+0.100)
                cover_at=preview_start314+0.100;
            preview_wait=WAIT_COVER;
            return;
        }
        if(thumb_due()!=0)return;
        send_pair(deferred);
        return;
    }
    // Both calls set the transport watch mask, even when the left tile is late.
    int left=phone_picture_shown(PIC_ARCHIVE);
    int right=phone_picture_shown(PIC_ARCHIVE_RIGHT);
#ifdef IDS_TEST
    if(hold_right_b1)right=0;
#endif
    if(!left || !right){
        if(!mg_paused() && phone_shown()==1 && phone_now()-preview_sent314>2.0){
            phone_log("PhotoB4 preview timeout page=%d left=%d right=%d",page,left,right);
            preview_wait=0;preview_failed=1;
            set_layer(0);holding_pair=pair_displayed=0;phone_int(INT_PERSONAL,CATALOG);
        }
        return;
    }
    preview_wait=0;
    double now=phone_now();
#if !defined(IDS_TEST) && !defined(PHOTO_TEST)
    extern void mg_preview316(void);
    mg_preview316();
#endif
    phone_log("MG394 preview page=%d cache=%d load_ms=%d delivery_ms=%d ack_ms=%d total_ms=%d",
        page,preview_hit314,(int)((preview_sent314-preview_start314)*1000),
        preview_hit314?0:(int)((preview_sent314-preview_done314)*1000),
        (int)((now-preview_sent314)*1000),(int)((now-preview_start314)*1000));
    if(!details368)phone_text(TXT_R3,"Custom photo");
    set_layer(0);holding_pair=0;pair_displayed=1;phone_int(INT_PERSONAL,PERSONAL);
}
static void show_personal(const struct preview_entry *copy){
    memcpy(visible_digest,copy->digest,sizeof visible_digest);
    personal_visible=1;
    preview_failed=0;
    if(holding_pair || covered){
        deferred=copy;
        preview_sent314=phone_now();
        preview_wait=WAIT_FREE;
        cover_at=phone_now();
        reveal313();
        return;
    }
    send_pair(copy);
}
static void send_pair(const struct preview_entry *copy){
    preview_wait=0;
#if defined(IDS_TEST) || defined(PHOTO_TEST)
    if(phone_picture(PIC_ARCHIVE,copy->pixels[0],BYTES)<0 ||
       phone_picture(PIC_ARCHIVE_RIGHT,copy->pixels[1],BYTES)<0)
#else
    extern int sunshine_pair(const unsigned char *,const unsigned char *);
    if(sunshine_pair(copy->pixels[0],copy->pixels[1])<0)
#endif
    {
        preview_failed=1;
        set_layer(0);holding_pair=pair_displayed=0;phone_int(INT_PERSONAL,CATALOG);
        phone_log("PhotoB4 upload refused page=%d",page);return;
    }
    preview_sent314=phone_now();
    preview_wait=WAIT_HD;
    reveal313();
}

static void hide_photo(void){
    catalog_caption318=NULL;catalog_at318=0;
    if(!photo_busy)reading314=0;
    preview_wait=0;personal_visible=0;
    revision++;
    photo_pending=0;
    reset_cache();
    set_layer(0);holding_pair=pair_displayed=0;phone_int(INT_PERSONAL,CATALOG);
    if(!details368)phone_text(TXT_R3," ");
}
static void select_photo(const struct photo_key *v){
    preview_start314=phone_now();
    warm_next=preview_start314+0.150;
    warm_tried=0;
    preview_hit314=0;
    if(!photo_busy)reading314=0;
    preview_wait=0;personal_visible=0;
    revision++;
    catalog_caption318=NULL;
    catalog_rev318=revision;
    // Native catalog streaming can outlast the first two display frames.
    // Known catalog-to-catalog moves bypass this guard below.
    catalog_at318=moving318?preview_start314+((pair_displayed || covered)?0.117:0.050):0;
    photo_pending=0;
    // State 3 keeps the complete pair on screen but disables Restore until both ACKs.
    if(!moving318){set_layer(0);pair_displayed=0;}
    holding_pair=pair_displayed;
    phone_int(INT_PERSONAL,covered?covered:holding_pair?3:PENDING);
    if(!details368)phone_text(TXT_R3," ");
    for(unsigned i=0;i<cached;i++){
        if(!memcmp(v,&cache[i].car,sizeof *v)){
            preview_hit314=1;show_personal(&cache[i]);return;
        }
    }
    for(unsigned i=0;i<absent_count;i++){
        if(!memcmp(v,&absent[i],sizeof *v)){
            if(!covered && !holding_pair)catalog_at318=0;
            phone_log("CatalogABC hit page=%d guarded=%d",page,catalog_at318>0);
            show_catalog("Catalog");
            return;
        }
    }
    wanted=*v;
    photo_pending=1;
    load_photo();
}
static int photo_path(char *path,size_t size,const struct photo_key *key){
    const uint32_t *id=key->id;
    int n=snprintf(path,size,ARCHIVE_DIR "/v66_%08X_%08X%08X%08X%08X.dat",
             key->item,id[0],id[1],id[2],id[3]);
    return n>0 && (size_t)n<size;
}
static int archive_path(char *path,size_t size){return photo_path(path,size,&target_car);}
extern int preview_wide(unsigned char *pixels);
#include "neighbors.h"
static void *read_photo(void *unused){
    char path[256];
    if(!archive_path(path,sizeof path)){missing=0;return NULL;}
    errno=0;
    int ok=archive_read(path,&saved,&target_car);
    missing=!ok && errno==ENOENT;
    // Only the display cache is transformed. Keep the original digest for replacement.
    if(ok && !has_original(&saved) && !preview_wide(saved.pixels))return NULL;
    if(ok && !hd_pair(&saved,decoded_pair[0],decoded_pair[1]))return NULL;
    if(ok)make_thumb(decoded_pair[0],decoded_pair[1],decoded_thumb);
    preview_done314=phone_now();
    return ok?&saved:NULL;
}
static void photo_done(void *result,int status,void *arg){
    reading314=0;photo_busy=0;
    if(loading_revision!=revision || !visible || !supported(photo_pid)){
        load_photo();return;
    }
    if(status!=PHONE_JOB_DONE || !result){
        if(status==PHONE_JOB_DONE && missing){
            absent[absent_cursor]=target_car;
            absent_cursor=(absent_cursor+1)%CACHE_SIZE;
            if(absent_count<CACHE_SIZE)absent_count++;
        }
        show_catalog(missing && status==PHONE_JOB_DONE?"Catalog":"Catalog | Copy unreadable");
        return;
    }
    struct preview_entry *entry=&cache[cursor];
    entry->car=saved.car;
    memcpy(entry->digest,saved.digest,sizeof entry->digest);
    memcpy(entry->pixels,decoded_pair,sizeof decoded_pair);
    memcpy(entry->thumb,decoded_thumb,sizeof decoded_thumb);
    cursor=(cursor+1)%CACHE_SIZE;
    if(cached<CACHE_SIZE)cached++;
    show_personal(entry);
}
static void load_photo(void){
    if(!photo_pending || photo_busy || running || !visible || !supported(job.pid))return;
    if(warm_busy && warm.epoch==warm_epoch && !memcmp(&wanted,&warm.key,sizeof wanted)){
        reading314=1;return;
    }
    if(warm_busy)phone_job_cancel_owner(402);
    target_car=wanted;
    photo_pid=job.pid;
    loading_revision=revision;
    photo_pending=0;
    photo_busy=1;
    reading314=1;
    if(phone_job_for(2,read_photo,NULL,photo_done)<0){
        reading314=0;
        photo_busy=0;show_catalog("Catalog | Read paused");
    }
}


static int restoring;
static char restore_digest[65];
static void *restore_file(void *unused){
    char path[256],backup[336];
    struct stat st;
    if(!archive_path(path,sizeof path) || lstat(path,&st) || !S_ISREG(st.st_mode) ||
       !archive_read(path,&saved,&target_car) ||
       memcmp(saved.digest,restore_digest,sizeof restore_digest))return NULL;
    // Keep the verified private image outside the active lookup, even if it
    // was the only copy. Never touch the Gallery or the replacement backup.
    int n=snprintf(backup,sizeof backup,"%s.%s.off",path,restore_digest);
    if(n<=0 || (size_t)n>=sizeof backup || phone_job_cancelled() ||
       !supported(photo_pid) || phone_shown()!=1)return NULL;
    if(!lstat(backup,&st) || errno!=ENOENT)return NULL;
    return rename(path,backup)==0?&saved:NULL;
}
static void restore_done(void *result,int status,void *arg){
    restoring=0;photo_busy=0;
    reset_cache();
    if(loading_revision!=revision || !visible || !supported(photo_pid)){
        load_photo();return;
    }
    if(status==PHONE_JOB_DONE && result){
        show_catalog("Catalog");
        phone_text(TXT_R2,"Catalog photo restored");
    }else{
        phone_text(TXT_R2,"Restore failed");
        select_photo(&target_car);
    }
}
static void restore_catalog(const struct photo_key *v){
    if(photo_busy || photo_pending || !personal_visible || phone_shown()!=1)return;
    target_car=*v;
    photo_pid=job.pid;
    memcpy(restore_digest,visible_digest,sizeof restore_digest);
    loading_revision=revision;
    photo_busy=1;
    if(phone_job_for(2,restore_file,NULL,restore_done)<0){
        photo_busy=0;phone_text(TXT_R2,"Queue busy");return;
    }
    restoring=1;reset_cache();
    phone_text(TXT_R2,"Restoring photo");
}
