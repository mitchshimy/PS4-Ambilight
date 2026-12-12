/* PS4 portability shim for the pinned MinHook HDE64 decoder.
 * Upstream pstdint.h uses Windows integer typedefs; this target uses C99 stdint.
 * The HDE64 source and table remain otherwise unmodified.
 */
#ifndef AMBIENT_HDE64_PSTDINT_H
#define AMBIENT_HDE64_PSTDINT_H
#include <stdint.h>
#endif
