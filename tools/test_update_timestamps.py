#!/usr/bin/env python3
"""Exercise the production timestamp migration with host filesystem calls."""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'common/update_notice.c').read_text()
code=s[s.index('static long long read_stamp'):s.index('static void stamp')]
with tempfile.TemporaryDirectory() as d:
    p=Path(d)
    (p/'test.c').write_text('''#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#define sceKernelOpen open
#define sceKernelRead read
#define sceKernelClose close
#define sceKernelRename rename
#define sceKernelUnlink unlink
'''+code+'''
static void put(const char *p,const char *s){FILE *f=fopen(p,"w");assert(f);fputs(s,f);fclose(f);}
int main(void){
 put("old","100\\n"); migrate_stamp("old","new"); assert(read_stamp("new")==100 && access("old",F_OK));
 put("old","50\\n"); migrate_stamp("old","new"); assert(read_stamp("new")==100 && access("old",F_OK));
 put("old","200\\n"); migrate_stamp("old","new"); assert(read_stamp("new")==200 && access("old",F_OK));
 put("old","200\\n"); migrate_stamp("old","new"); assert(read_stamp("new")==200 && access("old",F_OK));
 put("old","invalid"); migrate_stamp("old","new"); assert(read_stamp("new")==200 && !access("old",F_OK));
 put("old","300\\n"); migrate_stamp("old","missing/new"); assert(read_stamp("old")==300);
 unlink("old"); assert(link("new","old")==0); migrate_stamp("old","new"); assert(read_stamp("new")==200 && access("old",F_OK));
 char b[32]; snprintf(b,sizeof(b),"%lld\\n",(long long)time(NULL)); put("new",b); assert(!due("new",3600)&&!due("new",86400));
 puts("timestamp migration and cooldown: PASS");
}
''')
    subprocess.run(['cc',str(p/'test.c'),'-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],cwd=p,check=True)
