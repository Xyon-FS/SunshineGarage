"""Desktop regression checks against the assembled SDK tree. No console required."""
from pathlib import Path
import subprocess
import sys
import tempfile

runtime = Path(sys.argv[1]).resolve()
host = (runtime / 'host.c').read_text()


def section(start, end):
    a = host.index(start)
    return host[a:host.index(end, a)]


# Use the host's actual persistence routines with a temporary working directory
# and synthetic identifiers. No platform calls or game data.
source = r'''
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "kwrap.c"
static int copies;
int __real_kernel_proc_copyin(pid_t p, const void *b, intptr_t a, size_t n) { copies++; return 0; }
int __real_kernel_proc_copyout(pid_t p, intptr_t a, void *b, size_t n) { copies++; return 0; }
#define L(...) ((void)0)
#define CP_N 8
#define CP_LO 0x1000
#define CP_HI 0x2000
#define CODEF "ledger"
#define GMF "graphics"
#define HKF "events"
#define ROF "resources"
#define APPID 1
#define SESSION 2
#define HOST_ID 3
static int g_pid=17, offline, empty;
static uint32_t session=42;
static int cp_module(void) { return 1; }
static int dr(uint64_t a, void *out, size_t n) {
    if (offline) return -1;
    if (a == APPID || a == SESSION) {
        uint32_t v = a == APPID ? HOST_ID : session;
        assert(n == sizeof v);
        memcpy(out, &v, n);
    } else memset(out, empty ? 0 : 1, n);
    return 0;
}
'''
source += section('static struct { char tag[32]; uint64_t at; uint32_t len; } g_cp[',
                  'static int cp_reach(')
source += section('static void dp_load(const char *b) {', '#define PH_CODE_PENDING')
source += 'static int g_dpwn, g_dpcall; static double g_dpfail;\n'
source += section('static void dp_reset_pending(', 'static void dp_tick(')
assert 'dp_reset_pending();' in section('if (p != g_pid) {', 'g_pid = p; state = 0;')
textures = (runtime / 'owntex.c').read_text()
source += r'''
#define kernel_proc_copyin __real_kernel_proc_copyin
#define kernel_proc_copyout __real_kernel_proc_copyout
static int ot_game_ok(void) { return 1; }
'''
source += textures[textures.index('static int ot_piece('):textures.index('static int ot_dr(')]
source += r'''
static void put(const char *name, const char *text) {
    FILE *f = fopen(name, "w");
    assert(f && fputs(text, f) >= 0 && !fclose(f));
}
static void reload(void) { g_cppid = g_dppid = -1; g_cpok = 0; }
int main(void) {
    g_dpwn = 3; g_dpcall = 9; g_dpfail = 99;
    dp_reset_pending();
    assert(!g_dpwn && !g_dpcall && !g_dpfail);
    puts("PASS pending requests dropped on process switch");
    assert(!fb_gpu_range(FB_GPU_LO, 0));
    assert(!fb_gpu_range(FB_GPU_LO-1, 1));
    assert(fb_gpu_range(FB_GPU_LO-1, 2));
    assert(fb_gpu_range(FB_GPU_HI-1, 1));
    assert(!fb_gpu_range(FB_GPU_HI, 1));
    char buffer[2];
    assert(__wrap_kernel_proc_copyin(1,buffer,FB_GPU_LO-1,2) != 0);
    assert(__wrap_kernel_proc_copyout(1,FB_GPU_LO-1,buffer,2) != 0);
    assert(ot_xfer(FB_GPU_LO-1,buffer,2,0) != 0);
    assert(ot_xfer(FB_GPU_LO-1,buffer,2,1) != 0);
    assert(!copies);
    assert(!ot_xfer(0x1000,buffer,1,1) && copies == 1);
    copies = 0;
    assert(!__wrap_kernel_proc_copyout(1,0x1000,buffer,1) && copies == 1);
    puts("PASS copy boundaries and rejection before partial transfer");

    put(CODEF,"pid 17 session 2a\nD 3000 65536\nd 3010 16 first\n");
    put(GMF,"previous"); put(HKF,"previous"); put(ROF,"previous");
    offline=1;
    assert(!cp_session() && !access(GMF,F_OK));
    offline=0;
    assert(cp_session() && g_dpn==1 && g_dpbase==0x3000 && !access(HKF,F_OK));
    reload(); session++;
    assert(cp_session() && !g_cpn && !g_dpn && !g_dpbase);
    assert(access(GMF,F_OK) && access(HKF,F_OK) && access(ROF,F_OK));
    reload(); put(CODEF,"pid 17\n1000 16 example\n");
    assert(cp_session() && g_cpn==1 && g_cpses==session);
    reload(); empty=1;
    assert(cp_session() && g_cpn==1); // saved with the current session
    reload(); put(CODEF,"pid 17\n1000 16 example\n");
    assert(cp_session() && !g_cpn);
    reload(); put(GMF,"keep"); put(CODEF,"pid 17 sess");
    assert(!cp_session() && !access(GMF,F_OK));
    const char *bad[] = {
        "pid 17 sess\n", "pid 17 session xyz\n", "pid 17 session 2a extra\n",
        "pid 17 session \n1000 16 example\n", "pid 17 session 123456789\n",
        "pid 17 session invalid\n1000 16 example\nD 3000 65536\nd 3010 16 first\n",
        "pid 2147483648\n", "pid -1\n", "pid 17junk\n"
    };
    for (size_t i=0; i<sizeof bad/sizeof bad[0]; ++i) {
        put(CODEF,bad[i]);
        assert(!cp_session() && !access(GMF,F_OK));
        FILE *f=fopen(CODEF,"r"); char saved[256]={0};
        assert(f && fread(saved,1,sizeof saved,f)==strlen(bad[i]) && !fclose(f));
        assert(!strcmp(saved,bad[i]));
    }
    puts("PASS malformed session records preserved");
    assert(!unlink(CODEF) && !mkdir(CODEF,0700));
    assert(!cp_session() && !access(GMF,F_OK));
    assert(!rmdir(CODEF) && !mkdir(HKF,0700));
    assert(!cp_session() && !access(GMF,F_OK));
    assert(!rmdir(HKF) && !mkdir(CODEF ".new",0700));
    assert(!cp_session());
    assert(!rmdir(CODEF ".new"));
    session=0; assert(cp_session());
    session=55; offline=1; cp_hooked(); assert(!g_cpses);
    offline=0; cp_hooked(); assert(g_cpses==55);
    assert(!mkdir(CODEF ".new",0700));
    assert(!cp_save() && cp_unsaved && !cp_session());
    assert(!rmdir(CODEF ".new"));
    assert(cp_session() && !cp_unsaved);
    puts("PASS session reuse, stale PID, legacy records, I/O errors and retry");
}
'''

with tempfile.TemporaryDirectory() as work:
    subprocess.run(['cc', '-std=gnu11', '-O2', '-ffunction-sections', '-Wl,--gc-sections',
                    '-pthread', '-I', str(runtime), '-x', 'c', '-', '-o', 'check'],
                   input=source, text=True, cwd=work, check=True)
    subprocess.run(['./check'], cwd=work, check=True)

# Exercise the exact session observer with a fake clock and counter.
observer = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define L(...) ((void)0)
#define NC_SETTLE_S 10
enum { CTL=0, FB_NC_BEAT=0, H_PP=0 };
static int changed385,moving358,gap372,startup_gap400,g_ncon=1,g_nt=1,g_hmask=1;
static struct { int ped; double start,last; } world358;
static uint32_t counter;
static int dr(int unused, uint32_t *beat, int size){ *beat=counter; return 0; }
''' + section('static int activity332(double now,int reset){','static void tick332(double now){') + r'''
int main(void){
    assert(!activity332(0,1));
    assert(!activity332(.080,0));
    assert(!activity332(.170,0));
    assert(!activity332(.249,0));
    assert(activity332(.250,0));
    ++counter;
    assert(activity332(.270,0));
    assert(activity332(.360,0)); // recovery interrupted after 90 ms
    for(int ms=370;ms<=700;ms+=30){
        ++counter;
        assert(activity332(ms/1000.,0));
    }
    ++counter;
    assert(!activity332(.733,0));
    assert(activity332(.900,0) && gap372); // sample gap, independent of the counter
    assert(!activity332(1,1));
    for(int ms=1100;ms<=3100;ms+=100){
        assert(!activity332((ms-20)/1000.,0));
        ++counter;
        assert(!activity332(ms/1000.,0));
    }
    puts("PASS session hold, short stalls, interrupted recovery and sampling gaps");
}
'''
with tempfile.TemporaryDirectory() as work:
    subprocess.run(['cc', '-std=gnu11', '-O2', '-x', 'c', '-', '-o', 'observer'],
                   input=observer, text=True, cwd=work, check=True)
    subprocess.run(['./observer'], cwd=work, check=True)

home = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define CLIENT353 "garagename"
#define L(...) ((void)0)
static int g_active,g_inapp=1,g_held=1,loaded_home,hidden;
static uint32_t g_hold4[4]={0,0,0x1402},g_lastgrid=0x1402;
static struct app { int used,ready,shown,stale; const char *slug; uint32_t id; }
    A[]={{1,1,1,0,CLIENT353,0x1402}};
static void native_grid_focus(const uint32_t *e){ assert(e==g_hold4); g_inapp=0; }
static void shown_tick(void){ assert(!g_inapp); hidden++; }
''' + section('static int own_home_focus(void){','static void focus_loaded(void) {') + r'''
int main(void){
    uint32_t launch[]={0,0xb841988c,0xe15de0a1,0};
    uint32_t widget[]={0,0xb841988c,0xf17981d3,0};
    assert(!confirm_home_launch(1,launch));
    assert(!confirm_home_launch(0,widget));
    A[0].stale=1;assert(!confirm_home_launch(0,launch));A[0].stale=0;
    g_lastgrid++;assert(!confirm_home_launch(0,launch));g_lastgrid--;
    assert(!hidden && confirm_home_launch(0,launch) && hidden==1);
    g_inapp=1;assert(!confirm_home_launch(0,launch));
    loaded_home=1;assert(confirm_home_launch(0,launch) && hidden==2 && g_inapp);
}
'''
with tempfile.TemporaryDirectory() as work:
    subprocess.run(['cc', '-std=gnu11', '-O2', '-x', 'c', '-', '-o', 'home'],
                   input=home, text=True, cwd=work, check=True)
    subprocess.run(['./home'], cwd=work, check=True)
    print('PASS confirmed Home relaunch excludes Retrieve, widgets and stale focus')
# Compile the actual host and client gates with synthetic metadata and a single
# simulated phone check. The test never attaches to a game.
client = (runtime / 'client.c').read_text()
gates = r"""
#include <assert.h>
#define SG_PARAM "meta"
#define SG_MOUNT "patch"
#define FB_SYMS_PATH "symbols"
#include "fbgame.h"
#include "sg_metadata.h"
#define L(...) ((void)0)
#define APP_GAME SG_VERIFIED_VERSION
#define APP_REQ_GAME 0
#define SUNSHINE_LABEL "SunshineGarage"
static int g_game, g_build_known, reference_checked, fail_check;
static double profile_wait_start, now;
static enum sg_profile session_profile;
static const char *message;
static void notify(const char *s){ message=s; }
static double phone_now(void){return now;}
static void phone_require(int i,int yes){}
static const struct { const char *name; int site; uint32_t crc; } SITES[]={{"mock",0,1}};
static int prw(int at,void *out,size_t n,int mode){memset(out,0,n);return 0;}
static uint32_t crc32c(const uint8_t *b,size_t n){return fail_check?2:1;}
static void save(const char *path,const char *s){
    FILE *f=fopen(path,"w");assert(f && fputs(s,f)>=0 && !fclose(f));
}
""" + section('static int game_build_ok(void)', "// The control block's page") + client[
    client.index('static char g_gver['):client.index('int phone_game_read(')] + r"""
int main(void){
    const char *one="{\"contentVersion\":\"01.002.001\"}";
    const char *three="{\"contentVersion\":\"01.003.001\"}";
    now=1; assert(game_build_ok()==-1);
    now=7; assert(!game_build_ok() && strstr(message,"unavailable"));
    save("meta",one); save("patch",three);
    assert(!game_build_ok() && strstr(message,"conflicting"));
    save("meta",three); save("symbols","game 7 01.003.001\n");
    assert(game_build_ok()==-1 && !g_build_known);
    reference_checked=-1;
    assert(!game_build_ok() && strstr(message,"reference mismatch"));
    reference_checked=1; fail_check=1;
    assert(!game_build_ok() && strstr(message,"phone mismatch"));
    g_game=sg_session_pid(7,0,g_build_known,session_profile,1);
    game_tick(now); assert(phone_game_supported()!=1);
    fail_check=0; assert(game_build_ok()==1);
    g_game=sg_session_pid(7,1,g_build_known,session_profile,1);
    save("symbols","game 6 01.003.001\n");
    game_tick(++now); assert(phone_game_supported()!=1);
    save("symbols","game 7 01.003.001\n");
    game_tick(++now); assert(phone_game_supported()==1);
    g_game=0; game_tick(++now); assert(phone_game_supported()!=1);
    save("meta",one);save("patch",one);
    assert(!game_build_ok() && strstr(message,"version changed"));
    session_profile=SG_UNKNOWN;reference_checked=0;
    assert(game_build_ok()==1);
    g_game=7; game_tick(++now);assert(phone_game_supported()==1);
    assert(!strcmp(phone_game_version(),SG_VERIFIED_VERSION));
}
"""
with tempfile.TemporaryDirectory() as work:
    subprocess.run(['cc','-std=gnu11','-I',str(runtime),'-x','c','-','-o','profiles'],
                   input=gates,text=True,cwd=work,check=True)
    subprocess.run(['./profiles'],cwd=work,check=True)
    print('PASS host/client profile gates, stale files, changed metadata and PID reuse')
