# Research fixture, not a production alternate backend

Build the published MapDrawer `v1.1.1` core unchanged (source commit `48f270212dc1aca2f63b14641091eff6baa9c983`). Point `FROZEN_ROOT` at a directory that contains its source in `worktree/` and its Release core build in `build/Release/mapdrawer_core.lib`. The independent fixture uses C++17, MSVC, Win32, and the frozen static core for plan generation, virtual schedules, and the real production-engine control.

```powershell
cmake -S fixture -B build-fixture -G 'Visual Studio 17 2022' -A x64 "-DFROZEN_ROOT=<absolute-path>"
cmake --build build-fixture --config Release
```

Live use is restricted to an independently observed private Demo Hero environment. Verify the foreground Dota window and client coordinates after every display change. The confirmation switch is an operator assertion, not an automated lobby verifier. Never use the probes in public matchmaking. Use the actual Dota PID, foreground window handle and calibrated physical screen rectangle. The executable refuses to send to a different foreground window or to an invalid geometry.

```
nbprobe --confirmed-demo <PID> <HWND> post-key line <LEFT> <TOP> <RIGHT> <BOTTOM> <OUTDIR> borderless
```

Transports: `post` and `send` use coordinate-bearing mouse messages; `post-key` and `send-key` also send window-local Ctrl down/up; `baseline` uses the actual engine for drawing. `post-key-concurrent` preserves the window guard and allows the player's normal OS input to coexist for the acceptance test. Its optional `arm` parameter waits for verified foreground and free controls, then cues the physical-input test. Do not use that mode without an operator.

Plans: `line`, `vertical`, `zigzag`, `rectangle`, `two`, `go`, `buy`, `do`, `long`, `heart`, `like`, `haha`; `hover` and `click` instead target the default Dota gear near the upper-left corner. Verify the gear placement visually before those tests; they are not generic coordinate scripts. Wait for existing minimap ink to fade before a comparison. `fallback --isolated-canvas <OUTDIR>` is a local non-game first-click test; its optional confirmed-demo motion mode is separate from the addressed-drawing qualification.

The ZIP contains before/during/after minimap panels, cropped gameplay clips for the idle and physical-input runs, prototype source, exact plans, capture QPC timestamps, message and native engine logs, and the computed measurements. Raw full-desktop/world BGRA files, installed calibration, personal configuration, and binaries are not published. Running the fixture locally yields raw frames for independent reanalysis with `analyze.py`. The optical mask is an estimate; the primary acceptance evidence is the displayed overlay and visible ink.
