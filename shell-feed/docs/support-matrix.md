# shell-feed: support matrix

The shipped standalone payload supports these 39 PS4 firmware versions, 5.05 to 14.02. Each has its own kernel patch routine; any other firmware is rejected before
the kernel is patched.

| Major | Versions |
|---|---|
| 5.xx | 5.05, 5.07 |
| 6.xx | 6.71, 6.72 |
| 7.xx | 7.00, 7.02, 7.50, 7.51, 7.55 |
| 8.xx | 8.00, 8.03, 8.50, 8.52 |
| 9.xx | 9.00, 9.03, 9.04, 9.50, 9.51, 9.60 |
| 10.xx | 10.00, 10.01, 10.50, 10.70, 10.71 |
| 11.xx | 11.00, 11.02, 11.50, 11.52 |
| 12.xx | 12.00, 12.02, 12.50, 12.52 |
| 13.xx | 13.00, 13.02, 13.04, 13.50, 13.52 |
| 14.xx | 14.00, 14.02 |

Per the payload's own documentation, the 13.x and 14.x patches were checked against decrypted kernels,
and its on-hardware validation has been on earlier firmware. The list lives in `common/fw_support.h` (and
its copy in the companion app); update both when the payload is replaced.

The standalone payload and shell feed have been run end-to-end on:

| PS4 firmware | Hardware result |
|---|---|
| 9.00 | User-confirmed, 2026-10-12 |
| 11.02 | Confirmed on a PS4 Pro, 2026-11-04; shell-feed report shows `live`, 3 live sessions and 169,341 frames sent in 6,483 s |
| 12.52 | User-confirmed; PuTTY log records loader start, 229 zones, 30 Hz, 901 sends in 30 seconds and 0 skipped sends |

The list above is the payload's. The loader implementation and build source live in the separate
`ps4-shell-capture-research` repository; this repository ships only the built payload.
