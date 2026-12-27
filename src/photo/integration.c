#include "app_gen.h"
#define TXT_DETAIL TXT_R2
#define TXT_RESULT TXT_R2
#define TXT_RESOURCE TXT_R4
#define TXT_CAR TXT_R5
#define TXT_CAPTION TXT_R3
#define INT_STAGE INT_ADVANCE
#include "capture.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main legacy_tests
#include "../garage-foto93/test.c"
#undef main
#pragma GCC diagnostic pop
#include <sys/stat.h>
#include "sha256.h"
#define PHOTO "photos/v66_893F984B_00000005000000060000000300000004.dat"
static void fixture(uint32_t id){
    unsigned char file[65629]={0};
    uint32_t fields[]={id,5,6,3,4,0x893F984B};
    memcpy(file,"GF66",4);
    memcpy(file+4,fields,sizeof fields);
    memset(file+93,0x40,65536);
    struct sha256 sha;sha256_init(&sha);sha256_update(&sha,file+4,24);
    sha256_update(&sha,file+93,65536);sha256_hex(&sha,(char*)file+28);
    FILE *f=fopen(PHOTO,"wb");assert(f && fwrite(file,1,sizeof file,f)==sizeof file && !fclose(f));
}

void seed_selection(void);
static int background_calls, boundary=-1;
#include <stdatomic.h>
static atomic_int cancels344,reads352,natives352;
static int album_mock(uint64_t a,void *b,uint32_t n){
    if(a==NROWS || a==ROWS || a==PROFILE || a==TABLE)reads352++;
    if(a==0x7032b60){
        static const unsigned char expected[]={85,72,137,229,65,87,65,86,65,85,65,84,83,72,131,236,40,72,139,29,48,116,123,3,73,137,252,72,139,3,72,137,69,208,131,127,16,0,15,136,196,1,0,0,72,141,61,125};
        assert(n==sizeof expected);memcpy(b,expected,n);return PHONE_GAME_OK;
    }
    if(getenv("SAFE340") && (a==NROWS || a==ROWS)){
        unsigned before=getenv("BURST340")?3:30,extra=back?(before==3?2:1):(drops && before==3);
        unsigned len=before+extra;
        if(getenv("SHIFT340") && back)len=before;
        if(a==NROWS){uint32_t count=2*len;memcpy(b,&count,4);return PHONE_GAME_OK;}
        assert(n==16*len);
        for(unsigned j=0;j<2*len;j++){
            unsigned k=j%len;
            uint32_t pair[]={k<extra?(k==0 && back?0x92345ABCu:0x1234):FIRST+k-extra,j<len?0x402:0x802};
            memcpy((char*)b+j*8,pair,8);
        }
        return PHONE_GAME_OK;
    }
    if(boundary>0 && (a==NROWS || a==ROWS)){
        uint32_t count=2*boundary;
        if(a==NROWS){memcpy(b,&count,4);return PHONE_GAME_OK;}
        assert(n==8*count);
        for(unsigned i=0;i<count;i++){
            uint32_t pair[]={FIRST+i%boundary,i<(unsigned)boundary?0x402:0x802};
            memcpy((char*)b+8*i,pair,8);
        }
        return PHONE_GAME_OK;
    }
    return mock(a,b,n);
}
static int camera_native(uint64_t f,const uint64_t *a,int argc,uint64_t out[3],unsigned flags){
    if(f==FIRST_ADDR)natives352++;
    if(f==0x7032b60){
        assert(argc==3 && a[0]==2 && a[1]==0x308588e6 && a[2]==0x3f800000 && phone_shown()==1);
        ++cancels344;assert(!drops && !loads);out[0]=1;return 0;
    }
    if(getenv("BURST340") && !back && drops && f==FIRST_ADDR){out[0]=0x1234;return 0;}
    if(boundary==0 && f==FIRST_ADDR){out[0]=0;return PHONE_NATIVE_OK;}
    if(flags&PHONE_NATIVE_ANY_TIME)background_calls++;
    if(phone_shown()!=1)assert(flags&PHONE_NATIVE_ANY_TIME);
    assert((flags&~PHONE_NATIVE_ANY_TIME)==(0x40u|PHONE_NATIVE_WAIT(4)));
    return native(f,a,argc,out,PHONE_NATIVE_WAIT(2));
}
static void ticks(int n){while(n--)advance(100);}
int main(int argc,char **argv){
    assert(argc==2);
    const char *test=argv[1];
    if(!strncmp(test,"limit",5))boundary=atoi(test+5);
    int full=!strcmp(test,"full"),cancel=!strcmp(test,"cancel"),changed=!strcmp(test,"changed");
    int corrupt=!strcmp(test,"corrupt"),multiple=!strcmp(test,"multiple"),repeat=!strcmp(test,"repeat");
    int replace=strcmp(test,"new")!=0;
    char dir[]="/tmp/garage102-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    if(replace){assert(!mkdir("photos",0700));fixture(0x12345678);}
    shotcase=full?6:multiple?3:corrupt?10:13;
    desktop_start();desktop_caps(PH_CAP_EXT|PH_CAP_SHOWN|PH_CAP_NATIVE);
    desktop_game_calls((struct desktop_game_calls){.read=album_mock,.native=camera_native});
    desktop_game(1,"01.002.001");desktop_phone(1,1,1);
    const struct desktop_screen *s=desktop_screen();
    seed_selection();
    if(getenv("SPLASH361")){
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);
        int away=atoi(getenv("SPLASH361"));
        if(away)desktop_event(EV_MG_QUOTE_ROW);
        ticks(18);
        assert(s->ints[INT_STAGE]==(away?1:2) && !camera_active());
        puts("PASS 361 focus during splash");desktop_stop();return 0;
    }
    ticks(11);
    extern int reads351,hits351;
    extern int cached351(void);
    if(getenv("STALE352")){
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(6);
        desktop_event(EV_MG_GARAGE_FOCUS);
        back=1;expected=0x92345ABCu;scenario=17;
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(2);
        assert(hits351==1);
        desktop_event(EV_LAUNCHFOCUSEDAPP);ticks(5);
        desktop_event(EV_EXIT);desktop_phone(1,0,0);ticks(60);
        assert(!camera_active() && !drops && !loads && !cancels344);
        puts("PASS 352 unrelated addition preserved");desktop_stop();return 0;
    }
    if(getenv("VISIT352")){
        extern void mg_pause(int);
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(6);
        int r=reads352,n=natives352;
        assert(r>0 && n>0 && cached351());
        for(int k=0;k<12;k++){
            mg_pause(1);desktop_advance(k?100:360000);mg_pause(0);ticks(3);
            assert(s->ints[INT_STAGE]==2);
            desktop_event(EV_MG_GARAGE_FOCUS);
            desktop_event(k%2?EV_NEXT:EV_PREV);ticks(6);
            desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(1);
            assert(s->ints[INT_STAGE]==2 && cached351());
            assert(reads352==r && natives352==n && reads351==1 && !loads && !drops);
        }
        puts("PASS 352 twelve switches and pauses, zero extra album accesses");
        desktop_stop();return 0;
    }
    if(getenv("CAROUSEL361")){
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(6);
        assert(cached351() && reads351==1);
        desktop_event(PHONE_EV_LEFT|EV_NEXT);ticks(6);
        assert(s->ints[INT_STAGE]==2 && reads351==1 && hits351==1);
        desktop_event(EV_MG_QUOTE_ROW);ticks(2);
        assert(s->ints[INT_STAGE]==1 && s->ints[INT_CHOICE]==65);
        desktop_event(EV_NEXT);ticks(6);
        assert(s->ints[INT_STAGE]==1 && s->ints[INT_CHOICE]==66);
        puts("PASS 361 horizontal switch from camera to quote retains correct choice");
        desktop_stop();return 0;
    }
    if(getenv("LATE351")){
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);
        desktop_advance(100);assert(!desktop_wait_jobs(2000));
        assert(!reads351 && !cached351());
        desktop_event(EV_MG_IDLE_CANCEL);
        desktop_event(EV_PREV);ticks(6);
        assert(!cached351());
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(5);
        assert(cached351() && reads351==1 && !hits351);
        desktop_event(EV_EXIT);
        assert(!cached351() && !camera_active() && !loads && !drops);
        puts("PASS 351 late result ignored on vehicle switch, exit clears cache");
        desktop_stop();return 0;
    }
    if(getenv("END351")){
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(6);
        assert(cached351());
        switch(atoi(getenv("END351"))){
        case 1:desktop_game(2,"01.002.001");break;
        case 2:desktop_phone(0,0,0);break;
        case 3:desktop_event(EV_UPDATE);assert(cached351());
            puts("PASS 352 vehicle refresh keeps album");desktop_stop();return 0;
        case 4:desktop_event(EV_LAUNCHFOCUSEDAPP);assert(camera_active());break;
        case 5:desktop_phone(1,0,0);desktop_phone(1,1,1);break;
        }
        assert(!cached351() && !loads && !drops);
        printf("PASS 351 invalidation %s\n",getenv("END351"));
        desktop_stop();return 0;
    }
    if(getenv("CACHE351")){
        assert(!reads351 && !hits351);
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(6);
        assert(reads351==1 && !hits351 && s->ints[INT_STAGE]==2);
        desktop_event(EV_MG_GARAGE_FOCUS);desktop_event(EV_PREV);ticks(6);
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(2);
        assert(reads351==1 && hits351==1 && s->ints[INT_STAGE]==2);
        if(getenv("PIN351")){
            extern unsigned pinned351(void);
            desktop_event(EV_LAUNCHFOCUSEDAPP);
            assert(camera_active() && pinned351()==1 && !loads && !drops);
            puts("PASS 351 cache pins the second selection");
            desktop_stop();return 0;
        }
        desktop_event(EV_MG_GARAGE_FOCUS);desktop_event(EV_NEXT);ticks(6);
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(2);
        assert(reads351==1 && hits351==2 && s->ints[INT_STAGE]==2);
        desktop_event(EV_MG_GARAGE_FOCUS);
        extern void mg_pause(int);
        mg_pause(1);desktop_advance(360000);mg_pause(0);ticks(4);
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(6);
        assert(reads351==1 && hits351==3 && s->ints[INT_STAGE]==2);
        desktop_event(EV_OPEN_GALLERY);ticks(1);
        desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(6);
        assert(reads351==2 && hits351==3 && s->ints[INT_STAGE]==2);
        desktop_event(EV_MG_GARAGE_FOCUS);
        puts("PASS 351 cache switch twice, pause, gallery");
    }
    if(getenv("FOCUS313")){
        desktop_event(EV_MG_GARAGE_FOCUS);
        assert(s->ints[INT_READY]);
        if(getenv("LATE366")){
            int before=s->ints[INT_CHOICE];
            desktop_phone(1,0,0);
            desktop_event(EV_NEXT);
            desktop_event(PHONE_EV_LEFT|EV_NEXT);
            assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==before);
            desktop_phone(1,1,1);ticks(30);
            assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==before);
            desktop_event(EV_NEXT);ticks(4);
            assert(s->ints[INT_READY] && s->ints[INT_CHOICE]!=before);
            desktop_phone(0,0,0);
            assert(s->ints[INT_SLOT]<273);
            desktop_phone(1,1,1);
            assert(s->ints[INT_SLOT]>=273);
            puts("PASS 367 no exit splash, reload on reopen");
            puts("PASS 366 late hidden movement keeps quote and visible movement switches");
            desktop_stop();return 0;
        }
        for(int rev=0;rev<2;rev++){
            desktop_phone(1,0,0);
            if(rev)desktop_event(EV_CAMERA);
            desktop_event(EV_MG_CAMERA_ROW);
            if(!rev)desktop_event(EV_CAMERA);
            desktop_phone(1,1,1);ticks(6);
            assert(s->ints[INT_SLOT]<273 && s->ints[INT_STAGE]==2 && !camera_active());
            if(getenv("PAUSE332")){
                extern void mg_pause(int);
                mg_pause(1);desktop_advance(400);
                desktop_event(EV_LAUNCHFOCUSEDAPP);
                assert(!camera_active());
                mg_pause(0);mg_pause(1);desktop_advance(50);
                desktop_event(EV_LAUNCHFOCUSEDAPP);
                assert(!camera_active());
                puts("PASS 334 reject late and second hold");
                desktop_advance(360000);
                desktop_event(EV_LAUNCHFOCUSEDAPP);
                assert(!camera_active());
                mg_pause(0);desktop_event(EV_LAUNCHFOCUSEDAPP);
                assert(!camera_active());ticks(8);
                assert(!camera_active() && s->ints[INT_STAGE]==2);
            }
            if(getenv("QUOTE323") && rev==atoi(getenv("QUOTE323"))%2){
                desktop_event(EV_MG_QUOTE_ROW);
                if(atoi(getenv("QUOTE323"))>=2)ticks(2);
                assert(s->ints[INT_STAGE]==1 && s->ints[INT_READY] && !camera_active());
                desktop_event(EV_LAUNCHFOCUSEDAPP);ticks(2);
                assert(!camera_active() && !drops && !loads);
                puts("PASS 323 camera to quote without camera launch");
                desktop_stop();return 0;
            }
            desktop_phone(1,0,0);
            desktop_event(EV_MG_GARAGE_FOCUS);
            desktop_phone(1,1,1);ticks(3);
            assert(s->ints[INT_SLOT]<273 && s->ints[INT_READY] && s->ints[INT_STAGE]==1);
            assert(!camera_active() && !drops && !loads);
        }
        if(getenv("LOCAL351"))assert(reads351==1 && hits351==1);
        puts("PASS 313 quote to camera focus, both event orders, back to selector");
        desktop_stop();return 0;
    }
    if(getenv("ACTIVE223")){
        assert(strstr(s->texts[TXT_R1],"Active"));
        desktop_event(EV_MG149_BEGIN);ticks(2);
        assert(!s->ints[INT_READY] && !s->ints[INT_CHOICE]);
    }
    desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(6);
    assert(s->ints[INT_PERSONAL]==replace);
    if(!strcmp(test,"active-restore")){
        desktop_event(EV_RESTORE);ticks(2);
        assert(s->ints[INT_PERSONAL]==1 && !access(PHOTO,F_OK));
        assert(strstr(s->texts[TXT_R2],"X to confirm"));
        desktop_event(EV_RESTORE);ticks(6);
        assert(!s->ints[INT_PERSONAL] && !strcmp(s->texts[TXT_CAPTION],"Catalog"));
        assert(access(PHOTO,F_OK) && !drops && !loads);
        desktop_event(EV_MG149_BEGIN);ticks(3);
        assert(!s->ints[INT_READY] && !s->ints[INT_CHOICE]);
        desktop_stop();puts("PASS 223 active restore, double confirmation, no quote");return 0;
    }
    if(!strcmp(test,"restore")){
        desktop_event(EV_RESTORE);ticks(6);
        assert(!s->ints[INT_PERSONAL] && !strcmp(s->texts[TXT_CAPTION],"Catalog"));
        assert(access(PHOTO,F_OK) && !loads && !drops);
        desktop_event(EV_NEXT);ticks(4);desktop_event(EV_PREV);ticks(4);
        assert(!s->ints[INT_PERSONAL] && (s->ints[INT_STAGE]==2));
    }
    if(boundary>=0){
        assert((s->ints[INT_STAGE]==2)==(boundary>0 && boundary<=30));
        assert(!drops && !loads);
        if(boundary==0)assert(strstr(s->texts[TXT_DETAIL],"First photo missing"));
        if(boundary>=31)assert(strstr(s->texts[TXT_DETAIL],"at most 30"));
        desktop_stop();printf("PASS album preparation %d photos\n",boundary);return 0;
    }
    assert((s->ints[INT_STAGE]==2)==!full);
    if(!strcmp(test,"switch")){
        if(getenv("PIN361")){
            extern unsigned pinned351(void);
            desktop_event(EV_NEXT);
            assert(!camera_active() && !pinned351());
            ticks(4);
            desktop_event(EV_LAUNCHFOCUSEDAPP);
            assert(camera_active() && pinned351()==1 && !loads && !drops);
            puts("PASS 361 switch on camera pins only the new vehicle");
            desktop_stop();return 0;
        }
        desktop_event(EV_MG_IDLE_CANCEL);
        desktop_event(EV_CAMERA);
        desktop_event(EV_NEXT);
        ticks(4);
        desktop_event(EV_LAUNCHFOCUSEDAPP);
        ticks(5);
        assert(!s->ints[INT_ADVANCE] && !s->ints[INT_READY] && !s->ints[INT_CHOICE]);
        assert(!drops && !loads && !camera_active());
        desktop_stop();
        puts("PASS 361 switch leaves camera when focus moves to another action");
        return 0;
    }
    if(getenv("EXIT348")){
        desktop_event(EV_LAUNCHFOCUSEDAPP);
        desktop_event(EV_TAKE_PHOTO);
        assert(!desktop_wait_jobs(2000));
        assert(cancels344==1);
        back=1;expected=0x92345ABCu;scenario=17;
        desktop_event(EV_EXIT);ticks(4);assert(cancels344==1);
        desktop_phone(1,0,0);ticks(110);
        assert(!camera_active() && cancels344==1 && drops==1 && loads==1);
        puts("PASS 348 immediate EXIT suppresses retry");desktop_stop();return 0;
    }
    if(getenv("RETRY347")){
        desktop_event(EV_LAUNCHFOCUSEDAPP);
        desktop_event(EV_TAKE_PHOTO);
        back=1;expected=0x92345ABCu;scenario=17;
        for(int j=0;j<5 && cancels344<2;j++){advance(20);assert(!desktop_wait_jobs(2000));}
        assert(cancels344==2 && !loads && !drops);
        desktop_event(EV_EXIT);ticks(3);assert(cancels344==2);
        desktop_phone(1,0,0);ticks(110);
        assert(cancels344==2 && !camera_active() && drops==1 && loads==1);
        puts("PASS 347 missed first cancel, no repeats after EXIT");desktop_stop();return 0;
    }
    if(getenv("EDGE346")){
        desktop_event(EV_TAKE_PHOTO);ticks(2);assert(!cancels344);
        desktop_event(EV_LAUNCHFOCUSEDAPP);
        extern void mg_pause(int);
        if(getenv("HOLD346"))mg_pause(1);
        desktop_event(EV_TAKE_PHOTO);desktop_event(EV_TAKE_PHOTO);
        if(getenv("HOLD346")){
            desktop_advance(600000);ticks(3);assert(!cancels344);mg_pause(0);
        }
        ticks(3);assert(!desktop_wait_jobs(2000));
        assert(cancels344==1 && !loads && !drops);
        back=1;expected=0x92345ABCu;scenario=17;
        desktop_event(EV_EXIT);desktop_phone(1,0,0);ticks(110);
        assert(cancels344==1 && !camera_active() && drops==1 && loads==1);
        puts("PASS 346 shutter before album publication");desktop_stop();return 0;
    }
    if(getenv("SAFE340")){
        desktop_event(EV_LAUNCHFOCUSEDAPP);
        back=1;expected=0x92345ABCu;scenario=17;
        extern void mg_pause(int);
        extern void mg_gate321(int);
        for(int p=0;p<3 && !cancels344;p++){ticks(1);assert(!desktop_wait_jobs(2000));}
        if(!getenv("SHIFT340"))assert(cancels344==1);
        ticks(6);
        if(!getenv("SHIFT340"))assert(cancels344>=2);
        ticks(16);assert(!desktop_wait_jobs(2000));
        int before344=cancels344;
        assert(getenv("SHIFT340")?before344==0:before344>0);
        for(int p=0;p<2;p++){
            mg_pause(1);desktop_advance(360000);ticks(12);
            assert(cancels344==before344);
            mg_gate321(1);mg_pause(0);ticks(12);
            assert(cancels344==before344);
            mg_gate321(0);ticks(25);assert(!desktop_wait_jobs(2000));
            assert(getenv("SHIFT340")?!cancels344:cancels344>before344);
            before344=cancels344;
        }
        printf("PASS 344 repeated pause and resume requests=%d\n",before344);
        assert(camera_active() && !drops && !loads && !background_calls);
        if(!getenv("NOEXIT340")){
            desktop_event(EV_EXIT);desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);
            ticks(10);assert(camera_active() && !drops && !loads && !background_calls);
        }
        desktop_phone(1,0,0);ticks(110);
        assert(cancels344==before344);
        assert(!camera_active());
        if(getenv("NOEXIT340") || getenv("SHIFT340"))assert(!drops && !loads && access(PHOTO,F_OK));
        else assert(drops==1 && releases==1 && loads==1 && !back && !access(PHOTO,F_OK));
        printf("PASS 340 exit=%d burst=%d shift=%d drops=%d\n",!getenv("NOEXIT340"),!!getenv("BURST340"),!!getenv("SHIFT340"),drops);
        desktop_stop();return 0;
    }
    for(int round=0;round<=repeat;round++){
        if(getenv("EDGE334")){
            extern void mg_pause(int);
            int before=background_calls;
            mg_pause(1);desktop_advance(100);
            desktop_event(EV_LAUNCHFOCUSEDAPP);
            assert(camera_active());
            mg_pause(0);ticks(4);mg_pause(1);desktop_advance(360000);
            assert(camera_active() && before==background_calls && !loads && !drops);
            mg_pause(0);ticks(20);
            if(!cancel && strcmp(test,"session")){
                desktop_event(EV_EXIT);desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);
            }
            assert(camera_active());
        }else if(strcmp(test,"no-launch"))desktop_event(EV_LAUNCHFOCUSEDAPP);
        if(getenv("CACHE351"))ticks(5);
        if(!strcmp(test,"late-hide")){
            extern void mg_pause(int);
            ticks(45);mg_pause(1);desktop_advance(360000);
            assert(camera_active());mg_pause(0);
            puts("PASS 284 camera remains armed during six minute pause");
        }
        if(!strcmp(test,"delayed")){
            ticks(180);desktop_event(EV_EXIT);ticks(10);
            assert(camera_active() && !background_calls && !drops);
            back=1;expected=0x92345ABCu;scenario=17;
        }
        if(!strcmp(test,"empty")){
            desktop_event(EV_EXIT);ticks(10);desktop_phone(1,0,0);ticks(60);
            assert(!camera_active() && !drops && !loads);break;
        }
        if(cancel || !strcmp(test,"session")){
            if(!strcmp(test,"session"))desktop_game(2,"01.002.001");
            desktop_phone(1,0,0);ticks(2);assert(!loads && !drops);break;
        }
        if(!getenv("EDGE334") && strcmp(test,"delayed"))desktop_event(EV_EXIT);
        desktop_phone(1,0,0);desktop_phone(0,0,0);
        if(!strcmp(test,"late-hide")){
            extern void mg_pause(int);
            int before=background_calls;
            mg_pause(1);desktop_advance(900000);ticks(10);
            assert(camera_active() && before==background_calls);
            mg_pause(0);
            puts("PASS 288 hidden camera suspended without polling for 15 minutes");
        }
        if(!strcmp(test,"late-hide")){
            assert(!desktop_wait_jobs(2000));ticks(2);
            assert(camera_active());
            puts("PASS 340 resumed after pause during exit");
        }
        ticks(12);
        if(!strcmp(test,"session"))desktop_game(2,"01.002.001");
        if(!strcmp(test,"relaunch"))desktop_event(EV_LAUNCHFOCUSEDAPP);
        if(cancel){desktop_event(EV_EXIT);ticks(30);}
        back=1;expected=0x92345ABCu;scenario=17;
        if(changed)fixture(0x12345679);
        ticks(110);
        if(full || cancel || !strcmp(test,"relaunch") || multiple || !strcmp(test,"no-launch") || !strcmp(test,"session")){
            assert(!drops && !loads);
            break;
        }
        assert(loads==1 && releases==1 && background_calls);
        assert(drops==(!changed && !corrupt));
        desktop_phone(1,1,1);ticks(11);
        assert(s->ints[INT_PERSONAL]==1);
        assert(!strcmp(s->texts[TXT_CAPTION],"Custom photo"));
        uint32_t fields[7];
        FILE *fp=fopen(PHOTO,"rb");
        assert(fp && fread(fields,1,sizeof fields,fp)==sizeof fields && !fclose(fp));
        assert(fields[1]==(changed?0x12345679u:corrupt?0x12345678u:0x92345ABCu));
        assert(fields[2]==5 && fields[3]==6 && fields[4]==3 && fields[5]==4 && fields[6]==0x893F984Bu);
        if(!strcmp(test,"replace")){
            fp=fopen(PHOTO ".bak","rb");
            assert(fp && fread(fields,1,sizeof fields,fp)==sizeof fields && !fclose(fp));
            assert(fields[1]==0x12345678u);
        }
        if(repeat && !round){ desktop_event(EV_MG_CAMERA_ROW);desktop_event(EV_CAMERA);ticks(6);
            assert((s->ints[INT_STAGE]==2)==1);
            drops=loads=releases=polls=0;
        }
    }
    desktop_stop();printf("PASS camera %s\n",test);
    return 0;
}
