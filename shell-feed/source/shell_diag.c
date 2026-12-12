#include "shell_internal.h"
#include <fcntl.h>
void shell_diag(const char *fmt, ...) {
    char msg[512];
    int n = snprintf(msg, sizeof(msg), "[SHELL-NEX-P13] pid=%d ", (int)getpid());
    if (n < 0 || n >= (int)sizeof(msg)-2) return;
    va_list ap; va_start(ap, fmt); vsnprintf(msg+n, sizeof(msg)-n-1, fmt, ap); va_end(ap);
    size_t len = strlen(msg); if (len && msg[len-1] != '\n') msg[len++] = '\n'; msg[len] = 0;
    sceKernelDebugOutText(0, msg);
    sceKernelMkdir(AMB_ROOT, 0777);
    sceKernelMkdir(AMB_REPORTS, 0777);
    sceKernelMkdir(AMB_DEBUG, 0777);
    int fd = open(AMB_DEBUG "/ps4_shell_feed_phase13.log", O_WRONLY|O_CREAT|O_APPEND, 0644);
    if (fd >= 0) { (void)write(fd, msg, len); close(fd); }
}
