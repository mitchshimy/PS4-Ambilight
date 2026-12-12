#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
run() { local name=$1; shift; cc -I"$out" -Isource -I. -Iinclude -I../plugin/include -Itests/stubs "tests/$name.c" "$@" -lm -o "$out/$name"; "$out/$name"; }
for t in test_app_version test_github_release_json test_goldhen_config test_payload_ini test_nex_payload_autoload test_claim_file test_install_plan; do run "$t"; done
run test_sha256 source/sha256.c
run test_layout source/layout.c
run test_pipeline source/color_pipeline.c
run hen_handoff_test source/pad_input.c
for t in test_action_buttons test_display_units test_presets test_settings test_shell_settings; do run "$t" source/settings.c source/presets.c source/config.c tests/test_sce_stubs.c; done
run test_ime source/ime.c source/settings.c source/presets.c source/config.c tests/test_sce_stubs.c

run test_frame_prof source/frame_prof.c
run test_scroll_ease
run test_app_update
run test_app_download source/sha256.c
# Synthetic checksum fixture; never writes the production generated header.
printf '#define BUNDLED_PLUGIN_SHA256 "%064d"\n' 1 > "$out/bundled_plugin_hash.h"
cc -I"$out" -Isource -Iinclude -I../plugin/include -Itests/stubs tests/test_app_update_check.c source/sha256.c -lm -o "$out/test_app_update_check"
for n in {1..9}; do "$out/test_app_update_check" "$n"; done
sh tools/ui_scroll_check.sh
