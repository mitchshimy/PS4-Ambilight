#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../third_party/minhook-hde64/hde64.h"

static void test_single_byte_nop(void)
{
    const uint8_t code[15] = {0x90};
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 1);
    assert(hs.len == 1);
    assert((hs.flags & F_ERROR) == 0);
}

static void test_rel32_jump(void)
{
    const uint8_t code[15] = {0xE9, 0x01, 0x00, 0x00, 0x00};
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 5);
    assert(hs.len == 5);
    assert(hs.opcode == 0xE9);
    assert((hs.flags & F_RELATIVE) != 0);
    assert(hs.imm.imm32 == 1);
}

static void test_rel8_jump(void)
{
    const uint8_t code[15] = {0xEB, 0x7F};
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 2);
    assert(hs.len == 2);
    assert(hs.opcode == 0xEB);
    assert((hs.flags & F_RELATIVE) != 0);
    assert(hs.imm.imm8 == 0x7F);
}

static void test_rip_relative_memory_operand(void)
{
    const uint8_t code[15] = {
        0x48, 0x8B, 0x05, 0x78, 0x56, 0x34, 0x12
    };
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 7);
    assert(hs.len == 7);
    assert(hs.opcode == 0x8B);
    assert((hs.flags & F_MODRM) != 0);
    assert((hs.flags & F_DISP32) != 0);
    assert(hs.modrm_mod == 0);
    assert(hs.modrm_rm == 5);
    assert(hs.disp.disp32 == 0x12345678);
}

static void test_vex_instruction(void)
{
    const uint8_t code[15] = {0xC5, 0xF8, 0x77};
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 3);
    assert(hs.len == 3);
    assert((hs.flags & F_ERROR) == 0);
}

static void test_evex_instruction(void)
{
    const uint8_t code[15] = {0x62, 0xF1, 0x7C, 0x48, 0x58, 0xC0};
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 6);
    assert(hs.len == 6);
    assert((hs.flags & F_ERROR) == 0);
}


static void test_rel32_call(void)
{
    const uint8_t code[15] = {0xE8, 0x10, 0x00, 0x00, 0x00};
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 5);
    assert(hs.len == 5);
    assert(hs.opcode == 0xE8);
    assert((hs.flags & F_RELATIVE) != 0);
    assert(hs.imm.imm32 == 0x10);
}

static void test_modrm_sib_prologue(void)
{
    const uint8_t code[15] = {0x48, 0x89, 0x5C, 0x24, 0x08};
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 5);
    assert(hs.len == 5);
    assert((hs.flags & F_MODRM) != 0);
    assert((hs.flags & F_SIB) != 0);
    assert(hs.modrm_mod == 1);
    assert(hs.sib_base == 4);
    assert((hs.flags & F_DISP8) != 0);
}

static void test_return_instruction(void)
{
    const uint8_t code[15] = {0xC3};
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 1);
    assert(hs.len == 1);
    assert(hs.opcode == 0xC3);
    assert((hs.flags & F_ERROR) == 0);
}

static void test_legacy_prefix_instruction(void)
{
    const uint8_t code[15] = {0xF3, 0x0F, 0x1E, 0xFA};
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 4);
    assert(hs.len == 4);
    assert((hs.flags & F_ERROR) == 0);
}

static void test_overlong_prefix_sequence_rejected(void)
{
    uint8_t code[15];
    memset(code, 0x66, sizeof(code));
    hde64s hs;
    assert(hde64_disasm(code, &hs) == 15);
    assert(hs.len == 15);
    assert((hs.flags & F_ERROR) != 0);
    assert((hs.flags & F_ERROR_LENGTH) != 0);
}

int main(void)
{
    test_single_byte_nop();
    test_rel32_jump();
    test_rel8_jump();
    test_rel32_call();
    test_modrm_sib_prologue();
    test_return_instruction();
    test_legacy_prefix_instruction();
    test_overlong_prefix_sequence_rejected();
    test_rip_relative_memory_operand();
    test_vex_instruction();
    test_evex_instruction();

    puts("Pinned HDE64 decoder tests: PASS (11 cases)");
    return 0;
}
