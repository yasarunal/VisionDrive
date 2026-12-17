#pragma once

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "BenchmarkResult.h"

// ========================================
// Statistical Distribution
// ========================================

struct BenchmarkStatistics
{
    double mean = 0.0;

    double minimum = 0.0;

    double maximum = 0.0;

    double median = 0.0;

    double standardDeviation = 0.0;

    double p95 = 0.0;

    double p99 = 0.0;

    std::size_t sampleCount = 0;

    bool hasData() const
    {
        return sampleCount > 0;
    }

    double getRange() const
    {
        return maximum - minimum;
    }

    double getCoefficientOfVariation() const
    {
        if (!std::isfinite(mean) ||
            !std::isfinite(standardDeviation) ||
            mean <= 0.0)
        {
            return 0.0;
        }

        return (
            standardDeviation / mean
        ) * 100.0;
    }

    void reset()
    {
        *this = BenchmarkStatistics{};
    }
};

// ========================================
// Single Scenario Summary
// ========================================

struct BenchmarkScenarioSummary
{
    // Scenario information

    bool smoothingEnabled = false;

    double smoothingAlpha = 0.0;

    double sourceFPS = 0.0;

    // Execution information

    int successfulRuns = 0;

    int failedRuns = 0;

    int warmupRuns = 0;

    std::int64_t totalProcessedFrames = 0;

    double totalElapsedSeconds = 0.0;

    // FPS statistics

    BenchmarkStatistics executionFPS;

    BenchmarkStatistics processingFPS;

    BenchmarkStatistics frameThroughputFPS;

    BenchmarkStatistics realtimeFactor;

    // Latency statistics

    BenchmarkStatistics processingTimeMs;

    BenchmarkStatistics frameTimeMs;

    BenchmarkStatistics executionTimeMs;

    BenchmarkStatistics p95ProcessingTimeMs;

    BenchmarkStatistics p99ProcessingTimeMs;

    // Algorithm profiling

    BenchmarkStatistics decodeTimeMs;

    BenchmarkStatistics resizeTimeMs;

    BenchmarkStatistics grayscaleTimeMs;

    BenchmarkStatistics gaussianBlurTimeMs;

    BenchmarkStatistics cannyTimeMs;

    BenchmarkStatistics roiTimeMs;

    BenchmarkStatistics houghTimeMs;

    BenchmarkStatistics classificationTimeMs;

    BenchmarkStatistics laneCalculationTimeMs;

    BenchmarkStatistics smoothingTimeMs;

    BenchmarkStatistics analysisTimeMs;

    // Detection statistics

    BenchmarkStatistics detectionRate;

    BenchmarkStatistics detectedLines;

    // Stability statistics

    BenchmarkStatistics rawVariationPixels;

    BenchmarkStatistics smoothedVariationPixels;

    BenchmarkStatistics smoothingReductionPercent;

    // Frame budget statistics

    BenchmarkStatistics overBudgetPercentage;

    std::int64_t totalOverBudgetFrames = 0;

    // ========================================
    // Scenario Name
    // ========================================

    std::string getScenarioName() const
    {
        return smoothingEnabled
            ? "EMA_ON"
            : "EMA_OFF";
    }

    // ========================================
    // Data Validation
    // ========================================

    bool hasData() const
    {
        return successfulRuns > 0 &&
               totalProcessedFrames > 0 &&
               executionFPS.hasData();
    }

    // ========================================
    // Overall FPS
    // ========================================

    double getOverallFPS() const
    {
        if (!std::isfinite(totalElapsedSeconds) ||
            totalElapsedSeconds <= 0.0 ||
            totalProcessedFrames <= 0)
        {
            return 0.0;
        }

        return static_cast<double>(
            totalProcessedFrames
        ) / totalElapsedSeconds;
    }

    // ========================================
    // Overall Frame Budget Violation Rate
    // ========================================

    double getOverallOverBudgetRate() const
    {
        if (totalProcessedFrames <= 0)
        {
            return 0.0;
        }

        return (
            static_cast<double>(totalOverBudgetFrames) /
            static_cast<double>(totalProcessedFrames)
        ) * 100.0;
    }

    // ========================================
    // Reset
    // ========================================

    void reset()
    {
        *this = BenchmarkScenarioSummary{};
    }
};

// ========================================
// Complete Benchmark Summary
// ========================================

struct BenchmarkSummary
{
    // Individual benchmark results

    std::vector<BenchmarkResult> results;

    // Scenario summaries

    BenchmarkScenarioSummary emaEnabled;

    BenchmarkScenarioSummary emaDisabled;

    // Execution information

    int totalRuns = 0;

    int successfulRuns = 0;

    int failedRuns = 0;

    int warmupRuns = 0;

    std::int64_t totalMeasuredFrames = 0;

    double totalBenchmarkSeconds = 0.0;

    // ========================================
    // Initialization
    // ========================================

    BenchmarkSummary()
    {
        emaEnabled.smoothingEnabled = true;

        emaDisabled.smoothingEnabled = false;
    }

    // ========================================
    // Comparison Availability
    // ========================================

    bool canCompareScenarios() const
    {
        return emaEnabled.hasData() &&
               emaDisabled.hasData();
    }

    // ========================================
    // EMA Processing Overhead
    // ========================================

    double getEMAOverheadPercent() const
    {
        if (!canCompareScenarios())
        {
            return 0.0;
        }

        const double baseline =
            emaDisabled.processingTimeMs.mean;

        const double filtered =
            emaEnabled.processingTimeMs.mean;

        if (!std::isfinite(baseline) ||
            !std::isfinite(filtered) ||
            baseline <= 0.0)
        {
            return 0.0;
        }

        return (
            (filtered - baseline) / baseline
        ) * 100.0;
    }

    // ========================================
    // Execution FPS Difference
    // ========================================

    double getFPSDifferencePercent() const
    {
        if (!canCompareScenarios())
        {
            return 0.0;
        }

        const double baseline =
            emaDisabled.executionFPS.mean;

        const double filtered =
            emaEnabled.executionFPS.mean;

        if (!std::isfinite(baseline) ||
            !std::isfinite(filtered) ||
            baseline <= 0.0)
        {
            return 0.0;
        }

        return (
            (filtered - baseline) / baseline
        ) * 100.0;
    }

    // ========================================
    // Stability Improvement
    // ========================================

    double getStabilityImprovementPercent() const
    {
        if (!canCompareScenarios())
        {
            return 0.0;
        }

        const double rawVariation =
            emaDisabled.rawVariationPixels.mean;

        const double smoothVariation =
            emaEnabled.smoothedVariationPixels.mean;

        if (!std::isfinite(rawVariation) ||
            !std::isfinite(smoothVariation) ||
            rawVariation <= 0.0)
        {
            return 0.0;
        }

        return (
            (rawVariation - smoothVariation) /
            rawVariation
        ) * 100.0;
    }

    // ========================================
    // Result Validation
    // ========================================

    bool hasData() const
    {
        return emaEnabled.hasData() ||
               emaDisabled.hasData();
    }

    // ========================================
    // Reset
    // ========================================

    void reset()
    {
        *this = BenchmarkSummary{};
    }
};