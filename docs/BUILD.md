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

The app opens a fixed synthetic trace and stores the projection in the app-local data directory under offline.sqlite. Replay replaces only the sample events and sessions in that store. Live checks keep a separate trials.sqlite. They start an agent only when a run button is pressed, using the versions in [Provider conformance](PROVIDERS.md). Practice jobs keep jobs.sqlite and a small git project under practice in the same directory. The app creates jobs.sqlite when it starts, and the git project the first time you open Jobs.

## Make an app you can install

```sh
bash tools/package.sh
```

This makes an optimized `Software Factory.app` in `out`, with its licenses, a zip and a `RECORD.md` that names the exact code, what's inside and the zip's checksum. It stops if the app still needs files from this Mac, or if a page doesn't open in an empty home folder. It's signed for this Mac only and isn't notarized. Drag the app into Applications to install it.

The icon is `tools/art/icon.qml`, drawn at 1024 pixels and turned into `assets/icon.icns` with `sips` and `iconutil`.

## Go back to an older version

Each time an update changes the saved work, the app first puts a copy in `copies` inside its data folder, named with the date and time. An older app won't open newer work, so put the copy back with it. Quit the app first, then:

```sh
cd ~/Library/Application\ Support/Software\ Factory
mkdir newer && mv *.sqlite newer/
cp copies/"<date and time>"/*.sqlite .
```

Jobs added since the update stay in `newer`. The app never deletes copies by itself.

## Fonts

Small text uses Mali, included with its SIL Open Font License. Commands and paths use Menlo from macOS. Headlines use [Pally](https://www.fontshare.com/fonts/pally). Its [license](https://www.fontshare.com/licenses/itf-ffl) allows embedding in the app but not sharing the font file, so it is ignored by Git. Download it from Fontshare and copy `Pally-Bold.otf` and `FFL.txt` into `assets/fonts/pally`, then run the configure step again. Without it, headlines use Mali.

## Local verification

```sh
bash tools/verify.sh
```

The script runs configure, build and CTest for core, dev, asan (address and undefined behavior) and tsan (pure C++ targets only). The asan build turns off allocation stacks in `tests/asan.cpp`, because on macOS 26 collecting them can crash a program while it starts another one. Mistakes are still caught, with the line where they happen. The script also runs these individual checks.

```sh
cmake --build --preset format
cmake --build --preset tidy
cmake --build --preset qml
bash tools/negative.sh
```

Review any lint diagnostics and source comments before integration. The tidy script passes the active Xcode sysroot explicitly for the standalone analyzer. Format edited C++ files with `xcrun clang-format -i`. The negative script copies the sources into a temporary directory and requires a failed dependency check and a failed mutation test before restoring and retesting.

The executable accepts `--probe` for a sample-only launch that writes list.png in the current directory, office.png with `--show-office`, timeline.png with `--show-timeline`, jobs.png with `--show-jobs`, rules.png with `--show-rules` or live.png with `--show-live`, `--show-tour` to start with the tour, and `--empty-window` for baseline timing. Both exit automatically. Use a disposable working directory.

## Qt inventory

The application uses Qt Core, GUI, QML, Quick and SQL with SQLite. Tests use Qt Test and Qt Quick Test. The 6.9.3 public module headers inspected in the installed kit offer Qt commercial, LGPL-3.0-only, GPL-2.0-only or GPL-3.0-only terms. Verify individual plugin, third-party and redistribution obligations before shipping. Consult [Qt licensing](https://doc.qt.io/qt-6/licensing.html) and [deployment documentation](https://doc.qt.io/qt-6/qt-generate-deploy-qml-app-script.html). This repository contains source and synthetic evidence only. The default build excludes Qt Quick 3D. The opt-in local build uses [Qt Quick 3D](https://doc.qt.io/qt-6/qtquick3d-index.html), offered under commercial terms or GPLv3. See [Licensing](LICENSING.md) before sharing a build.

[Phase 01 evidence](evidence/PHASE01.md) · [Phase 02 evidence](evidence/PHASE02.md) · [Plan](PLAN.md)

## Animated office on macOS

Run after installing the base kit. Shader Tools is a separate module in this kit. The archive filter alone did not install it.

```sh
.tools/venv/bin/aqt install-qt mac desktop 6.9.3 clang_64 -O .tools/Qt --noarchives -m qtshadertools qtquicktimeline qtquick3d
cmake --preset dev -DOFFICE_3D=ON
cmake --build --preset dev
build/dev/Factory.app/Contents/MacOS/Factory --show-office
```

Use `--dark` for dark mode, `--reduce-motion` to start paused, `--floor-view` for the low camera, or `--flat` for the static fallback. The theme switch and motion setting last for this window. Configure with `-DOFFICE_3D=OFF` for a build without the module.

Drag to look around, scroll or pinch to zoom, and Shift-drag to pan while zoomed in. Double-click a bot to move close, or the floor to reset. Arrow keys move between sessions, Page Up and Page Down change pages, and 0 fits the room. The flat view supports scroll to zoom and drag to pan.

`ctest` covers layout, camera maths, paging and the flat view. The 3D tests need a graphics-capable Mac and run separately.

```sh
for f in tests/scene/*.qml; do .tools/Qt/6.9.3/macos/bin/qmltestrunner -input "$f"; done
```

### Office artwork

The models, lighting and portraits in `src/desktop/art/studio` are original and generated by scripts in this repository. To rebuild them, configure the dev build with `-DOFFICE_3D=ON`, install Blender 4.5 and run this command. Set `BLENDER` if it is not in Applications.

```sh
bash tools/art/build.sh
```

`office.py` builds the models, Qt's `balsam` converts them, `light.py` writes the studio lighting and `portraits.cpp` with `portraits.qml` renders the bot pictures used in the list. It draws offscreen and needs no visible window. The older GLB and PNG files directly under `src/desktop/art` are no longer used by the app.

## Compiled QML

The app ships its QML as bytecode, not as generated C++. With Qt 6.9.3 the generated code could loop forever when garbage collection ran while a function held a `var` argument, which froze the window. No matching Qt bug report was found. The `app` test starts the built app with collection forced on every allocation, and it hangs if the setting is removed. The other QML tests load source files and cannot catch this.
