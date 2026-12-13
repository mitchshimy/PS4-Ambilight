#include "shell_internal.h"
#include "hook_trace.h"
#if !__FINAL__
static struct { const char *stage; long a,b,c; } events[64];
static unsigned count;
void hook_trace(const char *stage,long a,long b,long c) { if(g_shReportOn && count<64) { events[count].stage=stage; events[count].a=a; events[count].b=b; events[count].c=c; ++count; } }
void hook_trace_flush(void) { for(unsigned i=0;i<count;i++) shell_diag("HOOK_TRACE %s a=%ld b=%ld c=%ld",events[i].stage,events[i].a,events[i].b,events[i].c); count=0; }
#else
void hook_trace(const char *stage,long a,long b,long c) { (void)stage; (void)a; (void)b; (void)c; }
void hook_trace_flush(void) {}
#endif
