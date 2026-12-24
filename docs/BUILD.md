# Build Software Factory

The tested host was Apple silicon, macOS 26.2, Apple Clang 21.0.0, CMake 4.3.2 and Ninja. Use an active Xcode toolchain with xcrun and clang-format. Run from the repository root. Building, testing and replay require no model account or API keys.

## Domain only

```sh
cmake --preset core
cmake --build --preset core
ctest --preset core
```

## Local Qt kit and analyzer

Install uv and Ninja if absent. This bootstrap downloads tooling and the Qt SDK. Build and replay can then run offline. Use the exact kit below. CMake requires Qt 6.9.3. The module archive selection is for the macOS desktop kit.

```sh
uv venv --python 3.12 .tools/venv
uv pip install --python .tools/venv/bin/python aqtinstall==3.3.0 clang-tidy==23.1.8
.tools/venv/bin/aqt install-qt mac desktop 6.9.3 clang_64 -O .tools/Qt --archives qtbase qtdeclarative qtshadertools qtsvg qttools
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
open build/dev/Factory.app
```

The app opens a fixed synthetic trace and stores the projection in the app-local data directory under offline.sqlite. Replay replaces only the sample events and sessions in that store. Live checks keep a separate trials.sqlite. They start an agent only when a run button is pressed, using the versions in [Provider conformance](PROVIDERS.md).

## Fonts

Small text uses Mali, included with its SIL Open Font License. Commands and paths use Menlo from macOS. Headlines use [Pally](https://www.fontshare.com/fonts/pally). Its [license](https://www.fontshare.com/licenses/itf-ffl) allows embedding in the app but not sharing the font file, so it is ignored by Git. Download it from Fontshare and copy `Pally-Bold.otf` and `FFL.txt` into `assets/fonts/pally`, then run the configure step again. Without it, headlines use Mali.

## Local verification

```sh
bash tools/verify.sh
cmake --build --preset package
open out/phase02/Factory.app
```

The script runs configure, build and CTest for core, dev, asan (address and undefined behavior) and tsan (pure C++ targets only). It also runs these individual checks.

```sh
cmake --build --preset format
cmake --build --preset tidy
cmake --build --preset qml
bash tools/negative.sh
```

Review any lint diagnostics and source comments before integration. The tidy script passes the active Xcode sysroot explicitly for the standalone analyzer. Format edited C++ files with `xcrun clang-format -i`. The negative script copies the sources into a temporary directory and requires a failed dependency check and a failed mutation test before restoring and retesting.

Packaging uses Qt deployment tooling and ad-hoc local signing. It does not notarize, publish or produce a distribution license. Use a fresh output directory when changing Qt kits. The executable accepts `--probe` for a sample-only launch that writes list.png in the current directory, office.png with `--show-office` or live.png with `--show-live`, and `--empty-window` for baseline timing. Both exit automatically. Use a disposable working directory.

## Qt inventory

The application uses Qt Core, GUI, QML, Quick and SQL with SQLite. Tests use Qt Test and Qt Quick Test. The 6.9.3 public module headers inspected in the installed kit offer Qt commercial, LGPL-3.0-only, GPL-2.0-only or GPL-3.0-only terms. Verify individual plugin, third-party and redistribution obligations before shipping. Consult [Qt licensing](https://doc.qt.io/qt-6/licensing.html) and [deployment documentation](https://doc.qt.io/qt-6/qt-generate-deploy-qml-app-script.html). This repository contains source and synthetic evidence only. Qt Quick 3D is excluded.

[Phase 01 evidence](evidence/PHASE01.md) · [Phase 02 evidence](evidence/PHASE02.md) · [Plan](PLAN.md)
