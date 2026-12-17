#pragma once

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

#include <filesystem>
#include <string>
#include <cstdint>

#include "Config.h"
#include "VideoExportConfig.h"
#include "VideoExportResult.h"

#include "VideoEngine.h"
#include "VideoInfo.h"

#include "ImageProcessor.h"
#include "LaneDetector.h"
#include "LaneAnalyzer.h"
#include "LaneAnalysis.h"
#include "LaneSmoother.h"
#include "Lane.h"

#include "Visualizer.h"

#include "FrameMetrics.h"
#include "PerformanceMonitor.h"
#include "PerformanceOverlay.h"

class VideoExporter
{
private:

    // ========================================
    // Export Configuration
    // ========================================

    VideoExportConfig config;

    // ========================================
    // Processing Configuration
    // ========================================

    Config createProcessingConfig() const;

    // ========================================
    // File Management
    // ========================================

    void ensureOutputDirectory() const;

    std::string generateTimestamp() const;

    std::filesystem::path generateOutputPath() const;

    // ========================================
    // Video Writer Management
    // ========================================

    int createFourCC() const;

    void initializeWriter(
        cv::VideoWriter& writer,
        const std::filesystem::path& outputPath,
        double fps
    ) const;

    // ========================================
    // Frame Processing
    // ========================================

    cv::Mat processFrame(
        const cv::Mat& frame,
        FrameMetrics& metrics,
        ImageProcessor& processor,
        LaneDetector& detector,
        LaneAnalyzer& analyzer,
        LaneSmoother& leftSmoother,
        LaneSmoother& rightSmoother,
        Visualizer& visualizer,
        PerformanceOverlay& performanceOverlay,
        cv::Mat& roiMask,
        double sourceFPS,
        double previousFrameTimeMs
    ) const;

    // ========================================
    // Frame Visualization
    // ========================================

    cv::Mat renderFrame(
        const cv::Mat& original,
        const Lane& leftLane,
        const Lane& rightLane,
        const LaneAnalysis& analysis,
        const FrameMetrics& metrics,
        Visualizer& visualizer,
        PerformanceOverlay& performanceOverlay,
        double sourceFPS,
        double previousFrameTimeMs
    ) const;

    // ========================================
    // Side By Side Comparison
    // ========================================

    cv::Mat createSideBySide(
        const cv::Mat& original,
        const cv::Mat& processed
    ) const;

    // ========================================
    // Resolution Management
    // ========================================

    cv::Mat resizeWithAspectRatio(
        const cv::Mat& image,
        int targetWidth,
        int targetHeight
    ) const;

    // ========================================
    // Information Overlays
    // ========================================

    void drawTitle(
        cv::Mat& image
    ) const;

    void drawSmoothingInfo(
        cv::Mat& image
    ) const;

    void drawFrameInformation(
        cv::Mat& image,
        const FrameMetrics& metrics
    ) const;

    void drawComparisonLabel(
        cv::Mat& image,
        const std::string& label
    ) const;

    // ========================================
    // Progress Management
    // ========================================

    void printProgress(
        std::int64_t currentFrame,
        std::int64_t totalFrames,
        double elapsedSeconds
    ) const;

    double calculateRemainingTime(
        std::int64_t currentFrame,
        std::int64_t totalFrames,
        double elapsedSeconds
    ) const;

    // ========================================
    // Formatting Helpers
    // ========================================

    std::string formatTime(
        double seconds
    ) const;

    std::string formatValue(
        double value,
        int precision = 2
    ) const;

    // ========================================
    // Output Validation
    // ========================================

    bool validateOutputVideo(
        VideoExportResult& result
    ) const;

public:

    // ========================================
    // Constructor
    // ========================================

    explicit VideoExporter(
        const VideoExportConfig& exportConfig =
            VideoExportConfig{}
    );

    // ========================================
    // Configuration Management
    // ========================================

    void setConfig(
        const VideoExportConfig& exportConfig
    );

    const VideoExportConfig& getConfig() const;

    // ========================================
    // Video Export
    // ========================================

    VideoExportResult exportVideo() const;

    // ========================================
    // Console Reporting
    // ========================================

    void printConfiguration() const;

    void printExportResult(
        const VideoExportResult& result
    ) const;
};