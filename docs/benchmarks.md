# VisionDrive v0.3.0 · Benchmark notes

[English README](../README.md) · [Türkçe README](../README.tr.md)

**Run 20261217_211038** · Windows · GCC 16.2 · C++17 · Release `-O3 -DNDEBUG` · OpenCV 5.1 with optimizations enabled · 20 logical CPUs and 20 configured OpenCV threads.

## What was measured

The benchmark decoded Udacity's 960 × 540, 25 FPS highway clip and processed it at 1280 × 720. Each scenario had one unmeasured warm-up and ten measured passes. The order alternated within pairs. The 4,420 measured frames are repeated observations of 221 distinct source frames. The full command took 24.190 s including warm-ups.

From the repository root, run `.\build-release\VisionBenchmark.exe`. The default configuration writes a run-level CSV and a text summary to `outputs/benchmarks`. Exclude warm-up rows and failed runs when recomputing the means.

| Mean across ten measured passes | EMA off | EMA on, α = 0.35 |
|---|---:|---:|
| Execution FPS including decode | 211.869 | 210.457 |
| Execution FPS standard deviation | 8.990 | 8.290 |
| Total frames / total timed seconds | 211.458 | 210.125 |
| Processing FPS excluding decode | 268.663 | 266.762 |
| Processing time (ms) | 3.729 | 3.758 |
| Mean of per-run frame P95 (ms) | 4.431 | 4.420 |
| Mean of per-run frame P99 (ms) | 4.927 | 4.874 |
| Mean frame-to-frame offset variation (px) | 2.448 | 0.959 |
| Frames exceeding the 40 ms work budget | 0 | 0 |

### Execution FPS by measured pass

The first line represents EMA off. The second represents EMA on. The vertical axis starts at 180 FPS to show variation across passes.

```mermaid
xychart-beta
    title "Headless execution by pass"
    x-axis "Pass" [1,2,3,4,5,6,7,8,9,10]
    y-axis "FPS" 180 --> 230
    line [188.239,208.529,214.935,219.597,218.968,207.946,218.669,208.495,216.979,216.336]
    line [214.754,200.627,222.189,208.085,217.720,194.833,207.528,214.163,219.496,205.171]
```

| Pass | EMA off (FPS) | EMA on (FPS) |
|---:|---:|---:|
| 1 | 188.239 | 214.754 |
| 2 | 208.529 | 200.627 |
| 3 | 214.935 | 222.189 |
| 4 | 219.597 | 208.085 |
| 5 | 218.968 | 217.720 |
| 6 | 207.946 | 194.833 |
| 7 | 218.669 | 207.528 |
| 8 | 208.495 | 214.163 |
| 9 | 216.979 | 219.496 |
| 10 | 216.336 | 205.171 |

### Interpretation

- EMA reduced the measured offset variation by **60.82%**. This metric includes genuine motion. A smoother trace can still lag behind a changing road.
- The observed mean processing time rose by **0.028 ms**. This difference is small relative to run-to-run variation. The EMA path also recomputes lane geometry, so this comparison cannot isolate the filter cost.
- Hough detection took 1.938 ms of the 3.758 ms average processing time with EMA enabled, about **52%**. It is a useful first profiling target.
- All frames produced valid geometry. The clip had no reference labels for measuring lane accuracy.

## Playback and export

The benchmark excludes rendering and intentional waiting. Interactive playback targets 25 FPS. Separate FramePacer sessions averaged 25.004 and 22.252 FPS. The latter recorded a 1,100 ms maximum scheduling delay and one resynchronization. A mean close to target can hide uneven frame delivery.

All four silent MP4 exports decoded to 221 frames at 25 FPS, lasting 8.84 seconds each. Export time excludes verification. Each row is a single run.

| Mode | Output | Export time | Export FPS | Size |
|---|---|---:|---:|---:|
| lane | 1280 × 720 | 3.204 s | 68.97 | 4.09 MiB |
| analysis | 1280 × 720 | 3.025 s | 73.06 | 4.94 MiB |
| full | 1280 × 720 | 3.136 s | 70.47 | 5.26 MiB |
| compare | 2560 × 720 | 5.165 s | 42.79 | 8.48 MiB |

## Türkçe özet

Aynı 221 karelik klip iki ısınma turundan sonra 20 kez ölçüldü. EMA açıkken video çözme dahil ortalama hız **210,46 FPS** oldu. Bu ölçümde pencere çizimi ve oynatma beklemesi yoktu. Etkileşimli oynatmanın hedefi 25 FPS. İki ayrı oynatma oturumunda 25,004 ve 22,252 FPS ölçüldü.

EMA ile kareler arasındaki ortalama sapma değişimi **%60,82** azaldı. Bu sonuç şerit algılama doğruluğunu ölçmez. İşlem süresindeki 0,028 ms fark, turlar arasındaki dalgalanmaya göre küçük kaldı. Dört MP4 çıktısının da 221 karesi tekrar okunabildi.
