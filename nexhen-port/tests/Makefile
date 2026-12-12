CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror

ROOT := ..
COMMON := $(ROOT)/common
HDE := $(ROOT)/third_party/minhook-hde64

.PHONY: all test clean
all: test

test: test_plugin_common test_hde64 test_relocator test_hook_plan test_hook
	./test_plugin_common
	./test_hde64
	./test_relocator
	./test_hook_plan
	./test_hook

test_plugin_common: test_plugin_common.c $(COMMON)/plugin_common.c $(COMMON)/plugin_common.h $(COMMON)/git_ver.h
	$(CC) $(CFLAGS) -I$(COMMON) test_plugin_common.c $(COMMON)/plugin_common.c -o $@

test_hde64: test_hde64.c $(HDE)/hde64.c $(HDE)/hde64.h $(HDE)/table64.h $(HDE)/pstdint.h
	$(CC) $(CFLAGS) -D__x86_64__ -I$(HDE) test_hde64.c $(HDE)/hde64.c -o $@

test_relocator: test_relocator.c $(ROOT)/plugin/source/ambient_relocator.c $(ROOT)/plugin/include/ambient_relocator.h $(HDE)/hde64.c $(HDE)/hde64.h $(HDE)/table64.h $(HDE)/pstdint.h
	$(CC) $(CFLAGS) -D_GNU_SOURCE -D__x86_64__ -I$(HDE) -I$(ROOT)/plugin/include test_relocator.c $(ROOT)/plugin/source/ambient_relocator.c $(HDE)/hde64.c -o $@

clean:
	rm -f test_plugin_common test_hde64 test_relocator test_hook_plan test_hook

test_hook_plan: test_hook_plan.c $(ROOT)/plugin/source/ambient_hook_plan.c $(ROOT)/plugin/include/ambient_hook_plan.h $(ROOT)/plugin/source/ambient_relocator.c $(HDE)/hde64.c
	$(CC) $(CFLAGS) -I$(HDE) -I$(ROOT)/plugin/include test_hook_plan.c $(ROOT)/plugin/source/ambient_hook_plan.c $(ROOT)/plugin/source/ambient_relocator.c $(HDE)/hde64.c -o $@

test_hook: test_hook.c $(ROOT)/plugin/source/ambient_hook.c $(ROOT)/plugin/source/ambient_hook_plan.c $(ROOT)/plugin/source/ambient_relocator.c $(HDE)/hde64.c
	$(CC) $(CFLAGS) -I$(HDE) -I$(ROOT)/plugin/include $^ -o $@
