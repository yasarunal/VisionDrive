#include "LaneAnalyzer.h"

#include <cmath>

using namespace std;

// ========================================
// Lane Validation
// ========================================

bool LaneAnalyzer::validateLanes(
    const Lane& leftLane,
    const Lane& rightLane,
    int imageWidth
) const {

    if (imageWidth <= 0) {
        return false;
    }

    if (!leftLane.valid || !rightLane.valid) {
        return false;
    }

    if (leftLane.top.x >= rightLane.top.x ||
        leftLane.bottom.x >= rightLane.bottom.x) {

        return false;
    }

    if (leftLane.top.x < 0 ||
        leftLane.bottom.x < 0 ||
        rightLane.top.x >= imageWidth ||
        rightLane.bottom.x >= imageWidth) {

        return false;
    }

    if (leftLane.top.y != rightLane.top.y ||
        leftLane.bottom.y != rightLane.bottom.y) {

        return false;
    }

    if (leftLane.top.y < 0 ||
        leftLane.top.y >= leftLane.bottom.y) {

        return false;
    }

    return true;
}

// ========================================
// Center Calculation
// ========================================

cv::Point2d LaneAnalyzer::calculateCenter(
    const cv::Point& leftPoint,
    const cv::Point& rightPoint
) const {

    double centerX =
        (static_cast<double>(leftPoint.x)
        + rightPoint.x) / 2.0;

    double centerY =
        (static_cast<double>(leftPoint.y)
        + rightPoint.y) / 2.0;

    return cv::Point2d(centerX, centerY);
}

// ========================================
// Lane Analysis
// ========================================

LaneAnalysis LaneAnalyzer::analyze(
    const Lane& leftLane,
    const Lane& rightLane,
    int imageWidth
) const {

    LaneAnalysis result;

    if (!validateLanes(
            leftLane,
            rightLane,
            imageWidth
        )) {

        return result;
    }

    // Calculate upper lane center
    result.centerTop = calculateCenter(
        leftLane.top,
        rightLane.top
    );

    // Calculate lower lane center
    result.centerBottom = calculateCenter(
        leftLane.bottom,
        rightLane.bottom
    );

    // Calculate image center
    result.imageCenterX = imageWidth / 2.0;

    // Calculate lane width
    result.laneWidthPixels =
        static_cast<double>(rightLane.bottom.x)
        - leftLane.bottom.x;

    // Prevent division by zero
    if (result.laneWidthPixels <= 0.0) {

        return LaneAnalysis{};
    }

    // Calculate pixel offset
    result.offsetPixels =
        result.imageCenterX
        - result.centerBottom.x;

    // Calculate normalized offset
    result.normalizedOffset =
        result.offsetPixels
        / (result.laneWidthPixels / 2.0);

    // Validate numerical results
    if (!isfinite(result.offsetPixels) ||
        !isfinite(result.normalizedOffset)) {

        return LaneAnalysis{};
    }

    result.valid = true;

    return result;
}