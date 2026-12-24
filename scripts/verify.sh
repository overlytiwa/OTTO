#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
preset="${1:-linux-release}"
cmake --preset "$preset"
cmake --build --preset "$preset" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-6}"
ctest --preset "$preset"
if [[ "$preset" == linux-release ]]; then
  cmake --build "build/$preset" --target otto_https_check --parallel
  python3 tests/https_fixture.py "$PWD/build/$preset/otto_https_check"
fi
