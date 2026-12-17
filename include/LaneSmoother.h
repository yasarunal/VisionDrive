#pragma once

#include <opencv2/core.hpp>

#include "Lane.h"

class LaneSmoother {

private:

    // ========================================
    // EMA Configuration
    // ========================================

    double alpha;

    // ========================================
    // Previous Smoothed Coordinates
    // ========================================

    cv::Point2d previousTop{0.0, 0.0};

    cv::Point2d previousBottom{0.0, 0.0};

    // ========================================
    // Filter Status
    // ========================================

    bool initialized = false;

    // ========================================
    // Private Methods
    // ========================================

    double applyEMA(
        double currentValue,
        double previousValue
    ) const;

    cv::Point2d smoothPoint(
        const cv::Point2d& currentPoint,
        const cv::Point2d& previousPoint
    ) const;

public:

    // ========================================
    // Constructor
    // ========================================

    explicit LaneSmoother(double alpha = 0.35);

    // ========================================
    // Lane Smoothing
    // ========================================

    Lane smooth(const Lane& currentLane);

    // ========================================
    // Configuration
    // ========================================

    void setAlpha(double newAlpha);

    double getAlpha() const;

    // ========================================
    // Filter Management
    // ========================================

    void reset();

    bool isInitialized() const;
};