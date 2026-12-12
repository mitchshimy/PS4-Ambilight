#ifndef PLUGIN_VERSION_MARKER_H
#define PLUGIN_VERSION_MARKER_H
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
/* Preserve the old major/minor marker format on disk; use a separate patch-aware marker. */
static inline bool plugin_version_parse(const char *s, uint32_t *v) {
    unsigned a,b,c; int n=0;
    if (!s || sscanf(s,"%u.%u.%u%n",&a,&b,&c,&n)!=3 || a>255 || b>255 || c>255) return false;
    if (s[n]=='\n') n++;
    if (s[n]) return false;
    *v=(a<<16)|(b<<8)|c; return true;
}
#endif
