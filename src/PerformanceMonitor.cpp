#include "PerformanceMonitor.h"

#include <algorithm>
#include <numeric>
#include <cmath>
#include <stdexcept>

using namespace std;

// ========================================
// Constructor
// ========================================

PerformanceMonitor::PerformanceMonitor(
    double sourceFPS
) {

    setSourceFPS(sourceFPS);
}

// ========================================
// Calculate Arithmetic Mean
// ========================================

double PerformanceMonitor::calculateMean(
    const vector<double>& values
) const {

    if (values.empty()) {

        return 0.0;
    }

    double sum = accumulate(
        values.begin(),
        values.end(),
        0.0
    );

    return sum / static_cast<double>(values.size());
}

// ========================================
// Calculate Median
// ========================================

double PerformanceMonitor::calculateMedian(
    const vector<double>& sortedValues
) const {

    if (sortedValues.empty()) {

        return 0.0;
    }

    size_t size = sortedValues.size();

    size_t middle = size / 2;

    if (size % 2 == 0) {

        return (
            sortedValues[middle - 1] +
            sortedValues[middle]
        ) / 2.0;
    }

    return sortedValues[middle];
}

// ========================================
// Calculate Standard Deviation
// ========================================

double PerformanceMonitor::calculateStandardDeviation(
    const vector<double>& values,
    double mean
) const {

    if (values.empty()) {

        return 0.0;
    }

    double sumSquaredDifferences = 0.0;

    for (double value : values) {

        double difference = value - mean;

        sumSquaredDifferences +=
            difference * difference;
    }

    double variance =
        sumSquaredDifferences /
        static_cast<double>(values.size());

    return sqrt(variance);
}

// ========================================
// Calculate Percentile
// ========================================

double PerformanceMonitor::calculatePercentile(
    const vector<double>& sortedValues,
    double percentile
) const {

    if (sortedValues.empty()) {

        return 0.0;
    }

    if (!isfinite(percentile) ||
        percentile < 0.0 ||
        percentile > 100.0) {

        throw invalid_argument(
            "Percentile must be between 0 and 100."
        );
    }

    double position =
        (percentile / 100.0) *
        static_cast<double>(sortedValues.size() - 1);

    size_t lowerIndex =
        static_cast<size_t>(floor(position));

    size_t upperIndex =
        static_cast<size_t>(ceil(position));

    double fraction =
        position - static_cast<double>(lowerIndex);

    return sortedValues[lowerIndex] +
           fraction * (
               sortedValues[upperIndex] -
               sortedValues[lowerIndex]
           );
}

// ========================================
// Add Frame
// ========================================

void PerformanceMonitor::addFrame(
    const FrameMetrics& frame
) {

    const double timings[] = {

        frame.decodeTimeMs,
        frame.resizeTimeMs,
        frame.grayscaleTimeMs,
        frame.gaussianBlurTimeMs,
        frame.cannyTimeMs,
        frame.roiTimeMs,
        frame.houghTimeMs,
        frame.classificationTimeMs,
        frame.laneCalculationTimeMs,
        frame.smoothingTimeMs,
        frame.analysisTimeMs,
        frame.visualizationTimeMs,
        frame.totalFrameTimeMs
    };

    for (double value : timings) {

        if (!isfinite(value) || value < 0.0) {

            throw invalid_argument(
                "Invalid frame timing value."
            );
        }
    }

    if (frame.frameIndex < 0) {

        throw invalid_argument(
            "Frame index cannot be negative."
        );
    }

    if (frame.detectionValid &&
        (!isfinite(frame.rawOffsetPixels) ||
         !isfinite(frame.smoothedOffsetPixels))) {

        throw invalid_argument(
            "Invalid lane offset value."
        );
    }

    if (newSegmentPending) {

        segmentStarts.push_back(
            frameHistory.size()
        );

        newSegmentPending = false;
    }

    frameHistory.push_back(frame);
}

// ========================================
// Reserve Memory
// ========================================

void PerformanceMonitor::reserve(
    size_t frameCount
) {

    frameHistory.reserve(frameCount);
}

// ========================================
// Start New Playback Segment
// ========================================

void PerformanceMonitor::startNewSegment() {

    newSegmentPending = true;
}

// ========================================
// Set Source FPS
// ========================================

void PerformanceMonitor::setSourceFPS(
    double fps
) {

    if (!isfinite(fps) || fps < 0.0) {

        throw invalid_argument(
            "Source FPS must be finite and non-negative."
        );
    }

    sourceFPS = fps;
}

// ========================================
// Get Source FPS
// ========================================

double PerformanceMonitor::getSourceFPS() const {

    return sourceFPS;
}

// ========================================
// Timing Statistics
// ========================================

void PerformanceMonitor::calculateTimingStatistics(
    PerformanceMetrics& metrics
) const {

    if (frameHistory.empty()) {

        return;
    }

    vector<double> processingTimes;
    vector<double> frameTimes;

    processingTimes.reserve(frameHistory.size());
    frameTimes.reserve(frameHistory.size());

    for (const auto& frame : frameHistory) {

        double processingTime =
            frame.getProcessingTimeMs();

        processingTimes.push_back(processingTime);

        if (frame.totalFrameTimeMs > 0.0) {

            frameTimes.push_back(
                frame.totalFrameTimeMs
            );
        }
    }

    // Processing statistics
    metrics.totalProcessingTimeMs =
        accumulate(
            processingTimes.begin(),
            processingTimes.end(),
            0.0
        );

    metrics.averageProcessingTimeMs =
        calculateMean(processingTimes);

    metrics.processingStdDevMs =
        calculateStandardDeviation(
            processingTimes,
            metrics.averageProcessingTimeMs
        );

    // Sort only once
    sort(
        processingTimes.begin(),
        processingTimes.end()
    );

    metrics.minimumProcessingTimeMs =
        processingTimes.front();

    metrics.maximumProcessingTimeMs =
        processingTimes.back();

    metrics.medianProcessingTimeMs =
        calculateMedian(processingTimes);

    metrics.p95ProcessingTimeMs =
        calculatePercentile(
            processingTimes,
            95.0
        );

    metrics.p99ProcessingTimeMs =
        calculatePercentile(
            processingTimes,
            99.0
        );

    // Processing capacity
    if (metrics.averageProcessingTimeMs > 0.0) {

        metrics.averageProcessingFPS =
            1000.0 /
            metrics.averageProcessingTimeMs;
    }

    // Frame timing statistics
    if (!frameTimes.empty()) {

        double totalFrameTimeMs =
            accumulate(
                frameTimes.begin(),
                frameTimes.end(),
                0.0
            );

        metrics.averageFrameTimeMs =
            calculateMean(frameTimes);

        metrics.totalActiveTimeSeconds =
            totalFrameTimeMs / 1000.0;

        metrics.averageFPS =
            static_cast<double>(frameTimes.size()) /
            metrics.totalActiveTimeSeconds;

        auto minMax = minmax_element(
            frameTimes.begin(),
            frameTimes.end()
        );

        metrics.minimumFPS =
            1000.0 / *minMax.second;

        metrics.maximumFPS =
            1000.0 / *minMax.first;
    }
}

// ========================================
// Algorithm Statistics
// ========================================

void PerformanceMonitor::calculateAlgorithmStatistics(
    PerformanceMetrics& metrics
) const {

    if (frameHistory.empty()) {

        return;
    }

    for (const auto& frame : frameHistory) {

        metrics.averageDecodeTimeMs +=
            frame.decodeTimeMs;

        metrics.averageResizeTimeMs +=
            frame.resizeTimeMs;

        metrics.averageGrayscaleTimeMs +=
            frame.grayscaleTimeMs;

        metrics.averageGaussianBlurTimeMs +=
            frame.gaussianBlurTimeMs;

        metrics.averageCannyTimeMs +=
            frame.cannyTimeMs;

        metrics.averageROITimeMs +=
            frame.roiTimeMs;

        metrics.averageHoughTimeMs +=
            frame.houghTimeMs;

        metrics.averageClassificationTimeMs +=
            frame.classificationTimeMs;

        metrics.averageLaneCalculationTimeMs +=
            frame.laneCalculationTimeMs;

        metrics.averageSmoothingTimeMs +=
            frame.smoothingTimeMs;

        metrics.averageAnalysisTimeMs +=
            frame.analysisTimeMs;

        metrics.averageVisualizationTimeMs +=
            frame.visualizationTimeMs;
    }

    double count =
        static_cast<double>(frameHistory.size());

    metrics.averageDecodeTimeMs /= count;

    metrics.averageResizeTimeMs /= count;

    metrics.averageGrayscaleTimeMs /= count;

    metrics.averageGaussianBlurTimeMs /= count;

    metrics.averageCannyTimeMs /= count;

    metrics.averageROITimeMs /= count;

    metrics.averageHoughTimeMs /= count;

    metrics.averageClassificationTimeMs /= count;

    metrics.averageLaneCalculationTimeMs /= count;

    metrics.averageSmoothingTimeMs /= count;

    metrics.averageAnalysisTimeMs /= count;

    metrics.averageVisualizationTimeMs /= count;
}

// ========================================
// Detection Statistics
// ========================================

void PerformanceMonitor::calculateDetectionStatistics(
    PerformanceMetrics& metrics
) const {

    if (frameHistory.empty()) {

        return;
    }

    for (const auto& frame : frameHistory) {

        if (frame.detectionValid) {

            metrics.validFrames++;
        }

        else {

            metrics.invalidFrames++;
        }

        metrics.averageDetectedLines +=
            frame.detectedLines;

        metrics.averageLeftLines +=
            frame.leftLines;

        metrics.averageRightLines +=
            frame.rightLines;
    }

    double count =
        static_cast<double>(frameHistory.size());

    metrics.detectionRate =
        (static_cast<double>(metrics.validFrames)
        / count) * 100.0;

    metrics.averageDetectedLines /= count;

    metrics.averageLeftLines /= count;

    metrics.averageRightLines /= count;
}

// ========================================
// Lane Stability Statistics
// ========================================

void PerformanceMonitor::calculateStabilityStatistics(
    PerformanceMetrics& metrics
) const {

    if (frameHistory.empty()) {

        return;
    }

    double rawOffsetSum = 0.0;

    double smoothedOffsetSum = 0.0;

    double rawVariationSum = 0.0;

    double smoothedVariationSum = 0.0;

    int64_t validCount = 0;

    size_t segmentIndex = 0;

    for (size_t i = 0; i < frameHistory.size(); i++) {

        const auto& current = frameHistory[i];

        bool segmentStart = false;

        if (segmentIndex < segmentStarts.size() &&
            segmentStarts[segmentIndex] == i) {

            segmentStart = true;

            segmentIndex++;
        }

        if (!current.detectionValid) {

            continue;
        }

        rawOffsetSum +=
            current.rawOffsetPixels;

        smoothedOffsetSum +=
            current.smoothedOffsetPixels;

        validCount++;

        // Skip first frame of each segment
        if (i == 0 || segmentStart) {

            continue;
        }

        const auto& previous =
            frameHistory[i - 1];

        // Ignore invalid frame pairs
        if (!previous.detectionValid) {

            continue;
        }

        // Ignore non-consecutive frames
        if (current.frameIndex <= previous.frameIndex ||
            current.frameIndex - previous.frameIndex != 1) {

            continue;
        }

        // Ignore changes in smoothing configuration
        if (current.smoothingEnabled !=
                previous.smoothingEnabled ||
            current.smoothingAlpha !=
                previous.smoothingAlpha) {

            continue;
        }

        rawVariationSum += abs(
            current.rawOffsetPixels -
            previous.rawOffsetPixels
        );

        smoothedVariationSum += abs(
            current.smoothedOffsetPixels -
            previous.smoothedOffsetPixels
        );

        metrics.validFramePairs++;
    }

    // Average offset
    if (validCount > 0) {

        metrics.averageRawOffsetPixels =
            rawOffsetSum /
            static_cast<double>(validCount);

        metrics.averageSmoothedOffsetPixels =
            smoothedOffsetSum /
            static_cast<double>(validCount);
    }

    // Average variation
    if (metrics.validFramePairs > 0) {

        double pairCount =
            static_cast<double>(
                metrics.validFramePairs
            );

        metrics.averageRawVariationPixels =
            rawVariationSum / pairCount;

        metrics.averageSmoothedVariationPixels =
            smoothedVariationSum / pairCount;
    }

    // Smoothing reduction percentage
    if (metrics.averageRawVariationPixels > 0.0) {

        metrics.smoothingReductionPercent =
            (
                1.0 -
                metrics.averageSmoothedVariationPixels /
                metrics.averageRawVariationPixels
            ) * 100.0;
    }
}

// ========================================
// Frame Budget Statistics
// ========================================

void PerformanceMonitor::calculateFrameBudgetStatistics(
    PerformanceMetrics& metrics
) const {

    if (frameHistory.empty() || sourceFPS <= 0.0) {

        return;
    }

    metrics.frameBudgetMs =
        1000.0 / sourceFPS;

    int64_t measuredFrames = 0;

    for (const auto& frame : frameHistory) {

        if (frame.totalFrameTimeMs <= 0.0) {

            continue;
        }

        measuredFrames++;

        if (frame.totalFrameTimeMs >
            metrics.frameBudgetMs) {

            metrics.overBudgetFrames++;
        }
    }

    if (measuredFrames > 0) {

        metrics.overBudgetPercentage =
            (
                static_cast<double>(
                    metrics.overBudgetFrames
                ) /
                static_cast<double>(measuredFrames)
            ) * 100.0;
    }
}

// ========================================
// Calculate All Performance Metrics
// ========================================

PerformanceMetrics PerformanceMonitor::calculateMetrics()
    const {

    PerformanceMetrics metrics;

    metrics.sourceFPS = sourceFPS;

    metrics.totalFrames =
        static_cast<int64_t>(
            frameHistory.size()
        );

    if (frameHistory.empty()) {

        return metrics;
    }

    calculateTimingStatistics(metrics);

    calculateAlgorithmStatistics(metrics);

    calculateDetectionStatistics(metrics);

    calculateStabilityStatistics(metrics);

    calculateFrameBudgetStatistics(metrics);

    return metrics;
}

// ========================================
// Get Frame History
// ========================================

const vector<FrameMetrics>&
PerformanceMonitor::getFrameHistory() const {

    return frameHistory;
}

// ========================================
// Get Frame Count
// ========================================

size_t PerformanceMonitor::getFrameCount() const {

    return frameHistory.size();
}

// ========================================
// Check Empty State
// ========================================

bool PerformanceMonitor::empty() const {

    return frameHistory.empty();
}

// ========================================
// Reset Monitor
// ========================================

void PerformanceMonitor::reset() {

    frameHistory.clear();

    segmentStarts.clear();

    newSegmentPending = true;
}