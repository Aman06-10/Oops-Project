#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

build_and_test() {
    local std="$1"
    local bdir="$2"
    echo "=========================================="
    echo "Building and testing with -std=c++${std} in ${bdir}"
    echo "=========================================="
    rm -rf "$bdir"
    cmake -S "$ROOT_DIR" -B "$bdir" -DERL_CXX_STANDARD="$std" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$bdir" -j"$(nproc)"
    ctest --test-dir "$bdir" --output-on-failure
}

build_and_test 11 "build_std11"
build_and_test 14 "build_std14"
build_and_test 17 "build"

echo "All C++11, C++14, and C++17 builds and tests passed."
