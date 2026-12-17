# Changelog

[English](README.md) · [Türkçe](README.tr.md)


## v0.3.1 · 2026-12-18

### Fixed

- Removed duplicate titles from exported video frames.
- Repositioned the performance panel to avoid overlapping lane boundaries.
- Removed unavailable live playback FPS values from offline video exports.
- Improved visual consistency across export modes.

### Documentation

- Added English and Turkish README files.
- Added benchmark methodology and performance results.
- Added lane detection, lane analysis and telemetry screenshots.
- Added animated demonstrations and side-by-side comparisons.
- Added project changelog.


## v0.3.0 · 2026-12-17

Local annotated tag at merge commit `8f3b820`.

- Added per-stage profiling, latency percentiles, frame budgets and live playback telemetry.
- Added deadline-based playback scheduling and retained the earlier timing mode for comparison.
- Added per-frame CSV and summary text exports through the E key.
- Added a headless benchmark with alternating EMA scenarios, warm-ups and run-level reports.
- Added silent MP4 export in four modes with frame count, resolution and FPS checks.
- Verified 15 CTest suites in Release and decoded all four sample exports. See [benchmark notes](docs/benchmarks.md).

## v0.2.0

Local tag at merge commit `f533b44`.

- Added video playback, frame stepping, seeking and frame-by-frame lane analysis.
- Added temporal smoothing with adjustable EMA strength.

## Earlier work

- Implemented edge detection, road masking, Hough segment classification and line fitting.
- Separated processing, detection, analysis and visualization into C++ components.
- Added lane-center estimation, normalized image offset and CTest integration.
