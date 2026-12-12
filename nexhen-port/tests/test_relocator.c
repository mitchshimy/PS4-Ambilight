#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "../plugin/include/ambient_relocator.h"
#include "../third_party/minhook-hde64/hde64.h"

#define SOURCE_ADDRESS UINT64_C(0x0000000000100000)
#define DEST_ADDRESS   UINT64_C(0x0000000000200000)

static uint64_t read_u64(const uint8_t *p)
{
    uint64_t value;
    memcpy(&value, p, sizeof(value));
    return value;
}

static int32_t read_i32(const uint8_t *p)
{
    int32_t value;
    memcpy(&value, p, sizeof(value));
    return value;
}

static void fill_nops(uint8_t *code, size_t length)
{
    memset(code, 0x90, length);
}

static void test_rel32_call_expands_and_preserves_target(void)
{
    uint8_t source[14] = {0xe8, 0x20, 0, 0, 0};
    uint8_t output[128];
    size_t output_len = 0;
    uint64_t expected_target = SOURCE_ADDRESS + 5 + 0x20;

    fill_nops(source + 5, sizeof(source) - 5);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_OK);
    assert(output_len == 16 + 9 + 14);
    assert(memcmp(output, "\xff\x15\x02\x00\x00\x00\xeb\x08", 8) == 0);
    assert(read_u64(output + 8) == expected_target);
    assert(memcmp(output + 16, source + 5, 9) == 0);
    assert(output[25] == 0xff && output[26] == 0x25);
    assert(read_u64(output + 31) == SOURCE_ADDRESS + sizeof(source));
}

static void test_rel8_jump_expands_and_preserves_target(void)
{
    uint8_t source[14] = {0xeb, 0x20};
    uint8_t output[128];
    size_t output_len = 0;
    uint64_t expected_target = SOURCE_ADDRESS + 2 + 0x20;

    fill_nops(source + 2, sizeof(source) - 2);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_OK);
    assert(output[0] == 0xff && output[1] == 0x25);
    assert(read_u64(output + 6) == expected_target);
    assert(output_len == 14 + 12 + 14);
}

static void test_short_conditional_branch_expands(void)
{
    uint8_t source[14] = {0x75, 0x20};
    uint8_t output[128];
    size_t output_len = 0;
    uint64_t expected_target = SOURCE_ADDRESS + 2 + 0x20;

    fill_nops(source + 2, sizeof(source) - 2);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_OK);
    assert(output[0] == 0x74); /* inverse condition: JZ */
    assert(output[1] == 14);
    assert(output[2] == 0xff && output[3] == 0x25);
    assert(read_u64(output + 8) == expected_target);
    assert(output_len == 16 + 12 + 14);
}

static void test_near_conditional_branch_expands(void)
{
    uint8_t source[14] = {0x0f, 0x85, 0x20, 0, 0, 0};
    uint8_t output[128];
    size_t output_len = 0;
    uint64_t expected_target = SOURCE_ADDRESS + 6 + 0x20;

    fill_nops(source + 6, sizeof(source) - 6);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_OK);
    assert(output[0] == 0x74); /* inverse condition: JZ */
    assert(output[1] == 14);
    assert(read_u64(output + 8) == expected_target);
    assert(output_len == 16 + 8 + 14);
}

static void test_rip_relative_memory_target_is_preserved(void)
{
    uint8_t source[14] = {0x48, 0x8b, 0x05, 0x00, 0x10, 0x00, 0x00};
    uint8_t output[128];
    size_t output_len = 0;
    uint64_t expected_target = SOURCE_ADDRESS + 7 + 0x1000;
    uint64_t actual_target;

    fill_nops(source + 7, sizeof(source) - 7);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_OK);
    actual_target = DEST_ADDRESS + 7 + (int64_t)read_i32(output + 3);
    assert(actual_target == expected_target);
    assert(memcmp(output + 7, source + 7, 7) == 0);
    assert(output_len == sizeof(source) + 14);
}

static void test_internal_branch_target_is_rejected(void)
{
    uint8_t source[14] = {0xe9, 0, 0, 0, 0};
    uint8_t output[128];
    size_t output_len = 99;

    fill_nops(source + 5, sizeof(source) - 5);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_INTERNAL_TARGET);
    assert(output_len == 0);
}

static void test_internal_rip_reference_is_rejected(void)
{
    uint8_t source[14] = {0x48, 0x8b, 0x05, 0, 0, 0, 0};
    uint8_t output[128];
    size_t output_len = 99;
    /* The memory operand points at source + 7, inside the overwritten block. */

    fill_nops(source + 7, sizeof(source) - 7);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_INTERNAL_TARGET);
    assert(output_len == 0);
}

static void test_loop_instruction_is_rejected(void)
{
    uint8_t source[14] = {0xe2, 0x20};
    uint8_t output[128];
    size_t output_len = 0;

    fill_nops(source + 2, sizeof(source) - 2);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_UNSUPPORTED_INSTRUCTION);
}

static void test_output_capacity_is_checked(void)
{
    uint8_t source[14];
    uint8_t output[8];
    size_t output_len = 99;

    fill_nops(source, sizeof(source));
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_OUTPUT_TOO_SMALL);
    assert(output_len == 0);
}

static void test_source_length_must_end_on_instruction_boundary(void)
{
    const uint8_t source[14] = {0x48, 0x8b, 0x05, 0x01, 0x02, 0x03, 0x04};
    uint8_t output[128];
    size_t output_len = 0;

    assert(ambient_relocate_block(source, 6, SOURCE_ADDRESS, DEST_ADDRESS,
                                  output, sizeof(output), &output_len) ==
           AMBIENT_RELOCATE_DECODE_ERROR);
}


static void test_address_size_override_is_not_rip_relative(void)
{
    uint8_t source[14] = {0x67, 0x48, 0x8b, 0x05, 0x78, 0x56, 0x34, 0x12};
    uint8_t output[128];
    size_t output_len = 0;

    fill_nops(source + 8, sizeof(source) - 8);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_OK);
    assert(memcmp(output, source, sizeof(source)) == 0);
    assert(output_len == sizeof(source) + 14);
}

static void test_rip_relative_displacement_overflow_is_rejected(void)
{
    uint8_t source[14] = {0x48, 0x8b, 0x05, 0x00, 0x10, 0x00, 0x00};
    uint8_t output[128];
    size_t output_len = 0;

    fill_nops(source + 7, sizeof(source) - 7);
    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  UINT64_C(0x0000009000000000), output,
                                  sizeof(output), &output_len) ==
           AMBIENT_RELOCATE_DISPLACEMENT_RANGE);
}

static void test_truncated_instruction_does_not_read_past_input(void)
{
    const uint8_t source[1] = {0x0f};
    uint8_t output[64];
    size_t output_len = 0;

    assert(ambient_relocate_block(source, sizeof(source), SOURCE_ADDRESS,
                                  DEST_ADDRESS, output, sizeof(output),
                                  &output_len) == AMBIENT_RELOCATE_DECODE_ERROR);
    assert(output_len == 0);
}


static uint8_t *allocate_executable_test_page(void)
{
    long page_size = sysconf(_SC_PAGESIZE);
    void *page;
    assert(page_size > 0);
    page = mmap(NULL, (size_t)page_size, PROT_READ | PROT_WRITE | PROT_EXEC,
                MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(page != MAP_FAILED);
    return (uint8_t *)page;
}

static void test_executable_trampoline_preserves_relative_call(void)
{
    uint8_t *page = allocate_executable_test_page();
    uint8_t *source = page + 0x100;
    uint8_t *helper = page + 0x200;
    uint8_t *trampoline = page + 0x400;
    uint8_t code[14];
    size_t output_len = 0;
    int (*run)(void) = (int (*)(void))(void *)trampoline;
    int32_t call_displacement = (int32_t)(helper - (source + 5));

    memset(code, 0x90, sizeof(code));
    code[0] = 0xe8;
    memcpy(code + 1, &call_displacement, sizeof(call_displacement));
    code[5] = 0xc3;
    memcpy(source, code, sizeof(code));
    /* mov eax, 42; ret */
    helper[0] = 0xb8;
    helper[1] = 42;
    helper[2] = 0;
    helper[3] = 0;
    helper[4] = 0;
    helper[5] = 0xc3;

    assert(ambient_relocate_block(source, sizeof(code), (uint64_t)source,
                                  (uint64_t)trampoline, trampoline, 128,
                                  &output_len) == AMBIENT_RELOCATE_OK);
    assert(output_len > 16);
    assert(run() == 42);
    assert(munmap(page, (size_t)sysconf(_SC_PAGESIZE)) == 0);
}

static void test_executable_trampoline_preserves_conditional_branch(void)
{
    uint8_t *page = allocate_executable_test_page();
    uint8_t *source = page + 0x100;
    uint8_t *helper = page + 0x170;
    uint8_t *trampoline = page + 0x400;
    uint8_t code[14];
    size_t output_len = 0;
    int (*run)(void) = (int (*)(void))(void *)trampoline;
    int8_t branch_displacement = (int8_t)(helper - (source + 4));

    memset(code, 0x90, sizeof(code));
    code[0] = 0x31; code[1] = 0xc0; /* xor eax, eax: ZF=1 */
    code[2] = 0x74; code[3] = (uint8_t)branch_displacement; /* jz helper */
    code[4] = 0xb8; code[5] = 1; code[6] = 0; code[7] = 0; code[8] = 0;
    code[9] = 0xc3;
    memcpy(source, code, sizeof(code));
    /* mov eax, 77; ret */
    helper[0] = 0xb8;
    helper[1] = 77;
    helper[2] = 0;
    helper[3] = 0;
    helper[4] = 0;
    helper[5] = 0xc3;

    assert(ambient_relocate_block(source, sizeof(code), (uint64_t)source,
                                  (uint64_t)trampoline, trampoline, 128,
                                  &output_len) == AMBIENT_RELOCATE_OK);
    assert(output_len > 16);
    assert(run() == 77);
    assert(munmap(page, (size_t)sysconf(_SC_PAGESIZE)) == 0);
}

static void test_executable_trampoline_preserves_rip_relative_read(void)
{
    uint8_t *page = allocate_executable_test_page();
    uint8_t *source = page + 0x100;
    uint32_t *data = (uint32_t *)(void *)(page + 0x180);
    uint8_t *trampoline = page + 0x400;
    uint8_t code[14];
    size_t output_len = 0;
    int (*run)(void) = (int (*)(void))(void *)trampoline;
    int32_t memory_displacement = (int32_t)((uint8_t *)data - (source + 6));

    memset(code, 0x90, sizeof(code));
    code[0] = 0x8b; code[1] = 0x05;
    memcpy(code + 2, &memory_displacement, sizeof(memory_displacement));
    code[6] = 0xc3;
    memcpy(source, code, sizeof(code));
    *data = UINT32_C(0x1234abcd);

    assert(ambient_relocate_block(source, sizeof(code), (uint64_t)source,
                                  (uint64_t)trampoline, trampoline, 128,
                                  &output_len) == AMBIENT_RELOCATE_OK);
    assert(output_len > sizeof(code));
    assert((uint32_t)run() == UINT32_C(0x1234abcd));
    assert(munmap(page, (size_t)sysconf(_SC_PAGESIZE)) == 0);
}

int main(void)
{
    test_rel32_call_expands_and_preserves_target();
    test_rel8_jump_expands_and_preserves_target();
    test_short_conditional_branch_expands();
    test_near_conditional_branch_expands();
    test_rip_relative_memory_target_is_preserved();
    test_internal_branch_target_is_rejected();
    test_internal_rip_reference_is_rejected();
    test_loop_instruction_is_rejected();
    test_output_capacity_is_checked();
    test_source_length_must_end_on_instruction_boundary();
    test_address_size_override_is_not_rip_relative();
    test_rip_relative_displacement_overflow_is_rejected();
    test_truncated_instruction_does_not_read_past_input();
    test_executable_trampoline_preserves_relative_call();
    test_executable_trampoline_preserves_conditional_branch();
    test_executable_trampoline_preserves_rip_relative_read();
    puts("Ambient x86-64 relocator tests: PASS (16 cases, including 3 executable trampoline cases)");
    return 0;
}
