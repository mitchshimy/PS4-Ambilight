#include "hook_trace.h"
#include "ambient_hook.h"
#include <string.h>
static int valid(const AmbientHookOps *o) {
 return o && o->enter && o->leave && o->allocate && o->seal && o->release && o->replace;
}
static int dispose(AmbientHook *h, const AmbientHookOps *o) {
 if (h->trampoline && o->release(o->ctx,h->trampoline,AMBIENT_HOOK_TRAMPOLINE_CAPACITY)) return -1;
 memset(h,0,sizeof(*h)); return 0;
}
int ambient_hook_install(AmbientHook *h,const AmbientHookOps *o,void *target,size_t available,void *replacement) {
 if (!h || !valid(o) || h->installed || h->trampoline || !target || !replacement || available<14) return -1;
 if (available>AMBIENT_HOOK_MAX_STOLEN) available=AMBIENT_HOOK_MAX_STOLEN;
 int ar=o->allocate(o->ctx,AMBIENT_HOOK_TRAMPOLINE_CAPACITY,&h->trampoline); hook_trace("allocate",ar,(long)h->trampoline,0); if(ar || !h->trampoline) return -1;
 h->target=target;
 int er=o->enter(o->ctx,target,available); hook_trace("enter",er,available,0); if (er) { dispose(h,o); return -1; }
 int pr=ambient_hook_prepare(target,available,(uintptr_t)target,(uintptr_t)replacement,(uintptr_t)h->trampoline,&h->plan); hook_trace("prepare",pr,h->plan.stolen_len,h->plan.trampoline_len); int ok=pr==AMBIENT_RELOCATE_OK;
 if (ok) {
  memcpy(h->trampoline,h->plan.trampoline,h->plan.trampoline_len);
  int sr=o->seal(o->ctx,h->trampoline,AMBIENT_HOOK_TRAMPOLINE_CAPACITY); hook_trace("seal",sr,0,0); ok=!sr;
 }
 if (ok) { int rr=o->replace(o->ctx,target,h->plan.original,h->plan.patch,h->plan.stolen_len); hook_trace("replace",rr,0,0); ok=!rr; }
 if (ok) h->installed=1;
 o->leave(o->ctx);
 if (!ok) { dispose(h,o); return -1; }
 return 0;
}
int ambient_hook_remove(AmbientHook *h,const AmbientHookOps *o) {
 if (!h || !valid(o)) return -1;
 if (h->installed) {
  if (o->enter(o->ctx,h->target,h->plan.stolen_len)) return -1;
  int rc=o->replace(o->ctx,h->target,h->plan.patch,h->plan.original,h->plan.stolen_len);
  if (!rc) h->installed=0;
  o->leave(o->ctx);
  if (rc) return -1;
 }
 return dispose(h,o);
}
