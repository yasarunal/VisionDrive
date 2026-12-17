#pragma once

#include <filesystem>
#include <string>
#include <cstdint>
#include <cmath>

#include "VideoExportConfig.h"
#include "PerformanceMetrics.h"

struct VideoExportResult
{
    // ========================================
    // Export Status
    // ========================================

    bool successful = false;

    std::string errorMessage;

    // ========================================
    // File Information
    // ========================================

    std::filesystem::path inputPath;

    std::filesystem::path outputPath;

    std::uintmax_t fileSizeBytes = 0;

    std::string codec;

    // ========================================
    // Export Mode
    // ========================================

    VideoExportMode mode =
        VideoExportMode::FULL_TELEMETRY;

    // ========================================
    // Input Video Information
    // ========================================

    int inputWidth = 0;

    int inputHeight = 0;

    double sourceFPS = 0.0;

    std::int64_t sourceFrames = 0;

    // ========================================
    // Output Video Information
    // ========================================

    int outputWidth = 0;

    int outputHeight = 0;

    double outputFPS = 0.0;

    std::int64_t expectedFrames = 0;

    std::int64_t exportedFrames = 0;

    // ========================================
    // Detection Statistics
    // ========================================

    std::int64_t validFrames = 0;

    std::int64_t invalidFrames = 0;

    // ========================================
    // Export Timing
    // ========================================

    double elapsedSeconds = 0.0;

    double totalEncodingTimeMs = 0.0;

    // ========================================
    // EMA Configuration
    // ========================================

    bool smoothingEnabled = false;

    double smoothingAlpha = 0.0;

    // ========================================
    // Output Validation
    // ========================================

    bool validationPerformed = false;

    bool validationPassed = false;

    std::int64_t verifiedFrames = 0;

    int verifiedWidth = 0;

    int verifiedHeight = 0;

    double verifiedFPS = 0.0;

    // ========================================
    // Performance Statistics
    // ========================================

    PerformanceMetrics metrics{};

    // ========================================
    // Output Duration
    // ========================================

    double getOutputDurationSeconds() const
    {
        if (!std::isfinite(outputFPS) ||
            outputFPS <= 0.0 ||
            exportedFrames <= 0)
        {
            return 0.0;
        }

        return static_cast<double>(
            exportedFrames
        ) / outputFPS;
    }

    // ========================================
    // Export Processing Speed
    // ========================================

    double getExportFPS() const
    {
        if (!std::isfinite(elapsedSeconds) ||
            elapsedSeconds <= 0.0 ||
            exportedFrames <= 0)
        {
            return 0.0;
        }

        return static_cast<double>(
            exportedFrames
        ) / elapsedSeconds;
    }

    // ========================================
    // Real-Time Factor
    // ========================================

    double getRealtimeFactor() const
    {
        if (!std::isfinite(outputFPS) ||
            outputFPS <= 0.0)
        {
            return 0.0;
        }

        return getExportFPS() / outputFPS;
    }

    // ========================================
    // Average Export Time Per Frame
    // ========================================

    double getAverageFrameTimeMs() const
    {
        if (exportedFrames <= 0 ||
            !std::isfinite(elapsedSeconds) ||
            elapsedSeconds <= 0.0)
        {
            return 0.0;
        }

        return (
            elapsedSeconds * 1000.0
        ) / static_cast<double>(
            exportedFrames
        );
    }

    // ========================================
    // Average Encoding Time
    // ========================================

    double getAverageEncodingTimeMs() const
    {
        if (exportedFrames <= 0 ||
            !std::isfinite(totalEncodingTimeMs) ||
            totalEncodingTimeMs < 0.0)
        {
            return 0.0;
        }

        return totalEncodingTimeMs /
            static_cast<double>(exportedFrames);
    }

    // ========================================
    // File Size in MiB
    // ========================================

    double getFileSizeMiB() const
    {
        return static_cast<double>(
            fileSizeBytes
        ) / (1024.0 * 1024.0);
    }

    // ========================================
    // Average Output Bitrate
    // ========================================

    double getAverageBitrateMbps() const
    {
        const double duration =
            getOutputDurationSeconds();

        if (duration <= 0.0)
        {
            return 0.0;
        }

        return (
            static_cast<double>(fileSizeBytes) * 8.0
        ) / (duration * 1000000.0);
    }

    // ========================================
    // Detection Rate
    // ========================================

    double getDetectionRate() const
    {
        if (exportedFrames <= 0)
        {
            return 0.0;
        }

        return (
            static_cast<double>(validFrames) /
            static_cast<double>(exportedFrames)
        ) * 100.0;
    }

    // ========================================
    // Export Completion Percentage
    // ========================================

    double getCompletionPercentage() const
    {
        if (expectedFrames <= 0)
        {
            return 0.0;
        }

        return (
            static_cast<double>(exportedFrames) /
            static_cast<double>(expectedFrames)
        ) * 100.0;
    }

    // ========================================
    // Frame Count Validation
    // ========================================

    bool hasMatchingFrameCount() const
    {
        return expectedFrames > 0 &&
               exportedFrames == expectedFrames;
    }

    // ========================================
    // Resolution Validation
    // ========================================

    bool hasMatchingResolution() const
    {
        return validationPerformed &&
               outputWidth > 0 &&
               outputHeight > 0 &&
               verifiedWidth == outputWidth &&
               verifiedHeight == outputHeight;
    }

    // ========================================
    // FPS Validation
    // ========================================

    bool hasMatchingFPS(
        double tolerance = 0.01
    ) const
    {
        return validationPerformed &&
               std::isfinite(outputFPS) &&
               std::isfinite(verifiedFPS) &&
               outputFPS > 0.0 &&
               verifiedFPS > 0.0 &&
               std::abs(
                   outputFPS - verifiedFPS
               ) <= tolerance;
    }

    // ========================================
    // Complete Result Validation
    // ========================================

    bool isValid() const
    {
        if (!successful ||
            outputPath.empty() ||
            fileSizeBytes == 0 ||
            exportedFrames <= 0 ||
            outputWidth <= 0 ||
            outputHeight <= 0 ||
            !std::isfinite(outputFPS) ||
            outputFPS <= 0.0 ||
            !std::isfinite(elapsedSeconds) ||
            elapsedSeconds <= 0.0)
        {
            return false;
        }

        if (validFrames < 0 ||
            invalidFrames < 0 ||
            validFrames + invalidFrames !=
                exportedFrames)
        {
            return false;
        }

        if (expectedFrames > 0 &&
            !hasMatchingFrameCount())
        {
            return false;
        }

        if (validationPerformed)
        {
            return validationPassed &&
                   verifiedFrames == exportedFrames &&
                   hasMatchingResolution() &&
                   hasMatchingFPS();
        }

        return true;
    }

    // ========================================
    // Reset Result
    // ========================================

    void reset()
    {
        *this = VideoExportResult{};
    }
};