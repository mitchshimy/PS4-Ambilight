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
 ambient_hook_diagnostic.query_address=a; ambient_hook_diagnostic.query_length=n;
 if (!n || n>UINTPTR_MAX-a) { ambient_hook_diagnostic.stage="region-invalid-length"; return -1; }
 memset(q,0,sizeof(*q));
 int rc=ambient_virtual_query(p,q);
 if(rc) { ambient_hook_diagnostic.stage="virtual-query"; return rc; }
 ambient_hook_diagnostic.region_start=(uintptr_t)q->start; ambient_hook_diagnostic.region_end=(uintptr_t)q->end; ambient_hook_diagnostic.protection=q->protection;
 ambient_hook_diagnostic.committed=((q->flags>>4)&1u);
 ambient_hook_diagnostic.flags=((q->flags>>0)&1u) | (((q->flags>>1)&1u)<<1) | (((q->flags>>2)&1u)<<2) | (((q->flags>>3)&1u)<<3) | (((q->flags>>4)&1u)<<4);
 ambient_hook_diagnostic.memory_type=q->memory_type;
 memcpy(ambient_hook_diagnostic.query_raw,q,sizeof(*q));
 if(a<(uintptr_t)q->start) { ambient_hook_diagnostic.stage="region-start"; return -1; }
 if(a+n>(uintptr_t)q->end) { ambient_hook_diagnostic.stage="region-end"; return -1; }
 /* Named flexible executable library mappings can report committed=0.
  * Accept only the observed mapping class; retain bounds and RX checks. */
 if(!((q->flags>>4)&1u)) {
  size_t len=0;
  while(len<sizeof(q->name) && q->name[len]) ++len;
  if(!((q->flags>>0)&1u) || ((q->flags>>1)&1u) || ((q->flags>>2)&1u) || ((q->flags>>3)&1u) ||
     q->memory_type!=0 || q->protection!=(CPU_R|CPU_X) || len<6 || len==sizeof(q->name) ||
     memcmp(q->name+len-5,".sprx",5)!=0) {
   ambient_hook_diagnostic.stage="region-uncommitted"; return -1;
  }
 }
 return 0;
}
static int enter(void *v,void *p,size_t n) {
 AmbientPs4HookContext *c=v; AmbientVirtualQuery q;
 if(c->protection_fault) { ambient_hook_diagnostic.stage="protection-fault"; return -1; }
 int rc=region(p,n,&q); if(rc) return rc;
 if((q.protection&(CPU_R|CPU_X))!=(CPU_R|CPU_X)) { ambient_hook_diagnostic.stage="region-permissions"; return -1; }
 ambient_hook_diagnostic.stage="quiesce";
 return c->quiesce(c->thread_ctx,p,n);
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
 ambient_hook_diagnostic.stage="target-writable";
 int rc=sceKernelMprotect((void *)base,PAGE_SIZE_PS4,prot|CPU_W); if(rc) return rc;
 memcpy(p,new,n); __builtin___clear_cache(p,(char *)p+n);
 ambient_hook_diagnostic.stage="target-restore";
 rc=sceKernelMprotect((void *)base,PAGE_SIZE_PS4,prot); if(!rc) return 0;
 /* Failed protection change is assumed not to alter the mapping. Restore
  * bytes while still writable; latch any persistent protection failure. */
 memcpy(p,old,n); __builtin___clear_cache(p,(char *)p+n);
 if(sceKernelMprotect((void *)base,PAGE_SIZE_PS4,prot)) c->protection_fault=1;
 return rc;
}
int ambient_ps4_hook_ops(AmbientPs4HookContext *c,AmbientHookOps *o) {
 if(!c || !o || !c->quiesce || !c->resume || c->protection_fault) return -1;
 *o=(AmbientHookOps){c,enter,leave,allocate,seal,release,replace}; return 0;
}
