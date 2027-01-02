#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
version=$(sed -n 's/^project(SoftwareFactory VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
revision=$(git rev-parse --short HEAD)
[ -z "$(git status --porcelain --untracked-files=no)" ] || revision="$revision with unsaved changes"
out="out/software-factory-$version"
app="$out/Software Factory.app"
if [ -e "$out" ]; then
  echo "$out already exists. Move it away first."
  exit 1
fi
cmake --preset release "$@"
cmake --build --preset release
cmake --install build/release --prefix "$PWD/$out"
mv "$out/Factory.app" "$app"
inside="$app/Contents"
modules="$inside/Resources/qml"
unused=(QtTest QtQuick/tooling Qt/labs/platform Qt/labs/qmlmodels QtQuick/Controls/{Universal,FluentWinUI3,iOS,Material,Imagine})
grep -q '^OFFICE_3D:BOOL=ON' build/release/CMakeCache.txt || unused+=(QtQuick3D)
for module in "${unused[@]}"; do rm -rf "${modules:?}/$module"; done
used=$(find "$modules" -name '*.dylib' -exec basename {} \;)
for plugin in "$inside"/PlugIns/*.dylib; do
  grep -qx "$(basename "$plugin")" <<< "$used" || rm "$plugin"
done
find "$inside/PlugIns/sqldrivers" -name '*.dylib' ! -name 'libqsqlite.dylib' -delete
needs() { otool -L "$@" | sed -n 's#^\t@.*/\(Qt[A-Za-z0-9]*\)\.framework/.*#\1#p' | sort -u; }
programs=()
while IFS= read -r file; do programs+=("$file"); done < <(find "$inside/MacOS" "$inside/PlugIns" -type f)
wanted=$(needs "${programs[@]}")
while :; do
  more=$(for name in $wanted; do echo "$name"; needs "$inside/Frameworks/$name.framework/$name"; done | sort -u)
  [ "$more" = "$wanted" ] && break
  wanted=$more
done
for framework in "$inside"/Frameworks/*.framework; do
  grep -qx "$(basename "$framework" .framework)" <<< "$wanted" || rm -rf "$framework"
done
licenses="$app/Contents/Resources/Licenses"
mkdir -p "$licenses"
cp LICENSE "$licenses/Software Factory.txt"
cp assets/fonts/mali/OFL.txt "$licenses/Mali.txt"
if grep -q '^PALLY:BOOL=ON' build/release/CMakeCache.txt && [ -e assets/fonts/pally/FFL.txt ]; then
  cp assets/fonts/pally/FFL.txt "$licenses/Pally.txt"
  fonts="Mali and Pally. Leave Pally out before sharing it: bash tools/package.sh -DPALLY=OFF"
else
  fonts="Mali"
fi
scene="flat office only"
if grep -q '^OFFICE_3D:BOOL=ON' build/release/CMakeCache.txt; then scene="3D office, with Qt Quick 3D under GPLv3"; fi
codesign --force --deep -s - "$app"
codesign --verify --deep --strict "$app"
outside=$(find "$app" -type f -perm +111 -print0 | xargs -0 otool -L 2>/dev/null | awk '/^\t/ {print $1}' | grep -vE '^(@|/usr/lib/|/System/)' | sort -u || true)
if [ -n "$outside" ]; then
  echo "The app still needs files from this Mac:"
  echo "$outside"
  exit 1
fi
home=$(mktemp -d)
trap 'rm -rf "$home"' EXIT
binary="$PWD/$app/Contents/MacOS/Factory"
apart="(version 1)(allow default)(deny file-read-data (subpath \"$PWD/.tools\") (subpath \"$PWD/build\") (subpath \"$PWD/src\") (subpath \"/opt/homebrew\"))"
for view in needs list office timeline rules jobs live; do
  (cd "$home" && env -i HOME="$home" CFFIXED_USER_HOME="$home" PATH=/usr/bin:/bin TMPDIR="$home" sandbox-exec -p "$apart" "$binary" --probe --flat "--show-$view" 2> "$view.log") || { echo "The $view page didn't open"; cat "$home/$view.log"; exit 1; }
  [ -s "$home/$view.png" ] || { echo "The $view page drew nothing"; exit 1; }
done
ditto -c -k --keepParent "$app" "$out/software-factory-$version.zip"
sum=$(shasum -a 256 "$out/software-factory-$version.zip" | cut -d' ' -f1)
cat > "$out/RECORD.md" <<R
# Software Factory $version

- Code: $revision
- Built: $(date '+%Y-%m-%d %H:%M'), macOS $(sw_vers -productVersion), $(uname -m)
- Runs on: macOS 26 or newer, Apple silicon
- Contains: $scene. Fonts: $fonts
- Checksum of the zip (SHA-256): $sum
- Opened in an empty home folder, with the build tools blocked: list, office, timeline, rules, jobs and live pages
- Signed for this Mac only. It isn't notarized, so other Macs will warn about it.
- Go back to an older version: see docs/BUILD.md
R
cat "$out/RECORD.md"
