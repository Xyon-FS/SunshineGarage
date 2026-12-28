"""Exercise the actual photo scheduler with synthetic storage and time."""
from pathlib import Path
import subprocess
import sys
import tempfile

host = (Path(sys.argv[1]) / 'host.c').read_text()


def section(start, end):
    a = host.index(start)
    return host[a:host.index(end, a)]


source = r'''
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define NAPPS 1
#define L(...) ((void)0)
#define pic_shared(x) 0
#define tex_taken(a,b) 0
#define live_owns(p) 0
#define live_ring(p) NULL
#define live_end(a,b) ((void)0)
#define match316(a,b,c) 0
#define pic_painted_by_other(p,f) 0
struct pic {
    uint64_t key,mem,owned,tex;
    int done,live,icon,w,h,gen,dgen,sok,clash,repaint,pair_tag,nre,attempts;
    unsigned size;
    double tre,retry_at;
    unsigned char data[64], *orig;
    char painted[65];
};
static struct app {
    int used,shown,npics,card_art;
    const char *slug;
    struct pic pic[2];
} A[]={{.used=1,.shown=1,.npics=2,.slug="garagename"}};
static struct {double paint,done;} trace316;
static int g_active, g_card=-1, GLYPH_KEYS[1], paused, missing;
static double now=10;
    static int writes, fail, backup_error;
static unsigned char pixels[64];
static int paused332(void) { return paused; }
static double phone_now(void) { return now; }
static int tex_find(struct pic *p) { return !missing; }
static int tex_check(uint64_t tex,struct pic *p,uint64_t *mem) {
    *mem = 1;
    return !missing;
}
static int dr(uint64_t mem,void *out,size_t size) {
    if (size==64 && backup_error) return -1;
    memcpy(out,pixels+mem-1,size);
    return 0;
}
static int pic_paint(struct pic *p,uint64_t mem) {
    writes++;
    p->sok = writes>fail;
    p->repaint = !p->sok;
    memcpy(pixels,p->data,p->sok ? 64 : 32);
    return p->repaint;
}
'''
source += section('#define REPAINT_S ', '// Do not reset the shared cursor.')
source += section('static int pic_retries(', 'static void pics_tick(')
source += r'''
int main(void) {
    struct pic *p=&A[0].pic[0];
    *p=(struct pic){.key=1,.done=1,.tex=1,.size=64};
    pixels[63]=7; // same first 16 bytes, different image
    backup_error=1;
    pic_tick(0,0);
    assert(!p->orig && !writes && !p->mem);
    now+=.021; backup_error=0; missing=1;
    assert(pic_retries(now) && !writes);
    now+=.041; missing=0; paused=1;
    assert(!pic_retries(now) && !writes);
    paused=0;
    assert(pic_retries(now) && writes==1 && p->orig && p->orig[63]==7);
    assert(p->mem && g_shown_due && !p->attempts);
    puts("PASS backup failure, temporary texture loss, resume and matching corner");

    p->mem=0; writes=0; fail=2; g_shown_due=0;
    pic_tick(0,0);
    assert(writes==1 && !p->mem && !g_shown_due);
    now+=.021;
    assert(pic_retries(now) && writes==2 && !g_shown_due);
    now+=.041;
    assert(pic_retries(now) && writes==3 && p->mem && g_shown_due);
    assert(!p->attempts && !next_pic_retry && p->orig[63]==7);
    pixels[0]=1; pic_tick(0,0);
    assert(writes==4);
    pixels[0]=1; now+=1; pic_tick(0,0);
    assert(writes==4 && !next_pic_retry);
    puts("PASS transient failures, immediate confirmation and overwrite cooldown");

    p->mem=0; writes=0; fail=20; g_shown_due=0;
    pic_tick(0,0);
    for (int i=0;i<10;i++) { now+=.070; pic_retries(now); }
    assert(writes==4 && !next_pic_retry && !g_shown_due);
    free(p->orig);
    puts("PASS bounded photo retries");
    *p=(struct pic){.key=1,.done=1,.tex=1,.size=64};
    memset(pixels,0,sizeof pixels);
    writes=fail=0;
    pic_tick(0,0);
    assert(p->orig && p->mem && p->owned);
    p->mem=0; p->data[63]=9;
    pic_tick(0,0);
    assert(writes==2 && pixels[63]==9 && p->orig && p->orig[63]==0);
    free(p->orig);
    puts("PASS identical first image retains original for later changes");
}
'''

with tempfile.TemporaryDirectory() as work:
    subprocess.run(['cc', '-std=gnu11', '-O2', '-x', 'c', '-', '-o', 'check'],
                   input=source, text=True, cwd=work, check=True)
    subprocess.run(['./check'], cwd=work, check=True)
