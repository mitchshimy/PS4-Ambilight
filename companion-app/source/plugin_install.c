#include "bundled_plugin_hash.h"
// Installing, enabling and checking the ambient light plugin, and reading GoldHEN's plugin loader
// switch, split out of main.c. The code is as it ran on hardware.

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <orbis/libkernel.h>

#include "app_paths.h"
#include "hen_detect.h"
#include "app_state.h"
#include "file_util.h"
#include "net_http.h"
#include "sha256.h"
#include "update_check.h"
#include "plugin_common.h"
#include "plugin_install.h"
#include "settings.h"
#include "ui_screens.h"
#include "goldhen_config.h"
#include "ps4hen_ini.h"
#include <errno.h>

static bool plugin_exists(void); // defined below; forward-declared for plugin_registration_state()

// Read-only scan of GoldHEN's plugins.ini for an exact, active (i.e. not commented-out) line matching...
// More: docs/code-comments.md (companion-app/source/plugin_install.c:26)
static bool plugin_registered_in_goldhen_ini(void)
{
    const char *path = PLUGIN_PRX_PATH;
    size_t pathLen = strlen(path);
    bool found = false;

    int32_t fd = sceKernelOpen(GOLDHEN_PLUGINS_INI, 0 /* O_RDONLY */, 0777);
    if (fd < 0) return false;
    long size = sceKernelLseek(fd, 0, SEEK_END);
    sceKernelLseek(fd, 0, SEEK_SET);
    if (size > 0) {
        char *buf = (char *)malloc((size_t)size);
        if (buf) {
            long nread = sceKernelRead(fd, buf, (size_t)size);
            long len = (nread > 0) ? nread : 0;
            const char *p = buf, *end = buf + len;
            while (p < end) {
                const char *lineEnd = memchr(p, '\n', (size_t)(end - p));
                if (!lineEnd) lineEnd = end;
                const char *ls = p, *le = lineEnd;
                while (ls < le && (*ls == ' ' || *ls == '\t' || *ls == '\r')) ls++;
                while (le > ls && (le[-1] == ' ' || le[-1] == '\t' || le[-1] == '\r')) le--;
                if ((size_t)(le - ls) == pathLen && memcmp(ls, path, pathLen) == 0) {
                    found = true;
                    break;
                }
                p = (lineEnd < end) ? lineEnd + 1 : end;
            }
            free(buf);
        }
    }
    sceKernelClose(fd);
    return found;
}

/* NexHEN DEFAULT autoload syntax, as defined in its plugins.ini template. */
static bool nex_registered(void) {
    size_t n=0; char *buf=read_small_file("/data/nexHEN/plugins.ini", &n);
    if(!buf) return false;
    bool def=false, used=false, have_section=false, found=false;
    char *save=NULL;
    for(char *line=strtok_r(buf,"\n",&save);line;line=strtok_r(NULL,"\n",&save)) {
        while(*line==' '||*line=='\t')line++;
        if(*line=='[') { if(used || !have_section){def=false;used=false;} have_section=true; if(!strncasecmp(line,"[DEFAULT]",9))def=true; continue; }
        if(!*line||*line==';'||*line=='#')continue;
        used=true; char *end=strpbrk(line,";#\r");if(end)*end=0;
        end=line+strlen(line);while(end>line&&(end[-1]==' '||end[-1]=='\t'))*--end=0;
        if(def && (!strcmp(line,"/data/nexHEN/plugins/ps4_ambient_light.prx?autoload")||!strcmp(line,"/user/data/nexHEN/plugins/ps4_ambient_light.prx?autoload"))) {found=true;break;}
    }
    free(buf);return found;
}
static bool nex_register(void) {
    if(nex_registered()) return true;
    /* SET_PLUGIN: int pid=-1, string basename, bool true, string DEFAULT. */
    static const unsigned char req[]={0,0,0,5,0,255,255,255,255,
        3,0,0,0,21,'p','s','4','_','a','m','b','i','e','n','t','_','l','i','g','h','t','.','p','r','x',
        2,1,3,0,0,0,7,'D','E','F','A','U','L','T'};
    char reply[256]={0};
    if (!hen_ipc_request(req,sizeof req,reply,sizeof reply)) {
        set_status(reply[0]?reply:"NexHEN registration IPC failed.",true); return false;
    }
    if (!nex_registered()) {set_status("NexHEN accepted rule, but registry readback failed.",true);return false;}
    return true;
}

/* ps4HEN v2.2.0 uses its own INI parser and all-section boolean rules. */
static bool ps4_registered(void) {
    INIFile *ini=ini_load(PS4HEN_PLUGINS_INI);
    if(!ini) return false;
    const char *v=ini_get(ini,"all",PLUGIN_PRX_PATH);
    bool ok=v && (*v=='1'||!strncasecmp(v,"enabled",7)||!strncasecmp(v,"y",1)||!strncasecmp(v,"on",2)||!strncasecmp(v,"true",4));
    ini_free(ini); return ok;
}
static bool ps4_register(void) {
    if(ps4_registered()) return true;
    /* Do not overwrite an existing registry that cannot be read. */
    FILE *probe=fopen(PS4HEN_PLUGINS_INI,"r");
    if(!probe && errno!=ENOENT) {set_status("ps4HEN registry cannot be read.",true);return false;}
    if(probe) fclose(probe);
    INIFile *ini=ini_load(PS4HEN_PLUGINS_INI);
    if(!ini) {set_status("ps4HEN registry allocation failed.",true);return false;}
    bool ok=ini_set(ini,"all",PLUGIN_PRX_PATH,"1") && ini_save(ini);
    ini_free(ini);
    if(!ok || !ps4_registered()) {set_status("ps4HEN registry write/readback failed. Use native Plugin Manager.",true);return false;}
    return true;
}

// Three-way install state for the home screen: not installed (no .prx on disk at all), installed but...
// More: docs/code-comments.md (companion-app/source/plugin_install.c:71)
UiInstallState plugin_registration_state(void)
{
    if (!plugin_exists()) return UI_INSTALL_NONE;
    return (active_hen == HEN_NEXHEN ? nex_registered() : active_hen == HEN_PS4HEN ? ps4_registered() : plugin_registered_in_goldhen_ini()) ? UI_INSTALL_OK : UI_INSTALL_DISABLED;
}

// Registers the plugin in GoldHEN's plugins.ini under [default] (loads for every title).
// More: docs/code-comments.md (companion-app/source/plugin_install.c:83)
static bool ensure_plugin_registered_in_goldhen(void)
{
    const char *path = PLUGIN_PRX_PATH;
    size_t pathLen = strlen(path);

    if (plugin_registered_in_goldhen_ini()) return true; // already there -- nothing to do

    char *buf = NULL;
    long len = 0;
    int32_t fd = sceKernelOpen(GOLDHEN_PLUGINS_INI, 0 /* O_RDONLY */, 0777);
    if (fd >= 0) {
        long size = sceKernelLseek(fd, 0, SEEK_END);
        sceKernelLseek(fd, 0, SEEK_SET);
        if (size > 0) {
            buf = (char *)malloc((size_t)size);
            if (!buf) { sceKernelClose(fd); return false; }
            long nread = sceKernelRead(fd, buf, (size_t)size);
            len = (nread > 0) ? nread : 0;
        }
        sceKernelClose(fd);
    }

    size_t cap = (size_t)len + 4096, outLen = 0;
    char *out = (char *)malloc(cap);
    if (!out) { free(buf); return false; }

    #define GH_APPEND(s) do { \
        size_t _n = strlen(s); \
        if (outLen + _n + 1 > cap) { \
            cap = (cap + _n + 1) * 2; \
            char *_g = (char *)realloc(out, cap); \
            if (!_g) { free(buf); free(out); return false; } \
            out = _g; \
        } \
        memcpy(out + outLen, (s), _n); outLen += _n; \
    } while (0)
    #define GH_APPEND_N(s, n) do { \
        size_t _n = (size_t)(n); \
        if (outLen + _n + 1 > cap) { \
            cap = (cap + _n + 1) * 2; \
            char *_g = (char *)realloc(out, cap); \
            if (!_g) { free(buf); free(out); return false; } \
            out = _g; \
        } \
        memcpy(out + outLen, (s), _n); outLen += _n; \
    } while (0)

    if (!buf || len == 0) {
        // No existing file (or an empty one): create it with just [default] and our own entry.
        // More: docs/code-comments.md (companion-app/source/plugin_install.c:163)
        GH_APPEND("[default]\n");
        GH_APPEND(path);
        GH_APPEND("\n");
    } else {
        // Find the "[default]" header -- must start a line (either the
        // very first byte of the file, or right after a '\n').
        const char *defaultHdr = NULL;
        for (const char *s = buf; s + 9 <= buf + len; s++) {
            if (memcmp(s, "[default]", 9) == 0 && (s == buf || s[-1] == '\n')) { defaultHdr = s; break; }
        }

        if (!defaultHdr) {
            // File has content, but no [default] section yet -- append
            // a new one at the end, everything else untouched.
            GH_APPEND_N(buf, (size_t)len);
            if (len > 0 && buf[len - 1] != '\n') GH_APPEND("\n");
            GH_APPEND("\n[default]\n");
            GH_APPEND(path);
            GH_APPEND("\n");
        } else {
            const char *hdrLineEnd = memchr(defaultHdr, '\n', (size_t)(buf + len - defaultHdr));
            const char *afterHdr = hdrLineEnd ? hdrLineEnd + 1 : buf + len;

            // End of [default]'s body: the next line that starts a new
            // section, or EOF.
            const char *bodyEnd = buf + len;
            for (const char *s = afterHdr; s < buf + len; s++) {
                if (*s == '[' && (s == buf || s[-1] == '\n')) { bodyEnd = s; break; }
            }

            // Trim trailing blank lines from the body so the new line lands right after the last real line, not...
            // More: docs/code-comments.md (companion-app/source/plugin_install.c:200)
            const char *insertAt = bodyEnd;
            while (insertAt > afterHdr && (insertAt[-1] == '\n' || insertAt[-1] == '\r')) insertAt--;

            GH_APPEND_N(buf, (size_t)(insertAt - buf));
            if (insertAt > afterHdr) GH_APPEND("\n");
            GH_APPEND(path);
            GH_APPEND("\n");
            // Keep a blank-line separator before the next section, if there is one -- matches the convention...
            // More: docs/code-comments.md (companion-app/source/plugin_install.c:210)
            if (bodyEnd < buf + len) GH_APPEND("\n");
            GH_APPEND_N(bodyEnd, (size_t)(buf + len - bodyEnd));
        }
    }
    #undef GH_APPEND
    #undef GH_APPEND_N

    free(buf);

    int32_t wfd = sceKernelOpen(GOLDHEN_PLUGINS_INI, ORBIS_O_CREAT_TRUNC_WRONLY /* see plugin_common.h's BUG FIX comment */, 0777);
    if (wfd < 0) { free(out); return false; }
    bool ok = (outLen == 0) || (sceKernelWrite(wfd, out, outLen) == (long)outLen);
    sceKernelClose(wfd);
    free(out);
    return ok;
}

static bool plugin_exists(void)
{
    int32_t fd = sceKernelOpen(PLUGIN_PRX_PATH, 0 /* O_RDONLY */, 0777);
    if (fd < 0) return false;
    sceKernelClose(fd);
    return true;
}

// Downloads the latest plugin build and installs it.
// More: docs/code-comments.md (companion-app/source/plugin_install.c:239)
void do_plugin_update(void)
{
    APP_MKDIR(active_hen == HEN_NEXHEN ? "/data/nexHEN" : active_hen == HEN_PS4HEN ? "/data/hen" : GOLDHEN_DIR);
    APP_MKDIR(active_hen == HEN_NEXHEN ? NEXHEN_PLUGINS_DIR : active_hen == HEN_PS4HEN ? PS4HEN_PLUGINS_DIR : GOLDHEN_PLUGINS_DIR);
    bool existing = plugin_exists();
    bool wasDisabled = existing && plugin_registration_state() == UI_INSTALL_DISABLED;
    const char *tmpPath = "/app0/assets/ps4_ambient_light.prx";
    char actualHex[SHA256_HEX_SIZE];
    if (existing && g_assetUpdate[ASSET_PLUGIN]) {
        refresh_dev_base_url();
        char url[256], shaUrl[256], expected[512];
        const char *accept = NULL;
        tmpPath = PLUGIN_STAGING_PATH;
        set_status("Looking up game plugin update...", false); render_and_present();
        if (!resolve_asset_url(PLUGIN_ASSET_NAME, url, sizeof(url), &accept) ||
            !resolve_asset_url(PLUGIN_CHECKSUM_ASSET_NAME, shaUrl, sizeof(shaUrl), &accept)) {
            set_status("Game plugin update lookup failed.", true); return;
        }
        uint8_t digest[SHA256_DIGEST_SIZE];
        set_status("Downloading game plugin...", false); render_and_present();
        if (!http_download(url, tmpPath, digest, accept)) {
            sceKernelUnlink(tmpPath); set_status("Game plugin download failed.", true); return;
        }
        set_status("Verifying game plugin checksum...", false); render_and_present();
        sha256_to_hex(digest, actualHex);
        if (!http_download_text(shaUrl, expected, sizeof(expected), accept) || !sha256_hex_matches(actualHex, expected)) {
            sceKernelUnlink(tmpPath); set_status("Game plugin checksum verification failed.", true); return;
        }
        int fd = sceKernelOpen(tmpPath, 0, 0777);
        if (fd < 0) { sceKernelUnlink(tmpPath); set_status("Game plugin staging failed.", true); return; }
        int flushed = fsync(fd); sceKernelClose(fd);
        if (flushed < 0) { sceKernelUnlink(tmpPath); set_status("Game plugin staging flush failed.", true); return; }
    } else {
        set_status("Verifying bundled game plugin...", false); render_and_present();
        if (!sha256_hex_of_file(tmpPath, actualHex, sizeof(actualHex)) || !sha256_hex_matches(actualHex, BUNDLED_PLUGIN_SHA256)) {
            set_status("Bundled cross-HEN plugin missing or checksum mismatch.", true); return;
        }
    }
    set_status("Installing verified game plugin...", false); render_and_present();
    // Stage the new build alongside the live one, and only ever touch PLUGIN_PRX_PATH itself via...
    // More: docs/code-comments.md (companion-app/source/plugin_install.c:307)
    const char *stagingPath = PLUGIN_STAGING_PATH;
    if (strcmp(tmpPath, stagingPath) != 0) {
    int32_t src = sceKernelOpen(tmpPath, 0, 0777);
    if (src < 0) { set_status("Update failed: couldn't reopen downloaded file.", true); return; }
    // Open the staging file with O_TRUNC (see plugin_common.h), or leftover bytes from an earlier attempt
    // ride through the rename and break the SHA-256 match on every launch. [docs/code-comments.md]
    int32_t dst = sceKernelOpen(stagingPath, ORBIS_O_CREAT_TRUNC_WRONLY, 0777);
    if (dst < 0) { sceKernelClose(src); set_status("Update failed: can't write staging file.", true); return; }
    uint8_t buf[64 * 1024];
    bool copyOk = true;
    for (;;) {
        long n = sceKernelRead(src, buf, sizeof(buf));
        if (n < 0) { copyOk = false; break; }
        if (n == 0) break;
        if (sceKernelWrite(dst, buf, n) != n) { copyOk = false; break; }
    }
    sceKernelClose(src);
    // fsync the staged copy before renaming it into place, and abort the install if fsync fails;
    // otherwise a power loss can leave a rename over data that never reached disk. [docs/code-comments.md]
    if (copyOk && fsync(dst) < 0) copyOk = false;
    sceKernelClose(dst);
    if (!copyOk) {
        set_status("Update failed: staging copy incomplete. Your existing plugin is untouched.", true);
        return;
    }

    }
    if (sceKernelRename(stagingPath, PLUGIN_PRX_PATH) < 0) {
        set_status("Update failed: couldn't install staged build. Your existing plugin is untouched.", true);
        return;
    }

    // Same reasoning as above, applied to the rename itself: a rename is a directory-metadata change...
    // More: docs/code-comments.md (companion-app/source/plugin_install.c:364)
    {
        int32_t verifyFd = sceKernelOpen(PLUGIN_PRX_PATH, 0, 0777);
        if (verifyFd >= 0) {
            fsync(verifyFd);
            sceKernelClose(verifyFd);
        }
    }

    if (!wasDisabled && !(active_hen == HEN_NEXHEN ? nex_register() : active_hen == HEN_PS4HEN ? ps4_register() : ensure_plugin_registered_in_goldhen())) {
        if(active_hen == HEN_GOLDHEN) set_status("Plugin installed, but plugins.ini update failed -- add it manually.", true);
        return;
    }

    // Best-effort -- see write_installed_checksum()'s comment. A
    // failed write here doesn't affect the install itself.
    write_installed_checksum(actualHex);

    g_assetUpdate[ASSET_PLUGIN] = false;
    g_state.install = wasDisabled ? UI_INSTALL_DISABLED : UI_INSTALL_OK;
    set_status("Installed. Relaunch your game.", false);
}

// Re-enables a .prx that's already on disk but whose plugins.ini entry is commented out or missing...
// More: docs/code-comments.md (companion-app/source/plugin_install.c:393)
void do_plugin_enable(void)
{
    if (!(active_hen == HEN_NEXHEN ? nex_register() : active_hen == HEN_PS4HEN ? ps4_register() : ensure_plugin_registered_in_goldhen())) {
        if(active_hen == HEN_GOLDHEN) set_status("Couldn't update plugins.ini -- enable it manually.", true);
        return;
    }
    g_state.install = UI_INSTALL_OK;
    set_status("Plugin enabled. Relaunch your game to load it.", false);
}

// GoldHEN's plugin loader switch Settings > GoldHEN > Plugin Settings > Enable Plugins Loader is saved...
// More: docs/code-comments.md (companion-app/source/plugin_install.c:407)

PluginLoaderState read_plugin_loader_state(void)
{
    if(active_hen != HEN_GOLDHEN) return LOADER_UNKNOWN;
    size_t len = 0;
    char *buf = read_small_file(GOLDHEN_CONFIG_INI, &len);
    if (!buf) return LOADER_UNKNOWN;
    PluginLoaderState s = goldhen_plugin_loader_state(buf, len);
    free(buf);
    return s;
}

// Re-reads the switch and updates Home when it changed.
// More: docs/code-comments.md (companion-app/source/plugin_install.c:427)
void refresh_plugin_loader_state(void)
{
    PluginLoaderState s = read_plugin_loader_state();
    if (s == g_state.loader) return;
    PluginLoaderState was = g_state.loader;
    g_state.loader = s;
    g_dirty = true;
    if (s == LOADER_OFF)
        set_status("GoldHEN's plugin loader is off -- close this app and tick it in Settings > GoldHEN > Plugin Settings.", true);
    else if (was == LOADER_OFF && s == LOADER_ON)
        set_status("GoldHEN's plugin loader is on.", false);
}
