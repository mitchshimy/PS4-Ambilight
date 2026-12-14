// update_source.h -- cleans up the [dev] update_base_url value (see main.c, dev_update_base_url).
// Header-only and free of console calls so tests/test_shell_settings.c can check it on a PC.
#ifndef UPDATE_SOURCE_H
#define UPDATE_SOURCE_H

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// " http://192.168.2.117:8000/ \r" -> "http://192.168.2.117:8000".
// More: docs/code-comments.md (companion-app/include/update_source.h:10)
static inline bool update_source_normalize(const char *raw, char *out, size_t outSize)
{
    if (outSize == 0) return false;
    out[0] = '\0';
    if (!raw) return false;
    while (*raw == ' ' || *raw == '\t') raw++;
    size_t n = strlen(raw);
    while (n > 0 && (raw[n - 1] == ' ' || raw[n - 1] == '\t' || raw[n - 1] == '\r' || raw[n - 1] == '\n' || raw[n - 1] == '/')) n--;
    if (n == 0 || n >= outSize) return false;
    bool http  = n > 7 && strncmp(raw, "http://", 7) == 0;
    bool https = n > 8 && strncmp(raw, "https://", 8) == 0;
    if (!http && !https) return false;
    memcpy(out, raw, n);
    out[n] = '\0';
    return true;
}

// Return 1 for a GitHub tag URL, 0 for a direct server, -1 for an invalid tag URL.
static inline int update_source_tag_api(const char *base, char *out, size_t cap)
{
    const char prefix[] = "https://github.com/mitchshimy/PS4-Ambilight/releases/download/";
    if (strncmp(base, prefix, sizeof(prefix)-1)) return 0;
    const unsigned char *tag = (const unsigned char *)base + sizeof(prefix)-1;
    if (!*tag) return -1;
    int n = snprintf(out, cap, "https://api.github.com/repos/mitchshimy/PS4-Ambilight/releases/tags/");
    if (n < 0 || (size_t)n >= cap) return -1;
    size_t pos = (size_t)n;
    const char hex[] = "0123456789ABCDEF";
    for (; *tag; ++tag) {
        unsigned char c = *tag;
        bool plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                     (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
        // Reject query/fragment and already encoded input rather than silently changing its meaning.
        if (c == '?' || c == '#' || c == '%') return -1;
        if (pos + (plain ? 1 : 3) >= cap) return -1;
        if (plain) out[pos++] = (char)c;
        else { out[pos++] = '%'; out[pos++] = hex[c >> 4]; out[pos++] = hex[c & 15]; }
    }
    out[pos] = 0;
    return 1;
}

#endif // UPDATE_SOURCE_H
