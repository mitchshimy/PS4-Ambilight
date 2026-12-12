#ifndef AMBIENT_HOOK_PLAN_H
#define AMBIENT_HOOK_PLAN_H
#include <stddef.h>
#include <stdint.h>
#include "ambient_relocator.h"
#define AMBIENT_HOOK_MAX_STOLEN 32u
#define AMBIENT_HOOK_TRAMPOLINE_CAPACITY 272u
typedef struct {
    size_t stolen_len, trampoline_len;
    uint8_t original[AMBIENT_HOOK_MAX_STOLEN];
    uint8_t patch[AMBIENT_HOOK_MAX_STOLEN];
    uint8_t trampoline[AMBIENT_HOOK_TRAMPOLINE_CAPACITY];
} AmbientHookPlan;
/* Pure preparation: no live writes, allocation or thread control. */
AmbientRelocateResult ambient_hook_prepare(const uint8_t *source, size_t available,
    uint64_t target, uint64_t replacement, uint64_t trampoline, AmbientHookPlan *plan);
#endif
