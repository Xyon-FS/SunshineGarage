#pragma once
// Reuse the released collection's output page. The input GUID at byte 160
// is separate from the 64-byte output at byte 64. Verify the entire page.
static int stage_checked322(struct request *r,uint64_t page,unsigned offset,const void *src,unsigned n,int cleanup){
    uint32_t buf[64],actual[64];
    if(cleanup ? verify(r->pid)!=NULL : !ready(r))return 0;
    int code=1,rc=phone_game_read(page,buf,256);
    int diff=-1;
    if(rc!=PHONE_GAME_OK)goto fail;
    code=2;
    if(memcmp(buf,expected[10],256))goto fail;
    code=3;
    if(!same_game(r->pid))goto fail;
    // HIDDEN can arrive between the initial read and this write. Stop normal
    // work, but permit the verified cancellation cleanup of the root only.
    if(cleanup){
        const uint32_t zero[4]={0};
        if(page!=r->base+2560 || offset!=160 || n!=sizeof zero ||
           memcmp(src,zero,sizeof zero) || memcmp(buf+40,pending.root[0],sizeof zero))goto fail;
    }else if(phone_shown()!=1 || phone_job_cancelled())return 0;
    memcpy((unsigned char *)buf+offset,src,n);
    code=4;
    rc=phone_game_write(page+offset,src,n);
    if(rc!=PHONE_GAME_OK)goto fail;
    code=5;
    if(!same_game(r->pid))goto fail;
    code=6;
    rc=phone_game_read(page,actual,256);
    if(rc!=PHONE_GAME_OK)goto fail;
    code=7;
    if(memcmp(buf,actual,256)){
        for(int j=0;j<64;j++)if(buf[j]!=actual[j]){diff=j;break;}
        goto fail;
    }
    // Never publish a partial read or an unverified result.
    memcpy(expected[10],actual,256);
    return 1;
fail:
    {
        static const char *why[]={"","Initial read","Area changed","App not ready",
            "Write failed","Session changed","Reread failed","Comparison failed"};
        snprintf(r->index_error,sizeof r->index_error,"I%02d-%c | %s",code,offset==160?'G':'R',why[code]);
        r->why=r->index_error;
        phone_log("MG286 index code=%d phase=%s offset=%u result=%d diff=%d shown=%d same=%d",
            code,r->phase,offset,rc,diff,phone_shown(),same_game(r->pid));
        return 0;
    }

}
// Positions are hints only. Rebuild the live property chain before planning.
#if defined(IDS_TEST) || defined(PHOTO_TEST)
#define HINT309 "mg309.idx"
#else
#define HINT309 FB_APPS "/garagename/mg309.idx"
#endif
struct hint309 {
    uint32_t version,root[4],children,count;
    struct {uint32_t id[4],item,position;} entries[48];
};
static int hints_enabled309(void){
#ifdef IDS_TEST
    extern int hints_test309;
    return hints_test309;
#elif defined(PHOTO_TEST)
    return 0;
#else
    return 1;
#endif
}
static const struct link_row *property309(struct request *r,int n){
    const struct record *v=&r->next[pending.index[n]];
    return &chain[2][v->rank[2]-1];
}
static int load312(struct hint309 *h){
    FILE *f=fopen(HINT309,"rb");
    if(!f)return 0;
    int ok=fread(h,1,sizeof *h,f)==sizeof *h && fgetc(f)==EOF && !ferror(f);
    return fclose(f)==0 && ok && h->version==309;
}
/* Worker only. A hint is never sufficient to publish a property.
   read_children verifies every provisional entry against this scan. */
static struct hint309 snapshot312;
static int loaded312;
static int prepare312(struct request *r,struct hint309 *h,const uint32_t *root,
                      unsigned children,const struct link_row *first){
    if(!r->fast || r->compare || !hints_enabled309())return 0;
    unsigned n=0;
    for(int k=0;k<r->count;k++){
        const struct record *v=&r->next[k];
        if(!v->meta[4] && !(v->mask&(3u<<8)))n++;
    }
    if(!n || n>=children || children>48 || !(loaded312=load312(h)) ||
       h->count!=n || h->children!=children || memcmp(h->root,root,16))return 0;
    int anchor=0;
    for(unsigned i=0;i<n;i++){
        unsigned pos=h->entries[i].position;
        uint32_t item=h->entries[i].item;
        if(!pos || pos>children || !item || item==UINT32_MAX)return 0;
        for(unsigned j=0;j<i;j++)
            if(pos==h->entries[j].position || !memcmp(h->entries[i].id,h->entries[j].id,16))return 0;
        if(!memcmp(h->entries[i].id,first->id,16) && item==first->item)anchor=1;
    }
    return anchor;
}


static unsigned plan309(struct request *r,unsigned count,unsigned order[48]){
    if(!r->fast || r->compare || !hints_enabled309() || pending.count<1 ||
       (unsigned)pending.count>=count || count>48)return 0;
    struct hint309 h;
    if(!loaded312)return 0;
    h=snapshot312;
    if(h.children!=count ||
       h.count!=(unsigned)pending.count || memcmp(h.root,pending.root[0],16))return 0;
    unsigned char used[48]={0};
    for(unsigned n=0;n<h.count;n++){
        const struct link_row *p=property309(r,n);
        unsigned j=0;
        while(j<h.count && memcmp(h.entries[j].id,p->id,16))j++;
        if(j==h.count || h.entries[j].item!=p->item)return 0;
        unsigned pos=h.entries[j].position;
        if(!pos || pos>count || used[pos-1])return 0;
        used[pos-1]=1;order[n]=pos-1;
    }
    unsigned k=h.count;
    for(unsigned i=0;i<count;i++)if(!used[i])order[k++]=i;
    return h.count;
}
static void save309(struct request *r){
    if(pending.native_only || pending.impounded || !hints_enabled309() || r->comparison || r->truncated || !r->completed ||
       pending.groups!=1 || pending.count<=0 || pending.count>48 ||
       pending.linked!=pending.count || pending.children[0]>48 ||
       r->last_reads309!=pending.children[0] || !supported(r->pid))return;
    struct hint309 h={.version=309,.children=pending.children[0],.count=pending.count};
    memcpy(h.root,pending.root[0],16);
    for(int n=0;n<pending.count;n++){
        const struct link_row *p=property309(r,n);
        memcpy(h.entries[n].id,p->id,16);
        h.entries[n].item=p->item;
        h.entries[n].position=pending.position[n];
    }
    FILE *f=fopen(HINT309 ".tmp","wb");
    if(!f){phone_log("MG394 index hint unavailable");return;}
    int ok=fwrite(&h,1,sizeof h,f)==sizeof h;
    if(fclose(f) || !ok || rename(HINT309 ".tmp",HINT309))
        phone_log("MG394 index hint save failed");
}

static int stage_child(struct request *r,uint64_t page,unsigned offset,const void *src,unsigned n){
    return stage_checked322(r,page,offset,src,n,0);
}
// Only after successful synchronous reads and closed handles. No native replay.
static void cancel_index322(struct request *r){
    const uint32_t zero[4]={0};
    if(r->why || r->err || (!phone_job_cancelled() && phone_shown()==1) ||
       !r->base || (r->previous && r->previous!=r->base) || !pending.count ||
       memcmp(expected[10]+40,pending.root[0],16))return;
    if(stage_checked322(r,r->base+2560,160,zero,16,1))
        phone_log("MG394 cancelled index, cleared verified input");
}
static int read_children(struct request *r,uint32_t inv){
    if(r->truncated || !pending.count || pending.groups!=1 || pending.linked!=pending.count){
        r->why="Incomplete group";return 0;
    }
    int mismatch=0;
    unsigned count=pending.children[0];
    if(!count || count>48){r->why="Count out of range";return 0;}
    const uint32_t *root=pending.root[0];
    const uint64_t page=r->base+2560;
    uint32_t seen[48][4],buf[64],zero[16]={0};
    snprintf(r->phase,sizeof r->phase,"Group");
    if(!stage_child(r,page,160,root,16))return 0;
    unsigned order[48],hits=0,reads=0;
    memset(observed311,0,sizeof observed311);
    unsigned plan=plan309(r,count,order);
    int matched=plan!=0;
    for(unsigned step=0;step<count;step++){
        unsigned i=plan?order[step]:step;
        snprintf(r->phase,sizeof r->phase,"Item %u of %u",i+1,count);
        if(!stage_child(r,page,64,zero,64))return 0;
        uint64_t args[]={inv,page+160,i,page+64};
        uint32_t ok=0;
        r->index_reads309++;reads++;
        if(!call(r,CHILD_QUERY,args,4,&ok)){
            if(!r->why && !phone_job_cancelled() && phone_shown()==1)r->why="Index read interrupted";
            return 0;
        }
        if(ok!=1 || phone_game_read(page,buf,256)!=PHONE_GAME_OK ||
           memcmp(buf,expected[10],64) || memcmp(buf+32,expected[10]+32,128)){
            r->why="Item unverified";return 0;
        }
        const uint32_t *id=buf+16;
        if(!(id[0]|id[1]) || !(id[2]|id[3]) || !id[4] || id[4]==UINT32_MAX ||
           !memcmp(id,root,16) || memcmp(id+5,root,16)){
            r->why="Invalid reference";return 0;
        }
        for(unsigned j=0;j<step;j++)if(!memcmp(seen[j],id,16)){
            r->why="Duplicate item";return 0;
        }
        memcpy(observed311[i],id,sizeof observed311[i]);
        memcpy(seen[step],id,16);
        if(r->compare)memcpy(child294[i],id,20);
        memcpy(expected[10],buf,256);
        for(int n=0;n<pending.count;n++){
            const struct record *v=&r->next[pending.index[n]];
            const struct link_row *prop=&chain[2][v->rank[2]-1];
            if(memcmp(id,prop->id,16))continue;
            if(id[4]!=prop->item || (r->fast && r->skipped312 && id[9]!=r->rows[7].slot)){
                if(r->fast){mismatch=1;continue;}
                r->why="Property changed";return 0;
            }
            pending.position[n]=(int)i+1;
            hits++;
        }
        if(matched){
            if(pending.position[step]!=(int)i+1)matched=0;
            else if(step+1==plan && hits==plan && !mismatch)break;
            else if(step+1>=plan)matched=0;
        }
    }
    r->last_reads309=reads;
    phone_log("MG394 index vehicles=%d children=%u planned=%u read=%u hit=%d",
        pending.count,count,plan,reads,matched);
    if(!stage_child(r,page,160,zero,16))return 0;
    if(mismatch){r->index_mismatch=1;return 0;}
    for(int n=0;n<pending.count;n++)if(!pending.position[n]){
        if(r->fast)r->index_mismatch=1;
        r->why="Property missing";return 0;
    }
    return 1;
}
