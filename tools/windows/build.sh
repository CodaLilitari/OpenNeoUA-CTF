#!/usr/bin/env bash
# Run from the official MSYS2 UCRT64 shell; generated files stay external. MINGW64 works as
# well where its packages are still installed; MSYS2 has been removing them since 2026.
set -euo pipefail
source_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd -P)
lab=${1:?Usage: bash tools/windows/build.sh /absolute/external/build-directory}
lab=$(realpath -m -- "$lab")
case "$lab/" in "$source_root/"*) echo 'Build output must be outside the source tree.' >&2; exit 2;; esac
case "${MSYSTEM:-}" in UCRT64|MINGW64) ;; *) echo 'Use the MSYS2 UCRT64 shell.' >&2; exit 2;; esac
jobs=${JOBS:-2}
case "$jobs" in 1|2) ;; *) echo 'JOBS must be 1 or 2.' >&2; exit 2;; esac
mkdir -p -- "$lab/engine" "$lab/tests" "$lab/logs" "$lab/tmp" "$lab/package"
export TMPDIR="$lab/tmp"
export TEMP=$(cygpath -w "$lab/tmp")
export TMP="$TEMP"

# Name the source revision that the agent interface reports in session.json:
# GITHUB_SHA in CI, else this tree's own git commit (-dirty when tracked files
# differ), else "unknown" (tools/source-revision.sh).
revision=$(bash "$source_root/tools/source-revision.sh" "$source_root")

cmake -S "$source_root/Data/src" -B "$lab/engine" -G Ninja \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld \
  -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG' \
  -DOPENNEOUA_AGENT_FORK=openneoua-ctf -DOPENNEOUA_AGENT_REVISION="$revision" \
  2>&1 | tee "$lab/logs/configure-engine.log"
cmake --build "$lab/engine" --parallel "$jobs" --target OpenNeoUA_Engine OpenNeoUA 2>&1 | tee "$lab/logs/build-engine.log"
cmake -S "$source_root/tests" -B "$lab/tests" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DOPENNEOUA_TRANSPORT_TEST=ON -DOPENNEOUA_AGENT_BRIDGE_TEST=ON -DOPENNEOUA_ENET_TEST=ON -DOPENNEOUA_ENET_ZND_TEST=ON \
  2>&1 | tee "$lab/logs/configure-tests.log"
cmake --build "$lab/tests" --parallel "$jobs" 2>&1 | tee "$lab/logs/build-tests.log"
ctest --test-dir "$lab/tests" --output-on-failure 2>&1 | tee "$lab/logs/tests.log"
python -B "$source_root/tests/test_six_faction_maps.py" -v 2>&1 | tee "$lab/logs/map-tests.log"
python -B "$source_root/tests/test_agent_mcp.py" -v 2>&1 | tee "$lab/logs/agent-mcp-tests.log"
python -B "$source_root/tests/test_faction_audio_manifest.py" -v 2>&1 | tee "$lab/logs/faction-audio-tests.log"
python -B "$source_root/tests/test_source_revision.py" -v 2>&1 | tee "$lab/logs/source-revision-tests.log"
python -B "$source_root/tests/test_windows_package.py" -v 2>&1 | tee "$lab/logs/package-tests.log"
python -B "$source_root/tools/windows/package.py" --source "$source_root" \
  --binary "$lab/engine/OpenNeoUA_Engine.exe" --launcher "$lab/engine/OpenNeoUA.exe" --prefix "$MINGW_PREFIX" \
  --output "$lab/package/OpenNeoUA-windows-x86_64.zip" \
  2>&1 | tee "$lab/logs/package.log"
