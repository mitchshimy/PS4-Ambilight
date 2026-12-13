#include "shell_internal.h"
#include <fcntl.h>
#define SHELL_DIAG_CAP (256 * 1024)
void shell_diag(const char *fmt, ...) {
    if (!g_shReportOn) return;
    char msg[512];
    int n = snprintf(msg, sizeof(msg), "[SHELL] pid=%d ", (int)getpid());
    if (n < 0 || n >= (int)sizeof(msg)-2) return;
    va_list ap; va_start(ap, fmt); vsnprintf(msg+n, sizeof(msg)-n-1, fmt, ap); va_end(ap);
    size_t len = strlen(msg); if (len && msg[len-1] != '\n') msg[len++] = '\n'; msg[len] = 0;
#if !__FINAL__
    sceKernelDebugOutText(0, msg);
#endif
    sceKernelMkdir(AMB_ROOT, 0777);
    sceKernelMkdir(AMB_REPORTS, 0777);
    sceKernelMkdir(AMB_DEBUG, 0777);
    int fd = sceKernelOpen(AMB_DEBUG "/ps4_shell_feed_phase13.log", O_WRONLY|O_CREAT|O_APPEND, 0644);
    if (fd < 0) return;
    int64_t size = sceKernelLseek(fd, 0, SEEK_END);
    if (size >= 0 && size <= SHELL_DIAG_CAP - (int64_t)len)
        (void)sceKernelWrite(fd, msg, len);
    sceKernelClose(fd);
}
