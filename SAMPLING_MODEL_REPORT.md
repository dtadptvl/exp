# Sampling Model Report

Insufficient distinct trials or pattern families for both holdouts; fitted error is descriptive only.

These are geometric proxies for visible ink, not identification of a Dota, OS, network, replay, or rendering mechanism.

Paired trials: 40; excluded: 0; observed pattern families: 1.

## Out-of-sample comparison

| Proxy | n | Period ms | Distance px | Fit px | Trial holdout px (95%) | Pattern holdout px (95%) | Pattern delta to best (95%) |
|---|---:|---:|---:|---:|---:|---:|---:|
| global-fixed-period | 40 | 49.750 | — | 5.133 | 5.480 [4.805, 6.154] | — — | — |
| global-jittered-period | 40 | 41.000 | — | 5.204 | 5.437 [4.975, 5.940] | — — | — |
| stroke-relative-period | 40 | 49.500 | — | 4.381 | 4.413 [3.844, 4.853] | — — | — |
| elapsed-time-gate | 40 | 46.000 | — | 4.342 | 4.610 [4.122, 5.209] | — — | — |
| displacement-gate | 40 | — | 18.000 | 4.797 | 4.797 [4.360, 5.291] | — — | — |
| travel-distance-gate | 40 | — | 18.000 | 5.429 | 5.429 [4.844, 5.997] | — — | — |
| time-or-distance-gate | 40 | 39.500 | 16.000 | 5.133 | 5.288 [4.846, 5.767] | — — | — |
| time-and-distance-gate | 40 | 16.167 | 8.000 | 5.144 | 5.502 [5.009, 6.076] | — — | — |
| all-movement-events | 40 | — | — | 6.323 | 6.323 [5.753, 6.967] | — — | — |
| trailing-event-coalescing | 40 | 50.000 | — | 4.876 | 5.120 [4.470, 5.912] | — — | — |

Global models use a session-wide phase on the scheduler's time origin and the most recent successful position, held until the next movement. Stroke-relative periodic resets at button-down. Elapsed gates test only movement events after the previous accepted movement; the spatial models gate Euclidean displacement or cumulative travel. Hybrid OR/AND use displacement. Trailing coalescing holds a window from its first movement, emits its latest position at expiry, and does not flush after button-up. Event gates start at the successful pen-up position, as a modeled button-down anchor. No candidate receives an automatic final-point flush. The jittered model mixes 5 simulated paths with bounded independent perturbations at each clock tick and a 1 px soft-loss scale; its RMSE-equivalent is not evidence for a particular jitter distribution.

Training and validation are separate: up to five trial folds and leave-one-pattern-family-out, with phase and other parameters selected on training only. Candidate objective is mean trial geometric RMSE; strokes have equal weight within a trial. Bidirectional distances compare the observed point cloud to predicted segments and uniformly spaced predicted probes to observed points. One early-clock miss penalty can apply if a path is empty. Reliable captures with comparable centerlines only; a completely clean no-ink capture is treated as censored geometry (multi-point spans above 1.25 px are penalized). Ambiguous or contaminated geometry and adaptively chosen conditions are excluded. Related zigzag and straight variants are grouped before pattern holdout. Geometry does not preserve point order, point counts or cadence.

Broad time grid: 2–160 ms; fine local checks around each training optimum. `SAMPLING_INTERVAL_CURVES.csv` profiles the coarse fixed-period grid (parameters reselected per split). Coarse parameter intervals refit 160 trial bootstrap samples on the broad grid; predictive intervals resample the already held-out trial errors. Paired intervals compare the same held-out trials against that split's lowest observed model. These are exploratory, conditional intervals, not simultaneous tests or precision limits; ties and grid boundaries limit identification.

Sensitivity columns in `MODEL_COMPARISON.csv` re-score full fits under ±1 px axial shifts, 1.25 px rendering tolerance, one trimmed remote ink probe per eligible stroke, and post-dispatch scheduler timestamps when distinct. These probes do not account for all paint, occlusion, scaling or segmentation effects. The image fit itself does not use replay. Prediction CSV and overlays use pattern-holdout fits where possible, otherwise trial holdout, otherwise labelled full fits.

## 33.33 ms, 38–40 ms, and 49–50 ms checks

Below, locked periods differ only in phase learned on each split. Scores use observed targeted zigzag trials from the 33.33/38/39/40 ms vertex-interval conditions that were available. A vertex interval is an input condition, not a measured sampling period; compare held-out errors and paired intervals before ranking.

| Proxy | n | Period ms | Distance px | Fit px | Trial holdout px (95%) | Pattern holdout px (95%) | Pattern delta to best (95%) |
|---|---:|---:|---:|---:|---:|---:|---:|
| locked-global-33.33ms | 20 | 33.333 | — | 5.247 | 5.469 [4.715, 6.148] | — — | — |
| locked-global-38ms | 20 | 38.000 | — | 5.340 | 5.459 [4.700, 5.998] | — — | — |
| locked-global-39ms | 20 | 39.000 | — | 5.525 | 5.577 [4.954, 6.155] | — — | — |
| locked-global-40ms | 20 | 40.000 | — | 5.535 | 5.663 [4.912, 6.365] | — — | — |
| locked-global-49ms | 20 | 49.000 | — | 5.010 | 5.010 [4.126, 6.357] | — — | — |
| locked-global-50ms | 20 | 50.000 | — | 5.467 | 6.151 [5.176, 7.301] | — — | — |
