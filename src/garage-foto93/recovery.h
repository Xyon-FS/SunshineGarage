#pragma once
// Only the freshly imported first photo can enter this worker. No retry on submission.
static int one_id_call(uint64_t addr,uint32_t id,uint64_t *value){
    uint64_t args[]={id},out[3]={0};
    if(!valid() || phone_native(addr,args,1,out,GARAGE_MEDIA_FLAGS())!=PHONE_NATIVE_OK)return 0;
    *value=out[0];
    return valid();
}
static const char *recover_slot(struct sample *s){
    uint64_t result;
    uint32_t id=s->photo;
    if(!id || id==UINT32_MAX || s->known<2 || s->known>32 ||
       s->previous[0]!=id || saved.id!=id || !fresh_save || !verified_shot ||
       memcmp(&saved.car,&target_car,sizeof target_car))return "Identity unverified";
    if(!one_id_call(DROP_STATE_ADDR,id,&result))return "State unavailable";
    if(s->op==POLL_DROP){
        if(result==1 || result==2){s->waiting=1;return NULL;}
        if(result || !call(FIRST_ADDR,&result) || result!=s->previous[1])
            return "Album unconfirmed";
        // Require the complete original ordered list and both variant groups.
        s->absent=id;
        s->photo=s->first=s->previous[1];
        --s->known;
        memmove(s->previous,s->previous+1,s->known*sizeof *s->previous);
        if(snapshot(s)<0 || s->flags!=selected || s->other_flags!=s->baseline_pair)
            return "Check album mismatch";
        return NULL;
    }
    if(result!=2)return "State not ready";
    char path[256];
    if(!paths(path,NULL) || !read_copy(path,&checkfile) || !same_copy(&saved,&checkfile))
        return "Archive unverified";
    if(!call(STATUS_ADDR,&result) || result!=2 || !call(FIRST_ADDR,&result) || result!=id ||
       snapshot(s)!=0 || s->flags!=selected || s->other_flags!=s->baseline_pair ||
       (s->other_flags&0x800) || !(s->flags&0x800))return "Removal blocked";
    if(!one_id_call(DROP_ONE_ADDR,id,&result) || result!=1)
        return "Result uncertain - stopped";
    return NULL;
}
