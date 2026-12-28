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
