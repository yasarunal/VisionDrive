#pragma once

#include <opencv2/core.hpp>
#include <vector>

#include "Config.h"
#include "Lane.h"
#include "LaneAnalysis.h"

class Visualizer {

private:

    // ========================================
    // Configuration Reference
    // ========================================

    const Config& config;

    // ========================================
    // Lane Colors (BGR)
    // ========================================

    const cv::Scalar rawLineColor{0, 255, 0};

    const cv::Scalar leftLaneColor{0, 0, 255};

    const cv::Scalar rightLaneColor{255, 100, 0};

    const cv::Scalar laneBoundaryColor{0, 255, 0};

    const cv::Scalar laneAreaColor{0, 200, 0};

    const cv::Scalar roiColor{0, 255, 0};

    // ========================================
    // Analysis Colors (BGR)
    // ========================================

    const cv::Scalar laneCenterColor{0, 255, 255};

    const cv::Scalar imageCenterColor{255, 150, 0};

    const cv::Scalar offsetColor{0, 140, 255};

    // ========================================
    // Information Panel Colors
    // ========================================

    const cv::Scalar panelBackground{20, 20, 20};

    const cv::Scalar panelBorder{69, 154, 217};

    const cv::Scalar titleColor{69, 154, 217};

    const cv::Scalar textColor{255, 255, 255};

    const cv::Scalar warningColor{0, 0, 255};

    // ========================================
    // Private Visualization Methods
    // ========================================

    void drawCenterLines(
        cv::Mat& image,
        const LaneAnalysis& analysis
    ) const;

    void drawAnalysisPanel(
        cv::Mat& image,
        const LaneAnalysis& analysis
    ) const;

public:

    // ========================================
    // Constructor
    // ========================================

    explicit Visualizer(const Config& config);

    // ========================================
    // ROI Visualization
    // ========================================

    cv::Mat drawROIPreview(
        const cv::Mat& image,
        const cv::Mat& mask
    ) const;

    // ========================================
    // Raw Hough Lines
    // ========================================

    cv::Mat drawLines(
        const cv::Mat& image,
        const std::vector<cv::Vec4i>& lines
    ) const;

    // ========================================
    // Classified Lines
    // ========================================

    cv::Mat drawClassifiedLines(
        const cv::Mat& image,
        const std::vector<cv::Vec4i>& leftLines,
        const std::vector<cv::Vec4i>& rightLines
    ) const;

    // ========================================
    // Lane Overlay
    // ========================================

    cv::Mat drawLaneOverlay(
        const cv::Mat& image,
        const Lane& leftLane,
        const Lane& rightLane
    ) const;

    // ========================================
    // Lane Analysis Visualization
    // ========================================

    cv::Mat drawLaneAnalysis(
        const cv::Mat& image,
        const Lane& leftLane,
        const Lane& rightLane,
        const LaneAnalysis& analysis
    ) const;
};