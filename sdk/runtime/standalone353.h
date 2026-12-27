/* MG353. One resident client. Only the Home event for this visit may
 * bounce before Scooter Bros focuses its actual vehicle row. */
#define CLIENT353 "garagename"
#define FILE353 PDIR "/garagename.elf"
static struct {
    int pid, owner;
    uint32_t token, id, index;
} tile353;

static void remember353(int k, const uint32_t e[4]) {
    tile353.owner = -1;
    if (k < 0 || e[3] >= 64 || !A[k].ready || A[k].stale || strcmp(A[k].slug, CLIENT353)) return;
    tile353.pid = g_pid;
    tile353.token = A[k].token;
    tile353.id = e[2];
    tile353.index = e[3];
    tile353.owner = k;
    L("MG394 Home id=%x index=%u native=%d", e[2], e[3], g_pggame ? g_pggame : g_glgame);
}

static int bounce353(int k, const uint32_t e[4]) {
    return k >= 0 && k == tile353.owner && g_pid == tile353.pid &&
        A[k].used && A[k].ready && !A[k].stale && tile353.token == A[k].token &&
        tile353.id == e[2] && tile353.index == e[3] &&
        (A[k].id == e[2] || (A[k].fallback &&
          (A[k].fallback == e[2] || ICON_BASE + k == e[2])));
}

static int reg353(const struct ph_reg *r, size_t n) {
    return n == sizeof *r && !strcmp(r->h.slug, CLIENT353) &&
        !strncmp(r->version, "1.49", sizeof r->version) &&
        r->nev == 30 && ((r->build == SCREEN353 && r->screen_size == SCREEN_BYTES353) ||
                         (!r->build && r->screen_size == NEEDS_BYTES353));
}

/* phone_data_alloc uses a fresh socket and the SDK's own slug. */
static int data353(const struct ph_code *q, size_t n) {
    if (n != sizeof *q || q->h.type != PH_DATA ||
        strncmp(q->h.slug, "fbcode", sizeof q->h.slug)) return 0;
    return (q->len == 48 && !strncmp(q->tag,"mg386id",sizeof q->tag)) || (q->len == 3056 && !strncmp(q->tag,"mg370a",sizeof q->tag)) ||
           (q->len == 256 && !strncmp(q->tag,"mg293cmp",sizeof q->tag)) ||
           (q->len == 1280 && !strncmp(q->tag,"mg67scan",sizeof q->tag));
}

static int dirs353(void) {
    const char *dirs[] = {ROOT, PDIR, FB_APPS, FB_APPS "/garagefoto", FB_APPS "/garagefoto/photos"};
    for (size_t i = 0; i < sizeof dirs / sizeof *dirs; i++) {
        struct stat st;
        if (mkdir(dirs[i], 0777) && (errno != EEXIST || stat(dirs[i], &st) || !S_ISDIR(st.st_mode))) return 0;
    }
    return 1;
}

static int image353(const char *p, long len) {
    if (len != SIZE353) return 0;
    struct sha256 sha;
    char hex[65];
    sha256_init(&sha);
    sha256_update(&sha, p, len);
    sha256_hex(&sha, hex);
    return !strcmp(hex, SHA353);
}
