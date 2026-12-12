#ifndef AMBIENT_HOOK_H
#define AMBIENT_HOOK_H
#include "ambient_hook_plan.h"
/* Platform callbacks must provide exclusive execution of the target region,
 * including no suspended instruction pointer inside it. No default bypass. */
typedef struct {
 void *ctx;
 int (*enter)(void *, void *, size_t);
 void (*leave)(void *);
 int (*allocate)(void *, size_t, void **);
 int (*seal)(void *, void *, size_t);
 int (*release)(void *, void *, size_t);
 /* Transactional write: on failure bytes must be unchanged; platform must latch any protection restoration fault. */
 int (*replace)(void *, void *, const void *, const void *, size_t);
} AmbientHookOps;
typedef struct {
 void *target, *trampoline;
 AmbientHookPlan plan;
 int installed;
} AmbientHook;
/* Zero-initialize hook before first use. On release failure retain ownership. */
typedef struct { const char *stage; int rc; size_t stolen, trampoline_len; uint8_t bytes[32]; size_t byte_count; uintptr_t region_start, region_end; int protection; uintptr_t query_address; size_t query_length; unsigned committed, flags; int memory_type; uint8_t query_raw[72]; } AmbientHookDiagnostic;
extern AmbientHookDiagnostic ambient_hook_diagnostic;
int ambient_hook_install(AmbientHook *, const AmbientHookOps *, void *, size_t, void *);
/* Caller must additionally guarantee no active replacement/trampoline users. */
int ambient_hook_remove(AmbientHook *, const AmbientHookOps *);
#endif
