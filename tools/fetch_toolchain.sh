#!/usr/bin/env bash
set -euo pipefail
: "${TOOLCHAIN_URL:?Set immutable OpenOrbis release URL}"
: "${TOOLCHAIN_SHA256:?Set verified SHA-256 of release tarball}"
[[ "$TOOLCHAIN_SHA256" =~ ^[a-fA-F0-9]{64}$ ]]
[[ "$TOOLCHAIN_URL" != */latest/* ]]
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
curl -fsSL "$TOOLCHAIN_URL" -o "$tmp"
printf '%s  %s\n' "$TOOLCHAIN_SHA256" "$tmp" | sha256sum -c -
tar xzf "$tmp"
