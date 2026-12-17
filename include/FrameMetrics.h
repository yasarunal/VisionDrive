#pragma once

#include <cstdint>
#include <cmath>

struct FrameMetrics {

    // ========================================
    // Frame Information
    // ========================================

    std::int64_t frameIndex = 0;

    double timestampSeconds = 0.0;

    // ========================================
    // Video Decoding
    // ========================================

    double decodeTimeMs = 0.0;

    // ========================================
    // Image Processing
    // ========================================

    double resizeTimeMs = 0.0;

    double grayscaleTimeMs = 0.0;

    double gaussianBlurTimeMs = 0.0;

    double cannyTimeMs = 0.0;

    // ========================================
    // Lane Detection
    // ========================================

    double roiTimeMs = 0.0;

    double houghTimeMs = 0.0;

    double classificationTimeMs = 0.0;

    double laneCalculationTimeMs = 0.0;

    // ========================================
    // Lane Analysis
    // ========================================

    double smoothingTimeMs = 0.0;

    double analysisTimeMs = 0.0;

    // ========================================
    // Visualization
    // ========================================

    double visualizationTimeMs = 0.0;

    // ========================================
    // Total Frame Timing
    // ========================================

    double totalFrameTimeMs = 0.0;

    // ========================================
    // Detection Statistics
    // ========================================

    int detectedLines = 0;

    int leftLines = 0;

    int rightLines = 0;

    bool detectionValid = false;

    // ========================================
    // Lane Measurements
    // ========================================

    double rawOffsetPixels = 0.0;

    double smoothedOffsetPixels = 0.0;

    double laneWidthPixels = 0.0;

    // ========================================
    // Smoothing Configuration
    // ========================================

    bool smoothingEnabled = false;

    double smoothingAlpha = 0.0;

    // ========================================
    // Calculate Processing Time
    // ========================================

    double getProcessingTimeMs() const {

        return resizeTimeMs
             + grayscaleTimeMs
             + gaussianBlurTimeMs
             + cannyTimeMs
             + roiTimeMs
             + houghTimeMs
             + classificationTimeMs
             + laneCalculationTimeMs
             + smoothingTimeMs
             + analysisTimeMs;
    }

    // ========================================
    // Calculate Processing Capacity
    // ========================================

    double getProcessingFPS() const {

        double processingTime = getProcessingTimeMs();

        if (!std::isfinite(processingTime) ||
            processingTime <= 0.0) {

            return 0.0;
        }

        return 1000.0 / processingTime;
    }

    // ========================================
    // Calculate Frame Throughput
    // ========================================

    double getFrameFPS() const {

        if (!std::isfinite(totalFrameTimeMs) ||
            totalFrameTimeMs <= 0.0) {

            return 0.0;
        }

        return 1000.0 / totalFrameTimeMs;
    }

    // ========================================
    // Reset Frame Metrics
    // ========================================

    void reset() {

        *this = FrameMetrics{};
    }
};