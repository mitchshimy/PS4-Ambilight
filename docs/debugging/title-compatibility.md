# Title compatibility notes

What has actually been seen on specific titles. This is not a compatibility list,
just the titles that taught something. Anything not here hasn't been captured, so
"works" means "nobody has reported a problem", not "verified".

| Title | What was seen | Where to read more |
|---|---|---|
| Assassin's Creed III Remastered (CUSA11711) | SDR `0x80000000`, 3-slot swap chain, about 30 fps. Static menu flickered until v3.3. A letterboxed cutscene still flickers (open). | [framebuffer-flicker](framebuffer-flicker.md) |
| God of War Ragnarok | Dark loading screens flashed the strip until v3.3. The game resubmits the same buffer index for seconds while still writing to it. At lag 2 the first pass after game boot could read a half-drawn slot and flash, one launch in seven; fixed in v3.7 by waiting for the lag history. | [framebuffer-flicker](framebuffer-flicker.md#second-title-god-of-war-ragnarok-load-screens), [sample-lag-and-boot-flash](sample-lag-and-boot-flash.md) |
| Red Dead Redemption | About 58 fps, registers `0x80002200`. Flickered and flashed unrelated colors with the console's HDR setting on or off, the same both ways. The HDR vote stayed on SDR for the whole capture (alpha byte `0xff` on every check, no mode change), so the format detection was ruled out. One flip of lag (v3.3) was not enough, the buffer was still being written; lag 2 fixed it in v3.7. | [sample-lag-and-boot-flash](sample-lag-and-boot-flash.md) |
| Mortal Kombat 11 (CUSA11395) | Registers `0x88740000` (HDR10 PQ), 3-slot swap chain. Crashed the game with the plugin loaded (SIGSEGV in the sampler): its display buffers are mapped GPU-only (protection `0x30`, write-combined), so a CPU read faults. Since v3.9 the plugin asks the kernel first and adds CPU read to the mapping with `sceKernelMprotect`; the strip works and colors were confirmed by eye. Only title seen with GPU-only buffers so far. | [gpu-only-buffers](gpu-only-buffers.md) |
| Lapy's PS4 Player (LAPY20002) | SDR `0x80000000`, 2-slot swap chain, a 30 fps test video on a 60 Hz output. At lag 2 the sampler caught a flat grey-white (203,203,203) in a slot being rewritten, about one pass in ten, and a few zones at a time flashed white or blue in the menu and before playback. Fixed in v4.0 by listing it in `lag_titles.h` so it reads one flip back; RDR1 and GOWR are unchanged. | [sample-lag-and-boot-flash](sample-lag-and-boot-flash.md#a-title-that-needs-lag-1-lapys-ps4-player) |
| Shadow of the Tomb Raider | Never lit the strip, in SDR (`0x80000000`) or HDR (`0x88740000`), until v3.1. It calls the `ForWorkload` flip entry point directly. Two swap-chain slots. | [videoout-hooks](videoout-hooks.md) |
| HITMAN 3 | Reports `0x80002200`. That ID is A8B8G8R8 with HDR off and PQ data with HDR on, and it never re-registers. The smoothness detector took 43 to 53 s from boot to decide. Since v3.6 the alpha byte decides on the first frame with data (4.4 to 4.8 s in captures, the game's own loading time). Fades to and from black in SDR write partial alpha bytes, which the vote holds on. HDR changes only apply after a restart. | [hdr2200-alpha-detection](hdr2200-alpha-detection.md), [hdr-pixel-format](hdr-pixel-format.md) |
| Red Dead Redemption 2 | Same `0x80002200` behavior as HITMAN 3, HDR on or off, no re-registration. Decided on the first frame with data since v3.6 (1.95 s with HDR on, 0.34 s off). HDR on is very dark, nearly every word has a top byte of `0xc0` to `0xc4`. An HDR change only applies after a restart. | [hdr2200-alpha-detection](hdr2200-alpha-detection.md) |
| YouTube (the PS4 app) | With HDR on it registers `0x88740000`, but the buffer holds 8-bit ARGB while SDR video or its own UI is showing and real PQ for HDR video, with no re-registration between. Wrong colors on SDR content until v3.5. | [youtube-hdr-8bit](youtube-hdr-8bit.md) |
| Netflix (CUSA00127) | 4.0.0 worked; 4.0.2 crashed; original 4.0.3 rejected executable library mappings with commitment bit clear. Fixed in the 4.0.3 compatibility build; base PS4 capture passed on NexHEN, GoldHEN and ps4HEN. PS4 Pro pending. | [netflix-hook-memory-validation](netflix-hook-memory-validation.md) |
| PS4 Ambilight companion app (`SHMY00091`) | Not a game, but GoldHEN loads the plugin into it too. The plugin skips it since v3.2. | [architecture](../architecture.md) |

## Homebrew and HEN-specific loading

Lapy captures through the game plugin on GoldHEN and ps4HEN, but NexHEN does not show plugin startup for its custom title ID. Itemzflow and other compatible homebrew can stream their own colors through Shell Feed instead; Lapy cannot use that fallback in the tested setup. See [NexHEN homebrew plugin loading](nexhen-homebrew-plugin-loading.md) for evidence and the open loader issue.

## Patterns worth knowing

- **A title in PS4 Pro mode has no `libSceGnmDriver`.** It uses `libSceGnmDriverForNeoMode`, so a plugin that only
  looks for the first stops before hooking it. Titles that run in base mode on a Pro, and every title on a base PS4, load
  the normal driver. See [neo-mode-gnm-driver](neo-mode-gnm-driver.md).
- **A title in PS4 Pro mode can load the normal driver too.** Tekken 7 did, at a handle far from `libSceVideoOut`, registered
  buffers and never flipped. Which Gnm driver a title flips with is not something a by-name load can tell; the module list
  before the plugin loads anything can.
- **Menus and static loading screens throttle or stop flipping.** Don't build a
  timeout on flip gaps. The v2.7.3 guard did and made idle screens flicker, see
  [black-screen-shows-color](black-screen-shows-color.md).
- **Some titles re-submit the same buffer index** for a long stretch while still
  drawing into it (GOWR loads). The lagged-slot read in
  [buffer-selection](buffer-selection.md) exists because of this, and it is also the
  reason a title that resubmits without alternating is listed there as untested.
- **How many flips of lag is enough depends on the frame rate and the GPU load.** One
  was enough at 30 fps and not for RDR1 at about 58. If a title flickers and the
  analyzer's pipeline read matches a lag it shouldn't, check the build's
  `AMBIENT_SAMPLE_LAG` before blaming the title.
- **The right lag is not a function of the swap chain's size.** RDR1 needs the slot two flips back, and the
  player, with two slots, needs one flip back. A title that flashes in a few zones while the probe zones stay
  steady can be listed in `lag_titles.h`, see
  [sample-lag-and-boot-flash](sample-lag-and-boot-flash.md#a-title-that-needs-lag-1-lapys-ps4-player).
- **A title can skip the flip wrapper.** If the flip count stays at 0 while
  registration looks normal, check for an unhooked flip entry point.
- **Format IDs can be ambiguous.** Most titles re-register with a new ID when HDR
  turns on. HITMAN 3 doesn't.
- **A registered format can be wrong about the content.** YouTube with HDR on keeps
  `0x88740000` while it draws 8-bit ARGB for SDR video. If the raw words in a capture
  look like plain `0xffRRGGBB` under a PQ format, check the alpha byte before
  suspecting the decode.
- **A recognized format doesn't mean the CPU can read the buffer.** MK11 registers the
  same `0x88740000` as titles that work, and its buffers are GPU-only. If a title crashes
  in `ambient_sample_thread` with a page fault, or the strip stays dark with the format
  recognized and flips counting, check the guard packets before the decode, see
  [gpu-only-buffers](gpu-only-buffers.md).
- **A black loading screen gives the HDR detector nothing to work with.** It just
  waits.

## Adding a title

When a new title misbehaves, the order that has worked so far:

1. Did the register hook fire, and was the format recognized? If not, it's a
   [pixel format](hdr-pixel-format.md) problem.
2. Was the buffer readable? Debug builds send `GRDC` and `RMAP`; rejects climbing means
   the CPU can't read it, see [gpu-only-buffers](gpu-only-buffers.md#if-another-title-has-a-dark-strip-or-crashes).
3. Is the flip counter moving and is `g_currentDisplayBufferIndex` off its sentinel?
   If not, see [videoout-hooks](videoout-hooks.md#if-another-title-never-lights-up).
4. Is the output steady when it should be? Capture it with `flicker_capture.py`, see
   the [methodology](framebuffer-flicker.md#methodology).
5. Note what you found here, with the title id and format, even if the answer is
   "nothing wrong".

Without a debug build, turn on the [report file](report-file.md) and attach it instead
(one ini line), through the "Game report" issue form. Its `stage`, `format`, guard and remap lines answer steps 1 to 3
well enough to tell which one to chase. Rows here are added by hand from those reports.

Things still worth checking on a new title, from the "not verified" list in
[buffer-selection](buffer-selection.md#not-verified): single-buffer and 2-slot swap
chains, blank (-1) flips, and fast-moving content.
