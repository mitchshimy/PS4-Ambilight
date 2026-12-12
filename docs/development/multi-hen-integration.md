# Multi-HEN integration

The independent cross-HEN source is in `nexhen-port/`; legacy GoldHEN source remains in `plugin/` and `shell-feed/` for regression comparison. Release CI uses the archived console-tested independent PRXs, and separately builds independent sources. The companion embeds the same game PRX with its pinned SHA-256. Debug artifacts remain legacy GoldHEN builds. Do not load both game plugins.

NexHEN can activate BinLoader from the app; GoldHEN requires manual activation with a native notification. ps4HEN has no supported BinLoader path. See the archived validation notes for prior hardware results, not validation of this integration candidate.

Build independent sources with `make -C nexhen-port` and `make -C nexhen-port/shell-feed`; set OO_PS4_TOOLCHAIN first. Build app with `bash companion-app/build-linux.sh`. Final console regression is required before publishing.
