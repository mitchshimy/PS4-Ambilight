#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
game=$(sed -n 's/^#define AMBIENT_VERSION_STRING "\([0-9.]*\)".*/\1/p' plugin/include/ambient_internal.h)
shell=$(sed -n 's/^#define SHELL_VERSION "\([0-9.]*\)".*/\1/p' common/shell_version.h)
app=$(sed -n 's/^#define APP_VERSION "\([0-9.]*\)".*/\1/p' companion-app/include/app_version.h)
[[ "$game" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
[[ "$game" = "$shell" ]]
[[ "$app" =~ ^[0-9]\.[0-9]{2}$ ]]
printf 'Game/Shell: %s; app: %s\n' "$game" "$app"
