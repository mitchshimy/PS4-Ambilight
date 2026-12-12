#include "ambient_hook.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef struct {int fail, held, allocations;} Mock;
static int enter(void *c,void *p,size_t n){Mock*m=c;(void)p;(void)n;if(m->fail==1)return -1;assert(!m->held);m->held=1;return 0;}
static void leave(void*c){Mock*m=c;assert(m->held);m->held=0;}
static int alloc(void*c,size_t n,void**p){Mock*m=c;if(m->fail==2)return -1;*p=malloc(n);if(!*p)return -1;m->allocations++;return 0;}
static int seal(void*c,void*p,size_t n){Mock*m=c;(void)p;(void)n;return m->fail==3?-1:0;}
static int release(void*c,void*p,size_t n){Mock*m=c;(void)n;if(m->fail==5)return -1;free(p);m->allocations--;return 0;}
static int replace(void*c,void*p,const void*old,const void*new,size_t n){Mock*m=c;assert(m->held);if(m->fail==4||memcmp(p,old,n))return -1;memcpy(p,new,n);return 0;}
int main(void){Mock m={0};AmbientHookOps o={&m,enter,leave,alloc,seal,release,replace};AmbientHook h={0};unsigned char target[32], original[32], replacement[1];memset(target,0x90,sizeof target);memcpy(original,target,sizeof target);
 for(int i=1;i<=4;i++){m.fail=i;assert(ambient_hook_install(&h,&o,target,sizeof target,replacement));assert(!h.installed&&!h.trampoline&&!m.held&&!m.allocations);assert(!memcmp(target,original,sizeof target));}
 m.fail=0;assert(!ambient_hook_install(&h,&o,target,sizeof target,replacement));assert(h.installed&&m.allocations==1&&target[0]==0xff);assert(ambient_hook_install(&h,&o,target,sizeof target,replacement));
 m.fail=4;assert(ambient_hook_remove(&h,&o));assert(h.installed&&m.allocations==1);m.fail=5;assert(ambient_hook_remove(&h,&o));assert(!h.installed&&h.trampoline&&m.allocations==1&&!memcmp(target,original,sizeof target));m.fail=0;assert(!ambient_hook_remove(&h,&o));assert(!h.trampoline&&!m.allocations&&!m.held);puts("hook lifecycle tests passed");}
