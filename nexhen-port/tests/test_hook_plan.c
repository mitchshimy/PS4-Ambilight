#include "ambient_hook_plan.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void) {
    uint8_t code[32]; AmbientHookPlan p; uint64_t dest;
    memset(code, 0x90, sizeof(code));
    code[13] = 0x48; code[14] = 0x89; code[15] = 0xc0;
    assert(ambient_hook_prepare(code, sizeof(code), 0x1000, 0x2000, 0x3000, &p) == AMBIENT_RELOCATE_OK);
    assert(p.stolen_len == 16 && p.trampoline_len == 30);
    assert(!memcmp(p.original, code, 16));
    memcpy(&dest, p.patch + 6, 8); assert(dest == 0x2000);
    assert(p.patch[0] == 0xff && p.patch[1] == 0x25 && p.patch[14] == 0x90);
    assert(ambient_hook_prepare(code, 14, 0x1000, 0x2000, 0x3000, &p) == AMBIENT_RELOCATE_DECODE_ERROR);
    assert(!p.stolen_len && !p.trampoline_len);
    assert(ambient_hook_prepare(code, 32, 0x1000, 0x1001, 0x3000, &p) == AMBIENT_RELOCATE_INVALID_ARGUMENT);
    code[0] = 0xeb; code[1] = 0;
    assert(ambient_hook_prepare(code, 32, 0x1000, 0x2000, 0x3000, &p) == AMBIENT_RELOCATE_INTERNAL_TARGET);
    assert(!p.stolen_len);
    puts("Hook preparation tests: PASS");
}
