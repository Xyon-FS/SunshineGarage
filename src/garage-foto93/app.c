#include <stdio.h>
#include <string.h>
#include "phone.h"
#include "proto.h"
#include "app_gen.h"
#include "sha256.h"
#include "photo_profile.h"

#ifdef PHOTO_TEST
extern uint64_t fake_sym(const char *);
#define phone_sym fake_sym
#define phone_syms_ready() 1
#endif

static uint32_t album[32];
static unsigned count;
static void choose(unsigned i);
static unsigned index_photo;
enum phase { IDLE,VERIFY,READY,LOAD,OBSERVE,DISPLAY,RELEASE,CONFIRM,BROWSE,SWITCHING,AUTOLOAD,RECLAIM,POLL_DROP,STOP };
static enum phase state;
static int running,epoch,pid,used,reclaim_requested;
static unsigned attempts,pending;
// Only read-only status polling uses this schedule. Keep the original total
// waiting budget and never repeat the operation that initiated the check.
#ifdef GARAGE_FAST_POLL
static const double initial_delays[]={0.08,0.15,0.27,0.50};
#else
static const double initial_delays[]={1.0};
#endif
enum { INITIAL_POLLS=sizeof initial_delays/sizeof initial_delays[0] };
static double next_check(void){
    return phone_now()+(attempts<INITIAL_POLLS?initial_delays[attempts]:1.0);
}
static int poll_limit(unsigned seconds){
    return ++attempts>=seconds+INITIAL_POLLS-1;
}
static double next;
static uint32_t selected;
static struct sample {
    enum phase op;
    int pid,epoch,active;
    uint32_t flags,photo,first,codes[32];
    unsigned size,known,other_flags,waiting,baseline_pair;
    uint32_t absent;
    uint32_t previous[32];
    double expires;
    const char *error;
} job;
struct row {uint32_t code,flags,status;};
_Static_assert(sizeof(struct row)==12,"stride");
#ifndef GARAGE_MEDIA_ALLOWED
#define GARAGE_MEDIA_ALLOWED() (phone_shown()==1)
#define GARAGE_MEDIA_FLAGS() PHONE_NATIVE_WAIT(2)
#endif
static int valid(void){
    return job.pid>0 && phone_game_pid()==job.pid && phone_game_supported()==1 &&
           GARAGE_MEDIA_ALLOWED() && phone_now()<=job.expires && !phone_job_cancelled();
}
#define PROBE(x) {x##_ADDR,x##_N,x##_SHA}
static const char *check(void){
    if(!(phone_host_caps()&PH_CAP_NATIVE)||!phone_syms_ready()||
       phone_sym("PLAYER_PED_ID")!=REF_PLAYER_PED_ID ||
       phone_sym("PLAYER_CHARACTER_KEY")!=REF_PLAYER_CHARACTER_KEY)return "SDK mismatch";
    static const struct {uint64_t at;unsigned n;const char *sha;} probes[]={
        PROBE(DROP_ONE),PROBE(DROP_STATE),PROBE(FIRST),PROBE(LOAD),PROBE(STATUS),PROBE(RELEASE),PROBE(FILTER),PROBE(INDEX),PROBE(FORMAT),PROBE(START),PROBE(END)
    };
    for(unsigned i=0;i<sizeof probes/sizeof probes[0];i++){
        unsigned char bytes[400];
        if(!valid())return "Canceled";
        if(probes[i].n>sizeof bytes || phone_game_read(probes[i].at,bytes,probes[i].n)!=PHONE_GAME_OK)
            return "Unreadable signature";
        struct sha256 sha;
        char hex[65];
        sha256_init(&sha);
        sha256_update(&sha,bytes,probes[i].n);
        sha256_hex(&sha,hex);
        if(strcmp(hex,probes[i].sha))return "Signature mismatch";
    }
    return NULL;
}
static int snapshot(struct sample *s){
    struct row rows[32],again[32];
    struct entry {uint32_t code,flags;} entries[128],copy[128];
    uint32_t n=0,m=0;
    uint8_t profile=0,last=0;
    #define GET(a,b,size) (valid() && phone_game_read((a),(b),(size))==PHONE_GAME_OK)
    if(!GET(NROWS,&n,4) || n<2 || n>128){return -1;}
    unsigned bytes=n*sizeof *entries;
    if(!GET(PROFILE,&profile,1) || !GET(ROWS,entries,bytes) ||
       !GET(TABLE,rows,sizeof rows) || !GET(TABLE,again,sizeof again) ||
       !GET(ROWS,copy,bytes) || !GET(PROFILE,&last,1) || !GET(NROWS,&m,4) ||
       n!=m || profile!=last || memcmp(rows,again,sizeof rows) || memcmp(entries,copy,bytes)){
        return -1;
    }
    #undef GET
    unsigned found=0;
    uint32_t mask=((profile-1u)|0xffffffefu)&0xfffff7ffu;
    for(unsigned i=0;i<n;i++){
        if(entries[i].code==s->photo && (entries[i].flags|mask)==UINT32_MAX){
            if(++found>1)return -1;
            s->flags=entries[i].flags;
        }
    }
    if(!found || !(s->flags&0x800))return -1;
    // The first code must identify exactly two groups with identical ordered entries.
    uint32_t other=0;
    unsigned hits=0, pos=0, paired=0;
    for(unsigned i=0;i<n;i++){
        if(s->absent && entries[i].code==s->absent)return -1;
        if(entries[i].code==s->first){
            hits++;
            if(entries[i].flags!=s->flags){other=entries[i].flags;paired++;}
        }
    }
    if(hits!=2 || paired!=1)return -1;
    for(unsigned i=0;i<n;i++){
        if(entries[i].flags!=s->flags)continue;
        uint32_t c=entries[i].code;
        if(!c || c==UINT32_MAX || pos>=32)return -1;
        for(unsigned j=0;j<pos;j++)if(s->codes[j]==c)return -1;
        s->codes[pos++]=c;
    }
    if(!pos || s->codes[0]!=s->first)return -1;
    unsigned match=0;
    for(unsigned i=0;i<n;i++){
        if(entries[i].flags==other && (match>=pos || entries[i].code!=s->codes[match++]))return -1;
    }
    if(match!=pos || (s->known && (s->known!=pos || memcmp(s->previous,s->codes,pos*sizeof *album))))return -1;
    s->other_flags=other;
    s->size=pos;
    int active=0;
    for(unsigned i=0;i<32;i++){
        if(rows[i].code!=s->photo)continue;
        if(active || rows[i].flags!=s->flags)return -1;
        active=rows[i].status==3?1:2;
    }
    return active;
}
#include "garage.h"
#include "trace.h"
#include "import.h"
static int call(uint64_t addr,uint64_t *value){
    uint64_t args[]={job.photo,1},out[3]={0};
    if(!valid() || phone_native(addr,args,addr==FIRST_ADDR?0:2,out,GARAGE_MEDIA_FLAGS())!=PHONE_NATIVE_OK)return 0;
    *value=out[0];return valid();
}
#include "recovery.h"
static const char *execute(struct sample *s){
    const char *err=check();
    if(err)return err;
    if(s->op==RECLAIM || s->op==POLL_DROP)return recover_slot(s);
    uint64_t v=0;
    if(s->op==VERIFY || s->op==LOAD || s->op==RELEASE){
        if(!call(FIRST_ADDR,&v))return "First photo error";
        if(!v || v>=UINT32_MAX)return "First photo missing";
        if(!s->first)s->first=s->photo=(uint32_t)v;
        if(v!=s->first)return "First photo mismatch";
    }
    s->active=snapshot(s);
    if(s->active<0 || (s->op!=VERIFY && s->flags!=selected))return "Unstable data";
    if(s->op==OBSERVE || s->op==CONFIRM)return NULL;
    if(s->op!=RELEASE && s->active)return "Photo already exists";
    if(s->op==RELEASE && s->active!=1)return "Release paused";
    if(!call(STATUS_ADDR,&v))return "State unavailable";
    if(v!=(s->op==RELEASE?0u:2u))return "Unexpected state";
    if(s->op==VERIFY)return NULL;
    uint32_t before=s->flags;
    if(snapshot(s)!=s->active || before!=s->flags)return "Data changed";
    if(s->op==LOAD){
        if(!call(LOAD_ADDR,&v))return "Load uncertain - stopped";
        if(v!=1)return "Load unconfirmed";
    }else if(s->op==RELEASE){
        if(!call(RELEASE_ADDR,&v))return "Release uncertain";
        if(v!=1)return "Release unconfirmed";
    }else return "Unexpected stage";
    return NULL;
}
static void *worker(void *arg){
    struct sample *s=arg;
    s->error=execute(s);
    return s;
}
static unsigned original_pair;
static int shot_hint;
static void clear_preview(void){
    if(shot_hint)phone_text(TXT_RESULT,"Local copy");
    shot_hint=0;

    phone_text(TXT_RESOURCE,"-");
}
// Single-use handoff across the phone app boundary. No background polling.
enum shot_phase { NONE69, BASELINE69, ARMED69, AWAY69, RETURN69 };
static struct {
    enum shot_phase phase;
    int session;
    struct record vehicle;
    uint32_t ids[32],flags;
    unsigned n;
    double expires;
} shot;
static int same_vehicle(void){
    return garage.size && vehicle_index<garage.size && shot.session==garage_pid &&
        shot.session==phone_game_pid() && phone_game_supported()==1 &&
        !memcmp(&shot.vehicle,&garage.slots[vehicle_index].car,sizeof shot.vehicle);
}
static const char *check_new_photo(const struct sample *s){
    if(!same_vehicle())return "Vehicle changed";
    if(phone_now()>shot.expires)return "Photo expired";
    if(s->flags!=shot.flags)return "Album mismatch";
    if(s->size==shot.n && !memcmp(s->codes,shot.ids,shot.n*sizeof(uint32_t)))return "No new photo";
    if(s->size!=shot.n+1 || memcmp(s->codes+1,shot.ids,shot.n*sizeof(uint32_t)))
        return "Album changed";
    for(unsigned i=0;i<shot.n;i++)if(shot.ids[i]==s->codes[0])return "Photo already exists";
    return NULL;
}
static void finish(const char *msg){
    reclaim_requested=0;checking_return=0;matched_id=0;
    shot.phase=NONE69;
    state=STOP;
    clear_preview();
    phone_text(TXT_STATUS,msg);
}
static void done(void *result,int status,void *arg){
    struct sample *s=arg;
    running=0;
    if(epoch!=s->epoch)return;
    if(!result || status!=PHONE_JOB_DONE || !GARAGE_MEDIA_ALLOWED() ||
       pid!=phone_game_pid() || phone_game_supported()!=1){finish("Interrupted - stopped");return;}
    if(s->error){finish(s->error);return;}
    switch(s->op){
    case VERIFY:
        if(checking_return==2){
            checking_return=0;state=IDLE;
            char label[48];
            snprintf(label,sizeof label,"Album %u photos - %08X",s->size,s->first);
            phone_text(TXT_DETAIL,label);
            phone_text(TXT_STATUS,"Album read");
            start_copy(4);
            return;
        }
        if(checking_return){
            checking_return=0;
            int ok=return_matches(s);
            int removed=matched_id && matched_count>=2 && matched_album[0]==matched_id &&
                s->flags==matched_flags && s->size+1==matched_count &&
                !memcmp(s->codes,matched_album+1,s->size*sizeof(uint32_t));
            if(removed){
                char msg[48];
                snprintf(msg,sizeof msg,"%s - %u > %u",route,matched_count,s->size);
                phone_text(TXT_DETAIL,msg);
                phone_text(TXT_STATUS,"Only first photo removed");
                state=IDLE;
                start_copy(3);
                return;
            }
            matched_id=0;state=IDLE;
            char label[48];
            snprintf(label,sizeof label,"First photo %08X",s->first);
            phone_text(TXT_DETAIL,label);
            phone_text(TXT_STATUS,ok?"Album unchanged":"Album changed");
            phone_text(TXT_RESULT,route);
            return;
        }
        if(shot.phase==BASELINE69){
            if(!same_vehicle()){finish("Vehicle changed");return;}
            if(s->size>=32){finish("Album full");return;}
            original_pair=s->other_flags;shot.n=s->size;
            shot.flags=s->flags;
            memcpy(shot.ids,s->codes,shot.n*sizeof(uint32_t));
            shot.expires=phone_now()+300;
            shot.phase=ARMED69;
            state=IDLE;
            phone_text(TXT_STATUS,"Open Camera");
            phone_text(TXT_DETAIL,"Take one photo only");
            phone_text(TXT_RESULT,"Reopen Garage within 5 min");
            return;
        }
        if(shot.phase==RETURN69){
            const char *err=check_new_photo(s);
            shot.phase=NONE69;
            phone_text(TXT_RESULT,"Local copy");
            if(err){finish(err);return;}
            used=1;
            shot_hint=1;phone_text(TXT_RESULT,"Choose how to save");
        }
        if(!count){
            count=s->size;
            memcpy(album,s->codes,count*sizeof *album);
            choose(0);
        }
        selected=s->flags;state=READY;next=phone_now()+30;
        if(used){
            state=AUTOLOAD;
            next=phone_now();
            phone_text(TXT_STATUS,"Photo verified");
        }else phone_text(TXT_STATUS,"Photo ready (30 s)");
        break;
    case LOAD:
        state=OBSERVE;attempts=0;next=next_check();
        phone_text(TXT_STATUS,"Request accepted");break;
    case OBSERVE:
        if(s->active==1){
            char name[40];
            gallery_label(name,s->photo);
            state=DISPLAY;
            phone_text(TXT_RESOURCE,name);

            phone_text(TXT_STATUS,"Record active (10 s)");

            next=phone_now()+10;
        }else if(poll_limit(5))finish("Load uncertain - stopped");
        else next=next_check();
        break;
    case RELEASE:
        state=CONFIRM;attempts=0;next=next_check();
        phone_text(TXT_STATUS,"Checking release");break;
    case CONFIRM:
        if(!s->active){
            state=pending?SWITCHING:BROWSE;
            next=phone_now();
            phone_text(TXT_STATUS,"Record released");
            if(reclaim_requested && verified_shot && matched_id && same_vehicle() &&
               !pending && !index_photo && matched_id==s->photo && !check_new_photo(s)){
                state=RECLAIM;phone_text(TXT_STATUS,"Check before deleting");
            }
            else if(reclaim_requested)phone_text(TXT_STATUS,"Removal skipped");
            reclaim_requested=0;
        }
        else if(poll_limit(5))finish("Release uncertain");
        else next=next_check();
        break;
    case RECLAIM:
        state=POLL_DROP;attempts=0;next=next_check();
        phone_text(TXT_STATUS,"Checking removal");break;
    case POLL_DROP:
        if(s->waiting){
            if(poll_limit(8))finish("Result uncertain - stopped");
            else next=next_check();
        }else{
            char msg[48];
            snprintf(msg,sizeof msg,"Only photo removed %u > %u",count,s->size);
            phone_text(TXT_STATUS,msg);phone_text(TXT_DETAIL,"Album restored");
            state=IDLE;used=0;count=0;index_photo=0;
            start_copy(3);
        }
        break;
    default:finish("Unexpected stage");
    }
}
static void launch(enum phase op){
    state=op;
    job=(struct sample){.op=op,.first=count?album[0]:0,.photo=count?album[index_photo]:0,.pid=pid,.epoch=epoch,.expires=phone_now()+7};
    if(op==RECLAIM || op==POLL_DROP){
        job.baseline_pair=original_pair;
        if(op==RECLAIM && job.expires>shot.expires)job.expires=shot.expires;
    }
    job.known=count;
    memcpy(job.previous,album,count*sizeof *album);
    running=1;
    if(phone_job_for(1,worker,&job,done)<0){running=0;finish("Queue busy");}
}
static void choose(unsigned i){
    char label[48];
    index_photo=i%count;
    snprintf(label,sizeof label,"Photo %u/%u - %08X",index_photo+1,count,album[index_photo]);
    phone_text(TXT_DETAIL,label);
    phone_text(TXT_STATUS,"Confirm selection");
    state=IDLE;
}
static struct garage inventory_result;
static int inventory_epoch,inventory_pid;
static const char *inventory_error;
static void *load_garage(void *unused){
    inventory_result=(struct garage){0};
    inventory_error=inventory(&inventory_result,inventory_pid);
    return &inventory_result;
}
static void garage_done(void *result,int status,void *arg){
    running=0;
    if(epoch!=inventory_epoch || phone_shown()!=1)return;
    if(!result || status!=PHONE_JOB_DONE || phone_game_pid()!=inventory_pid ||
       phone_game_supported()!=1){phone_text(TXT_STATUS,"Garage interrupted");return;}
    if(inventory_error){phone_text(TXT_STATUS,inventory_error);return;}
    phone_text(TXT_RESULT,"Local copy");
    garage=inventory_result;
    garage_pid=inventory_pid;
    vehicle_index=0;
    show_vehicle();
    phone_text(TXT_STATUS,"Garage ready");
}
static void request_garage(void){
    if(garage.size){show_vehicle();phone_text(TXT_STATUS,"Garage ready");return;}
    inventory_pid=phone_game_pid();inventory_epoch=epoch;
    if(inventory_pid<=0 || phone_game_supported()!=1 || !(phone_host_caps()&PH_CAP_NATIVE)
       || !phone_syms_ready() || phone_sym("PLAYER_PED_ID")!=REF_PLAYER_PED_ID ||
       phone_sym("PLAYER_CHARACTER_KEY")!=REF_PLAYER_CHARACTER_KEY){
        phone_text(TXT_STATUS,"Game not ready");return;
    }
    running=1;
    phone_text(TXT_STATUS,"Loading garage...");
    if(phone_job_for(1,load_garage,NULL,garage_done)<0){
        running=0;phone_text(TXT_STATUS,"Queue busy");
    }
}
void app_init(void){
    reclaim_requested=0;
    show_vehicle();
    state=IDLE;clear_preview();phone_text(TXT_RESULT,"Local copy");
    count=index_photo=pending=0;
    phone_text(TXT_STATUS,garage.size?"Garage ready":"Load garage");
    phone_text(TXT_DETAIL,"Album active");
}
void app_tick(double dt){
    (void)dt;
    if(tracing){
        double elapsed=phone_now()-started;
        if(elapsed>=60 || elapsed<0 || phone_game_pid()!=garage_pid){
            release_flag();matched_id=0;phone_text(TXT_STATUS,"Test expired");
        }else if(!away && elapsed>=3)phone_text(TXT_STATUS,"Open Gallery");
        return;
    }
    if(shot.phase==ARMED69 && phone_now()>shot.expires){
        shot.phase=NONE69;app_init();phone_text(TXT_STATUS,"Photo expired");
    }
    if(local_busy || running || state==IDLE || state==STOP)return;
    if(phone_game_pid()!=pid || !GARAGE_MEDIA_ALLOWED() || phone_game_supported()!=1){finish("Session changed");return;}
    if(state==BROWSE || phone_now()<next)return;
    if(state==RECLAIM || state==POLL_DROP){launch(state);return;}
    if(state==SWITCHING){
        choose(index_photo+pending);
        pending=0;
        phone_text(TXT_STATUS,"Checking...");
        launch(VERIFY);
        return;
    }
    if(state==AUTOLOAD){
        phone_text(TXT_STATUS,"Requesting...");
        launch(LOAD);
        return;
    }
    if(state==READY)finish("Check expired");
    else if(state==DISPLAY){clear_preview();phone_text(TXT_STATUS,"Releasing...");
        launch(RELEASE);}
    else if(state==OBSERVE || state==CONFIRM)launch(state);
}
void app_event(int ev){
    if(ev==PHONE_EV_GAME){release_flag();checking_return=0;matched_id=0;}
    if(tracing){
        if(ev==PHONE_EV_HIDDEN){away=1;return;}
        if(ev==EV_TRACE){release_flag();matched_id=0;phone_text(TXT_STATUS,"Canceled");return;}
        if(ev!=PHONE_EV_SHOWN || !away)return;
        release_flag();
        struct capture c={0};
        const char *err=read_window(&c);
        if(cleanup_error || phone_now()-started>=60 || phone_game_pid()!=garage_pid || phone_game_supported()!=1){
            matched_id=0;phone_text(TXT_STATUS,cleanup_error?"Check log_events":"Session expired");return;
        }
        // A missing UI event must not suppress the independent album audit.
        route=err?err:(c.confirmed?"Confirm":"Cancel");
        used=0;app_init();checking_return=1;pid=garage_pid;
        phone_text(TXT_STATUS,"Rechecking album");launch(VERIFY);return;
    }
#ifndef PHOTO_TEST
    if(ev==EV_TRACE || ev==EV_VERIFY || ev==EV_LOAD || ev==EV_MATCH || ev==EV_PREV || ev==EV_NEXT || ev==EV_READ)return;
#endif
    if(ev==PHONE_EV_HIDDEN){matched_id=0;checking_return=0;}
    if(ev==PHONE_EV_GAME || ev==PHONE_EV_HIDDEN){
        ++epoch;
        if(ev==PHONE_EV_GAME)shot.phase=NONE69;
        else if(shot.phase==ARMED69)shot.phase=AWAY69;
        else if(shot.phase!=AWAY69)shot.phase=NONE69;
        if(ev==PHONE_EV_GAME){garage=(struct garage){0};vehicle_index=0;garage_pid=0;}
        if(local_busy)phone_job_cancel_owner(2);
        phone_picture(PIC_ARCHIVE,NULL,0);
        if(running)phone_job_cancel_owner(1);
        if(state==BROWSE)used=0;
        if(used && state!=STOP)finish("Interrupted - stopped");
        if(!used)app_init();
        return;
    }
    if(running || local_busy || phone_shown()!=1)return;
    if(garage.size && garage_pid!=phone_game_pid()){finish("Session changed");return;}
    if(ev==EV_AUDIT && shot.phase==NONE69){
        if(!garage.size){phone_text(TXT_STATUS,"Load the garage first");return;}
        if(state!=IDLE && state!=BROWSE && state!=READY){
            phone_text(TXT_STATUS,"Wait for release");return;
        }
        used=0;matched_id=0;app_init();pid=garage_pid;
        phone_picture(PIC_ARCHIVE,NULL,0);
        checking_return=2;
        phone_text(TXT_STATUS,"Checking album");
        launch(VERIFY);return;
    }
    if(ev==EV_TRACE){
        if(count==1){phone_text(TXT_STATUS,"At least 2 photos required");return;}
        if(state!=BROWSE || !matched_id || !count || matched_id!=album[0] ||
           !garage.size || memcmp(&target_car,&garage.slots[vehicle_index].car,sizeof target_car)){
            phone_text(TXT_STATUS,state==DISPLAY?"Wait for release":"Compare the photo first");
            return;
        }
        begin_trace();return;
    }
    if(ev==EV_CAR || ev==EV_GARAGE || ev==EV_LOAD || ev==EV_VERIFY)matched_id=0;
    if(shot.phase==AWAY69){
        if(ev!=PHONE_EV_SHOWN)return;
        if(!same_vehicle() || phone_now()>shot.expires){
            finish("Photo expired");return;
        }
        shot.phase=RETURN69;
        pid=shot.session;
        phone_text(TXT_STATUS,"Looking for new photo");
        launch(VERIFY);
        return;
    }
    if(shot.phase==ARMED69){
        if(ev==EV_SHOT){
            shot.phase=NONE69;app_init();phone_text(TXT_STATUS,"Photo canceled");
        }
        return;
    }
    if(ev==EV_SHOT){
        if(!garage.size){phone_text(TXT_STATUS,"Load the garage first");return;}
        if(state!=IDLE && state!=READY && state!=BROWSE && !(state==STOP && !used)){
            phone_text(TXT_STATUS,"Wait for release");return;
        }
        if(!(phone_host_caps()&PH_CAP_SHOWN)){phone_text(TXT_STATUS,"Return unsupported");return;}
        used=0;app_init();phone_picture(PIC_ARCHIVE,NULL,0);
        pid=garage_pid;
        shot.phase=BASELINE69;
        shot.session=pid;
        shot.vehicle=garage.slots[vehicle_index].car;
        phone_text(TXT_STATUS,"Checking album");
        launch(VERIFY);
        return;
    }
    if(ev==EV_GARAGE){
        if(state==IDLE || state==STOP || state==BROWSE)request_garage();
        else phone_text(TXT_STATUS,"Wait for release");
        return;
    }
    if((ev==EV_MATCH || ev==EV_ARCHIVE || ev==EV_COPY || ev==EV_READ || ev==EV_CAR) && !garage.size){
        phone_text(TXT_RESULT,"Load the garage first");return;
    }
    if(ev==EV_CAR){
        if(state==IDLE || state==STOP || state==BROWSE || state==READY){
            vehicle_index=(vehicle_index+1)%garage.size;
            if(state==IDLE){phone_text(TXT_STATUS,"Garage ready");phone_text(TXT_DETAIL,"Album active");}
            phone_picture(PIC_ARCHIVE,NULL,0);
            phone_text(TXT_RESULT,"Local copy");
            show_vehicle();
        }else phone_text(TXT_STATUS,"Wait for release");
        return;
    }
    if(ev==EV_MATCH){
        if(state==DISPLAY && !pending && phone_now()<next && count && !index_photo){
            shot_hint=0;start_copy(2);
        }else phone_text(TXT_RESULT,"Open the first photo");
        return;
    }
    if(ev==EV_COPY || ev==EV_ARCHIVE){
        if(state==DISPLAY && !pending && phone_now()<next){fresh_save=shot_hint && same_vehicle() && !check_new_photo(&job) && job.photo==job.codes[0];shot_hint=0;
#ifndef PHOTO_TEST
            if(!fresh_save){phone_text(TXT_RESULT,"New photo required");return;}
#endif
            if(ev==EV_ARCHIVE && !fresh_save){phone_text(TXT_RESULT,"New photo required");return;}
            reclaim_requested=ev==EV_ARCHIVE;
            verified_shot=0;
            start_copy(1);}
        else phone_text(TXT_RESULT,"Open the photo first");
        return;
    }
    if(ev==EV_READ){
        if(state==IDLE || state==BROWSE || state==STOP)start_copy(0);
        else if(state==DISPLAY)phone_text(TXT_STATUS,"Wait for release");
        return;
    }
    if(used){
        if(state==BROWSE && ev==EV_LOAD){
            state=SWITCHING;
            next=phone_now();
            return;
        }
        // Keep the old photo selected until its release is confirmed.
        if(count>1 && !pending && (ev==EV_NEXT || ev==EV_PREV) &&
           (state==DISPLAY || state==BROWSE)){
            pending=ev==EV_NEXT?1:count-1;
            if(state==BROWSE)state=SWITCHING;
            next=phone_now();
        }
        return;
    }
    if(ev==EV_NEXT || ev==EV_PREV){
        if(!count)return;
        choose(index_photo+(ev==EV_NEXT?1:count-1));
        return;
    }
    if(ev==EV_VERIFY && (state==IDLE || state==STOP || state==READY)){

        if(state==STOP)app_init();
        pid=phone_game_pid();
        if(pid<=0 || phone_game_supported()!=1){finish("Game not ready");return;}
        phone_text(TXT_STATUS,"Checking...");launch(VERIFY);
    }else if(ev==EV_LOAD && state==READY && phone_now()<next){
        used=1;phone_text(TXT_STATUS,"Requesting...");launch(LOAD);
    }
}
