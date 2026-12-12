# Independent PS4 PRX startup

`crtprx.c` emits Orbis module metadata and forwards `_init` and `_fini` to the game plugin's `module_start` and `module_stop`. The root Makefile compiles it directly. Shell Feed has its own entry implementation in `shell-feed/source/shell_entry.c`.

The metadata follows the public OpenOrbis PRX startup convention also used by the GoldHEN SDK. No GoldHEN runtime or hook symbols are required. Compilation is validated separately from console loading and lifecycle regression tests.
