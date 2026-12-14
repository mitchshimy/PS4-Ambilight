#include "hook_trace.h"
#include "ambient_hook_ps4.h"
#include <pthread.h>
#include <time.h>
#include <orbis/libkernel.h>
#include "virtual_query_abi.h"
#include <stddef.h>
#include <string.h>
#define PAGE_SIZE_PS4 0x4000u
#define CPU_R 1
#define CPU_W 2
#define CPU_X 4
#define PS4_MAP_PRIVATE_ANON 0x1002
static int region(void *p,size_t n,AmbientVirtualQuery *q) {
 uintptr_t a=(uintptr_t)p;
 if (!n || n>UINTPTR_MAX-a) return -1;
 memset(q,0,sizeof(*q));
 int qr=ambient_virtual_query(p,q);
 hook_trace("virtual_query",qr,(long)p,n);
 if(qr) return -1;
 hook_trace("region_bounds",(long)q->start,(long)q->end,((q->flags>>4)&1u));
 hook_trace("region_protection",q->protection,0,0);
 uint32_t flags=0; memcpy(&flags,(const char *)q+32,sizeof(flags));
 hook_trace("region_flags",flags,q->memory_type,0);
 if(a<(uintptr_t)q->start || a+n>(uintptr_t)q->end ||
    (q->protection&(CPU_R|CPU_X))!=(CPU_R|CPU_X)) return -1;
 /* Resident executable module mappings may report commitment clear.
  * Require a successful query, full range coverage and R-X permissions. */
 if(!((q->flags>>4)&1u)) hook_trace("rx_mapping_commit_clear",(long)p,n,0);
 return 0;
}
static int enter(void *v,void *p,size_t n) {
 AmbientPs4HookContext *c=v; AmbientVirtualQuery q;
 if(c->protection_fault || region(p,n,&q) || (q.protection&(CPU_R|CPU_X))!=(CPU_R|CPU_X)) return -1;
 int rc=c->quiesce(c->thread_ctx,p,n); hook_trace("quiesce",rc,0,0); return rc;
}
static void leave(void *v) { AmbientPs4HookContext *c=v; c->resume(c->thread_ctx); }
static int allocate(void *v,size_t n,void **p) {
 (void)v; if(!n || n>PAGE_SIZE_PS4) return -1;
 return sceKernelMmap(NULL,PAGE_SIZE_PS4,CPU_R|CPU_W,PS4_MAP_PRIVATE_ANON,-1,0,p);
}
static int seal(void *v,void *p,size_t n) {
 (void)v; if(!n || n>PAGE_SIZE_PS4) return -1;
 __builtin___clear_cache(p,(char *)p+n);
 return sceKernelMprotect(p,PAGE_SIZE_PS4,CPU_R|CPU_X);
}
static int release(void *v,void *p,size_t n) {
 (void)v; if(!n || n>PAGE_SIZE_PS4) return -1;
 return sceKernelMunmap(p,PAGE_SIZE_PS4);
}
static int replace(void *v,void *p,const void *old,const void *new,size_t n) {
 AmbientPs4HookContext *c=v; AmbientVirtualQuery q;
 uintptr_t a=(uintptr_t)p, base=a&~(uintptr_t)(PAGE_SIZE_PS4-1);
 if(c->protection_fault || !n || n>PAGE_SIZE_PS4-(a-base) || region((void *)base,PAGE_SIZE_PS4,&q)) return -1;
 int prot=q.protection;
 if((prot&(CPU_R|CPU_X))!=(CPU_R|CPU_X) || memcmp(p,old,n)) return -1;
 int wr=sceKernelMprotect((void *)base,PAGE_SIZE_PS4,prot|CPU_W); hook_trace("target_writable",wr,prot,0); if(wr) return -1;
 memcpy(p,new,n); __builtin___clear_cache(p,(char *)p+n);
 int rr=sceKernelMprotect((void *)base,PAGE_SIZE_PS4,prot); hook_trace("target_restore",rr,prot,0); if(!rr) return 0;
 /* Failed protection change is assumed not to alter the mapping. Restore
  * bytes while still writable; latch any persistent protection failure. */
 memcpy(p,old,n); __builtin___clear_cache(p,(char *)p+n);
 int rb=sceKernelMprotect((void *)base,PAGE_SIZE_PS4,prot); hook_trace("rollback_restore",rb,prot,0); if(rb) c->protection_fault=1;
 return -1;
}
int ambient_ps4_hook_ops(AmbientPs4HookContext *c,AmbientHookOps *o) {
 if(!c || !o || !c->quiesce || !c->resume || c->protection_fault) return -1;
 *o=(AmbientHookOps){c,enter,leave,allocate,seal,release,replace}; return 0;
}
