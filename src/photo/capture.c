#include <float.h>
#include "capture.h"
#include "phone.h"
#include "proto.h"
#include "app_gen.h"
extern double mg_time(void);
#define phone_now() mg_time()
#define TXT_DETAIL TXT_R2
#define TXT_RESULT TXT_R2
#define TXT_RESOURCE TXT_R4
#define TXT_CAR TXT_R5
#define TXT_CAPTION TXT_R3
#define INT_STAGE INT_ADVANCE


// Keep the validated photo transaction isolated from the garage scanner.
// Only the public event filter below may start or commit a transaction.
#ifdef IDS_TEST
#define SUN_CAMERA_TEST 1
#undef IDS_TEST
#elif !defined(PHOTO_TEST)
#define SUN_ALBUM_HOST 1
extern int sun_album_read(int,uint32_t,uint64_t,void *,unsigned,int);
#endif
#ifdef PHOTO_TEST
#define GARAGE_PHOTO_DIR "photos"
#else
#define GARAGE_PHOTO_DIR FB_APPS "/garagefoto/photos"
#endif
static char prior_digest[65];
#define GARAGE_REPLACE_HEADER "replace.h"
static int reread_ok;
#define GARAGE_COPY_DISPLAYED(rechecked) (reread_ok=(rechecked))
#include <stdatomic.h>
static atomic_int transaction;
#define GARAGE_MEDIA_ALLOWED() (phone_shown()==1 || atomic_load(&transaction))
#define GARAGE_MEDIA_FLAGS() (0x40u | PHONE_NATIVE_WAIT(4) | (atomic_load(&transaction)?PHONE_NATIVE_ANY_TIME:0))
#define GARAGE_FAST_POLL 1
#define app_init photo_init
#define app_event photo_event
#define app_tick photo_tick
#include "../garage-foto93/app.c"
#undef app_init
#undef app_event
#undef app_tick
#include "preview.h"


// A preparation belongs to the current album. The car is pinned only on Accept.
static int prepared, preparing, watching, submitted, hidden, focused, enabled;
static double poll_at, close_at, launch_time;
static int completed,exit340,import_started;
int camera_returning(void){return transaction && exit340 && hidden;}
int camera_import_started(void){return import_started;}
static unsigned added340;
static uint32_t candidate340;
int camera_completed(void){return completed;}
void camera_ack(void){completed=0;}
static const char *outcome;
const char *camera_result(void){return outcome;}
int camera_active(void){return transaction;}
static void stop_camera(const char *reason){
    completed=transaction;
    outcome=reason;
    transaction=0;
    watching=prepared=focused=enabled=0;
    shot.phase=NONE69;
    phone_int(INT_STAGE,0);
    phone_text(TXT_STATUS,reason);
}
#ifdef SUN_CAMERA_TEST
// Simulate the asynchronous interval between confirmed camera exit and result.
void test_camera_interval(int begin,int imported){
    if(begin){
        transaction=watching=exit340=running=1;
        completed=hidden=0;
        import_started=imported;
        close_at=phone_now()+5;
    }else{
        running=0;
        if(transaction)stop_camera(imported?"Photo saved - album restored":"No new photo");
    }
}
#endif
void camera_reset(int game_changed){
    if((transaction || completed) && !game_changed)return;
    ++epoch;
    if(running)phone_job_cancel_owner(1);
    if(local_busy)phone_job_cancel_owner(2);
    transaction=0;
    completed=prepared=preparing=watching=focused=enabled=0;
    shot.phase=NONE69;
    phone_int(INT_STAGE,0);
    if(game_changed){
        outcome=NULL;
        state=IDLE;used=0;
    }
}
extern int mg_ready344(void);
static atomic_int blocked344;
static uint32_t seen344;
static int sent344,edge346;
static int reused352,entry352;
static unsigned attempts344;
static double fast_until347;
static int fast347(void){
    return !attempts344 || (attempts344<5 && phone_now()<fast_until347);
}
int camera_poll345(void){
    return transaction && watching && !hidden && !exit340 && !blocked344 && !sent344 &&
           fast347() && mg_ready344() && phone_shown()==1;
}
static void *watch344(void *arg){
    struct sample *s=arg;
    struct {uint32_t id,flags;} entries[128];
    unsigned n=0;
    s->error="checking";
    if(!valid() || phone_game_read(NROWS,&n,4)!=PHONE_GAME_OK || !n || n>128 ||
       !valid() || phone_game_read(ROWS,entries,n*8)!=PHONE_GAME_OK)return s;
    for(unsigned i=0;i<n;++i)if(entries[i].flags==s->flags){
        s->photo=s->first=entries[i].id;break;
    }
    if(!s->first || (!s->known && s->first==s->previous[0]) || snapshot(s)<0)return s;
    s->error=NULL;
    return s;
}
static void *cancel344(void *arg){
    struct sample *s=arg;
    static const unsigned char expected[]={85,72,137,229,65,87,65,86,65,85,65,84,83,72,131,236,40,72,139,29,48,116,123,3,73,137,252,72,139,3,72,137,69,208,131,127,16,0,15,136,196,1,0,0,72,141,61,125};
    unsigned char actual[sizeof expected];
    const uint64_t fn=0x7032b60;
    uint64_t args[]={2,0x308588e6u,0x3f800000u},ret[3]={0};
    if(!valid() || phone_game_read(fn,actual,sizeof actual)!=PHONE_GAME_OK ||
       memcmp(actual,expected,sizeof actual) || (s->known && snapshot(s)<0) ||
       !valid() || phone_shown()!=1 || !mg_ready344() || atomic_load(&blocked344)){
        phone_log("MG394 cancel skipped");return s;
    }
    int ms345=(int)((phone_now()-launch_time)*1000);
    int rc=phone_native(fn,args,3,ret,PHONE_NATIVE_WAIT(1));
    phone_log("MG394 cancel attempt=%u rc=%d result=%u dispatch_ms=%d done_ms=%d",attempts344,rc,(unsigned)ret[0],ms345,(int)((phone_now()-launch_time)*1000));
    return s;
}
static void observed344(void *result,int status,void *arg){
    struct sample *s=arg;
    running=0;
    if(s->epoch!=epoch || !transaction || !watching || hidden || exit340 || blocked344)return;
    poll_at=phone_now()+(fast347()?0.035:0.25);
    if(sent344){
        sent344=0;
        // The native result is not an exit acknowledgement. Recheck the
        // live album on the next active pass during the initial burst.
        if(attempts344==1)fast_until347=phone_now()+1.0;
        poll_at=phone_now()+(fast347()?0.0:0.22);
        return;
    }
    if(entry352){
        if(result && status==PHONE_JOB_DONE && !s->error && s->pid==phone_game_pid() &&
           same_vehicle() && s->flags==shot.flags && s->other_flags==original_pair &&
           s->size==shot.n && !memcmp(s->codes,shot.ids,shot.n*sizeof(uint32_t))){
            entry352=0;phone_log("MG394 camera entry confirmed");
        }else poll_at=phone_now()+0.25;
        return;
    }
    if(!result || status!=PHONE_JOB_DONE || s->error || s->pid!=phone_game_pid() ||
       !same_vehicle() || phone_shown()!=1 || !mg_ready344() || s->size<=shot.n ||
       s->flags!=shot.flags || s->other_flags!=original_pair ||
       memcmp(s->codes+(s->size-shot.n),shot.ids,shot.n*sizeof(uint32_t))){seen344=0;return;}
    if(seen344!=s->first){seen344=s->first;phone_log("MG394 detected %08x ms=%d",seen344,(int)((phone_now()-launch_time)*1000));}
    sent344=1;++attempts344;
    s->known=s->size;memcpy(s->previous,s->codes,s->size*sizeof(uint32_t));
    s->expires=phone_now()+0.25;
    running=1;
    if(phone_job_for(1,cancel344,s,observed344)<0){running=sent344=0;phone_log("MG394 cancel busy");}
}
static void shutter346(void){
    if(!edge346 || running || local_busy || !watching || !transaction || blocked344 ||
       exit340 || hidden || sent344 || !mg_ready344() || phone_shown()!=1 ||
       !same_vehicle() || phone_game_pid()!=pid || phone_game_supported()!=1)return;
    edge346=0;
    if(attempts344)return;
    job=(struct sample){.op=VERIFY,.pid=pid,.epoch=epoch,.expires=phone_now()+0.20};
    sent344=running=1;++attempts344;
    if(phone_job_for(1,cancel344,&job,observed344)<0){
        running=sent344=0;phone_log("MG394 shutter queue unavailable");
    }
}
// Only the UI thread touches this snapshot. No vehicle, pending job or photo data.
static struct { int pid; unsigned n,pair; uint32_t flags,ids[32]; } album351;
#ifdef INTEGRATION_TEST
int reads351,hits351;
#endif
void forget351(void){
    if(album351.pid)phone_log("MG394 album invalidate");
    album351.pid=0;
}
int reuse351(int session){
    if(!album351.pid || album351.pid!=session || session!=phone_game_pid() ||
       !phone_live() || phone_game_supported()!=1 || phone_shown()!=1 ||
       !(phone_host_caps()&PH_CAP_SHOWN) || transaction || prepared || preparing ||
       running || local_busy || used)return 0;
    reused352=1;shot.session=session;shot.n=album351.n;shot.flags=album351.flags;
    original_pair=album351.pair;
    memcpy(shot.ids,album351.ids,shot.n*sizeof(uint32_t));
    prepared=1;
    phone_text(TXT_DETAIL,"X - one photo only");
#ifdef INTEGRATION_TEST
    hits351++;
#endif
    return 1;
}
static void probed(void *result,int status,void *arg){
    struct sample *s=arg;
    running=0;
    if(s->epoch!=epoch)return;
    int first=preparing;
    preparing=0;
    if(!result || status!=PHONE_JOB_DONE || s->pid!=phone_game_pid() || phone_game_supported()!=1){
        stop_camera("Check interrupted");return;
    }
    if(first){
        if(phone_shown()!=1)return;
        if(s->error || s->size>30 || !s->size){
            phone_text(TXT_DETAIL,s->error?s->error:s->size?"Test with at most 30 photos":"Album empty");
            return;
        }
        original_pair=s->other_flags;
        shot.flags=s->flags;shot.n=s->size;
        memcpy(shot.ids,s->codes,s->size*sizeof(uint32_t));
        reused352=0;shot.session=s->pid;
        phone_log("MG394 album read n=%u",shot.n);
#ifdef INTEGRATION_TEST
        reads351++;
#endif
        album351.n=shot.n;album351.pair=original_pair;album351.flags=shot.flags;
        memcpy(album351.ids,shot.ids,shot.n*sizeof(uint32_t));
        album351.pid=s->pid;
        prepared=1;
        /* One shot only. */

        phone_text(TXT_DETAIL,"X - one photo only");
        phone_log("MG394 baseline n=%u first=%08x last=%08x",shot.n,shot.ids[0],shot.ids[shot.n-1]);
        return;
    }
    if(!watching || !transaction)return;
    if(phone_now()>shot.expires || (close_at && phone_now()>close_at) || !same_vehicle()){
        stop_camera("Photo expired");return;
    }
    if(entry352){stop_camera("Album unconfirmed - photo kept");return;}
    if(!hidden || !exit340){stop_camera("Exit unverified");return;}
    if(!s->error){
        if(s->flags!=shot.flags || original_pair!=s->other_flags || s->size<shot.n ||
           memcmp(s->codes+s->size-shot.n,shot.ids,shot.n*sizeof(uint32_t))){
            phone_log("MG394 changed baseline=%u current=%u first=%08x last=%08x",shot.n,s->size,s->first,s->size?s->codes[s->size-1]:0);
            stop_camera("Album changed - nothing removed");return;
        }
        if(!candidate340 && s->size>shot.n){
            added340=s->size-shot.n;
            candidate340=s->first;
            // Keep every intermediate addition in the protected suffix.
            shot.n=s->size-1;
            memcpy(shot.ids,s->codes+1,shot.n*sizeof(uint32_t));
            phone_log("MG394 after exit added=%u candidate=%08x protected=%u",added340,candidate340,shot.n);
            poll_at=phone_now()+0.25;return;
        }
        if(candidate340 && (s->first!=candidate340 || s->size!=shot.n+1)){
            stop_camera("Album unstable - nothing removed");return;
        }
    }
    const char *err=s->error?s->error:check_new_photo(s);
    if(err){
        if(!strcmp(err,"No new photo") || !strcmp(err,"Unstable data") ||
           !strcmp(err,"Unexpected state") || !strcmp(err,"Photo already exists")){
            poll_at=phone_now()+0.55;
        }else stop_camera(err);
        return;
    }
    if(original_pair!=s->other_flags){stop_camera("Album profile mismatch");return;}
    watching=0;
    // A verified shot starts a separate, bounded import.
    shot.expires=phone_now()+90;
    phone_int(INT_STAGE,5);
    shot.phase=RETURN69;
    done(result,status,arg);
}
static void probe(int session){
    job=(struct sample){.op=VERIFY,.pid=session,.epoch=epoch,.expires=phone_now()+4};
    running=1;
    if(phone_job_for(1,worker,&job,probed)<0){
        running=preparing=0;
        stop_camera("Album busy");
    }
}
int camera_draining313(void){return running || local_busy;}
void camera_prepare(int session){
    if(transaction || prepared || preparing || running || local_busy || used ||
       phone_shown()!=1 || session!=phone_game_pid() || phone_game_supported()!=1)return;
    if(!(phone_host_caps()&PH_CAP_SHOWN))return;
    forget351();
    preparing=1;
    probe(session);
}
void camera_event(int ev){
    if(!transaction){
        if(ev==EV_CAMERA && phone_shown()==1)focused=1;
        if(ev==EV_NEXT || ev==EV_PREV || ev==EV_UPDATE || ev==EV_EXIT)focused=0;
        return;
    }
    if(ev==EV_OPEN_GALLERY){
        blocked344=1;edge346=0;
        if(watching){
            if(running){++epoch;phone_job_cancel_owner(1);}
            stop_camera("Gallery opened - photo kept");
        }
        return;
    }
    if(ev==EV_TAKE_PHOTO){
        if(watching && !hidden && !exit340 && !blocked344 && !attempts344){
            edge346=1;
            phone_log("MG394 shutter ms=%d",(int)((phone_now()-launch_time)*1000));
            shutter346();
        }
        return;
    }
    if(ev==EV_EXIT || ev==PHONE_EV_HIDDEN ||
       ev==EV_MG_GARAGE_FOCUS || ev==EV_LAUNCHFOCUSEDAPP || ev==EV_NEXT || ev==EV_PREV ||
       ev==(PHONE_EV_LEFT|EV_NEXT) || ev==EV_RESTORE)blocked344=1;
    if(!watching)return;
    if(ev==PHONE_EV_SHOWN && !hidden && !exit340){
        seen344=0;poll_at=phone_now();return;
    }
    if(ev==EV_LAUNCHFOCUSEDAPP && phone_now()-launch_time>0.3){
        if(running){++epoch;phone_job_cancel_owner(1);}
        stop_camera("Restarted - photo canceled");
        return;
    }
    if(ev==EV_NEXT || ev==EV_PREV || ev==(PHONE_EV_LEFT|EV_NEXT) ||
       ev==EV_MG_GARAGE_FOCUS || ev==EV_RESTORE){
        if(running){++epoch;phone_job_cancel_owner(1);}
        stop_camera("Photo canceled");return;
    }
    if(ev==EV_EXIT && !hidden){
        exit340=1;phone_log("MG394 camera exit ms=%d",(int)((phone_now()-launch_time)*1000));
        if(!close_at)close_at=phone_now()+5;
        return;
    }
    if(ev==PHONE_EV_HIDDEN && !hidden){
        if(!exit340){stop_camera("Exit unverified");return;}
        phone_log("MG394 hidden after exit");
        hidden=1;
        // Beyond handoff, the player decides when to shoot; close_at still limits exit.
        shot.expires=DBL_MAX;
        if(close_at)close_at=phone_now()+5;
        phone_text(TXT_STATUS,"Checking new photo");
        return;
    }
    // Do not continue waiting for unrelated photos after backing out.
    if(ev==EV_EXIT || ev==PHONE_EV_SHOWN){
        if(!close_at)close_at=phone_now()+1.25;
    }
}
int camera_launch(int session,const uint32_t id[4],uint32_t item,const char *prior){
    if(!focused || !prepared || !enabled || running || local_busy || used ||
       session!=shot.session || session!=phone_game_pid() || phone_shown()!=1 ||
       phone_game_supported()!=1 || transaction)return 0;
    forget351();
    entry352=reused352;
    garage_pid=pid=session;
    vehicle_index=0;garage.size=1;
    memcpy(shot.vehicle.id,id,sizeof shot.vehicle.id);
    shot.vehicle.item=item;
    garage.slots[0].car=shot.vehicle;
    if(prior)memcpy(prior_digest,prior,sizeof prior_digest);
    else prior_digest[0]=0;
    count=index_photo=pending=0;
    matched_id=verified_shot=fresh_save=reclaim_requested=shot_hint=0;
    checking_return=0;state=IDLE;
    prepared=enabled=focused=submitted=reread_ok=hidden=0;
    transaction=watching=1;
    launch_time=phone_now();
    fast_until347=0;edge346=0;blocked344=0;attempts344=sent344=0;seen344=0;
    import_started=0;exit340=0;candidate340=added340=0;shot.expires=DBL_MAX;
    shot.phase=AWAY69;
    poll_at=launch_time;close_at=0;
    outcome=NULL;
    phone_int(INT_STAGE,0);
    phone_text(TXT_STATUS,"Waiting for photo");
    return 1;
}
void camera_tick(int selectable){
    if(!transaction){
        enabled=selectable && prepared && !running && !local_busy && !used;
        phone_int(INT_STAGE,enabled?2:0);
        return;
    }
    if(running || local_busy)return;
    if(!same_vehicle()){stop_camera("Session changed");return;}
    if(watching){
        if(close_at && phone_now()>=close_at){stop_camera("No new photo");return;}
        if(phone_now()>=shot.expires){stop_camera("Photo expired");return;}
        if(!hidden){
            if(edge346 && !attempts344){shutter346();return;}
            edge346=0;
            if(!exit340 && !blocked344 && !sent344 && mg_ready344() && phone_shown()==1 && phone_now()>=poll_at){
                job=(struct sample){.op=VERIFY,.pid=pid,.epoch=epoch,.expires=phone_now()+1,.flags=shot.flags};
                if(entry352){
                    job.known=shot.n;
                    memcpy(job.previous,shot.ids,shot.n*sizeof(uint32_t));
                }
                job.previous[0]=shot.ids[0];running=1;
                if(phone_job_for(1,watch344,&job,observed344)<0){running=0;poll_at=phone_now()+0.5;}
            }
            return;
        }
        if(phone_now()>=poll_at)probe(pid);
        return;
    }
    if(state==DISPLAY && !submitted){
        submitted=1;
        fresh_save=shot_hint && !check_new_photo(&job) && job.photo==job.codes[0] &&
            job.other_flags==original_pair && phone_now()<next;
        shot_hint=0;
        if(fresh_save){
            reclaim_requested=exit340 && hidden && candidate340==job.photo;
            import_started=1;
            start_copy(1);
            return;
        }
    }
    if(state==DISPLAY && submitted)next=phone_now();
    photo_tick(phone_now());
    if(running || local_busy)return;
    if(state==STOP)stop_camera(job.error?job.error:"Operation interrupted");
    else if(state==BROWSE){
        used=0;
        stop_camera(verified_shot?"Saved - check album":"Original kept");
    }else if(state==IDLE){
        stop_camera(reread_ok?(added340>1?"Latest saved - others in album":"Photo saved - album restored"):"Check local copy");
    }
}

#ifdef INTEGRATION_TEST
int cached351(void){return album351.pid!=0;}
unsigned pinned351(void){return transaction?shot.vehicle.id[0]:0;}
#endif
