#pragma once

#include <filesystem>
#include <string>
#include <cmath>
#include <stdexcept>

// ========================================
// Video Export Modes
// ========================================

enum class VideoExportMode
{
    LANE_ONLY,

    LANE_ANALYSIS,

    FULL_TELEMETRY,

    SIDE_BY_SIDE
};

// ========================================
// Video Export Configuration
// ========================================

struct VideoExportConfig
{
    // ========================================
    // Input Configuration
    // ========================================

    std::filesystem::path inputPath =
        "assets/videos/road.mp4";

    // ========================================
    // Output Configuration
    // ========================================

    std::filesystem::path outputDirectory =
        "outputs/videos";

    std::string filePrefix = "VisionDrive";

    std::string fileExtension = ".mp4";

    std::string codec = "mp4v";

    // ========================================
    // Export Mode
    // ========================================

    VideoExportMode mode =
        VideoExportMode::FULL_TELEMETRY;

    // ========================================
    // Resolution Configuration
    // ========================================

    int outputWidth = 1280;

    int outputHeight = 720;

    // ========================================
    // Frame Rate Configuration
    // ========================================

    double fallbackFPS = 25.0;

    // ========================================
    // EMA Configuration
    // ========================================

    bool smoothingEnabled = true;

    double smoothingAlpha = 0.35;

    // ========================================
    // Visualization Configuration
    // ========================================

    bool showTitle = true;

    bool showSmoothingInfo = true;

    bool showFrameCounter = true;

    bool showTimestamp = true;

    // ========================================
    // Performance Overlay
    // ========================================

    double performanceOverlayOpacity = 0.80;

    // ========================================
    // Export Management
    // ========================================

    bool validateOutput = true;

    bool showProgress = true;

    int progressUpdateInterval = 10;

    // Zero means export the complete video

    int maxFrames = 0;

    // ========================================
    // Configuration Validation
    // ========================================

    void validate() const
    {
        if (inputPath.empty())
        {
            throw std::invalid_argument(
                "Input video path cannot be empty."
            );
        }

        if (outputDirectory.empty())
        {
            throw std::invalid_argument(
                "Output directory cannot be empty."
            );
        }

        if (filePrefix.empty() ||
            filePrefix.find_first_of(
                "\\\\/:*?\"<>|"
            ) != std::string::npos)
        {
            throw std::invalid_argument(
                "Invalid output file prefix."
            );
        }

        if (fileExtension != ".mp4")
        {
            throw std::invalid_argument(
                "Only MP4 output is supported."
            );
        }

        if (codec.size() != 4)
        {
            throw std::invalid_argument(
                "Video codec must contain four characters."
            );
        }

        if (outputWidth < 640 ||
            outputHeight < 360)
        {
            throw std::invalid_argument(
                "Minimum output resolution is 640x360."
            );
        }

        if (outputWidth % 2 != 0 ||
            outputHeight % 2 != 0)
        {
            throw std::invalid_argument(
                "Output dimensions must be even."
            );
        }

        if (mode == VideoExportMode::SIDE_BY_SIDE &&
            outputWidth % 4 != 0)
        {
            throw std::invalid_argument(
                "Side-by-side width must be divisible by four."
            );
        }

        if (!std::isfinite(fallbackFPS) ||
            fallbackFPS <= 0.0)
        {
            throw std::invalid_argument(
                "Fallback FPS must be positive."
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

        if (!std::isfinite(performanceOverlayOpacity) ||
            performanceOverlayOpacity < 0.0 ||
            performanceOverlayOpacity > 1.0)
        {
            throw std::invalid_argument(
                "Overlay opacity must be between 0 and 1."
            );
        }

        if (progressUpdateInterval <= 0)
        {
            throw std::invalid_argument(
                "Progress interval must be positive."
            );
        }

        if (maxFrames < 0)
        {
            throw std::invalid_argument(
                "Maximum frame count cannot be negative."
            );
        }

        switch (mode)
        {
            case VideoExportMode::LANE_ONLY:
            case VideoExportMode::LANE_ANALYSIS:
            case VideoExportMode::FULL_TELEMETRY:
            case VideoExportMode::SIDE_BY_SIDE:
                break;

            default:
                throw std::invalid_argument(
                    "Invalid video export mode."
                );
        }
    }

    // ========================================
    // Mode Name
    // ========================================

    std::string getModeName() const
    {
        switch (mode)
        {
            case VideoExportMode::LANE_ONLY:
                return "LANE_ONLY";

            case VideoExportMode::LANE_ANALYSIS:
                return "LANE_ANALYSIS";

            case VideoExportMode::FULL_TELEMETRY:
                return "FULL_TELEMETRY";

            case VideoExportMode::SIDE_BY_SIDE:
                return "SIDE_BY_SIDE";

            default:
                return "UNKNOWN";
        }
    }

    // ========================================
    // Frame Rate Resolution
    // ========================================

    double resolveFPS(double sourceFPS) const
    {
        if (std::isfinite(sourceFPS) &&
            sourceFPS > 0.0)
        {
            return sourceFPS;
        }

        return fallbackFPS;
    }

    // ========================================
    // Mode Helpers
    // ========================================

    bool isSideBySide() const
    {
        return mode ==
            VideoExportMode::SIDE_BY_SIDE;
    }

    bool usesPerformanceOverlay() const
    {
        return mode ==
            VideoExportMode::FULL_TELEMETRY;
    }

    bool usesLaneAnalysis() const
    {
        return mode ==
                   VideoExportMode::LANE_ANALYSIS ||
               mode ==
                   VideoExportMode::FULL_TELEMETRY ||
               mode ==
                   VideoExportMode::SIDE_BY_SIDE;
    }
};