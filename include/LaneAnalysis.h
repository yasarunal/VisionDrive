#pragma once

#include <opencv2/core.hpp>

struct LaneAnalysis {

    // ========================================
    // Lane Center Coordinates
    // ========================================

    cv::Point2d centerTop{0.0, 0.0};

    cv::Point2d centerBottom{0.0, 0.0};

    // ========================================
    // Image Center
    // ========================================

    double imageCenterX = 0.0;

    // ========================================
    // Lane Measurements
    // ========================================

    double laneWidthPixels = 0.0;

    double offsetPixels = 0.0;

    double normalizedOffset = 0.0;

    // ========================================
    // Analysis Status
    // ========================================

    bool valid = false;

    // ========================================
    // Reset Analysis
    // ========================================

    void reset() {

        *this = LaneAnalysis{};
    }
};