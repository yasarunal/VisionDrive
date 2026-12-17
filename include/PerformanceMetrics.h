#pragma once

#include <cstdint>

struct PerformanceMetrics {

    // ========================================
    // Frame Statistics
    // ========================================

    std::int64_t totalFrames = 0;

    std::int64_t validFrames = 0;

    std::int64_t invalidFrames = 0;

    // ========================================
    // FPS Statistics
    // ========================================

    double sourceFPS = 0.0;

    double averageFPS = 0.0;

    double minimumFPS = 0.0;

    double maximumFPS = 0.0;

    double averageProcessingFPS = 0.0;

    // ========================================
    // Processing Time Statistics
    // ========================================

    double averageProcessingTimeMs = 0.0;

    double minimumProcessingTimeMs = 0.0;

    double maximumProcessingTimeMs = 0.0;

    double medianProcessingTimeMs = 0.0;

    double processingStdDevMs = 0.0;

    // ========================================
    // Latency Percentiles
    // ========================================

    double p95ProcessingTimeMs = 0.0;

    double p99ProcessingTimeMs = 0.0;

    // ========================================
    // Average Algorithm Timings
    // ========================================

    double averageDecodeTimeMs = 0.0;

    double averageResizeTimeMs = 0.0;

    double averageGrayscaleTimeMs = 0.0;

    double averageGaussianBlurTimeMs = 0.0;

    double averageCannyTimeMs = 0.0;

    double averageROITimeMs = 0.0;

    double averageHoughTimeMs = 0.0;

    double averageClassificationTimeMs = 0.0;

    double averageLaneCalculationTimeMs = 0.0;

    double averageSmoothingTimeMs = 0.0;

    double averageAnalysisTimeMs = 0.0;

    double averageVisualizationTimeMs = 0.0;

    // ========================================
    // Frame Timing
    // ========================================

    double averageFrameTimeMs = 0.0;

    double totalProcessingTimeMs = 0.0;

    double totalActiveTimeSeconds = 0.0;

    // ========================================
    // Detection Statistics
    // ========================================

    double detectionRate = 0.0;

    double averageDetectedLines = 0.0;

    double averageLeftLines = 0.0;

    double averageRightLines = 0.0;

    // ========================================
    // Lane Stability Statistics
    // ========================================

    double averageRawOffsetPixels = 0.0;

    double averageSmoothedOffsetPixels = 0.0;

    double averageRawVariationPixels = 0.0;

    double averageSmoothedVariationPixels = 0.0;

    double smoothingReductionPercent = 0.0;

    std::int64_t validFramePairs = 0;

    // ========================================
    // Real-Time Performance Statistics
    // ========================================

    double frameBudgetMs = 0.0;

    std::int64_t overBudgetFrames = 0;

    double overBudgetPercentage = 0.0;

    // ========================================
    // Data Validation
    // ========================================

    bool hasData() const {

        return totalFrames > 0;
    }

    // ========================================
    // Reset Performance Metrics
    // ========================================

    void reset() {

        *this = PerformanceMetrics{};
    }
};