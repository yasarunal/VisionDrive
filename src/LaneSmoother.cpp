#include "LaneSmoother.h"

#include <cmath>
#include <stdexcept>

using namespace std;

// ========================================
// Constructor
// ========================================

LaneSmoother::LaneSmoother(double alpha) {

    setAlpha(alpha);
}

// ========================================
// Apply Exponential Moving Average
// ========================================

double LaneSmoother::applyEMA(
    double currentValue,
    double previousValue
) const {

    return alpha * currentValue
         + (1.0 - alpha) * previousValue;
}

// ========================================
// Smooth Point Coordinates
// ========================================

cv::Point2d LaneSmoother::smoothPoint(
    const cv::Point2d& currentPoint,
    const cv::Point2d& previousPoint
) const {

    double smoothedX = applyEMA(
        currentPoint.x,
        previousPoint.x
    );

    double smoothedY = applyEMA(
        currentPoint.y,
        previousPoint.y
    );

    return cv::Point2d(
        smoothedX,
        smoothedY
    );
}

// ========================================
// Smooth Lane
// ========================================

Lane LaneSmoother::smooth(
    const Lane& currentLane
) {

    // Reset filter if lane is invalid
    if (!currentLane.valid) {

        reset();

        return Lane{};
    }

    // Convert coordinates to double precision
    cv::Point2d currentTop(
        currentLane.top.x,
        currentLane.top.y
    );

    cv::Point2d currentBottom(
        currentLane.bottom.x,
        currentLane.bottom.y
    );

    // Initialize filter on first valid frame
    if (!initialized) {

        previousTop = currentTop;

        previousBottom = currentBottom;

        initialized = true;

        return currentLane;
    }

    // Smooth upper coordinates
    previousTop = smoothPoint(
        currentTop,
        previousTop
    );

    // Smooth lower coordinates
    previousBottom = smoothPoint(
        currentBottom,
        previousBottom
    );

    // Create smoothed lane
    Lane smoothedLane;

    smoothedLane.top = cv::Point(
        cvRound(previousTop.x),
        cvRound(previousTop.y)
    );

    smoothedLane.bottom = cv::Point(
        cvRound(previousBottom.x),
        cvRound(previousBottom.y)
    );

    smoothedLane.valid = true;

    return smoothedLane;
}

// ========================================
// Set Alpha
// ========================================

void LaneSmoother::setAlpha(double newAlpha) {

    if (!isfinite(newAlpha) ||
        newAlpha <= 0.0 ||
        newAlpha > 1.0) {

        throw invalid_argument(
            "Alpha must be greater than 0 and at most 1."
        );
    }

    alpha = newAlpha;
}

// ========================================
// Get Alpha
// ========================================

double LaneSmoother::getAlpha() const {

    return alpha;
}

// ========================================
// Reset Filter
// ========================================

void LaneSmoother::reset() {

    previousTop = cv::Point2d(0.0, 0.0);

    previousBottom = cv::Point2d(0.0, 0.0);

    initialized = false;
}

// ========================================
// Check Initialization Status
// ========================================

bool LaneSmoother::isInitialized() const {

    return initialized;
}