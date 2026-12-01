# MapDrawer campaign ledger

Reference: untouched 1.0.44, source c36aa417716388cb00dc10ba5ee7cbfe2884ea12. [Historical Sampling Lab report](https://github.com/dtadptvl/exp/blob/sampling-lab-v031-analysis/SAMPLING_MODEL_REPORT.md). The newer empirical study's mixed model ranking and near-50 ms zigzag results motivated real movement at vulnerable points, not a fixed client sampling clock. The research replay results were not used as a clock.

| Round | Successful draws | Implementation and result |
|---|---:|---|
| 1 | 18 | All three pristine profiles faced six representative short, medium, long and stress texts. Baseline Fast saved 0.8–10.9% vs Balanced by phrase in this small set, not consistently 15–20%. Short starts and endpoint reach could vary even on readable geometry. |
| 2 | 24 | Equal configured endpoint dwell budget redistributed into one 3.0 or 4.8 px bounded retrace/return. Existing split retraces can have extra steps, so actual budgets were not perfectly equal. Both movement arms missed tips on mixed geometries more often; a few individual bars improved. Rejected broad change. |
| 3 | 16 | Size-, angle- and quantization-gated interior retrace and return from leftover corner dwell, preserving transferred departure. Quality compact V/W/M/N corners regressed substantially in both repeats (including 100% to 72.2% at 3 px); Balanced mixed. Rejected. |
| 4 | 24 | Fast direct ordinary landing and isolated dwell trims, both screened separately. Paired median time changes −0.13% and −0.26%; nominal and submitted events often unchanged. Neither advanced. A pristine Fast BUY BKB draw visibly lost most of a U's right upright. |
| 5 | 33 | Quality larger start return and exposed-bar timing, Balanced exposed-bar return, and proportionally paced long Fast cruise. Narrow gains changed with repeated input; no meaningful aggregate win and no independent mechanisms qualified to combine. One blocked start is retained separately. |
| 6 | 16 | Recognition-first Fast centerline walker on eligible nonterminal legs, with guarded exact landing and no unpaced motion. Median −1.16%, range −3.23% to +3.80%; median seven fewer submissions, worst gap grew up to 11.9 px. Rejected. |
| 7 | 21 | Isolated Fast U-leg pacing vs an exposed endpoint return. Extra rail pacing still missed a significant portion of the rail and increased wall time. The return helped enough to advance, with slower U-heavy draws. |
| 8 | 24 | Twelve alternating paired comparisons for the U return, including compact repeats and new short, medium and long phrases. Marks varied, but the 60 px GROUP UP rails and long phrase showed repeatable, meaningful readability improvement. |
| Full corpus | 63 | Every requested A–D phrase represented, plus 31 dedicated glyph-pack trials. Source inventory confirms 63 distinct supported glyphs, each repeated at two or more actual glyph heights; lowercase aliases and spaces add no new geometry. The campaign was not a full phrase × profile × repetition factorial. |
| Live scale checks | 20 | The clean candidate was compared with pristine code at real 145 × 145 and 254 × 254 minimap calibrations, five pairs each. The larger repeated-U rail improved; the smaller condition retained readability on guarded U rails. |

One attempt stopped before input (exit 6) when the foreground/control precheck did not pass; cause not attributable to a specific key or application. The same paused one-player match was visually reconfirmed and a fresh paired block issued. There were no automatic stroke retries. Historical late traces write raw double-quote glyphs as unquoted TSV tokens; parsing raw TSV with CSV quote handling initially misread those rows. Campaign parsing now uses no quote logic and the original traces are retained unchanged.

