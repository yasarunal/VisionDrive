#pragma once

#include <vector>
#include <cstddef>
#include <cstdint>

#include "FrameMetrics.h"
#include "PerformanceMetrics.h"

class PerformanceMonitor {

private:

    // ========================================
    // Performance Data
    // ========================================

    std::vector<FrameMetrics> frameHistory;

    // ========================================
    // Video Configuration
    // ========================================

    double sourceFPS = 0.0;

    // ========================================
    // Playback Segment Tracking
    // ========================================

    std::vector<std::size_t> segmentStarts;

    bool newSegmentPending = true;

    // ========================================
    // Statistical Calculations
    // ========================================

    double calculateMean(
        const std::vector<double>& values
    ) const;

    double calculateMedian(
        const std::vector<double>& sortedValues
    ) const;

    double calculateStandardDeviation(
        const std::vector<double>& values,
        double mean
    ) const;

    double calculatePercentile(
        const std::vector<double>& sortedValues,
        double percentile
    ) const;

    // ========================================
    // Performance Calculations
    // ========================================

    void calculateTimingStatistics(
        PerformanceMetrics& metrics
    ) const;

    void calculateAlgorithmStatistics(
        PerformanceMetrics& metrics
    ) const;

    void calculateDetectionStatistics(
        PerformanceMetrics& metrics
    ) const;

    void calculateStabilityStatistics(
        PerformanceMetrics& metrics
    ) const;

    void calculateFrameBudgetStatistics(
        PerformanceMetrics& metrics
    ) const;

public:

    // ========================================
    // Constructor
    // ========================================

    explicit PerformanceMonitor(
        double sourceFPS = 0.0
    );

    // ========================================
    // Frame Management
    // ========================================

    void addFrame(
        const FrameMetrics& frame
    );

    void reserve(
        std::size_t frameCount
    );

    void startNewSegment();

    // ========================================
    // Configuration
    // ========================================

    void setSourceFPS(double fps);

    double getSourceFPS() const;

    // ========================================
    // Performance Analysis
    // ========================================

    PerformanceMetrics calculateMetrics() const;

    // ========================================
    // Data Access
    // ========================================

    const std::vector<FrameMetrics>&
    getFrameHistory() const;

    std::size_t getFrameCount() const;

    bool empty() const;

    // ========================================
    // Reset Monitor
    // ========================================

    void reset();
};