#pragma once
// Reuse the released collection's output page. The input GUID at byte 160
// is separate from the 64-byte output at byte 64. Verify the entire page.
static int stage_child(struct request *r,uint64_t page,unsigned offset,const void *src,unsigned n){
    uint32_t buf[64];
    if(!ready(r))return 0;
    if(phone_game_read(page,buf,256)!=PHONE_GAME_OK || memcmp(buf,expected[10],256)){
        r->why="Index area changed";return 0;
    }
    memcpy((unsigned char *)buf+offset,src,n);
    if(!supported(r->pid) || phone_game_write(page+offset,src,n)!=PHONE_GAME_OK ||
       !same_game(r->pid) || phone_game_read(page,expected[10],256)!=PHONE_GAME_OK ||
       memcmp(buf,expected[10],256)){
        r->why="Index area check failed";return 0;
    }
    return 1;
}
static int read_children(struct request *r,uint32_t inv){
    if(r->truncated || !pending.count || pending.groups!=1 || pending.linked!=pending.count){
        r->why="Incomplete group";return 0;
    }
    unsigned count=pending.children[0];
    if(!count || count>48){r->why="Count out of range";return 0;}
    const uint32_t *root=pending.root[0];
    const uint64_t page=r->base+2560;
    uint32_t seen[48][4],buf[64],zero[16]={0};
    if(!stage_child(r,page,160,root,16))return 0;
    for(unsigned i=0;i<count;i++){
        snprintf(r->phase,sizeof r->phase,"Item %u of %u",i+1,count);
        if(!stage_child(r,page,64,zero,64))return 0;
        uint64_t args[]={inv,page+160,i,page+64};
        uint32_t ok=0;
        if(!call(r,CHILD_QUERY,args,4,&ok)){
            if(!r->why)r->why="Index read interrupted";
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
        for(unsigned j=0;j<i;j++)if(!memcmp(seen[j],id,16)){
            r->why="Duplicate item";return 0;
        }
        memcpy(seen[i],id,16);
        memcpy(expected[10],buf,256);
        for(int n=0;n<pending.count;n++){
            const struct record *v=&r->next[pending.index[n]];
            const struct link_row *prop=&chain[2][v->rank[2]-1];
            if(memcmp(id,prop->id,16))continue;
            if(id[4]!=prop->item){r->why="Property changed";return 0;}
            pending.position[n]=(int)i+1;
        }
    }
    if(!stage_child(r,page,160,zero,16))return 0;
    for(int n=0;n<pending.count;n++)if(!pending.position[n]){
        r->why="Property missing";return 0;
    }
    return 1;
}
