#include "LaneDetector.h"

#include <opencv2/imgproc.hpp>
#include <opencv2/geometry.hpp>

#include <cmath>
#include <stdexcept>

using namespace std;

// ========================================
// Constructor
// ========================================

LaneDetector::LaneDetector(const Config& config)
    : config(config) {
}

// ========================================
// Create Region of Interest
// ========================================

cv::Mat LaneDetector::createROI(
    const cv::Mat& image
) const {

    if (image.empty()) {
        throw invalid_argument("Input image is empty.");
    }

    cv::Mat mask = cv::Mat::zeros(
        image.size(),
        CV_8UC1
    );

    int width = image.cols;
    int height = image.rows;

    vector<cv::Point> points = {

        cv::Point(
            static_cast<int>(width * config.roiBottomLeftX),
            static_cast<int>(height * config.roiBottomY)
        ),

        cv::Point(
            static_cast<int>(width * config.roiTopLeftX),
            static_cast<int>(height * config.roiTopY)
        ),

        cv::Point(
            static_cast<int>(width * config.roiTopRightX),
            static_cast<int>(height * config.roiTopY)
        ),

        cv::Point(
            static_cast<int>(width * config.roiBottomRightX),
            static_cast<int>(height * config.roiBottomY)
        )
    };

    cv::fillConvexPoly(
        mask,
        points,
        cv::Scalar(255)
    );

    return mask;
}

// ========================================
// Apply Region of Interest
// ========================================

cv::Mat LaneDetector::applyROI(
    const cv::Mat& image,
    const cv::Mat& mask
) const {

    if (image.empty() || mask.empty()) {

        throw invalid_argument(
            "Image or ROI mask is empty."
        );
    }

    if (image.size() != mask.size()) {

        throw invalid_argument(
            "Image and ROI mask sizes do not match."
        );
    }

    cv::Mat result;

    cv::bitwise_and(
        image,
        image,
        result,
        mask
    );

    return result;
}

// ========================================
// Hough Line Detection
// ========================================

vector<cv::Vec4i> LaneDetector::detectLines(
    const cv::Mat& edgeImage
) const {

    if (edgeImage.empty()) {

        throw invalid_argument(
            "Edge image is empty."
        );
    }

    vector<cv::Vec4i> lines;

    cv::Mat input = edgeImage.clone();

    double theta =
        config.houghThetaDegrees * CV_PI / 180.0;

    cv::HoughLinesP(
        input,
        lines,
        config.houghRho,
        theta,
        config.houghThreshold,
        config.minLineLength,
        config.maxLineGap
    );

    return lines;
}

// ========================================
// Lane Classification
// ========================================

void LaneDetector::classifyLines(
    const vector<cv::Vec4i>& lines,
    vector<cv::Vec4i>& leftLines,
    vector<cv::Vec4i>& rightLines,
    int imageWidth
) const {

    leftLines.clear();
    rightLines.clear();

    double center = imageWidth / 2.0;

    for (const auto& line : lines) {

        double x1 = line[0];
        double y1 = line[1];

        double x2 = line[2];
        double y2 = line[3];

        double dx = x2 - x1;
        double dy = y2 - y1;

        // Prevent division by zero
        if (abs(dx) < 0.001) {
            continue;
        }

        double slope = dy / dx;

        double middleX = (x1 + x2) / 2.0;

        // Slope filtering
        if (abs(slope) < config.minSlope ||
            abs(slope) > config.maxSlope) {

            continue;
        }

        // Left lane
        if (slope < 0 && middleX < center) {

            leftLines.push_back(line);
        }

        // Right lane
        else if (slope > 0 && middleX > center) {

            rightLines.push_back(line);
        }
    }
}

// ========================================
// Lane Calculation
// ========================================

Lane LaneDetector::calculateLane(
    const vector<cv::Vec4i>& lines,
    int width,
    int height
) const {

    Lane lane;

    // Check minimum line count
    if (lines.size() < 2 ||
        lines.size() < static_cast<size_t>(
            config.minLaneSegments
        )) {

        return lane;
    }

    vector<cv::Point2f> points;

    // Allocate memory in advance
    points.reserve(lines.size() * 2);

    for (const auto& line : lines) {

        points.emplace_back(
            static_cast<float>(line[0]),
            static_cast<float>(line[1])
        );

        points.emplace_back(
            static_cast<float>(line[2]),
            static_cast<float>(line[3])
        );
    }

    // Fit a line to detected points
    cv::Vec4f fittedLine;

    cv::fitLine(
        points,
        fittedLine,
        cv::DIST_L2,
        0,
        0.01,
        0.01
    );

    double vx = fittedLine[0];
    double vy = fittedLine[1];

    double x0 = fittedLine[2];
    double y0 = fittedLine[3];

    // Prevent division by zero
    if (abs(vy) < 0.0001) {

        return lane;
    }

    int topY = static_cast<int>(
        height * config.roiTopY
    );

    int bottomY = static_cast<int>(
        height * config.roiBottomY
    );

    double topX =
        x0 + (topY - y0) * vx / vy;

    double bottomX =
        x0 + (bottomY - y0) * vx / vy;

    // Validate coordinates
    if (!isfinite(topX) ||
        !isfinite(bottomX)) {

        return lane;
    }

    if (topX < 0 || topX > width - 1 ||
        bottomX < 0 || bottomX > width - 1) {

        return lane;
    }

    lane.top = cv::Point(
        cvRound(topX),
        topY
    );

    lane.bottom = cv::Point(
        cvRound(bottomX),
        bottomY
    );

    lane.valid = true;

    return lane;
}