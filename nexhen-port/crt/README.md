# NexHEN PRX startup object

`crtprx.c` is the small PRX startup object for the experimental build. It emits
Orbis module metadata and forwards `_init` / `_fini` to the plugin's
`module_start` / `module_stop` functions.

It is kept inside `nexhen-port/` so the NexHEN target does not need to obtain
`crtprx.o` from `GOLDHEN_SDK`. The metadata values follow the public OpenOrbis
PRX startup convention also used by the GoldHEN SDK's `crt/crtprx.c`; no
GoldHEN hook/runtime symbols are referenced here.

This file is not evidence that the complete PRX currently builds. The hook
backend is still being replaced and the final link must be validated with the
OpenOrbis toolchain.
