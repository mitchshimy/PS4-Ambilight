#ifndef AMBIENT_DYNLIB_H
#define AMBIENT_DYNLIB_H
#include <orbis/libkernel.h>
static inline int sys_dynlib_dlsym(int handle,const char *name,void *out) { return sceKernelDlsym(handle,name,(void **)out); }
static inline int sys_dynlib_load_prx(const char *name,int *out) {
 int handle=(int)sceKernelLoadStartModule(name,0,NULL,0,NULL,NULL);
 *out=handle>0?handle:0; return handle>0?0:-1;
}
#endif
