#include "ambient_hook.h"
#include <string.h>
static int valid(const AmbientHookOps *o) {
 return o && o->enter && o->leave && o->allocate && o->seal && o->release && o->replace;
}
static int dispose(AmbientHook *h, const AmbientHookOps *o) {
 if (h->trampoline && o->release(o->ctx,h->trampoline,AMBIENT_HOOK_TRAMPOLINE_CAPACITY)) return -1;
 memset(h,0,sizeof(*h)); return 0;
}
AmbientHookDiagnostic ambient_hook_diagnostic;
int ambient_hook_install(AmbientHook *h,const AmbientHookOps *o,void *target,size_t available,void *replacement) {
 AmbientHookDiagnostic *d=&ambient_hook_diagnostic;
 memset(d,0,sizeof(*d)); d->stage="validate"; d->rc=-1;
 if (!h || !valid(o) || h->installed || h->trampoline || !target || !replacement || available<14) return -1;
 if (available>AMBIENT_HOOK_MAX_STOLEN) available=AMBIENT_HOOK_MAX_STOLEN;
 d->stage="allocate"; d->rc=o->allocate(o->ctx,AMBIENT_HOOK_TRAMPOLINE_CAPACITY,&h->trampoline);
 if (d->rc || !h->trampoline) return -1;
 h->target=target;
 d->stage="enter"; d->rc=o->enter(o->ctx,target,available);
 if (d->rc) { dispose(h,o); return -1; }
 memcpy(d->bytes,target,available); d->byte_count=available;
 d->stage="prepare"; d->rc=ambient_hook_prepare(target,available,(uintptr_t)target,(uintptr_t)replacement,(uintptr_t)h->trampoline,&h->plan);
 d->stolen=h->plan.stolen_len; d->trampoline_len=h->plan.trampoline_len;
 int ok=d->rc==AMBIENT_RELOCATE_OK;
 if (ok) {
  memcpy(h->trampoline,h->plan.trampoline,h->plan.trampoline_len);
  d->stage="seal"; d->rc=o->seal(o->ctx,h->trampoline,AMBIENT_HOOK_TRAMPOLINE_CAPACITY); ok=!d->rc;
 }
 if (ok) { d->stage="replace"; d->rc=o->replace(o->ctx,target,h->plan.original,h->plan.patch,h->plan.stolen_len); ok=!d->rc; }
 if (ok) h->installed=1;
 o->leave(o->ctx);
 if (!ok) { dispose(h,o); return -1; }
 d->stage="complete"; return 0;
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
