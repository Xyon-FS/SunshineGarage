/* Compare targeted reads with a completed full scan. Only the full scan
 * supplies the selector. No reuse across scans or games. */
#pragma once
#include "item293.h"

static int match293(const struct link_row *reference,const uint32_t *p,uint32_t slot){
    if(memcmp(reference->id,p,16))return 1;
    if(reference->item!=p[4])return 2;
    if(memcmp(reference->parent,p+5,16))return 3;
    if(slot!=p[9])return 4;
    return 0;
}
static int profile293(int pid){
    if(!supported(pid) || phone_job_cancelled() || verify(pid))return 0;
    unsigned char bytes[ITEM_SIZE];
    if(phone_game_read(ITEM_QUERY,bytes,sizeof bytes)!=PHONE_GAME_OK)return 0;
    struct sha256 sha;
    char digest[65];
    sha256_init(&sha);sha256_update(&sha,bytes,sizeof bytes);sha256_hex(&sha,digest);
#ifdef IDS_TEST
    unsigned char zeros[ITEM_SIZE]={0};
    return !memcmp(bytes,zeros,sizeof bytes);
#else
    return !strcmp(digest,ITEM_HASH);
#endif
}
static int compare_links293(struct request *r,uint32_t inv){
    const int pid=r->pid;
    double start=phone_now();
    int level=-1,matched=0,queries=0,hits=0,reason=0;
    unsigned char used[3][48]={{0}};
    uint32_t before[64]={0},actual[64],blank[64]={0};
    uint64_t page=0;
    // No pending writes or handles in the inventory workspace.
    if(!profile293(pid)){reason=5;goto finish;}
    page=phone_data_alloc("mg293cmp",256);
    if(!page || (page&15) || page>UINT64_MAX-256 ||
       (page<r->base+sizeof expected && page+256>r->base) ||
       !supported(pid) || phone_job_cancelled() || phone_data_alloc("mg293cmp",256)!=page ||
       !supported(pid) || phone_game_read(page,actual,256)!=PHONE_GAME_OK ||
       memcmp(actual,blank,256)){reason=6;goto finish;}
    for(int n=0;n<pending.count;n++){
        const struct record *v=&r->next[pending.index[n]];
        const uint32_t *target=v->meta;
        for(level=0;level<3;level++){
            int idx=v->rank[level]-1;
            if(idx<0 || idx>=48 || idx>=(int)r->rows[5+level].count){reason=7;goto finish;}
            const struct link_row *ref=&chain[level][idx];
            if(memcmp(target,ref->id,16)){reason=8;goto finish;}
            if(used[level][idx]){hits++;target=ref->parent;continue;}
            if(!profile293(pid) || phone_game_read(page,actual,256)!=PHONE_GAME_OK ||
               memcmp(actual,before,256)){reason=9;goto finish;}
            memset(before+16,0,64);
            memcpy(before+40,target,16);
            if(!supported(pid) || phone_job_cancelled() ||
               phone_game_write(page+64,before+16,112)!=PHONE_GAME_OK ||
               !supported(pid) || phone_game_read(page,actual,256)!=PHONE_GAME_OK ||
               memcmp(actual,before,256)){reason=10;goto finish;}
            uint64_t args[]={inv,page+160,page+64,0},ret[3]={0};
            if(!supported(pid) || phone_job_cancelled()){reason=11;goto finish;}
            queries++;
            int status=phone_native(ITEM_QUERY,args,4,ret,MG_WAIT(4));
            if(status){reason=100+status;goto finish;}
            if(!supported(pid) || phone_job_cancelled() ||
               phone_game_read(page,actual,256)!=PHONE_GAME_OK ||
               memcmp(actual,before,64) || memcmp(actual+32,before+32,128)){
                reason=12;goto finish;
            }
            memcpy(before,actual,256);
            reason=ret[0]==1?match293(ref,actual+16,r->rows[level+5].slot):13;
            if(reason)goto cleanup;
            used[level][idx]=1;
            target=ref->parent;
        }
        if(memcmp(target,pending.root[0],16)){reason=14;goto cleanup;}
        matched++;
    }
cleanup:
    // Only clear our own verified scratch after a completed synchronous call.
    if(!supported(pid) || phone_job_cancelled() ||
       phone_game_read(page,actual,256)!=PHONE_GAME_OK || memcmp(actual,before,256) ||
       phone_game_write(page+64,blank+16,112)!=PHONE_GAME_OK ||
       !same_game(pid) || phone_game_read(page,actual,256)!=PHONE_GAME_OK ||
       memcmp(actual,blank,256))reason=15;
finish:
    phone_log("MG293 compare code=%d level=%d vehicles=%d/%d calls=%d hits=%d ms=%d",
        reason,level,matched,pending.count,queries,hits,(int)((phone_now()-start)*1000));
    return reason;
}
