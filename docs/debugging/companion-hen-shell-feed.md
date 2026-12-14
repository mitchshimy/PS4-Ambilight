# HEN-aware companion Help and Shell Feed

GoldHEN and NexHEN retain their PRX + BIN installation and launch paths. GoldHEN Help instructs users to enable GoldHEN > Server Settings > Payload Server only if the app reports the server unavailable. NexHEN retains its BinLoader approval flow.

ps4HEN uses manual payload delivery: enable Shell feed in Set up, complete any pending Home installation, then send ps4-ambilight.bin externally. Only ps4_shell_feed.prx is managed; missing or outdated BIN files are ignored, no payload directory is created, and no autoload registration or automatic send is attempted. The existing lease and heartbeat detect a manually launched instance and coordinate strip ownership. Home retains Test strip when installation is complete. Autoload is marked unavailable in Set up.

The existing Setup-to-Home repair navigation is retained. This note describes the original implementation; see the current release guide for recorded console results. Host installation-plan tests cover all three BIN states in manual mode.
