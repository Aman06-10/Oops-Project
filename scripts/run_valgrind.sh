#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

if ! command -v valgrind >/dev/null 2>&1; then
    echo "ERROR: valgrind is not installed on this system." >&2
    exit 1
fi

BUILD_DIR="${1:-build_valgrind}"
rm -rf "$BUILD_DIR"
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DERL_CXX_STANDARD=17 -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build "$BUILD_DIR" -j"$(nproc)"

VG_FLAGS="--leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1"

echo "Running Valgrind on erl_hub..."
valgrind $VG_FLAGS "./${BUILD_DIR}/erl_hub" >/dev/null

for t in test_unit1_core test_unit2_memory_operators test_unit3_polymorphism test_unit4_streams_stl; do
    echo "Running Valgrind on ${t}..."
    valgrind $VG_FLAGS "./${BUILD_DIR}/${t}"
done

echo "Valgrind checks passed with zero leaks and zero errors."
