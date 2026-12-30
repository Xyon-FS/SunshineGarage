#include <stdio.h>
#include <string.h>
#include "phone.h"
#include "sg_profile.h"
#include "proto.h"
#include "app_gen.h"
#include "sha256.h"
#include "verified.h"

#include <stdatomic.h>
// The client thread publishes a frozen timestamp or elapsed pause offset.
// Readers in the album worker must use the same domain as the UI.
static _Atomic double mg_clock;
static unsigned pause332;
static double hold_start334;
static double resume284,retry284;
static int retried284;
double mg_time(void){
    double v=atomic_load(&mg_clock);
    return v<0 ? -v-1 : phone_now()-v;
}
int mg_paused(void){return atomic_load(&mg_clock)<0;}
void mg_pause(int stop){
    double v=atomic_load(&mg_clock);
    if((v<0)==!!stop)return;
    double now=phone_now();
    atomic_store(&mg_clock,stop ? -(now-v+1) : now+v+1);
    if(stop){++pause332;hold_start334=now;}
    if(!stop)resume284=now+3;
    phone_log("MG394 pause=%d",stop);
}
#define phone_now() mg_time()


#ifdef IDS_TEST
extern uint64_t fake_sym(const char *);
extern const char *test_expected(unsigned);
extern uint64_t fake_alloc(const char *,uint32_t);
#define phone_data_alloc fake_alloc
#define phone_code_status() PH_CODE_FULL
#define phone_sym fake_sym
#define phone_syms_ready() 1
#endif

#ifdef IDS_TEST
extern int fake_write(uint64_t,const void *,uint32_t);
#define phone_game_write fake_write
extern int test_interrupted(void);
#define phone_job_cancelled() (test_interrupted() || (phone_job_cancelled)())
#endif
struct row {
    uint32_t inv,slot;
    struct record {uint32_t id[4],item,meta[10],mask,disagree,parent_conflict; int rank[3];} records[8];
    uint64_t source,out;
    uint32_t count;

};
// Single worker scratch. Only entries within each fresh query count are read.
static struct link_row {uint32_t id[4],parent[4],item;} chain[3][48];
static int running,armed,epoch,page,visible;
static double until,auto_due;
enum { AUTO_IDLE, AUTO_HIDDEN, AUTO_WAITING };
static int auto_pending,auto_result;
static int early357;
static struct request {
    int manual359;
    int early357,found357;
    unsigned pause357;
    uint32_t ids357[2];
    double started357,elapsed357;
    unsigned index_reads309,last_reads309;
    int compare,comparison,fast,target_calls,index_mismatch,skipped312;
    int pid,epoch,query,err,completed,recovered,touched,retryable;
    int cold_verified;
    uint64_t previous,base;
    char phase[40],index_error[64];
    struct row rows[10];

    struct record next[64];
    int count,truncated,parked,revived,photo_error;
    const char *why;
} job;

#include "profile.h"
#include <errno.h>
#include <sys/stat.h>
static int auto_search,tracking;
static int restore_confirm;
static void end_restore335(void){
    if(!restore_confirm)return;
    restore_confirm=0;
    phone_int(INT_ADVANCE,0);
}
static unsigned restore_revision;
#define invalidate() invalidate366(__LINE__)
static void invalidate366(int line) {
    phone_log("MG394 quote clear line=%d page=%d shown=%d",line,page,phone_shown());
    restore_confirm=0;
    phone_int(INT_ADVANCE,0);
    phone_int(INT_READY,0);
    phone_int(INT_CHOICE,0);
}
static const int fields[]={TXT_R0,TXT_R1,TXT_R2,TXT_R3,TXT_R4,TXT_R5};
static void blank(void){
    for(int i=0;i<6;i++)phone_text(fields[i]," ");
}
static double search_due,cold_retry322;
static int cold_used322;
static struct record selected;
#include "archive200.h"
enum { LOADING_SLOT=273 };
static double splash_deadline;
#define COVER_MIN 0.75
static double opened_at,opened_wall;
static int cover_focused, pending_camera361;
static void publish_cover(void){
    // Separate visual states force a new value through both SDK caches.
    phone_int(INT_SLOT,!splash_deadline?274:cover_focused?275:LOADING_SLOT);
}
#define ENTRY_STABLE 0.26
static int staged_slot,staged_card;
int mg_opening(void){return splash_deadline && !mg_paused();}
static void stage_slot(int slot){
    if(splash_deadline)staged_slot=slot;
    else phone_int(INT_SLOT,slot);
}
static void start_splash(void){
    pending_camera361=0;
    staged_card=staged_slot=0;
    invalidate();
    opened_at=phone_now();
    opened_wall=(phone_now)();
    cover_focused=0;
    splash_deadline=opened_at+1.00; // fallback if no selector focus is delivered
    publish_cover();
}
static void end_splash(void){
    pending_camera361=0;
    if(splash_deadline)phone_int(INT_SLOT,0);
    splash_deadline=0;
}
static void clear(const char *status) {
    hide_photo();
    if(!splash_deadline)phone_int(INT_SLOT,0);
    invalidate();
    blank();

    auto_pending=auto_result=0;
    armed=visible=page=tracking=0;
    phone_text(TXT_STATUS,status);

    phone_text(TXT_R0,"Sunshine");
    phone_text(TXT_COUNTER,"-");
    phone_text(TXT_R1,"Eight filters");
}
static int ready(struct request *r){
    r->why=verify(r->pid);
    return !r->why && supported(r->pid) && !phone_job_cancelled();
}
// Worker only. Reuse requires exact verified workspace contents.
static uint32_t expected[11][64];
// Worker-only. A partially initialized first visit never becomes a saved
// workspace. Reuse requires the exact same bytes, allocation and process.
static struct { int pid,count; uint64_t base; } cold_prefix;
#include "restart.h"
static int block(struct request *r,const char *tag,uint64_t *at,unsigned length){
    if(!ready(r))return 0;
    for(int pass=0;pass<2;pass++){
        if(phone_job_cancelled())return 0;
        if(!supported(r->pid)){r->why="Session interrupted";return 0;}
        uint64_t p=phone_data_alloc(tag,length+240u);
        if(!p){
            int st=phone_code_status();
            r->why=st==PH_CODE_FULL?"SDK space full":
                   st==PH_CODE_NOPOOL?"SDK area missing":
                   st==PH_CODE_NOGAME?"Game unavailable":"SDK allocation failed";
            return 0;
        }
        if((p&15)||p>UINT64_MAX-length-240u){r->why="Invalid SDK block";return 0;}
        if(pass && p!=*at){r->why="SDK block changed";return 0;}
        *at=p;
    }
    // Check both raw allocations before rounding. SDK alignment is 16 bytes.
    unsigned pad371=(unsigned)((256u-(*at & 255u)) & 255u);
    *at+=pad371;
    if(!r->previous)phone_log("MG394 inventory align pad=%u base_mod4096=%u",pad371,(unsigned)(*at & 4095u));
    if(r->previous && *at!=r->previous){r->why="SDK block changed";return 0;}
    uint32_t pages[11][64];
    if(length!=sizeof pages){r->why="Invalid SDK size";return 0;}
    int occupied=0;
    for(unsigned i=0;i<11;i++){
        if(phone_job_cancelled())return 0;
        if(!supported(r->pid)||
           phone_game_read(*at+256*i,pages[i],256)!=PHONE_GAME_OK){
            r->why="Unreadable space";return 0;
        }
        for(unsigned j=0;j<64;j++)if(pages[i][j])occupied=1;
    }
    if(r->previous){
        if(memcmp(expected,pages,sizeof pages)){r->why="SDK area changed";return 0;}
    }else if(occupied && cold_prefix.pid==r->pid && cold_prefix.base==*at &&
             !memcmp(expected,pages,sizeof pages) && valid_prefix(pages,cold_prefix.count)){
        r->recovered=1;
    }else if(occupied){
        if(!valid_filters(pages)){r->why="Area mismatch - restart GTA";return 0;}
        const char *reason=NULL;
        if(!scanner_note(r->pid,*at,pages,0,&reason)){r->why=reason;return 0;}
        // A restart reuses the filters but still populates a new vehicle list.
        r->recovered=1;
    }
    if(!occupied || r->previous)cold_prefix.pid=0;
    memcpy(expected,pages,sizeof pages);
    return 1;
}
// Inventory only. Flag consumed by the private SDK build before transmission.
#define MG_WAIT(s) (0x40u | PHONE_NATIVE_WAIT(s))
static int call(struct request *r,uint64_t fn,uint64_t *args,int n,uint32_t *value){
    uint64_t ret[3]={0};
    if(!ready(r))return 0;
    // After normal OPEN succeeded, cold row and child reads can also use
    // SDK script scheduling. Keep host startup, pause and serialization gates.
    // Always validate a completed row before closing a cancelled query.
    int initial=!r->previous && fn==STORY_QUERY;
    // The host charges its 10 s startup gate against the queued request.
    // Only the first lookup needs startup headroom. There is no sleep or retry.
    unsigned seconds=initial && args[0]==JASON_KEY?15:5;
    unsigned flags=initial?(MG_WAIT(seconds)|PHONE_NATIVE_ANY_TIME):MG_WAIT(4);
    int fast=!r->previous && (fn==ROW_QUERY || fn==CHILD_QUERY);
    if(fast){
        if(!phone_live() || phone_shown()!=1 || phone_job_cancelled())return 0;
        flags|=PHONE_NATIVE_ANY_TIME;
    }
    if(initial && phone_shown()!=1){r->why="Garage hidden";return 0;}
    r->err=phone_native(fn,args,n,ret,flags);
    if(initial && phone_shown()!=1){r->why="Garage hidden";return 0;}
    // A completed row must still be checked before releasing on cancellation.
    if(r->err || !same_game(r->pid))return 0;
    if(fn!=ROW_QUERY && fn!=CHILD_QUERY && (!supported(r->pid) || phone_job_cancelled()))return 0;
    *value=(uint32_t)ret[0];
    return 1;
}
// A returned handle belongs to this query until released. Never guess after a timeout.
static int scan(struct request *r,struct row *x){
    uint32_t filter[16],w[64];
    memset(filter,0xff,sizeof filter);
    filter[1]=x->slot;
    memset(filter+9,0,16);
    if(!ready(r))return 0;
    unsigned page_no=(unsigned)(x-r->rows)+1;
    if(phone_game_read(x->source,w,sizeof w)!=PHONE_GAME_OK ||
       memcmp(w,expected[page_no-1],sizeof w)){
        snprintf(r->phase,sizeof r->phase,"P%02u before - restart GTA",page_no);
        r->why=r->phase;
        return 0;
    }
    if(!ready(r))return 0;
    // The filter is immutable. On refresh clear only the count in this app's SDK block.
    // Keep an untouched verified prefix across repeated early cancellations.
    cold_prefix.pid=0;
    r->touched=1;
    uint32_t zero_count=0;
    int rc=(r->previous || (r->recovered && w[16]))?phone_game_write(x->source+160,&zero_count,4):
                       phone_game_write(x->source+64,filter,sizeof filter);
    if(rc!=PHONE_GAME_OK || !same_game(r->pid) || phone_game_read(x->source,w,256)!=PHONE_GAME_OK ||
       memcmp(filter,w+16,64)){r->why="Filter unverified";return 0;}
    for(int j=0;j<64;j++)if((j<16 || j>=32) && w[j]){
        // No handle has been opened for this filter. Never repair a changed page.
        uint32_t wanted[64]={0},sample[64];
        memcpy(wanted+16,filter,sizeof filter);
        int clean=0;
        for(int pass=0;pass<2;pass++){
            if(!ready(r))break;
            memset(sample,0xa5,sizeof sample);
            if(phone_game_read(x->source,sample,sizeof sample)!=PHONE_GAME_OK ||
               memcmp(sample,wanted,sizeof sample) || !ready(r))break;
            clean++;
        }
        phone_log("MG394 filter P%02u after offset=%d clean=%d previous=%d recovered=%d",
                  page_no,j*4,clean,!!r->previous,r->recovered);
        if(clean==2){memcpy(w,sample,sizeof w);break;}
        snprintf(r->phase,sizeof r->phase,"P%02u after - restart GTA",page_no);
        r->why=r->phase;return 0;
    }
    memcpy(expected[x-r->rows],w,sizeof w);
    if(!ready(r))return 0;
    // Keep the ten immutable filters valid for reuse, including skipped slots.
    if(r->fast && page_no>=6 && page_no<=8)return 1;
    uint64_t args[]={x->inv,x->source+64,x->source+160},ret[3]={0};
    static const char *labels[]={"J0","J1","J2","JR","LR","JG","JC","JP","JB","LS"};
    const char *slot=labels[x-r->rows];
    snprintf(r->phase,sizeof r->phase,"Opening %s",slot);
    r->err=phone_native(OPEN_QUERY,args,3,ret,MG_WAIT(4));
    if(r->err){r->why="Open status unknown";return 0;}
    if(ret[0]>4){r->why="Search not started";return 0;}
    uint64_t handle=ret[0];
    int success=0,release=0;
    if((r->why=verify(r->pid)))goto close;
    if(phone_game_read(x->source,w,256)!=PHONE_GAME_OK || memcmp(filter,w+16,64)){
        r->why="Filter changed";goto close;
    }
    for(int j=0;j<64;j++)if((j<16 || j>=32) && j!=40 && w[j]){
        r->why="Count format";goto close;
    }
    memcpy(expected[x-r->rows],w,sizeof w);
    x->count=w[40];
    if(x->count>1024){r->why="Unexpected count";goto close;}
    int group=(int)(x-r->rows);
    unsigned limit=group>=5 && group<8?48:8;
    for(unsigned k=0;k<x->count && k<limit;k++){
        // Reuse only the app-owned result area after a completed synchronous read.
        uint64_t dest=x->out;
        static const uint32_t zero[64]={0};
        if(!ready(r))goto close;
        if(phone_game_write(dest+64,zero,64)!=PHONE_GAME_OK ||
           !same_game(r->pid) ||
           phone_game_read(dest,w,sizeof w)!=PHONE_GAME_OK || memcmp(w,zero,sizeof w)){
            r->why="Row area not ready";goto close;
        }
        memcpy(expected[10],w,sizeof w);
        uint64_t rowargs[]={handle,k,dest+64};
        uint32_t ok;
        snprintf(r->phase,sizeof r->phase,"Slot %s - row %u",slot,k+1);
        if(!call(r,ROW_QUERY,rowargs,3,&ok))goto close;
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
        memcpy(expected[10],w,sizeof w);
        if(group>=5 && group<8){
            struct link_row *link=&chain[group-5][k];
            link->item=w[20];
            memcpy(link->id,w+16,sizeof link->id);
            memcpy(link->parent,w+21,sizeof link->parent);
            continue;
        }
        memcpy(x->records[k].id,w+16,16);
        struct record *v=&x->records[k];
        v->item=w[20];
        v->mask=1u<<(x-r->rows);
        memcpy(v->meta,w+21,4*sizeof *w);
        memcpy(v->meta+4,w+26,6*sizeof *w);
    }
    success=1;
close:
    // Only cleanup may run while the phone is hidden. Revalidate the process first.
    if(verify(r->pid) || (release=phone_native(CLOSE_QUERY,&handle,1,ret,
       MG_WAIT(4)|PHONE_NATIVE_ANY_TIME))!=PHONE_NATIVE_OK || ret[0]!=1){
        snprintf(r->phase,sizeof r->phase,"Releasing %s",slot);
        r->err=release;
        r->why="Release uncertain";return 0;
    }
    return success && ready(r);
}


static void finish_list(struct request *r){
    struct record *next=r->next;
    int count=0,truncated=r->rows[3].count>8 || r->rows[4].count>8 || r->rows[5].count>48 || r->rows[6].count>48 || r->rows[7].count>48;
    const int sources[]={0,1,2,8,9};
    for(int q=0;q<5;q++){
        int i=sources[q];
        struct row *x=&r->rows[i];
        if(x->count>8)truncated=1;
        for(unsigned j=0;j<x->count && j<8;j++){
            struct record *v=&x->records[j];
            int k=0;
            while(k<count && memcmp(next[k].id,v->id,sizeof v->id))k++;
            if(k==count)next[count++]=*v;
            else if(next[k].item!=v->item){r->why="ID conflict";return;}
            else {
                next[k].mask|=v->mask;
                if(memcmp(next[k].meta,v->meta,4*sizeof(uint32_t)))
                    next[k].parent_conflict=1;
                if(next[k].meta[4]!=v->meta[4])next[k].disagree=1;
            }
        }
    }
    // One-based query positions are observations, never Scooter Bros row IDs.
    for(int k=0;k<count;k++){
        struct record *v=&next[k];
        if(v->parent_conflict || v->disagree || v->meta[4])continue;
        // A missing or ambiguous link cannot establish any deeper positions.
        const uint32_t *target=v->meta;
        for(int g=0;g<3;g++){
            unsigned n=r->rows[g+5].count;
            if(n>48)break;
            int match=0;
            for(unsigned j=0;j<n;j++){
                if(memcmp(target,chain[g][j].id,sizeof v->id))continue;
                if(match){match=-1;break;}
                match=(int)j+1;
            }
            v->rank[g]=match;
            if(match<=0)break;
            target=chain[g][match-1].parent;
        }
    }
    r->count=count;
    r->truncated=truncated;

}
// This records only a checked workspace, never an incomplete vehicle list.
static void interrupted(struct request *r){
    if(!r->touched || !r->base || r->why || r->err ||
       (phone_shown()==1 && !phone_job_cancelled()) || verify(r->pid))return;
    int count=10;
    if(!r->previous)while(count && !expected[count-1][16])count--;
    if(!count || !valid_prefix(expected,count))return;
    uint32_t page_data[64];
    for(unsigned i=0;i<11;i++){
        if(!same_game(r->pid) ||
           phone_game_read(r->base+256*i,page_data,sizeof page_data)!=PHONE_GAME_OK ||
           memcmp(page_data,expected[i],sizeof page_data))return;
    }
    if(!same_game(r->pid))return;
    if(count<10){
        cold_prefix.pid=r->pid;cold_prefix.base=r->base;cold_prefix.count=count;
    }else if(!scanner_note(r->pid,r->base,expected,1,NULL))return;
    if(!r->previous){
        r->cold_verified=1;
        phone_log("Sunshine cold cancellation verified filters=%d",count);
        return;
    }
    r->retryable=1;
    r->why="Read paused - press Triangle";
}
// Worker scratch is published only on successful completion.
static struct {
    int index[64],count,linked,groups;
    uint32_t item[64],children[64],root[64][4];
    int group[64],position[64],order[64],size,active,native_only,shared_position;
    int impound[64],impounded,unknown_root,impound_manual;
} summary,pending;
static void capture_groups(struct request *r){
    memset(&pending,0,sizeof pending);
    for(int k=0;k<r->count;k++){
        const struct record *v=&r->next[k];
        if(v->disagree || v->parent_conflict || v->meta[4]>1){
            r->why="Ambiguous vehicle state";return;
        }
        if(v->meta[4]){pending.active++;continue;}
        if(v->mask & (3u<<8)){
            if(v->mask!=(1u<<8) && v->mask!=(1u<<9))r->why="Ambiguous slot";
            continue;
        }
        int n=pending.count++;
        pending.index[n]=k;
        if(v->rank[2]<=0 || r->truncated)continue;
        const struct link_row *prop=&chain[2][v->rank[2]-1];
        pending.item[n]=prop->item;
        const struct record *root=NULL;
        int valid=1;
        for(int i=3;i<=4;i++){
            int hits=0;
            for(unsigned j=0;j<r->rows[i].count;j++){
                const struct record *x=&r->rows[i].records[j];
                if(memcmp(x->id,prop->parent,sizeof x->id))continue;
                hits++;
                if(root && (x->item!=root->item || x->meta[8]!=root->meta[8]))valid=0;
                root=x;
            }
            if(hits!=1)valid=0;
        }
        if(!root || !valid)continue;
        if(root->item==0xf773fc77u){
            pending.impound[pending.impounded++]=k;
            pending.count--;
            continue;
        }
        if(root->item!=0xbad2e902u)pending.unknown_root=1;
        int g=0;
        while(g<pending.groups && memcmp(pending.root[g],root->id,sizeof root->id))g++;
        if(g==pending.groups){
            memcpy(pending.root[g],root->id,sizeof root->id);
            pending.groups++;
        }
        pending.group[n]=g+1;
        pending.children[n]=root->meta[8];
        pending.linked++;
    }
}
static uint32_t child294[48][5];
// Worker only. Keep the unmodified MG309 result authoritative.
static uint32_t observed311[48][10];
static double times311[3],remaining311;
static void compare311(const struct request *r){
    const struct row *jr=&r->rows[3], *lr=&r->rows[4];
    int roots=0,ids=0,items=0,parents=0,slots=0,positions=0,order=0;
    uint32_t slot_sample=0;
    if(pending.count<1)return;
    const struct record *first=&r->next[pending.index[0]];
    int ref=first->rank[2]-1;
    if(ref<0 || ref>=48 || (unsigned)ref>=r->rows[7].count)return;
    const uint32_t *anchor=chain[2][ref].parent;
    int hits=0;
    const struct record *root=NULL;
    for(unsigned a=0;a<jr->count && a<8;a++){
        const struct record *x=&jr->records[a];
        for(unsigned b=0;b<lr->count && b<8;b++){
            const struct record *y=&lr->records[b];
            if(!memcmp(x->id,y->id,16) && x->item==y->item &&
               x->meta[8] && x->meta[8]<=48 && x->meta[8]==y->meta[8]){
                roots++;
                if(!memcmp(x->id,anchor,16)){hits++;root=x;}
            }
        }
    }
    int unique=hits==1 && jr->count<=8 && lr->count<=8 &&
        !memcmp(root->id,pending.root[0],16) && root->meta[8]==pending.children[0];
    int n=pending.count,rank=0;
    // The verified MG309 order places the bonus entries first.
    for(unsigned i=0;i<pending.children[0] && i<48;i++){
        const uint32_t *child=observed311[i];
        if(!child[4])continue;
        for(int k=0;k<n;k++){
            const struct record *v=&r->next[pending.index[k]];
            if(v->rank[1]<1 || v->rank[1]>48 || v->rank[2]<1 || v->rank[2]>48)continue;
            const struct link_row *jc=&chain[1][v->rank[1]-1];
            if(memcmp(jc->parent,child,16))continue;
            const struct link_row *jp=&chain[2][v->rank[2]-1];
            ids+=!memcmp(jp->id,child,16);
            items+=jp->item==child[4];
            parents+=!memcmp(anchor,child+5,16) && !memcmp(jp->parent,child+5,16);
            if(child[9]!=r->rows[7].slot)slot_sample=child[9];
            else slots++;
            positions+=pending.position[k]==(int)i+1;
            int dest=pending.size-n+rank++;
            order+=dest>=0 && dest<pending.size && pending.order[dest]==pending.index[k];
        }
    }
    int ok=unique && n>0 && rank==n && ids==n && items==n && parents==n &&
        slots==n && positions==n && order==n;
    phone_log("MG394 JP ok=%d fast=%d n=%d roots=%d unique=%d read=%u ids=%d items=%d parents=%d slots=%d pos=%d order=%d",
        ok,r->fast,n,roots,unique,r->last_reads309,ids,items,parents,slots,positions,order);
    phone_log("MG394 anchor hits=%d candidates=%d group_count=%d remaining_ms=%d",
        hits,roots,pending.groups,(int)(1000*remaining311));
    phone_log("MG394 levels JG_ms=%d JC_ms=%d JP_ms=%d expected_slot=%08x mismatch_sample=%08x",
        (int)(1000*times311[0]),(int)(1000*times311[1]),(int)(1000*times311[2]),
        r->rows[7].slot,slot_sample);
}

#include "index286.h"
#include "impound_order.h"
// A shared property does not imply a shared vehicle. Only a complete
// single collection can use local order; never use it for an automatic quote.
static int shared_positions(const struct request *r){
    if(pending.native_only || pending.count<2 || r->fast || r->truncated ||
       pending.groups!=1 || pending.unknown_root || pending.linked!=pending.count ||
       r->last_reads309!=pending.children[0] || !pending.children[0])return 0;
    int collision=0;
    for(int i=0;i<pending.count;i++){
        if(pending.position[i]<=0 || (unsigned)pending.position[i]>pending.children[0])return 0;
        for(int j=0;j<i;j++)collision|=pending.position[i]==pending.position[j];
    }
    return collision;
}

// Only aggregate counters. No raw log text, identifiers, paths or model names.
static void format_positions(const struct request *r,char *line,size_t capacity){
    int affected=0,pairs=0,same=0,levels[3]={0};
    for(int i=0;i<pending.count;i++){
        const struct record *v=&r->next[pending.index[i]];
        int shared=0;
        for(int j=0;j<pending.count;j++){
            if(j==i || pending.position[j]!=pending.position[i])continue;
            shared=1;
            if(j>i)continue;
            const struct record *other=&r->next[pending.index[j]];
            pairs++;
            same+=v->item==other->item;
            for(int g=0;g<3;g++)levels[g]+=v->rank[g]>0 && v->rank[g]==other->rank[g];
        }
        affected+=shared;
    }
    snprintf(line,capacity,"[SG-POS-01] Shared garage position vehicles=%d active=%d impounded=%d affected=%d pairs=%d same_model_pairs=%d shared_JG=%d shared_JC=%d shared_JP=%d manual_retrieve=1",
        r->count,pending.active,pending.impounded,affected,pairs,same,levels[0],levels[1],levels[2]);
}

// Bonus priority is a prediction. Only propose focus, never accept or order.
static int predict(struct request *r){
    for(int slot=8;slot<=9;slot++){
        if(r->rows[slot].count>1){r->why="Ambiguous bonus slot";return 0;}
        for(int k=0;k<r->count;k++){
            const struct record *v=&r->next[k];
            if(!v->meta[4] && v->mask==(1u<<slot))
                pending.order[pending.size++]=k;
        }
    }
    int shared=shared_positions(r);
    if(shared){
        pending.shared_position=1;
        pending.native_only=1;
        for(int i=0;i<pending.count;i++)pending.order[pending.size++]=pending.index[i];
    }
    int previous=0;
    for(int j=0;!shared && j<pending.count;j++){
        int best=-1;
        for(int i=0;i<pending.count;i++)
            if(pending.position[i]>previous &&
               (best<0 || pending.position[i]<pending.position[best]))best=i;
        if(best<0){r->why="Ambiguous position";return 0;}
        pending.order[pending.size++]=pending.index[best];
        previous=pending.position[best];
    }
    for(int i=0;i<pending.impounded;i++)
        pending.order[pending.size++]=pending.impound[i];
    if(pending.size+pending.active!=r->count){r->why="Incomplete garage";return 0;}
    return 1;
}
#include "compare294.h"
static void *worker(void *arg){
    struct request *r=arg;
    if(!r->query){r->why=verify(r->pid);return r;}
    double begin=phone_now();
    uint64_t keys[]={JASON_KEY,LUCIA_KEY},addr[20];
    uint32_t inv[2],slots[]={S0_SLOT,S1_SLOT,S2_SLOT,STORAGE_SLOT,STORAGE_SLOT,GARAGE_SLOT,CONTAINER_SLOT,PROPERTY_SLOT,DOMINATORBUGGY_SLOT,STANIER55_SLOT};
    if(r->found357){
        memcpy(inv,r->ids357,sizeof inv);
        begin-=r->elapsed357;
    }else for(int i=0;i<2;i++){
        snprintf(r->phase,sizeof r->phase,"Inventory %s",i?"Lucia":"Jason");
        if(!call(r,STORY_QUERY,&keys[i],1,&inv[i])){
            // Neither lookup opens an inventory handle or writes a filter.
            if(r->previous && !r->base && !r->touched &&
               (r->err==PHONE_NATIVE_TIMEOUT || r->err==PHONE_NATIVE_BUSY)){
                r->base=r->previous;
                r->retryable=1;
                r->why="Read paused - press Triangle";
            }
            return r;
        }
        if(!inv[i] || inv[i]==UINT32_MAX){r->why="Inventory missing";return r;}
    }
    if(inv[0]==inv[1]){r->why="Ambiguous inventories";return r;}
    double lookup=phone_now();
    if(r->early357){
        memcpy(r->ids357,inv,sizeof inv);
        r->started357=begin;
        r->elapsed357=lookup-begin;
        r->found357=1;
        return r;
    }
    uint64_t base=0;
    if(!block(r,SCAN_TAG,&base,sizeof expected))return r;
    r->base=base;
    for(int i=0;i<10;i++){
        addr[i]=base+256*i;
        addr[i+10]=base+2560;
    }
    // The request owns its mode. Explicit refresh keeps the full reference scan.
    r->fast=!r->previous || r->fast;
#ifdef IDS_TEST
    r->fast=r->fast && getenv("MG295_FAST");
#endif
    int fallback=0;
    double stamp[11];
    stamp[0]=phone_now();
    for(int i=0;i<10;i++){
        struct row *x=&r->rows[i];
        x->inv=inv[i==4 || i==9?1:0];x->slot=slots[i];
        x->source=addr[i];x->out=addr[i+10];
        if(!scan(r,x)){interrupted(r);return r;}
        stamp[i+1]=phone_now();
    }
    if(!ready(r)){interrupted(r);return r;}
    remaining311=0; memset(times311,0,sizeof times311);
    double quick=phone_now();
    if(r->fast){
        finish_list(r);
        if(r->why)return r;
        fallback=compare_links293(r,inv[0]);
        if(!ready(r)){interrupted(r);return r;}
        if(fallback)goto full_links;
    }
    double scanned;
assemble:
    scanned=phone_now();
    finish_list(r);
    if(r->why)return r;
    capture_groups(r);
    if(r->why)return r;
    phone_log("MG394 inventory groups=%d linked=%d/%d active=%d fast=%d fallback=%d truncated=%d",
        pending.groups,pending.linked,pending.count,pending.active,r->fast,fallback,r->truncated);
    phone_log("MG395 garage groups=%d impound=%d unknown=%d",pending.groups,pending.impounded,pending.unknown_root);
    if(!r->truncated && (pending.groups>1 || pending.unknown_root) && pending.linked==pending.count){
        // Positions from separate collections are not comparable. Retain the
        // local enumeration for browsing and leave selection to Scooter Bros.
        pending.native_only=1;
        for(int i=0;i<pending.count;i++)pending.position[i]=i+1;
    }else if(!read_collections396(r,inv[0])){
        if(!r->fast || !r->index_mismatch){cancel_index322(r);interrupted(r);return r;}
        fallback=18;
full_links:
        // Use only the original workspace. An uncertain target page stays isolated.
        r->fast=0;r->index_mismatch=0;r->why=NULL;
        if(!ready(r)){interrupted(r);return r;}
        for(int i=5;i<=7;i++){
            r->rows[i].count=0;
            if(!scan(r,&r->rows[i])){interrupted(r);return r;}
        }
        goto assemble;
    }
    if(!predict(r))return r;
    phone_log("MG394 route fast=%d fallback=%d target_calls=%d link_ms=%d",
        r->fast,fallback,r->target_calls,(int)((scanned-quick)*1000));
    if(!ready(r)){interrupted(r);return r;}
    if(!scanner_note(r->pid,base,expected,1,NULL)){
        r->why="Garage state error";return r;
    }
    phone_log("MG394 inventory refresh=%d lookup_ms=%d rows_ms=%d index_ms=%d",
        !!r->previous,(int)((lookup-begin)*1000),(int)((scanned-lookup)*1000),
        (int)((phone_now()-scanned)*1000));
    // Emit after all handles have been released, outside measured groups.
    int rows=0,links=0;
    for(int i=0;i<10;i++){
        rows+=r->rows[i].count;
        if(i>=5 && i<=7)links+=r->rows[i].count;
    }
    phone_log("MG394 groups ms setup=%d cars=%d roots=%d JG=%d JC=%d JP=%d bonus=%d",
        (int)((stamp[0]-lookup)*1000),(int)((stamp[3]-stamp[0])*1000),
        (int)((stamp[5]-stamp[3])*1000),(int)((stamp[6]-stamp[5])*1000),
        (int)((stamp[7]-stamp[6])*1000),(int)((stamp[8]-stamp[7])*1000),
        (int)((stamp[10]-stamp[8])*1000));
    phone_log("MG394 counts calls=%u links=%d parents=%d children=%u JG=%u JC=%u JP_rows=%u",
        (r->fast?16u:22u)+rows-(r->fast?links:0)+r->index_reads309+r->target_calls,r->fast?r->target_calls:links+6,pending.count*3,pending.children[0],
        r->rows[5].count,r->rows[6].count,r->rows[7].count);
    phone_log("MG394 JP skipped=%d verified=%d fallback=%d",r->skipped312,
              r->fast?r->skipped312:0,fallback);
    if(!pending.native_only && !pending.impounded && !r->skipped312)compare311(r);
    r->completed=1;
    if(pending.shared_position){
        char line[256];
        format_positions(r,line,sizeof line);
        phone_log("%s",line);
    }
    if(r->compare && !pending.native_only && !pending.impounded){
        r->comparison=compare_links293(r,inv[0]);
        if(!ready(r))return r;
    }
    return r;
}
static const struct {uint32_t key;const char *name;} items[]={
#include "items.inc"
};
static struct record list[64];
static int attempted,used,locked;
static int total,partial,restored;

static const char *label(const struct record *v){
    for(unsigned j=0;j<sizeof items/sizeof items[0];j++)
        if(items[j].key==v->item)return items[j].name;
    return "?";
}
// Keep the exact inventory instance. Active rows follow stored rows in
// local enumeration order only. This is never a Scooter Bros command index.
static int at_position(int pos){
    if(pos<0 || pos>=total)return -1;
    if(pos<summary.size)return summary.order[pos];
    int n=summary.size;
    for(int i=0;i<total;i++)if(list[i].meta[4] && n++==pos)return i;
    return -1;
}
static void pick(int pos){
    int i=at_position(pos);
    if(i<0)return;
    page=pos;
    selected=list[i];
}
static int resolve_selection(void){
    int hit=-1;
    for(int pos=0;pos<total;pos++){
        int i=at_position(pos);
        if(i<0)return -1;
        if(memcmp(selected.id,list[i].id,sizeof selected.id))continue;
        if(hit>=0 || selected.item!=list[i].item)return -1;
        hit=pos;
    }
    return hit;
}
// Only present a navigation hint. This never selects a card or a payment.
static const char *blocked366(void){
    if(!visible)return "hidden";
    if(running)return "scan";
    if(restored)return "snapshot";
    if(partial)return "partial";
    if(locked)return "locked";
    if(!job.base)return "no-base";
    if(!tracking || page<0)return "selection";
    if(page>=total)return "outside-list";
    if(summary.size-summary.impounded>16)return "layout-size";
    if(summary.active>2)return "active-count";
    if(resolve_selection()!=page)return "identity";
    int index=at_position(page);
    if(index<0)return "identity";
    const struct record *v=&list[index];
    const char *name=label(v);
    if(!!v->meta[4]!=(page>=summary.size))return "state";
    if(v->disagree)return "disagree";
    if(v->parent_conflict)return "parent";
    if(!strcmp(name,"?"))return "unknown";
    return NULL;
}
static int eligible(void){return blocked366()==NULL;}
static void explain366(const char *event){
    const char *why=blocked366();
    if(!why)why=splash_deadline?"loading":phone_shown()!=1?"off-screen":
        !supported(job.pid)?"session":"eligible";
    phone_log("MG394 quote %s reason=%s page=%d size=%d active=%d shown=%d restored=%d",
        event,why,page,summary.size,summary.active,phone_shown(),restored);
}
static const char *restore_status(void){
    if(running)return "Refreshing...";
    if(partial || locked || !job.base)return "Read blocked - restart GTA";
    if(job.retryable)return "Cached list - press Triangle";
    return auto_pending==AUTO_WAITING?"Refreshing list":"Press Triangle to refresh";
}
// When idle these codes only drive badges. Manual routes also require READY and ADVANCE.
static int status_choice401(void){
    if(!tracking || page<0 || page>=total || resolve_selection()!=page ||
       selected.disagree || selected.parent_conflict)return 0;
    if(page>=summary.size)return 529;
    return page>=summary.size-summary.impounded?545:0;
}
static void card_photo(void){
    if(!tracking || page<0 || resolve_selection()!=page || selected.disagree || selected.parent_conflict){
        hide_photo();
        stage_slot(0);
        return;
    }
    unsigned slot=1;
    for(unsigned j=0;j<sizeof items/sizeof items[0];j++)
        if(items[j].key==selected.item){slot=j+2;break;}
    stage_slot(slot);
    struct photo_key key={.item=selected.item};
    memcpy(key.id,selected.id,sizeof key.id);
    select_photo(&key);
}
#include "sunshine_quote.h"
static int quote_choice(void);
static void render(void){
    staged_card=1;
    blank();
    phone_int(INT_CHOICE,status_choice401());
    card_photo();
    char text[64];
    snprintf(text,sizeof text,"Car %d of %d",page+1,total);
    phone_text(TXT_COUNTER,page<0?"-":text);
    phone_text(TXT_STATUS,restored?restore_status():page<0?"ID not found":
               !eligible()?(page>=summary.size?" ":"Vehicle unavailable"):
               manual_quote(quote_choice())?"Choose in Scooter Bros":" ");
    phone_text(TXT_R0,tracking?label(&selected):"No vehicles");
    if(tracking && page>=0 && page<total && total>1){
        int left=at_position((page+total-1)%total);
        int right=at_position((page+1)%total);
        if(left>=0 && left<total)phone_text(TXT_R4,label(&list[left]));
        if(right>=0 && right<total)phone_text(TXT_R5,label(&list[right]));
    }
    if(page>=0 && page<summary.size){
        if(page>=summary.size-summary.impounded)snprintf(text,sizeof text,"Impounded");
        else snprintf(text,sizeof text,"Garage %02d of %02d",page+1,summary.size-summary.impounded);
        phone_text(TXT_R1,text);
    }
    if(page>=summary.size && page<total){
        phone_text(TXT_R1,"Active - outside garage");
        phone_text(TXT_R2,"Choose in Scooter Bros");
    }else phone_text(TXT_R2,"Left / right to switch");
    if(restored && job.retryable)phone_text(TXT_R2,"Refresh to use photos and quotes");
}
// Called only after blocked366 has validated the selected GUID and model.
// Native rows are scoped to one section. Within it a name cannot prove
// which copy is focused, even when the inventory order looks stable.
static int quote_choice(void){
    int garage=summary.size-summary.impounded;
    int first=page>=summary.size?summary.size:page>=garage?garage:0;
    int end=page>=summary.size?total:page>=garage?summary.size:garage;
    int choice=page>=summary.size?MANUAL_ACTIVE:page>=garage?MANUAL_IMPOUND:MANUAL_GARAGE;
    if(!summary.native_only){
        uint32_t key=sunshine_name_key(label(&selected));
        for(int p=first;p<end;p++){
            if(p==page)continue;
            int i=at_position(p);
            if(i<0 || i>=total || sunshine_name_key(label(&list[i]))==key)return choice;
        }
        if(page>=summary.size){
            if(summary.active==1)choice=1;
            else if(summary.active==2)choice=3; // verify native name before Accept
        }else if(page>=garage){
            if(!summary.impound_manual && summary.impounded<=16)
                choice=page==garage?2:529+page-garage;
        }else if(summary.impounded<=1){
            // The spare half of the preceding block tags one impound row.
            choice=garage*32+page+1-16*summary.impounded;
        }else if(summary.impounded<=16){
            choice=summary.impounded*1024+garage*32+page+1;
        }
    }
    return choice;
}
static void offer_quote(void){
    if(splash_deadline || !eligible() || phone_shown()!=1 || !supported(job.pid)){explain366("blocked");return;}
    int choice=quote_choice();
    phone_log("MG396 ready choice=%d garage=%d impound=%d active=%d",choice,summary.size-summary.impounded,summary.impounded,summary.active);
    phone_int(INT_CHOICE,choice);
    phone_int(INT_ADVANCE,1);
    phone_int(INT_READY,1);
    phone_text(TXT_R2,manual_quote(choice)?"Choose in Scooter Bros":"Left / right to switch");
}
static void failure(const char *msg){
    end_splash();
    invalidate();
    armed=0;
    if(!visible || !same_game(job.pid)){clear(msg);return;}
    restored=1;
    render();
    phone_text(TXT_STATUS,msg);
}
#ifdef SUNSHINE_TWINS
// Compare already collected inventory records only. Never infer ownership from scan order.
static void trace_twins(void){
    uint32_t names[64];
    if(total<2 || total>64)return;
    for(int j=0;j<total;j++)names[j]=sunshine_name_key(label(&list[j]));
    for(int p=0;p<total;p++){
        int i=at_position(p);
        if(i<0 || i>=total)continue;
        const struct record *v=&list[i];
        int copies=0;
        for(int j=0;j<total;j++)copies+=list[j].item==v->item || names[i]==names[j];
        // Distinct active names are the control for comparing the native focus
        // with inventory order. Neither order nor the character icon is a key.
        if(copies<2 && p<summary.size)continue;
        phone_log("Twins focus car=%d name=%s hash=%08x active=%d copies=%d",
            p+1,label(v),names[i],summary.active,copies);
        const uint32_t *id=v->id,*m=v->meta;
        phone_log("Twins car=%d model=%08x id=%08x%08x%08x%08x src=%x group=%s",
            p+1,v->item,id[0],id[1],id[2],id[3],v->mask,
            p>=summary.size?"active":p>=summary.size-summary.impounded?"impound":"garage");
        phone_log("Twins car=%d parent=%08x%08x%08x%08x fields=%x,%x,%x,%x,%x,%x",
            p+1,m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[8],m[9]);
    }
}
#endif
static void collect(struct request *r){
    struct record *next=r->next;
    int count=r->count,truncated=r->truncated;
    if(r->previous && truncated){
        failure("Partial refresh");return;
    }
    if(!count){end_splash();clear("No rows");return;}


    memcpy(list,next,count*sizeof *list);
    page=0;total=count;partial=truncated;restored=0;
    if(r->previous)used++;
    locked=truncated;
    save309(r);
    summary=pending;
#ifdef SUNSHINE_TWINS
    trace_twins();
#endif
    if(tracking)page=resolve_selection();
    else if(total){tracking=1;pick(0);}
    else page=-1;
    visible=1;render();
    offer_quote();
    if(r->compare && !pending.native_only && !pending.impounded)phone_text(TXT_STATUS,r->comparison?"Check failed":"Order verified");
}
static void done(void *result,int status,void *arg) {
    struct request *r=arg;
    running=0;
    if(r->manual359)phone_int(INT_ADVANCE,0);
    if(r->cold_verified && r->epoch!=epoch && !visible && same_game(r->pid)){
        attempted=armed=0;
        auto_search=1;
        search_due=phone_now()+ENTRY_STABLE;
        phone_log("Sunshine restart cold scan on visible entry");
        return;
    }
    if(r->retryable && same_game(r->pid)){
        invalidate();
        if(r->previous && visible){
            locked=0;restored=1;
            // A verified, retryable cancellation may finish after HIDDEN.
            auto_pending=phone_shown()==1?AUTO_IDLE:AUTO_HIDDEN;
            if(r->epoch!=epoch && phone_shown()==1){
                auto_pending=AUTO_WAITING;
                auto_due=phone_now()+ENTRY_STABLE;
                phone_log("MG394 revalidate cancelled visit");
                return;
            }
            if((r->err==PHONE_NATIVE_BUSY || r->err==PHONE_NATIVE_TIMEOUT) &&
               !r->touched && !retried284 &&
               r->epoch==epoch && phone_shown()==1 && (auto_result || mg_paused() || (phone_now)()<resume284)){
                retry284=phone_now()+0.55;
                retried284=1;
                phone_log("MG394 retry pending status=%d before writes",r->err);
                if(!splash_deadline)render();
                phone_text(TXT_STATUS,"Resuming refresh...");
                return;
            }
        }
        end_splash();
        if(!visible){attempted=1;auto_search=0;}
        if(visible && r->previous && phone_shown()==1)render();
        else phone_text(TXT_STATUS,r->why);
        return;
    }
    if(epoch!=r->epoch){
        if(visible && r->previous && same_game(r->pid)){
            if((r->completed && !r->err && !r->why && r->base==r->previous) || (!r->touched && !r->err && !r->base && !r->why)){
                // No scan started, or all ten filters completed before a separate comparison.
                r->base=r->previous;
                locked=0;restored=1;
                auto_pending=phone_shown()==1?AUTO_WAITING:AUTO_HIDDEN;
                auto_due=phone_now()+ENTRY_STABLE;
                phone_log("MG394 safe cancellation, revalidate on stable entry");
                return;
            }
            invalidate();
            locked=restored=1;
            auto_pending=AUTO_IDLE;
            if(phone_shown()==1)failure("Read interrupted - restart GTA");
            return;
        }
        // A cancelled preflight can start over. Never replay an uncertain operation.
        if(!visible && r->pid==phone_game_pid() && r->query && !r->previous){
            attempted=r->touched && !r->completed;
            if(attempted){end_splash();phone_text(TXT_STATUS,"Read interrupted - restart GTA");}
        }
        return;
    }
    if(status!=PHONE_JOB_DONE || !result || !supported(r->pid)) {failure("Check canceled");return;}
    if(r->err){
        phone_log("MG394 read error phase=%s status=%d touched=%d",r->phase,r->err,r->touched);
        const char *reason="Unknown error";
        switch(r->err){
        case PHONE_NATIVE_BUSY:reason="Queue busy";break;
        case PHONE_NATIVE_TIMEOUT:reason="Timed out";break;
        case PHONE_NATIVE_NOGAME:reason="Game unavailable";break;
        case PHONE_NATIVE_BAD:reason="Invalid parameters";break;
        case PHONE_NATIVE_OLDHOST:reason="Outdated host";break;
        case PHONE_NATIVE_WRONG_GAME:reason="Invalid version";break;
        }
        char msg[64];
        snprintf(msg,sizeof msg,"SDK %d - %s",r->err,reason);
        failure(msg);
        if(visible)return;
        phone_text(TXT_R0,r->phase);
        if(r->err==PHONE_NATIVE_TIMEOUT && !r->touched)
            phone_text(TXT_R1,"Press Triangle to refresh");
        else phone_text(TXT_R1,r->why?r->why:"Diagnostics complete");
        return;
    }
    if(r->why) {phone_log("MG394 inventory stopped: %s",r->why);failure(r->why);return;}
    if(!r->query) {
        armed=r->pid;
        until=phone_now()+30;
        phone_text(TXT_STATUS,"Verified for 30 s");
        return;
    }
    if(r->early357){
        if(!r->found357){failure("Check canceled");return;}
        attempted=0;
        armed=r->pid;
        auto_search=2;
        return;
    }
    if(!r->completed){failure("Read incomplete");return;}
    collect(r);
}
static int departed,back_to_selector,internal_row;
static int quote_steps,home_snapshot,external_camera313;
// A visit survives user think time, never a lost session or an incomplete scan.
static int focus_valid;
static void check_return(void){
    if(!(home_snapshot || quote_steps || focus_valid))return;
    if(!phone_live() || !visible || running || partial || locked || !same_game(job.pid)){
        home_snapshot=quote_steps=focus_valid=back_to_selector=0;
    }
}
void app_init(void) {
    departed=back_to_selector=0;
    focus_valid=0;
    home_snapshot=quote_steps=0;
    phone_log("MG394 init");
    phone_require(0,phone_game_supported()==1);
    auto_search=1;
    clear("Waiting for garage");
    publish_cover();
}
// This flag is owned by the UI thread. It never freezes the UI clock.
static atomic_int settling321;
int mg_ready344(void){return !mg_paused() && !settling321;}
void mg_gate321(int wait){
    if(wait!=settling321)phone_log("MG394 native gate wait=%d",wait);
    settling321=wait;
}
static void refresh(int automatic,int compare){
        if(!automatic && (mg_paused() || settling321 || phone_shown()!=1)){
            if(phone_shown()==1)phone_text(TXT_STATUS,"Waiting for GTA");
            return;
        }
        if(automatic!=2)retried284=0;
        retry284=0;
        if(automatic==2)automatic=1;
        if(!visible){phone_text(TXT_STATUS,"Find vehicles first");return;}
        if(!supported(job.pid)){end_splash();clear("Session changed");return;}
        if(partial || locked || !job.base){failure("Refresh unavailable");return;}
        forget_absent();
        // Reuse only a completed or explicitly retryable scan.

        auto_pending=AUTO_IDLE;
        phone_log("MG394 refresh automatic=%d",automatic);
        auto_result=automatic;
        locked=1;
        job=(struct request){.pid=job.pid,.epoch=epoch,.query=1,.previous=job.base,.compare=compare,.fast=!!automatic};
        phone_text(TXT_STATUS,automatic?"Loading garage":"Refreshing...");
        running=1;
        job.manual359=!automatic;
        if(job.manual359)phone_int(INT_ADVANCE,4);
        int refused=0;
#if defined(IDS_TEST) && defined(AUTO_SEARCH_TEST)
        extern int reject322;
        refused=reject322==1;
#endif
        if(refused || phone_job_for(1,worker,&job,done)<0){
            running=0;
            job.base=job.previous;
            job.err=PHONE_NATIVE_BUSY;
            job.retryable=1;
            job.why="Local queue busy";
            phone_log("MG394 local queue refused before scan");
            done(&job,PHONE_JOB_DONE,&job);
        }
        return;
}
#include <stdlib.h>
#include "album203.h"
#ifdef IDS_TEST
void test_camera_row_active(void){album_mode=1;camera_row313=1;}
#endif
static int camera_hint319,held_shown319;
#include "specs368.h"
#include "gauges369.h"
static const unsigned char *scores369;
static double began369;
static int last369,frames394,slow394;
static void animate369(void){
    if(!scores369 || last369==20 || mg_paused() || phone_shown()!=1)return;
    double elapsed=mg_time()-began369;
    // At 30 Hz, send two extra copies of the final image on separate ticks.
    int frame=elapsed>=20.0/30?20:elapsed>0?(int)(elapsed*30.0):0;
    int step=frame>18?18:frame;
    if(frame<=last369)return;
    static unsigned char pixels[65536];
    if(!pixels[0])for(int j=0;j<4096;j++)pixels[16*j]=64;
    for(int i=0;i<5;i++){
        int n=(scores369[i]*step*(54-step)+324)/648;
        if(n>100)n=100;
        for(int k=0;k<256;k++)
            memcpy(pixels+16*pos369[i][k],strips369[n]+16*k,16);
    }
    if(phone_frame(PIC_GAUGES,pixels,sizeof pixels)==0){
        slow394=0;
        last369=frame;
        frames394++;
        if(frame==20)phone_log("MG394 Specs updates=%d elapsed_ms=%d",frames394,(int)(elapsed*1000));
    }else slow394=1;
}

static void describe368(void){
    int valid=tracking && page>=0 && page<total && resolve_selection()==page &&
              !selected.disagree && !selected.parent_conflict;
    struct spec368 d=spec368_lookup(valid?selected.item:0);
    char text[112];
    snprintf(text,sizeof text,"%s%s%s%s%s%s%s",d.category,
        *d.secondary?" \xc2\xb7 ":"",d.secondary,*d.decade?"    |    ":"",d.decade,
        *d.era?" \xc2\xb7 ":"",d.era);
    phone_text(TXT_META368,*text?text:" ");
    snprintf(text,sizeof text,"%s",*d.shop?d.shop:" ");
    phone_text(TXT_R1,text);
    const int score[]={TXT_R2,TXT_R3,TXT_R4,TXT_R5,TXT_STATUS};
    for(int i=0;i<5;i++){
        if(d.ratings)snprintf(text,sizeof text,"%d.%d",d.ratings[i]/10,d.ratings[i]%10);
        phone_text(score[i],d.ratings?text:" ");
    }
    phone_int(INT_READY,0);
    phone_int(INT_CHOICE,status_choice401());
    scores369=d.ratings;
    began369=mg_time();last369=-1;frames394=slow394=0;
    animate369();
    phone_int(INT_ADVANCE,(d.ratings?6:8)+(!*d.shop));
}
/* One owned job, its workspace remains private until main-thread delivery. */
#ifndef IDS_TEST
static int pending386,worldpid386,busy386,tab386,available386;
static unsigned generation386,allocRetry386;
static double retry386;
static struct { int pid; unsigned generation,item,key,mask,retry; char lines[3][48]; } read386;
void mg_world386(int pid){worldpid386=pid;}
static void stop386(void){
    phone_log("MG394 cancel gen=%u busy=%d ms=%u",generation386,busy386,(unsigned)(mg_time()*1000));
    generation386++;allocRetry386=0;retry386=0;pending386=tab386=available386=0;
    phone_job_cancel_owner(386);
}
static int foreground386(void){
    if(mg_paused()){read386.retry=1;return 0;}
    return !phone_job_cancelled() && !mg_paused() && supported(read386.pid);
}
static int rejected386(int rc){
    if(rc==PHONE_NATIVE_BUSY || rc==PHONE_NATIVE_NOGAME)read386.retry=1;
    return rc!=PHONE_NATIVE_OK;
}
static void *validate386(void *unused){
    (void)unused;
    static const uint64_t fn[]={0x70bd3d0ull,0x70bd830ull,0x70be260ull};
    static const char *hash[]={"3d68d8b09131e4cc22f20c0f165226ae0fb1be32b042713d954fcf110c360e68","87511e698b9900b734ae68a8aeba826b79840f232e3d7225642f869a28db725c",
        "4299e9f581f82beadce186ded1f78037d14083fbe52070f963f387de74d1e1c9"};
    static const uint32_t base[]={0xea5d9ff6,0xd27ac355,0x89ed7597};
    if(!foreground386() || verify(read386.pid))return NULL;
    for(int i=0;i<3;i++){
        struct sha256 sha;unsigned char bytes[64];char hex[65];
        if(!foreground386() || phone_game_read(fn[i],bytes,64)!=PHONE_GAME_OK)return NULL;
        sha256_init(&sha);sha256_update(&sha,bytes,64);sha256_hex(&sha,hex);
        if(strcmp(hex,hash[i]))return NULL;
    }

    if(!foreground386())return NULL;
    uint64_t buf=phone_data_alloc("mg386id",48);
    if(!buf){read386.retry=2;return NULL;}
    if((buf&15u) || buf>UINT64_MAX-48 || !foreground386())return NULL;
    uint64_t confirmed=phone_data_alloc("mg386id",48);
    if(!confirmed){read386.retry=2;return NULL;}
    if(confirmed!=buf)return NULL;
    for(int i=0;i<3;i++){
        uint32_t ids[12]={base[i],read386.key,0x5b5eeffe,UINT32_MAX,
            1,2,3,4,0x7fc00000,UINT32_MAX,0x55aa,0xa55a},copy[12];
        uint64_t args[]={buf,buf+32},ret[3]={0};
        if(!foreground386() || verify(read386.pid) || !foreground386() ||
           phone_game_write(buf,ids,48)!=PHONE_GAME_OK ||
           phone_game_read(buf,copy,48)!=PHONE_GAME_OK || memcmp(copy,ids,48) ||
           !foreground386())return NULL;
        phone_log("MG394 validation begin item=%08x metric=%d",read386.item,i);
        if(rejected386(phone_native(fn[0],args,1,ret,PHONE_NATIVE_WAIT(2))) ||
           !foreground386() || phone_game_read(buf,copy,48)!=PHONE_GAME_OK ||
           memcmp(copy,ids,48) || ret[0]>1)return NULL;
        if(!ret[0])continue;
        ret[0]=0;
        if(!foreground386() || verify(read386.pid) || !foreground386() ||
           rejected386(phone_native(fn[i==2?2:1],args,2,ret,PHONE_NATIVE_WAIT(2))) ||
           !foreground386() || phone_game_read(buf,copy,48)!=PHONE_GAME_OK ||
           memcmp(copy,ids,32) || memcmp(copy+10,ids+10,8) ||
           (i!=2 && copy[9]!=UINT32_MAX) || ret[0]>1)return NULL;
        phone_log("MG394 item=%08x metric=%d result=%u raw=%08x%08x",
            read386.item,i,(unsigned)ret[0],copy[9],copy[8]);
        if(!ret[0])continue;
        char *line=read386.lines[i];
        if(i==2){
            uint64_t ms;memcpy(&ms,copy+8,8);
            if(ms>360000000000ull)continue;
            unsigned t=(unsigned)(ms/1000);
            snprintf(line,48,"%02u:%02u:%02u",t/3600,t/60%60,t%60);
        }else{
            float f;memcpy(&f,copy+8,4);
            if(copy[8]>=0x7f800000u || f>(i?1e10f:10000.f))continue;
            unsigned n=(unsigned)((double)f*(i?0.1:100.)+0.5);
            snprintf(line,48,"%u.%02u %s",n/100,n%100,i?"km":"km/h");
        }
        read386.mask|=1u<<i;
    }
    return &read386;
}
/* Only the main thread touches cached lines. One entry per known model. */
static const uint32_t models390[][2]={
#include "models.inc"
};
static struct record390 {
    unsigned mask;
    char lines[3][48];
} cache390[sizeof models390/sizeof *models390];
static int pid390;
static void forget390(void){
    if(busy386 || pending386 || available386)stop386();
    memset(cache390,0,sizeof cache390);
    pid390=0;
}
static struct record390 *record390(unsigned item){
    for(unsigned i=0;i<sizeof models390/sizeof *models390;i++)
        if(models390[i][0]==item)return &cache390[i];
    return NULL;
}
static int can_read390(void){
    return pending386 && !busy386 && !settling321 && !mg_paused() &&
           visible && tracking && same_game(pending386) && job.pid==pending386 &&
           phone_live() && phone_shown()==1 && !selected.disagree &&
           !selected.parent_conflict && !partial && !running &&
           resolve_selection()==page;
}
// Only request fresher host status while awaiting admission, never poll game data here.
int mg_stats_waiting(void){
    return details368 && pending386 && !busy386 && !worldpid386 &&
           visible && tracking && !settling321 && !mg_paused() && phone_shown()==1;
}
static int recall390(int pid){
    if(busy386 || pid<=0 || pid!=pid390)return 0;
    struct record390 *r=record390(selected.item);
    if(!r || !r->mask)return 0;
    memset(&read386,0,sizeof read386);
    read386.pid=pid;read386.item=selected.item;read386.generation=generation386;
    read386.mask=available386=r->mask;pending386=0;
    memcpy(read386.lines,r->lines,sizeof r->lines);
    phone_log("MG394 stats cache hit item=%08x mask=%u",read386.item,r->mask);
    return 1;
}
static void done386(void *result,int status,void *arg){
    (void)arg;busy386=0;
    phone_log("MG394 done gen=%u current=%u status=%d ms=%u",read386.generation,generation386,status,(unsigned)(mg_time()*1000));
    if(status || generation386!=read386.generation)return;
    phone_log("MG394 delivery item=%08x mask=%u complete=%d",read386.item,read386.mask,result!=NULL);
    if(!result){
        if(read386.retry==2){
            /* A cached ready reply may predate a workspace hold. Require a new ACK. */
            worldpid386=0;
            if(allocRetry386)return;
            allocRetry386=1;
        }
        if(read386.retry){pending386=read386.pid;retry386=mg_time()+0.35;}
        return;
    }
    pending386=0;
    if(read386.pid!=job.pid || !same_game(job.pid) || read386.item!=selected.item ||
       resolve_selection()!=page)return;
    available386=read386.mask;
    if(available386){
        if(pid390!=job.pid){memset(cache390,0,sizeof cache390);pid390=job.pid;}
        struct record390 *r=record390(read386.item);
        if(r){
            memcpy(r->lines,read386.lines,sizeof r->lines);
            r->mask=read386.mask;
        }
    }

}
static void request386(int pid){
    const uint32_t (*models)[2]=models390;
    const char *version=phone_game_version();
    if(!sg_candidate(sg_profile_for(version)) || phone_game_supported()!=1){pending386=0;return;}
    if(mg_time()<retry386 || busy386)return;
    pending386=0;
    for(unsigned i=0;i<sizeof models390/sizeof *models;i++){
        if(models[i][0]!=selected.item)continue;
        memset(&read386,0,sizeof read386);
        read386.pid=pid;read386.item=selected.item;read386.key=models[i][1];
        read386.generation=generation386;busy386=1;
        phone_log("MG394 start item=%08x gen=%u ms=%u",read386.item,generation386,(unsigned)(mg_time()*1000));
        if(phone_job_for(386,validate386,NULL,done386)<0){busy386=0;pending386=pid;retry386=mg_time()+0.35;}
        return;
    }
}
/* Stage 10: waiting or empty. 11..13: number of real rows plus ten. */
static double opened386,stats_wall;
static int drawn386;
static void history386(void){
    if(!tab386 || !visible || !tracking || !same_game(job.pid) || mg_paused() ||
       settling321 || phone_shown()!=1)return;
    if(!available386){
        int waiting=pending386 || busy386;
        double elapsed=mg_time()-opened386;
        int phase=waiting?(int)((elapsed>0?elapsed:0)*5.0)%4:-1;
        int gate=waiting && !busy386 && !worldpid386 && elapsed>=1.0;
        int state=phase+(gate?4:0);
        if(state==drawn386)return;
        if(gate && drawn386<4)
            phone_log("MG394 stats waiting host gen=%u ms=%u",generation386,(unsigned)(mg_time()*1000));
        drawn386=state;
        static const char *pulse[]={"\xc2\xb7","\xc2\xb7  \xc2\xb7","\xc2\xb7  \xc2\xb7  \xc2\xb7","\xc2\xb7  \xc2\xb7"};
        phone_text(TXT_R1,gate?"Waiting for GTA":waiting?"Reading stats":"Stats unavailable");
        phone_text(TXT_R2,waiting?pulse[phase]:" ");
        phone_int(INT_ADVANCE,10);
        return;
    }
    if(drawn386==-3 || read386.pid!=job.pid || read386.item!=selected.item ||
       read386.generation!=generation386 || resolve_selection()!=page)return;
    drawn386=-3;
    const int slots[]={TXT_R1,TXT_R2,TXT_R3,TXT_R4,TXT_R5,TXT_STATUS};
    const char *titles[]={"Top speed","Distance","Drive time"};
    int n=0;
    for(int i=0;i<3;i++)if(available386&(1<<i)){
        phone_text(slots[n++],titles[i]);phone_text(slots[n++],read386.lines[i]);
    }
    phone_int(INT_ADVANCE,10+n/2);
    phone_log("MG394 stats render gen=%u item=%08x rows=%d tab_ms=%.0f wall_ms=%.0f",generation386,selected.item,n/2,(mg_time()-opened386)*1000,((phone_now)()-stats_wall)*1000);
    while(n<6)phone_text(slots[n++]," ");
}
static void toggle386(void){
    if(!visible || !tracking || !same_game(job.pid) || mg_paused() || settling321 ||
       phone_shown()!=1)return;
    tab386=!tab386;
    if(!tab386){describe368();return;}
    if(can_read390())recall390(pending386);
    opened386=mg_time();drawn386=-2;
    stats_wall=(phone_now)();
    phone_log("MG394 stats tab gen=%u item=%08x ms=%u",generation386,selected.item,(unsigned)(opened386*1000));
    history386();
}
#endif

#ifndef IDS_TEST
double mg_specs_due394(void){
    if(slow394 || !details368 || tab386 || !scores369 || last369>=20 || !visible ||
       !tracking || settling321 || mg_paused() || !phone_live() || phone_shown()!=1)return -1;
    double left=(last369+1)/30.0-(mg_time()-began369);
    return left>0?(left<0.0001?0.0001:left):0;
}
void mg_specs_frame394(void){animate369();}
#endif
static int details_event368(int ev){
    if(ev==EV_DETAILS){
        if(!details368 && visible && tracking && page>=0 && page<total &&
           !running && !splash_deadline && !camera_active() && !restoring && !restore_confirm &&
           !mg_paused() && !settling321 && phone_shown()==1 && same_game(job.pid) &&
           auto_pending!=AUTO_WAITING && !partial && !selected.disagree && !selected.parent_conflict){
            leave_album();
            details368=1;
#ifndef IDS_TEST
            phone_log("MG394 details item=%08x",(unsigned)selected.item);
            if(resolve_selection()==page)pending386=job.pid;
#endif
            describe368();
        }
        return 1;
    }
    if(ev==(PHONE_EV_LEFT|EV_DETAILS)){
#ifndef IDS_TEST
        if(details368)toggle386();
#endif
        return 1;
    }
    if(!details368)return 0;
    if(ev==PHONE_EV_GAME || ev==PHONE_EV_HIDDEN || ev==EV_EXIT || ev==EV_LAUNCHFOCUSEDAPP){
        details368=0;
#ifndef IDS_TEST
        stop386();
#endif
        invalidate();
        return 0;
    }
    if(ev==EV_MG_RESTORE_BACK){
        if(mg_paused() || settling321 || phone_shown()!=1)return 1;
        details368=0;
#ifndef IDS_TEST
        stop386();
#endif
        invalidate();
        if(visible && phone_shown()==1 && same_game(job.pid)){
            render();
            offer_quote();
        }
        return 1;
    }
    if((ev==EV_NEXT || ev==EV_PREV || ev==(PHONE_EV_LEFT|EV_NEXT)) &&
       !running && !mg_paused() && !settling321 && phone_shown()==1 && visible &&
       same_game(job.pid) && total>1){
        int next=(page+(ev==EV_NEXT?1:total-1))%total;
#ifndef IDS_TEST
        int keepTab386=tab386;
        stop386();
#endif
        warm_direction=ev==EV_NEXT?1:-1;
        pick(next);
        moving318=1;render();moving318=0;
        describe368();
#ifndef IDS_TEST
        pending386=job.pid;
        if(keepTab386)toggle386();
#endif
    }
    return 1;
}

static void idle_neighbors(void){
    if(!visible || !tracking || total<2 || page<0 || page>=total || partial || restored ||
       locked || running || splash_deadline || restore_confirm || restoring || album_mode ||
       camera_hint319 || camera_active() || settling321 || mg_paused() || !phone_live() ||
       phone_shown()!=1 || photo_busy || photo_pending || preview_wait || catalog_caption318 ||
       warm_busy || preview_failed || phone_now()<warm_next ||
       !supported(job.pid) || resolve_selection()!=page)return;
    warm_next=phone_now()+0.030;
    struct photo_key keys[3]={0};
    int count=0;
    for(int n=0;n<3 && n<total;n++){
        int delta=n==0?0:n==1?warm_direction:-warm_direction;
        int idx=at_position((page+total+delta)%total);
        if(idx<0 || idx>=total || list[idx].disagree || list[idx].parent_conflict)continue;
        int unique=1;
        for(int j=0;j<total;j++)
            if(j!=idx && !memcmp(list[idx].id,list[j].id,sizeof list[idx].id))unique=0;
        if(!unique)continue;
        keys[count].item=list[idx].item;
        memcpy(keys[count++].id,list[idx].id,sizeof keys[0].id);
    }
    if(count>1)warm_neighbors(keys,count);
}
// A short hold may outlast a directional press. Never defer a confirmation,
// and discard the direction on any intervening UI event or session change.
static struct {
    int ev,pid,epoch,page,details;
    unsigned pause,revision;
} pending_arrow;
#ifdef IDS_TEST
int test_pending_arrow(void){return pending_arrow.ev;}
#endif
static int arrow_view(void){
    double elapsed=(phone_now)()-hold_start334; // wall clock, including the hold
    return elapsed>=0 && elapsed<=0.85 && visible && tracking && !running &&
        !restored && !restoring && !restore_confirm && !splash_deadline &&
        !partial && !camera_active() && !camera_completed() && !album_mode &&
        !photo_pending && !photo_busy && auto_pending!=AUTO_WAITING &&
        total>1 && page>=0 && page<total && phone_live() && phone_shown()==1 &&
        same_game(job.pid);
}
static void resume_arrow(void){
    if(!pending_arrow.ev)return;
    int ev=pending_arrow.ev;
    if(pending_arrow.pause!=pause332 || pending_arrow.pid!=job.pid ||
       pending_arrow.epoch!=epoch || pending_arrow.revision!=revision ||
       pending_arrow.page!=page || pending_arrow.details!=details368 || !arrow_view()){
        pending_arrow.ev=0;
        return;
    }
    if(mg_paused() || settling321)return;
    pending_arrow.ev=0;
    phone_log("Sunshine arrow resume page=%d elapsed_ms=%.0f",page,((phone_now)()-hold_start334)*1000);
    app_event(ev);
}
void app_tick(double ignored) {
    if(mg_paused() && (phone_live() || camera_active()) && (!visible || same_game(job.pid)))return;
    check_return();
    resume_arrow();
    reveal313();reveal318();
    if(splash_deadline && staged_card<0 && !running && phone_now()>=splash_deadline)end_splash();
    if(splash_deadline && staged_card>0 && !camera_active() && !camera_completed() && visible && same_game(job.pid) &&
       !running && !photo_busy && !photo_pending && !retry284 &&
       (!preview_wait || phone_now()-preview_sent314>=0.45) &&
       auto_pending!=AUTO_WAITING && phone_shown()==1 && phone_now()>=splash_deadline){
        phone_log("MG394 open ready ms=%d restored=%d wall_ms=%.0f",(int)((phone_now()-opened_at)*1000),restored,((phone_now)()-opened_wall)*1000);
        splash_deadline=0;
        phone_int(INT_SLOT,staged_slot);
        offer_quote();
        if(pending_camera361 && camera_card())camera_row313=1;
        pending_camera361=0;
    }
    if(details368){
#ifndef IDS_TEST

        if(pending386 && !busy386 && !settling321 && !mg_paused() && !running &&
           (selected.disagree || selected.parent_conflict ||
            partial || resolve_selection()!=page))pending386=0;
        if(can_read390() && !recall390(pending386)){
            if(worldpid386==-pending386)pending386=0;
            else if(worldpid386==pending386)request386(pending386);
        }
        if(tab386){history386();return;}
#endif
        animate369();return;
    }
    if(album_tick())return;
    if(camera_hint319)return;
    if(cold_retry322){
        if(!phone_live() || phone_shown()!=1 || mg_paused() || settling321 ||
           phone_now()<cold_retry322)return;
        cold_retry322=0;
    } // SHOWN also drives the cold search from tick.
    if(!settling321 && retry284 && !mg_paused() && phone_live() && phone_shown()==1 && phone_now()>=retry284){
        retry284=0;
        if(visible && !running && restored && !partial && !locked && job.retryable &&
           (job.err==PHONE_NATIVE_BUSY || job.err==PHONE_NATIVE_TIMEOUT) && !job.touched && supported(job.pid)){
            phone_log("MG394 retry read-only lookup after resume");
            refresh(2,0);
            return;
        }
    }
    phone_require(0,phone_game_supported()==1);
    if(visible && !same_game(job.pid)){end_splash();clear("Session changed");}
#if !defined(IDS_TEST) || defined(AUTO_SEARCH_TEST)
    if(!visible && !running && !attempted && auto_search && phone_shown()==1){
        if(!supported(phone_game_pid())){phone_text(TXT_STATUS,"Waiting for GTA session");return;}
        if(!phone_syms_ready()){phone_text(TXT_STATUS,"Waiting for game");return;}
        if(armed){
            if(!phone_live() || mg_paused() || settling321)return;
            double remaining=search_due-phone_now();
            if(remaining>0 && (remaining>0.16 || !cover_focused || job.found357 || cold_used322))return;
            early357=remaining>0;
            auto_search=0;app_event(EV_READ_IDS);
            early357=0;
        }
        else if(auto_search==1){auto_search=2;app_event(EV_VERIFY);}
        return;
    }
#endif
    if(auto_pending==AUTO_WAITING && !running && phone_shown()==1 && phone_now()>=auto_due){
        if(settling321 || mg_paused() || !phone_live())return;
        auto_pending=AUTO_IDLE;
        refresh(1,0);
    }
    if(armed && (phone_now()>=until || !supported(armed))) failure("Check again");
    if(!armed && !retry284 && !auto_pending)idle_neighbors();
}
void app_event(int ev) {
    pending_arrow.ev=0;
    if(mg_paused() && (ev==EV_NEXT || ev==EV_PREV || ev==(PHONE_EV_LEFT|EV_NEXT))){
        if(arrow_view()){
            pending_arrow.ev=ev;
            pending_arrow.pid=job.pid;pending_arrow.epoch=epoch;pending_arrow.page=page;
            pending_arrow.details=details368;pending_arrow.pause=pause332;pending_arrow.revision=revision;
            phone_log("Sunshine arrow pending page=%d ev=%d",page,ev);
        }
        return;
    }
#ifndef IDS_TEST
    if(ev==PHONE_EV_GAME || ev==EV_EXIT || ev==EV_LAUNCHFOCUSEDAPP ||
       ev==EV_OPEN_GALLERY || (ev==PHONE_EV_HIDDEN && !phone_live()))forget390();
#endif
    if(details_event368(ev))return;
    if(splash_deadline && ev==EV_MG_CAMERA_ROW)pending_camera361=1;
    if(ev==EV_MG_QUOTE_ROW || ev==EV_MG_IDLE_CANCEL || ev==EV_MG_GARAGE_FOCUS ||
       ev==EV_EXIT || ev==PHONE_EV_GAME || ev==PHONE_EV_HIDDEN || ev==EV_LAUNCHFOCUSEDAPP)
        pending_camera361=0;
    if(ev==EV_UPDATE && running)return;
    int horizontal361=ev==EV_NEXT || ev==EV_PREV || ev==(PHONE_EV_LEFT|EV_NEXT);
    if(horizontal361 && (restore_confirm || restoring || running || mg_paused() ||
        camera_active() || splash_deadline))return;
    if(horizontal361 && phone_shown()!=1 && visible && same_game(job.pid)){
        explain366("late-move");
        return;
    }
    int keep_camera361=(ev==EV_UPDATE || horizontal361) && camera_row313;
    // HIDDEN alone may mean focus crossed Preventivo. Only a verified
    // local SHOWN below can retain that snapshot across a hidden interval.
    if(ev==PHONE_EV_GAME || ev==EV_EXIT || ev==PHONE_EV_PAGE(0) ||
       ev==EV_LAUNCHFOCUSEDAPP || ev==EV_OPEN_GALLERY ||
       (ev==PHONE_EV_HIDDEN && !phone_live()))forget351();
    if(!camera_active() && ev==EV_OPEN_GALLERY)leave_album();
    if(ev==EV_MG_RESTORE_BACK){
        if(!restore_confirm)return;
        end_restore335();
        if(!visible || phone_shown()!=1)return;
        phone_text(TXT_R2,"Restore canceled");
        phone_log("MG394 restore cancelled by Circle");
        return;
    }
    // CAMERA is shared with the grid. A late garage focus can validate
    // SHOWN even when the host never sends a second visibility edge.
    if((ev==EV_UPDATE || (ev==EV_MG148_BEGIN && restored && job.retryable)) &&
       (phone_shown()!=1 || mg_paused() || settling321 || camera_hint319))return;
    if(ev==PHONE_EV_GAME || ev==PHONE_EV_HIDDEN || ev==EV_EXIT || ev==EV_LAUNCHFOCUSEDAPP){
        camera_hint319=held_shown319=0;
    }else if(ev==EV_CAMERA && !camera_row313 && !album_mode && !camera_active() &&
             (!visible || restored) && !running && !splash_deadline){
        camera_hint319=1;
    }else if(camera_hint319 && ev==PHONE_EV_SHOWN){
        held_shown319=1;
        home_snapshot=back_to_selector=0;
        phone_log("MG394 camera focus only, deferred garage entry");
        return;
    }else if(camera_hint319 && (ev==PHONE_EV_PAGE(0) || ev==EV_MG_GARAGE_FOCUS ||
              ev==EV_MG_CAMERA_ROW || ev==EV_MG_IDLE_CANCEL || ev==EV_UPDATE)){
        int resume=held_shown319 && phone_shown()==1;
        camera_hint319=held_shown319=0;
        if(resume)app_event(PHONE_EV_SHOWN);
    }
    if(splash_deadline && (ev==EV_NEXT || ev==EV_PREV || ev==(PHONE_EV_LEFT|EV_NEXT) ||
        ev==EV_MG148_BEGIN || ev==EV_MG148_END || ev==EV_RESTORE || ev==EV_UPDATE ||
        ev==EV_CAMERA))return;
    if(ev==PHONE_EV_GAME || ev==PHONE_EV_HIDDEN || (ev==EV_EXIT && !splash_deadline) || ev==EV_MG148_END ||
       ev==EV_UPDATE || ev==EV_MG148_BEGIN)
        retry284=0;
    if(ev==PHONE_EV_HIDDEN || ev==PHONE_EV_GAME || ev==EV_UPDATE){
        cold_retry322=0;cold_used322=0;
    }
    if(ev==EV_LAUNCHFOCUSEDAPP && camera_row313 && !camera_active() &&
       (mg_paused() || (album_mode && album_pause332!=pause332)) && !launch_edge334()){
        phone_log("MG394 skipped camera launch while paused or stale");
        return;
    }
    if(ev==PHONE_EV_GAME){home_snapshot=quote_steps=focus_valid=back_to_selector=0;mg_pause(0);resume284=0;retried284=0;}
    check_return();
    // A row focus after HIDDEN can precede SHOWN. A new page or exit
    // invalidates this visual hint without altering the snapshot policy.
    if(ev==PHONE_EV_HIDDEN || ev==PHONE_EV_GAME ||
       ev==EV_EXIT || ev==EV_LAUNCHFOCUSEDAPP || ev==EV_UPDATE)internal_row=0;
    if(ev==PHONE_EV_PAGE(0))internal_row=-1;
    if((ev==EV_MG_IDLE_CANCEL || ev==EV_MG_CAMERA_ROW) && internal_row==0 && focus_valid && home_snapshot && !departed &&
       auto_pending==AUTO_HIDDEN)internal_row=1;
    if(ev==PHONE_EV_HIDDEN || ev==PHONE_EV_GAME || ev==EV_MG_CAMERA_ROW)external_camera313=0;
    if(ev==EV_CAMERA && !camera_row313 && auto_pending==AUTO_HIDDEN)external_camera313=1;
    // A native quote focus can hide the page before the row event.
    if(ev==PHONE_EV_HIDDEN)end_restore335();
    int quote_return=0,home_return=0;
    if(ev==PHONE_EV_HIDDEN && !restored){
        home_snapshot=phone_live() && visible && !running && !partial && !locked &&
            job.base && !job.retryable && !camera_active() &&
            !restoring && !restore_confirm && !quote_steps && tracking &&
            page>=0 && page<total && same_game(job.pid);
    }else if(ev==PHONE_EV_SHOWN){
        home_return=home_snapshot && !external_camera313 && auto_pending==AUTO_HIDDEN;
        home_snapshot=0;
    }else if(ev!=EV_EXIT && ev!=PHONE_EV_HIDDEN && ev!=PHONE_EV_PAGE(0) &&
             ev!=EV_MG_IDLE_CANCEL && ev!=EV_MG_CAMERA_ROW && ev!=EV_CAMERA && ev!=EV_MG_GARAGE_FOCUS)home_snapshot=0;
    if(ev==PHONE_EV_PAGE(0) || ev==PHONE_EV_SHOWN)
        phone_log("MG394 return ev=%d steps=%d home=%d live=%d",ev,quote_steps,home_return,phone_live());
    if(ev==EV_LAUNCHFOCUSEDAPP){
        // HIDDEN may arrive before the quote launch. Never reuse a camera visit.
        quote_steps=(!album_mode && !camera_active() && !restoring && phone_live() &&
            ((focus_valid && auto_pending==AUTO_HIDDEN) || eligible()))?1:0;
    }else if(ev==EV_EXIT && quote_steps){
        if(++quote_steps>3)quote_steps=0;
    }else if(ev==PHONE_EV_SHOWN){
        quote_return=quote_steps==3 && auto_pending==AUTO_HIDDEN;
        quote_steps=0;
    }else if(ev!=PHONE_EV_HIDDEN && ev!=EV_MG_IDLE_CANCEL && ev!=EV_MG_GARAGE_FOCUS && ev!=PHONE_EV_PAGE(0))quote_steps=0;
    // The host can report HIDDEN on focus, before any app launch.
    if(ev==EV_LAUNCHFOCUSEDAPP || ev==EV_EXIT || ev==PHONE_EV_GAME || ev==EV_UPDATE){
        departed=(ev==EV_LAUNCHFOCUSEDAPP || ev==EV_EXIT);
        focus_valid=0;
    }
    if(ev==PHONE_EV_HIDDEN && !departed && !camera_active() &&
       !restoring && !restore_confirm && eligible()){
        focus_valid=phone_live();
        back_to_selector=0;
    }
    if((ev==EV_MG_GARAGE_FOCUS || ev==EV_MG_QUOTE_ROW || ev==EV_MG_CAMERA_ROW || ev==EV_MG_IDLE_CANCEL) && splash_deadline && !cover_focused && phone_shown()==1){
        cover_focused=1;
        double now=phone_now();
        splash_deadline=now+COVER_MIN;
        publish_cover();
        phone_log("MG394 first focus ms=%d",(int)((now-opened_at)*1000));
    }
    if(ev==EV_MG_GARAGE_FOCUS && focus_valid)back_to_selector=1;
    if(ev==PHONE_EV_SHOWN)departed=0;
    if(ev==PHONE_EV_SHOWN || ev==PHONE_EV_HIDDEN || ev==EV_LAUNCHFOCUSEDAPP ||
       ev==EV_EXIT || ev==EV_MG148_BEGIN || ev==EV_MG_GARAGE_FOCUS)
        phone_log("MG394 ev=%d visible=%d restored=%d running=%d",ev,visible,restored,running);
    if(ev!=EV_RESTORE && restore_confirm){
        end_restore335();
        if(visible && phone_shown()==1)phone_text(TXT_R2,"Restore canceled");
    }
    if(ev==EV_MG_QUOTE_ROW){
        explain366("focus");
        if(!camera_active()){
            leave_album();
            if(phone_shown()==1 && eligible() && !splash_deadline){
                offer_quote();
                phone_log("MG394 focus quote page=%d",page);
            }
        }
        return;
    }
    if(album_event(ev))return;
    if(ev==PHONE_EV_GAME || ev==PHONE_EV_HIDDEN)end_splash();
    if(ev==PHONE_EV_SHOWN){
        // A confirmed move back to the selector stays in this visit.
        int local_return=back_to_selector && focus_valid && !departed &&
            auto_pending==AUTO_HIDDEN && !job.retryable && !quote_return;
        if(internal_row==1 && home_return && focus_valid && !departed &&
           !job.retryable && !quote_return){
            local_return=1;
            phone_log("MG394 internal row, keep card");
        }
        internal_row=0;
        if(!local_return){
#ifndef IDS_TEST
            forget390();
#endif
            forget351();start_splash();
        }
    }

    if(restoring && (ev==EV_RESTORE || ev==EV_NEXT || ev==EV_PREV ||
        ev==(PHONE_EV_LEFT|EV_NEXT) || ev==EV_MG148_BEGIN || ev==EV_UPDATE))return;
    if(ev==EV_RESTORE){
        if(!visible || running || restored || partial || locked || !tracking || page<0 ||
           selected.disagree || selected.parent_conflict ||
           resolve_selection()!=page || !supported(job.pid) || phone_shown()!=1 ||
           photo_busy || photo_pending || !personal_visible || preview_wait || preview_failed)return;
        int confirmed=restore_confirm && restore_revision==revision;
        // Only consume the photo confirmation. Keep the current vehicle and quote.
        end_restore335();
        if(!confirmed){
            restore_revision=revision;
            restore_confirm=1;
            phone_int(INT_ADVANCE,3);
            phone_log("MG394 restore confirmation pending");
            phone_text(TXT_R2,"X to confirm | Circle to cancel");
            return;
        }
        struct photo_key key={.item=selected.item};
        memcpy(key.id,selected.id,sizeof key.id);
        restore_catalog(&key);
        return;
    }
    if(ev==PHONE_EV_GAME)hide_photo();
    if(ev==EV_MG_IDLE_CANCEL)return;
    if(ev==EV_MG148_BEGIN && running)return;
    if(ev==EV_MG148_BEGIN && visible && restored && job.retryable &&
       !partial && !locked && job.base && phone_shown()==1){
        invalidate();
        refresh(0,0);
        return;
    }
    if(ev==(PHONE_EV_LEFT | EV_NEXT))ev=EV_PREV;
    if(ev==EV_MG148_END){
        invalidate();
        if(visible && !running)render();
        phone_text(TXT_STATUS,"Selection canceled");
        return;
    }
    if(ev==EV_MG148_BEGIN){
        if(!eligible() || !supported(job.pid)){invalidate();phone_text(TXT_STATUS,"Vehicle unavailable");return;}
        offer_quote();
        return;
    }
    if(ev==EV_MG_GARAGE_FOCUS){
        if(visible && !running && !restored && !restoring && phone_shown()==1){
            leave_album();
            offer_quote();
        }
        if(!visible && !running && !attempted && !armed && auto_search==1)
            phone_text(TXT_STATUS,"Opening garage");
        return;
    }
    if(ev==PHONE_EV_SHOWN && !visible){
        search_due=phone_now()+ENTRY_STABLE;
        if(!running && !attempted){
            auto_search=1;armed=0;
            if(!mg_paused() && supported(phone_game_pid()) && phone_syms_ready()){
                auto_search=2;app_event(EV_VERIFY);
                if(!running)return;
            }
        }
        const char *status="Opening garage";
        if(attempted && !running){
            staged_card=-1; // Existing error can be shown after the same minimum.
            if(job.retryable)status="Read paused - press Triangle";
            else if(job.touched && !job.completed)status="Read interrupted - restart GTA";
            else if(job.err==PHONE_NATIVE_TIMEOUT)status="Timed out - press Triangle";
            else status="Search paused - Refresh";
        }
        phone_text(TXT_STATUS,status);
        return;
    }
    if(ev==PHONE_EV_GAME || ev==PHONE_EV_SHOWN || ev==EV_UPDATE)invalidate();
    if(ev==PHONE_EV_GAME || ev==PHONE_EV_HIDDEN)auto_search=1;
    if(ev==PHONE_EV_GAME || ev==PHONE_EV_HIDDEN) {
        // The launch row sends HIDDEN before Cross. Retain the selected name.
        if(ev==PHONE_EV_GAME)blank();
        ++epoch;
        if(ev==PHONE_EV_GAME)attempted=used=locked=0;
        if(running) phone_job_cancel_owner(1);
        // Only a completed snapshot can survive hiding. Never reuse a cancelled request.
        if(ev==PHONE_EV_HIDDEN && visible && same_game(job.pid)){
            // The quote row emits HIDDEN before Cross while the card is still visible.
            // The outgoing frame stays on the vehicle until the next SHOWN.
            // A new delay starts only after the next genuine hidden-to-shown transition.
            auto_pending=(!running && !locked && !partial && job.base)?AUTO_HIDDEN:AUTO_IDLE;
            armed=0;
            restored=1;
            return;
        }
        auto_search=1;
        search_due=phone_now()+ENTRY_STABLE;
        clear("Waiting for garage");
        if(ev==PHONE_EV_GAME)publish_cover();
        return;
    }
    if(visible && ev==PHONE_EV_SHOWN && !running){
        if(!supported(job.pid)){end_splash();clear("Session changed");return;}
        int resume=home_return || quote_return || (back_to_selector && focus_valid);
        focus_valid=0;
        if(resume && auto_pending==AUTO_HIDDEN && !job.retryable){
            restored=0;
            if(home_return || eligible()){
                auto_pending=AUTO_IDLE;
                phone_log("MG394 resume quote=%d home=%d",quote_return,home_return);
                render();
                offer_quote();
                return;
            }
            restored=1;
        }
        if(auto_pending==AUTO_HIDDEN){
            auto_pending=AUTO_WAITING;auto_due=phone_now()+ENTRY_STABLE;
            return; // Do not load an old preview or publish actions before revalidation.
        }
        render();

        return;
    }
    if((ev==EV_NEXT || ev==EV_PREV) && !running && visible){
        invalidate();
        if(!supported(job.pid)){end_splash();clear("Session changed");return;}
        if((restored && (!job.retryable || locked || !job.base)) || partial || !total){phone_text(TXT_STATUS,restored?restore_status():"Waiting for new data");return;}
        int n=total;
        int next=(page<0 || page>=n)?(ev==EV_NEXT?0:n-1):(page+(ev==EV_NEXT?1:n-1))%n;
        tracking=1;
        warm_direction=ev==EV_NEXT?1:-1;
        pick(next);
        moving318=1;render();moving318=0;offer_quote();
        if(keep_camera361 && phone_shown()==1)camera_row313=1;
        phone_log("MG394 moved page=%d camera=%d",page,camera_row313);
        return;
    }
    if(!running && ev==EV_UPDATE){
        if(!visible){
            if(attempted && job.touched && !job.completed && !job.retryable){
                phone_text(TXT_STATUS,"Read interrupted - restart GTA");return;
            }
            attempted=armed=0;auto_search=1;search_due=0;
            phone_text(TXT_STATUS,phone_shown()==1?"Starting search":"Waiting for focus");
            return;
        }

        int compare=0;
#ifdef IDS_TEST
        compare=eligible() && phone_shown()==1 && !restoring && !photo_busy &&
                    !photo_pending && !mg_paused();
        compare=compare && getenv("MG293_COMPARE");
#endif
        refresh(0,compare); if(keep_camera361 && phone_shown()==1)camera_row313=1; return;
    }
    if(running || (ev!=EV_VERIFY && ev!=EV_READ_IDS)) return;
    int pid=phone_game_pid();
    if(!supported(pid)) {clear("Session not ready");return;}
    if(visible){
        if(job.pid!=pid){clear("Session changed");return;}
        render();return;
    }
    if(attempted){failure("Test complete");return;}
    if(ev==EV_READ_IDS && (armed!=pid || phone_now()>=until)) {failure("Initial check");return;}
    clear(ev==EV_VERIFY?"Checking...":"Waiting for GTA to load garage");
    // Only the UI thread can consume a finished lookup. Never carry IDs
    // through HIDDEN, a different process, a pause or a failed submission.
    if(ev==EV_READ_IDS && !early357 && job.found357 && job.early357 &&
       job.pid==pid && job.epoch==epoch && job.pause357==pause332 &&
       cover_focused && phone_shown()==1 && phone_live() && !mg_paused() &&
       !settling321 && phone_now()>=search_due){
        double overlap=search_due-job.started357;
        if(overlap<0)overlap=0;
        if(overlap>job.elapsed357)overlap=job.elapsed357;
        phone_log("MG394 overlap lookup_ms=%d overlap_ms=%d gap_ms=%d",
            (int)(job.elapsed357*1000),(int)(overlap*1000),
            (int)((phone_now()-job.started357-job.elapsed357)*1000));
        job.early357=0;
    }else{
        job=(struct request){.pid=pid,.epoch=epoch,.query=ev==EV_READ_IDS,
            .early357=early357,.pause357=pause332};
    }
    if(ev==EV_READ_IDS)attempted=1;
    running=1;
    int denied322=0;
#if defined(IDS_TEST) && defined(AUTO_SEARCH_TEST)
    extern int reject322;
    denied322=getenv("COLD322") && reject322==ev;
#endif
    if(denied322 || phone_job_for(1,worker,&job,done)<0){
        job.found357=0;
        running=attempted=armed=0;
        if(!cold_used322 && phone_shown()==1){
            cold_used322=1;
            cold_retry322=search_due=phone_now()+0.55;
            auto_search=1;
            phone_log("MG394 retry cold submission");
        }else{
            auto_search=0;
            failure("Queue busy - press Triangle");
        }
    }
}


#ifdef IDS_TEST
#include <assert.h>
// Standalone desktop run in a disposable directory. States are ordered as
// in the client (garage, impound, active), independent of inventory order.
void test_duplicate_vehicles(void){
    uint32_t sultan=0,tulip=0;
    for(unsigned i=0;i<sizeof items/sizeof items[0];i++){
        if(!strcmp(items[i].name,"Sultan"))sultan=items[i].key;
        if(!strcmp(items[i].name,"Tulip '72"))tulip=items[i].key;
    }
    assert(sultan && tulip && !photo_busy && !photo_pending);
    for(int same=0;same<2;same++){
        static struct request fixture;
        memset(&fixture,0,sizeof fixture);
        memset(&pending,0,sizeof pending);
        fixture.count=7;fixture.last_reads309=19;
        pending.count=pending.linked=5;pending.groups=1;pending.active=2;pending.children[0]=19;
        for(int i=0;i<5;i++){
            pending.index[i]=i;pending.position[i]=i+1;
            fixture.next[i]=(struct record){.id={101+i},.item=i==3&&!same?tulip:sultan,.rank={i+1,i+1,i+1}};
        }
        assert(!shared_positions(&fixture));
        pending.position[3]=3;fixture.next[3].rank[2]=3;
        fixture.truncated=1;assert(!shared_positions(&fixture));fixture.truncated=0;
        fixture.last_reads309=18;assert(!shared_positions(&fixture));fixture.last_reads309=19;
        assert(predict(&fixture) && pending.native_only && pending.size==5);
        for(int i=0;i<5;i++)assert(pending.order[i]==i);
        char data[256];
        format_positions(&fixture,data,sizeof data);
        assert(!strncmp(data,"[SG-POS-01]",11) && strstr(data,"manual_retrieve=1"));
        assert(strstr(data,"affected=2 pairs=1") && strstr(data,"shared_JP=1"));
        assert(strstr(data,same?"same_model_pairs=1":"same_model_pairs=0"));
        assert(!strstr(data,"Sultan") && !strstr(data,"Tulip"));
    }
    memset(&pending,0,sizeof pending);
    puts("PASS shared garage positions and aggregate diagnostics");
    assert(sunshine_name_key("Sultan")==sunshine_name_key("SULTAN"));
    assert(INT_CHOICE==0);
    // Hovering Retrieve on re-entry has no route, even with the observer alive.
    assert(!sunshine_quote_loading(0,0));
    assert(sunshine_quote_loading(0,1) && sunshine_quote_loading(159,0));
    assert(!sunshine_quote_loading(165,1));
    assert(sunshine_badge(3)==1 && sunshine_badge(545)==2);
    for(unsigned n=530;n<=545;n++)assert(sunshine_badge(n)==2);
    for(unsigned n=17;n<=528;n++)assert(!sunshine_badge(n));
    assert(!sunshine_badge(0) && !sunshine_badge(2081));
    total=3;
    for(int a=0;a<3;a++)for(int b=a;b<3;b++){
        memset(&summary,0,sizeof summary);
        summary.active=(a==2)+(b==2);
        summary.impounded=(a==1)+(b==1);
        summary.size=total-summary.active;
        list[0]=(struct record){.id={11},.item=tulip};
        list[1]=(struct record){.id={12},.item=sultan,.meta={[4]=a==2}};
        list[2]=(struct record){.id={13},.item=sultan,.meta={[4]=b==2}};
        for(int p=0;p<3;p++)summary.order[p]=p;
        pick(0);
        int garage=summary.size-summary.impounded;
        int offset=summary.impounded==2?2048:summary.impounded==1?-16:0;
        assert(eligible() && quote_choice()==garage*32+1+offset);
        for(int p=1;p<=2;p++){
            int group=p==1?a:b;
            pick(p);
            assert(eligible() && selected.id[0]==11u+p);
            assert(status_choice401()==(group==2?529:group==1?545:0));
            int manual=group==2?529:group==1?545:32;
            int expected=a==b?manual:group==2?1:group==1?2:b==1?50:66;
            assert(quote_choice()==expected);
            unsigned badge=group==2?1:group==1?2:0;
            assert(sunshine_badge(quote_choice())==badge);
            assert(sunshine_badge(status_choice401())==badge);
            summary.native_only=1;
            assert(quote_choice()==manual);
            assert(sunshine_badge(quote_choice())==badge);
            summary.native_only=0;
            if(group==1){
                summary.impound_manual=1;
                assert(quote_choice()==545);
                summary.impound_manual=0;
            }
        }
        if(!b){
            summary.order[1]=2;summary.order[2]=1;
            assert(!eligible() && resolve_selection()==1);
            page=resolve_selection();
            assert(eligible() && quote_choice()==32 && selected.id[0]==13);
            list[2].id[0]=14;
            assert(!eligible() && resolve_selection()==-1);
        }
    }
    puts("PASS paired Sultans in six state combinations, manual fallback, reorder and removal");
    // Both active. Swap the inventory rows without changing either identity.
    pick(2);
    struct record tmp=list[1];list[1]=list[2];list[2]=tmp;
    assert(!eligible() && resolve_selection()==1);
    page=resolve_selection();
    assert(eligible() && quote_choice()==MANUAL_ACTIVE && selected.id[0]==13);
#ifdef SUNSHINE_TWINS
    trace_twins();
#endif
    // Store just the selected copy and ensure the other remains active.
    list[1].meta[4]=0;summary.size=2;summary.active=1;
    pick(resolve_selection());
    assert(eligible() && selected.id[0]==13 && quote_choice()==66);
    pick(2);
    assert(eligible() && selected.id[0]==12 && quote_choice()==1);
#ifdef SUNSHINE_TWINS
    trace_twins();
#endif
    puts("PASS swapped active twins and one moved to garage by GUID");
#ifdef SUNSHINE_TWINS
    // Verify that a mixed pair still takes the existing name-verified path.
    struct record stored=list[1];
    list[1].item=list[0].item;list[1].meta[4]=1;
    summary.size=1;summary.active=2;
    trace_twins();
    for(int p=1;p<=2;p++){
        pick(p);
        assert(eligible() && quote_choice()==3);
    }
    list[1]=stored;summary.size=2;summary.active=1;
    puts("PASS distinct active names with one matching garage copy");
#endif
    static struct vehicle_copy f;
    char paths[2][256];
    struct photo_key keys[2];
    for(int n=0;n<3;n++){
        int i=n%2;
        pick(i+1);
        target_car.item=selected.item;
        memcpy(target_car.id,selected.id,sizeof target_car.id);
        keys[i]=target_car;
        assert(archive_path(paths[i],sizeof paths[i]));
        memcpy(f.magic,"GF67",4);
        f.car=target_car;f.id=n+1;f.original[0]=n+1;
        digest(&f,f.digest);
        FILE *out=fopen(paths[i],"wb");
        assert(out && fwrite(&f,1,archive_bytes(&f),out)==archive_bytes(&f) && !fclose(out));
    }
    assert(strcmp(paths[0],paths[1]) && !archive_read(paths[0],&saved,&keys[1]));
    assert(archive_read(paths[0],&saved,&keys[0]) && saved.original[0]==3);
    memcpy(restore_digest,saved.digest,sizeof restore_digest);
    photo_pid=job.pid;
    assert(restore_file(NULL) && !archive_read(paths[0],&saved,&keys[0]));
    assert(archive_read(paths[1],&saved,&keys[1]) && saved.original[0]==2);
    puts("PASS per-GUID photo files, replacement, cross-read rejection and isolated restore");
}
void probe_cached_car(unsigned car){
    if(!car){
        hide_photo();
        for(unsigned i=0;i<4;i++){
            cache[i].car=(struct photo_key){.item=88,.id={i+1}};
            memset(cache[i].thumb,i+1,THUMB_BYTES);
            memset(cache[i].pixels,i+1,sizeof cache[i].pixels);
            memset(cache[i].digest,0,sizeof cache[i].digest);
        }
        cached=cursor=4;return;
    }
    moving318=1;select_photo(&cache[car-1].car);moving318=0;
}
void test_neighbors(int phase){
    static struct photo_key keys[3];
    if(phase<0){tracking=0;return;}
    if(phase==0){
        hide_photo();
        assert(!warm_busy);tracking=0;
        keys[0]=(struct photo_key){.item=88,.id={101}};
        keys[1]=(struct photo_key){.item=88,.id={102}};
        keys[2]=(struct photo_key){.item=88,.id={103}};
        static struct vehicle_copy f;
        memcpy(f.magic,"GF66",4);f.id=321;f.car=keys[1];
        for(unsigned i=0;i<BYTES;i+=16)f.pixels[i]=64;
        digest(&f,f.digest);
        char path[256];assert(photo_path(path,sizeof path,&keys[1]));
        FILE *out=fopen(path,"wb");assert(out && fwrite(&f,1,FILE_BYTES,out)==FILE_BYTES && !fclose(out));
        warm_neighbors(keys,3);assert(warm_busy && !photo_busy);
        select_photo(&keys[1]);assert(reading314 && photo_pending && !photo_busy);
    }else if(phase==1){
        assert(cached==1 && !photo_pending && !warm_busy && !reading314 && pair_displayed);
        warm_neighbors(keys,3);warm_neighbors(keys,3);
        assert(warm_busy);
    }else if(phase==2){
        assert(!warm_busy && absent_count==1 && pair_displayed);
        assert(!memcmp(&absent[0],&keys[2],sizeof keys[2]));
        hide_photo();warm_neighbors(keys,3);assert(warm_busy);
        reset_cache();
    }else{
        assert(!warm_busy && !cached && !absent_count);
    }
}
void fixture200(int mode){
    assert(!photo_busy && !photo_pending && selected.item==0x8c1c772fu);
    struct vehicle_copy f={.magic={'G','F','6','6'},.id=123};
    memcpy(f.car.id,selected.id,sizeof f.car.id);
    f.car.item=selected.item;
    target_car=f.car;
    char path[256];
    assert(archive_path(path,sizeof path));
    if(mode==1) f.car.id[3]^=1;
    for(unsigned i=0;i<BYTES;i+=16) f.pixels[i]=64;
    digest(&f,f.digest);
    if(mode==2) f.digest[0]^=1;
    FILE *stream=fopen(path,"wb");
    assert(stream && fwrite(&f,1,FILE_BYTES,stream)==FILE_BYTES && !fclose(stream));
    hide_photo();
    card_photo();
}
#endif

#if defined(IDS_TEST) && defined(AUTO_SEARCH_TEST)
void fixture290_cancel_lookup(void){
    // Model HIDDEN after the first read-only lookup, before the next filter.
    job=(struct request){.pid=job.pid,.previous=job.base,.epoch=epoch,.query=1};
    running=locked=1;
    app_event(PHONE_EV_HIDDEN);
    app_event(PHONE_EV_SHOWN);
    done(&job,PHONE_JOB_DONE,&job);
}
#endif

#if defined(IDS_TEST) && defined(AUTO_SEARCH_TEST)
// A desktop-only comparison. Never substitute the result in live UI or SDK calls.
static int indexed_model(int check_unique,int *queries){
    *queries=0;
    unsigned order[64],pos[64],size=0;
    for(unsigned b=8;b<=9;b++)
        for(int k=0;k<job.count;k++)
            if(!job.next[k].meta[4] && job.next[k].mask==(1u<<b)){
                pos[size]=b-8;order[size++]=k;
            }
    for(int k=0;k<job.count;k++){
        const struct record *v=&job.next[k];
        if(v->disagree || v->parent_conflict)return 0;
        if(v->meta[4] || (v->mask&(3u<<8)))continue;
        const uint32_t *target=v->meta;
        const struct link_row *hit=NULL;
        for(int g=0;g<3;g++){
            hit=NULL;
            (*queries)++;
            for(unsigned j=0;j<job.rows[g+5].count;j++){
                if(memcmp(target,chain[g][j].id,16))continue;
                if(hit)return 0;
                hit=&chain[g][j];
                if(!check_unique)break;
            }
            if(!hit)return 0;
            target=hit->parent;
        }
        // Keep the validated child order from the reference scan.
        int n=0;
        while(n<summary.count && summary.index[n]!=k)n++;
        if(n==summary.count || !summary.position[n] ||
           memcmp(target,summary.root[0],16) || hit->item!=summary.item[n] ||
           v->rank[2]<=0 || memcmp(hit->id,chain[2][v->rank[2]-1].id,16))return 0;
        pos[size]=summary.position[n]+2;order[size++]=k;
    }
    if(size!=(unsigned)summary.size)return 0;
    for(unsigned i=0;i<size;i++){
        unsigned rank=0;
        for(unsigned j=0;j<size;j++){
            if(j!=i && pos[j]==pos[i])return 0;
            rank+=pos[j]<pos[i];
        }
        if(summary.order[rank]!=(int)order[i])return 0;
    }
    return 1;
}
void compare292(int calls){
    int q=0;
    assert(indexed_model(1,&q) && q==summary.count*3);
    int cost=6+job.rows[5].count+job.rows[6].count+job.rows[7].count;
    printf("PASS 292 order=%d full=%d structural=%d targeted=%d modeled=%d\n",
           summary.size,calls,cost,q,calls-cost+q);
    // A single-result API can hide a duplicate with conflicting data.
    unsigned n=job.rows[5].count;
    assert(n<48);
    int k=summary.index[0],index=job.next[k].rank[0]-1;
    assert(index>=0);
    chain[0][n]=chain[0][index];chain[0][n].parent[1]^=1;
    job.rows[5].count++;
    assert(!indexed_model(1,&q) && indexed_model(0,&q));
    job.rows[5].count--;
    chain[0][index].id[0]^=1;
    assert(!indexed_model(1,&q));
    chain[0][index].id[0]^=1;
    puts("PASS 292 missing parent rejected, first-hit lookup misses conflicting duplicate");
}
#endif

#if defined(IDS_TEST) && defined(AUTO_SEARCH_TEST)
void limits293(void){
    static struct request r;
    assert(eligible());
    int size=summary.size;
    summary.size=16;
    assert(eligible());
    summary.size=17;
    assert(!eligible());
    summary.size=size;
    for(int count=8;count<=9;count++){
        memset(&r,0,sizeof r);
        r.rows[0].count=count;
        for(int i=0;i<8;i++){r.rows[0].records[i].id[0]=i+1;r.rows[0].records[i].meta[4]=1;}
        finish_list(&r);
        assert(r.count==8 && r.truncated==(count==9));
    }
    for(int count=48;count<=49;count++){
        memset(&r,0,sizeof r);
        r.rows[5].count=count;
        finish_list(&r);
        assert(r.truncated==(count==49));
    }
    puts("PASS 293 per-source 8/9, structural 48/49 and quote guard 16/17");
}
#endif
