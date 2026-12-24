[Phase 04](../phases/04.md)

# Office profile

Measured on 24 December 2026 on an Apple M3 with Qt 6.9.3, Metal, a release build of the harness and QML loaded from source. The harness draws the real Board into an off-screen 2560 × 1640 target, with no window. Another graphics app was running, so treat the numbers as comparisons and not as limits. CPU is a share of one core.

| Scene | CPU before | CPU after | Memory | CPU paused | Redraws while paused |
|---|---|---|---|---|---|
| List, 1 session | not measured | 6% | 80 MB | 1% | 0 |
| List, 10 sessions | not measured | 5% | 111 MB | 1% | 0 |
| List, 30 sessions | not measured | 6% | 117 MB | 1% | 0 |
| Office, 1 bot | 19% | 12% | 259 MB | 1% | 0 |
| Office, 10 bots | 59% | 39% | 522 MB | 1% | 0 |
| Office, 30 bots, 10 on screen | 58% | 39% | 529 MB | 1% | 0 |

The list column is the harness redrawing a still list every frame. In the app a still list draws nothing.

**What changed.** Bots move in steps of about 1/30 second, and floor reflections in steps of 1/10. The camera is not limited. Bots kept their pace, at 0.99 of real time over three seconds.

**Leak.** Rebuilding the 3D view on each visit kept about 260 MB every time, reaching 4.2 GB after 14 visits. Keeping one scene and pausing it held memory between 571 and 582 MB over the same 14 visits. `tests/scene/tst_keep.qml` checks that visits share one scene and that it stops while hidden. The cause inside the renderer was not found.

**Not measured.** Frame rate in a real window, battery use, an Intel Mac and loss of the graphics device. The harness waits for the GPU on each frame, so its frame times are not frame rates.
