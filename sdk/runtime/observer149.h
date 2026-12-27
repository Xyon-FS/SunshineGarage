#include "timing149.h"
/* Passive diagnostic in the host loop. No dispatch or screen changes. */
#pragma once
#include <stdint.h>
#include <string.h>

static struct {
    int running, owner, pid, indexed;
    unsigned events, samples, skipped, errors, changes, matches;
    uint32_t token, index;
    double start, last, poll;
    int state[9];
} mg149;

static void mg149_end(const char *why) {
    if (!mg149.running) return;
    L("MG149 end=%s events=%u loads=%u skipped=%u errors=%u candidates=%u",
      why, mg149.events, mg149.samples, mg149.skipped, mg149.errors, mg149.matches);
    L("MG149 signals local=%u early=%u list=%u detail=%u return=%u cards=%u",
      trial149.local, trial149.before, trial149.focused, trial149.detail, trial149.returned, trial149.cards);
    mg149.running = 0;
}

static int mg149_valid(double now) {
    if (!mg149.running) return 0;
    if (g_pid != mg149.pid || !A[mg149.owner].used || A[mg149.owner].token != mg149.token)
        mg149_end("session");
    else if (now < mg149.last || now - mg149.start >= 90) mg149_end("timeout");
    mg149.last = now;
    return mg149.running;
}

static void mg149_state(double now) {
    int s[] = {g_active, A[mg149.owner].shown, g_inapp, g_homeup, g_focus,
               g_onpage, g_armed, g_phoneseen, live()};
    if (mg149.changes && !memcmp(mg149.state, s, sizeof s)) return;
    if (++mg149.changes > 512) { mg149_end("state-limit"); return; }
    memcpy(mg149.state, s, sizeof s);
    L("MG149 +%.0f state ownerActive=%d shown=%d inapp=%d home=%d focus=%d page=%d armed=%d phone=%d live=%d",
      (now-mg149.start)*1000, s[0]==mg149.owner,s[1],s[2],s[3],s[4],s[5],s[6],s[7],s[8]);
}

static const char *mg149_kind(const uint32_t *e) {
    if (e[1] == 0x984750e7u) {
        if (e[2] == 0xbb08193cu) return "scooter-focus";
        if (e[2] == A[mg149.owner].id) return "garage-focus";
        return "focus";
    }
    if (e[1] != 0xb841988cu) return "other";
    switch (e[2]) {
        case 0x2de38b54u: return "local-probe";
        case 0xc8d5fc53u: return "garage-probe";
        case 0x68446196u: return "start";
        case 0x0ca5723eu: return "stop";
        case 0xe15de0a1u: return "launch";
        case 0x2550b557u: return "vehicle-card";
        case 0x728e4b44u: return "exit";
        default: return "select";
    }
}

static void mg149_event(const uint32_t e[4]) {
    int begin = e[1]==0xb841988cu && e[2]==0x68446196u;
    // A verified row can gain focus before a manual BEGIN. The route and
    // review still require the real launch event and a matching native row.
    if(e[1]==0x984750e7u && e[2]==0xbb08193cu && g_inapp && g_active>=0 &&
       A[g_active].used && A[g_active].ready && !A[g_active].stale &&
       A[g_active].iv[1]==1 && A[g_active].iv[4]==1 &&
       !strcmp(A[g_active].slug,"garagename") && !strcmp(A[g_active].version,"1.49")){
        begin=1;
        L("MG170 verified focus choice=%d",A[g_active].iv[0]);
    }
    if (!begin && !mg149.running) return;
    double now = phone_now();
    if (begin && g_active >= 0 && A[g_active].used && !strcmp(A[g_active].slug,"garagename")) {
        mg149_end("restart");
        if (!g_build_known || !g_inapp || !live()) { L("MG149 rejected start"); return; }
        memset(&mg149, 0, sizeof mg149);
        mg149.running=1; mg149.owner=g_active; mg149.pid=g_pid; mg149.token=A[g_active].token;
        mg149.start=mg149.last=now;
        mg149.indexed=!dr(LIDX, &mg149.index, 4);
        if (!mg149.indexed) mg149.errors++;
        L("MG149 begin app=%08x", (unsigned)A[g_active].id);
    }
    if (!mg149_valid(now)) return;
    if (mg149.events >= 512) { mg149_end("event-limit"); return; }
    mg149_state(now);
    if (!mg149.running) return;
    observe149(e);
    L("MG149 +%.0f ev=%u %s [%08x %08x %08x %08x]", (now-mg149.start)*1000,
      ++mg149.events, mg149_kind(e), e[0], e[1], e[2], e[3]);
    if (e[1]==0xb841988cu && e[2]==0x0ca5723eu && g_active==mg149.owner) mg149_end("manual");
}

/* FruitBasket records only length, head and tail. These are candidates, never IDs. */
static uint32_t mg149_signature(const uint8_t *r) {
    uint32_t h=2166136261u;
    for (int i=8; i<32; ++i) h=(h^r[i])*16777619u;
    return h;
}
#include "candidates146.h"

static void mg149_tick(void) {
    if (!mg149.running) return;
    double now=phone_now();
    if (!mg149_valid(now)) return;
    mg149_state(now);
    if (!mg149.running || now < mg149.poll) return;
    mg149.poll=now+0.02;
    uint32_t end, confirm;
    if (dr(LIDX,&end,4)) { mg149.errors++; return; }
    if (!mg149.indexed) { mg149.index=end; mg149.indexed=1; return; }
    if (end==mg149.index) return;
    uint8_t rows[8][32];
    if (dr(LRING, rows, sizeof rows) || dr(LIDX,&confirm,4) || confirm!=end) {
        mg149.errors++; return;
    }
    uint32_t count=end-mg149.index;
    if (count>0x7fffffffu) { mg149_end("counter-reset"); return; }
    if (count>8) {
        mg149.skipped+=count-8;
        L("MG149 +%.0f load-gap=%u", (now-mg149.start)*1000, count-8);
        mg149.index=end-8;
    }
    while (mg149.index!=end) {
        const uint8_t *r=rows[mg149.index & 7];
        uint32_t size;
        memcpy(&size,r,4);
        const char *name=mg146_candidate(size,mg149_signature(r));
        if (name) {
            L("MG149 +%.0f candidate=%s seq=%u bytes=%u", (now-mg149.start)*1000,
              name,mg149.index,size);
            mg149.matches++;
        }
        mg149.index++;
        if (++mg149.samples>=4096) { mg149_end("load-limit"); return; }
    }
}
