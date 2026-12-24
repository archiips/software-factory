[Build](BUILD.md) · [Phase 04](phases/04.md)

# Licensing before distribution

**Status: open source, exact license not chosen.** The owner confirmed on 2026-12-24 that the project is open source. That allows shipping the 3D office under GPLv3 at no license cost. The repository still needs a license file. This page records facts and options. It is not legal advice.

## What the app links

Read from the license headers in the installed Qt 6.9.3 kit on 2026-12-24.

| Module | Terms offered | Used by |
| --- | --- | --- |
| Qt Quick 3D | Commercial or GPLv3 | 3D office only |
| Qt Quick Timeline | Commercial or GPLv3 | Installed with the 3D kit. The app does not use it. |
| Qt Quick, SQL | Commercial, LGPLv3, GPLv2 or GPLv3 | Every build |
| Qt Shader Tools | Commercial, LGPLv3, GPLv2 or GPLv3 | 3D office only |

The repository has no license file for its own code yet. Until it does, others have no clear right to reuse it. A GPLv3 or GPLv3-compatible license such as MIT works, and packages that include the 3D office must be offered under GPLv3 either way. Mali uses the SIL Open Font License. Pally may be embedded in the app but its file may not be shared in the repository.

## Options considered

| Choice | What it means |
| --- | --- |
| Open source under GPLv3 | The 3D office can ship at no license cost. Recipients get the source and may change and share it. |
| Closed source with commercial Qt | The 3D office can ship. Requires a paid Qt license. |
| Closed source without 3D | Build with `-DOFFICE_3D=OFF`. The flat office and list still work. LGPLv3 obligations for the remaining Qt modules apply. |
| Closed source, different 3D engine | Replace the scene files only. Layout, camera and selection do not depend on Qt Quick 3D. |

Packaging prints which case applies. Check the Pally license against GPLv3 before choosing the first option, or leave Pally out so headlines use Mali.
