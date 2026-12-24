#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
blender="${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}"
balsam="$root/.tools/Qt/6.9.3/macos/bin/balsam"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
"$blender" --background --factory-startup --python-exit-code 1 --python "$root/tools/art/office.py" -- "$work" | grep PART
mkdir -p "$root/src/desktop/art/studio"
for file in "$work"/*.glb; do
  name="$(basename "$file" .glb)"
  "$balsam" --outputPath "$work/$name" "$file" > /dev/null
  meshes=("$work/$name"/meshes/*.mesh)
  test "${#meshes[@]}" -eq 1
  cp "${meshes[0]}" "$root/src/desktop/art/studio/$name.mesh"
done
python3 "$root/tools/art/light.py" "$root/src/desktop/art/studio/studio.hdr"
mkdir "$work/portraits"
cmake --build "$root/build/dev" --target portraits > /dev/null
"$root/build/dev/portraits" "$root/tools/art/portraits.qml" "$work/portraits"
cp "$work"/portraits/*.png "$root/src/desktop/art/studio/"
