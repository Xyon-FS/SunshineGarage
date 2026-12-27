#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "phone_desktop.h"
#include "app_gen.h"
#include "proto.h"
#include "photo_profile.h"
#include "photo_name.h"
#include "names.h"
#include <stdlib.h>
static int drops,polls;
static int scenario,blocks,shotcase,back,delta;
void archive_test_after_commit(const char *path){
    if(shotcase==10){
        FILE *f=fopen(path,"r+b");
        assert(f && fputc('X',f)!=EOF && !fclose(f));
    }
    if(shotcase==11)back=0;
}
static int sample_read(uint64_t a,void *b,uint32_t n){
    uint64_t base=0x1000000000ull,px=0x10000000000ull;
    uint64_t value=0;
    if(scenario>=10 && scenario<=12 && a>=px && a<px+184320){
        assert(n<=4096 && n%8==0 && (a-px)%8==0 && a+n<=px+184320);
        if(a==px)blocks++;
        for(unsigned i=0;i<n;i+=8){
            unsigned j=(a-px+i)/8,t=j%512;
            unsigned x=(j/512%5)*32+(t&1)+((t>>2)&6)+((t>>3)&8)+((t>>4)&16);
            unsigned y=(j/2560)*16+((t>>1)&3)+((t>>3)&4)+((t>>4)&8);
            if(j>=134*134)assert(x<134 && y<134);
            uint16_t color=((x*31/133)<<11)|((y*63/133)<<5)|((x+y)*31/266);
            if(x==133 && y==133){
                if(scenario==11)return -1;
                if(scenario==12 && blocks==2)color^=1;
            }
            memcpy((char *)b+i,&color,2);
        }
        return 1;
    }
    if(scenario==8 && a>=px && a<px+143648){
        assert(n==((blocks%36==35)?288:4096));
        for(unsigned i=0;i<n;i+=8){
            unsigned j=(a-px+i)/8;
            uint16_t color=((j%134)*31/133<<11)|((j/134)*63/133<<5);
            memcpy((char *)b+i,&color,2);
        }
        blocks++;
        return 1;
    }
    if(a>=px && a<px+65536){
        assert(n==4096);
        memset(b,scenario==3 && blocks>=16?0x41:0x40,n);
        blocks++;
        return 1;
    }
    if(a==0xeb92438)value=base;
    else if(a==0xeb92428)value=base+64;
    else if(a==0xeb92430 || a==0xeb92440)value=1;
    else if(a==base)value=scenario==4?UINT32_MAX:0;
    else if(a==base+64){
        assert(n==16);memcpy(b,&names[scenario==17?6:scenario==14].lower,8);return 1;
    }
    else if(a==0xeb923bc)value=1;
    else if(a==0xeb923e8)value=base+128;
    else if(a==0xeb923f0)value=8;
    else if(a==base+128)value=base+256;
    else if(a==base+256+40)value=1;
    else if(a==base+256+32)value=base+512;
    else if(a==base+256+48)value=base+768;
    else if(a==base+512)value=names[scenario==17?6:scenario==14].member;
    else if(a==base+768)value=base+1024;
    else if(a==base+1024){
        uint64_t tag=REF_TEXTURE_VTABLE;
        unsigned char *h=b;
        assert(n==64);memcpy(h,&tag,8);memcpy(h+24,&px,8);
        h[57]=scenario==2?2:1;h[59]=1;h[63]=0x62;
        if(scenario==8 || (scenario>=10 && scenario<=12)){h[56]=h[58]=24;h[57]=h[59]=2;h[63]=0x47;}
        return 1;
    }
    else return 0;
    assert(n<=8);memcpy(b,&value,n);return 1;
}
#define FIRST 0x12340001u
#define SECOND 0x12340002u
#define THIRD 0x12340003u
static uint32_t expected=FIRST;
#define A expected
static int checks;
static int mode,loads,releases,active;
uint64_t fake_sym(const char *s){
    return !strcmp(s,"PLAYER_PED_ID")?REF_PLAYER_PED_ID:REF_PLAYER_CHARACTER_KEY;
}
static int mock(uint64_t a,void *b,uint32_t n){
    memset(b,0,n);
    assert(scenario==17 || scenario==14 || scenario<5 || scenario==8 || (scenario>=10 && scenario<=12));
    int read_status=scenario?sample_read(a,b,n):0;
    if(read_status)return read_status<0?PHONE_GAME_FAULT:PHONE_GAME_OK;
    if(delta && back && (a==NROWS || a==ROWS)){
        uint32_t ids[]={SECOND,0x402,THIRD,0x402,SECOND,0x802,THIRD,0x802},len=4;
        if(delta==2)ids[0]=ids[4]=FIRST;
        memcpy(b,a==NROWS?&len:ids,n);
        return PHONE_GAME_OK;
    }
    if(shotcase && (a==NROWS || a==ROWS)){
        uint32_t ids[32]={FIRST,SECOND,THIRD},len=3;
        if(shotcase==6){len=32;for(unsigned i=3;i<len;i++)ids[i]=FIRST+i;}
        if(back && shotcase!=2){
            ids[0]=A;ids[1]=FIRST;ids[2]=SECOND;ids[3]=THIRD;len=4;
            if(shotcase==3){ids[4]=THIRD;ids[3]=SECOND;ids[2]=FIRST;ids[1]=0x1234;len=5;}
            if(shotcase==4 || (shotcase==18 && releases))ids[3]=0x9876;
        }
        if(shotcase==19 && drops && !back)ids[2]=0x9876;
        if(a==NROWS){uint32_t nr=2*len;memcpy(b,&nr,4);}
        else{
            assert(n==len*16);
            for(unsigned i=0;i<2*len;i++){
                uint32_t pair[]={ids[i%len],(i<len?0x402u:0x802u)+(back && shotcase==5)};
                memcpy((char*)b+i*8,pair,8);
            }
        }
        return PHONE_GAME_OK;
    }
    if(a==TABLE){
        uint32_t row[]={A,0x802,3};
        if(active)memcpy(b,row,sizeof row);
    }else if(a==NROWS){uint32_t count=mode>=23?2*(mode-22):6;memcpy(b,&count,4);}
    else if(a==ROWS){
        if(mode>=23){
            unsigned len=mode-22;
            uint32_t *r=b;
            for(unsigned i=0;i<2*len;i++){
                r[2*i]=0x81234567u+i%len;
                r[2*i+1]=i<len?0x402:0x802;
            }
            return PHONE_GAME_OK;
        }
        uint32_t entries[]={FIRST,0x402,SECOND,0x402,THIRD,0x402,FIRST,0x802,SECOND,0x802,THIRD,0x802};
        if(scenario==17)entries[0]=entries[6]=0x92345ABCu;
        if(scenario==10 && back)entries[4]=entries[10]=0x1234;
        if(mode==11)entries[1]=0x802;
        if(mode==17 || (mode==22 && releases))entries[8]=42;
        memcpy(b,entries,n);
    }else if(a==PROFILE){assert(n==1);}
    else if(mode==1)*(unsigned char *)b=1;
    return PHONE_GAME_OK;
}
static int native(uint64_t f,const uint64_t *a,int argc,uint64_t out[3],unsigned flags){
    assert(flags==PHONE_NATIVE_WAIT(2));
    if(f==DROP_STATE_ADDR || f==DROP_ONE_ADDR){
        assert(shotcase>=13 && argc==1 && a[0]==0x92345ABCu && !active && releases==1);
        if(f==DROP_ONE_ADDR){
            assert(++drops==1 && shotcase!=16 && shotcase!=17);
            if(shotcase==14)return PHONE_NATIVE_TIMEOUT;
            out[0]=1;
        }else if(!drops)out[0]=shotcase==16?1:2;
        else if(++polls==1 || shotcase==15)out[0]=1;
        else {back=0;expected=FIRST;out[0]=0;}
        return 0;
    }
    if(f==FIRST_ADDR && delta && back){out[0]=delta==2?FIRST:SECOND;return 0;}
    if(f==FIRST_ADDR && shotcase){out[0]=A;return 0;}
    if(f==FIRST_ADDR){assert(!argc);out[0]=scenario==17?0x92345ABCu:mode>=23?0x81234567u:mode==2?42:(mode==15 && ++checks>1?SECOND:FIRST);return 0;}
    assert(argc==2 && a[0]==(delta==1 && back?SECOND:A) && a[1]==1);
    if(f==STATUS_ADDR)out[0]=mode==4?1:active?0:2;
    else if(f==LOAD_ADDR){
        assert(!active && loads==releases);
        ++loads;
        if(mode==5)return PHONE_NATIVE_TIMEOUT;
        active=mode!=6;out[0]=1;
    }else{
        assert(f==RELEASE_ADDR && active && ++releases==loads);
        if(mode==7)return PHONE_NATIVE_TIMEOUT;
        if(mode!=8 && mode!=21)active=0;
        out[0]=1;
    }
    return 0;
}
static void advance(int ms){desktop_advance(ms);assert(!desktop_wait_jobs(2000));desktop_advance(1);}
static void check_name(const struct desktop_screen *s){
    char name[40];
    snprintf(name,sizeof name,"GALLERY_APP_%d",(int32_t)A);
    assert(!strcmp(s->texts[TXT_RESOURCE],name));
}
static void run(void){
    desktop_start();desktop_caps(PH_CAP_EXT|PH_CAP_SHOWN|PH_CAP_NATIVE);
    desktop_game_calls((struct desktop_game_calls){.read=mock,.native=native});
    desktop_game(1,"01.002.001");desktop_phone(1,1,1);
    const struct desktop_screen *s=desktop_screen();
    if(shotcase){
        desktop_event(EV_GARAGE);advance(1);desktop_event(EV_CAR);
        assert(strstr(s->texts[TXT_CAR],"2/2"));
        desktop_event(EV_SHOT);advance(1);
        if(shotcase==6){assert(!strcmp(s->texts[TXT_STATUS],"Album full"));return;}
        assert(!strcmp(s->texts[TXT_STATUS],"Open Camera"));
        if(shotcase==7)desktop_event(EV_SHOT);
        desktop_phone(1,0,0);
        // Closing the camera can close the phone before returning to the app.
        desktop_phone(0,0,0);advance(3000);
        desktop_phone(1,0,0);advance(1000);
        assert(!loads && !releases);
        back=1;
        if(shotcase!=2)expected=0x92345ABCu;
        if(shotcase==8)advance(301000);
        desktop_phone(1,1,1);
        for(int i=0;i<5;i++)advance(100);
        advance(1100);
        if(shotcase!=1 && shotcase<9){
            assert(!loads && !releases);
            if(shotcase==2)assert(!strcmp(s->texts[TXT_STATUS],"No new photo"));
            if(shotcase==8)assert(!strcmp(s->texts[TXT_STATUS],"Photo expired"));
            return;
        }
        check_name(s);
        assert(strstr(s->texts[TXT_CAR],"2/2"));
        if(shotcase>=9){
            scenario=17;
            desktop_event(shotcase>=13?EV_ARCHIVE:EV_COPY);advance(1);
            if(shotcase==12){
                assert(!strcmp(s->texts[TXT_RESULT],"Copy exists or protected"));
                return;
            }
            const char *expect=shotcase==10?"Copy unverified":
                shotcase==11?"Ricontrolla album 92345ABC":"Verificata 92345ABC";
            assert(!strcmp(s->texts[TXT_RESULT],expect));
            if(shotcase==10){
                assert(!s->pictures[PIC_ARCHIVE].data);
                desktop_event(EV_MATCH);advance(1);
                assert(!strcmp(s->texts[TXT_RESULT],"Copy missing or invalid"));
            }
            if(shotcase==11)back=1;
        }
        // Inject corruption after the verified save, before a release tick can queue removal.
        if(shotcase==17){
            FILE *fp=fopen("photos/v66_893F984B_00000005000000060000000300000004.dat","r+b");
            assert(fp && fputc('X',fp)!=EOF && !fclose(fp));
        }
        advance(10500);advance(1100);
        assert(loads==1 && releases==1);
        if(shotcase>=13){
            for(int i=0;i<14;i++)advance(1100);
            assert(drops==(shotcase<=15 || shotcase==19));
            if(shotcase==13){
                assert(!strcmp(s->texts[TXT_STATUS],"Solo scatto rimosso 4 > 3"));
                assert(!strcmp(s->texts[TXT_RESULT],"Da disco 92345ABC"));
            }else if(shotcase<=15)assert(!strcmp(s->texts[TXT_STATUS],"Result uncertain - stopped"));
            else if(shotcase==18)assert(strstr(s->texts[TXT_STATUS],"Unstable data"));
            else if(shotcase==19)assert(!strcmp(s->texts[TXT_STATUS],"Check album mismatch"));
            else assert(!strcmp(s->texts[TXT_STATUS],shotcase==16?"State not ready":"Archive unverified"));
            return;
        }
        if(shotcase==9){
            FILE *log=fopen("phoned.log","w");assert(log && !fclose(log));
            desktop_event(EV_TRACE);advance(3200);
            assert(!access("log_events",F_OK));
            desktop_phone(1,0,0);
            log=fopen("phoned.log","a");assert(log);
            #define STEP(x) fputs("01:02:03 ev .123 [" x "] focus=0 active=-\n",log)
            STEP("focus 1a7e17bc 00000002");STEP("select LaunchFocusedApp 0");
            STEP("select 5d4f4139 0");STEP("select e3a2a35f 0");
            STEP("select a12ff3a2 00000003");STEP("select 3526ed1c 00000002");
            STEP("focus 0fadbbe9 0");STEP("select 0fadbbe9 0");STEP("select 728e4b44 00000001");
            #undef STEP
            assert(!fclose(log));back=0;expected=FIRST;
            desktop_phone(1,1,1);advance(100);advance(100);
            assert(access("log_events",F_OK) && !unlink("phoned.log"));
            assert(!strcmp(s->texts[TXT_STATUS],"Only first photo removed"));
            assert(!strcmp(s->texts[TXT_DETAIL],"Conferma - 4 > 3"));
            assert(!strcmp(s->texts[TXT_RESULT],"Da disco 92345ABC"));
            desktop_event(EV_READ);advance(1);
            assert(!strcmp(s->texts[TXT_RESULT],"Da disco 92345ABC"));
        }else if(shotcase==1)assert(!strcmp(s->texts[TXT_RESULT],"Local copy"));
        return;
    }
    if(scenario){
        desktop_event(EV_READ);
        assert(!strcmp(s->texts[TXT_RESULT],"Load the garage first"));
        desktop_event(EV_GARAGE);advance(1);
        assert(strstr(s->texts[TXT_CAR],"1/2"));
        if(scenario>=14){
            desktop_event(EV_READ);advance(1);
            assert(!strcmp(s->texts[TXT_RESULT],"Da disco 12340001"));
            desktop_event(EV_CAR);
            assert(strstr(s->texts[TXT_CAR],"2/2") && !s->pictures[PIC_ARCHIVE].data);
            desktop_event(EV_READ);advance(1);
            if(scenario==15 || scenario==18){
                assert(!strcmp(s->texts[TXT_RESULT],scenario==18?"Da disco 92345ABC":"Da disco 12340002"));
                assert(!loads && s->pictures[PIC_ARCHIVE].size==65536);
            }else{
                assert(!s->pictures[PIC_ARCHIVE].data);
                if(scenario==17){
                    expected=0x92345ABCu;
                    desktop_event(EV_VERIFY);advance(1);desktop_event(EV_LOAD);advance(1);advance(1100);
                    check_name(s);
                    desktop_event(EV_COPY);advance(1);
                    assert(!strcmp(s->texts[TXT_RESULT],"Salvata 92345ABC"));
                    advance(10500);advance(1100);assert(loads==1 && releases==1);
                }
                if(scenario==14){
                    desktop_event(EV_VERIFY);advance(1);
                    desktop_event(EV_NEXT);expected=SECOND;
                    desktop_event(EV_VERIFY);advance(1);desktop_event(EV_LOAD);advance(1);advance(1100);
                    check_name(s);
                    desktop_event(EV_CAR);assert(strstr(s->texts[TXT_CAR],"2/2"));
                    desktop_event(EV_COPY);advance(1);
                    assert(!strcmp(s->texts[TXT_RESULT],"Salvata 12340002"));
                    desktop_event(EV_MATCH);advance(1);
                    assert(!strcmp(s->texts[TXT_RESULT],"Open the first photo"));
                    advance(10500);advance(1100);assert(loads==1 && releases==1);
                }
            }
            desktop_event(EV_CAR);assert(!s->pictures[PIC_ARCHIVE].data);
            desktop_event(EV_READ);advance(1);
            assert(!strcmp(s->texts[TXT_RESULT],"Da disco 12340001"));
            return;
        }
        if(scenario<=4 || scenario==8 || (scenario>=10 && scenario<=12)){
            desktop_event(EV_COPY);assert(!strcmp(s->texts[TXT_RESULT],"Open the photo first"));
            desktop_event(EV_VERIFY);advance(1);desktop_event(EV_LOAD);advance(1);advance(1100);
            check_name(s);
            if(scenario==10){
                desktop_event(EV_MATCH);advance(1);
                assert(!strcmp(s->texts[TXT_RESULT],"Preview mismatch"));
                blocks=0;
            }
            desktop_event(EV_COPY);advance(1);
            const char *msg[]={"","Salvata 12340001","512x256 - formato 62","Photo unstable","Dictionary missing"};
            const char *expect=scenario==10?"Salvata 12340001 - M5":scenario==11?"Unreadable edges":
                scenario==12?"Photo unstable":scenario==8?"Salvata 12340001 - M0":msg[scenario];
            if(strcmp(s->texts[TXT_RESULT],expect))fprintf(stderr,"scenario %d %s vs %s\n",scenario,s->texts[TXT_RESULT],expect);
            assert(!strcmp(s->texts[TXT_RESULT],expect));
            desktop_event(EV_READ);
            assert(!strcmp(s->texts[TXT_RESULT],expect));
            assert(blocks==(scenario>=10?(scenario==11?1:2):scenario==8?72:(scenario==1 || scenario==3)?32:0));
            assert(s->pictures[PIC_ARCHIVE].size==((scenario==1 || scenario==8 || scenario==10)?65536:0));
            if(scenario==1 || scenario==8 || scenario==10){
                desktop_event(EV_MATCH);advance(1);
                expect="ID e copia OK 12340001";
                assert(!strcmp(s->texts[TXT_RESULT],expect));
            }
            advance(10500);advance(1100);assert(loads==1 && releases==1 && !active);
            if(scenario==1 || scenario==8 || scenario==10){
                FILE *log=fopen("phoned.log","w");assert(log && !fclose(log));
                desktop_event(EV_TRACE);advance(3200);
                assert(!access("log_events",F_OK));
                desktop_phone(1,0,0);
                log=fopen("phoned.log","a");assert(log);
                #define L(x) fputs("01:02:03 ev .123 [" x "] focus=0 active=-\n",log)
                L("focus 1a7e17bc 00000002");L("select LaunchFocusedApp 0");
                L("focus 00001201 0000000f");L("focus 0 0");
                L("focus 5d4f4139 0");L("select 5d4f4139 0");
                L("focus e3a2a35f 0");L("focus e3a2a35f 0");
                if(scenario==8){L("focus 000003e9 00000001");L("focus e3a2a35f 0");}
                L("select e3a2a35f 0");L("select a12ff3a2 00000003");
                L("focus 3526ed1c 00000002");L("focus 3526ed1c 00000002");
                L("select 3526ed1c 00000002");
                L("focus 0fadbbe9 0");L("focus 0fadbbe9 0");
                if(delta==1){L("select 0fadbbe9 0");}
                else if(delta!=2){
                    L("focus dc1c69dd 00000001");L("focus dc1c69dd 00000001");
                    L("select dc1c69dd 00000001");
                }
                L("focus 3526ed1c 00000002");L("focus 3526ed1c 00000002");
                L("focus 000003e8 0");L("focus e3a2a35f 0");L("focus 0 0");
                L("focus 5d4f4139 0");L("select 728e4b44 00000001");
                #undef L
                assert(!fclose(log));
                back=1;desktop_phone(1,1,1);advance(100);
                assert(access("log_events",F_OK) && !unlink("phoned.log"));
                assert(!strcmp(s->texts[TXT_STATUS],delta==1?"Only first photo removed":delta==2?"Album changed":scenario==10?"Album changed":"Album unchanged"));
                if(delta==1){
                    advance(100);
                    assert(!strcmp(s->texts[TXT_DETAIL],"Conferma - 3 > 2"));
                    assert(!strcmp(s->texts[TXT_RESULT],"Da disco 12340001"));
                }else if(delta==2)assert(!strcmp(s->texts[TXT_RESULT],"Selection not detected"));
                else assert(!strcmp(s->texts[TXT_RESULT],scenario==8?"Grid unconfirmed":"Cancel"));
                if(delta){
                    desktop_event(EV_AUDIT);advance(100);advance(100);
                    assert(!strcmp(s->texts[TXT_STATUS],delta==1?"ID missing from album":"ID in album"));
                    assert(!strcmp(s->texts[TXT_RESULT],"Da disco 12340001"));
                    assert(loads==1 && releases==1);
                }
                if(delta==1)assert(!strcmp(s->texts[TXT_RESULT],"Da disco 12340001"));
                return;
            }
            assert(!strcmp(s->texts[TXT_STATUS],"Record released"));
            assert(!strcmp(s->texts[TXT_RESULT],expect));
        }else{
            desktop_event(EV_READ);advance(1);
            assert(!loads && !active);
            if(scenario==5 || scenario==9 || scenario==13){
                assert(!strcmp(s->texts[TXT_RESULT],"Da disco 12340001"));
                assert(s->pictures[PIC_ARCHIVE].size==65536);
                assert((((const unsigned char *)s->pictures[PIC_ARCHIVE].data)[0]&127)==0x40);
            }else{
                assert(!strcmp(s->texts[TXT_RESULT],"Copy missing or invalid"));
                assert(!s->pictures[PIC_ARCHIVE].data);
            }
        }
        return;
    }
    active=mode==3;
    if(mode>=23){
        expected=0x81234567u;
        desktop_event(EV_VERIFY);advance(1);
        desktop_event(EV_LOAD);advance(1);
        if(mode==55){assert(!loads);return;}
        advance(1100);check_name(s);
        char label[48];
        snprintf(label,sizeof label,"Foto 1/%d - 81234567",mode-22);
        assert(!strcmp(s->texts[TXT_DETAIL],label));
        int len=mode-22, pos=0;
        int steps=len==1?0:len+2;
        for(int i=0;i<steps;i++){
            int back=i==len;
            desktop_event(back?EV_PREV:EV_NEXT);
            advance(10);
            assert(!active && releases==i+1 && loads==releases);
            pos=(pos+(back?len-1:1))%len;
            expected=0x81234567u+pos;
            advance(1100);
            for(int j=0;j<5;j++)advance(100);
            advance(1100);
            check_name(s);
            snprintf(label,sizeof label,"Foto %d/%d - %08X",pos+1,len,expected);
            assert(!strcmp(s->texts[TXT_DETAIL],label));
        }
        assert(pos==0);
        advance(10500);advance(1100);
        assert(loads==steps+1 && releases==loads && !active);
        desktop_event(EV_LOAD);
        for(int j=0;j<5;j++)advance(100);
        advance(1100);check_name(s);
        advance(10500);advance(1100);
        assert(!active && loads==steps+2 && releases==loads);
        desktop_phone(1,0,0);desktop_phone(1,1,1);
        desktop_event(EV_LOAD);advance(1);assert(!active && loads==steps+2);
        return;
    }
    for(int i=0;i<3;i++)desktop_event(EV_NEXT);
    if(mode==14 || mode==16){
        desktop_event(EV_VERIFY);advance(1);
        expected=mode==14?SECOND:THIRD;
        desktop_event(mode==14?EV_NEXT:EV_PREV);
    }
    desktop_event(EV_LOAD);advance(1);assert(!loads);
    desktop_event(EV_VERIFY);advance(1);
    if(mode==18)desktop_event(EV_NEXT);
    if(mode==9)advance(31000);
    desktop_event(EV_LOAD);advance(1);
    if((mode>=1 && mode<=4)||mode==9||mode==11||mode==15||mode==17||mode==18){assert(!loads && !releases);return;}
    assert(loads==1);advance(1100);
    if(mode!=5 && mode!=6)check_name(s);
    if(mode>=19){
        if(mode==20)advance(10500);
        else {desktop_event(EV_NEXT);desktop_event(EV_PREV);advance(10);}
        assert(loads==1 && releases==1 && !strcmp(s->texts[TXT_RESOURCE],"-"));
        if(mode==21){
            for(int i=0;i<10;i++)advance(1100);
            desktop_event(EV_NEXT);advance(10);
            assert(loads==1 && releases==1 && active);
            return;
        }
        expected=mode==20?THIRD:SECOND;
        advance(1100);
        if(mode==20)desktop_event(EV_PREV);
        for(int i=0;i<5;i++)advance(100);
        if(mode==22){assert(loads==1 && releases==1);return;}
        advance(1100);
        check_name(s);
        assert(loads==2 && releases==1);
        desktop_event(EV_NEXT);advance(100);
        assert(releases==2 && !active);
        expected=mode==20?FIRST:THIRD;
        advance(1100);
        for(int i=0;i<5;i++)advance(100);
        advance(1100);
        check_name(s);
        assert(loads==3);
        advance(10500);advance(1100);
        assert(!active && releases==3 && loads==3 && !strcmp(s->texts[TXT_RESOURCE],"-"));
        assert(!strcmp(s->texts[TXT_RESOURCE],"-"));
        assert(!strcmp(s->texts[TXT_STATUS],"Record released"));
        return;
    }
    if(mode==10)desktop_phone(1,0,0);
    if(mode==12)desktop_game(2,"01.002.001");
    if(mode==13)active=0;
    for(int i=0;i<18;i++)advance(1100);
    if(mode && mode!=14 && mode!=16){desktop_event(EV_VERIFY);advance(1);desktop_event(EV_LOAD);advance(1);}
    assert(loads==1 && !strcmp(s->texts[TXT_RESOURCE],"-"));
    assert(releases==(mode==0 || mode==14 || mode==16 || mode==7 || mode==8));
    if(!mode || mode==14 || mode==16)assert(!strcmp(s->texts[TXT_STATUS],"Record released"));
}
#include "events.h"
int main(void){
    struct capture ctl={.launches=1,.step=2};
    strcpy(ctl.rows[0],"1a7e17bc / 0");
    consume(&ctl," ev .123 [select a12ff3a2 00000002] focus=0");
    assert(ctl.mismatch);
    ctl.step=4;ctl.mismatch=0;
    consume(&ctl," ev .123 [select 0fadbbe9 0] focus=0");
    assert(ctl.mismatch);
    puts("PASS grid Options and unprompted Confirm rejected");
    struct photo_name n;
    assert(!make_photo_name(0,&n) && !make_photo_name(UINT32_MAX,&n));
    for(unsigned i=0;i<sizeof names/sizeof names[0];i++){
        const struct photo_name *v=names+i;
        assert(make_photo_name(v->id,&n));
        assert(n.id==v->id && n.lower==v->lower && n.upper==v->upper &&
               n.member==v->member && n.other==v->other);
    }
    puts("PASS dynamic names against Python SDK including signed boundaries and reserved IDs");
    char dir[]="/tmp/archive66-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    unsigned char prior[65629],after[65629];
    const char *other="photos/v66_893F984B_00000005000000060000000300000004.dat";
    for(int k=0;k<=73;k++){
        if(k==56){
            for(delta=1;delta<=2;delta++){
                mode=0;scenario=1;
                pid_t child=fork();assert(child>=0);
                if(!child){run();desktop_stop();_exit(0);}
                int code;assert(waitpid(child,&code,0)==child && WIFEXITED(code) && WEXITSTATUS(code)==0);
            }
            delta=0;puts("PASS first removal, wrong removal and independent disk/album audit");
        }
        mode=k<=55?k:0;scenario=k<=55?0:k-55;
        if(scenario==6){
            FILE *f=fopen("photos/v66_893F984B_00000001000000020000000300000004.dat","r+b");assert(f);
            assert(!fseek(f,-1,SEEK_END) && fputc(1,f)==1 && !fclose(f));
        }
        if(scenario==7)assert(!unlink("photos/v66_893F984B_00000001000000020000000300000004.dat"));
        if(scenario==16){
            FILE *f=fopen(other,"wb");assert(f);
            assert(fwrite(prior,1,sizeof prior,f)==sizeof prior && !fclose(f));
        }
        pid_t p=fork();assert(p>=0);
        if(!p){run();desktop_stop();_exit(0);}
        int st;assert(waitpid(p,&st,0)==p && WIFEXITED(st) && WEXITSTATUS(st)==0);
        if(scenario>=10){
            FILE *f=fopen("photos/v66_893F984B_00000001000000020000000300000004.dat","rb");assert(f);
            assert(fread(after,1,sizeof after,f)==sizeof after && fgetc(f)==EOF && !fclose(f));
            if(scenario==10)memcpy(prior,after,sizeof prior);
            else assert(!memcmp(prior,after,sizeof prior));
        }
    }
    assert(!unlink("photos/v66_893F984B_00000001000000020000000300000004.dat"));
    assert(!unlink(other));
    for(shotcase=1;shotcase<=19;shotcase++){
        if(shotcase==10 || shotcase==11 || shotcase>=13)assert(!unlink(other));
        mode=scenario=0;
        pid_t p=fork();assert(p>=0);
        if(!p){run();desktop_stop();_exit(0);}
        int status;assert(waitpid(p,&status,0)==p);
        if(status)fprintf(stderr,"shot case %d failed\n",shotcase);
        assert(!status);
        if(shotcase<9)assert(access(other,F_OK)!=0);
    }
    assert(!unlink(other));
    puts("PASS one-shot request, timeout, pending, busy, corrupt archive. 19 handoff cases, capture through removal and existing archive protection, including damaged final file and changed album");
    assert(!rmdir("photos") && !chdir("/") && !rmdir(dir));
    puts("PASS 18 import scenarios including independent restart, format, missing, unstable and corrupt data");
    puts("PASS 56 mock scenarios, guarded load, preview slot, sequential release, no retries");
}
