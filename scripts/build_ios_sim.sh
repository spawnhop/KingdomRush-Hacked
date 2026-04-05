#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build/ios-sim"
CONFIG="${1:-Debug}"
ARCH="${2:-x86_64}"

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -G Xcode \
  -DIOS=TRUE \
  -DCMAKE_OSX_SYSROOT=iphonesimulator \
  -DCMAKE_OSX_ARCHITECTURES="${ARCH}" \
  -DCMAKE_BUILD_TYPE="${CONFIG}"

cmake --build "${BUILD_DIR}" --config "${CONFIG}" --target KingdomRush

APP_PATH="${BUILD_DIR}/bin/${CONFIG}/KingdomRush.app"
echo "Build completed: ${APP_PATH}"
