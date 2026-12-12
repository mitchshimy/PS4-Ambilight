#include "ambient_relocator.h"

#include <limits.h>
#include <stdbool.h>
#include <string.h>

#include "hde64.h"

#define AMBIENT_MAX_STOLEN 32u
#define ABSOLUTE_JUMP_SIZE 14u
#define ABSOLUTE_CALL_SIZE 16u
#define CONDITIONAL_JUMP_SIZE 16u

static bool add_signed_u64(uint64_t base, int64_t displacement, uint64_t *result)
{
    if (displacement >= 0) {
        uint64_t amount = (uint64_t)displacement;
        if (base > UINT64_MAX - amount) return false;
        *result = base + amount;
    } else {
        uint64_t amount = (uint64_t)(-(displacement + 1)) + 1u;
        if (base < amount) return false;
        *result = base - amount;
    }
    return true;
}

static bool in_source_block(uint64_t target, uint64_t start, size_t length)
{
    return target >= start && target - start < (uint64_t)length;
}

static size_t immediate_size(const hde64s *hs)
{
    if (hs->flags & F_IMM64) return 8;
    if (hs->flags & F_IMM32) return 4;
    if (hs->flags & F_IMM16) return 2;
    if (hs->flags & F_IMM8) return 1;
    return 0;
}

static bool emit_absolute_jump(uint8_t *out, size_t capacity,
                               uint64_t destination)
{
    static const uint8_t opcode[6] = {0xff, 0x25, 0, 0, 0, 0};
    if (capacity < ABSOLUTE_JUMP_SIZE) return false;
    memcpy(out, opcode, sizeof(opcode));
    memcpy(out + sizeof(opcode), &destination, sizeof(destination));
    return true;
}

static bool relative_target(const hde64s *hs, const uint8_t *instruction,
                            uint64_t next_address, uint64_t *target)
{
    int64_t displacement;
    (void)instruction;

    if (hs->flags & F_IMM8)
        displacement = (int8_t)hs->imm.imm8;
    else if (hs->flags & F_IMM32)
        displacement = (int32_t)hs->imm.imm32;
    else
        return false;

    return add_signed_u64(next_address, displacement, target);
}

AmbientRelocateResult ambient_relocate_block(
    const uint8_t *source,
    size_t source_len,
    uint64_t source_address,
    uint64_t destination_address,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_len)
{
    size_t source_offset = 0;
    size_t written = 0;

    if (output_len != NULL) *output_len = 0;
    if (source == NULL || output == NULL || output_len == NULL ||
        source_len == 0 || source_len > AMBIENT_MAX_STOLEN ||
        source_address > UINT64_MAX - source_len ||
        destination_address > UINT64_MAX - output_capacity)
        return AMBIENT_RELOCATE_INVALID_ARGUMENT;

    while (source_offset < source_len) {
        hde64s hs;
        uint8_t decode_window[32] = {0};
        size_t remaining = source_len - source_offset;
        size_t decode_bytes = remaining < 15 ? remaining : 15;
        memcpy(decode_window, source + source_offset, decode_bytes);
        unsigned int instruction_len = hde64_disasm(decode_window, &hs);
        uint64_t instruction_address = source_address + source_offset;
        uint64_t next_address;
        const uint8_t *instruction = source + source_offset;
        uint8_t *destination = output + written;
        bool rip_relative;

        if ((hs.flags & F_ERROR) || instruction_len == 0 ||
            instruction_len > 15 || source_offset + instruction_len > source_len)
            return AMBIENT_RELOCATE_DECODE_ERROR;
        if (instruction_address > UINT64_MAX - instruction_len)
            return AMBIENT_RELOCATE_INVALID_ARGUMENT;
        next_address = instruction_address + instruction_len;

        if (hs.flags & F_RELATIVE) {
            uint64_t target;
            uint8_t condition;
            size_t needed;

            /* Prefix-dependent relative forms are deliberately unsupported. */
            if (hs.flags & F_PREFIX_ANY)
                return AMBIENT_RELOCATE_UNSUPPORTED_INSTRUCTION;
            if (!relative_target(&hs, instruction, next_address, &target))
                return AMBIENT_RELOCATE_UNSUPPORTED_INSTRUCTION;
            if (in_source_block(target, source_address, source_len))
                return AMBIENT_RELOCATE_INTERNAL_TARGET;

            if (hs.opcode == 0xe8) {
                static const uint8_t call_sequence[8] = {
                    0xff, 0x15, 0x02, 0, 0, 0, 0xeb, 0x08
                };
                needed = ABSOLUTE_CALL_SIZE;
                if (output_capacity - written < needed)
                    return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
                memcpy(destination, call_sequence, sizeof(call_sequence));
                memcpy(destination + sizeof(call_sequence), &target, sizeof(target));
                written += needed;
            } else if (hs.opcode == 0xe9 || hs.opcode == 0xeb) {
                needed = ABSOLUTE_JUMP_SIZE;
                if (!emit_absolute_jump(destination, output_capacity - written, target))
                    return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
                written += needed;
            } else if (hs.opcode >= 0x70 && hs.opcode <= 0x7f) {
                condition = (uint8_t)(hs.opcode ^ 1u);
                needed = CONDITIONAL_JUMP_SIZE;
                if (output_capacity - written < needed)
                    return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
                destination[0] = condition;
                destination[1] = ABSOLUTE_JUMP_SIZE;
                if (!emit_absolute_jump(destination + 2,
                                        output_capacity - written - 2, target))
                    return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
                written += needed;
            } else if (hs.opcode == 0x0f && hs.opcode2 >= 0x80 && hs.opcode2 <= 0x8f) {
                condition = (uint8_t)(0x70u | ((hs.opcode2 & 0x0fu) ^ 1u));
                needed = CONDITIONAL_JUMP_SIZE;
                if (output_capacity - written < needed)
                    return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
                destination[0] = condition;
                destination[1] = ABSOLUTE_JUMP_SIZE;
                if (!emit_absolute_jump(destination + 2,
                                        output_capacity - written - 2, target))
                    return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
                written += needed;
            } else {
                /* LOOP/JCXZ and other relative encodings are not yet supported. */
                return AMBIENT_RELOCATE_UNSUPPORTED_INSTRUCTION;
            }
        } else {
            rip_relative = (hs.flags & F_MODRM) &&
                           !(hs.flags & F_PREFIX_67) &&
                           hs.modrm_mod == 0 && hs.modrm_rm == 5;
            if (rip_relative) {
                size_t imm_size = immediate_size(&hs);
                size_t displacement_offset;
                int32_t old_displacement;
                int64_t new_displacement;
                uint64_t target;
                uint64_t relocated_next;

                if (instruction_len < imm_size + sizeof(int32_t))
                    return AMBIENT_RELOCATE_DECODE_ERROR;
                displacement_offset = instruction_len - imm_size - sizeof(int32_t);
                memcpy(&old_displacement, instruction + displacement_offset,
                       sizeof(old_displacement));
                if (!add_signed_u64(next_address, old_displacement, &target))
                    return AMBIENT_RELOCATE_DISPLACEMENT_RANGE;
                if (in_source_block(target, source_address, source_len))
                    return AMBIENT_RELOCATE_INTERNAL_TARGET;
                if (destination_address > UINT64_MAX - written - instruction_len)
                    return AMBIENT_RELOCATE_INVALID_ARGUMENT;
                relocated_next = destination_address + written + instruction_len;
                if (target >= relocated_next) {
                    uint64_t distance = target - relocated_next;
                    if (distance > INT32_MAX)
                        return AMBIENT_RELOCATE_DISPLACEMENT_RANGE;
                    new_displacement = (int64_t)distance;
                } else {
                    uint64_t distance = relocated_next - target;
                    if (distance > (uint64_t)INT32_MAX + 1u)
                        return AMBIENT_RELOCATE_DISPLACEMENT_RANGE;
                    new_displacement = -(int64_t)distance;
                }
                if (output_capacity - written < instruction_len)
                    return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
                memcpy(destination, instruction, instruction_len);
                {
                    int32_t adjusted = (int32_t)new_displacement;
                    memcpy(destination + displacement_offset, &adjusted,
                           sizeof(adjusted));
                }
                written += instruction_len;
            } else {
                if (output_capacity - written < instruction_len)
                    return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
                memcpy(destination, instruction, instruction_len);
                written += instruction_len;
            }
        }

        source_offset += instruction_len;
    }

    if (output_capacity - written < ABSOLUTE_JUMP_SIZE)
        return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
    if (!emit_absolute_jump(output + written, output_capacity - written,
                            source_address + source_len))
        return AMBIENT_RELOCATE_OUTPUT_TOO_SMALL;
    written += ABSOLUTE_JUMP_SIZE;
    *output_len = written;
    return AMBIENT_RELOCATE_OK;
}
