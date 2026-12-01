# MapDrawer 1.0.45: final live optimization campaign

**Released one targeted change:** Fast returns to the exact tip of an exposed upward U leg before lifting the pen. This is a readability fix, not a speed improvement. Quality and Balanced retain their complete 1.0.44 engine behavior. Balanced remains the default, and the tray still exposes exactly three profiles. [MapDrawer 1.0.45 release](https://github.com/dtadptvl/mapdrawer/releases/tag/v1.0.45), commit `fc992826ee9f6fb831a218d6d9f57eb9ca3f3ec9`. Uploaded, redownloaded, and installed executable SHA-256: `EB18AD23E9386137B5828A622A3DABD88FACA079E7FA0250994B87DB97394EBD`.

## Implementation and production profiles

`finishSamplingAwareBoundary`, guarded by `isFastExposedU`, changes an upward terminal U leg at least 12 px long with a near-right-angle entry. While the button is still down: wait 15 ms, retrace along the leg by up to 4.5 px (bounded to 30% of the leg), wait 17 ms, return to the exact rounded tip, and hold at least 16 ms. If rounding produces no move or the preceding move is not at the tip, use the ordinary path. Fast's cost-aware layout still uses the active schedule; a timing experiment can therefore affect rendered size. This mattered for rejected pacing on PUSH; unequal layouts were not used as proof of improvement.

| Profile | Cruise | Corner / bevel / end budgets | Post-press | Selected change |
|---|---:|---:|---:|---|
| Quality | 9.8 px / 6 ms | 54 / 42 / 60 ms | 24 ms | No change; targeted starts and tips, corner dwell up to 52 ms. |
| Balanced, default | 12 px / 6 ms | 51 / 38 / 56 ms | 24 ms | No change; exact departure transfer, crossbar starts, closure accounting. |
| Fast | 12 px / 6 ms, sparse interiors up to 18 px / 9 ms | 50 / 33 / 51 ms | 21 ms | Exposed U endpoint only. |

Shared release isolation: 12 + 36 ms. Shared settling: 22 + 15 ms. Mode 10, glyph preset 2, original glyph LOD, stroke-local Ctrl and Win32 state guards are unchanged. All native TimingConfig fields are in the analysis folder. No fixed Dota rate or phase was assumed.

## Live scope

259 completed harness draws and four successful packaged GUI spot checks in the same paused private single-player lobby. One other harness start stopped before input. All 43 exact A–D phrases were drawn, plus all 63 visible supported glyph forms at two or more actual heights each (lowercase uses uppercase shapes). This was not a full profile × phrase factorial. Reference glyph heights ranged 31.8–68.0 px, and the small-HUD trials reached 26.7 px. Unchanged controls call the published commit's actual planner and input engine; the published pristine tray executable was also spot-checked. Raw QPC markers separate actual waits and submission time.

The 145 × 145 tests used a real 1280 × 720 Dota window. The 254 × 254 tests used the game's Extra Large Minimap at the original 1920 × 1080 resolution; no 290 × 290 live result is claimed. Both original display and HUD settings were restored. See `LEDGER.md` and `METHOD.md` for the eight rounds, advancement gates and image handling.

## Fast holdout evidence

| Input | Actual HUD | Reps per arm | Pristine median (range) | U return median (range) | U rail geometry |
|---|---:|---:|---:|---:|---|
| RUN | 217 × 218 | 2 | 1.485 s (1.467–1.502) | 1.480 s (1.478–1.482) | No 6 px rail gap in either arm. |
| GROUP UP | 217 × 218 | 3 | 3.185 s (3.180–3.190) | 3.218 s (3.215–3.245) | A 20.2 px contiguous gap outside 6 px in two pristine draws; zero candidate draws. |
| GROUP UP AND TAKE ROSHAN | 217 × 218 | 2 | 9.419 s (9.403–9.435) | 9.468 s (9.449–9.487) | One visibly short pristine U; better rail reach in both candidate views. |
| LLLLLLLL UUUUUUUU | 217 × 218 | 5 | 4.804 s (4.793–4.817) | 4.928 s (4.922–4.942) | Mixed at 3 px: median of worst gaps 11.0→13.8 px; maximum 17.9→13.8 px. No 6 px rail gaps either arm. |
| LLLLLLLL UUUUUUUU | 254 × 254 | 2 | 5.379 s (5.359–5.398) | 5.493 s (5.492–5.494) | Maximum rail gap 15.2→3.5 px at 3 px; 11.1→0 at 6 px. |
| LLLLLLLL UUUUUUUU | 145 × 145 | 2 | 5.118 s (5.112–5.124) | 5.220 s (5.173–5.266) | Maximum rail gap 10.3→6.2 px at 3 px; zero in both at 6 px. |

The selected arm added two input submissions on the 217 × 218 GROUP UP and eight submissions on the eight-U holdout. No candidate met the 15–20% target. The centerline variant saved a median seven submissions, but only 1.16% wall time, and increased the worst gap by up to 11.9 px. Quality's stronger vertex return degraded compact reversals; Balanced bar changes traded a few better stems for weaker endpoints elsewhere. No independent speed change advanced.

## Readout and limits

- The visible-ink measurements are not Dota acceptance timestamps. Intermediate crops account for natural fade. Nearby geometry can mask a missing segment or give a long 3 px gap from an otherwise visible displaced line. The broad pristine digit 8 had a 60 px 3 px-tolerance gap with a maximum distance of only 4.35 px, not a missing 60 px line. Cursor/imaging artefacts, small dots and minimap icons can also affect scores. Suspect frames are retained; an ambiguous short R-junction on a pristine run did not establish a bridge. No new connector was confirmed in the reviewed candidate views, and periodic captures cannot prove zero future risk.
- Across the 259 successful harness traces, observed interstroke minima were 48.486 ms from release return to next move start and 37.520 ms from move return to press start. All completed with controls released and cursor readback within one pixel. The Win32 fixture verified cleanup on displacement, cancel and focus loss; intentional no-restore behavior after loss was retained.
- All six Release regression suites passed. A targeted regression checks the Fast U coordinates and pacing on three sizes. The clean candidate matched the experimental schedule in 126 cases; all 105 unaffected schedules were identical to pristine and the 21 differences were Fast inputs containing U. Packaged completion and restoration were observed in Quality GO (1.509 s), Balanced BDB (2.696 s), and Fast GROUP UP (3.498 s vs the pristine packaged control at 3.468 s).
- The reconstructed 1.0.45 binary exactly matched the uploaded hash. Executed rollback on a copy restored 1.0.44.0 SHA-256 `06F8F6915A6632EF3062366380D3CCF3FC509C70F3BB6F6BA342B554AA3EB140`. Installed calibration and saved profile were unchanged; only the INI version advanced to 45.

## Archive

`research.zip` includes campaign sources, manifests, raw QPC TSV, plans, metrics, profiles, experimental source patch, review panels and this report. The numbered `raw-results` archives add lossless minimap-only frames and timestamps. Per-phrase min, median, p95, max and matched differences are in the analysis CSVs. Each archive is validated and listed in `SHA256SUMS`. Public metadata omits workstation paths, runtime process identifiers and the user INI.


