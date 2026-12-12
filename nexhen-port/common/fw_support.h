// fw_support.h -- firmware status for the current standalone shell-feed payload.
// More: docs/code-comments.md (common/fw_support.h:1)
#ifndef FW_SUPPORT_H
#define FW_SUPPORT_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

typedef enum {
    FW_UNKNOWN = 0,  // couldn't read/decode the version: say nothing
    FW_SUPPORTED,    // in the payload's supported list (39 versions)
    FW_NOT_LISTED    // not in that list
} FwSupport;

// Decodes the SDK version as BCD: major in bits 24-31, minor in bits 16-23.
// A failed decode means "unknown" rather than guessing and showing a potentially false warning.
static inline bool fw_decode(uint32_t sdk, int *major, int *minor)
{
    uint32_t hi = (sdk >> 24) & 0xFFu, lo = (sdk >> 16) & 0xFFu;
    if (sdk == 0) return false;
    if ((hi >> 4) > 9 || (hi & 0xF) > 9 || (lo >> 4) > 9 || (lo & 0xF) > 9) return false;
    *major = (int)((hi >> 4) * 10 + (hi & 0xF));
    *minor = (int)((lo >> 4) * 10 + (lo & 0xF));
    return true;
}

// Exact lookups, not ranges. Values are major*100 + minor.
// Keep this list in sync with the payload's supported firmware list (documented in its own repository).
static inline FwSupport fw_classify(int major, int minor)
{
    static const int kSupported[] = {
        505, 507, 671, 672, 700, 702, 750, 751, 755, 800, 803, 850, 852,
        900, 903, 904, 950, 951, 960, 1000, 1001, 1050, 1070, 1071,
        1100, 1102, 1150, 1152, 1200, 1202, 1250, 1252,
        1300, 1302, 1304, 1350, 1352, 1400, 1402
    };
    int v = major * 100 + minor;
    for (unsigned i = 0; i < sizeof(kSupported) / sizeof(kSupported[0]); i++)
        if (kSupported[i] == v) return FW_SUPPORTED;
    return FW_NOT_LISTED;
}

// Only firmware absent from the payload's support list gets a notice.
static inline bool fw_notice(FwSupport s, int major, int minor, char *title, size_t tn, char *body, size_t bn)
{
    if (tn) title[0] = '\0';
    if (bn) body[0] = '\0';
    if (s == FW_NOT_LISTED) {
        snprintf(title, tn, "Firmware %d.%02d isn't supported by the shell feed.", major, minor);
        snprintf(body, bn, "It isn't in the payload. Game lighting doesn't use the shell feed.");
        return true;
    }
    return false;
}

#endif // FW_SUPPORT_H
