#pragma once

#include <cstdint>
#include <string>
#include <cmath>

#include "PerformanceMetrics.h"

struct BenchmarkResult
{
    // ========================================
    // Benchmark Identification
    // ========================================

    int iteration = 0;

    int executionOrder = 0;

    bool warmup = false;

    // ========================================
    // Scenario Configuration
    // ========================================

    bool smoothingEnabled = false;

    double smoothingAlpha = 0.0;

    // ========================================
    // Video Information
    // ========================================

    int videoWidth = 0;

    int videoHeight = 0;

    double sourceFPS = 0.0;

    std::int64_t processedFrames = 0;

    // ========================================
    // Execution Timing
    // ========================================

    double elapsedSeconds = 0.0;

    // ========================================
    // Performance Statistics
    // ========================================

    PerformanceMetrics metrics{};

    // ========================================
    // Execution Status
    // ========================================

    bool successful = false;

    std::string errorMessage;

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
    // Overall Execution FPS
    // ========================================

    double getExecutionFPS() const
    {
        if (!std::isfinite(elapsedSeconds) ||
            elapsedSeconds <= 0.0 ||
            processedFrames <= 0)
        {
            return 0.0;
        }

        return static_cast<double>(
            processedFrames
        ) / elapsedSeconds;
    }

    // ========================================
    // Average Execution Time Per Frame
    // ========================================

    double getAverageExecutionTimeMs() const
    {
        if (!std::isfinite(elapsedSeconds) ||
            elapsedSeconds <= 0.0 ||
            processedFrames <= 0)
        {
            return 0.0;
        }

        return (
            elapsedSeconds * 1000.0
        ) / static_cast<double>(
            processedFrames
        );
    }

    // ========================================
    // Real-Time Performance Factor
    // ========================================

    double getRealtimeFactor() const
    {
        if (!std::isfinite(sourceFPS) ||
            sourceFPS <= 0.0)
        {
            return 0.0;
        }

        return getExecutionFPS() / sourceFPS;
    }

    // ========================================
    // Real-Time Capability
    // ========================================

    bool meetsAverageRealtimeTarget() const
    {
        return successful &&
               getRealtimeFactor() >= 1.0;
    }

    // ========================================
    // Result Validation
    // ========================================

    bool isValid() const
    {
        return successful &&
               processedFrames > 0 &&
               std::isfinite(elapsedSeconds) &&
               elapsedSeconds > 0.0 &&
               metrics.hasData() &&
               metrics.totalFrames == processedFrames;
    }

    // ========================================
    // Statistical Analysis Eligibility
    // ========================================

    bool isMeasuredRun() const
    {
        return isValid() && !warmup;
    }

    // ========================================
    // Reset Result
    // ========================================

    void reset()
    {
        *this = BenchmarkResult{};
    }
};