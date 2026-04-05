#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build/macos-x86"
CONFIG="${1:-Debug}"

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -G Xcode -DCMAKE_BUILD_TYPE="${CONFIG}" -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build "${BUILD_DIR}" --config "${CONFIG}" --target KingdomRush

APP_PATH="${BUILD_DIR}/bin/${CONFIG}/KingdomRush.app"
echo "Build completed: ${APP_PATH}"
