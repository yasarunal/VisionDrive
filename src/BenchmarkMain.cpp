#include <iostream>
#include <iomanip>
#include <exception>
#include <filesystem>
#include <chrono>

#include <opencv2/core.hpp>

#include "BenchmarkConfig.h"
#include "BenchmarkEngine.h"
#include "BenchmarkSummary.h"

using namespace std;

namespace fs = std::filesystem;

// ========================================
// Application Banner
// ========================================

void printBanner()
{
    cout << endl;

    cout << "============================================" << endl;
    cout << "          VISIONDRIVE BENCHMARK ENGINE      " << endl;
    cout << "                    v0.3.1                  " << endl;
    cout << "============================================" << endl;

    cout << endl;
}

// ========================================
// Environment Information
// ========================================

void printEnvironmentInfo()
{
    cout << "============= ENVIRONMENT ==================" << endl;

    cout << "OpenCV Version       : "
         << CV_VERSION << endl;

    cout << "C++ Standard         : "
         << __cplusplus << endl;

#ifdef __GNUC__

    cout << "GCC Version          : "
         << __GNUC__ << "."
         << __GNUC_MINOR__ << "."
         << __GNUC_PATCHLEVEL__ << endl;

#endif

    cout << "Logical CPUs         : "
         << cv::getNumberOfCPUs() << endl;

    cout << "OpenCV Threads       : "
         << cv::getNumThreads() << endl;

    cout << "OpenCV Optimization  : "
         << (cv::useOptimized() ? "ON" : "OFF")
         << endl;

#ifdef NDEBUG

    cout << "Assertions           : Disabled" << endl;

#else

    cout << "Assertions           : Enabled" << endl;

#endif

    cout << "Working Directory    : "
         << fs::current_path().string()
         << endl;

    cout << "============================================" << endl;

    cout << endl;
}

// ========================================
// Benchmark Configuration
// ========================================

BenchmarkConfig createBenchmarkConfig()
{
    BenchmarkConfig config;

    config.videoPath =
        "assets/videos/road.mp4";

    config.outputDirectory =
        "outputs/benchmarks";

    config.iterations = 10;

    config.warmupIterations = 1;

    config.maxFrames = 0;

    config.benchmarkWithEMA = true;

    config.benchmarkWithoutEMA = true;

    config.smoothingAlpha = 0.35;

    config.alternateExecutionOrder = true;

    config.exportCSV = true;

    config.exportSummary = true;

    config.verbose = true;

    config.validate();

    return config;
}

// ========================================
// Final Benchmark Results
// ========================================

void printFinalResults(
    const BenchmarkSummary& summary,
    double elapsedSeconds
)
{
    cout << fixed << setprecision(3);

    cout << endl;

    cout << "============================================" << endl;
    cout << "          BENCHMARK FINAL RESULTS           " << endl;
    cout << "============================================" << endl;

    cout << "Total Runs           : "
         << summary.totalRuns << endl;

    cout << "Warmup Runs          : "
         << summary.warmupRuns << endl;

    cout << "Successful Runs      : "
         << summary.successfulRuns << endl;

    cout << "Failed Runs          : "
         << summary.failedRuns << endl;

    cout << "Measured Frames      : "
         << summary.totalMeasuredFrames << endl;

    cout << "Wall Clock Time      : "
         << elapsedSeconds << " s" << endl;

    cout << endl;

    // EMA OFF

    if (summary.emaDisabled.hasData())
    {
        const auto& off = summary.emaDisabled;

        cout << "--------------- EMA OFF --------------------" << endl;

        cout << "Execution FPS        : "
             << off.executionFPS.mean << endl;

        cout << "Processing FPS       : "
             << off.processingFPS.mean << endl;

        cout << "Processing Time      : "
             << off.processingTimeMs.mean
             << " ms" << endl;

        cout << "FPS Standard Dev     : "
             << off.executionFPS.standardDeviation
             << endl;

        cout << "FPS Variation        : "
             << off.executionFPS.getCoefficientOfVariation()
             << " %" << endl;

        cout << "Real-Time Factor     : "
             << off.realtimeFactor.mean
             << "x" << endl;

        cout << "Detection Rate       : "
             << off.detectionRate.mean
             << " %" << endl;

        cout << endl;
    }

    // EMA ON

    if (summary.emaEnabled.hasData())
    {
        const auto& on = summary.emaEnabled;

        cout << "--------------- EMA ON ---------------------" << endl;

        cout << "Execution FPS        : "
             << on.executionFPS.mean << endl;

        cout << "Processing FPS       : "
             << on.processingFPS.mean << endl;

        cout << "Processing Time      : "
             << on.processingTimeMs.mean
             << " ms" << endl;

        cout << "FPS Standard Dev     : "
             << on.executionFPS.standardDeviation
             << endl;

        cout << "FPS Variation        : "
             << on.executionFPS.getCoefficientOfVariation()
             << " %" << endl;

        cout << "Real-Time Factor     : "
             << on.realtimeFactor.mean
             << "x" << endl;

        cout << "Detection Rate       : "
             << on.detectionRate.mean
             << " %" << endl;

        cout << endl;
    }

    // Scenario comparison

    if (summary.canCompareScenarios() &&
        summary.failedRuns == 0 &&
        summary.emaEnabled.successfulRuns ==
            summary.emaDisabled.successfulRuns &&
        summary.emaEnabled.totalProcessedFrames ==
            summary.emaDisabled.totalProcessedFrames)
    {
        cout << "------------- COMPARISON -------------------" << endl;

        cout << "EMA Overhead         : "
             << summary.getEMAOverheadPercent()
             << " %" << endl;

        cout << "FPS Difference       : "
             << summary.getFPSDifferencePercent()
             << " %" << endl;

        if (summary.emaDisabled.rawVariationPixels.mean > 0.0 &&
            summary.emaEnabled.smoothedVariationPixels.hasData())
        {
            cout << "Stability Improvement: "
                 << summary.getStabilityImprovementPercent()
                 << " %" << endl;
        }
        else
        {
            cout << "Stability Improvement: N/A" << endl;
        }
    }

    cout << "============================================" << endl;
    cout << endl;
}

// ========================================
// Main Application
// ========================================

int main()
{
    try
    {
        printBanner();

        printEnvironmentInfo();

        BenchmarkConfig config =
            createBenchmarkConfig();

        // Validate input video

        if (!fs::is_regular_file(config.videoPath))
        {
            cerr << "Input video not found: "
                 << config.videoPath.string()
                 << endl;

            return 1;
        }

        // Create benchmark engine

        BenchmarkEngine engine(config);

        cout << "Starting benchmark..." << endl;
        cout << endl;

        // Start complete execution timer

        const auto startTime =
            chrono::steady_clock::now();

        // Execute benchmark

        const BenchmarkSummary summary =
            engine.run();

        // Stop complete execution timer

        const auto endTime =
            chrono::steady_clock::now();

        const double elapsedSeconds =
            chrono::duration<double>(
                endTime - startTime
            ).count();

        // Print results

        printFinalResults(
            summary,
            elapsedSeconds
        );

        // Validate benchmark results

        if (!summary.hasData())
        {
            cerr << "Benchmark produced no valid results."
                 << endl;

            return 1;
        }

        if (summary.failedRuns > 0)
        {
            cerr << "Benchmark completed with failures."
                 << endl;

            return 1;
        }

        cout << "Benchmark completed successfully."
             << endl;

        cout << "Output directory: "
             << config.outputDirectory.string()
             << endl;

        return 0;
    }

    catch (const cv::Exception& error)
    {
        cerr << "OpenCV Error: "
             << error.what()
             << endl;

        return 1;
    }

    catch (const exception& error)
    {
        cerr << "Benchmark Error: "
             << error.what()
             << endl;

        return 1;
    }
}