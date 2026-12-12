#ifndef AMBIENT_RELOCATOR_H
#define AMBIENT_RELOCATOR_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    AMBIENT_RELOCATE_OK = 0,
    AMBIENT_RELOCATE_INVALID_ARGUMENT,
    AMBIENT_RELOCATE_DECODE_ERROR,
    AMBIENT_RELOCATE_UNSUPPORTED_INSTRUCTION,
    AMBIENT_RELOCATE_INTERNAL_TARGET,
    AMBIENT_RELOCATE_DISPLACEMENT_RANGE,
    AMBIENT_RELOCATE_OUTPUT_TOO_SMALL
} AmbientRelocateResult;

/*
 * Relocate a complete, already-selected block of x86-64 instructions.
 *
 * Relative calls/jumps/conditional branches are rewritten to absolute forms.
 * RIP-relative memory operands are retained only when their new disp32 fits.
 * Branches or RIP-relative references into the overwritten source block are
 * rejected. Unknown position-dependent instruction forms fail closed.
 *
 * The relocated block is followed by an absolute jump to source + source_len.
 * This routine does not allocate memory, change page protections, or patch code.
 */
AmbientRelocateResult ambient_relocate_block(
    const uint8_t *source,
    size_t source_len,
    uint64_t source_address,
    uint64_t destination_address,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_len);

#endif
