#include <assert.h>
#include <unistd.h>
#include <stdatomic.h>
static atomic_int hide_index;
static void pause_mock_read(int point){
    if(atomic_load(&hide_index)!=point)return;
    atomic_store(&hide_index,2);
    while(atomic_load(&hide_index)==2)usleep(1000);
}
#include <stdlib.h>

#include <stdio.h>
#include <string.h>
#include "phone_desktop.h"
#include "app_gen.h"
#include "verified.h"
#include "child_profile.h"
#include "item293.h"
static uint32_t cmp_area[64],mock_rows[3][48][16];
int hints_test309;
static int item_calls,variant293,fast_test,probe298,samples298;
static const int sequence295[]={0,1,2,3,4,8,9,5,6,7};
#define CMP_PAGE 0x3000
static int injected=PHONE_NATIVE_TIMEOUT;
static unsigned startup_delay;
static int mismatch,wrong,calls,reads,fail,ioerr,mode;
static uint32_t mem[11][512];
static int resets,allocs,fault_stage,page_reads;
static uint64_t addr(int i){return 0x1000+256*i;}
uint64_t fake_alloc(const char *tag,uint32_t n){
    if(!strcmp(tag,"mg293cmp")){assert(n==256);return CMP_PAGE;}
    if(!allocs)assert(calls==2);
    assert(n==3056);
    assert(!strcmp(tag,"mg370a"));allocs++;
    return mode==1?0:addr(0)+(mode==2)+(mode==26?16:0)-(mode==2 || mode==26?0:96);
}
uint64_t fake_sym(const char *s) {
    if(!strcmp(s,"PLAYER_PED_ID")) return PED_ANCHOR;
    return wrong?0:KEY_ANCHOR;
}
const char *test_expected(unsigned i){
    static const char *hashes[]={
        "b393978842a0fa3d3e1470196f098f473f9678e72463cb65ec4ab5581856c2e4",
        "4beb641f77c3df2749a5dffc0a23f4270dc4b94e1e940287fc3ebfa05b720662",
        "5c55c8f4db4010ba9203d83536d0609856af8c847ac039e37e7dde8fbd574b61",
        "38723a2e5e8a17aa7950dc008209944e898f69a7bd10a23c839d341e935fd5ca",
        "7c4c2b940c41426e36a4cf6c83afababacfb8bb1a1dc39162a95bb812e1d109f",
    };
    return mismatch==(int)i+1?"":hashes[i];
}
static int opens,closes,active,writes;
int reject322=-1;
static int cancel322;
static int cancel_item;
int test_interrupted(void){if(cancel322 && calls>=cancel322)return 1;return ((mode==14 || mode==35 || mode==36) && calls>=3)||(mode==15 && calls>=4);}
static uint32_t slot(int i){uint32_t slots[]={0x2255fa35,0x1142580e,0xa772847c,0x7802a00f,0x7802a00f,0x48c26615,0x8d67a626,0xe99f1e83,0x8963c745,0x15fb6b1f};return slots[i];}
int fake_write(uint64_t a,const void *p,uint32_t n){
    if(a==CMP_PAGE+64){assert(n==112 && !active);memcpy(cmp_area+16,p,n);return PHONE_GAME_OK;}
    if(n==4){
        int i=writes++;
        if(fast_test && i>=10)i-=5;
        assert(!active && i<10 && a==addr(i)+160 && !*(const uint32_t*)p);
        if(mode==28)return PHONE_GAME_FAULT;
        if(mode!=29)mem[i][40]=0;
        return PHONE_GAME_OK;
    }
    if(a==addr(10)+160){
        assert(!active && n==16 && (closes==10 || (fast_test && closes==7)));
        if(mode==61)return PHONE_GAME_FAULT;
        memcpy(mem[10]+40,p,n);
        if(mode==62)mem[10][40]^=1;
        return PHONE_GAME_OK;
    }
    if(a==addr(10)+64){
        if(!active && (closes==10 || (fast_test && closes==7)) && mode==63)return PHONE_GAME_FAULT;
        assert((active || (closes==10 || (fast_test && closes==7))) && n==64);
        uint32_t zero[16]={0};
        assert(!memcmp(p,zero,64));resets++;
        if(mode==24)return PHONE_GAME_FAULT;
        memcpy(mem[10]+16,p,64);
        if(mode==25)mem[10][16]=1;
        return PHONE_GAME_OK;
    }
    int i=writes++;
    if(fast_test && i>=10)i-=5;
    assert(!active && i<10 && n==64 && a==addr(i)+64);
    const uint32_t *f=p;
    for(int j=0;j<16;j++)assert(f[j]==(j==1?slot(i):j>=9 && j<=12?0:UINT32_MAX));
    if(mode==3)return PHONE_GAME_FAULT;
    memcpy(mem[i]+16,p,n);
    if(mode==4)mem[i][16]=0;
    return PHONE_GAME_OK;
}
static int read_sample(uint64_t a,void *b,uint32_t n){
    if(a==CMP_PAGE){assert(n==256);memcpy(b,cmp_area,n);return PHONE_GAME_OK;}
    if(a==ITEM_QUERY){assert(n==ITEM_SIZE);memset(b,variant293==5,n);return PHONE_GAME_OK;}
    for(int i=0;i<11;i++)if(a==addr(i)){
        assert(n==256);
        if(i==0 && fault_stage && ++page_reads==fault_stage+1)mem[0][9]=42;
        memcpy(b,mem[i]+(a-addr(i))/4,256);
        if(probe298 && i==7 && writes==8){
            samples298++;
            if(samples298==1 || probe298==2 || (probe298==3 && samples298==3))
                ((uint32_t*)b)[40]=7;
            if(probe298==4 && samples298==2)return PHONE_GAME_FAULT;
        }
        return mode==12 && active?PHONE_GAME_FAULT:PHONE_GAME_OK;
    }
    assert((a==STORY_QUERY && n==160)||(a==OPEN_QUERY && n==608)||
           (a==CHILD_QUERY && n==464)||(a==ROW_QUERY && n==448)||(a==CLOSE_QUERY && n==128));
    reads++;memset(b,0,n);
    return ioerr?PHONE_GAME_FAULT:PHONE_GAME_OK;
}
static int query(uint64_t fn,const uint64_t *a,int argc,uint64_t ret[3],unsigned flags){
    int i=opens;
    if(fast_test && fn==OPEN_QUERY)i=sequence295[opens];
    unsigned seconds=fn==STORY_QUERY?(flags>>8)&255:4;
    unsigned budget=fn==STORY_QUERY && a[0]==JASON_KEY?15:5;
    assert(seconds==4 || seconds==budget);
#ifdef AUTO_SEARCH_TEST
    if(fn==STORY_QUERY)assert(seconds==((mode>=40)?4:budget));
#endif
    int independent=((fn==ROW_QUERY || fn==CHILD_QUERY) && mode<40) || fn==CLOSE_QUERY || (fn==STORY_QUERY && seconds==budget);
    assert(flags==(0x40u|PHONE_NATIVE_WAIT(seconds)|(independent?PHONE_NATIVE_ANY_TIME:0)));
    if(fn==STORY_QUERY && independent)assert(phone_shown()==1);
    calls++;
    if(fn==ITEM_QUERY){
        assert(!active && (closes==10 || (fast_test && closes==7)) && argc==4 && a[0]==100 && a[1]==CMP_PAGE+160 &&
               a[2]==CMP_PAGE+64 && !a[3] && phone_shown()==1);
        item_calls++;
        if(cancel_item && item_calls==cancel_item)cancel322=calls;
        if(variant293==6)return PHONE_NATIVE_TIMEOUT;
        if(variant293==10){ret[0]=0;return PHONE_NATIVE_OK;}
        if(fast_test){
            int g=cmp_area[42]-0x1234;
            int k=cmp_area[43]-0x5678;
            assert(g>=0 && g<3 && k>=0 && k<8);
            uint32_t *p=mock_rows[g][k];
            memcpy(p,cmp_area+40,16);
            p[4]=g==2?0x100u+(unsigned)k:0x893f984b;p[9]=slot(5+g);
            p[5]=g==2?1:0x80000000;p[7]=g==2?13:p[2]+1;p[8]=g==2?101:p[3];
            if(g==2 && (getenv("MG_MULTI")?k>=6:k==(getenv("MG_IMPOUND")?7:1)) && getenv("MG_SPLIT"))p[8]=102;
        }
        for(int g=0;g<3;g++)for(int j=0;j<48;j++){
            if(memcmp(cmp_area+40,mock_rows[g][j],16))continue;
            memcpy(cmp_area+16,mock_rows[g][j],64);
            if(variant293==11)cmp_area[0]^=1; // changed guard outside the result
            if(g==2 && variant293>=1 && variant293<=4)
                cmp_area[16+((int[]){0,3,4,5,9})[variant293]]^=1;
            if(variant293==7 && g==0)cmp_area[24]^=1;
            if(variant293==8 && g==1)cmp_area[20]^=1;
            if(variant293==9 && g==1)cmp_area[24]=0x5678+1;
            ret[0]=1;return PHONE_NATIVE_OK;
        }
        ret[0]=0;return PHONE_NATIVE_OK;
    }
    if(fn==STORY_QUERY){
        assert(calls<=2 && argc==1 && a[0]==(calls==1?JASON_KEY:LUCIA_KEY));
        if(calls==1 && startup_delay>=seconds)return PHONE_NATIVE_TIMEOUT;
        ret[0]=mode==13?17:99+calls;
    }else if(fn==CHILD_QUERY){
        assert(argc==4 && !active && (closes==10 || (fast_test && closes==7)) && a[0]==100 && a[1]==addr(10)+160);
        assert(a[2]<(getenv("MG309_ROOT")?22:19) && a[3]==addr(10)+64);
        uint32_t *p=mem[10]+16;
        const uint32_t parent[]={1,0,13,getenv("MG_MULTI") && mem[10][43]==102?102:101};
        assert(!memcmp(mem[10]+40,parent,16));
        unsigned key=(getenv("MG309_ROOT")?21:18)-a[2];
        if(getenv("MG309_SWAP") && (key==2 || key==3))key=5-key;
        if(mode==42 || mode==43){
            // Synthetic IDs arranged to replay the two PS5 garage lists.
            static const unsigned order[]={8,9,10,11,12,13,14,15,16,17,18,6,0,7,1,2,5,4,3};
            key=order[a[2]];
        }
        if(mode==53 && key==2)key=3;
        if(mode==54 && key==2)key=42;
        p[0]=0x80000000;p[2]=0x1236;p[3]=0x5678+key;p[4]=0x100+key;
        memcpy(p+5,parent,16);
        if(hints_test309)p[9]=(getenv("MG311_BAD") && key==3)?1:slot(7);
        if(mode==55)p[6]=1;
        if(mode==56 && key==2)p[4]++;
        if(mode==57)p[16]=1;
        if(a[2]==16)pause_mock_read(1);
        if(a[2]==18)pause_mock_read(3);
        ret[0]=1;
    }else if(fn==OPEN_QUERY){
        assert(!active && i<10 && argc==3 && a[0]==100u+(i==4 || i==9) && a[1]==addr(i)+64 && a[2]==addr(i)+160);
        if(mode==5){ret[0]=UINT64_MAX;return PHONE_NATIVE_OK;}
        if(calls==fail)return PHONE_NATIVE_TIMEOUT;
        active=1;opens++;
        const unsigned counts[]={7,1,0,1,1,33,19,20,1,1};
        mem[i][40]=(getenv("MG_ONLY_DEPOT") && i>=8)?0:counts[i]; if((i==3||i==4) && getenv("MG311_TWO"))mem[i][40]++;
        if(!i && getenv("MG312_ONE"))mem[i][40]=2;
        if(!i && getenv("MG309_LESS"))mem[i][40]--;
        if(mode==48 && i==6)mem[i][40]=49;
        ret[0]=(i%2)*4;
    }else{
        i--;
        if(fast_test)i=sequence295[i];
        assert(active && a[0]==(i%2)*4u);
        if(fn==ROW_QUERY){
            if(!i && a[1]==2)pause_mock_read(4);
            assert(argc==3 && a[1]<(i>=5?48:8) && a[2]==addr(10)+64);
            uint32_t *p=mem[10]+16;
            static const uint32_t keys[]={0x893f984b,0x9414ceb9,0xb52a3f73,0xf44e8ee3,0x4aa25307,0xe373055e,0xff93b502,0x207709b7,0x8c1c772f,0x381809f8};
            const int order[]={2,0,3,4,5,6,7};
            int idx=i==0?order[a[1]]:i==1?1:i==8?8:i==9?9:0;
            if(!i && a[1]==1 && getenv("MG312_ONE"))idx=5;
            p[0]=1;p[2]=13;p[3]=20+idx;p[4]=keys[idx];p[9]=slot(i);
            // Sultan precedes Tulip in this order. The alternate copy has a different GUID.
            if(mode==44 && i==0 && idx==7)p[4]=keys[6];
            if(mode==46 && i==0 && idx==6)p[4]=keys[7];
            if(mode==45 && i==0 && idx==6)p[2]+=1;
            p[10]=(idx==(mode==42?6:mode==43 || mode==41?9:1) || idx==5);
            p[5]=0x80000000;p[7]=0x1234;p[8]=0x5678+idx;
            if(getenv("MG309_MORE"))p[10]=(idx==9 || idx==5);
            if(getenv("MG_ONLY_DEPOT") || getenv("MG_ONLY_GARAGE"))p[10]=0;
            if(getenv("MG_IMPOUND"))p[10]=idx==1 && !getenv("MG_NO_ACTIVE");
            if(mode==58 && idx==2)p[8]=0x5678;
            if(i>=3 && i<=4)p[7]=0x3456;
            if(i>=5 && i<8){
                unsigned key=i==6?18-a[1]:a[1];
                p[0]=0x80000000;p[2]=0x1234+i-5;p[3]=0x5678+key;
                p[7]=p[2]+1;p[8]=p[3];
                if(mode==47 && i==6)p[1]=1;
                if(mode==49 && i==6 && a[1]==10)p[3]=0x567a;
                if(mode==50 && i==7 && a[1]==2)p[1]=2;
            }
            if(i==7){
                p[4]=0x100+a[1];
                p[5]=1;p[7]=13;p[8]=101;
                if((getenv("MG_MULTI")?a[1]>=6:a[1]==(getenv("MG_IMPOUND")?7:1)) && getenv("MG_SPLIT"))p[8]=102;
            }
            if(i==3 || i==4){
                p[3]=101+a[1];p[4]=getenv("MG_UNKNOWN_ROOT")?88:0xbad2e902u;
                if(getenv("MG_ONLY_DEPOT"))p[4]=0xf773fc77u;
                if(getenv("MG_IMPOUND"))p[4]=a[1]?0xf773fc77u:0xbad2e902u;
                p[14]=getenv("MG309_ROOT")?22:19;
                if(i==4 && mode==51)p[1]=1;
                if(i==4 && mode==52)p[14]=20;
            }
            if(i>=5 && i<=7)memcpy(mock_rows[i-5][a[1]],p,64);
            ret[0]=mode==10?0:1;
        }else{
            assert(fn==CLOSE_QUERY && argc==1);
            active=0;closes++;ret[0]=(mode==11 || mode==35)?0:1;
            if(mode==36)mem[10][16]^=1;
        }
    }
    return calls==fail?injected:PHONE_NATIVE_OK;
}
static void resume_scan(int m){
    resets=0;mode=m;calls=opens=closes=active=writes=0;
}
static void prepare(int m){
    resume_scan(m);allocs=0;
    memset(mem,0,sizeof mem);
}
static void press(int ev) {
    desktop_event(ev);
    assert(!desktop_wait_jobs(2000));
    desktop_advance(1);
}
#ifdef AUTO_SEARCH_TEST
static void check_first_load(void){
    int elapsed=0;
    do{
        desktop_advance(90);assert(!desktop_wait_jobs(2000));elapsed+=90;
    }while(elapsed<1440 && desktop_screen()->ints[INT_SLOT]>=273);
    printf("PASS simulated first load %d ms\n",elapsed);
    if(fault_stage){
        assert(calls==2 && !opens && writes==fault_stage-1 && mem[0][9]==42);
        assert(!strcmp(desktop_screen()->texts[TXT_STATUS],
                      fault_stage==1?"P01 before - restart GTA":"P01 after - restart GTA"));
        printf("PASS workspace change stage %d\n",fault_stage);
        return;
    }
    if(probe298){
        assert(samples298==((probe298==1 || probe298==3)?3:2));
        if(probe298!=1){
            assert(writes==8 && closes==5 && opens==5 && !item_calls);
            assert(!desktop_screen()->ints[INT_READY]);
            assert(!strcmp(desktop_screen()->texts[TXT_STATUS],"P08 after - restart GTA"));
            printf("PASS 298 P08 rejected case %d without rewrite\n",probe298);
            desktop_stop();exit(0);
        }
        assert(writes==10 && calls==65);
        puts("PASS 298 P08 two clean reads, no extra write or native call");
    }
    if(!fast_test)assert(calls==125);
#ifndef BASELINE_TIMING
    assert(elapsed>=750 && elapsed<900);
#endif
}
#endif
int main(void) {
    hints_test309=getenv("MG309_HINT")!=NULL;
    desktop_start();
    desktop_caps(PH_CAP_EXT|PH_CAP_SHOWN|PH_CAP_NATIVE);
    desktop_game_calls((struct desktop_game_calls){.read=read_sample,.native=query});
#ifdef AUTO_SEARCH_TEST
    desktop_game(1,"01.002.001");prepare(0);
    if(getenv("MG298_PAGE"))probe298=atoi(getenv("MG298_PAGE"));
    if(getenv("MG295_FAST")){fast_test=1;variant293=atoi(getenv("MG295_FAST"));}
    desktop_phone(1,0,0);desktop_advance(1000);assert(!calls);
    if(getenv("EARLY357")){
        int mode=atoi(getenv("EARLY357"));
        desktop_phone(1,1,1);
        desktop_event(EV_MG_GARAGE_FOCUS);
        for(int i=0;i<4;i++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        assert(calls==2 && !writes && !desktop_screen()->ints[INT_READY]);
        if(mode==1){
            desktop_phone(1,0,0);desktop_advance(500);
            assert(calls==2 && !writes);
            desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
        }else if(mode==2){
            extern void mg_pause(int);
            mg_pause(1);desktop_advance(60000);mg_pause(0);
            assert(calls==2 && !writes);
        }
        if(mode)calls=0; // The fixture numbers native calls per scan.
        for(int i=0;i<40;i++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        assert(calls==125 && desktop_screen()->ints[INT_READY]);
        printf("PASS 357 entry mode=%d calls=%d\n",mode,calls);
        desktop_stop();return 0;
    }
    if(getenv("SUN_COLD_HIDE")){
        int point=atoi(getenv("SUN_COLD_HIDE"));
        for(int pass=0;pass<(point==4?2:1);pass++){
            atomic_store(&hide_index,point);
            desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
            for(int i=0;i<30 && atomic_load(&hide_index)!=2;i++){
                desktop_advance(60);desktop_wait_jobs(50);
            }
            assert(atomic_load(&hide_index)==2);
            desktop_phone(1,0,0);
            atomic_store(&hide_index,0);
            assert(!desktop_wait_jobs(2000) && !active && opens==closes);
            if(point==3)desktop_advance(50);
            resume_scan(0);
        }
        if(getenv("SUN_COLD_CHANGED"))mem[0][40]++;
        desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
        for(int i=0;i<50;i++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        if(getenv("SUN_COLD_CHANGED")){
            assert(!desktop_screen()->ints[INT_READY] && !writes && !opens);
            puts("PASS changed cold workspace rejected before writes");
            desktop_stop();return 0;
        }
        assert(desktop_screen()->ints[INT_READY] && calls==65 && opens==closes);
        printf("PASS cold cancellation point=%d followed by fresh garage\n",point);
        desktop_stop();return 0;
    }
    if(getenv("COLD322")){
        reject322=atoi(getenv("COLD322"))?EV_VERIFY:EV_READ_IDS;
        desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
        for(int i=0;i<8;i++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        assert(!calls && !writes);
        reject322=-1;
        for(int i=0;i<36;i++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        assert(calls==125 && desktop_screen()->ints[INT_READY]);
        puts("PASS 322 cold local refusal and one clean scan");
        desktop_stop();return 0;
    }
    if(getenv("MG297_BUSY")){
        desktop_event(EV_CAMERA);desktop_phone(1,1,1);
        for(int frame=0;frame<100;frame++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        assert(!calls && !writes);
        puts("PASS 319 cold camera focus without garage calls");
        desktop_phone(1,0,0);
    }
    desktop_event(EV_MG_GARAGE_FOCUS);
    desktop_phone(1,1,1);
    for(int i=0;i<1;i++){desktop_advance(90);assert(!desktop_wait_jobs(2000));}
    assert(desktop_screen()->ints[INT_SLOT]>=273);
    desktop_phone(1,0,0);desktop_advance(500);
    assert(desktop_screen()->ints[INT_SLOT]<273);
    assert(!calls && !writes);
    desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
    if(getenv("MG149B_FAIL"))fault_stage=atoi(getenv("MG149B_FAIL"));
    assert(desktop_screen()->ints[INT_SLOT]>=273);
    if(getenv("MG289_SLOW")){
        assert(!desktop_wait_jobs(2000));
        desktop_advance(7600);
        const struct desktop_screen *sc=desktop_screen();
        assert(sc->ints[INT_SLOT]>=273 && !sc->ints[INT_READY]);
        desktop_event(EV_NEXT);
        for(int i=0;i<4;i++){assert(!desktop_wait_jobs(2000));desktop_advance(50);}
        assert(sc->ints[INT_SLOT]==4 && sc->ints[INT_READY] && calls==125);
        puts("PASS 289 cold start longer than six seconds, ready after preview");
        resume_scan(43);fail=2;injected=PHONE_NATIVE_BUSY;
        extern void mg_pause(int);
        desktop_phone(0,0,0);desktop_phone(1,1,1);
        mg_pause(1);desktop_advance(60000);mg_pause(0);
        desktop_advance(300);assert(!desktop_wait_jobs(2000));desktop_advance(10);
        assert(sc->ints[INT_SLOT]>=273 && calls==2);
        desktop_event(EV_NEXT);desktop_event(EV_MG148_BEGIN);
        fail=0;resume_scan(43);desktop_advance(1040);
        for(int i=0;i<4;i++){assert(!desktop_wait_jobs(2000));desktop_advance(50);}
        assert(sc->ints[INT_SLOT]<273 && sc->ints[INT_READY] && calls);
        puts("PASS 289 retry after pause survives early navigation");
        resume_scan(43);
        desktop_phone(0,0,0);desktop_phone(1,1,1);desktop_advance(300);
        assert(!desktop_wait_jobs(2000) && calls);
        // Finish the worker but delay its UI callback across another opening.
        desktop_phone(1,0,0);desktop_phone(1,1,1);
        assert(sc->ints[INT_SLOT]>=273);
        desktop_advance(350);
        assert(sc->ints[INT_SLOT]>=273 && !sc->ints[INT_READY]);
        resume_scan(43);
        for(int i=0;i<24;i++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        assert(sc->ints[INT_SLOT]<273 && sc->ints[INT_READY] && calls==125);
        puts("PASS 322 stale completed scan revalidated on a new visit");
        desktop_stop();return 0;
    }
    check_first_load();
    if(getenv("MG_ONLY_DEPOT") || getenv("MG_ONLY_GARAGE")){
        const struct desktop_screen *sc=desktop_screen();
        int depot=!!getenv("MG_ONLY_DEPOT");
        assert(opens==7 && closes==7 && item_calls==24);
        for(int i=0;i<(depot?8:10);i++){
            int choice=depot?(i?529+i:2):321+i;
            assert(sc->ints[INT_READY] && sc->ints[INT_CHOICE]==choice);
            press(EV_NEXT);
        }
        assert(sc->ints[INT_CHOICE]==(depot?2:321));
        printf("PASS no active vehicles, only %s\n",depot?"impound":"garage");
        desktop_stop();return 0;
    }
    assert(desktop_screen()->ints[INT_SLOT]==(getenv("MG149B_FAIL")?0:4));
    puts("PASS 204 loading, back, reopen, first vehicle");
    if(fault_stage)return 0;
    const struct desktop_screen *s=desktop_screen();
    if(getenv("MG_UNKNOWN_ROOT")){
        assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==32);
        puts("PASS unknown storage stays manual");
        desktop_stop();return 0;
    }
    if(getenv("MG_SPLIT")){
        int scans=getenv("MG_IMPOUND")?7:10;
        assert(item_calls==(getenv("MG_NO_ACTIVE")?24:21) && opens==scans && closes==scans && !active);
        int stored=getenv("MG_NO_ACTIVE")?10:getenv("MG_IMPOUND")?9:8;
        int sultan=0,dominator=0;
        int garage=stored-(getenv("MG_MULTI")?2:1);
        int base=getenv("MG_MULTI")?2048+garage*32+1:garage*32-15;
        for(int i=0;i<10;i++){
            int want=getenv("MG_IMPOUND")?(i>=stored?1:i==garage?2:i>garage?530:base+i):(i<stored?32:529);
            assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==want);
            assert(!strcmp(s->texts[TXT_R1],"Impounded")==!!(getenv("MG_IMPOUND") && i>=garage && i<stored));
            if(getenv("MG_IMPOUND")){
                assert((want==2)==!strcmp(s->texts[TXT_R0],"Sultan"));
                sultan+=!strcmp(s->texts[TXT_R0],"Sultan");
                dominator+=!strcmp(s->texts[TXT_R0],"Dominator");
                press(EV_MG148_BEGIN);
                assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==want);
            }
            press(EV_NEXT);
        }
        assert(s->ints[INT_CHOICE]==(getenv("MG_IMPOUND")?base:32));
        if(getenv("MG_IMPOUND"))assert(sultan==1 && dominator==1);
        printf("PASS split collections active=%d stored=%d section routing\n",10-stored,stored);
        desktop_stop();return 0;
    }
    if(fast_test){
        assert(!strcmp(s->texts[TXT_COUNTER],getenv("MG312_ONE")?"Car 1 of 5":getenv("MG309_LESS")?"Car 1 of 9":"Car 1 of 10") && s->ints[INT_READY]);
        assert(s->ints[INT_CHOICE]==(getenv("MG312_ONE")?97:getenv("MG309_LESS")?225:257) && !active && opens==closes);
        if(hints_test309){
            int want=atoi(getenv("MG309_HINT"));
            int ordinary=getenv("MG312_ONE")?1:getenv("MG309_LESS")?5:getenv("MG309_MORE")?7:6;
            int bad=getenv("MG311_BAD")!=NULL || getenv("MG312_STALE")!=NULL;
            int hot=want==52 || want==47 || want==56 || want==54 || getenv("MG309_SWAP");
            int skip=hot?ordinary-1:0;
            assert(calls==(bad?157:want-skip) && item_calls==ordinary*3-skip && closes==(bad?10:7));
            printf("PASS 309 fresh process calls=%d\n",calls);
            desktop_stop();return 0;
        }
        if(!variant293)assert(calls==65 && item_calls==18 && closes==7);
        else assert(closes==10 && calls==125+item_calls+(variant293==2?19:0));
        printf("PASS 295 cold variant=%d calls=%d targeted=%d\n",variant293,calls,item_calls);
        if(getenv("SUN_ISOLATE")){
            assert((variant293==6 || variant293==11) && item_calls==1 && cmp_area[40]);
            assert(cmp_area[0]==(variant293==11));
            uint32_t saved[64];memcpy(saved,cmp_area,sizeof saved);
            variant293=item_calls=0;resume_scan(42);
            desktop_phone(0,0,0);desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
            for(int frame=0;frame<32;frame++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
            assert(!item_calls && calls==125 && s->ints[INT_READY]);
            assert(!memcmp(saved,cmp_area,sizeof saved));
            puts("PASS ambiguous lookup left untouched on next garage scan");
            desktop_stop();return 0;
        }
        if(getenv("SUN_INTERRUPT")){
            static const uint32_t zero[64];
            for(int round=0;round<2;round++){
                cancel322=item_calls=0;resume_scan(42);cancel_item=round?0:4;
                desktop_phone(0,0,0);desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
                for(int frame=0;frame<32;frame++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
                if(!round)assert(item_calls==4 && !active && opens==closes);
                assert(!memcmp(cmp_area,zero,sizeof zero));
            }
            assert(item_calls==18 && calls==65 && s->ints[INT_READY]);
            puts("PASS interrupted fourth lookup leaves next refresh on fast route");
            desktop_stop();return 0;
        }
        if(!variant293){
            for(int quote=0;quote<2;quote++){
                int before=calls;
                desktop_phone(1,0,0);
                if(quote){
                    desktop_event(EV_LAUNCHFOCUSEDAPP);
                    desktop_event(EV_EXIT);desktop_event(EV_EXIT);
                }
                desktop_event(PHONE_EV_PAGE(0));
                desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
                for(int frame=0;frame<32;frame++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
                assert(calls==before && s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
            }
            puts("PASS 297 fast snapshot reused on Home and two EXIT events");
            // Closed phone, one EXIT, interrupted CAMERA visit, then an invalid targeted slot.
            for(int step=0;step<4;step++){
                item_calls=0;
                variant293=step==3?4:0;
                resume_scan(step==1?43:42);
                if(step==0 || step==3)desktop_phone(0,0,0);
                if(step==1){
                    desktop_phone(1,0,0);desktop_event(EV_LAUNCHFOCUSEDAPP);
                    desktop_event(EV_EXIT);
                }
                if(step==2){
                    desktop_phone(1,0,0);desktop_event(EV_CAMERA);
                    desktop_phone(1,1,1);
                    for(int frame=0;frame<100;frame++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
                    assert(!calls && !item_calls);
                    puts("PASS 319 CAMERA + SHOWN, no garage scan for five seconds");
                    desktop_phone(1,0,0);
                    desktop_event(PHONE_EV_PAGE(0));
                }
                desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
                for(int frame=0;frame<32;frame++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
                int target=step==1?21:step==3?3:18;
                assert(item_calls==target && calls==(step==3?125:47)+target);
                if(!step){assert(s->ints[INT_CHOICE]==257);press(EV_NEXT);press(EV_NEXT);press(EV_NEXT);}
                assert(!active && opens==closes && s->ints[INT_READY] && s->ints[INT_CHOICE]==260);
                printf("PASS 297 return step=%d calls=%d targeted=%d\n",step,calls,item_calls);
            }
            press(EV_PREV);press(EV_PREV);press(EV_PREV);
            if(getenv("MG297_BUSY")){
                variant293=0;item_calls=0;resume_scan(42);fail=57;injected=PHONE_NATIVE_BUSY;
                desktop_phone(0,0,0);desktop_phone(1,1,1);
                for(int frame=0;frame<32;frame++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
                desktop_advance(5000);
                assert(calls==57 && item_calls==18 && closes==7 && !active);
                assert(!s->ints[INT_READY] && !s->ints[INT_CHOICE]);
                puts("PASS 297 busy on child 11 blocks quote without replay");
                desktop_stop();return 0;
            }
        }
        fast_test=0;variant293=0;resume_scan(42);press(EV_UPDATE);desktop_advance(100);
        assert(calls==125 && closes==10 && s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
        desktop_stop();return 0;
    }
    assert(calls==125 && !strcmp(s->texts[TXT_COUNTER],"Car 1 of 10"));
    if(getenv("MG293_COMPARE")){
        assert(!item_calls);
        extern void limits293(void);
        limits293();
        resume_scan(42);press(EV_UPDATE);
        assert(!desktop_wait_jobs(2000));desktop_advance(100);
        assert(item_calls==18 && calls==143 && s->ints[INT_READY]);
        assert(!strcmp(s->texts[TXT_STATUS],"Order verified"));
        int attempts=item_calls;
        desktop_phone(0,0,0);resume_scan(43);desktop_phone(1,1,1);
        desktop_advance(300);
        for(int tick=0;tick<4;tick++){assert(!desktop_wait_jobs(2000));desktop_advance(240);}
        assert(calls==125 && item_calls==attempts && s->ints[INT_READY]);
        puts("PASS 293 six vehicles 18 checks, no added lookups on automatic refresh");
        if(getenv("MUTATE294")){
            variant293=atoi(getenv("MUTATE294"));
            item_calls=0;resume_scan(43);press(EV_UPDATE);desktop_advance(100);
            assert(item_calls && s->ints[INT_READY] && s->ints[INT_CHOICE]==257 && closes==opens);
            assert(!strcmp(s->texts[TXT_STATUS],"Check failed"));
            printf("PASS 294 rejected mutation %d\n",variant293);desktop_stop();return 0;
        }
        for(variant293=0;variant293<=6;variant293++){
            item_calls=0;
            resume_scan(43);press(EV_UPDATE);
            assert(!desktop_wait_jobs(2000));desktop_advance(100);
            int want=variant293==0?21:variant293==5?0:variant293==6?1:variant293==2?21:3;
            assert(item_calls==want && calls==125+want);
            assert(!strcmp(s->texts[TXT_STATUS],variant293?"Check failed":"Order verified"));
            assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==257 && closes==opens);
        }
        variant293=0;item_calls=0;resume_scan(42);press(EV_UPDATE);
        assert(!item_calls && calls==125); // timeout left scratch untrusted
        puts("PASS 293 manual lookup, GUID/item/parent/slot mismatch, profile, timeout, isolated scratch");
        desktop_stop();return 0;
    }
    if(getenv("MG292_MODEL")){
        extern void compare292(int);
        compare292(calls);
        resume_scan(43);press(EV_UPDATE);compare292(calls);
        resume_scan(42);press(EV_UPDATE);compare292(calls);
        desktop_stop();return 0;
    }
    if(getenv("SUN_INDEX_HIDE")){
        for(int early=0;early<3;early++){
            resume_scan(43);
            atomic_store(&hide_index,1);
            desktop_event(EV_UPDATE);
            for(int i=0;i<2000 && atomic_load(&hide_index)!=2;i++)usleep(1000);
            assert(atomic_load(&hide_index)==2);
            desktop_phone(1,1,0);
            desktop_event(EV_LAUNCHFOCUSEDAPP);
            if(early==2)mem[10][0]^=1; // changed guard while query was in flight
            atomic_store(&hide_index,0);
            assert(!desktop_wait_jobs(2000));
            assert(!active && opens==closes);
            if(early==2){
                assert(mem[10][0] && mem[10][40]);
                desktop_advance(1);desktop_phone(1,1,1);desktop_advance(1500);
                assert(!s->ints[INT_READY] && mem[10][0] && mem[10][40]);
                puts("PASS changed index guard preserved, actions remain blocked");
                break;
            }
            assert(!(mem[10][40]|mem[10][41]|mem[10][42]|mem[10][43]));
            if(!early)desktop_advance(1);
            resume_scan(43);
            desktop_event(PHONE_EV_PAGE(0));desktop_phone(1,1,1);
            desktop_event(EV_MG_QUOTE_ROW);
            for(int i=0;i<40;i++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
            assert(calls==125 && s->ints[INT_READY] && opens==closes);
            press(EV_NEXT);assert(s->ints[INT_READY]);
        }
        puts("PASS index hidden mid-read, revalidated on both callback orderings");
        desktop_stop();return 0;
    }
    if(getenv("MG322_RECOVERY")){
        extern void mg_gate321(int);
        for(int k=0;k<4;k++){
            resume_scan(43);
            fail=k==0?1:k==1?2:0;
            injected=k==0?PHONE_NATIVE_TIMEOUT:PHONE_NATIVE_BUSY;
            reject322=k>=2;
            desktop_phone(0,0,0);desktop_phone(1,1,1);
            desktop_advance(300);assert(!desktop_wait_jobs(2000));desktop_advance(5);
            assert(!writes && !opens && calls==fail && !s->ints[INT_READY]);
            mg_gate321(1);press(EV_MG148_BEGIN);desktop_advance(15000);assert(!desktop_wait_jobs(2000));assert(calls==fail);
            fail=0;reject322=k==3;resume_scan(43);mg_gate321(0);
            for(int j=0;j<30;j++){desktop_advance(60);assert(!desktop_wait_jobs(2000));}
            if(k==3){
                assert(!calls && !s->ints[INT_READY]);
                reject322=0;desktop_advance(60000);assert(!desktop_wait_jobs(2000));
                assert(!calls);press(EV_UPDATE);desktop_advance(100);
            }
            assert(s->ints[INT_READY] && calls==125 && opens==closes && !active);
        }
        puts("PASS 322 safe timeout, busy, local refusal, one automatic retry then manual");
        resume_scan(43);cancel322=115;press(EV_UPDATE);
        assert(!active && opens==closes && calls==115 && !s->ints[INT_READY]);
        cancel322=0;resume_scan(43);press(EV_UPDATE);
        assert(calls==125 && s->ints[INT_READY]);
        puts("PASS 322 verified cancellation during index, fresh scan");
        resume_scan(43);cancel322=115;desktop_event(EV_UPDATE);
        assert(s->ints[INT_ADVANCE]==4);
        desktop_event(EV_UPDATE);
        assert(s->ints[INT_ADVANCE]==4);
        puts("PASS 359 repeated refresh keeps the loading screen");
        assert(!desktop_wait_jobs(2000) && !active && opens==closes && calls==115);
        desktop_phone(0,0,0);desktop_phone(1,1,1);
        cancel322=0;resume_scan(43);desktop_advance(100);
        assert(!calls && !s->ints[INT_READY]);
        for(int i=0;i<30;i++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        assert(calls==125 && s->ints[INT_READY] && opens==closes);
        puts("PASS 322 index cancellation plus hidden and shown before callback");
        desktop_stop();return 0;
    }
    if(getenv("MG321_GATE")){
        extern void mg_gate321(int);
        extern void mg_pause(int);
        resume_scan(43);
        desktop_phone(0,0,0);
        mg_gate321(1);
        desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
        desktop_advance(5000);assert(!desktop_wait_jobs(2000));
        assert(!calls && !s->ints[INT_READY]);
        desktop_phone(0,0,0);mg_gate321(0);
        desktop_advance(15000);assert(!desktop_wait_jobs(2000));assert(!calls);
        mg_gate321(1);desktop_phone(1,1,1);desktop_event(EV_MG_GARAGE_FOCUS);
        desktop_advance(5000);assert(!desktop_wait_jobs(2000));assert(!calls);
        mg_pause(1);desktop_advance(60000);mg_pause(0);
        desktop_advance(500);assert(!desktop_wait_jobs(2000));assert(!calls);
        mg_gate321(0);
        for(int i=0;i<32;i++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        assert(calls==125 && s->ints[INT_READY] && !active && opens==closes);
        mg_gate321(1);press(EV_UPDATE);assert(calls==125);
        mg_gate321(0);mg_pause(1);press(EV_UPDATE);assert(calls==125);mg_pause(0);
        puts("PASS 321 suspended return, close while waiting, pause, one refresh, manual guard");
        desktop_stop();return 0;
    }
    if(getenv("SUN_CAMERA_RETURN")){
        extern void test_camera_interval(int,int);
        extern void test_camera_row_active(void);
        extern int camera_completed(void);
        int n=calls,slot=s->ints[INT_SLOT];
        for(int i=0;i<3;i++){
            test_camera_row_active();
            test_camera_interval(1,i==1);
            desktop_phone(1,0,0);
            assert(s->ints[INT_SLOT]>=273);
            desktop_advance(1200);
            desktop_phone(1,1,1);
            if(i==2)desktop_event(EV_MG_GARAGE_FOCUS);
            desktop_event(EV_MG_QUOTE_ROW);
            if(i==2)assert(camera_completed());
            if(i==1){
                desktop_advance(1100);
                assert(s->ints[INT_SLOT]>=273 && !s->ints[INT_READY]);
            }
            test_camera_interval(0,i==1);
            for(int j=0;j<20;j++){
                desktop_advance(50);
                assert(!desktop_wait_jobs(2000));
                if(i!=1 && j<14)assert(s->ints[INT_SLOT]>=273 && !s->ints[INT_READY]);
            }
            assert(s->ints[INT_SLOT]==slot && s->ints[INT_READY] && calls==n);
        }
        puts("PASS camera cancel, delayed import and same-batch focus return");
        desktop_stop();return 0;
    }
    if(getenv("SUN_REOPEN")){
        for(int i=0;i<3;i++){
            int before=calls;
            desktop_phone(1,1,0);
            desktop_advance(100);
            if(i){
                resume_scan(43);
                desktop_event(EV_LAUNCHFOCUSEDAPP);
            }
            desktop_phone(1,1,1);
            desktop_event(EV_MG_QUOTE_ROW);
            for(int j=0;j<14;j++){
                desktop_advance(50);
                assert(!desktop_wait_jobs(2000));
                assert(s->ints[INT_SLOT]>=273 && !s->ints[INT_READY]);
            }
            for(int j=0;j<50;j++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
            assert(s->ints[INT_SLOT]<273 && s->ints[INT_READY]);
            assert(i ? calls>0 : calls==before);
        }
        puts("PASS rapid reopen preserves splash minimum and returns to a usable card");
        desktop_stop();return 0;
    }
    if(getenv("MG300_ROW")){
        press(EV_NEXT);press(EV_NEXT);
        int n=calls,slot=s->ints[INT_SLOT];
        assert(slot<273 && s->ints[INT_CHOICE]==259);
        for(int i=0;i<3;i++){
            desktop_phone(1,0,0);desktop_advance(1000);
            desktop_event(EV_MG_IDLE_CANCEL);
            desktop_phone(1,1,1);
            assert(s->ints[INT_SLOT]==slot && s->ints[INT_READY] && s->ints[INT_CHOICE]==259);
            desktop_event(EV_CAMERA);desktop_advance(1100);
            desktop_event(EV_MG_IDLE_CANCEL);desktop_event(EV_MG_GARAGE_FOCUS);
            assert(s->ints[INT_SLOT]==slot && calls==n && s->ints[INT_CHOICE]==259);
        }
        for(int i=0;i<2;i++){
            desktop_phone(1,0,0);
            if(i)desktop_event(EV_MG_IDLE_CANCEL);
            desktop_event(PHONE_EV_PAGE(0));
            if(!i)desktop_event(EV_MG_IDLE_CANCEL);
            desktop_phone(1,1,1);
            assert(s->ints[INT_SLOT]>=273 && !s->ints[INT_READY]);
            for(int j=0;j<25;j++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
            assert(s->ints[INT_SLOT]==slot && s->ints[INT_CHOICE]==259 && calls==n);
        }
        puts("PASS 300 internal row remains visible, selection 259, actual page return shows cover");
        desktop_stop();return 0;
    }
    if(getenv("MG296_ROW")){
        int n=calls;
        for(int i=0;i<2;i++){
            desktop_phone(1,i,0);
            assert(s->ints[INT_SLOT]==4 && s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
            desktop_advance(90000);
            assert(s->ints[INT_SLOT]==4 && s->ints[INT_READY] && calls==n);
            desktop_event(EV_MG_GARAGE_FOCUS);
            desktop_phone(1,1,1);
            assert(s->ints[INT_SLOT]==4 && s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
        }
        desktop_phone(1,0,0);
        desktop_event(EV_LAUNCHFOCUSEDAPP);
        assert(s->ints[INT_SLOT]==4 && s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
        desktop_event(EV_EXIT);desktop_event(EV_EXIT);
        desktop_phone(1,1,1);
        assert(s->ints[INT_SLOT]>=273);
        for(int frame=0;frame<24;frame++){desktop_advance(50);assert(!desktop_wait_jobs(2000));}
        assert(s->ints[INT_SLOT]==4 && s->ints[INT_READY] && calls==n);
        puts("PASS 296 quote focus, wait, back, launch and genuine reopen");
        desktop_stop();return 0;
    }
    if(getenv("SUN_ARROWS")){
        extern void mg_pause(int),mg_gate321(int);
        int n=calls;
        assert(s->ints[INT_CHOICE]==257);
        mg_gate321(1);mg_pause(1);
        desktop_event(PHONE_EV_LEFT|EV_NEXT);desktop_event(EV_NEXT);
        desktop_advance(400);mg_pause(0);desktop_advance(50);
        assert(s->ints[INT_CHOICE]==257);
        mg_gate321(0);desktop_advance(100);desktop_advance(100);
        assert(s->ints[INT_CHOICE]==258);
        mg_pause(1);desktop_event(EV_NEXT);desktop_advance(900);mg_pause(0);desktop_advance(100);
        assert(s->ints[INT_CHOICE]==258);
        mg_pause(1);desktop_event(EV_NEXT);mg_pause(0);mg_pause(1);mg_pause(0);desktop_advance(100);
        assert(s->ints[INT_CHOICE]==258);
        mg_pause(1);desktop_event(EV_NEXT);desktop_event(EV_DETAILS);mg_pause(0);desktop_advance(100);
        assert(s->ints[INT_CHOICE]==258);
        mg_pause(1);desktop_event(EV_NEXT);mg_pause(0);
        desktop_event(PHONE_EV_LEFT|EV_NEXT);desktop_advance(100);
        assert(s->ints[INT_CHOICE]==257);
        desktop_event(EV_DETAILS);
        assert(s->ints[INT_ADVANCE]>=6);
        mg_pause(1);desktop_event(EV_NEXT);desktop_advance(370);mg_pause(0);desktop_advance(100);
        assert(s->ints[INT_ADVANCE]>=6);
        desktop_event(EV_MG_RESTORE_BACK);
        assert(s->ints[INT_CHOICE]==258 && calls==n);
        extern int test_pending_arrow(void);
        mg_pause(1);desktop_event(EV_NEXT);
        assert(test_pending_arrow()==EV_NEXT);
        desktop_phone(1,1,0);
        assert(!test_pending_arrow());
        mg_pause(0);desktop_phone(1,1,1);desktop_advance(100);
        assert(!test_pending_arrow());
        puts("PASS deferred arrows on home and details, expiry, replacement, cancellation");
        desktop_stop();return 0;
    }
    if(getenv("MG291_FOCUS")){
        int n=calls;
        desktop_phone(1,1,0);assert(s->ints[INT_SLOT]==4);
        desktop_phone(1,1,1);assert(s->ints[INT_SLOT]==273);
        assert(!desktop_wait_jobs(2000));desktop_advance(650);
        assert(s->ints[INT_SLOT]>=273);
        desktop_event(EV_MG_GARAGE_FOCUS);assert(s->ints[INT_SLOT]==275);desktop_advance(500);
        desktop_event(EV_MG_GARAGE_FOCUS);desktop_advance(230);
        assert(s->ints[INT_SLOT]>=273 && !s->ints[INT_READY]);
        desktop_advance(40);
        assert(s->ints[INT_SLOT]==4 && s->ints[INT_READY] && calls==n);
        desktop_event(EV_MG_GARAGE_FOCUS);
        assert(s->ints[INT_SLOT]==4 && s->ints[INT_READY]);
        desktop_event(EV_DETAILS);
        assert(s->ints[INT_ADVANCE]>=6 && !s->ints[INT_READY]);
        extern void mg_pause(int);
        char saved368[64];
        snprintf(saved368,sizeof saved368,"%.63s",s->texts[TXT_R3]);
        mg_pause(1);desktop_event(EV_MG_RESTORE_BACK);desktop_advance(5000);mg_pause(0);
        desktop_event(EV_UPDATE);desktop_event(EV_RESTORE);desktop_event(EV_CAMERA);
        assert(s->ints[INT_ADVANCE]>=6 && calls==n);
        desktop_event(EV_NEXT);
        assert(s->ints[INT_ADVANCE]>=6);
        desktop_event(PHONE_EV_LEFT|EV_NEXT);
        desktop_advance(800);
        assert(!strcmp(saved368,s->texts[TXT_R3]));
        desktop_event(EV_MG_RESTORE_BACK);
        assert(s->ints[INT_SLOT]==4 && s->ints[INT_READY] && calls==n);
        puts("PASS 368 details, photo and refresh isolation, return to vehicle");
        puts("PASS 291 delayed focus, 750 ms minimum, repeated focus and no extra query");
        desktop_stop();return 0;
    }
    if(getenv("MG290_BOUNCE")){
        resume_scan(43);
        desktop_phone(0,0,0);
        assert(s->ints[INT_SLOT]==4);
        desktop_phone(1,1,1);desktop_advance(180);
        desktop_phone(1,1,0);desktop_advance(1100);
        assert(!desktop_wait_jobs(2000) && !calls && !writes);
        desktop_phone(1,1,1);desktop_advance(270);
        assert(!desktop_wait_jobs(2000));desktop_advance(170);
        assert(!desktop_wait_jobs(2000));desktop_advance(40);
        assert(s->ints[INT_SLOT]>=273 && !s->ints[INT_READY]);
        desktop_advance(550);
        assert(calls==125 && s->ints[INT_READY] && s->ints[INT_SLOT]<273);
        puts("PASS 290 180ms false entry, full reopen, single refresh and minimum cover");
        extern void fixture290_cancel_lookup(void);
        resume_scan(43);
        fixture290_cancel_lookup();
        desktop_advance(190);
        assert(!calls && !s->ints[INT_READY] && s->ints[INT_SLOT]>=273);
        desktop_advance(90);
        for(int tick=0;tick<11;tick++){assert(!desktop_wait_jobs(2000));desktop_advance(75);}
        assert(calls==125 && s->ints[INT_READY] && s->ints[INT_SLOT]<273);
        puts("PASS 290 cancelled read-only lookup revalidated on the next stable entry");
        desktop_stop();return 0;
    }
    if(getenv("MG286_ERROR")){
        int n=atoi(getenv("MG286_ERROR"));
        resume_scan(n);press(EV_UPDATE);
        const char *msg=s->texts[TXT_STATUS];
        assert(strstr(msg,n==61?"I04-G":n==62?"I07-G":"I04-R"));
        assert(!s->ints[INT_READY] && !s->ints[INT_CHOICE] && opens==closes);
        int before=calls;desktop_advance(5000);assert(before==calls);
        printf("PASS 286 %s without replay\n",msg);
        desktop_stop();return 0;
    }
    if(getenv("MG278_PAUSE")){
        extern void mg_pause(int);
        resume_scan(43);fail=0;press(EV_UPDATE);
        assert(s->ints[INT_CHOICE]==257);
        resume_scan(43);fail=1;injected=PHONE_NATIVE_BUSY;
        mg_pause(1);desktop_advance(1000);mg_pause(0);
        press(EV_UPDATE);
        assert(strstr(s->texts[TXT_STATUS],"Resuming refresh"));
        fail=0;resume_scan(43);
        desktop_event(EV_NEXT);
        assert(!s->ints[INT_READY] && !calls);
        desktop_advance(800);assert(!desktop_wait_jobs(2000));desktop_advance(10);
        assert(calls && s->ints[INT_READY] && s->ints[INT_CHOICE]==258);
        press(PHONE_EV_LEFT|EV_NEXT);desktop_advance(3500);
        assert(s->ints[INT_CHOICE]==257);
        puts("PASS 366 retry restores quote on newly selected vehicle");
        for(int i=0;i<4;i++){
            resume_scan(43);
            fail=1+i%2;injected=i<2?PHONE_NATIVE_TIMEOUT:PHONE_NATIVE_BUSY;
            if(i==0){
                desktop_phone(0,0,0);desktop_event(EV_EXIT);desktop_phone(1,1,1);
                desktop_advance(1040);assert(!desktop_wait_jobs(2000));desktop_advance(1);assert(!desktop_wait_jobs(2000));desktop_advance(1);
            }else press(EV_UPDATE);
            assert(calls==fail && !opens && !writes);
            if(!i){
                assert(strstr(s->texts[TXT_STATUS],"Resuming refresh"));
                resume_scan(43);
                desktop_advance(800);assert(!desktop_wait_jobs(2000));desktop_advance(10);
                assert(calls==fail && !opens && !writes);
            }
            assert(strstr(s->texts[TXT_STATUS],"Cached list"));
            assert(!s->ints[INT_READY] && !s->ints[INT_CHOICE] && !s->ints[INT_ADVANCE]);
            press(EV_NEXT);desktop_advance(5000);
            assert(!strcmp(s->texts[TXT_COUNTER],"Car 2 of 10") && calls==fail);
            assert(!s->ints[INT_READY] && !s->ints[INT_CHOICE]);
            press(PHONE_EV_LEFT | EV_NEXT);
            assert(!strcmp(s->texts[TXT_COUNTER],"Car 1 of 10") && calls==fail);
            fail=0;resume_scan(43);
            press(i%2?EV_UPDATE:EV_MG148_BEGIN);
            assert(calls && s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
        }
        resume_scan(43);fail=3;injected=PHONE_NATIVE_TIMEOUT;press(EV_UPDATE);
        assert(!s->ints[INT_READY] && calls==3);
        press(EV_NEXT);
        assert(strstr(s->texts[TXT_STATUS],"blocked"));
        press(EV_UPDATE);assert(calls==3 && !s->ints[INT_READY]);
        puts("PASS 278 paused refresh, both lookups, browse, explicit retry, later timeout protected");
        desktop_stop();return 0;
    }
    if(getenv("MG284_CLOCK")){
        extern void mg_pause(int);
        extern double mg_time(void);
        int before=calls;
        desktop_phone(1,0,0);desktop_event(EV_LAUNCHFOCUSEDAPP);
        desktop_event(EV_EXIT);desktop_event(EV_EXIT);
        double initial=mg_time();
        mg_pause(1);desktop_advance(90000);mg_pause(1);desktop_advance(90000);
        assert(mg_time()-initial<0.001 && mg_time()>=initial-0.001);
        mg_pause(0);desktop_advance(1500);desktop_phone(1,1,1);assert(!desktop_wait_jobs(2000));desktop_advance(1040);
        assert(mg_time()>initial+2 && s->ints[INT_READY] && calls==before);
        resume_scan(43);fail=2;injected=PHONE_NATIVE_BUSY;
        mg_pause(1);mg_pause(0);press(EV_UPDATE);
        assert(calls==2 && !opens && !writes);
        fail=0;resume_scan(43);desktop_advance(1040);assert(!desktop_wait_jobs(2000));desktop_advance(1);assert(!desktop_wait_jobs(2000));desktop_advance(1);
        assert(calls && s->ints[INT_READY]);
        puts("PASS 284 busy on second read after pause, automatic recovery");
        puts("PASS 284 clock and quote return over 180 seconds paused");
        desktop_stop();return 0;
    }
    if(getenv("MG281_RETURN")){
        for(int i=0;i<2;i++){
            press(EV_NEXT);
            int before=calls;
            assert(s->ints[INT_CHOICE]==258+i);
            desktop_phone(1,0,0);desktop_advance(810);
            desktop_event(EV_LAUNCHFOCUSEDAPP);desktop_advance(3700);
            desktop_event(EV_EXIT);desktop_advance(510);desktop_event(EV_EXIT);
            desktop_advance(3790);
            if(!i)desktop_event(PHONE_EV_PAGE(0));
            desktop_phone(1,1,1);
            if(i)desktop_event(PHONE_EV_PAGE(0));
            assert(s->ints[INT_SLOT]>=273 && !s->ints[INT_READY]);
            assert(!desktop_wait_jobs(2000));desktop_advance(980);
            assert(s->ints[INT_SLOT]>=273 && !s->ints[INT_READY]);
            desktop_advance(40);
            assert(s->ints[INT_SLOT]<273);
            assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==258+i);
            desktop_advance(83);desktop_event(EV_MG_GARAGE_FOCUS);
            desktop_advance(6000);
            assert(calls==before && s->ints[INT_READY] && s->ints[INT_CHOICE]==258+i);
        }
        for(int i=0;i<3;i++){
            int before=calls;
            if(!i)desktop_event(EV_EXIT);
            desktop_phone(1,1,0);desktop_advance(15000);
            if(i==1)desktop_event(EV_EXIT);
            if(i!=2){desktop_event(PHONE_EV_PAGE(0));}desktop_event(EV_MG_IDLE_CANCEL);
            desktop_phone(1,1,1);assert(!desktop_wait_jobs(2000));desktop_advance(1200);
            assert(calls==before && s->ints[INT_READY] && s->ints[INT_CHOICE]==259);
        }
        puts("PASS 281 Home reuse with exit before, after or absent");
        puts("PASS 281 repeated quote returns, page zero before and after SHOWN, same row without scan");
        desktop_stop();return 0;
    }
    if(getenv("MG280_RETURN")){
        for(int i=0;i<5;i++){
            int before=calls, reuse=(i==0 || i==3);
            desktop_phone(1,0,0);desktop_advance(i==3?182000:600);
            desktop_event(EV_LAUNCHFOCUSEDAPP);desktop_advance(i==3?600000:2800);
            desktop_event(EV_EXIT);desktop_advance(1800);
            if(i!=2)desktop_event(EV_EXIT);
            if(i==1){desktop_phone(0,0,0);desktop_advance(i==3?182000:600);}
            desktop_advance(i==3?900000:1000);
            if(i==4)desktop_event(EV_EXIT);
            if(!reuse)resume_scan(43);
            desktop_phone(1,1,1);desktop_advance(90);desktop_event(EV_MG_GARAGE_FOCUS);
            assert(s->ints[INT_SLOT]>=273 && !s->ints[INT_READY]);
            if(reuse){assert(!desktop_wait_jobs(2000));desktop_advance(770);}
            if(reuse)assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
            else assert(!s->ints[INT_READY]);
            desktop_advance(900);assert(!desktop_wait_jobs(2000));desktop_advance(1);assert(!desktop_wait_jobs(2000));desktop_advance(1);
            assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
            if(!reuse)assert(calls);else assert(calls==before);
        }
        puts("PASS 287 182s focus, 10min quote, 15min Home, closed phone and invalid exit counts");
        desktop_stop();return 0;
    }
    if(getenv("MG170_INITIAL")){
        assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==257 && s->ints[INT_ADVANCE]==1);
        desktop_advance(46000);
        assert(calls==125 && s->ints[INT_READY]);
        desktop_event(PHONE_EV_HIDDEN);desktop_advance(3000);desktop_event(EV_MG_GARAGE_FOCUS);
        desktop_event(PHONE_EV_SHOWN);assert(!desktop_wait_jobs(2000));desktop_advance(2000);
        assert(calls==125 && s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
        press(EV_MG148_BEGIN);desktop_advance(5000);
        assert(calls==125 && s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
        resume_scan(43);
        desktop_phone(0,0,0);desktop_phone(1,1,1);
        desktop_advance(1040);assert(!desktop_wait_jobs(2000));desktop_advance(1);assert(!desktop_wait_jobs(2000));desktop_advance(1);
        assert(calls && s->ints[INT_READY]);
        puts("PASS 279 focus return and selector X without scan");
        puts("PASS 277 immediate first quote, no idle scan");
        return 0;
    }
    assert(!strcmp(s->texts[TXT_R0],"Dominator Buggy '67"));
    if(getenv("MG201_ACTIVE")){
        int start=calls;
        for(int i=10;i>=9;i--){
            press(PHONE_EV_LEFT | EV_NEXT);
            assert(!strcmp(s->texts[TXT_COUNTER],i==10?"Car 10 of 10":"Car 9 of 10"));
            assert(!strcmp(s->texts[TXT_R1],"Active - outside garage"));
            assert(s->ints[INT_SLOT]>1);
            press(EV_MG148_BEGIN);
            desktop_advance(1800);
            assert(calls==start && s->ints[INT_READY] && s->ints[INT_CHOICE]==3 && s->ints[INT_ADVANCE]==1);
        }
        press(PHONE_EV_LEFT | EV_NEXT);
        assert(!strcmp(s->texts[TXT_COUNTER],"Car 8 of 10"));
        assert(!strcmp(s->texts[TXT_R1],"Garage 08 of 08"));
        press(EV_NEXT);press(EV_NEXT);press(EV_NEXT);
        assert(!strcmp(s->texts[TXT_COUNTER],"Car 1 of 10"));
        resume_scan(43);
        press(EV_MG148_BEGIN);
        assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==8*32+1);
        press(PHONE_EV_LEFT | EV_NEXT);
        desktop_advance(1800);
        assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==3 && s->ints[INT_ADVANCE]==1);
        puts("PASS 201 both active cards, native handoff and stored quote after wrap");
        desktop_stop();
        return 0;
    }
    if(getenv("MG_DUPLICATES")){
        extern void test_duplicate_vehicles(void);
        for(int i=0;i<4;i++){assert(!desktop_wait_jobs(2000));desktop_advance(1);}
        test_duplicate_vehicles();
        desktop_stop();return 0;
    }
    if(getenv("MG200_CARD")){
        extern void fixture200(int mode);
        for(int i=0;i<3;i++){assert(!desktop_wait_jobs(2000));desktop_advance(1);assert(!desktop_wait_jobs(2000));desktop_advance(1);}
        assert(s->ints[INT_SLOT]==4 && !s->ints[INT_PERSONAL]);
        for(int mode=1;mode<=2;mode++){
            fixture200(mode);
            assert(!desktop_wait_jobs(2000)); desktop_advance(1);
            assert(!s->ints[INT_PERSONAL] && strstr(s->texts[TXT_R3],"unreadable"));
        }
        extern int mg_reading314(void);
        fixture200(0);
        assert(mg_reading314());
        desktop_event(EV_NEXT);
        for(int i=0;i<3;i++){assert(!desktop_wait_jobs(2000));desktop_advance(1);assert(!desktop_wait_jobs(2000));desktop_advance(1);}
        assert(s->ints[INT_SLOT]==5 && s->ints[INT_PERSONAL]==2);
        desktop_advance(55);
        assert(s->ints[INT_SLOT]==5 && !s->ints[INT_PERSONAL]);
        assert(!strcmp(s->texts[TXT_R0],"Stanier '55") && s->ints[INT_READY]);
        press(PHONE_EV_LEFT | EV_NEXT);
        assert(s->ints[INT_PERSONAL]==1 && s->ints[INT_SLOT]==4);
        assert(!strcmp(s->texts[TXT_R3],"Custom photo"));
        press(EV_NEXT);
        assert(s->ints[INT_PERSONAL]==3 && s->ints[INT_SLOT]==5);
        assert(!mg_reading314());
        desktop_advance(30);
        assert(s->ints[INT_PERSONAL]==3 && s->ints[INT_SLOT]==5);
        desktop_advance(75);
        assert(s->ints[INT_PERSONAL]==3 && s->ints[INT_SLOT]==5);
        desktop_advance(20);
        assert(!s->ints[INT_PERSONAL] && s->ints[INT_SLOT]==5);
        puts("PASS PhotoB4 personal to catalog holds pair then reveals new slot");
        press(PHONE_EV_LEFT | EV_NEXT);
        assert(s->ints[INT_PERSONAL]==1 && s->ints[INT_SLOT]==4);
        assert(!mg_reading314());
        extern int hold_preview313;
        press(EV_NEXT);hold_preview313=1;
        press(PHONE_EV_LEFT | EV_NEXT);
        assert(s->ints[INT_PERSONAL]==3);
        press(EV_NEXT);hold_preview313=0;desktop_advance(125);
        assert(!s->ints[INT_PERSONAL] && s->ints[INT_SLOT]==5);
        hold_preview313=1;press(PHONE_EV_LEFT | EV_NEXT);
        assert(s->ints[INT_PERSONAL]==2);
        hold_preview313=0;desktop_advance(100);
        assert(s->ints[INT_PERSONAL]==1 && s->ints[INT_SLOT]==4);
        press(EV_NEXT);assert(s->ints[INT_PERSONAL]==3);
        press(EV_NEXT);assert(s->ints[INT_PERSONAL]==3 && s->ints[INT_SLOT]!=5);
        desktop_phone(1,0,0);
        desktop_advance(30);assert(s->ints[INT_PERSONAL]==3);
        desktop_advance(95);assert(!s->ints[INT_PERSONAL]);
        desktop_event(EV_MG_GARAGE_FOCUS);desktop_phone(1,1,1);
        assert(!desktop_wait_jobs(2000));desktop_advance(5);
        assert(s->ints[INT_READY] && s->ints[INT_SLOT]<273);
        press(EV_PREV);assert(s->ints[INT_PERSONAL]==0 && !mg_reading314());
        puts("PASS CatalogABC known catalog to catalog without mask or read");
        press(EV_PREV);desktop_advance(60);
        assert(s->ints[INT_PERSONAL]==1 && s->ints[INT_SLOT]==4);
        assert(s->pictures[PIC_ARCHIVE].size==65536 && s->pictures[PIC_ARCHIVE_RIGHT].size==65536);
        extern int hold_right_b1;
        press(EV_NEXT);hold_right_b1=1;press(PHONE_EV_LEFT | EV_NEXT);
        assert(s->ints[INT_PERSONAL]==4 && s->pictures[PIC_THUMB].size==16384);
        desktop_advance(40);assert(s->ints[INT_PERSONAL]==4);
        press(EV_NEXT);desktop_advance(125);
        assert(!s->ints[INT_PERSONAL] && s->ints[INT_SLOT]==5);
        hold_right_b1=0;press(PHONE_EV_LEFT | EV_NEXT);
        assert(s->ints[INT_PERSONAL]==1);
        press(EV_NEXT);press(PHONE_EV_LEFT | EV_NEXT);
        assert(s->ints[INT_PERSONAL]==4);
        extern void mg_pause(int);
        mg_pause(1);desktop_advance(2000);mg_pause(0);
        desktop_advance(45);assert(s->ints[INT_PERSONAL]==4);
        desktop_advance(35);assert(s->ints[INT_PERSONAL]==4);
        desktop_advance(25);assert(s->ints[INT_PERSONAL]==1);
        puts("PASS HD cover persists through first 80ms on immediate ACK");
        extern int hold_thumb_b4;
        hold_thumb_b4=1;press(EV_NEXT);press(PHONE_EV_LEFT | EV_NEXT);
        desktop_advance(115);assert(s->ints[INT_PERSONAL]==3);
        desktop_advance(45);assert(s->ints[INT_PERSONAL]==2);
        desktop_advance(75);assert(s->ints[INT_PERSONAL]==1);
        hold_thumb_b4=0;
        puts("PASS PhotoB4 pause and thumbnail timeout fallback");
        puts("PASS PhotoB4 cover, cancellation and HD reveal");
        press(EV_NEXT);hold_right_b1=1;press(PHONE_EV_LEFT | EV_NEXT);
        desktop_advance(120);
        assert((s->ints[INT_PERSONAL]==4 && s->pictures[PIC_THUMB].size==16384) ||
               (s->ints[INT_PERSONAL]==5 && s->pictures[PIC_THUMB_B].size==16384) ||
               (s->ints[INT_PERSONAL]==6 && s->pictures[PIC_THUMB_C].size==16384));
        desktop_advance(2100);assert(s->ints[INT_PERSONAL]==0);
        press(EV_RESTORE);assert(s->ints[INT_ADVANCE]!=3);
        press(EV_NEXT);press(PHONE_EV_LEFT | EV_NEXT);
        assert(s->ints[INT_PERSONAL]==2);
        hold_right_b1=0;desktop_advance(60);assert(s->ints[INT_PERSONAL]==1);
        puts("PASS PhotoB4 delayed right tile, timeout, restore guard and retry");
        puts("PASS 318 catalog masking and stale timers");
        puts("PASS 313 delayed preview and obsolete generation");
        puts("PASS 200 wrong GUID, bad digest, late photo, catalog, personal and cache");
        desktop_event(EV_MG_IDLE_CANCEL);
        press(EV_RESTORE);
        assert(s->ints[INT_PERSONAL]==1 && s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
        assert(s->ints[INT_ADVANCE]==3);
        press(EV_MG_RESTORE_BACK);
        assert(s->ints[INT_ADVANCE]==0 && s->ints[INT_PERSONAL]==1);
        press(EV_MG_RESTORE_BACK);
        assert(strstr(s->texts[TXT_R2],"canceled") && s->ints[INT_READY]);
        press(EV_RESTORE);
        assert(s->ints[INT_PERSONAL]==1 && s->ints[INT_ADVANCE]==3);
        int before333=calls;
        desktop_event(PHONE_EV_HIDDEN);
        press(EV_MG_QUOTE_ROW);
        desktop_event(EV_MG_GARAGE_FOCUS);
        desktop_event(PHONE_EV_SHOWN);
        assert(!desktop_wait_jobs(2000));desktop_advance(100);
        assert(calls==before333 && s->ints[INT_PERSONAL]==1);
        assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
        press(EV_MG_IDLE_CANCEL);
        press(EV_RESTORE);
        desktop_advance(600000);
        assert(strstr(s->texts[TXT_R2],"X to confirm"));
        assert(s->ints[INT_PERSONAL]==1);
        press(EV_NEXT);
        assert(s->ints[INT_ADVANCE]==3 && s->ints[INT_CHOICE]==257);
        press(PHONE_EV_LEFT | EV_NEXT);
        assert(s->ints[INT_ADVANCE]==3 && s->ints[INT_CHOICE]==257);
        press(EV_MG_RESTORE_BACK);
        assert(s->ints[INT_ADVANCE]==0 && s->ints[INT_PERSONAL]==1);
        puts("PASS 361 horizontal navigation locked during confirmation");
        press(EV_RESTORE);
        assert(s->ints[INT_PERSONAL]==1);
        desktop_advance(600000);
        press(EV_RESTORE);
        assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==257 && s->ints[INT_ADVANCE]==0);
        puts("PASS 335 quote retained through Circle, navigation and restore");
        assert(!s->ints[INT_PERSONAL] && s->ints[INT_SLOT]==4);
        press(EV_NEXT);
        press(PHONE_EV_LEFT | EV_NEXT);
        desktop_advance(60);assert(!s->ints[INT_PERSONAL]);
        puts("PASS 287 delayed explicit restore, switch cancels confirmation and revisit");
        extern void probe_cached_car(unsigned);
        probe_cached_car(0);desktop_advance(75);probe_cached_car(4);
        const int slots[]={PIC_THUMB,PIC_THUMB_B,PIC_THUMB_C};
        int first[3]={0};
        for(int i=0;i<18;i++){
            int car=i%3;
            probe_cached_car(car+1);
            int layer=s->ints[INT_PERSONAL];
            assert(layer>=4 && layer<=6);
            if(i<3)first[car]=layer;
            assert(layer==first[car]);
            assert(((unsigned char *)s->pictures[slots[layer-4]].data)[0]==car+1);
            desktop_advance(50);
            assert(((unsigned char *)s->pictures[PIC_ARCHIVE].data)[0]==4);
        }
        assert(first[0]!=first[1] && first[1]!=first[2] && first[0]!=first[2]);
        desktop_advance(30);
        assert(s->ints[INT_PERSONAL]==1 && ((unsigned char *)s->pictures[PIC_ARCHIVE].data)[0]==3);
        desktop_advance(75);
        probe_cached_car(1);probe_cached_car(2);probe_cached_car(3);
        probe_cached_car(4);
        assert(s->ints[INT_PERSONAL]==first[2]);
        probe_cached_car(1);
        assert(s->ints[INT_PERSONAL]==first[0]);
        desktop_advance(75);
        assert(s->ints[INT_PERSONAL]==1 && ((unsigned char *)s->pictures[PIC_ARCHIVE].data)[0]==1);
        puts("PASS PreviewABC fourth change deferred and cancelled by resident hit");
        puts("PASS PreviewABC rapid resident thumbnails, same model distinct cars");
        extern void test_neighbors(int);
        test_neighbors(-1);
        assert(!desktop_wait_jobs(2000));desktop_advance(1);
        for(int n=0;n<4;n++){
            test_neighbors(n);
            assert(!desktop_wait_jobs(2000));desktop_advance(1);
        }
        puts("PASS neighbors: foreground promotion, catalog miss, invalidation");
        desktop_stop();
        return 0;
    }
    const char *trial=getenv("GARAGE_TEST");
    if(trial){
        int code=atoi(trial); assert(code>=51 && code<=58);
        resume_scan(code);press(EV_UPDATE);
        if(code==58){
            assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==32);
            assert(!strcmp(s->texts[TXT_R2],"Choose in Scooter Bros"));
            assert(!strcmp(s->texts[TXT_COUNTER],"Car 1 of 10"));
            puts("PASS refresh 58 shared position uses manual selection");
            return 0;
        }
        assert(!s->ints[INT_READY] && !s->ints[INT_CHOICE]);
        assert(!strcmp(s->texts[TXT_R0],"Dominator Buggy '67"));
        printf("PASS refresh %d rejected\n",code);
        return 0;
    }
    press(PHONE_EV_LEFT | EV_NEXT);
    assert(!strcmp(s->texts[TXT_COUNTER],"Car 10 of 10"));
    press(EV_NEXT);
    assert(!strcmp(s->texts[TXT_COUNTER],"Car 1 of 10"));
    assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==257);
    int baseline_calls=calls;
    char prev359[sizeof s->texts[TXT_R0]],next359[sizeof s->texts[TXT_R5]];
    for(int lap=0;lap<3;lap++)for(int i=1;i<=10;i++){
        memcpy(prev359,s->texts[TXT_R0],sizeof prev359);
        memcpy(next359,s->texts[TXT_R5],sizeof next359);
        press(EV_NEXT);
        int index=i%10;
        assert(!strcmp(s->texts[TXT_R4],prev359));
        assert(!strcmp(s->texts[TXT_R0],next359));
        assert(s->ints[INT_READY]==1);
        assert(s->ints[INT_CHOICE]==(index<8?257+index:3));
        assert(s->ints[INT_ADVANCE]==1);
        desktop_advance(1800);
        assert(calls==baseline_calls);
    }
    press(EV_NEXT);press(EV_NEXT);press(EV_NEXT);
    assert(!strcmp(s->texts[TXT_R0],"Tulip '72"));
    press(EV_MG148_BEGIN);desktop_advance(3500);
    assert(calls==baseline_calls && s->ints[INT_CHOICE]==260);
    resume_scan(43);press(EV_UPDATE);
    assert(calls && !strcmp(s->texts[TXT_R0],"Tulip '72"));
    assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==258);
    press(EV_MG148_END);assert(!s->ints[INT_READY] && !s->ints[INT_CHOICE]);
    press(EV_MG148_BEGIN);assert(s->ints[INT_CHOICE]==258);
    resume_scan(44);press(EV_UPDATE);
    assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==32);
    assert(!strcmp(s->texts[TXT_R2],"Choose in Scooter Bros"));
    assert(!strcmp(s->texts[TXT_STATUS],"Choose in Scooter Bros"));
    press(EV_MG148_END);
    assert(!s->ints[INT_READY] && !s->ints[INT_ADVANCE]);
    press(EV_MG148_BEGIN);
    assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==32);
    resume_scan(43);press(EV_UPDATE);
    resume_scan(42);press(EV_UPDATE);assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==3);
    resume_scan(43);press(EV_UPDATE);
    assert(s->ints[INT_READY] && s->ints[INT_CHOICE]==258);
    desktop_event(PHONE_EV_HIDDEN);desktop_event(EV_LAUNCHFOCUSEDAPP);desktop_event(EV_MG_GARAGE_FOCUS);desktop_advance(350);
    assert(s->ints[INT_READY]);
    resume_scan(43);desktop_event(PHONE_EV_SHOWN);
    assert(!s->ints[INT_READY] && !s->ints[INT_CHOICE]);
    desktop_advance(60);assert(!calls && s->ints[INT_SLOT]>=273);
    desktop_advance(250);assert(!desktop_wait_jobs(2000));desktop_advance(710);assert(!desktop_wait_jobs(2000));desktop_advance(1);
    assert(calls && s->ints[INT_READY] && s->ints[INT_CHOICE]==258);
    int saved=calls;
    press(EV_NEXT);desktop_event(EV_MG_IDLE_CANCEL);
    desktop_advance(5000);assert(calls==saved);
    press(EV_PREV);desktop_event(PHONE_EV_HIDDEN);
    desktop_advance(1800);assert(calls==saved);
    puts("PASS 277 30 card changes without scans, native active selection, reorder, refresh on return");
    puts("PASS 148 GUID reorder, navigation, manual duplicates and active handoff");
#endif
    return 0;
}
