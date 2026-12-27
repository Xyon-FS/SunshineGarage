#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "phone.h"
#include "app_gen.h"
#include "events.h"

#ifdef PHOTO_TEST
#define DIRPATH ""
#else
#define DIRPATH "/data/fruitbasket/phoned/"
#endif
#define LOGFILE DIRPATH "phoned.log"
#define FLAG DIRPATH "log_events"

static int marker=-1, tracing, cleanup_error;
static int away;
static double started;
static struct stat initial;
static int same(const struct stat *a,const struct stat *b) {
    return a->st_dev==b->st_dev && a->st_ino==b->st_ino && S_ISREG(b->st_mode);
}
static void release_flag(void) {
    tracing=0;
    if(marker<0) return;
    struct stat a,b;
    cleanup_error=fstat(marker,&a) || lstat(FLAG,&b) || !same(&a,&b) || b.st_size || unlink(FLAG);
    close(marker);
    marker=-1;
}

static void begin_trace(void) {
    if(tracing || cleanup_error || phone_game_supported()!=1) return;
    away=0;

    if(lstat(LOGFILE,&initial) || !S_ISREG(initial.st_mode)) {
        phone_text(TXT_STATUS,"Log unavailable"); return;
    }
    marker=open(FLAG,O_CREAT|O_EXCL|O_WRONLY,0600);
    if(marker<0) {
        phone_text(TXT_STATUS,"Flag exists or cannot be set"); return;
    }
    tracing=1;
    started=phone_now();
    phone_text(TXT_STATUS,"Wait 3 seconds");
}

static const char *read_window(struct capture *c) {
    struct stat st;
    FILE *f=fopen(LOGFILE,"rb");
    if(!f) return "Read failed";
    if(fstat(fileno(f),&st) || !same(&initial,&st) || st.st_size<initial.st_size ||
       st.st_size-initial.st_size>131072 || fseek(f,initial.st_size,SEEK_SET)) {
        fclose(f); return "Log changed or too large";
    }
    long left=st.st_size-initial.st_size;
    char line[512];
    int partial=0;
    while(left>0) {
        int n=left>=511?512:(int)left+1;
        if(!fgets(line,n,f)) { fclose(f); return "Incomplete log"; }
        size_t len=strlen(line);
        if(!len) { fclose(f); return "Invalid log"; }
        left-=len;
        int complete=line[len-1]=='\n';
        if(!partial && complete) consume(c,line);
        partial=!complete;
    }
    fclose(f);
    if(!c->events)return "No events read";
    if(!c->launches)return "Launch not detected";
    if(c->launches!=1)return "Multiple launches detected";
    if(strncmp(c->rows[0],"1a7e17bc /",10))return "Gallery not detected";
    if(c->moved)return "Grid unconfirmed";
    if(c->mismatch || c->step!=6 || !c->exited){
        static const char *why[]={"Album unconfirmed","Photo unconfirmed",
            "Options mismatch","Menu mismatch","Selection not detected","Exit mismatch","Unexpected events"};
        return why[c->step];
    }
    return NULL;
}
static int checking_return;
static const char *route;
static uint32_t matched_id, matched_flags;
static unsigned matched_count;
static uint32_t matched_album[32];
static int return_matches(const struct sample *s){
    return matched_id && s->first==matched_id && s->flags==matched_flags &&
        s->size==matched_count && !memcmp(s->codes,matched_album,matched_count*sizeof(uint32_t));
}
void app_stop(void){release_flag();}
