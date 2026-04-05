#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${ROOT_DIR}/proj.android"

if [[ -x ./gradlew ]]; then
  :
elif [[ -f ./gradlew ]]; then
  chmod +x ./gradlew
else
  echo "Missing proj.android/gradlew" >&2
  exit 1
fi

if [[ $# -eq 0 ]]; then
  ./gradlew assembleDebug
else
  ./gradlew "$@"
fi

echo "APK output is under proj.android/app/build/outputs/apk/"
