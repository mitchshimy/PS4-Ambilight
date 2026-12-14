// Downloads the newest companion app .pkg into /data/pkg for the console's own package installer, and checks it.
// The app can't install a package itself, so this is where it stops.

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <orbis/libkernel.h>

#include "app_download.h"
#include "notify.h"
#include "hen_detect.h"
#include "app_paths.h"
#include "app_state.h"
#include "app_update.h"
#include "net_http.h"
#include "plugin_common.h"
#include "sha256.h"
#include "update_check.h"

// Removes our own earlier packages, by name (nothing else in the folder is touched): every supported version strictly older than this one,
// the unversioned name earlier builds used, and the legacy unversioned package.
static void remove_old_app_packages(const char *dir, int major, int minor)
{
    char p[96];
    for (int ma = 1; ma <= major && ma <= 20; ma++)
        for (int mi = 0; mi <= 99 && (ma < major || mi < minor); mi++)
            if (app_pkg_saved_path_in(dir, ma, mi, p, sizeof(p))) sceKernelUnlink(p);
    snprintf(p, sizeof(p), "%s/%s", dir, APP_PKG_ASSET_NAME); sceKernelUnlink(p);
}

static bool package_identity(const char *path)
{
    unsigned char h[0x64];
    int32_t fd = sceKernelOpen(path, 0, 0);
    if (fd < 0) return false;
    ssize_t n = sceKernelRead(fd, h, sizeof(h));
    sceKernelClose(fd);
    return n == sizeof(h) && !memcmp(h, "\x7f" "CNT", 4) &&
        !memcmp(h + 0x40, "IV0000-SHMY00091_00-PS4AMBILIGHT0000", 36);
}

void do_app_update_download(void)
{
    if (!app_update_version()[0] || g_state.appPkgPath[0]) return;
    int major, minor;
    char target[96], part[96], msg[160];
    const char *dir = active_hen == HEN_NEXHEN ? APP_NEX_PKG_DIR : APP_PKG_DIR;
    snprintf(part, sizeof(part), "%s/%s.part", dir, APP_PKG_ASSET_NAME);
    if (!app_version_parse(app_update_version(), &major, &minor) || !app_pkg_saved_path_in(dir, major, minor, target, sizeof(target))) {
        set_status("App download failed: the new version number isn't usable.", true);
        return;
    }
    refresh_dev_base_url();
    set_status("Looking up the app package...", false);
    render_and_present();

    char pkgUrl[256], shaUrl[256];
    const char *accept = NULL;
    if (!resolve_asset_url(APP_PKG_ASSET_NAME, pkgUrl, sizeof(pkgUrl), &accept)) {
        set_status("App download failed: couldn't find " APP_PKG_ASSET_NAME " in the latest release.", true);
        return;
    }
    if (!resolve_asset_url(APP_PKG_CHECKSUM_ASSET_NAME, shaUrl, sizeof(shaUrl), &accept)) {
        set_status("App download failed: couldn't find " APP_PKG_CHECKSUM_ASSET_NAME " in the latest release.", true);
        return;
    }

    // Create the selected HEN package directory if missing.
    APP_MKDIR(dir);
    g_state.appPkgPath[0] = '\0';

    int32_t probe = sceKernelOpen(part, ORBIS_O_CREAT_TRUNC_WRONLY, 0777);
    if (probe < 0) {
        snprintf(msg, sizeof(msg), "App download failed: could not write to %s.", dir);
        set_status(msg, true);
        return;
    }
    sceKernelClose(probe);

    set_status("Downloading the app package...", false);
    render_and_present();
    uint8_t digest[SHA256_DIGEST_SIZE];
    if (!http_download(pkgUrl, part, digest, accept)) {
        sceKernelUnlink(part);
        set_status("App download failed -- check your network and try again.", true);
        return;
    }

    set_status("Verifying checksum...", false);
    render_and_present();
    char expectedHex[512];
    if (!http_download_text(shaUrl, expectedHex, sizeof(expectedHex), accept)) {
        sceKernelUnlink(part);
        set_status("App download failed: couldn't fetch the checksum for verification.", true);
        return;
    }
    char actualHex[SHA256_HEX_SIZE];
    sha256_to_hex(digest, actualHex);
    if (!sha256_hex_matches(actualHex, expectedHex)) {
        sceKernelUnlink(part);
        set_status("App download failed: checksum mismatch -- the file was deleted.", true);
        return;
    }

    if (!package_identity(part)) {
        sceKernelUnlink(part);
        set_status("App download failed: wrong package identity.", true);
        return;
    }

    // Flush the file, then rename it into place, so the installer never sees a half-written package.
    int32_t fd = sceKernelOpen(part, 0, 0777);
    if (fd >= 0) { fsync(fd); sceKernelClose(fd); }
    if (sceKernelRename(part, target) < 0) {
        sceKernelUnlink(part);
        set_status("App download failed: couldn't save the package.", true);
        return;
    }

    // Only remove older packages once the verified replacement is safely published.
    set_status("Cleaning up older Ambilight packages...", false);
    render_and_present();
    remove_old_app_packages(dir, major, minor);
    snprintf(g_state.appPkgPath, sizeof(g_state.appPkgPath), "%s", target);
    snprintf(msg, sizeof(msg), "App update downloaded and verified in %s. Install manually.", dir);
    set_status(msg, false);
    app_notify(true, "PS4 Ambilight update ready in %s. Install manually using your HEN package installer.", dir);
    g_dirty = true;
}
