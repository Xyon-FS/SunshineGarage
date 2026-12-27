/* One diagnostic visit. Use only the framework page slot after the launcher. */
#pragma once
#include "layouts147.h"

static struct {
    int owner, pid, choice, launched, served, main_ready, card_ready, splash_ready, main_hit, card_hit, splash_hit;
    uint32_t token;
    double start;
} route149;

// Keep existing codes for 0/1 impound. Larger garage routes carry the
// number of preceding impound rows above the ten layout bits.
static int mg149_layout(int n){
    if(n>=2048)return n%1024;
    return n>=17 && n<=512 && (n-1)%32>=16?n+16:n;
}
static unsigned mg149_row(int n){
    if(n<=3)return 0;
    if(n>=530 && n<=544)return n-529;
    return mg149_layout(n)%32-1;
}
static unsigned mg149_key(int n){
    if(n==1 || n==3)return 0;
    unsigned offset=n>=2048?n/1024:mg149_layout(n)!=n;
    return 2u+mg149_row(n)+offset;
}
static int mg149_choice(int n){
    if(n<=0 || n>16912)return 0;
    int slot=mg149_layout(n);
    if(n>544 && (n<2048 || slot<33 || slot>528))return 0;
    return layouts[slot].code!=NULL;
}
static int mg149_current(void) {
    int k=route149.owner;
    double elapsed=phone_now()-route149.start;
    return route149.choice && k>=0 && g_active==k && A[k].used && A[k].ready &&
        A[k].token==route149.token && g_pid==route149.pid && g_build_known &&
        g_alt && g_armed==-149 && elapsed>=0 && elapsed<45 &&
        !A[k].stale && A[k].iv[0]==route149.choice && A[k].iv[1]==1;
}

static int mg149_edit(const uint8_t *raw,unsigned len,uint8_t *out,void *work,int card) {
    if(!mg149_current() || (card?route149.card_ready:route149.main_ready) || !route149.launched) {
        L("MG149 Main skipped: launch not confirmed or expired");
        return -1;
    }
    const struct mg_layout *p=&layouts[route149.choice==3?(card?3:1):mg149_layout(route149.choice)];
    struct sha256 sha;
    char digest[65];
    sha256_init(&sha);sha256_update(&sha,raw,len);sha256_hex(&sha,digest);
    if(strcmp(digest,card?PERSONAL_BASE:MG147_BASE)){L("MG149 Main skipped: fingerprint");return -1;}
    int n=edit_run(p->code,p->length,raw,len,out,EDIT_CAP,work,EDIT_WORK);
    if(n<=0)return -1;
    sha256_init(&sha);sha256_update(&sha,out,n);sha256_hex(&sha,digest);
    if(strcmp(digest,p->digest) || !mg149_current())return -1;

    L("MG400 %s prepared choice=%d key=%u row=%u",card?"Card":"Main",route149.choice,mg149_key(route149.choice),mg149_row(route149.choice));
    return n;
}

static void mg149_release(void) {
    if (g_armed==-149 && rdw(TAB+0x20)!=4) page_arm(-1,0);
    route149.choice=0;
}

static void mg149_route_tick(void) {
    if(g_armed!=-149){route149.choice=0;return;}
    if(!mg149_current() || rdw(TAB+0x20)==2 ||
       (route149.choice==3 && ((route149.main_hit && route149.card_hit && route149.splash_hit) || rdw(CARD_TAB400+0x20)==2)))mg149_release();
}

static void mg149_route(const uint32_t *e,int marked,int inapp) {
    int k=g_active;
    if (marked && e[1]==0xb841988cu && e[2]==0xe15de0a1u && mg149_current()) {
        route149.launched=1;
        L("MG149 launch argument=%u",e[3]);
        return;
    }
    if (!marked || (e[1]==0xb841988cu && (e[2]==0x68446196u || e[2]==0x728e4b44u)) ||
        (route149.choice && !route149.launched && e[1]==0x984750e7u && e[2]!=0xbb08193cu)) {
        if (route149.choice) mg149_release();
        return;
    }
    if(e[1]!=0x984750e7u || e[2]!=0xbb08193cu || !inapp || k<0 || !g_alt ||
       g_armed!=-1 || !g_build_known || !A[k].used || !A[k].ready || A[k].stale ||
       strcmp(A[k].slug,"garagename") || strcmp(A[k].version,"1.49") ||
       A[k].iv[1]!=1 || !mg149_choice(A[k].iv[0])) return;
    route149.owner=k; route149.pid=g_pid; route149.token=A[k].token;
    route149.start=phone_now(); route149.choice=A[k].iv[0];
    route149.splash_ready=route149.main_hit=route149.card_hit=route149.splash_hit=0;
    route149.main_ready=route149.card_ready=route149.launched=route149.served=0;
    page_arm(k,-149);
    if(g_armed!=-149){route149.choice=0;L("MG149 Main unavailable");return;}
    L("MG149 hint choice=%d key=%u row=%u",route149.choice,mg149_key(route149.choice),mg149_row(route149.choice));
}
