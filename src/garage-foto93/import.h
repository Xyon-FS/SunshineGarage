#pragma once
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include "photo_name.h"
#include "convert.h"
static int layout64,compare_only,recheck_disk,audit_disk;
static int fresh_save,verified_shot;
#ifdef PHOTO_TEST
extern void archive_test_after_commit(const char *path);
#endif
static unsigned char second64[CAP_BYTES];

#define PHOTO_CAR struct record
#include "photo_archive.h"
_Static_assert((int)ORIGINAL_BYTES==(int)SOURCE_BYTES,"BC1 frame size");
static struct record target_car;
static struct vehicle_copy saved,checkfile;
static char note[64];
static int local_busy,local_epoch;
static int read_copy(const char *path,struct vehicle_copy *c){
    return archive_read(path,c,&target_car);
}
static int paths(char *path,char *tmp){
    char folder[200];
#ifdef GARAGE_PHOTO_DIR
    int n=snprintf(folder,sizeof folder,"%s",GARAGE_PHOTO_DIR);
#else
    int n=snprintf(folder,sizeof folder,"%s/photos",phone_dir());
#endif
    if(n<1 || n>=200)return 0;
    const uint32_t *id=target_car.id;
    char key[52];
    snprintf(key,sizeof key,"v66_%08X_%08X%08X%08X%08X",target_car.item,id[0],id[1],id[2],id[3]);
    snprintf(path,256,"%s/%s.dat",folder,key);
    if(tmp){
        if(mkdir(folder,0700)&&errno!=EEXIST)return 0;
        snprintf(tmp,256,"%s/%s.tmp",folder,key);
    }
    return 1;
}
#ifdef GARAGE_REPLACE_HEADER
#include GARAGE_REPLACE_HEADER
#endif
static int commit_copy(void){
    char path[256],tmp[256];
    if(!paths(path,tmp))return 0;
    saved.car=target_car;
    digest(&saved,saved.digest);
    FILE *f=fopen(tmp,"wb");
    if(!f)return 0;
    int ok=fwrite(&saved,1,archive_bytes(&saved),f)==archive_bytes(&saved) && !fflush(f) && !fsync(fileno(f));
    if(fclose(f)||!ok||!read_copy(tmp,&checkfile)||!same_copy(&saved,&checkfile)
#ifdef GARAGE_REPLACE_HEADER
       ||(prior_digest[0] && !prior_matches(path))
#endif
       ||!valid()||rename(tmp,path)){
        unlink(tmp);return 0;
    }
    return 1;
}
// SDK Gallery dictionary access for the current confirmed preview only.
#define OT_INVALID 0x3fffffu
static int txp(uint64_t p){
    return (p>=0x1000000000ull && p<0x2000000000ull) ||
           (p>=0xf000000000ull && p<0xf100000000ull);
}
static int ot_dr(uint64_t a,void *b,unsigned n){
    return !valid() || phone_game_read(a,b,n)!=PHONE_GAME_OK;
}
static uint64_t ot_rq(uint64_t a){uint64_t v;return ot_dr(a,&v,8)?0:v;}
static uint32_t ot_rdw(uint64_t a){uint32_t v;return ot_dr(a,&v,4)?0:v;}
#include "gallery_lookup.h"
static const char *resolve_image(const struct photo_name *name,uint64_t *image,unsigned *length){
    uint32_t h;
    uint64_t key=name->lower;
    int hit=ot_store_key(key,&h);
    if(hit==0){key=name->upper;hit=ot_store_key(key,&h);}
    if(hit!=1)return hit?"Reading dictionary":"Dictionary missing";
    uint64_t t=ot_member_key(key,name->member,h);
    if(!t)t=ot_member_key(key,name->other,h);
    if(!txp(t))return "Image missing";
    unsigned char hdr[64];
    if(ot_dr(t,hdr,sizeof hdr))return "Unreadable data";
    uint64_t type;
    uint16_t w,height;
    memcpy(&type,hdr,8);memcpy(&w,hdr+56,2);memcpy(&height,hdr+58,2);
    if(type!=REF_TEXTURE_VTABLE)return "Unexpected type";
    if(w==536 && height==536 && hdr[63]==0x47)*length=SOURCE_BYTES;
    else if(w==256 && height==256 && hdr[63]==0x62)*length=BYTES;
    else{
        snprintf(note,sizeof note,"%ux%u - formato %02X",w,height,hdr[63]);return note;
    }
    memcpy(image,hdr+24,8);
    if(*image<0x10000000000ull || *image>UINT64_MAX-CAP_BYTES)return "Photo not ready";
    return NULL;
}

// Only request the additional BC1 blocks that belong to the visible M5 frame.
// Every requested run is compared across both reads before saving a preview.
static int read_edges(uint64_t image,unsigned char *dst){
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
        if(!valid() || phone_game_read(image+start*8,dst+start*8,(p-start)*8)!=PHONE_GAME_OK)return 0;
    }
    return 1;
}
static const char *capture(void){
    struct photo_name current;
    if(!make_photo_name(job.photo,&current))return "Invalid ID";
    const char *err=check();
    if(err)return err;
    uint64_t first=0,again=0;
    if(snapshot(&job)!=1 || job.flags!=selected)return "Photo changed";
    unsigned length=0,again_length=0;
    err=resolve_image(&current,&first,&length);
    if(err)return err;
    unsigned char *original=length==BYTES?saved.pixels:source64;
    unsigned char *repeat=length==BYTES?checkfile.pixels:second64;
    layout64=-1;
    for(int pass=0;pass<2;pass++){
        unsigned char *dst=pass?repeat:original;
        for(unsigned i=0;i<length;i+=4096){
            unsigned chunk=length-i<4096?length-i:4096;
            if(!valid() || phone_game_read(first+i,dst+i,chunk)!=PHONE_GAME_OK)return "Unreadable pixels";
        }
        if(length==SOURCE_BYTES){
            if(!pass)layout64=detect_order();
            if(layout64!=0 && layout64!=5)return "Unexpected layout";
            if(layout64==5 && !read_edges(first,dst))return "Unreadable edges";
        }
        if(resolve_image(&current,&again,&again_length)||again!=first||again_length!=length)return "Image changed";
    }
    if(memcmp(original,repeat,layout64==5?CAP_BYTES:length) || snapshot(&job)!=1 || job.flags!=selected)
        return "Photo unstable";
    if(length==SOURCE_BYTES){
        unsigned i=1;
        while(i<length && original[i]==original[0])i++;
        if(i==length)return "Uniform data";
        layout64=convert_full(saved.pixels,saved.original,layout64);
        if(layout64<0 || !valid())return "Conversion failed";
    }
    for(unsigned i=0;i<BYTES;i+=16)if(!saved.pixels[i])return "Invalid BC7 block";
    memcpy(saved.magic,length==SOURCE_BYTES?"GF67":"GF66",4);
    saved.id=job.photo;
    if(compare_only){
        char file[256];
        if(!paths(file,NULL) || !read_copy(file,&checkfile))return "Copy missing or invalid";
        if(checkfile.id!=saved.id)return "ID mismatch";
        if(memcmp(checkfile.magic,saved.magic,4) || memcmp(checkfile.pixels,saved.pixels,BYTES) ||
           (has_original(&saved) && memcmp(checkfile.original,saved.original,ORIGINAL_BYTES)))return "Preview mismatch";
        if(!valid() || snapshot(&job)!=1 || job.flags!=selected || !job.size ||
           job.size!=count || job.codes[0]!=saved.id ||
           memcmp(job.codes,album,count*sizeof *album))return "Album changed";
        saved=checkfile;
        return NULL;
    }
#ifdef GARAGE_REPLACE_HEADER
    if(prior_digest[0])return replace_verified();
#endif
    if(fresh_save){
        char existing[256];
        struct stat st;
        if(!paths(existing,NULL) || !lstat(existing,&st) || errno!=ENOENT)
            return "Copy exists or protected";
    }
    if(!commit_copy())return "Archive error";
    char path[256];
    if(!paths(path,NULL))return "Copy unverified";
#ifdef PHOTO_TEST
    archive_test_after_commit(path);
#endif
    if(!read_copy(path,&checkfile) || !same_copy(&saved,&checkfile))
        return "Copy unverified";
    verified_shot=fresh_save && valid() && snapshot(&job)==1 && job.flags==selected &&
        job.size==count && job.codes[0]==saved.id && !memcmp(job.codes,album,count*sizeof *album);
    return NULL;
}
static void *copy_worker(void *arg){
    if(job.op==DISPLAY){
        const char *err=capture();
        if(err!=note)snprintf(note,sizeof note,"%s",err?err:"Copy saved");
        return err?NULL:&saved;
    }
    char path[256];
    if(recheck_disk){
        if(!paths(path,NULL) || !read_copy(path,&checkfile) || !same_copy(&saved,&checkfile)){
            snprintf(note,sizeof note,"Copy missing or changed");
            return NULL;
        }
        return &saved;
    }
    int ok=paths(path,NULL)&&read_copy(path,&saved);
    if(!ok)snprintf(note,sizeof note,"Copy missing or invalid");
    return ok?&saved:NULL;
}
static void copy_done(void *result,int status,void *arg){
    local_busy=0;
    if(local_epoch!=epoch || !GARAGE_MEDIA_ALLOWED())return;
    if(audit_disk && (phone_game_pid()!=garage_pid || phone_game_supported()!=1)){
        phone_text(TXT_STATUS,"Session changed");return;
    }
    if(status!=PHONE_JOB_DONE)phone_text(TXT_RESULT,"Test interrupted");
    else if(!result)phone_text(TXT_RESULT,note);
    else if(phone_picture(PIC_ARCHIVE,saved.pixels,BYTES)<0)phone_text(TXT_RESULT,"Video error");
    else{
        snprintf(note,sizeof note,"%s %08X",job.op==DISPLAY?"Saved":"From disk",saved.id);
        if(job.op==DISPLAY && layout64>=0)
            snprintf(note,sizeof note,"Saved %08X - M%d",saved.id,layout64);
        if(job.op==DISPLAY && fresh_save)
            snprintf(note,sizeof note,verified_shot?"Verified %08X":"Recheck album %08X",saved.id);
        if(audit_disk){
            unsigned i=0;
            while(i<job.size && job.codes[i]!=saved.id)i++;
            phone_text(TXT_STATUS,i==job.size?"ID missing from album":"ID in album");
        }
        if(compare_only)snprintf(note,sizeof note,"ID and copy OK %08X",saved.id);
        if(compare_only || (job.op==DISPLAY && fresh_save && verified_shot)){
            matched_id=saved.id;matched_flags=selected;matched_count=count;
            memcpy(matched_album,album,count*sizeof *album);
        }
#ifdef GARAGE_COPY_DISPLAYED
        GARAGE_COPY_DISPLAYED(recheck_disk);
#endif
        phone_text(TXT_RESULT,note);
    }
}
static void start_copy(int save){
    audit_disk=save==4;recheck_disk=save==3; if(recheck_disk || audit_disk)save=0;
    matched_id=0;compare_only=save==2;
    target_car=garage.slots[vehicle_index].car;
    job.op=save?DISPLAY:IDLE;
    job.expires=phone_now()+4;
    local_epoch=epoch;local_busy=1;
    phone_picture(PIC_ARCHIVE,NULL,0);
    phone_text(TXT_RESULT,compare_only?"Comparing...":save?"Copying...":"Reading...");
    if(phone_job_for(2,copy_worker,NULL,copy_done)<0){
        local_busy=0;phone_text(TXT_RESULT,"Queue busy");
    }
}
