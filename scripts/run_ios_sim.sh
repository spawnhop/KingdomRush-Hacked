#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CONFIG="${1:-Debug}"
APP_PATH="${2:-${ROOT_DIR}/build/ios-sim/bin/${CONFIG}/KingdomRush.app}"
BUNDLE_ID="${BUNDLE_ID:-org.cocos2dx.KingdomRush}"
SIM_NAME="${SIM_NAME:-KingdomRushSim}"
PREFERRED_RUNTIME_ID="${IOS_RUNTIME_ID:-}"
PREFERRED_DEVICE_TYPE_ID="${IOS_DEVICE_TYPE_ID:-}"

if [[ ! -d "${APP_PATH}" ]]; then
  echo "App bundle not found: ${APP_PATH}"
  echo "Build first: ./scripts/build_ios_sim.sh ${CONFIG} x86_64"
  exit 1
fi

selection="$(
python3 - "${PREFERRED_RUNTIME_ID}" "${PREFERRED_DEVICE_TYPE_ID}" <<'PY'
import json
import subprocess
import sys
from typing import Any, Dict, List, Optional

preferred_runtime_id = sys.argv[1].strip()
preferred_devtype_id = sys.argv[2].strip()

def run_json(cmd: List[str]) -> Dict[str, Any]:
    out = subprocess.check_output(cmd, text=True)
    return json.loads(out)

def parse_version(runtime: Dict[str, Any]) -> List[int]:
    v = runtime.get("version") or runtime.get("name", "")
    parts = []
    for token in v.replace("iOS", "").strip().split("."):
        if token.isdigit():
            parts.append(int(token))
        else:
            n = "".join(ch for ch in token if ch.isdigit())
            parts.append(int(n) if n else 0)
    return parts or [0]

runtimes = run_json(["xcrun", "simctl", "list", "-j", "runtimes"]).get("runtimes", [])
available_ios = []
for r in runtimes:
    ident = r.get("identifier", "")
    if not ident.startswith("com.apple.CoreSimulator.SimRuntime.iOS-"):
        continue
    if r.get("isAvailable") is False:
        continue
    if "(unavailable" in r.get("availability", ""):
        continue
    available_ios.append(r)

if not available_ios:
    print("ERROR_NO_RUNTIME")
    sys.exit(0)

if preferred_runtime_id:
    runtime = next((r for r in available_ios if r.get("identifier") == preferred_runtime_id), None)
else:
    runtime = sorted(available_ios, key=parse_version, reverse=True)[0]

if not runtime:
    print("ERROR_RUNTIME_NOT_FOUND")
    sys.exit(0)

devtypes = run_json(["xcrun", "simctl", "list", "-j", "devicetypes"]).get("devicetypes", [])
available_devtypes = [d for d in devtypes if d.get("isAvailable", True)]

if preferred_devtype_id:
    devtype = next((d for d in available_devtypes if d.get("identifier") == preferred_devtype_id), None)
else:
    # Prefer modern iPhone types, then any iPhone, then first available.
    devtype = next((d for d in available_devtypes if d.get("name") == "iPhone 15"), None)
    if not devtype:
        devtype = next((d for d in available_devtypes if "iPhone" in d.get("name", "")), None)
    if not devtype and available_devtypes:
        devtype = available_devtypes[0]

if not devtype:
    print("ERROR_NO_DEVTYPE")
    sys.exit(0)

print(runtime["identifier"])
print(devtype["identifier"])
PY
)"

runtime_id="$(echo "${selection}" | sed -n '1p')"
devtype_id="$(echo "${selection}" | sed -n '2p')"

if [[ "${runtime_id}" == "ERROR_NO_RUNTIME" ]]; then
  echo "No available iOS simulator runtime is installed."
  echo "Install one from Xcode -> Settings -> Platforms, then rerun this script."
  exit 2
fi
if [[ "${runtime_id}" == "ERROR_RUNTIME_NOT_FOUND" ]]; then
  echo "Requested IOS_RUNTIME_ID is not available: ${PREFERRED_RUNTIME_ID}"
  exit 2
fi
if [[ "${runtime_id}" == "ERROR_NO_DEVTYPE" ]]; then
  echo "No simulator device type is available."
  exit 2
fi

existing_udid="$(
python3 - "${SIM_NAME}" "${runtime_id}" <<'PY'
import json
import subprocess
import sys

name = sys.argv[1]
runtime_id = sys.argv[2]
devices = json.loads(subprocess.check_output(["xcrun", "simctl", "list", "-j", "devices"], text=True)).get("devices", {})

for key, arr in devices.items():
    if key != runtime_id:
        continue
    for d in arr:
        if d.get("name") == name and d.get("isAvailable", True):
            print(d.get("udid", ""))
            sys.exit(0)
print("")
PY
)"

udid="${existing_udid}"
if [[ -z "${udid}" ]]; then
  udid="$(xcrun simctl create "${SIM_NAME}" "${devtype_id}" "${runtime_id}")"
  echo "Created simulator: ${SIM_NAME} (${udid})"
else
  echo "Using existing simulator: ${SIM_NAME} (${udid})"
fi

open -a Simulator >/dev/null 2>&1 || true
xcrun simctl boot "${udid}" >/dev/null 2>&1 || true
xcrun simctl bootstatus "${udid}" -b

xcrun simctl install "${udid}" "${APP_PATH}"
pid="$(xcrun simctl launch "${udid}" "${BUNDLE_ID}" | awk '{print $NF}')"

echo "Launched ${BUNDLE_ID} on ${SIM_NAME} (${udid}), pid ${pid}"
