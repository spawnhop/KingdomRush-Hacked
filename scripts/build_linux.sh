#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build/linux"
CONFIG="${1:-Debug}"

if command -v ninja >/dev/null 2>&1; then
  GEN=( -G Ninja )
else
  GEN=( -G "Unix Makefiles" )
fi

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" "${GEN[@]}" -DCMAKE_BUILD_TYPE="${CONFIG}"
cmake --build "${BUILD_DIR}" --target KingdomRush

BIN="${BUILD_DIR}/bin/${CONFIG}/KingdomRush/KingdomRush"
echo "Build completed: ${BIN}"
echo "Run from repo root so assets resolve: (cd \"${ROOT_DIR}\" && \"${BIN}\")"
