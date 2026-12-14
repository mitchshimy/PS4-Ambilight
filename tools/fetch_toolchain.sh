#!/usr/bin/env bash
set -euo pipefail
# Use the same upstream release archive as the original CI workflow.
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
curl --retry 3 -fsSL https://github.com/illusion0001/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz -o "$tmp"
tar xzf "$tmp"
test -f OpenOrbis/PS4Toolchain/link.x
test -f OpenOrbis/PS4Toolchain/bin/linux/create-fself
