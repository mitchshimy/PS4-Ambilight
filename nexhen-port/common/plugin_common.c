#include "plugin_common.h"

#include <sys/types.h>
#include <unistd.h>

/*
 * These are Sony PS4 kernel exports used by NexHEN itself. The explicit
 * assembler names avoid depending on GoldHEN's Common.h declarations.
 */
struct AmbientNexhenAppInfo {
    int32_t app_id;
    uint8_t padding0[12];
    char title_id[10];
    uint8_t padding1[102];
};

_Static_assert(sizeof(struct AmbientNexhenAppInfo) == 128,
               "NexHEN PS4 app_info layout must remain 128 bytes");
_Static_assert(offsetof(struct AmbientNexhenAppInfo, title_id) == 16,
               "NexHEN PS4 app_info TitleId offset changed");

_Static_assert(offsetof(AmbientNotificationRequest, use_icon_uri) == 44,
               "PS4 notification use_icon_uri offset changed");
_Static_assert(offsetof(AmbientNotificationRequest, message) == 45,
               "PS4 notification message offset changed");
_Static_assert(offsetof(AmbientNotificationRequest, icon_uri) == 1069,
               "PS4 notification icon_uri offset changed");
_Static_assert(sizeof(AmbientNotificationRequest) == 3120,
               "PS4 notification request size changed");

extern int ambient_sceKernelGetAppInfo(int32_t pid,
                                       struct AmbientNexhenAppInfo *info)
    __asm__("sceKernelGetAppInfo");
extern int ambient_sceKernelSendNotificationRequest(
    int device, AmbientNotificationRequest *request, size_t size, int blocking)
    __asm__("sceKernelSendNotificationRequest");

static void copy_bounded(char *destination, size_t capacity, const char *source)
{
    if (capacity == 0) return;
    if (source == NULL) {
        destination[0] = '\0';
        return;
    }

    size_t length = 0;
    while (length < capacity - 1 && source[length] != '\0') ++length;
    memcpy(destination, source, length);
    destination[length] = '\0';
}

int ambient_get_process_info(AmbientProcessInfo *out)
{
    if (out == NULL) return -1;

    memset(out, 0, sizeof(*out));

    pid_t pid = getpid();
    if (pid <= 0) return -1;
    out->pid = (int32_t)pid;

    /* The uploaded NexHEN source uses sceKernelGetProcessName only on PS5.
       Leave name empty rather than introduce an unverified PS4 import. */

    struct AmbientNexhenAppInfo app;
    memset(&app, 0, sizeof(app));

    int result = ambient_sceKernelGetAppInfo(out->pid, &app);
    if (result != 0) return result;

    copy_bounded(out->titleid, sizeof(out->titleid), app.title_id);
    /* app_info has no app-version field; leave version empty, not fabricated. */
    return 0;
}

static void send_notification(const char *icon_uri, const char *message)
{
    AmbientNotificationRequest request;
    memset(&request, 0, sizeof(request));

    request.target_id = -1;
    request.use_icon_uri = 1;
    copy_bounded(request.message, sizeof(request.message), message);
    copy_bounded(request.icon_uri, sizeof(request.icon_uri), icon_uri);

    (void)ambient_sceKernelSendNotificationRequest(
        0, &request, sizeof(request), 0);
}

void NotifyStatic(const char *icon_uri, const char *text)
{
    send_notification(icon_uri, text);
}

void Notify(const char *icon_uri, const char *format, ...)
{
    char message[sizeof(((AmbientNotificationRequest *)0)->message)];
    va_list args;

    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    send_notification(icon_uri, message);
}
