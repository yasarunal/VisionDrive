#pragma once

#include <opencv2/core.hpp>
#include <cmath>

struct Lane {

    // ========================================
    // Lane Coordinates
    // ========================================

    cv::Point top{0, 0};
    cv::Point bottom{0, 0};

    // ========================================
    // Detection Status
    // ========================================

    bool valid = false;

    // ========================================
    // Calculate Lane Length
    // ========================================

    double getLength() const {

        double dx = static_cast<double>(bottom.x) - top.x;
        double dy = static_cast<double>(bottom.y) - top.y;

        return std::hypot(dx, dy);
    }

    // ========================================
    // Calculate Lane Center Point
    // ========================================

    cv::Point2d getMidpoint() const {

        return cv::Point2d(
            (static_cast<double>(top.x) + bottom.x) / 2.0,
            (static_cast<double>(top.y) + bottom.y) / 2.0
        );
    }

    // ========================================
    // Reset Lane Data
    // ========================================

    void reset() {

        top = cv::Point(0, 0);
        bottom = cv::Point(0, 0);

        valid = false;
    }
};