#ifndef AMBIENT_NEXHEN_PLUGIN_COMMON_H
#define AMBIENT_NEXHEN_PLUGIN_COMMON_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "git_ver.h"

/* Keep the aliases used by the shared Ambilight source. */
#define u8  uint8_t
#define u16 uint16_t
#define u32 uint32_t
#define u64 uint64_t
#define s8  int8_t
#define s16 int16_t
#define s32 int32_t
#define s64 int64_t
#define f32 float
#define f64 double

#define TEX_ICON_SYSTEM "cxml://psnotification/tex_icon_system"
#define MAX_PATH_ 260

#define attr_module_hidden __attribute__((weak)) __attribute__((visibility("hidden")))
#define attr_public __attribute__((visibility("default")))

#if defined(__FINAL__) && (__FINAL__ == 1)
#define BUILD_TYPE "(Release)"
#define debug_printf(...) ((void)0)
#else
#define BUILD_TYPE "(Debug)"
#define debug_printf(format, ...) \
    printf("[%s] (%s:%d) " format, __func__, __FILE__, __LINE__, ##__VA_ARGS__)
#endif

#define final_printf(...) printf(__VA_ARGS__)

#define boot_ver() do { \
    final_printf("Commit: %s Branch: %s Build: %i %s\n", GIT_COMMIT, GIT_VER, GIT_NUM, BUILD_TYPE); \
    final_printf("Built: %s\n", BUILD_DATE); \
} while (0)

/*
 * Minimal process metadata needed by the Ambilight plugin.
 *
 * The app_info layout below mirrors the uploaded NexHEN source's
 * source/common/headers/sdk_defs.h. Name/version remain empty unless a
 * verified PS4-side source for those fields is added.
 */
typedef struct AmbientProcessInfo {
    int32_t pid;
    char name[64]; /* Reserved diagnostic field; empty on this PS4 implementation. */
    char titleid[16];
    /* The PS4 app_info structure used by NexHEN does not expose app version. */
    char version[16];
} AmbientProcessInfo;

int ambient_get_process_info(AmbientProcessInfo *out);

/*
 * PS4 notification request layout copied from NexHEN's __ORBIS__
 * nexhen_notification definition (sdk_defs.h). Keep the offsets asserted.
 */
typedef struct AmbientNotificationRequest {
    int32_t type;
    int32_t request_id;
    int32_t priority;
    int32_t message_id;
    int32_t target_id;
    int32_t user_id;
    int32_t unknown1;
    int32_t unknown2;
    int32_t app_id;
    int32_t error_number;
    int32_t unknown3;
    uint8_t use_icon_uri;
    char message[1024];
    char icon_uri[1024];
    char reserved[1024];
} AmbientNotificationRequest;

void NotifyStatic(const char *icon_uri, const char *text);
void Notify(const char *icon_uri, const char *format, ...)
    __attribute__((format(printf, 2, 3)));

/* Compile-time prefix helper retained for shared source compatibility. */
#define startsWith(str1, str2) (strncmp((str1), (str2), __builtin_strlen(str2)) == 0)

#endif /* AMBIENT_NEXHEN_PLUGIN_COMMON_H */
