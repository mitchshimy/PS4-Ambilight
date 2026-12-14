#!/usr/bin/env bash
set -euo pipefail
if ldconfig -p | grep -F libssl.so.1.1 >/dev/null; then
  exit 0
fi
# Fetch the legacy runtime from Ubuntu's signed Focal security archive,
# without adding Focal packages to the runner's normal apt configuration.
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
chmod 755 "$work"
mkdir -p "$work/lists/partial" "$work/empty"
printf '%s\n' 'deb [arch=amd64 signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] https://security.ubuntu.com/ubuntu focal-security main' > "$work/sources.list"
opts=(-o "Dir::Etc::sourcelist=$work/sources.list" -o "Dir::Etc::sourceparts=$work/empty" -o "Dir::State::lists=$work/lists")
sudo apt-get "${opts[@]}" update
(cd "$work" && apt-get "${opts[@]}" download libssl1.1:amd64)
dpkg-deb -x "$work"/libssl1.1_*.deb "$RUNNER_TEMP/openssl11"
test -f "$RUNNER_TEMP/openssl11/usr/lib/x86_64-linux-gnu/libssl.so.1.1"
echo "LD_LIBRARY_PATH=$RUNNER_TEMP/openssl11/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" >> "$GITHUB_ENV"
