#pragma once
#include "child_profile.h"
static int same_game(int pid) {
    return pid>0 && phone_game_pid()==pid && phone_game_supported()==1 &&
           (phone_host_caps()&PH_CAP_NATIVE);
}
static int supported(int pid){return same_game(pid) && phone_shown()==1;
}
struct probe {uint64_t address; unsigned size; const char *digest;};
static const struct probe probes[]={
    {STORY_QUERY,STORY_SIZE,STORY_HASH},
    {OPEN_QUERY,OPEN_SIZE,OPEN_HASH},
    {ROW_QUERY,ROW_SIZE,ROW_HASH},
    {CLOSE_QUERY,CLOSE_SIZE,CLOSE_HASH},
    {CHILD_QUERY,464,"b23dfc08f2d65523f350cfcac08e8f62c6a4cfb4cec4969ac63a3431208d70b3"}

};
static const char *verify(int pid) {
    if(!same_game(pid) || !phone_syms_ready()) return "Session not ready";
    if(phone_sym("PLAYER_PED_ID")!=PED_ANCHOR ||
       phone_sym("PLAYER_CHARACTER_KEY")!=KEY_ANCHOR) return "SDK reference mismatch";
    unsigned char bytes[608];
    for(unsigned i=0;i<sizeof probes/sizeof probes[0];i++){
        const struct probe *p=&probes[i];
        if(p->size>sizeof bytes || phone_game_read(p->address,bytes,p->size)!=PHONE_GAME_OK)
            return "Unreadable signature";
        struct sha256 sha;
        char hex[65];
        sha256_init(&sha);
        sha256_update(&sha,bytes,p->size);
        sha256_hex(&sha,hex);
#ifdef IDS_TEST
        if(strcmp(hex,test_expected(i))) return "Signature mismatch";
#else
        if(strcmp(hex,p->digest)) return "Signature mismatch";
#endif
    }
    return same_game(pid)?NULL:"Session changed";
}
