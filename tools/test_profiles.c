#include <assert.h>
#include "fbgame.h"
#define SG_PARAM "installed.json"
#define SG_MOUNT "mounted.json"
#include "sg_metadata.h"

static void put(const char *file, const char *json) {
    FILE *f = fopen(file, "wb");
    assert(f && fputs(json, f) >= 0 && fclose(f) == 0);
}
static void check(enum sg_profile expected) {
    char a[32], b[32];
    enum sg_profile p = sg_detect(a,b);
    assert(p == expected && sg_enabled(p, 0) == (expected == SG_VERIFIED));
}
int main(void) {
    const char *stable = "{\"titleId\":\"PPSA38500\",\"contentVersion\":\"01.002.001\"}\n";
    const char *experimental = "{\"titleId\":\"PPSA38500\",\"contentVersion\":\"01.003.001\"}";
    const unsigned char exact[] = {1,1,1}, missing[] = {1,0,1}, changed[] = {1,2,1};
    assert(sg_enabled(SG_EXPERIMENTAL,sg_exact(exact,3)));
    assert(!sg_enabled(SG_EXPERIMENTAL,sg_exact(missing,3)));
    assert(!sg_enabled(SG_EXPERIMENTAL,sg_exact(changed,3)));
    assert(!sg_exact(exact,0) && !sg_exact(NULL,1));
    assert(!sg_enabled(SG_CONFLICT,1) && !sg_enabled(SG_UNKNOWN,1) && !sg_enabled(SG_UNSUPPORTED,1));
    // Previous session succeeded. Same PID, stale file, no live confirmation.
    assert(sg_session_pid(12,1,1,SG_EXPERIMENTAL,1) == 12);
    assert(!sg_session_pid(12,0,0,SG_EXPERIMENTAL,1));
    assert(!sg_session_pid(12,0,1,SG_EXPERIMENTAL,1));
    assert(!sg_session_pid(12,1,0,SG_EXPERIMENTAL,1));
    assert(!sg_session_pid(12,1,1,SG_EXPERIMENTAL,0));
    assert(!sg_session_pid(-1,1,1,SG_EXPERIMENTAL,1));
    assert(sg_session_pid(12,1,1,SG_VERIFIED,0) == 12);
    check(SG_UNKNOWN);
    put(SG_PARAM,stable); check(SG_VERIFIED);
    put(SG_MOUNT,""); check(SG_UNKNOWN);
    put(SG_MOUNT,"{\"contentVersion\":\"01.002.001\""); check(SG_UNKNOWN);
    put(SG_MOUNT,stable); check(SG_VERIFIED);
    put(SG_MOUNT,experimental); check(SG_CONFLICT);
    put(SG_PARAM,experimental); check(SG_EXPERIMENTAL);
    put(SG_MOUNT,stable); check(SG_CONFLICT);
    assert(remove(SG_PARAM) == 0);
    check(SG_VERIFIED);
    put(SG_MOUNT,experimental); check(SG_EXPERIMENTAL);
    put(SG_MOUNT,"{\"contentVersion\":\"01.002.002\"}"); check(SG_UNSUPPORTED);
    put(SG_MOUNT,"{\"contentVersion\":\"01.002.001X\"}"); check(SG_UNSUPPORTED);
    put(SG_MOUNT,"{\"titleId\":\"OTHER\",\"contentVersion\":\"01.002.001\"}"); check(SG_UNSUPPORTED);
    puts("PASS version profiles and metadata transitions");
}
