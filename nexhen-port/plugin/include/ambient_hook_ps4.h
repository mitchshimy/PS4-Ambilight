#ifndef AMBIENT_HOOK_PS4_H
#define AMBIENT_HOOK_PS4_H
#include "ambient_hook.h"
/* The caller supplies a proven quiescence provider; NULL is rejected.
 * A protection restoration failure is latched and blocks further patches. */
typedef struct {
 void *thread_ctx;
 int (*quiesce)(void *, void *, size_t);
 void (*resume)(void *);
 int protection_fault;
} AmbientPs4HookContext;
int ambient_ps4_hook_ops(AmbientPs4HookContext *, AmbientHookOps *);
#endif
