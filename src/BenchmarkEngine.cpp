#include "BenchmarkEngine.h"
#include "ImageProcessor.h"
#include "LaneAnalyzer.h"
#include "LaneAnalysis.h"
#include "LaneDetector.h"
#include "LaneSmoother.h"
#include "PerformanceTimer.h"
#include "VideoEngine.h"
#include "VideoInfo.h"

#include <opencv2/core.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <numeric>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace fs = std::filesystem;

namespace {
using Clock = std::chrono::steady_clock;

double secondsSince(Clock::time_point start)
{
    return std::chrono::duration<double>(Clock::now() - start).count();
}

void writeFile(const fs::path& path, const std::string& text)
{
    std::ofstream out;
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.open(path);
    out << text;
    out.close();
}

std::string quotedField(const std::string& value)
{
    std::string out(1, '"');
    for (char c : value) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + '"';
}

void describe(std::ostream& out, const BenchmarkScenarioSummary& s)
{
    out << "\n[" << s.getScenarioName() << "]\n"
        << "Measured OK / failed / warmups: " << s.successfulRuns << " / "
        << s.failedRuns << " / " << s.warmupRuns << '\n';
    if (!s.hasData()) {
        out << "No valid measurements.\n";
        return;
    }
    out << "Measured frames: " << s.totalProcessedFrames
        << "\nOverall execution FPS: " << s.getOverallFPS()
        << "\nOver budget (%): " << s.getOverallOverBudgetRate()
        << "\nDistribution across runs (one sample per run)\n"
        << "metric,n,mean,min,max,median,population_sd,p95,p99\n";
    auto row = [&](const char* label, const BenchmarkStatistics& v) {
        if (v.hasData())
            out << label << ',' << v.sampleCount << ',' << v.mean << ',' << v.minimum
                << ',' << v.maximum << ',' << v.median << ',' << v.standardDeviation
                << ',' << v.p95 << ',' << v.p99 << '\n';
    };
    row("execution_fps", s.executionFPS);
    row("processing_fps", s.processingFPS);
    row("frame_throughput_fps", s.frameThroughputFPS);
    row("realtime_factor", s.realtimeFactor);
    row("processing_ms", s.processingTimeMs);
    row("frame_ms", s.frameTimeMs);
    row("execution_ms_per_frame", s.executionTimeMs);
    row("per_run_frame_p95_ms", s.p95ProcessingTimeMs);
    row("per_run_frame_p99_ms", s.p99ProcessingTimeMs);
    row("decode_ms", s.decodeTimeMs);
    row("resize_ms", s.resizeTimeMs);
    row("grayscale_ms", s.grayscaleTimeMs);
    row("blur_ms", s.gaussianBlurTimeMs);
    row("canny_ms", s.cannyTimeMs);
    row("roi_ms", s.roiTimeMs);
    row("hough_ms", s.houghTimeMs);
    row("classification_ms", s.classificationTimeMs);
    row("lane_calculation_ms", s.laneCalculationTimeMs);
    row("ema_ms", s.smoothingTimeMs);
    row("analysis_ms", s.analysisTimeMs);
    row("valid_percent", s.detectionRate);
    row("lines", s.detectedLines);
    row("raw_variation_px", s.rawVariationPixels);
    row("filtered_variation_px", s.smoothedVariationPixels);
    row("variation_reduction_percent", s.smoothingReductionPercent);
    row("over_budget_percent", s.overBudgetPercentage);
}

void compare(std::ostream& out, const BenchmarkSummary& s)
{
    out << "\n[EMA ON vs OFF]\n";
    if (!s.canCompareScenarios() || s.failedRuns ||
        s.emaEnabled.successfulRuns != s.emaDisabled.successfulRuns ||
        s.emaEnabled.totalProcessedFrames != s.emaDisabled.totalProcessedFrames ||
        s.emaEnabled.sourceFPS != s.emaDisabled.sourceFPS ||
        s.emaDisabled.processingTimeMs.mean <= 0 || s.emaDisabled.executionFPS.mean <= 0) {
        out << "Comparison unavailable: need two complete, comparable scenarios.\n";
        return;
    }
    out << "Processing time change (%): " << s.getEMAOverheadPercent()
        << "\nExecution FPS change (%): " << s.getFPSDifferencePercent()
        << "\nVariation reduction (%): ";
    if (s.emaDisabled.rawVariationPixels.mean > 0 &&
        s.emaEnabled.smoothedVariationPixels.hasData())
        out << s.getStabilityImprovementPercent();
    else out << "N/A";
    out << '\n';
}
} // namespace

BenchmarkEngine::BenchmarkEngine(const BenchmarkConfig& c) : config(c)
{
    config.validate();
}

void BenchmarkEngine::setConfig(const BenchmarkConfig& c)
{
    c.validate();
    config = c;
}

const BenchmarkConfig& BenchmarkEngine::getConfig() const { return config; }

Config BenchmarkEngine::createProcessingConfig(bool enabled) const
{
    // Keep the road.mp4 ROI aligned with VideoPlayback.
    Config c{};
    c.roiBottomLeftX = 0.12;
    c.roiTopLeftX = 0.465;
    c.roiTopRightX = 0.55;
    c.roiBottomRightX = 0.95;
    c.roiTopY = 0.60;
    c.roiBottomY = 0.92;
    c.smoothingEnabled = enabled;
    c.smoothingAlpha = config.smoothingAlpha;
    return c;
}

std::vector<bool> BenchmarkEngine::createScenarioOrder(int iteration) const
{
    std::vector<bool> order;
    if (config.benchmarkWithoutEMA) order.push_back(false);
    if (config.benchmarkWithEMA) order.push_back(true);
    if (config.alternateExecutionOrder && iteration % 2 == 0)
        std::reverse(order.begin(), order.end());
    return order;
}

BenchmarkResult BenchmarkEngine::runSingleBenchmark(
    bool enabled, int iteration, int executionOrder, bool warmup) const
{
    BenchmarkResult r{};
    r.iteration = iteration;
    r.executionOrder = executionOrder;
    r.warmup = warmup;
    r.smoothingEnabled = enabled;
    r.smoothingAlpha = enabled ? config.smoothingAlpha : 0.0;
    try {
        Config c = createProcessingConfig(enabled);
        ImageProcessor processor(c);
        LaneDetector detector(c);
        LaneAnalyzer analyzer;
        std::optional<LaneSmoother> leftEMA, rightEMA;
        if (enabled) {
            leftEMA.emplace(c.smoothingAlpha);
            rightEMA.emplace(c.smoothingAlpha);
        }

        VideoEngine video;
        if (!video.open(config.videoPath.string()))
            throw std::runtime_error("Cannot open input video.");
        const auto& info = video.getVideoInfo();
        r.videoWidth = info.width;
        r.videoHeight = info.height;
        r.sourceFPS = info.fps;
        if (!std::isfinite(r.sourceFPS) || r.sourceFPS <= 0)
            throw std::runtime_error("Invalid video FPS.");

        PerformanceMonitor monitor(r.sourceFPS);
        std::int64_t expected = info.totalFrames;
        if (config.maxFrames > 0 && expected > config.maxFrames)
            expected = config.maxFrames;
        if (expected > 0) monitor.reserve(static_cast<std::size_t>(expected));

        cv::Mat mask;
        // Time decoding and analysis only. No GUI, pacing, file export or logging.
        const auto start = Clock::now();
        while (!config.maxFrames || r.processedFrames < config.maxFrames) {
            FrameMetrics m{};
            PerformanceTimer timer;
            timer.start();
            cv::Mat frame, resized, gray, blurred, edges, roi;
            bool decoded = false;
            m.decodeTimeMs = PerformanceTimer::measure([&] {
                decoded = video.readFrame(frame);
            });
            if (!decoded) break;
            if (frame.empty()) throw std::runtime_error("Empty decoded frame.");
            m.frameIndex = r.processedFrames;
            m.timestampSeconds = m.frameIndex / r.sourceFPS;
            m.smoothingEnabled = enabled;
            m.smoothingAlpha = r.smoothingAlpha;

            m.resizeTimeMs = PerformanceTimer::measure([&] {
                resized = processor.resizeImage(frame);
            });
            m.grayscaleTimeMs = PerformanceTimer::measure([&] {
                gray = processor.convertToGray(resized);
            });
            m.gaussianBlurTimeMs = PerformanceTimer::measure([&] {
                blurred = processor.applyGaussianBlur(gray);
            });
            m.cannyTimeMs = PerformanceTimer::measure([&] {
                edges = processor.detectEdges(blurred);
            });
            m.roiTimeMs = PerformanceTimer::measure([&] {
                if (mask.empty()) mask = detector.createROI(resized);
                roi = detector.applyROI(edges, mask);
            });

            std::vector<cv::Vec4i> lines, left, right;
            m.houghTimeMs = PerformanceTimer::measure([&] {
                lines = detector.detectLines(roi);
            });
            m.classificationTimeMs = PerformanceTimer::measure([&] {
                detector.classifyLines(lines, left, right, resized.cols);
            });
            Lane l{}, rr{};
            m.laneCalculationTimeMs = PerformanceTimer::measure([&] {
                l = detector.calculateLane(left, resized.cols, resized.rows);
                rr = detector.calculateLane(right, resized.cols, resized.rows);
            });
            LaneAnalysis raw{};
            m.analysisTimeMs = PerformanceTimer::measure([&] {
                raw = analyzer.analyze(l, rr, resized.cols);
            });
            LaneAnalysis output = raw;
            if (enabled) {
                m.smoothingTimeMs = PerformanceTimer::measure([&] {
                    if (raw.valid) {
                        l = leftEMA->smooth(l);
                        rr = rightEMA->smooth(rr);
                    } else {
                        leftEMA->reset();
                        rightEMA->reset();
                    }
                });
                if (raw.valid) {
                    m.analysisTimeMs += PerformanceTimer::measure([&] {
                        output = analyzer.analyze(l, rr, resized.cols);
                    });
                }
            }
            m.detectedLines = static_cast<int>(lines.size());
            m.leftLines = static_cast<int>(left.size());
            m.rightLines = static_cast<int>(right.size());
            m.detectionValid = raw.valid && output.valid;
            m.rawOffsetPixels = raw.offsetPixels;
            m.smoothedOffsetPixels = output.offsetPixels;
            m.laneWidthPixels = output.laneWidthPixels;
            m.totalFrameTimeMs = timer.stop();
            monitor.addFrame(m);
            ++r.processedFrames;
        }
        r.elapsedSeconds = secondsSince(start);
        video.close();
        if (!r.processedFrames) throw std::runtime_error("No frames decoded.");
        if (expected > 0 && r.processedFrames != expected)
            throw std::runtime_error("Decoded frame count differs from video metadata or limit.");
        r.metrics = monitor.calculateMetrics();
        r.successful = true;
        if (!r.isValid()) throw std::runtime_error("Invalid run statistics.");
    } catch (const std::exception& ex) {
        r.successful = false;
        r.errorMessage = ex.what();
    }
    return r;
}

double BenchmarkEngine::calculateMean(const std::vector<double>& v) const
{
    return v.empty() ? 0.0 : static_cast<double>(
        std::accumulate(v.begin(), v.end(), 0.0L) / v.size());
}

double BenchmarkEngine::calculatePercentile(const std::vector<double>& sorted,
                                            double p) const
{
    if (sorted.empty()) return 0.0;
    // Linear interpolation at (n - 1) * p / 100.
    const double pos = (sorted.size() - 1) * std::clamp(p, 0.0, 100.0) / 100.0;
    const auto lo = static_cast<std::size_t>(pos);
    const auto hi = std::min(lo + 1, sorted.size() - 1);
    return sorted[lo] + (sorted[hi] - sorted[lo]) * (pos - lo);
}

double BenchmarkEngine::calculateMedian(const std::vector<double>& v) const
{
    return calculatePercentile(v, 50);
}

double BenchmarkEngine::calculateStandardDeviation(
    const std::vector<double>& values, double mean) const
{
    if (values.empty()) return 0;
    long double sum = 0;
    for (double value : values) {
        const long double delta = static_cast<long double>(value) - mean;
        sum += delta * delta;
    }
    return static_cast<double>(std::sqrt(sum / values.size()));
}

BenchmarkStatistics BenchmarkEngine::calculateStatistics(
    const std::vector<double>& values) const
{
    BenchmarkStatistics stats{};
    if (values.empty()) return stats;
    auto sorted = values;
    for (double x : sorted)
        if (!std::isfinite(x)) throw std::invalid_argument("Non-finite benchmark sample.");
    std::sort(sorted.begin(), sorted.end());
    stats.sampleCount = sorted.size();
    stats.mean = calculateMean(sorted);
    stats.minimum = sorted.front();
    stats.maximum = sorted.back();
    stats.median = calculateMedian(sorted);
    stats.standardDeviation = calculateStandardDeviation(sorted, stats.mean);
    stats.p95 = calculatePercentile(sorted, 95);
    stats.p99 = calculatePercentile(sorted, 99);
    return stats;
}

BenchmarkScenarioSummary BenchmarkEngine::calculateScenarioSummary(
    const std::vector<BenchmarkResult>& results, bool enabled) const
{
    BenchmarkScenarioSummary s{};
    s.smoothingEnabled = enabled;
    std::vector<const BenchmarkResult*> valid;
    for (const auto& r : results) {
        if (r.smoothingEnabled != enabled) continue;
        if (r.warmup) { ++s.warmupRuns; continue; }
        if (!r.isMeasuredRun()) { ++s.failedRuns; continue; }
        if (valid.empty()) {
            s.sourceFPS = r.sourceFPS;
            s.smoothingAlpha = r.smoothingAlpha;
        }
        valid.push_back(&r);
        ++s.successfulRuns;
        s.totalProcessedFrames += r.processedFrames;
        s.totalElapsedSeconds += r.elapsedSeconds;
        s.totalOverBudgetFrames += r.metrics.overBudgetFrames;
    }
    auto collect = [&](auto getter, bool pairsOnly = false) {
        std::vector<double> samples;
        for (const auto* r : valid)
            if (!pairsOnly || r->metrics.validFramePairs > 0)
                samples.push_back(getter(*r));
        return calculateStatistics(samples);
    };
    auto metric = [&](double PerformanceMetrics::*field, bool pairsOnly = false) {
        return collect([&](const BenchmarkResult& r) { return r.metrics.*field; }, pairsOnly);
    };
    s.executionFPS = collect([](const auto& r) { return r.getExecutionFPS(); });
    s.realtimeFactor = collect([](const auto& r) { return r.getRealtimeFactor(); });
    s.executionTimeMs = collect([](const auto& r) { return r.getAverageExecutionTimeMs(); });
    s.processingFPS = metric(&PerformanceMetrics::averageProcessingFPS);
    s.frameThroughputFPS = metric(&PerformanceMetrics::averageFPS);
    s.processingTimeMs = metric(&PerformanceMetrics::averageProcessingTimeMs);
    s.frameTimeMs = metric(&PerformanceMetrics::averageFrameTimeMs);
    s.p95ProcessingTimeMs = metric(&PerformanceMetrics::p95ProcessingTimeMs);
    s.p99ProcessingTimeMs = metric(&PerformanceMetrics::p99ProcessingTimeMs);
    s.decodeTimeMs = metric(&PerformanceMetrics::averageDecodeTimeMs);
    s.resizeTimeMs = metric(&PerformanceMetrics::averageResizeTimeMs);
    s.grayscaleTimeMs = metric(&PerformanceMetrics::averageGrayscaleTimeMs);
    s.gaussianBlurTimeMs = metric(&PerformanceMetrics::averageGaussianBlurTimeMs);
    s.cannyTimeMs = metric(&PerformanceMetrics::averageCannyTimeMs);
    s.roiTimeMs = metric(&PerformanceMetrics::averageROITimeMs);
    s.houghTimeMs = metric(&PerformanceMetrics::averageHoughTimeMs);
    s.classificationTimeMs = metric(&PerformanceMetrics::averageClassificationTimeMs);
    s.laneCalculationTimeMs = metric(&PerformanceMetrics::averageLaneCalculationTimeMs);
    s.smoothingTimeMs = metric(&PerformanceMetrics::averageSmoothingTimeMs);
    s.analysisTimeMs = metric(&PerformanceMetrics::averageAnalysisTimeMs);
    s.detectionRate = metric(&PerformanceMetrics::detectionRate);
    s.detectedLines = metric(&PerformanceMetrics::averageDetectedLines);
    s.overBudgetPercentage = metric(&PerformanceMetrics::overBudgetPercentage);
    s.rawVariationPixels = metric(&PerformanceMetrics::averageRawVariationPixels, true);
    if (enabled) {
        s.smoothedVariationPixels = metric(&PerformanceMetrics::averageSmoothedVariationPixels, true);
        s.smoothingReductionPercent = metric(&PerformanceMetrics::smoothingReductionPercent, true);
    }
    return s;
}

void BenchmarkEngine::calculateOverallSummary(BenchmarkSummary& s) const
{
    s.emaEnabled = calculateScenarioSummary(s.results, true);
    s.emaDisabled = calculateScenarioSummary(s.results, false);
    const auto& on = s.emaEnabled;
    const auto& off = s.emaDisabled;
    s.totalRuns = static_cast<int>(s.results.size());
    s.successfulRuns = on.successfulRuns + off.successfulRuns;
    s.failedRuns = on.failedRuns + off.failedRuns;
    s.warmupRuns = on.warmupRuns + off.warmupRuns;
    s.totalMeasuredFrames = on.totalProcessedFrames + off.totalProcessedFrames;
}

BenchmarkSummary BenchmarkEngine::analyzeResults(
    const std::vector<BenchmarkResult>& results) const
{
    BenchmarkSummary s;
    s.results = results;
    calculateOverallSummary(s);
    for (const auto& r : results)
        if (r.elapsedSeconds > 0 && std::isfinite(r.elapsedSeconds))
            s.totalBenchmarkSeconds += r.elapsedSeconds;
    return s;
}

void BenchmarkEngine::runWarmupPhase(BenchmarkSummary& s, int& order) const
{
    for (int i = 0; i < config.warmupIterations; ++i) {
        for (bool enabled : createScenarioOrder(i + 1)) {
            s.results.push_back(runSingleBenchmark(enabled, i + 1, ++order, true));
            const auto& r = s.results.back();
            if (config.verbose) printRunResult(r);
            if (!r.isValid()) throw std::runtime_error("Warm-up failed: " + r.errorMessage);
        }
    }
}

void BenchmarkEngine::runMeasurementPhase(BenchmarkSummary& s, int& order) const
{
    for (int i = 0; i < config.iterations; ++i) {
        for (bool enabled : createScenarioOrder(i + 1)) {
            s.results.push_back(runSingleBenchmark(enabled, i + 1, ++order, false));
            if (config.verbose) printRunResult(s.results.back());
        }
    }
}

BenchmarkSummary BenchmarkEngine::run() const
{
    config.validate();
    if (!fs::is_regular_file(config.videoPath))
        throw std::runtime_error("Video not found: " + config.videoPath.string());
    if (config.getTotalRuns() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::invalid_argument("Too many benchmark runs.");
    if (config.verbose) printConfiguration();
    BenchmarkSummary s;
    int order = 0;
    runWarmupPhase(s, order);
    runMeasurementPhase(s, order);
    s = analyzeResults(s.results);
    if (config.verbose) printSummary(s);
    if (config.exportCSV) {
        const auto path = exportCSV(s);
        if (config.verbose) std::cout << "CSV: " << path << '\n';
    }
    if (config.exportSummary) {
        const auto path = exportSummary(s);
        if (config.verbose) std::cout << "Report: " << path << '\n';
    }
    return s;
}

void BenchmarkEngine::printConfiguration() const
{
    std::cout << "VisionDrive headless benchmark\nInput: " << config.videoPath
              << "\nWarm-ups: " << config.getTotalWarmupRuns()
              << " | Measured runs: " << config.getTotalMeasuredRuns()
              << " | EMA alpha: " << config.smoothingAlpha << std::endl;
}

void BenchmarkEngine::printRunResult(const BenchmarkResult& r) const
{
    std::cout << '[' << r.executionOrder << '/' << config.getTotalRuns() << "] "
              << (r.warmup ? "Warm-up " : "Run ") << r.iteration << " " << r.getScenarioName();
    if (r.isValid())
        std::cout << " | frames " << r.processedFrames << " | FPS " << r.getExecutionFPS()
                  << " | processing ms " << r.metrics.averageProcessingTimeMs;
    else std::cout << " | FAILED: " << r.errorMessage;
    std::cout << std::endl;
}

void BenchmarkEngine::printScenarioSummary(const BenchmarkScenarioSummary& s) const
{
    describe(std::cout, s);
}

void BenchmarkEngine::printComparison(const BenchmarkSummary& s) const
{
    compare(std::cout, s);
}

void BenchmarkEngine::printSummary(const BenchmarkSummary& s) const
{
    std::cout << "\nMeasured frames: " << s.totalMeasuredFrames
              << " | Valid runs: " << s.successfulRuns
              << " | Failed runs: " << s.failedRuns << '\n';
    printScenarioSummary(s.emaDisabled);
    printScenarioSummary(s.emaEnabled);
    printComparison(s);
}

void BenchmarkEngine::ensureOutputDirectory() const
{
    fs::create_directories(config.outputDirectory);
}

std::string BenchmarkEngine::generateTimestamp() const
{
    const auto now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &now) != 0)
#else
    if (!localtime_r(&now, &local))
#endif
        throw std::runtime_error("Cannot read local time.");
    std::ostringstream out;
    out << std::put_time(&local, "%Y%m%d_%H%M%S");
    return out.str();
}

fs::path BenchmarkEngine::generateUniqueFilePath(
    const std::string& prefix, const std::string& extension) const
{
    ensureOutputDirectory();
    const auto stem = prefix + "_" + generateTimestamp();
    auto path = config.outputDirectory / (stem + extension);
    for (std::size_t n = 1; fs::exists(path); ++n)
        path = config.outputDirectory / (stem + "_" + std::to_string(n) + extension);
    return path;
}

std::string BenchmarkEngine::generateCSVHeader() const
{
    return "order,iteration,warmup,scenario,alpha,successful,frames,width,height,source_fps,"
           "elapsed_s,execution_fps,processing_fps,processing_ms,p95_ms,p99_ms,frame_ms,"
           "valid_percent,over_budget_percent,ema_ms,raw_variation_px,filtered_variation_px,error";
}

std::string BenchmarkEngine::generateCSVRow(const BenchmarkResult& r) const
{
    std::ostringstream out;
    out.imbue(std::locale::classic());
    const auto& m = r.metrics;
    out << std::fixed << std::setprecision(6) << r.executionOrder << ',' << r.iteration
        << ',' << r.warmup << ',' << r.getScenarioName() << ',' << r.smoothingAlpha << ','
        << r.isValid() << ',' << r.processedFrames << ',' << r.videoWidth << ',' << r.videoHeight
        << ',' << r.sourceFPS << ',' << r.elapsedSeconds;
    if (r.isValid()) {
        out << ',' << r.getExecutionFPS() << ',' << m.averageProcessingFPS
            << ',' << m.averageProcessingTimeMs << ',' << m.p95ProcessingTimeMs
            << ',' << m.p99ProcessingTimeMs << ',' << m.averageFrameTimeMs
            << ',' << m.detectionRate << ',' << m.overBudgetPercentage
            << ',' << m.averageSmoothingTimeMs << ',';
        if (m.validFramePairs > 0) out << m.averageRawVariationPixels;
        out << ',';
        if (r.smoothingEnabled && m.validFramePairs > 0) out << m.averageSmoothedVariationPixels;
    } else out << std::string(11, ',');
    out << ',' << quotedField(r.errorMessage);
    return out.str();
}

std::string BenchmarkEngine::generateSummaryReport(const BenchmarkSummary& s) const
{
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(6)
        << "VISIONDRIVE HEADLESS BENCHMARK\nInput: " << config.videoPath
        << "\nEMA alpha: " << config.smoothingAlpha
        << "\nAlternate order: " << config.alternateExecutionOrder
        << "\nFrame limit (0 = all): " << config.maxFrames
        << "\nRuns including warm-ups: " << s.totalRuns
        << "\nWarm-ups excluded: " << s.warmupRuns
        << "\nMeasured OK: " << s.successfulRuns << "\nFailed: " << s.failedRuns
        << "\nMeasured frames: " << s.totalMeasuredFrames
        << "\nSum of timed loops including warm-ups (s): " << s.totalBenchmarkSeconds
        << "\nExecution includes decoding. No rendering or playback delay."
        << "\nEMA ON includes a second geometry analysis on valid frames.\n";
    for (const auto& r : s.results)
        if (!r.isValid()) out << "Failed run " << r.executionOrder << ": " << r.errorMessage << '\n';
    describe(out, s.emaDisabled);
    describe(out, s.emaEnabled);
    compare(out, s);
    return out.str();
}

fs::path BenchmarkEngine::exportCSV(const BenchmarkSummary& s) const
{
    if (s.results.empty()) throw std::invalid_argument("No runs to export.");
    std::ostringstream out;
    out << generateCSVHeader() << '\n';
    for (const auto& r : s.results) out << generateCSVRow(r) << '\n';
    const auto path = generateUniqueFilePath("benchmark", ".csv");
    writeFile(path, out.str());
    return path;
}

fs::path BenchmarkEngine::exportSummary(const BenchmarkSummary& s) const
{
    if (s.results.empty()) throw std::invalid_argument("No runs to export.");
    const auto path = generateUniqueFilePath("benchmark", ".txt");
    writeFile(path, generateSummaryReport(s));
    return path;
}
