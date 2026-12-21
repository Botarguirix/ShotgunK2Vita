#!/usr/bin/env bash
# Fallback of scripts/check_iteration.sh for Windows PCs without a Linux
# toolchain: MSYS2 UCRT64 gcc, no ASan/UBSan. sg_diagnostics_probe needs
# fork()/wait() and is skipped. The Linux/WSL run remains the reference.
set -euo pipefail
cd "$(dirname "$0")/.."
# Datos de Steam preparados (tools/prepare_steam_data.py) y LuaJIT de PC (_local/host-luajit).
GAME=${GAME:-private/steam-game}
HOSTJIT=${HOSTJIT:-_local/host-luajit}
export PATH=/c/msys64/ucrt64/bin:$PATH
iteration=$(sed -n 's/.*set(SG_BUILD_VERSION "\([0-9][0-9]\.[0-9][0-9]\)").*/\1/p' CMakeLists.txt)
test -n "$iteration"
mkdir -p "reports/iterations/$iteration/checks"
output=$(mktemp -d "reports/iterations/$iteration/checks/mingw-XXXXXX")
printf 'Checks and failure logs: %s\n' "$output"
trap 'printf "FAIL iteration=%s evidence=%s\n" "$iteration" "$output" >&2' ERR
build="build-host/iteration-$iteration-mingw"
cmake -S . -B "$build" -G Ninja -DSG_HOST_PROBE=ON -DSG_HOST_LUAJIT_ROOT="$(pwd -W)/$HOSTJIT" -DSG_STEAM_SGR_EXPERIMENTAL=ON -DSG_LUAJIT_EXPERIMENTAL=OFF -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=gcc \
  "-DCMAKE_C_FLAGS=-O1 -include $(pwd -W)/tests/host_compat_mingw.h" > "$output/configure.log" 2>&1
cmake --build "$build" --target sg_inputs_probe sg_input_cache_probe sg_triangles_probe sg_aim_probe sg_combat_probe sg_touch_guard_probe sg_controller_movement_probe sg_shadow_budget_probe sg_draw_metrics_probe sg_palette_budget_probe sg_achievements_probe sg_text_accents_probe sg_local_ui_probe sg_options_probe sg_present_probe sg_text_probe sg_pad_repeat_probe sg_fast_paths_probe sg_replay_probe sg_iteration_probe sg_gameover_probe sg_audio_probe sg_mod_zip_probe > "$output/build.log" 2>&1
failed=0
run(){ local name=$1;shift;if "$@" > "$output/$name.log" 2>&1; then printf 'ok %s\n' "$name" | tee -a "$output/summary.txt"; else failed=$((failed+1)); printf 'FAIL %s\n' "$name" | tee -a "$output/summary.txt"; fi; }
run iteration "$build/sg_iteration_probe" "$GAME"
mkdir -p "$output/gameover-fixture";cp -a "$GAME"/. "$output/gameover-fixture/"
run gameover "$build/sg_gameover_probe" "$output/gameover-fixture"
gcc -O1 -I src tests/test_frame_copy.c -o "$build/sg_copy_probe.exe"
run copy "$build/sg_copy_probe.exe"
run inputs "$build/sg_inputs_probe" "$GAME"
run input-cache "$build/sg_input_cache_probe" "$GAME" "$output/input-cache-fixture"
run triangles "$build/sg_triangles_probe" "$GAME"
run aim "$build/sg_aim_probe" "$GAME" "$output/aim.ppm"
run touch-guard "$build/sg_touch_guard_probe" "$GAME"
run draw-metrics "$build/sg_draw_metrics_probe" "$GAME"
run palette-budget "$build/sg_palette_budget_probe" "$GAME"
run controller-movement "$build/sg_controller_movement_probe" "$GAME"
run shadow-budget "$build/sg_shadow_budget_probe" "$GAME"
run combat "$build/sg_combat_probe" "$GAME"
mkdir -p "$output/achievement-fixture";cp -a "$GAME"/. "$output/achievement-fixture/"
run achievements "$build/sg_achievements_probe" "$output/achievement-fixture"
run local-ui "$build/sg_local_ui_probe" "$output/achievement-fixture" "$output/local-ui.ppm"
run options "$build/sg_options_probe" "$GAME" "$output/options-fixture"
run present "$build/sg_present_probe" "$GAME"
run text "$build/sg_text_probe" "$GAME"
run pad "$build/sg_pad_repeat_probe" "$GAME" "$output/pad-fixture"
run fast-paths "$build/sg_fast_paths_probe" "$GAME"
run audio "$build/sg_audio_probe" "$GAME" "$output/audio.wav" ogg
printf "skipped no-hdtext: option does not exist in this tree\n" >> "$output/summary.txt"
mkdir -p "$output/replay-fixture";cp -a "$GAME"/. "$output/replay-fixture/";rm -rf "$build/replay-test"
run replay "$build/sg_replay_probe" "$output/replay-fixture"
# Draw skipping must not change game state: same hashes with and without skipped _draw calls.
mkdir -p "$output/skip-ref-fixture";cp -a "$GAME"/. "$output/skip-ref-fixture/";rm -rf "$build/replay-test"
SG_SKIP_MASK=3 run skip-ref "$build/sg_replay_probe" "$output/skip-ref-fixture"
mkdir -p "$output/skip-fixture";cp -a "$GAME"/. "$output/skip-fixture/";rm -rf "$build/replay-test"
SG_SKIP_MASK=3 SG_SKIP_DRAW=1 run draw-skip "$build/sg_replay_probe" "$output/skip-fixture"
test "$(grep -o "hash_record=[0-9a-f]*" "$output/skip-ref.log")" = "$(grep -o "hash_record=[0-9a-f]*" "$output/draw-skip.log")" || { failed=$((failed+1)); printf 'FAIL draw-skip-state\n' | tee -a "$output/summary.txt"; }
# Private optimized code.lua (embedded in owner-only builds, never published): the replay must keep the same frame hash.
OPT=${OPT:-private/patches/steam_code_optimized.lua}
if [ -f "$OPT" ]; then
P=$(pwd -W)
cmake -S . -B "$build-patched" -G Ninja -DSG_HOST_PROBE=ON -DSG_HOST_LUAJIT_ROOT="$P/$HOSTJIT" -DSG_STEAM_SGR_EXPERIMENTAL=ON -DSG_LUAJIT_EXPERIMENTAL=OFF -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=gcc \
  "-DCMAKE_C_FLAGS=-O1 -include $P/tests/host_compat_mingw.h" -DSG_PATCH_ORIGINAL="$P/$GAME/code.lua" -DSG_PATCH_OPTIMIZED="$P/$OPT" -DSG_PATCH_TARGET="$P/$GAME/code.lua" > "$output/configure-patched.log" 2>&1
cmake --build "$build-patched" --target sg_replay_probe > "$output/build-patched.log" 2>&1
mkdir -p "$output/replay-patched-fixture";cp -a "$GAME"/. "$output/replay-patched-fixture/";rm -rf "$build-patched/replay-test"
run replay-patched "$build-patched/sg_replay_probe" "$output/replay-patched-fixture"
grep -q "vita_code_patches=[1-9][0-9]*/" "$output/replay-patched.log" || { failed=$((failed+1)); printf 'FAIL replay-patched-no-patches-applied\n' | tee -a "$output/summary.txt"; }
test "$(grep -o "hash_record=[0-9a-f]*" "$output/replay.log")" = "$(grep -o "hash_record=[0-9a-f]*" "$output/replay-patched.log")" || { failed=$((failed+1)); printf 'FAIL replay-patched-hash\n' | tee -a "$output/summary.txt"; }
else printf "skipped replay-patched: no private optimized script\n" >> "$output/summary.txt"; fi
if python tests/test_mod_zip.py "$(pwd -W)/$build/sg_mod_zip_probe.exe" > "$output/mod-zip.log" 2>&1; then printf 'ok mod-zip\n' | tee -a "$output/summary.txt"; else failed=$((failed+1)); printf 'FAIL mod-zip\n' | tee -a "$output/summary.txt"; fi
if python tests/test_text_accents.py "$(pwd -W)/$build/sg_text_accents_probe.exe" "$GAME" > "$output/text-accents.log" 2>&1; then printf 'ok text-accents\n' | tee -a "$output/summary.txt"; else failed=$((failed+1)); printf 'FAIL text-accents\n' | tee -a "$output/summary.txt"; fi
printf 'skipped diagnostics (needs fork/wait; run check_iteration.sh on Linux/WSL)\n' >> "$output/summary.txt"
if [ "$failed" -eq 0 ]; then printf 'PASS iteration=%s host=MinGW-UCRT64 sanitizers=none diagnostics=skipped hardware=pending\n' "$iteration" > "$output/result.txt"; else printf 'FAIL iteration=%s failed=%s\n' "$iteration" "$failed" > "$output/result.txt"; fi
cat "$output/result.txt"
[ "$failed" -eq 0 ]
