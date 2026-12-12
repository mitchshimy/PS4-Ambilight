#include "ambient_hook_plan.h"
#include "hde64.h"
#include <string.h>

AmbientRelocateResult ambient_hook_prepare(const uint8_t *source, size_t available,
    uint64_t target, uint64_t replacement, uint64_t trampoline, AmbientHookPlan *plan)
{
    AmbientHookPlan candidate = {0};
    size_t n = 0;
    if (!plan) return AMBIENT_RELOCATE_INVALID_ARGUMENT;
    memset(plan, 0, sizeof(*plan));
    if (!source || available < 14 || !target || !replacement || !trampoline ||
        target == replacement || target == trampoline || replacement == trampoline)
        return AMBIENT_RELOCATE_INVALID_ARGUMENT;
    if (available > AMBIENT_HOOK_MAX_STOLEN) available = AMBIENT_HOOK_MAX_STOLEN;
    while (n < 14) {
        uint8_t window[32] = {0};
        hde64s decoded;
        size_t left = available - n;
        memcpy(window, source + n, left < 15 ? left : 15);
        unsigned len = hde64_disasm(window, &decoded);
        if (!len || len > 15 || len > left || (decoded.flags & F_ERROR))
            return AMBIENT_RELOCATE_DECODE_ERROR;
        n += len;
    }
    if (target > UINT64_MAX - n ||
        (replacement >= target && replacement - target < n) ||
        (trampoline >= target && trampoline - target < n) ||
        (target >= trampoline && target - trampoline < sizeof(candidate.trampoline)))
        return AMBIENT_RELOCATE_INVALID_ARGUMENT;
    AmbientRelocateResult result = ambient_relocate_block(source, n, target, trampoline,
        candidate.trampoline, sizeof(candidate.trampoline), &candidate.trampoline_len);
    if (result != AMBIENT_RELOCATE_OK) return result;
    candidate.stolen_len = n;
    memcpy(candidate.original, source, n);
    memset(candidate.patch, 0x90, n);
    candidate.patch[0] = 0xff; candidate.patch[1] = 0x25;
    memset(candidate.patch + 2, 0, 4);
    memcpy(candidate.patch + 6, &replacement, 8);
    *plan = candidate;
    return AMBIENT_RELOCATE_OK;
}
