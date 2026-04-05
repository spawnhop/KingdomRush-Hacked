#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UNAME="$(uname -s)"

case "${UNAME}" in
Darwin)
  exec "${ROOT}/scripts/build_macos.sh" "$@"
  ;;
Linux)
  exec "${ROOT}/scripts/build_linux.sh" "$@"
  ;;
MINGW*|MSYS*|CYGWIN*)
  # Git Bash / MSYS2: drive Windows build via cmd so MSVC + Win32 CMake path is used.
  WROOT="$(cd "${ROOT}" && pwd -W 2>/dev/null || cygpath -w "${ROOT}" 2>/dev/null || true)"
  if [[ -z "${WROOT}" ]]; then
    echo "Could not resolve a Windows path for this shell. Run from Command Prompt:" >&2
    echo "  scripts\\build_windows.cmd %*" >&2
    exit 1
  fi
  CONFIG="${1:-Debug}"
  cmd.exe //c "cd /d \"${WROOT}\" && scripts\\build_windows.cmd ${CONFIG}"
  ;;
*)
  echo "Unsupported OS: ${UNAME}" >&2
  echo "Use scripts/build_macos.sh, build_linux.sh, build_windows.cmd, or build_android.sh." >&2
  exit 1
  ;;
esac
