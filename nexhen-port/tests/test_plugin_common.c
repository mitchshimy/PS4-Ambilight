#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "../common/plugin_common.h"

static int app_info_result;
static int notification_result;
static AmbientNotificationRequest last_notification;
static size_t last_notification_size;
static int notification_calls;

struct TestAppInfo {
    int32_t app_id;
    uint8_t padding0[12];
    char title_id[10];
    uint8_t padding1[102];
};

int test_sceKernelGetAppInfo(int32_t pid, struct TestAppInfo *info)
    __asm__("sceKernelGetAppInfo");
int test_sceKernelGetAppInfo(int32_t pid, struct TestAppInfo *info)
{
    (void)pid;
    if (app_info_result != 0) return app_info_result;
    memset(info, 0, sizeof(*info));
    info->app_id = 42;
    memcpy(info->title_id, "CUSA00001", 9);
    return 0;
}

int test_sceKernelSendNotificationRequest(
    int device, AmbientNotificationRequest *request, size_t size, int blocking)
    __asm__("sceKernelSendNotificationRequest");
int test_sceKernelSendNotificationRequest(
    int device, AmbientNotificationRequest *request, size_t size, int blocking)
{
    assert(device == 0);
    assert(blocking == 0);
    assert(request != NULL);
    notification_calls++;
    last_notification = *request;
    last_notification_size = size;
    return notification_result;
}

static void test_process_info_success(void)
{
    AmbientProcessInfo info;
    app_info_result = 0;

    assert(ambient_get_process_info(&info) == 0);
    assert(info.pid == (int32_t)getpid());
    assert(info.name[0] == '\0');
    assert(strcmp(info.titleid, "CUSA00001") == 0);
    assert(info.version[0] == '\0');
}

static void test_process_info_failure(void)
{
    AmbientProcessInfo info;
    app_info_result = -7;

    assert(ambient_get_process_info(&info) == -7);
    assert(info.pid == (int32_t)getpid());
    assert(info.titleid[0] == '\0');
    app_info_result = 0;
}

static void test_null_process_info(void)
{
    assert(ambient_get_process_info(NULL) == -1);
}

static void test_formatted_notification(void)
{
    notification_calls = 0;
    Notify("cxml://test/icon", "PS4 Ambilight: %s %d", "ready", 9);

    assert(notification_calls == 1);
    assert(last_notification_size == sizeof(AmbientNotificationRequest));
    assert(last_notification.target_id == -1);
    assert(last_notification.use_icon_uri == 1);
    assert(strcmp(last_notification.message, "PS4 Ambilight: ready 9") == 0);
    assert(strcmp(last_notification.icon_uri, "cxml://test/icon") == 0);
    assert(last_notification.reserved[0] == '\0');
}

static void test_static_notification_and_bounds(void)
{
    char long_message[1400];
    memset(long_message, 'X', sizeof(long_message));
    long_message[sizeof(long_message) - 1] = '\0';

    notification_calls = 0;
    NotifyStatic("icon://short", long_message);

    assert(notification_calls == 1);
    assert(last_notification.message[sizeof(last_notification.message) - 1] == '\0');
    assert(strlen(last_notification.message) == sizeof(last_notification.message) - 1);
    assert(strcmp(last_notification.icon_uri, "icon://short") == 0);
}

int main(void)
{
    test_process_info_success();
    test_process_info_failure();
    test_null_process_info();
    test_formatted_notification();
    test_static_notification_and_bounds();

    puts("NexHEN compatibility helper tests: PASS");
    return 0;
}
