#ifndef HOST_LIBKERNEL_H
#define HOST_LIBKERNEL_H
#include <stdint.h>
#include <sys/types.h>
int32_t sceKernelOpen(const char*, int, int);
int64_t sceKernelLseek(int32_t, int64_t, int);
ssize_t sceKernelRead(int32_t, void*, size_t);
ssize_t sceKernelWrite(int32_t, const void*, size_t);
int sceKernelClose(int32_t);
int32_t sceKernelMkdir(const char*, int);
int32_t sceKernelUnlink(const char*);
int32_t sceKernelRename(const char*, const char*);
typedef int OrbisPthreadAttr;
typedef int OrbisPthread;
int scePthreadAttrInit(OrbisPthreadAttr*);
int scePthreadAttrSetstacksize(OrbisPthreadAttr*, size_t);
int scePthreadAttrDestroy(OrbisPthreadAttr*);
int scePthreadCreate(OrbisPthread*, const OrbisPthreadAttr*, void*(*)(void*), void*, const char*);
int scePthreadDetach(OrbisPthread);
int32_t sceKernelDebugOutText(int32_t, const char*, ...);
uint32_t sceKernelLoadStartModule(const char*, size_t, const void*, uint32_t, void*, void*);
int32_t sceKernelDlsym(int32_t, const char*, void**);
typedef uint32_t OrbisKernelModule;
typedef struct { size_t size; char name[256]; } OrbisKernelModuleInfo;
int32_t sceKernelGetModuleList(OrbisKernelModule*, size_t, size_t*);
int32_t sceKernelGetModuleInfo(OrbisKernelModule, OrbisKernelModuleInfo*);
#endif
