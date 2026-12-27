#include <unistd.h>
struct inventory_row {
    uint32_t inv,slot;
    struct record {uint32_t id[4],item;} records[8];
    uint64_t source,out;
    uint32_t count;

};
struct request {
    int pid,epoch,query,err,completed;
    uint64_t previous,base;
    char phase[40];
    struct inventory_row rows[4];
    const char *why;
};
#include "profile.h"
static int ready(struct request *r){
    r->why=verify(r->pid);
    return !r->why && supported(r->pid) && !phone_job_cancelled();
}
// Worker only. Reuse requires the exact validated outputs from the last successful scan.
static uint32_t inventory_expected[5][64];
// Only retain a digest of a completed inventory, not the records or addresses.
#define SCAN_NOTE "garage67.sha"
static int scanner_note(int pid,uint64_t base,const void *pages,int save){
    char path[256],tmp[256],digest[65],prior[65];
    struct sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha,"mg67scan",8);
    sha256_update(&sha,&pid,sizeof pid);
    sha256_update(&sha,&base,sizeof base);
    sha256_update(&sha,pages,sizeof inventory_expected);
    sha256_hex(&sha,digest);
    int size=snprintf(path,sizeof path,"%s/" SCAN_NOTE,phone_dir());
    if(size<1 || size>=250)return 0;
    if(!save){
        FILE *f=fopen(path,"rb");
        if(!f)return 0;
        int ok=fread(prior,1,64,f)==64 && fgetc(f)==EOF && !ferror(f);
        return !fclose(f) && ok && !memcmp(prior,digest,64);
    }
    memcpy(tmp,path,size);
    memcpy(tmp+size,".tmp",5);
    FILE *f=fopen(tmp,"wb");
    if(!f)return 0;
    int ok=fwrite(digest,1,64,f)==64 && !fflush(f) && !fsync(fileno(f));
    if(fclose(f)||!ok||rename(tmp,path)){unlink(tmp);return 0;}
    return 1;
}
static int valid_filters(const uint32_t pages[5][64]){
    const uint32_t slots[]={S2_SLOT,S0_SLOT,DOMINATORBUGGY_SLOT,STANIER55_SLOT};
    for(int i=0;i<4;i++)for(int j=0;j<64;j++){
        if(j==40){if(pages[i][j]>1024)return 0;continue;}
        uint32_t value=0;
        if(j>=16 && j<32 && (j<25 || j>28))value=j==17?slots[i]:UINT32_MAX;
        if(pages[i][j]!=value)return 0;
    }
    for(int j=0;j<64;j++)if((j<16||j>=32) && pages[4][j])return 0;
    return 1;
}
static int block(struct request *r,const char *tag,uint64_t *at,unsigned length){
    if(!ready(r))return 0;
    for(int pass=0;pass<2;pass++){
        if(!supported(r->pid)||phone_job_cancelled()){r->why="Session interrupted";return 0;}
        uint64_t p=phone_data_alloc(tag,length);
        if(!p){
            int st=phone_code_status();
            r->why=st==PH_CODE_FULL?"SDK space full":
                   st==PH_CODE_NOPOOL?"SDK area missing":
                   st==PH_CODE_NOGAME?"Game unavailable":"SDK allocation failed";
            return 0;
        }
        if((p&15)||p>UINT64_MAX-length){r->why="Invalid SDK block";return 0;}
        if(pass && p!=*at){r->why="SDK block changed";return 0;}
        *at=p;
    }
    if(r->previous && *at!=r->previous){r->why="SDK block changed";return 0;}
    uint32_t pages[5][64];
    if(length!=sizeof pages){r->why="Invalid SDK size";return 0;}
    int occupied=0;
    for(unsigned i=0;i<5;i++){
        if(!supported(r->pid)||phone_job_cancelled()||
           phone_game_read(*at+256*i,pages[i],256)!=PHONE_GAME_OK){
            r->why="Unreadable space";return 0;
        }
        for(unsigned j=0;j<64;j++)if(pages[i][j])occupied=1;
    }
    if(occupied){
        if(!valid_filters(pages)||!scanner_note(r->pid,*at,pages,0)){
            r->why="Garage area busy";return 0;
        }
        r->previous=*at;
    }
    memcpy(inventory_expected,pages,sizeof pages);
    return 1;
}
static int inventory_call(struct request *r,uint64_t fn,uint64_t *args,int n,uint32_t *value){
    uint64_t ret[3]={0};
    if(!ready(r))return 0;
    r->err=phone_native(fn,args,n,ret,PHONE_NATIVE_WAIT(2));
    if(r->err || !supported(r->pid) || phone_job_cancelled())return 0;
    *value=(uint32_t)ret[0];
    return 1;
}
// A returned handle belongs to this query until released. Never guess after a timeout.
static int scan(struct request *r,struct inventory_row *x){
    uint32_t filter[16],w[64];
    memset(filter,0xff,sizeof filter);
    filter[1]=x->slot;
    memset(filter+9,0,16);
    if(!ready(r))return 0;
    // The filter is immutable. On refresh clear only the count in this app's SDK block.
    uint32_t zero_count=0;
    // Refuse to touch a page that changed since the initial inspection.
    if(phone_game_read(x->source,w,sizeof w)!=PHONE_GAME_OK ||
       memcmp(w,inventory_expected[x-r->rows],sizeof w)){
        snprintf(r->phase,sizeof r->phase,"Area %d changed before",(int)(x-r->rows)+1);
        r->why=r->phase;return 0;
    }
    int rc=r->previous?phone_game_write(x->source+160,&zero_count,4):
                       phone_game_write(x->source+64,filter,sizeof filter);
    if(rc!=PHONE_GAME_OK || phone_job_cancelled() ||
       !supported(r->pid) || phone_game_read(x->source,w,256)!=PHONE_GAME_OK ||
       memcmp(filter,w+16,64)){r->why="Filter unverified";return 0;}
    for(int j=0;j<64;j++)if((j<16 || j>=32) && w[j]){
        snprintf(r->phase,sizeof r->phase,"Area %d changed after (%d)",(int)(x-r->rows)+1,j);
        r->why=r->phase;return 0;
    }
    if(!ready(r))return 0;
    uint64_t args[]={x->inv,x->source+64,x->source+160},ret[3]={0};
    static const char *labels[]={"J2","L0","JB","LS"};
    const char *slot=labels[x-r->rows];
    snprintf(r->phase,sizeof r->phase,"Opening %s",slot);
    r->err=phone_native(OPEN_QUERY,args,3,ret,PHONE_NATIVE_WAIT(2));
    if(r->err){r->why="Open status unknown";return 0;}
    if(ret[0]>4){r->why="Search not started";return 0;}
    uint64_t handle=ret[0];
    int success=0,release=0;
    if(!ready(r))goto close;
    if(phone_game_read(x->source,w,256)!=PHONE_GAME_OK || memcmp(filter,w+16,64)){
        r->why="Filter changed";goto close;
    }
    for(int j=0;j<64;j++)if((j<16 || j>=32) && j!=40 && w[j]){
        r->why="Count format";goto close;
    }
    memcpy(inventory_expected[x-r->rows],w,sizeof w);
    x->count=w[40];
    if(x->count>1024){r->why="Unexpected count";goto close;}
    for(unsigned k=0;k<x->count && k<8;k++){
        // Reuse only the app-owned result area after a completed synchronous read.
        uint64_t dest=x->out;
        static const uint32_t zero[64]={0};
        if(!ready(r))goto close;
        if(phone_game_read(dest,w,sizeof w)!=PHONE_GAME_OK ||
           memcmp(w,inventory_expected[4],sizeof w)){
            r->why="Row area changed";goto close;
        }
        if(phone_game_write(dest+64,zero,64)!=PHONE_GAME_OK ||
           !supported(r->pid) || phone_job_cancelled() ||
           phone_game_read(dest,w,sizeof w)!=PHONE_GAME_OK || memcmp(w,zero,sizeof w)){
            r->why="Row area not ready";goto close;
        }
        uint64_t rowargs[]={handle,k,dest+64};
        uint32_t ok;
        snprintf(r->phase,sizeof r->phase,"Slot %s - row %u",slot,k+1);
        if(!inventory_call(r,ROW_QUERY,rowargs,3,&ok))goto close;
        if(ok!=1 || phone_game_read(dest,w,256)!=PHONE_GAME_OK){
            r->why="Unreadable row";goto close;
        }
        for(int j=0;j<64;j++)if((j<16 || j>=32) && w[j]){
            r->why="Row format";goto close;
        }
        if(w[25]!=x->slot || !(w[16]|w[17]) || !(w[18]|w[19]) ||
           (w[16]&w[17]&w[18]&w[19])==UINT32_MAX || !w[20] || w[20]==UINT32_MAX){
            r->why="Row check failed";goto close;
        }
        memcpy(inventory_expected[4],w,sizeof w);
        memcpy(x->records[k].id,w+16,16);
        x->records[k].item=w[20];
    }
    success=1;
close:
    // Only cleanup may run while the phone is hidden. Revalidate the process first.
    if(verify(r->pid) || (release=phone_native(CLOSE_QUERY,&handle,1,ret,
       PHONE_NATIVE_WAIT(2)|PHONE_NATIVE_ANY_TIME))!=PHONE_NATIVE_OK || ret[0]!=1){
        snprintf(r->phase,sizeof r->phase,"Releasing %s",slot);
        r->err=release;
        r->why="Release uncertain";return 0;
    }
    return success && ready(r);
}

static void *inventory_worker(void *arg){
    struct request *r=arg;
    if(!r->query){r->why=verify(r->pid);return r;}
    uint64_t keys[]={JASON_KEY,LUCIA_KEY},addr[8];
    uint32_t inv[2],slots[]={S2_SLOT,S0_SLOT,DOMINATORBUGGY_SLOT,STANIER55_SLOT};
    for(int i=0;i<2;i++){
        snprintf(r->phase,sizeof r->phase,"Inventory %s",i?"Lucia":"Jason");
        if(!inventory_call(r,STORY_QUERY,&keys[i],1,&inv[i]))return r;
        if(!inv[i] || inv[i]==UINT32_MAX){r->why="Inventory missing";return r;}
    }
    if(inv[0]==inv[1]){r->why="Ambiguous inventories";return r;}
    uint64_t base=0;
    if(!block(r,"mg67scan",&base,1280))return r;
    r->base=base;
    for(int i=0;i<4;i++){
        addr[i]=base+256*i;
        addr[i+4]=base+1024;
    }
    for(int i=0;i<4;i++){
        struct inventory_row *x=&r->rows[i];
        x->inv=inv[i%2];x->slot=slots[i];
        x->source=addr[i];x->out=addr[i+4];
        if(!scan(r,x))return r;
    }
    if(!ready(r))return r;
    if(!scanner_note(r->pid,base,inventory_expected,1)){
        r->why="Garage state error";return r;
    }
    r->completed=1;
    return r;
}
