/* Verified targeted reads. Publish only after scratch cleanup. */
#pragma once
#include "item293.h"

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
    static struct link_row path[3][16];
    int index[16],pos[16],size=0,active=0;
    uint32_t root[4]={0};
    unsigned children=0;
    loaded312=0; int reuse=0;
    memset(path,0,sizeof path);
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
    // Build candidates from merged source records only. Ignore reference ranks.
    if(r->truncated || r->count>18){reason=16;goto cleanup;}
    for(int b=8;b<=9;b++){
        for(int k=0;k<r->count;k++){
            const struct record *v=&r->next[k];
            if(v->meta[4] || v->mask!=(1u<<b))continue;
            if(size>=16){reason=16;goto cleanup;}
            index[size]=k;pos[size++]=b-8;
        }
    }
    int bonus=size,has_garage=0,impounds=0;
    // At most one replay, without provisional JP entries. Keep the same
    // verified scratch buffer and count all queries from both passes.
    int replay=0;
targeted_pass:
    for(int k=0;k<r->count;k++){
        const struct record *v=&r->next[k];
        if(v->parent_conflict || v->disagree || v->meta[4]>1){reason=16;goto cleanup;}
        if(v->meta[4]){active++;continue;}
        if(v->mask&(3u<<8))continue;
        if(size>=16){reason=16;goto cleanup;}
        const uint32_t *target=v->meta;
        for(level=0;level<3;level++){
            double begin311=phone_now();
            if(!(target[0]|target[1]) || !(target[2]|target[3]) ||
               (target[0]&target[1]&target[2]&target[3])==UINT32_MAX){reason=7;goto cleanup;}
            for(int g=0;g<=level;g++)
                for(int j=0;j<matched+(g<level);j++)
                    if(!memcmp(target,path[g][j].id,16)){reason=17;goto cleanup;}
            if(level==2 && matched && reuse){
                unsigned j=0;
                while(j<snapshot312.count && memcmp(snapshot312.entries[j].id,target,16))j++;
                if(j<snapshot312.count){
                    struct link_row *p=&path[2][matched];
                    memcpy(p->id,target,16);memcpy(p->parent,root,16);
                    p->item=snapshot312.entries[j].item;
                    target=p->parent;
                    r->skipped312++;
                    continue;
                }
            }
            if(!profile293(pid)){
                reason=9;
                if(!supported(pid) || phone_job_cancelled())goto cleanup;
                goto finish;
            }
            if(phone_game_read(page,actual,256)!=PHONE_GAME_OK ||
               memcmp(actual,before,256)){reason=9;goto finish;}
            if(!supported(pid) || phone_job_cancelled()){reason=10;goto cleanup;}
            memset(before+16,0,64);
            memcpy(before+40,target,16);
            if(phone_game_write(page+64,before+16,112)!=PHONE_GAME_OK ||
               !same_game(pid) || phone_game_read(page,actual,256)!=PHONE_GAME_OK ||
               memcmp(actual,before,256)){reason=10;goto finish;}
            uint64_t args[]={inv,page+160,page+64,0},ret[3]={0};
            if(!supported(pid) || phone_job_cancelled()){reason=11;goto cleanup;}
            queries++;
            int status=phone_native(ITEM_QUERY,args,4,ret,MG_WAIT(4));
            if(status){reason=100+status;goto finish;}
            // After synchronous completion, verify the guards even if the UI
            // closed. Never clean up an outstanding or ambiguous query.
            if(!same_game(pid) ||
               phone_game_read(page,actual,256)!=PHONE_GAME_OK ||
               memcmp(actual,before,64) || memcmp(actual+32,before+32,128)){
                reason=12;goto finish;
            }
            memcpy(before,actual,256);
            if(!supported(pid) || phone_job_cancelled()){reason=12;goto cleanup;}
            const uint32_t *p=actual+16;
            if(ret[0]!=1){reason=13;goto cleanup;}
            if(memcmp(p,target,16)){reason=1;goto cleanup;}
            if(!p[4] || p[4]==UINT32_MAX){reason=2;goto cleanup;}
            if(p[9]!=r->rows[5+level].slot){reason=4;goto cleanup;}
            struct link_row *row=&path[level][matched];
            memcpy(row->id,p,16);row->item=p[4];memcpy(row->parent,p+5,16);
            target=row->parent;
            double dt311=phone_now()-begin311; times311[level]+=dt311; if(level==2 && matched)remaining311+=dt311;
        }
        // A property may belong to a different impound depot. Both
        // inventory views must agree on every storage identity and size.
        const struct record *storage=NULL;
        for(int i=3;i<=4;i++){
            int found=0;
            for(unsigned j=0;j<r->rows[i].count;j++){
                const struct record *x=&r->rows[i].records[j];
                if(memcmp(target,x->id,16))continue;
                if(storage && (storage->item!=x->item || storage->meta[8]!=x->meta[8])){
                    reason=14;goto cleanup;
                }
                storage=x;found++;
            }
            if(found!=1 || !storage || !storage->meta[8] || storage->meta[8]>48){
                reason=14;goto cleanup;
            }
        }
        if(r->fast && storage->item==0xf773fc77u){
            reuse=loaded312=0;
            if(r->skipped312 && !replay){
                // A former garage-only hint is not authoritative for a
                // mixed collection. Repeat direct reads, not full scans.
                replay=1;
                matched=active=has_garage=impounds=r->skipped312=0;
                size=bonus;
                goto targeted_pass;
            }
            impounds++;
        }else if(storage->item!=0xbad2e902u){
            reason=14;goto cleanup;
        }else if(!has_garage){
            has_garage=1;
            memcpy(root,target,16);
            children=storage->meta[8];
            if(!impounds && !replay)reuse=prepare312(r,&snapshot312,root,children,&path[2][0]);
            // Only reuse raw children read for the very same root in this scan.
            if(!r->fast && (memcmp(root,pending.root[0],16) || children!=pending.children[0])){reason=14;goto cleanup;}
        }else if(memcmp(root,target,16)){reason=14;goto cleanup;}
        index[size++]=k;matched++;
    }
    if(!matched || active>2 || size+active!=r->count){reason=16;goto cleanup;}
    if(r->fast)goto cleanup;
    for(int n=0;n<matched;n++){
        const struct link_row *last=&path[2][n];
        int place=-1;
        for(unsigned j=0;j<children;j++){
            if(memcmp(child294[j],last->id,16))continue;
            if(place>=0 || last->item!=child294[j][4]){reason=18;goto cleanup;}
            place=(int)j+2;
        }
        if(place<0){reason=18;goto cleanup;}
        pos[size-matched+n]=place;
    }
    // Reference checks only after computing the candidate positions.
    if(size!=pending.size || matched!=pending.count){reason=19;goto cleanup;}
    for(int i=0;i<size;i++){
        int rank=0;
        for(int j=0;j<size;j++){
            if(j!=i && pos[i]==pos[j]){reason=17;goto cleanup;}
            rank+=pos[j]<pos[i];
        }
        if(index[i]!=pending.order[rank]){reason=19;goto cleanup;}
    }
    for(int n=0;n<matched;n++){
        const struct record *v=&r->next[index[size-matched+n]];
        for(int g=0;g<3;g++){
            int idx=v->rank[g]-1;
            if(idx<0 || idx>=48 || idx>=(int)r->rows[g+5].count){reason=8;goto cleanup;}
            const struct link_row *ref=&chain[g][idx],*got=&path[g][n];
            if(memcmp(ref->id,got->id,16)){reason=1;goto cleanup;}
            if(ref->item!=got->item){reason=2;goto cleanup;}
            if(memcmp(ref->parent,got->parent,16)){reason=3;goto cleanup;}
        }
    }
cleanup:
    // Only clear our own verified scratch after a completed synchronous call.
    if((!supported(pid) || phone_job_cancelled()) && !reason)reason=15;
    if(verify(pid) ||
       phone_game_read(page,actual,256)!=PHONE_GAME_OK || memcmp(actual,before,256) ||
       !same_game(pid) || phone_game_write(page+64,blank+16,112)!=PHONE_GAME_OK ||
       !same_game(pid) || phone_game_read(page,actual,256)!=PHONE_GAME_OK ||
       memcmp(actual,blank,256))reason=15;
finish:
    if(r->fast){
        r->target_calls=queries;
        if(!reason){
            for(int g=0;g<3;g++){
                memcpy(chain[g],path[g],matched*sizeof path[g][0]);
                r->rows[5+g].count=matched;
            }
        }
        phone_log("MG394 target code=%d vehicles=%d calls=%d ms=%d",reason,matched,queries,
                  (int)((phone_now()-start)*1000));
        return reason;
    }
    phone_log("MG394 compare code=%d level=%d vehicles=%d/%d calls=%d hits=%d order=%d ms=%d",
        reason,level,matched,pending.count,queries,hits,size,(int)((phone_now()-start)*1000));
    return reason;
}
