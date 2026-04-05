# Kingdom Rush Frontiers Clone

Clone is fully working on Windows. Android builds in this tree but has been reported to crash on some devices; treat it as best-effort.

## Cross-platform builds (summary)

| Platform | Build | Typical output |
|----------|--------|----------------|
| **macOS** (desktop) | `./scripts/build_macos.sh Debug` | `build/macos-x86/bin/Debug/KingdomRush.app` |
| **macOS** (iOS Simulator) | `./scripts/build_ios_sim.sh Debug x86_64` | `build/ios-sim/bin/Debug/KingdomRush.app` |
| **Linux** | `./scripts/build_linux.sh Debug` | `build/linux/bin/Debug/KingdomRush/KingdomRush` |
| **Windows** | `scripts\build_windows.cmd Debug` or `.\scripts\build_windows.ps1` | `build\win32\bin\KingdomRush\Debug\KingdomRush.exe` |
| **Android** | `./scripts/build_android.sh` or `scripts\build_android.cmd` | `proj.android/app/build/outputs/apk/` |

### One command (auto-detect OS)

From a Unix-like shell (macOS Terminal, Linux, or **Git Bash** on Windows):

```bash
./scripts/build.sh Debug
```

This runs the macOS, Linux, or Windows desktop CMake build as appropriate. It does **not** cover iOS Simulator or Android; use the table above for those.

On macOS or Linux, if scripts are not runnable after a fresh clone, run once: `chmod +x scripts/*.sh proj.android/gradlew`.

Root `CMakeLists.txt` is the single entry point for **macOS, iOS (simulator), Linux, and Windows** desktop builds. **Android** uses Gradle under `proj.android/` (NDK / `Android.mk` as configured there).

---

## macOS build and run

This repository has a CMake-based macOS build path wired to the full game sources in `Classes/` and assets in `Resources/`.

### Prerequisites

- Xcode 15+
- CMake 3.6+
- For Apple Silicon Macs: Rosetta for running `x86_64` app binaries (`softwareupdate --install-rosetta`)

### Build

```bash
./scripts/build_macos.sh Debug
```

To explicitly toggle the in-game developer toolkit at build time:

```bash
cmake -S . -B build/macos-x86 -G Xcode -DENABLE_DEV_TOOLKIT=ON
```

The app bundle is created at:

`build/macos-x86/bin/Debug/KingdomRush.app`

### Run

```bash
open "build/macos-x86/bin/Debug/KingdomRush.app"
```

### Notes

- macOS prebuilt third-party libraries bundled with this Cocos2d-x version are `x86_64`-only, so macOS builds default to `x86_64` unless you pass `-DCMAKE_OSX_ARCHITECTURES=...` to CMake.
- The legacy `proj.ios_mac/KingdomRush.xcodeproj` template project does not represent the full game source layout. Use the generated CMake Xcode project under `build/macos-x86/`.
- `ENABLE_DEV_TOOLKIT` controls the themed "Commander Toolkit" (map) and compact "Battle Toolbox" (in-battle). When cheats are active, `DEV MODE` appears and normal progression sync is bypassed.

---

## Linux build and run

### Prerequisites

- CMake 3.6+, a C++11 compiler (GCC or Clang), OpenGL development libraries (e.g. on Debian/Ubuntu: `libgl1-mesa-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev`), and **Ninja** or **make**.

### Build

```bash
./scripts/build_linux.sh Debug
```

### Run

```bash
./scripts/run_linux.sh Debug
```

Or run the binary directly from the repository root so resource paths resolve correctly:

```bash
./build/linux/bin/Debug/KingdomRush/KingdomRush
```

---

## Windows build and run

### Prerequisites

- **CMake** on `PATH`
- **Visual Studio 2019 or 2022** with the **Desktop development with C++** workload (MSVC). The CMake path uses **Win32** (`-A Win32`) to match the bundled Cocos2d-x Windows prebuilt libraries.

### Build

Command Prompt:

```bat
scripts\build_windows.cmd Debug
```

PowerShell:

```powershell
.\scripts\build_windows.ps1 -Configuration Debug
```

If the default generator is wrong for your machine, set `CMAKE_GENERATOR` first, for example:

```bat
set CMAKE_GENERATOR=Visual Studio 16 2019
scripts\build_windows.cmd Release
```

### Run

```bat
build\win32\bin\KingdomRush\Debug\KingdomRush.exe
```

---

## Android build

Requires **Android SDK**, **NDK**, and **Java** configured for Gradle (Android Studio is the easiest path).

### Build debug APK

macOS / Linux:

```bash
./scripts/build_android.sh
```

Windows:

```bat
scripts\build_android.cmd assembleDebug
```

APKs appear under `proj.android/app/build/outputs/apk/`.

---

## iOS simulator build

The project supports a CMake-based iOS simulator build path using the full game sources in `Classes/` and assets in `Resources/`.

### Build

```bash
./scripts/build_ios_sim.sh Debug x86_64
```

The app bundle is generated at:

`build/ios-sim/bin/Debug/KingdomRush.app`

### Launch on simulator

1. Ensure an iOS simulator runtime/device exists:
   - `xcrun simctl list devices`
2. If devices exist, install and launch:
   - `xcrun simctl install booted "build/ios-sim/bin/Debug/KingdomRush.app"`
   - `xcrun simctl launch booted org.cocos2dx.KingdomRush`

### Automated simulator launch

Use the helper script to auto-select/create/boot a simulator, then install and launch the app:

```bash
./scripts/run_ios_sim.sh Debug
```

Optional environment overrides:

- `SIM_NAME` (default: `KingdomRushSim`)
- `IOS_RUNTIME_ID` (for example `com.apple.CoreSimulator.SimRuntime.iOS-17-2`)
- `IOS_DEVICE_TYPE_ID` (for example `com.apple.CoreSimulator.SimDeviceType.iPhone-15`)
- `BUNDLE_ID` (default: `org.cocos2dx.KingdomRush`)

### iOS notes

- Deployment target is updated to iOS 12.0 for modern Xcode compatibility.
- Asset catalog and storyboard packaging were minimized in this phase to avoid runtime/tooling mismatches on machines without matching simulator runtimes.

---

# Images

![KingdomRush_2019-05-12_09-56-39](https://user-images.githubusercontent.com/5639139/57579472-8107c100-749c-11e9-9b7b-fe5fb633b8cf.png)

![KingdomRush_2019-05-12_09-56-51](https://user-images.githubusercontent.com/5639139/57579473-8107c100-749c-11e9-8adb-3c3f1e6adc97.png)

![KingdomRush_2019-05-12_09-57-06](https://user-images.githubusercontent.com/5639139/57579474-8107c100-749c-11e9-8097-d68510d86ea2.png)
