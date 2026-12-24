#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
: "${PATH:?Add LLVM-MinGW x64 bin and Ninja to PATH}"
cmake --preset windows-cross
cmake --build --preset windows-cross --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-6}"
file build/windows-cross/OTTO.exe
