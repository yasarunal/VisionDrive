#pragma once

#include "Lane.h"
#include "LaneAnalysis.h"

class LaneAnalyzer {

private:

    // Lane Validation
    bool validateLanes(
        const Lane& leftLane,
        const Lane& rightLane,
        int imageWidth
    ) const;

    // Center Calculation
    cv::Point2d calculateCenter(
        const cv::Point& leftPoint,
        const cv::Point& rightPoint
    ) const;

public:

    // Constructor
    LaneAnalyzer() = default;

    // Lane Analysis
    LaneAnalysis analyze(
        const Lane& leftLane,
        const Lane& rightLane,
        int imageWidth
    ) const;
};