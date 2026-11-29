# Sampling research report

Sampling Lab 0.3.1; build `Nov 29 2026 15:46:02`.

SendInput success measures Windows dispatch, not acceptance by Dota. Visual measurements describe visible geometry, not individual accepted events.

Usable visual trials: **40 / 40** (excluding validation strokes; see session status for skipped trials).

Condition values below are means [observed min, max]; `n` counts usable trials. Compare only matched conditions.

|Experiment|Condition|n|Visible fraction|Missing terminal px|Retained vertices %|Missing strokes|Connectors|First / last visible fraction|Endpoint within 2 px|Peak amplitude %|
|---|---|---:|---:|---:|---:|---:|---:|---|---:|---:|
|SAMPLING_CAPTURE_VALIDATION|Fade and capture validation|2|0.51 [0.34, 0.68]|25.74 [12.43, 39.05]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|— / —|0.00 [0.00, 0.00]|60.94 [56.25, 65.62]|
|SAMPLING_ZIGZAG|vertex_30ms|5|0.26 [0.23, 0.30]|29.75 [2.58, 40.65]|2.86 [0.00, 14.29]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|— / —|0.00 [0.00, 0.00]|64.38 [59.38, 71.88]|
|SAMPLING_ZIGZAG|vertex_33.33ms|5|0.29 [0.25, 0.31]|9.91 [1.66, 13.34]|5.71 [0.00, 28.57]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|— / —|0.20 [0.00, 1.00]|68.12 [50.00, 96.88]|
|SAMPLING_ZIGZAG|vertex_38ms|5|0.38 [0.34, 0.43]|2.58 [2.58, 2.58]|5.71 [0.00, 14.29]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|— / —|0.00 [0.00, 0.00]|60.62 [56.25, 65.62]|
|SAMPLING_ZIGZAG|vertex_40ms|5|0.35 [0.33, 0.38]|10.09 [2.58, 13.34]|5.71 [0.00, 14.29]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|— / —|0.00 [0.00, 0.00]|69.38 [68.75, 71.88]|
|SAMPLING_ZIGZAG|vertex_45ms|5|0.40 [0.34, 0.51]|4.36 [2.58, 7.04]|5.71 [0.00, 14.29]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|— / —|0.00 [0.00, 0.00]|56.25 [34.38, 81.25]|
|SAMPLING_ZIGZAG|vertex_50ms|5|0.63 [0.32, 0.94]|10.25 [2.58, 21.76]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|— / —|0.00 [0.00, 0.00]|45.62 [21.88, 68.75]|
|SAMPLING_ZIGZAG|vertex_55ms|5|0.59 [0.51, 0.68]|19.02 [15.98, 22.27]|17.14 [14.29, 28.57]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|— / —|0.00 [0.00, 0.00]|80.62 [78.12, 90.62]|
|SAMPLING_ZIGZAG|vertex_60ms|5|0.68 [0.60, 0.74]|26.02 [11.11, 44.83]|17.14 [0.00, 28.57]|0.00 [0.00, 0.00]|0.00 [0.00, 0.00]|— / —|0.00 [0.00, 0.00]|80.62 [65.62, 90.62]|

## Excluded trials
None.

## Session status

```text
completed=40
failed=0
skipped=0
interruption=
validation_passed=2/2
usable_trials=40
rejected_trials=0
clearing_wait_ms=8170
```

## Sampling interval identification

Insufficient distinct trials or pattern families for both holdouts; fitted error is descriptive only.

| Fixed-period candidate | Trial holdout RMSE (px) | Pattern holdout RMSE (px) |
|---|---:|---:|
|33.3333 ms|5.469329|—|
|38 ms|5.459327|—|
|39 ms|5.577412|—|
|40 ms|5.662858|—|
|49 ms|5.009596|—|
|50 ms|6.151398|—|

Compare 33.33 ms, 38–40 ms, and 49–50 ms using paired trial-holdout errors; if differences include zero, these data do not distinguish the candidates. A zigzag-only batch cannot independently validate other pattern families or isolate time from distance and event frequency. No production change is justified without independent confirmation.

See [model validation and uncertainty](SAMPLING_MODEL_REPORT.md), [candidate errors](MODEL_COMPARISON.csv), and [recommended follow-up](RECOMMENDED_FOLLOWUP.md).

## Replay evidence

No associated replay evidence.
