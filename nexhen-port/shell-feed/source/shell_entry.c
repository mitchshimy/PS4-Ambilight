/*
 * Minimal Orbis PRX startup object for the isolated NexHEN build.
 *
 * This file deliberately contains only the PRX module metadata and the
 * module_start/module_stop entry forwarding required by the linker. It does
 * not include or call GoldHEN runtime or hook code.
 */
#include <stddef.h>
extern void shell_diag(const char *, ...);

extern int module_start(size_t args, const void *argp);
extern int module_stop(size_t args, const void *argp);

/* Orbis PRX process metadata consumed by the system module loader. */
__asm__(
    ".intel_syntax noprefix\n"
    ".align 8\n"
    ".section \".data.sce_module_param\"\n"
    "_sceProcessParam:\n"
    ".quad 0x18\n"
    ".quad 0x13C13F4BF\n"
    ".quad 0x4508101\n"
    ".att_syntax prefix\n"
);

/* Minimal libc PRX globals expected by the OpenOrbis startup convention. */
__asm__(
    ".intel_syntax noprefix\n"
    ".align 8\n"
    ".data\n"
    "__dso_handle:\n"
    ".quad 0\n"
    "_sceLibc:\n"
    ".quad 0\n"
    ".att_syntax prefix\n"
);

int _init(size_t args, const void *argp)
{
    shell_diag("CRT_ENTER");
    int rc = module_start(args, argp);
    shell_diag("CRT_RETURN rc=%d", rc);
    return rc;
}

int _fini(size_t args, const void *argp)
{
    return module_stop(args, argp);
}
