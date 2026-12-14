#ifndef AMBIENT_VIRTUAL_QUERY_ABI_H
#define AMBIENT_VIRTUAL_QUERY_ABI_H
#include <orbis/libkernel.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
/* Decode the tested PS4 ABI without depending on SDK member names. */
typedef struct {
 void *start, *end;
 int64_t offset;
 int32_t protection, memory_type;
 uint32_t flags;
 char name[32];
} AmbientVirtualQuery;
_Static_assert(sizeof(AmbientVirtualQuery)==72,"virtual query ABI");
_Static_assert(sizeof(OrbisKernelVirtualQueryInfo)==72,"SDK virtual query ABI");
_Static_assert(offsetof(AmbientVirtualQuery,protection)==24,"protection offset");
_Static_assert(offsetof(AmbientVirtualQuery,flags)==32,"flags offset");
_Static_assert(offsetof(AmbientVirtualQuery,name)==36,"name offset");
static inline int ambient_virtual_query(const void *p, AmbientVirtualQuery *q) {
 OrbisKernelVirtualQueryInfo raw;
 memset(&raw,0,sizeof(raw));
 int rc=sceKernelVirtualQuery(p,0,&raw,sizeof(raw));
 if(!rc) memcpy(q,&raw,sizeof(*q));
 return rc;
}
#endif
