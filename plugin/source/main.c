#include "update_notice.h"
// ps4_ambient_light: the real per-frame pipeline.
// More: docs/code-comments.md (plugin/source/main.c:1)

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdlib.h> // v2.1.5: malloc/free, for ambient_get_real_config_size_and_hash's bounded read buffer -- not needed anywhere else in this TU before now
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h> // struct timeval, for the SO_SNDTIMEO socket hardening below
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h> // no longer read directly as of v2.1.4 (ambient_check_config_reload's size signal now comes from sceKernelOpen/Lseek, not stat()) -- left included, harmless, in case anything else in this TU ever needs it

#include <orbis/libkernel.h>
#include <orbis/_types/video.h>

#include "plugin_common.h"
#include "ambient_dynlib.h"
#include "config.h"
#include "module_census.h"


// SPLIT NOTE: this file used to contain the entire pipeline above (~3240 lines, one translation unit).
// More: docs/code-comments.md (plugin/source/main.c:70)

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>

#include <orbis/libkernel.h>
#include <orbis/_types/video.h>

#include "plugin_common.h"
#include "ambient_internal.h"
#include "plugin_entry_alignment.h"
#include "ambient_hook_ps4.h"
#include "load_trace.h" // v4.0.1: the load log, a no-op unless [compat] report_file=1

/* Lifecycle-only debug channel; no file writes or plugin locks. */
static void lifecycle_trace(const char *fmt, ...)
{
    if (!g_reportEnabled) return;
    char msg[256] = {0};
    int prefix = snprintf(msg, sizeof(msg), "[AMBILIGHT-NEXHEN] pid=%d ", getpid());
    if (prefix < 0 || (size_t)prefix >= sizeof(msg) - 2) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg + prefix, sizeof(msg) - (size_t)prefix - 1, fmt, ap);
    va_end(ap);
    size_t len = strlen(msg);
    msg[len++] = '\n';
    msg[len] = '\0';
    sceKernelDebugOutText(0, msg);
}

int g_ambient_stop_workers;
static OrbisPthread worker_threads[6];
static unsigned worker_mask;
static bool relay_started;
typedef struct { unsigned index; void *(*fn)(void *); } WorkerTrace;
static WorkerTrace worker_trace[6];
static void *traced_worker(void *arg)
{
    WorkerTrace *w = arg;
    lifecycle_trace("WORKER_ENTER index=%u", w->index);
    void *result = w->fn(NULL);
    lifecycle_trace("WORKER_EXIT index=%u", w->index);
    return result;
}
static int start_worker(unsigned i, void *(*fn)(void *), const char *name)
{
    worker_trace[i] = (WorkerTrace){i, fn};
    lifecycle_trace("WORKER_CREATE_BEGIN index=%u", i);
    OrbisPthreadAttr attr;
    int rc;
    if (i == 5) {
        rc = scePthreadAttrInit(&attr);
        if (rc) return rc;
        rc = scePthreadAttrSetstacksize(&attr, 256 * 1024);
        if (!rc) rc = scePthreadCreate(&worker_threads[i], &attr, traced_worker, &worker_trace[i], name);
        scePthreadAttrDestroy(&attr);
    } else rc = scePthreadCreate(&worker_threads[i], NULL, traced_worker, &worker_trace[i], name);
    lifecycle_trace("WORKER_CREATE_END index=%u rc=%d", i, rc);
    if (!rc) worker_mask |= 1u << i;
    return rc;
}
static int stop_workers(void)
{
    lifecycle_trace("WORKERS_STOP_REQUESTED mask=%x", worker_mask);
    __atomic_store_n(&g_ambient_stop_workers, 1, __ATOMIC_RELEASE);
    for (unsigned i = 0; i < 6; ++i) {
        if (!(worker_mask & (1u << i))) continue;
        lifecycle_trace("WORKER_JOIN_BEGIN index=%u", i);
        int rc = scePthreadJoin(worker_threads[i], NULL);
        lifecycle_trace("WORKER_JOIN_END index=%u rc=%d", i, rc);
        if (rc) return rc;
        worker_mask &= ~(1u << i);
    }
    lifecycle_trace("WORKERS_STOP_COMPLETE");
    g_cfgWatcherRunning = 0;
    return 0;
}

/* Process-lifetime installation provider: SDK exports do not establish instruction-pointer
 * safety. Fresh game launch only; never use for hot unload. */
static int suspended;
static int launch_quiesce(void *ctx, void *p, size_t n) {
    (void)ctx; (void)p; (void)n;
    if (suspended) return -1;
    scePthreadSuspendAll(); suspended = 1; return 0;
}
static void launch_resume(void *ctx) {
    (void)ctx; if (suspended) { suspended = 0; scePthreadResumeAll(); }
}
static AmbientPs4HookContext hook_context = { .quiesce = launch_quiesce, .resume = launch_resume };
static AmbientHookOps hook_ops;
static AmbientHook *const hooks[] = {
    &hook_sceVideoOutRegisterBuffersPtr, &hook_sceGnmSubmitAndFlipCommandBuffersPtr,
    &hook_sceVideoOutSubmitFlipPtr, &hook_sceGnmSubmitAndFlipCommandBuffersForWorkloadPtr
};
static int live_attempted;
static int install_one(unsigned i, void *target, void *replacement) {
    if (!target) return -1;
    lifecycle_trace("HOOK_INSTALL_BEGIN index=%u", i);
    int rc = ambient_hook_install(hooks[i], &hook_ops, target, AMBIENT_HOOK_MAX_STOLEN, replacement);
    lifecycle_trace("HOOK_INSTALL_END index=%u rc=%d installed=%d", i, rc, hooks[i]->installed);
    load_trace_note("live hook %u: rc=%d installed=%d stolen=%u", i, rc, hooks[i]->installed, (unsigned)hooks[i]->plan.stolen_len);
    AmbientHookDiagnostic *d = &ambient_hook_diagnostic;
    load_trace_note("HOOK-DIAG index=%u stage=%s rc=%d stolen=%u trampoline=%u", i, d->stage, d->rc, (unsigned)d->stolen, (unsigned)d->trampoline_len);
    load_trace_note("HOOK-DIAG region=%llx-%llx prot=%x", (unsigned long long)d->region_start, (unsigned long long)d->region_end, d->protection);
    load_trace_note("HOOK-DIAG query=%llx length=%u committed=%u flags=%x type=%x", (unsigned long long)d->query_address, (unsigned)d->query_length, d->committed, d->flags, d->memory_type);
    for (unsigned k=0;k<72;k+=24) {
        char raw[73]={0};
        for(unsigned j=0;j<24;j++) snprintf(raw+j*3,4,"%02x ",d->query_raw[k+j]);
        load_trace_note("HOOK-DIAG query raw +%u: %s",k,raw);
    }
    char hex[97]={0};
    for(size_t j=0;j<d->byte_count;j++) snprintf(hex+j*3,4,"%02x ",d->bytes[j]);
    load_trace_note("HOOK-DIAG target bytes: %s",hex);
    return rc;
}

static __attribute__((noinline, used)) int32_t plugin_load_impl(int32_t argc, const char* argv[])
{
    if (live_attempted || worker_mask) {
        load_trace_note("STOP: duplicate load refused; exit title first");
        return -1;
    }
    // Bail out before any hook or thread when running inside the companion app (SHMY00091): hooking its flips crashed
    // it with game tiling math. Keep the id in sync with companion-app/build.bat and CI.yml. [docs/code-comments.md]
    AmbientProcessInfo procInfo = {0};
    int procInfoRet = ambient_get_process_info(&procInfo);
    if (procInfoRet == 0 && strcmp(procInfo.titleid, "SHMY00091") == 0) {
        return 0;
    }
    // v3.8: the title picks the preset (see media_titles.h). Left empty if
    // ambient_get_process_info failed, which just means no title matches.
    if (procInfo.titleid[0] != '\0') {
        strncpy(g_titleId, procInfo.titleid, sizeof(g_titleId) - 1);
        g_titleId[sizeof(g_titleId) - 1] = '\0';
    }
    // v4.0.1: the load log. Every step below leaves a line, so the last one says where plugin_load stopped; a title with
    // no lines at all means the loader never reached this callback. Until the ini is read the lines wait in memory (report_file is not known yet).
    load_trace_note("---- plugin_load entered: plugin %s build %.7s, proc_info %s (pid %d, title ID '%.15s', app version '%.5s')",
                    AMBIENT_VERSION_STRING, GIT_COMMIT, procInfoRet == 0 ? "ok" : "FAILED",
                    procInfo.pid, procInfo.titleid, procInfo.version);

    sceKernelMkdir(AMBILIGHT_DATA_DIR, 0777); // the project folder may not exist yet (app never run); an existing one is not an error
    ambient_load_config(); // v2.0: read /data/ps4-ambilight/ps4_ambient_light.ini, or write a default template if absent
    lifecycle_trace("LOAD_BEGIN"); // report setting is now known
    load_trace_note("config loaded: report_file %u, notifications %s, wled_host %s, parse_failed %u, default_created %u, bad_values %u",
                    (unsigned)g_reportEnabled, g_config.notificationsEnabled ? "on" : "off",
                    g_config.wledHost[0] != '\0' ? "set" : "EMPTY", (unsigned)g_configParseFailed,
                    (unsigned)g_configDefaultCreated, (unsigned)g_configBadCount);
    load_trace_notice("Ambilight: plugin started in %s (v%s). Checking the video hooks next.",
                      g_titleId[0] != '\0' ? g_titleId : "this title", AMBIENT_VERSION_STRING);
    __atomic_store_n(&g_ambient_stop_workers, 0, __ATOMIC_RELEASE);
    start_worker(5, ambient_game_update_worker, "ambient_update");
    buildZoneGeometry();   // fill g_zoneX/g_zoneY (now config-driven counts/corner/direction/offset/margins)
    load_trace_note("zone geometry built");

    // What the title itself has loaded, before this plugin loads anything by name. Tekken 7 (Pro mode) was handed a
    // libSceGnmDriver by that load (handle 135) and then saw no flips; see docs/debugging/neo-mode-gnm-driver.md.
    int32_t preVideoOut = 0, preNormal = 0, preNeo = 0;
    module_census_snapshot("before our loads", &preVideoOut, &preNormal, &preNeo);

    int32_t hVideoOut = 0, hGnm = 0;
    int rcVideoOut = sys_dynlib_load_prx("libSceVideoOut.sprx", &hVideoOut);
    int rcGnm = sys_dynlib_load_prx("libSceGnmDriver.sprx", &hGnm);
    load_trace_note("libSceVideoOut: load rc %d, handle %d; libSceGnmDriver: load rc %d, handle %d",
                    rcVideoOut, (int)hVideoOut, rcGnm, (int)hGnm);
    if (g_reportEnabled && hVideoOut != 0 && hGnm != 0) {
        if (preNormal == 0 && preNeo != 0) {
            // The title runs on the Neo driver and never had the normal one: our load made a copy it does not use.
            load_trace_note("the title had no libSceGnmDriver (our load made handle %d) but has the Neo driver at handle %d; hooking the Neo driver", (int)hGnm, (int)preNeo);
            load_trace_notice("Ambilight: %s: using the Neo-mode Gnm driver (the normal one is not the title's).",
                              g_titleId[0] != '\0' ? g_titleId : "this title");
            hGnm = preNeo;
        } else if (preNormal != 0 && preNeo != 0) {
            load_trace_note("the title has BOTH Gnm drivers loaded (normal %d, Neo %d); keeping the normal one (not known which one it flips with)", (int)preNormal, (int)preNeo);
        } else if (preNormal == 0 && preNeo == 0) {
            load_trace_note("the title had neither Gnm driver loaded before our load (our libSceGnmDriver is handle %d)", (int)hGnm);
        }
    }
    int censusDone = 0;
    if (hVideoOut != 0 && hGnm == 0 && g_neoDriverEnabled) {
        // A title in PS4 Pro mode has no libSceGnmDriver: it uses libSceGnmDriverForNeoMode, which exports the same flip
        // functions. Pro-mode titles only. On by default since v4.0.2 (a Pro confirmed it on RDR1, DMC5, NFS HPR, YouTube, Netflix); [compat] neo_driver=0 turns it off. See docs/debugging/neo-mode-gnm-driver.md.
        int32_t hNeo = 0;
        int rcNeo = sys_dynlib_load_prx("libSceGnmDriverForNeoMode.sprx", &hNeo);
        load_trace_note("libSceGnmDriver is not loaded here; trying libSceGnmDriverForNeoMode: load rc %d, handle %d", rcNeo, (int)hNeo);
        if (hNeo == 0) {
            hNeo = module_census_log(); // backup: take it from the module list
            censusDone = 1;
            if (hNeo != 0) load_trace_note("found a Gnm driver module in the module list instead (handle %d)", (int)hNeo);
        }
        if (hNeo != 0) {
            hGnm = hNeo;
            load_trace_note("using the Neo-mode Gnm driver (handle %d) for the hooks in this title", (int)hGnm);
            load_trace_notice("Ambilight: %s runs in PS4 Pro mode. Using the Neo-mode Gnm driver for the hooks.",
                              g_titleId[0] != '\0' ? g_titleId : "this title");
        }
    }
    if (hVideoOut == 0 || hGnm == 0) {
        // The one early return that has always been silent: now it says so (with report_file=1 only).
        load_trace_note("STOP: a video library handle is 0, so no hooks are installed in this title");
        if (g_reportEnabled) { // also say what the console is and which modules this title has loaded
            int32_t hK = 0;
            sys_dynlib_load_prx("libkernel.sprx", &hK);
            if (hK != 0) sys_dynlib_dlsym(hK, "sceKernelIsNeoMode", (void**)&sceKernelIsNeoModePtr);
            load_trace_note("console (at STOP): sceKernelIsNeoMode = %d (1 PS4 Pro, 0 base PS4, -1 unknown)", (int)ambient_console_neo());
            if (!censusDone) module_census_log();
        }
        load_trace_notice("Ambilight: STOP in %s. The video libraries did not load (VideoOut handle %d, Gnm handle %d).",
                          g_titleId[0] != '\0' ? g_titleId : "this title", (int)hVideoOut, (int)hGnm);
        return 0;
    }

    sys_dynlib_dlsym(hVideoOut, "sceVideoOutRegisterBuffers", (void**)&sceVideoOutRegisterBuffersPtr);
    sys_dynlib_dlsym(hGnm, "sceGnmSubmitAndFlipCommandBuffers", (void**)&sceGnmSubmitAndFlipCommandBuffersPtr);
    load_trace_note("required symbols: sceVideoOutRegisterBuffers %s, sceGnmSubmitAndFlipCommandBuffers %s",
                    sceVideoOutRegisterBuffersPtr != NULL ? "found" : "MISSING",
                    sceGnmSubmitAndFlipCommandBuffersPtr != NULL ? "found" : "MISSING");
    if (sceVideoOutRegisterBuffersPtr == NULL || sceGnmSubmitAndFlipCommandBuffersPtr == NULL) {
        load_trace_note("STOP: a required video function was not found, so no hooks are installed in this title");
        ambient_notice_hook_failed("the video functions weren't found");
        return 0;
    }

    // v3.1: two more real flip entrypoints -- see hooks.c's g_pluginVersion comment for why.
    // More: docs/code-comments.md (plugin/source/main.c:152)
    sys_dynlib_dlsym(hVideoOut, "sceVideoOutSubmitFlip", (void**)&sceVideoOutSubmitFlipPtr);
    g_submitFlipPtrResolved = (sceVideoOutSubmitFlipPtr != NULL) ? 1 : 0;
    sys_dynlib_dlsym(hGnm, "sceGnmSubmitAndFlipCommandBuffersForWorkload",
                      (void**)&sceGnmSubmitAndFlipCommandBuffersForWorkloadPtr);
    g_gnmForWorkloadPtrResolved = (sceGnmSubmitAndFlipCommandBuffersForWorkloadPtr != NULL) ? 1 : 0;
    load_trace_note("optional symbols: sceVideoOutSubmitFlip %s, sceGnmSubmitAndFlipCommandBuffersForWorkload %s",
                    sceVideoOutSubmitFlipPtr != NULL ? "found" : "missing",
                    sceGnmSubmitAndFlipCommandBuffersForWorkloadPtr != NULL ? "found" : "missing");

    // v2.4: resolved separately from the two required loads above, and deliberately NOT fatal if it fails...
    // More: docs/code-comments.md (plugin/source/main.c:168)
    int32_t hSystemService = 0;
    sys_dynlib_load_prx("libSceSystemService.sprx", &hSystemService);
    if (hSystemService != 0) {
        sys_dynlib_dlsym(hSystemService, "sceSystemServiceGetStatus", (void**)&sceSystemServiceGetStatusPtr);
    }

    // v3.9: resolve sceKernelVirtualQuery for the buffer readability guard (buffer_guard.c).
    // More: docs/code-comments.md (plugin/source/main.c:183)
    {
        int32_t hKernel = 0;
        sys_dynlib_load_prx("libkernel.sprx", &hKernel);
        if (hKernel != 0) {
            sys_dynlib_dlsym(hKernel, "sceKernelVirtualQuery", (void**)&sceKernelVirtualQueryPtr);
            // v3.9: ways to make a GPU-only buffer CPU-readable (buffer_guard.c). All optional.
            sys_dynlib_dlsym(hKernel, "sceKernelMapDirectMemory2", (void**)&sceKernelMapDirectMemory2Ptr);
            sys_dynlib_dlsym(hKernel, "sceKernelMapDirectMemory", (void**)&sceKernelMapDirectMemoryPtr);
            sys_dynlib_dlsym(hKernel, "sceKernelMunmap", (void**)&sceKernelMunmapPtr);
            sys_dynlib_dlsym(hKernel, "sceKernelMprotect", (void**)&sceKernelMprotectPtr); // v3.9
            sys_dynlib_dlsym(hKernel, "sceKernelIsNeoMode", (void**)&sceKernelIsNeoModePtr); // v4.0, report file only
        }
        g_guardAvailable = (sceKernelVirtualQueryPtr != NULL) ? 1 : 0;
    }
    load_trace_note("other symbols: SystemServiceGetStatus %s, kernel VirtualQuery %s, MapDirectMemory2 %s, MapDirectMemory %s, "
                    "Munmap %s, Mprotect %s, IsNeoMode %s",
                    sceSystemServiceGetStatusPtr != NULL ? "found" : "missing",
                    sceKernelVirtualQueryPtr != NULL ? "found" : "missing",
                    sceKernelMapDirectMemory2Ptr != NULL ? "found" : "missing",
                    sceKernelMapDirectMemoryPtr != NULL ? "found" : "missing",
                    sceKernelMunmapPtr != NULL ? "found" : "missing",
                    sceKernelMprotectPtr != NULL ? "found" : "missing",
                    sceKernelIsNeoModePtr != NULL ? "found" : "missing");
    if (g_reportEnabled) { // gated: the Neo query is a kernel call, and an ordinary install makes none of them here
        load_trace_note("console: sceKernelIsNeoMode = %d (1 PS4 Pro, 0 base PS4, -1 unknown)", (int)ambient_console_neo());
    }
    load_trace_hook_targets((const void*)sceVideoOutRegisterBuffersPtr, (const void*)sceGnmSubmitAndFlipCommandBuffersPtr,
                            (const void*)sceVideoOutSubmitFlipPtr, (const void*)sceGnmSubmitAndFlipCommandBuffersForWorkloadPtr);

    // Forwarding-stub guard: proven necessary, do not skip. The two optional hook pointers are guarded only if resolved.
    // More: docs/code-comments.md (plugin/source/main.c:200)
    if (*((uint8_t*)sceVideoOutRegisterBuffersPtr) == 0xE9 ||
        *((uint8_t*)sceGnmSubmitAndFlipCommandBuffersPtr) == 0xE9 ||
        (sceVideoOutSubmitFlipPtr != NULL && *((uint8_t*)sceVideoOutSubmitFlipPtr) == 0xE9) ||
        (sceGnmSubmitAndFlipCommandBuffersForWorkloadPtr != NULL &&
         *((uint8_t*)sceGnmSubmitAndFlipCommandBuffersForWorkloadPtr) == 0xE9)) {
        load_trace_note("STOP: a hook target starts with 0xE9 (a forwarding stub), so no hooks are installed in this title");
        ambient_notice_hook_failed("the video functions can't be hooked on this firmware");
        return 0;
    }

    g_censusHookedVideoOut = hVideoOut; // remembered for the census at "WAITING"
    g_censusHookedGnm      = hGnm;
    load_trace_note("NexHEN live hooks enabled by default");
    if (ambient_ps4_hook_ops(&hook_context, &hook_ops)) return 0;
    live_attempted = 1;
    if (install_one(0, (void *)sceVideoOutRegisterBuffersPtr, (void *)sceVideoOutRegisterBuffersPtr_hook) ||
        install_one(1, (void *)sceGnmSubmitAndFlipCommandBuffersPtr, (void *)sceGnmSubmitAndFlipCommandBuffersPtr_hook)) {
        /* Do not free a published trampoline: another thread may be using it.
         * Leave any installed hook forwarding until process exit. */
        load_trace_note("STOP: required hook failed; exit title, do not hot unload");
        ambient_notice_hook_failed("required video hook failed; see load log");
        return 0;
    }
    install_one(2, (void *)sceVideoOutSubmitFlipPtr, (void *)sceVideoOutSubmitFlipPtr_hook);
    install_one(3, (void *)sceGnmSubmitAndFlipCommandBuffersForWorkloadPtr, (void *)sceGnmSubmitAndFlipCommandBuffersForWorkloadPtr_hook);
    if (hook_context.protection_fault) { load_trace_note("STOP: protection fault; exit title"); return 0; }

    // Notifications for what the load found (ini, WLED address, update, debug logging). Here, after
    // the early returns above, so a process the plugin never actually hooks stays quiet.
    ambient_notices_on_load();
    load_trace_note("load notices done");

    __atomic_store_n(&g_ambient_stop_workers, 0, __ATOMIC_RELEASE);

    // --- Resource-isolation status: MEASURE, not guessed --- Confirmed real, from the same...
    // More: docs/code-comments.md (plugin/source/main.c:230)
#if TIMING_ENABLED
    // Leave thread affinity and priority unset until the CPU mask is measured: an unverified mask is a real risk.
    // More: docs/code-comments.md (plugin/source/main.c:265)
#endif

    // The live-reload file reads run on their own thread, started first so the sampler already knows it exists. If it
    // cannot start, the sampler falls back to checking inline. [docs/debugging/filesystem-stalls.md]

    int32_t rcConfigThread = start_worker(0, ambient_config_thread, "ambient_config_thread");
    if (rcConfigThread == 0)
        g_cfgWatcherRunning = 1;

    int32_t rcSampleThread = start_worker(1, ambient_sample_thread, "ambient_sample_thread");
    // v3.9.1: the report file writer (report.c). Its own thread so a disk write never lands in
    // the sampler's 33 ms budget. Always started; it does nothing unless [compat] report_file=1.

    int32_t rcReportThread = start_worker(2, ambient_report_thread, "ambient_report_thread");
    // v3.9.2: the cross-process state file (state.c), so a second, independent process -- a...
    // More: docs/code-comments.md (plugin/source/main.c:279)

    int32_t rcStateThread = start_worker(3, ambient_state_thread, "ambient_state_thread");
    load_trace_note("threads started: config rc %d, sampler rc %d, report rc %d, state rc %d (0 = ok)",
                    (int)rcConfigThread, (int)rcSampleThread, (int)rcReportThread, (int)rcStateThread);
    // v4.0.1: follows the title after load (registered, flipping, sampling, or stuck). Only with report_file=1 at load,
    // so an ordinary install gets no extra thread.
    if (g_reportEnabled) {

        int32_t rcTraceThread = start_worker(4, load_trace_thread, "ambient_trace_thread");
        load_trace_note("progress thread rc %d (0 = ok)", (int)rcTraceThread);
    }
    // scePthreadAttrSetaffinity(&attr, CORE_MASK) + scePthreadCreate(&thread, &attr, ...) is the confirmed...
    // More: docs/code-comments.md (plugin/source/main.c:286)

    if (rcSampleThread != 0) {
        load_trace_note("STOP: sampler startup failed; stopping started workers");
        int rc = stop_workers();
        if (!rc && g_wledSockfd >= 0) { close(g_wledSockfd); g_wledSockfd = -1; }
        load_trace_note("startup cleanup rc=%d; hooks retained until title exit", rc);
        return 0;
    }

    // Tell the relay "on" only after a load that got all the way through, and only if relay_signal_enabled;
    // an early return means this plugin never drives the strip and nothing would send the matching "off". [docs/code-comments.md]
    if (g_config.relaySignalEnabled) {
        relay_send_external_source(true);
        relay_started = true;
    }

    lifecycle_trace("CAPTURE_READY mask=%x", worker_mask);
    load_trace_note("plugin_load completed: hooks are in, waiting for the title's first frames");
    return 0;
}

// Preserve the tested entry-alignment thunk while validating NexHEN's callback call path. Do not bypass it until
// the target loader's stack alignment has been independently verified. [docs/code-comments.md]
AMBIENT_DEFINE_ALIGNED_ENTRY(plugin_load, plugin_load_impl)

static __attribute__((noinline, used)) int32_t plugin_unload_impl(int32_t argc, const char* argv[])
{
    lifecycle_trace("UNLOAD_BEGIN live=%d mask=%x", live_attempted, worker_mask);
    for (unsigned i = 0; i < sizeof(hooks)/sizeof(hooks[0]); ++i)
        lifecycle_trace("UNLOAD_HOOK index=%u installed=%d", i, hooks[i]->installed);
    if (live_attempted) {
        lifecycle_trace("UNLOAD_REFUSED_FILE_LOG_BEGIN");
        load_trace_note("STOP: live hot unload unsupported; exit title instead");
        lifecycle_trace("UNLOAD_REFUSED_FILE_LOG_END");
        lifecycle_trace("UNLOAD_RETURN rc=-1");
        return -1;
    }
    int stop_rc = stop_workers();
    if (stop_rc) { lifecycle_trace("UNLOAD_RETURN rc=%d", stop_rc); return stop_rc; }
    // Release the relay in unload, even if load returned early, but only if relay_signal_enabled;
    // relay_release_external_source() skips the "off" while the shell feed is running. [docs/code-comments.md]
    if (relay_started) {
        lifecycle_trace("RELAY_RELEASE_BEGIN");
        relay_release_external_source();
        lifecycle_trace("RELAY_RELEASE_END");
        relay_started = false;
    }

    if (g_wledSockfd >= 0) { lifecycle_trace("SOCKET_CLOSE_BEGIN"); close(g_wledSockfd); g_wledSockfd = -1; lifecycle_trace("SOCKET_CLOSE_END"); }
    lifecycle_trace("UNLOAD_RETURN rc=0");
    return 0;
}

// Keep teardown under the same explicit ABI contract as plugin_load: the loader is outside this C...
// More: docs/code-comments.md (plugin/source/main.c:354)
AMBIENT_DEFINE_ALIGNED_ENTRY(plugin_unload, plugin_unload_impl)

s32 attr_module_hidden module_start(s64 argc, const void *args) { return 0; }
s32 attr_module_hidden module_stop(s64 argc, const void *args) { lifecycle_trace("MODULE_STOP live=%d mask=%x", live_attempted, worker_mask); return 0; }
