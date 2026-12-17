# VisionDrive

[Türkçe](README.tr.md) · [Benchmark data](docs/benchmarks.md) · [Changelog](CHANGELOG.md)

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C) ![OpenCV](https://img.shields.io/badge/OpenCV-5.1-26744C) ![Windows](https://img.shields.io/badge/Windows-UCRT64-34465C) ![Version](https://img.shields.io/badge/version-v0.3.1-B46A14)

VisionDrive estimates the two boundaries of a driving lane from road footage. You can step through the detection pipeline, compare raw and filtered lane positions, and export the result as a video or a table of frame measurements.

Source footage · [Udacity, solidWhiteRight.mp4](https://github.com/udacity/CarND-LaneLines-P1/blob/master/test_videos/solidWhiteRight.mp4)

On a 221-frame highway clip, exponential smoothing reduced the mean frame-to-frame change in the estimated lane offset from **2.448 px to 0.959 px**. The headless pipeline averaged **210.46 FPS** across ten runs with smoothing enabled. These measurements describe one clip and one machine.

## Try the comparison

After [building the project](#build-on-windows), run these commands from the repository root in PowerShell.

```powershell
.\build-release\VideoPlayback.exe
.\build-release\VisionExport.exe --mode compare
```

Press **A** for lane geometry, **S** to toggle smoothing and **Space** to pause. Press **N** to inspect the next frame. Exit with **Esc** to run the second command. It writes a silent 2560 × 720 MP4 with the source on the left and the analysis on the right.

## How a frame moves through VisionDrive

```mermaid
flowchart TD
    A[VideoEngine] --> B[Resize, grayscale and Gaussian blur]
    B --> C[Canny edges and road mask]
    C --> D[Hough segments]
    D --> E[Classify left and right, then fit lines]
    E --> F[Raw lane geometry]
    F --> G[Optional EMA smoothing]
    G --> H[Filtered lane geometry]
    F --> I[Select displayed geometry]
    H --> I
    I --> J[Playback or MP4 export]
    F --> K[PerformanceMonitor]
    H --> K
    K --> L[Frame CSV and summary report]
```

The detector fits straight lines to candidate segments inside a trapezoidal region. At the lower end of the fitted lane, the midpoint between the boundaries defines the estimated lane center. The signed offset is the image center minus that midpoint. For example, 640 − 714 gives **−74 px**. With a lane width of 572 px, the normalized offset is −74 / 286, or **−25.87%**.

The offset is an image measurement. It does not establish a physical distance or a safe steering direction. VisionDrive is an offline computer vision demonstration. Keep it out of vehicle control and safety decisions.

## Build on Windows

The verified environment used MSYS2 UCRT64, GCC 16.2, OpenCV 5.1, CMake 4.5 and Ninja 1.13. OpenCV modules used by the build include core, imgproc, highgui, imgcodecs, videoio and geometry.

Install the dependencies in an **MSYS2 UCRT64** terminal.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-opencv
```

In **PowerShell**, open the repository root. The following paths assume MSYS2 is installed at `C:\msys64`. Keeping UCRT64 first on the session PATH helps Windows find matching runtime DLLs.

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DOpenCV_DIR=C:/msys64/ucrt64/lib/cmake/opencv5
cmake --build build-release
```

### Prepare the sample and run tests

Sample media is not included in this repository. Before running the video applications, place a video you have permission to use at `assets/videos/road.mp4`. For the still-image demo, place a road image at `assets/road.png`. Benchmark results refer to the original evaluation sample.

```powershell
New-Item -ItemType Directory -Force -Path .\assets\videos | Out-Null
ctest --test-dir build-release --output-on-failure
```

The v0.3.1 Release build passed all 15 CTest suites without external sample media. The four MP4 exports were also decoded and checked separately.

## Applications

| Executable in `build-release` | Purpose |
|---|---|
| `VisionDrive.exe` | Inspect a still image |
| `VideoPlayback.exe` | Inspect frames, change smoothing and measure playback |
| `VisionBenchmark.exe` | Compare EMA on and off without a display or playback delays |
| `VisionExport.exe` | Encode annotated MP4 files and read them back for validation |

### Playback controls

| Keys | Action |
|---|---|
| 1–4 | Original, grayscale, blur and Canny views |
| 5–7 | ROI mask, preview and masked edges |
| 8, 9, 0, A | Hough segments, classified lines, lane overlay and lane analysis |
| S, +, −, D | Toggle EMA, increase or decrease alpha, restore default |
| F, P, E | Toggle telemetry, print a report, save CSV and TXT |
| Space, N, B | Pause or resume, step forward or backward |
| J, L, R, Esc | Seek five seconds backward or forward, restart, exit |

Play the clip to the end without seeking and press **E** for one complete pass. The frame history includes samples since restart. Playback timing resets after a seek and excludes manual steps. Use `--legacy-timing` to compare the older playback scheduler.

### Benchmark and video export

```powershell
.\build-release\VisionBenchmark.exe
.\build-release\VisionExport.exe --mode lane
.\build-release\VisionExport.exe --mode analysis
.\build-release\VisionExport.exe --mode full
.\build-release\VisionExport.exe --mode compare
.\build-release\VisionExport.exe --help
```

| Directory | Contents |
|---|---|
| `outputs/metrics` | 31-column per-frame CSV |
| `outputs/reports` | Processing statistics and playback timing |
| `outputs/benchmarks` | Run-level CSV and benchmark summary |
| `outputs/videos` | Silent MP4 exports with automatic filenames |

The exporter uses `mp4v` by default and preserves the reported source FPS. It falls back to 25 FPS if unavailable. The exported telemetry panel omits live playback FPS because rendering runs offline. Output verification checks decoded frame count, resolution and FPS. It cannot verify lane placement visually.

## Limits and next experiments

- The fixed road mask and straight-line model depend on camera position and road geometry. Test curves, occlusions, rain and night scenes separately.
- A valid lane estimate means the geometry checks passed. Measuring accuracy requires labeled reference data.
- EMA can delay the response to a real lane change. Compare temporal lag as well as offset variation.
- The [benchmark notes](docs/benchmarks.md) distinguish headless throughput from paced playback and record the dataset and test conditions.

## License

Original VisionDrive code and documentation are released under the [MIT License](LICENSE).

Copyright (c) 2026 Yaşar Süha Ünal.

See [Third-Party Notices](THIRD_PARTY_NOTICES.md) for external dependencies and evaluation materials.
