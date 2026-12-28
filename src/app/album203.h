#include "capture.h"
extern void forget351(void);
extern int reuse351(int session);
static int album_mode,camera_row313;
extern int camera_draining313(void);
static unsigned album_revision,album_pause332;
static int camera_card(void){
    return visible && !running && !restoring && !restored && !partial && tracking &&
           page>=0 && resolve_selection()==page && !photo_busy && !photo_pending &&
           !selected.disagree && !selected.parent_conflict && supported(job.pid);
}
static void leave_album(void){
    camera_row313=0;
    if(album_mode && !camera_completed()){
        album_mode=0;
        camera_reset(0);
    }
}
static int album_tick(void){
    if(!phone_live() || !same_game(job.pid))forget351();
    if(camera_active() || camera_completed()){
        camera_tick(0);
        if(camera_completed()){
            phone_log("MG394 camera result page=%d %s",page,camera_result());
            camera_ack();
            camera_row313=0;
            album_mode=0;
            // Only a copy attempt may have changed the local archive.
            if(camera_import_started())reset_cache();
            if(visible && supported(job.pid)){
                render();
                if(phone_shown()!=1)publish_cover();
                else if(!splash_deadline && !restoring && !restore_confirm)offer_quote();
                phone_text(TXT_R2,camera_result());
            }
        }
        return 1;
    }
    if(!phone_live()){leave_album();return 0;}
    if(album_mode && album_pause332!=pause332){
        if(!camera_row313 || album_revision!=revision || !camera_card() || phone_shown()!=1){
            leave_album();
            return 0;
        }
        // No active transaction here. Reset row authorization only. Reuse a completed session snapshot.
        if(camera_draining313())return 1;
        phone_log("MG394 resume photo row page=%d",page);
        camera_reset(0);album_mode=0;
    }
    // Camera focus can precede SHOWN when crossing the quote row.
    if(camera_row313 && !album_mode && !splash_deadline && !locked &&
       phone_shown()==1 && camera_card() && !camera_draining313()){
        album_mode=1;
        album_revision=revision;album_pause332=pause332;
        if(reuse351(job.pid)){
            phone_log("MG394 album hit page=%d",page);
        }else{
            phone_text(TXT_R2,"Checking album...");
            phone_log("MG394 camera prepare page=%d",page);
            camera_prepare(job.pid);
        }
        camera_event(EV_CAMERA);
    }
    if(!album_mode)return 0;
    if(album_revision!=revision || !camera_card()){
        leave_album();
        return 0;
    }
    camera_tick(1);
    return 1;
}
// LaunchFocusedApp already went to GTA. Never issue an input here.
// Only bridge the onset of a single hold, not a stale event after a long pause.
static int launch_edge334(void){
    if(!mg_paused() || !camera_row313 || !album_mode || album_revision!=revision ||
       pause332-album_pause332!=1u || phone_shown()!=1 || !phone_live())return 0;
    double elapsed=(phone_now)()-hold_start334;
    return elapsed>=0 && elapsed<=0.350;
}
static int album_event(int ev){
    if(ev==PHONE_EV_GAME){
        album_mode=0;
        camera_row313=0;camera_reset(1);
        return 0;
    }
    if(camera_active()){
        camera_event(ev);
        if(camera_returning()){
            // Prepare the next view only after the camera has left the screen.
            // Count the minimum from the actual return, never from HIDDEN.
            if(ev==PHONE_EV_HIDDEN){
                end_splash();
                publish_cover();
            }else if(ev==PHONE_EV_SHOWN){
                start_splash();
                phone_log("Sunshine camera return cover page=%d",page);
            }
        }
        return 1;
    }
    if(ev==EV_CAMERA)return 1;
    if(ev==EV_MG_CAMERA_ROW){
        if(!locked && visible && !restoring && !splash_deadline && tracking &&
           (phone_shown()==1 || (focus_valid && !departed && auto_pending==AUTO_HIDDEN))){
            camera_row313=1;
            if(album_mode)camera_event(EV_CAMERA);
        }
        return 1;
    }
    if(ev==EV_LAUNCHFOCUSEDAPP){
        if(((!mg_paused() && album_pause332==pause332) || launch_edge334()) &&
           camera_row313 && album_mode && album_revision==revision && camera_card() &&
           camera_launch(job.pid,selected.id,selected.item,personal_visible?visible_digest:NULL)){
            phone_log("MG394 camera armed page=%d hold=%d edge_ms=%d",page,mg_paused(),mg_paused()?(int)(((phone_now)()-hold_start334)*1000):0);
            invalidate();
            // Keep the outgoing photo intact until the camera takes over.
            // Stop any delayed reveal without evicting the per-vehicle cache.
            preview_wait=0;
            catalog_caption318=NULL;
            catalog_at318=0;
        }
        return 1;
    }
    if(ev==EV_MG_IDLE_CANCEL || ev==EV_MG_GARAGE_FOCUS){
        if(album_mode && phone_shown()==1)phone_text(TXT_R2,"Left / right to switch");
        leave_album();
    }
    if(ev==EV_NEXT || ev==EV_PREV || ev==(PHONE_EV_LEFT|EV_NEXT) || ev==EV_UPDATE ||
       ev==EV_RESTORE || ev==EV_MG148_BEGIN || ev==EV_MG148_END ||
       ev==PHONE_EV_HIDDEN || ev==PHONE_EV_PAGE(0) || ev==EV_EXIT)leave_album();
    return 0;
}
#ifdef INTEGRATION_TEST
void seed_selection(void){
    job.pid=phone_game_pid();
    list[0]=(struct record){.id={1,2,3,4},.item=0x893F984Bu};
    list[1]=(struct record){.id={5,6,3,4},.item=0x893F984Bu};
    visible=tracking=1;total=summary.size=2;
    if(getenv("ACTIVE223")){
        summary.size=1;summary.active=1;list[1].meta[4]=1;
    }
    summary.order[0]=0;summary.order[1]=1;
    if(getenv("FOCUS313")){
        job.base=1;summary.active=2;
        list[0].item=0x8c1c772fu;
    }
    pick(1);
    render();
}
#endif
