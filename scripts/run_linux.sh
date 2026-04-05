#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CONFIG="${1:-Debug}"
BIN="${ROOT_DIR}/build/linux/bin/${CONFIG}/KingdomRush/KingdomRush"

if [[ ! -x "${BIN}" ]]; then
  echo "Executable not found: ${BIN}" >&2
  echo "Build first: ./scripts/build_linux.sh ${CONFIG}" >&2
  exit 1
fi

cd "${ROOT_DIR}"
exec "${BIN}" "$@"
