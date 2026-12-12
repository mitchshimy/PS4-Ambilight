// Runs app_download.c's real flow on a PC over a fake disk, with the network calls stubbed.
// Run from companion-app/. Build:
//   gcc -w -Iinclude -Isource -I../common -I<dir with the orbis/libkernel.h stand-in> -I/usr/include/SDL2 \
//       -o /tmp/test_app_download tests/test_app_download.c source/sha256.c -lSDL2
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../source/app_download.c"

hen_kind active_hen = HEN_GOLDHEN;
AmbientConfig g_cfg;
UiState g_state;
bool g_dirty;
void set_status(const char *m, bool e) { snprintf(g_state.statusLine, sizeof(g_state.statusLine), "%s", m); g_state.statusIsError = e; g_dirty = true; }
void render_and_present(void) {}
void refresh_dev_base_url(void) {}

// ---- the fake disk ----
#define MAXF 16
static char g_files[MAXF][96];
static int g_nfiles;
static bool g_pkgDir;           // /data/pkg exists
static bool g_canMkdir;         // it can be made when missing
static int g_downloads, g_notifications;
static bool g_wrongIdentity;
void app_notify(bool essential, const char *fmt, ...) { assert(essential && strstr(fmt,"Install manually")); g_notifications++; }
ssize_t sceKernelRead(int32_t fd, void *buf, size_t n) { (void)fd; assert(n==0x64); memset(buf,0,n); memcpy(buf,"\x7f" "CNT",4); if (!g_wrongIdentity) memcpy((char*)buf+0x40,"IV0000-SHMY00091_00-PS4AMBILIGHT0000",36); return n; }
static bool g_renameFails;
static int g_unlinks;
static int file_idx(const char *p) { for (int i = 0; i < g_nfiles; i++) if (!strcmp(g_files[i], p)) return i; return -1; }
static bool has(const char *p) { return file_idx(p) >= 0; }
static void add(const char *p) { if (!has(p)) snprintf(g_files[g_nfiles++], 96, "%s", p); }
static void del(const char *p) { int i = file_idx(p); if (i >= 0) { memmove(g_files[i], g_files[g_nfiles - 1], 96); g_nfiles--; } }
int32_t sceKernelOpen(const char *p, int fl, int m)
{
    (void)m;
    if (!strncmp(p, "/data/pkg/", 10) && !g_pkgDir) return -1;
    if (fl & ORBIS_O_CREAT) add(p); else if (!has(p)) return -1;
    return 3;
}
int32_t sceKernelClose(int32_t fd) { (void)fd; return 0; }
int32_t sceKernelMkdir(const char *p, int m) { (void)m; assert(!strcmp(p, "/data/pkg") || !strcmp(p,"/data/pkgs")); if (g_pkgDir || !g_canMkdir) return -1; g_pkgDir = true; return 0; }
int32_t sceKernelUnlink(const char *p) { g_unlinks++; del(p); return 0; }
int32_t sceKernelRename(const char *a, const char *b) { if (g_renameFails || !has(a)) return -1; del(a); add(b); return 0; }

// ---- the fake network ----
static bool g_haveVersion, g_pkgAsset, g_shaAsset, g_netFail, g_shaFail;
static const char *g_bytes, *g_shaText;
bool resolve_asset_url(const char *n, char *o, size_t sz, const char **acc)
{
    *acc = NULL;
    if (!strcmp(n, APP_PKG_ASSET_NAME) && !g_pkgAsset) return false;
    if (!strcmp(n, APP_PKG_CHECKSUM_ASSET_NAME) && !g_shaAsset) return false;
    snprintf(o, sz, "http://test/%s", n); return true;
}
bool http_download(const char *url, const char *dst, uint8_t d[SHA256_DIGEST_SIZE], const char *acc)
{
    (void)url; (void)acc;
    g_downloads++;
    if (g_netFail) return false;
    add(dst);
    Sha256Ctx c; sha256_init(&c); sha256_update(&c, (const uint8_t *)g_bytes, strlen(g_bytes)); sha256_final(&c, d);
    return true;
}
bool http_download_text(const char *url, char *b, size_t n, const char *acc)
{ (void)url; (void)acc; if (g_shaFail) return false; snprintf(b, n, "%s", g_shaText); return true; }
const char *app_update_version(void) { return g_haveVersion ? "1.03" : ""; }

static char g_goodSha[SHA256_HEX_SIZE], g_goodLine[200];
static void reset(void)
{
    memset(&g_state, 0, sizeof(g_state)); g_dirty = false; g_notifications=0; g_wrongIdentity=false; g_nfiles = 0; g_unlinks = 0; g_downloads = 0; g_canMkdir = false;
    g_pkgDir = true; g_renameFails = false; g_haveVersion = g_pkgAsset = g_shaAsset = true;
    g_netFail = g_shaFail = false; g_bytes = "pkg bytes"; g_shaText = g_goodLine;
}

int main(void)
{
    uint8_t d[SHA256_DIGEST_SIZE]; Sha256Ctx c; sha256_init(&c); sha256_update(&c, (const uint8_t *)"pkg bytes", 9); sha256_final(&c, d);
    sha256_to_hex(d, g_goodSha);
    snprintf(g_goodLine, sizeof(g_goodLine), "%s  %s\n", g_goodSha, APP_PKG_ASSET_NAME);
    const char *P = "/data/pkg/ps4-ambilight-app-1.03.pkg";
    const char *LEG = "/data/pkg/ps4-ambilight-app.pkg", *PART = "/data/pkg/ps4-ambilight-app.pkg.part";
    char sp[96]; assert(app_pkg_saved_path(1, 3, sp, sizeof(sp)) && !strcmp(sp, P));

    reset(); do_app_update_download();                       // 1: the normal case
    assert(has(P) && !has(PART) && g_nfiles == 1);
    assert(!strcmp(g_state.appPkgPath, P) && !g_state.statusIsError && strstr(g_state.statusLine, "downloaded") && strstr(g_state.statusLine, "/data/pkg"));

    reset(); g_pkgDir = false; g_canMkdir = true; do_app_update_download();   // 2: no /data/pkg yet: it is made
    assert(g_pkgDir && has(P) && g_nfiles == 1 && !strcmp(g_state.appPkgPath, P));

    reset(); g_pkgDir = false; do_app_update_download();     // 2b: it can't be made: an error, nothing downloaded or saved
    assert(g_nfiles == 0 && g_downloads == 0 && !g_state.appPkgPath[0] && g_state.statusIsError && strstr(g_state.statusLine, "/data/pkg"));

    reset(); g_shaText = "0000  x\n"; do_app_update_download();   // 3: wrong checksum: nothing is left behind
    assert(g_nfiles == 0 && !g_state.appPkgPath[0] && g_state.statusIsError && strstr(g_state.statusLine, "checksum"));

    reset(); g_bytes = "tampered"; do_app_update_download();      // 3b: the file differs from the published sum
    assert(g_nfiles == 0 && !g_state.appPkgPath[0] && g_state.statusIsError);

    reset(); g_netFail = true; do_app_update_download();     // 4: download fails
    assert(g_nfiles == 0 && !g_state.appPkgPath[0] && g_state.statusIsError && strstr(g_state.statusLine, "network"));

    reset(); g_shaFail = true; do_app_update_download();     // 5: checksum can't be fetched: the file is not kept
    assert(g_nfiles == 0 && !g_state.appPkgPath[0] && g_state.statusIsError);

    reset(); add("/data/pkg/ps4-ambilight-app-1.00.pkg"); add("/data/pkg/ps4-ambilight-app-1.02.pkg"); add(LEG); add(PART);
    add("/data/pkg/other-game.pkg"); add("/data/pkg/ps4-ambilight-app-notes.txt");
    do_app_update_download();                                 // 6: our older packages go, anything else in the folder stays
    assert(has(P) && has("/data/pkg/other-game.pkg") && has("/data/pkg/ps4-ambilight-app-notes.txt") && g_nfiles == 3);

    reset(); add("/data/pkg/ps4-ambilight-app-1.02.pkg"); add(LEG); g_netFail = true; do_app_update_download();
    assert(g_nfiles == 2 && has(LEG) && has("/data/pkg/ps4-ambilight-app-1.02.pkg")); // 6b: preserve old packages on failure

    reset(); add("/data/pkg/ps4-ambilight-app-1.02.pkg"); g_pkgAsset = false; do_app_update_download();   // 7: the release has no package: the old copy stays
    assert(has("/data/pkg/ps4-ambilight-app-1.02.pkg") && g_state.statusIsError && strstr(g_state.statusLine, APP_PKG_ASSET_NAME));
    reset(); add("/data/pkg/ps4-ambilight-app-1.02.pkg"); g_shaAsset = false; do_app_update_download();
    assert(has("/data/pkg/ps4-ambilight-app-1.02.pkg") && g_state.statusIsError && strstr(g_state.statusLine, ".sha256"));

    reset(); g_haveVersion = false; do_app_update_download();     // 8: no newer app known: nothing happens at all
    assert(g_nfiles == 0 && g_unlinks == 0 && g_state.statusLine[0] == '\0' && !g_dirty);

    reset(); g_renameFails = true; do_app_update_download();      // 9: the final rename fails
    assert(g_nfiles == 0 && !g_state.appPkgPath[0] && g_state.statusIsError);

    reset(); do_app_update_download(); do_app_update_download();  // 10: twice in a row: still one copy
    assert(has(P) && g_nfiles == 1 && g_downloads==1 && g_notifications==1);

    reset(); active_hen=HEN_NEXHEN; add("/data/pkg/other-game.pkg"); do_app_update_download(); assert(has("/data/pkgs/ps4-ambilight-app-1.03.pkg") && has("/data/pkg/other-game.pkg"));
    reset(); active_hen=HEN_PS4HEN; do_app_update_download(); assert(has(P) && g_notifications==1);
    reset(); g_wrongIdentity=true; do_app_update_download(); assert(g_nfiles==0 && g_state.statusIsError && !g_notifications && strstr(g_state.statusLine,"identity"));
    // Every failure must preserve both old and same-version packages.
    for (int failure = 0; failure < 6; failure++) {
        reset(); add(LEG); add(P); add("/data/pkg/ps4-ambilight-app-1.02.pkg");
        if (failure == 0) g_netFail = true;
        if (failure == 1) g_shaFail = true;
        if (failure == 2) g_shaText = "bad";
        if (failure == 3) g_wrongIdentity = true;
        if (failure == 4) g_renameFails = true;
        if (failure == 5) g_pkgDir = false;
        do_app_update_download();
        assert(has(LEG) && has(P) && has("/data/pkg/ps4-ambilight-app-1.02.pkg"));
        assert(g_state.statusIsError && !g_notifications);
    }
    reset(); active_hen = HEN_NEXHEN;
    add("/data/pkgs/ps4-ambilight-app-1.02.pkg");
    add("/data/pkgs/ps4-ambilight-app-1.04.pkg");
    add("/data/pkg/ps4-ambilight-app-1.02.pkg");
    add("/data/pkgs/other.pkg");
    do_app_update_download();
    assert(!has("/data/pkgs/ps4-ambilight-app-1.02.pkg"));
    assert(has("/data/pkgs/ps4-ambilight-app-1.03.pkg") && has("/data/pkgs/ps4-ambilight-app-1.04.pkg"));
    assert(has("/data/pkg/ps4-ambilight-app-1.02.pkg") && has("/data/pkgs/other.pkg"));
    printf("app download: all ok\n");
    return 0;
}
