# Update notification validation

Local HTTP hardware testing confirmed game and Shell Feed module discovery, version retrieval and notifications. The game worker reads `/data/ps4-ambilight/installed-app.version`; app startup publishes its compiled version atomically. Missing or invalid versions suppress app notifications only. App-only and combined notifications and game capture passed hardware tests with a manually supplied version file. Automatic publication and refresh after app installation remain pending hardware tests. The file may be stale until the app is launched after installation or update.

Production limits restored: independent game and shell successful-check timestamps (24 hours), attempt timestamps (1 hour), game startup delay 5 seconds, shell startup delay 15 seconds and hourly checks. Diagnostic log writes are disabled. Production GitHub HTTPS and restored limits require hardware verification; plain HTTP is supported for developer URLs only. No certificate verification bypass was added.

Cooldowns accept stale calendar dates without a minimum Unix timestamp. Missing or invalid stamps and clock rollback permit a fresh check. A stopped or unavailable clock cannot reliably enforce elapsed-time limits across restarts.
