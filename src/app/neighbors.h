// One speculative file read at a time, independent of foreground and restore buffers.
static struct {
    unsigned epoch,rev;
    int pid,absent;
    struct photo_key key;
    struct vehicle_copy file;
    struct preview_entry entry;
} warm;
static void *read_neighbor(void *arg){
    (void)arg;
    char path[256];
    warm.absent=0;
    if(!photo_path(path,sizeof path,&warm.key) || phone_job_cancelled())return NULL;
    errno=0;
    if(!archive_read(path,&warm.file,&warm.key)){
        warm.absent=errno==ENOENT;
        return NULL;
    }
    if(phone_job_cancelled())return NULL;
    if(!has_original(&warm.file) && !preview_wide(warm.file.pixels))return NULL;
    struct preview_entry *e=&warm.entry;
    if(phone_job_cancelled() || !hd_pair(&warm.file,e->pixels[0],e->pixels[1]))return NULL;
    if(phone_job_cancelled())return NULL;
    make_thumb(e->pixels[0],e->pixels[1],e->thumb);
    e->car=warm.key;
    memcpy(e->digest,warm.file.digest,sizeof e->digest);
    return e;
}
static void neighbor_done(void *result,int status,void *arg){
    (void)arg;
    warm_busy=0;
    int promote=photo_pending && !memcmp(&wanted,&warm.key,sizeof wanted);
    if(promote)reading314=0;
    if(status!=PHONE_JOB_DONE || !visible || warm.epoch!=warm_epoch ||
       (!promote && warm.rev!=revision) || running || !supported(warm.pid) ||
       job.pid!=warm.pid || (!result && !warm.absent)){
        if(promote)load_photo();
        return;
    }
    if(promote)photo_pending=0;
    phone_log("Neighbor ready file=%d selected=%d",!!result,promote);
    if(!result){
        absent[absent_cursor]=warm.key;
        absent_cursor=(absent_cursor+1)%CACHE_SIZE;
        if(absent_count<CACHE_SIZE)absent_count++;
        if(promote)show_catalog("Catalog");
        return;
    }
    struct preview_entry *e=&cache[cursor];
    *e=warm.entry;
    cursor=(cursor+1)%CACHE_SIZE;
    if(cached<CACHE_SIZE)cached++;
    if(promote){
        preview_done314=phone_now();
        show_personal(e);
    }
}
static void warm_neighbors(const struct photo_key *keys,int count){
    if(warm_busy || covered || preview_wait || photo_pending || photo_busy)return;
    for(int n=0;n<count;n++){
        const struct preview_entry *e=NULL;
        for(unsigned j=0;j<cached;j++)
            if(!memcmp(&cache[j].car,&keys[n],sizeof keys[n])){e=&cache[j];break;}
        if(!e){
            if(!n || cached>=CACHE_SIZE || (warm_tried&(1u<<n)))continue;
            int missing_file=0;
            for(unsigned j=0;j<absent_count;j++)
                if(!memcmp(&absent[j],&keys[n],sizeof keys[n]))missing_file=1;
            if(missing_file)continue;
            warm.key=keys[n];warm.pid=job.pid;warm.rev=revision;warm.epoch=warm_epoch;
            warm_tried|=1u<<n;
            warm_busy=phone_job_for(402,read_neighbor,NULL,neighbor_done)>=0;
            return;
        }
        // Keep all three working-set entries. Never rewrite a recently hidden slot.
        int slot=-1,found=0;
        for(int i=0;i<3;i++){
            struct thumb_state *t=&thumbs[i];
            if(t->disabled)continue;
            if(t->valid && !memcmp(&t->key,&e->car,sizeof t->key) &&
               !memcmp(t->digest,e->digest,sizeof t->digest)){found=1;break;}
            if(t->reuse_at>phone_now())continue;
            int pinned=0;
            if(t->valid)for(int j=0;j<count;j++)
                if(!memcmp(&keys[j],&t->key,sizeof t->key))pinned=1;
            if(!pinned && (slot<0 || (thumbs[slot].valid && !t->valid)))slot=i;
        }
        if(found || slot<0)continue;
        struct thumb_state *t=&thumbs[slot];
        if(!phone_picture(preview_slots[slot],e->thumb,THUMB_BYTES)){
            t->key=e->car;memcpy(t->digest,e->digest,sizeof t->digest);t->valid=1;
            (void)phone_picture_shown(preview_slots[slot]);
            phone_log("Neighbor staged offset=%d slot=%d",n,slot);
        }
        return;
    }
    // No repeated work on a settled selection.
    warm_next=phone_now()+1.0;
}
