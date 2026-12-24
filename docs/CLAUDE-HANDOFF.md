# Claude handoff — give the office breathing room

## Status

The first assignment and the first two follow-up items below are done in the uncommitted tree. The user later replaced the circular boundaries with rounded tiles and asked for softer, less metallic bots. See the office sections of [Architecture](ARCHITECTURE.md) and [Build](BUILD.md). Still open: durable project and run IDs, seats that survive departures, and the Qt Quick 3D license review. The rest of this page is the original brief.

## User priority

The room still feels compact and flat. Preserve the lightweight macOS atmosphere, but change composition before polishing controls. The user approved removing Manager Mode. It has been removed from the active build. Do not reintroduce it. Phase 2 and 3 work by Claude is already present. Work from the current **uncommitted tree** on phase-02-live-adapters, base 189eea9. Preserve new untracked GLBs, Studio.qml and tests/scene. Do not reset to HEAD.

## Compare before editing

- [SAMS low camera](https://samsai.co/media/office-low.webp) and [SAMS front](https://samsai.co/media/office-front.webp). Study composition only. Use original assets. See SAMS-UI.md and docs/phases/04.md.
- Our prior capture is build/office-concepts/stations.png (local only). The old Walk button is gone. In SAMS low, a single foreground bot reads at about twice the height of rear agents. Projects are separated by open floor. The front view has clear aisles between clusters, with tightly neighboring individual pads within each cluster. Our six agents crowd a single horizontal band and can hide behind screens.
- User explicitly wants circular individual boundaries, teammates seated together, varied screens, visible activity and light/dark switching. Avoid a giant grid, a simulated manager or extra dashboard chrome.

## First assignment — space and perspective

1. Inspect src/desktop/Room.qml floorPlan, Studio.qml camera and Board.qml room bounds. Separate project centers more than teammates. Stagger projects in depth. Test one project, two uneven groups, and a project spanning pages. The ten rendered stations per page are a rendering budget, not a session cap. Avoid shrinking everything to add whitespace.
2. Preserve a common world floor. Make perspective feel pronounced without cropping outer pads or hiding the selected bot. Fit occupied bounds across orbit and window aspect ratios. Anchor project titles over their own projected groups, keep labels legible, and avoid obscuring robots with screens. Preserve arrow keys, mouse picking, orbit, zoom, fit, pause and flat fallback. Keep camera projection and CPU hit testing in sync.
3. Add focused checks in tests/scene and tests/qml. Check 920×600 and 1280×820, both camera presets, dark and light. Ensure projected torso clicks select the intended bot. Check labels and shadows at camera extremes. Report any missing visual evidence honestly.

## Follow-up work in order

- Give the room more of the window. Compact the always-visible inspector and header while retaining the reason, sample restrictions, status and keyboard access.
- Improve desk silhouettes and contact shadows. Monitor layouts are illustrative. Tie movement to session events, pause on disconnect and keep stopped agents quiet. No live transcript content on monitors.
- Replace sample membership (Main.qml) with durable project and run IDs when the application layer supplies them. Preserve selection and stable seats during insertion and removal. Do not infer projects from paths or prompts. Keep Live checks and approval logic separate.

## Native verification

The local kit is macOS Qt 6.9.3. A Linux guest cannot run this kit. Do not install replacements or claim a host render inside the guest. Review docs/BUILD.md and docs/ACCEPTANCE.md.

```sh
cmake --preset dev -DOFFICE_3D=ON
cmake --build build/dev -j6
cmake --build --preset qml
.tools/Qt/6.9.3/macos/bin/qmllint src/desktop/Studio.qml
ctest --test-dir build/dev --output-on-failure
for f in tests/scene/*.qml; do .tools/Qt/6.9.3/macos/bin/qmltestrunner -input "$f"; done
git diff --check
```

Run build/dev/Factory.app/Contents/MacOS/Factory with --show-office --probe from a temporary directory. Save office.png under a different name for each pass. Repeat with --floor-view, --dark and --flat. Inspect screenshots beside the references. Do not commit screenshots, tool caches or credentials. Commercial/GPLv3 distribution review remains open. Keep OFFICE_3D optional.
