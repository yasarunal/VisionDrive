#pragma once

#include <opencv2/core.hpp>
#include <vector>

#include "Config.h"
#include "Lane.h"

class LaneDetector {

private:

    // Configuration reference
    const Config& config;

public:

    // ========================================
    // Constructor
    // ========================================

    explicit LaneDetector(const Config& config);

    // ========================================
    // Region of Interest
    // ========================================

    cv::Mat createROI(
        const cv::Mat& image
    ) const;

    cv::Mat applyROI(
        const cv::Mat& image,
        const cv::Mat& mask
    ) const;

    // ========================================
    // Hough Line Detection
    // ========================================

    std::vector<cv::Vec4i> detectLines(
        const cv::Mat& edgeImage
    ) const;

    // ========================================
    // Lane Classification
    // ========================================

    void classifyLines(
        const std::vector<cv::Vec4i>& lines,
        std::vector<cv::Vec4i>& leftLines,
        std::vector<cv::Vec4i>& rightLines,
        int imageWidth
    ) const;

    // ========================================
    // Lane Calculation
    // ========================================

    Lane calculateLane(
        const std::vector<cv::Vec4i>& lines,
        int width,
        int height
    ) const;
};