# Payload checksums

`ps4-ambilight.bin` is the standalone payload shipped by this repository. It starts
`ps4_shell_feed.prx` inside `GnmCompositor`. The loader implementation and build source live in the
separate research repository; this repository ships only the built binary and its checksum.

The payload supports the firmware versions listed in
`../shell-feed/docs/support-matrix.md`.


```
sha256sum -c <<'SUMS'
5442412aa5b6806b758684aef7e3db824509022aac72887a49c987759e8d8f4a  ps4-ambilight.bin
SUMS
```

| File | Size (bytes) | sha256 | Note |
|---|---|---|---|
| `ps4-ambilight.bin` | 75,576 | `5442412aa5b6806b758684aef7e3db824509022aac72887a49c987759e8d8f4a` | Standalone payload. Firmware support list: `shell-feed/docs/support-matrix.md`. Loader source/build remain in the separate research repository. |

After replacing the binary, run `sh tools/update_payload_checksum.sh` from the repo root: it
rewrites the hash and size above from the file (the note is yours to edit), and CI fails if they
disagree. `sh tools/update_payload_checksum.sh --check` only reports.

To rebuild this binary, use the separate loader repository and its build instructions. This main
repository intentionally does not contain the loader implementation source.
