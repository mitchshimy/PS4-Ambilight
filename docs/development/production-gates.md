# v4.0.3 / companion v1.03 release gates

Public versions are fixed at 4.0.3 for both PRXs and 1.03 for the companion. Strict runtime version locking is not required. See [console validation](../release-notes/multi-hen-v4.0.3.md#validation) for passed tests and remaining coverage. CI builds final release assets on push/tag; verify the toolchain configuration, workflow success, package metadata, individual checksums and published update endpoints before announcing the release. The inherited loader is checksum-verified, not rebuilt. See [CI setup](ci-and-releases.md).
