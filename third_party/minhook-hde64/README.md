# MinHook HDE64 decoder (vendored subset)

Source archive supplied for this project:
`minhook-8af6b4acae5a9388fd742b56fa79ece89d96f823.zip`

Upstream project: https://github.com/TsudaKageyu/minhook

Vendored upstream files:
- `hde64.c`
- `hde64.h`
- `table64.h`
- `LICENSE.txt`

`pstdint.h` is a project-local portability shim that includes `<stdint.h>` in
place of the upstream Windows-only integer typedef header. The decoder source
and opcode table are otherwise preserved.

Only the HDE64 instruction decoder is used. MinHook's Windows hook-management
runtime is not included in this PS4 plugin.

The decoder tests are host-side unit tests. They do not prove that an instruction
can be relocated safely or that a PS4 detour can be installed/uninstalled.

Local portability hardening: unaligned integer loads in the decoder were replaced
with `memcpy` reads. The decoder may inspect instruction streams at arbitrary byte
alignment; direct typed pointer dereferences are undefined behavior in C even on
x86-64 hardware that supports unaligned accesses.
