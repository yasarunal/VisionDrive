#pragma once

#include <filesystem>
#include <cstddef>
#include <cmath>
#include <stdexcept>

struct BenchmarkConfig
{
    // ========================================
    // Input Configuration
    // ========================================

    std::filesystem::path videoPath =
        "assets/videos/road.mp4";

    // ========================================
    // Output Configuration
    // ========================================

    std::filesystem::path outputDirectory =
        "outputs/benchmarks";

    bool exportCSV = true;

    bool exportSummary = true;

    // ========================================
    // Benchmark Configuration
    // ========================================

    int iterations = 10;

    int warmupIterations = 1;

    // Zero means process the entire video

    int maxFrames = 0;

    // ========================================
    // EMA Configuration
    // ========================================

    bool benchmarkWithEMA = true;

    bool benchmarkWithoutEMA = true;

    double smoothingAlpha = 0.35;

    // ========================================
    // Execution Configuration
    // ========================================

    bool alternateExecutionOrder = true;

    bool verbose = true;

    // ========================================
    // Configuration Validation
    // ========================================

    void validate() const
    {
        if (videoPath.empty())
        {
            throw std::invalid_argument(
                "Benchmark video path cannot be empty."
            );
        }

        if (outputDirectory.empty())
        {
            throw std::invalid_argument(
                "Benchmark output directory cannot be empty."
            );
        }

        if (iterations <= 0)
        {
            throw std::invalid_argument(
                "Benchmark iterations must be positive."
            );
        }

        if (warmupIterations < 0)
        {
            throw std::invalid_argument(
                "Warmup iterations cannot be negative."
            );
        }

        if (maxFrames < 0)
        {
            throw std::invalid_argument(
                "Maximum frame count cannot be negative."
            );
        }

        if (!benchmarkWithEMA &&
            !benchmarkWithoutEMA)
        {
            throw std::invalid_argument(
                "At least one benchmark scenario must be enabled."
            );
        }

        if (!std::isfinite(smoothingAlpha) ||
            smoothingAlpha <= 0.0 ||
            smoothingAlpha > 1.0)
        {
            throw std::invalid_argument(
                "Smoothing alpha must be in range (0, 1]."
            );
        }
    }

    // ========================================
    // Scenario Information
    // ========================================

    int getScenarioCount() const
    {
        int count = 0;

        if (benchmarkWithEMA)
        {
            count++;
        }

        if (benchmarkWithoutEMA)
        {
            count++;
        }

        return count;
    }

    // ========================================
    // Total Measured Runs
    // ========================================

    std::size_t getTotalMeasuredRuns() const
    {
        validate();

        return static_cast<std::size_t>(
            iterations
        ) * getScenarioCount();
    }

    // ========================================
    // Total Warmup Runs
    // ========================================

    std::size_t getTotalWarmupRuns() const
    {
        validate();

        return static_cast<std::size_t>(
            warmupIterations
        ) * getScenarioCount();
    }

    // ========================================
    // Total Execution Count
    // ========================================

    std::size_t getTotalRuns() const
    {
        return getTotalMeasuredRuns() +
               getTotalWarmupRuns();
    }
};