#include <iostream>
#include <string>
#include <vector>
#include <cmath>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include "Config.h"
#include "Lane.h"
#include "LaneDetector.h"

using namespace std;

// ========================================
// Test Helper
// ========================================

void checkTest(
    bool condition,
    const string& testName,
    int& passed,
    int& failed
) {

    if (condition) {

        cout << "[PASS] " << testName << endl;
        passed++;
    }

    else {

        cout << "[FAIL] " << testName << endl;
        failed++;
    }
}

// ========================================
// LaneDetector Unit Tests
// ========================================

int main() {

    int passed = 0;
    int failed = 0;

    Config config;
    LaneDetector detector(config);

    cout << "====================================" << endl;
    cout << "   VisionDrive LaneDetector Tests   " << endl;
    cout << "====================================" << endl;

    // ========================================
    // Test 1: ROI Mask Creation
    // ========================================

    cv::Mat image = cv::Mat::zeros(
        720,
        1280,
        CV_8UC1
    );

    cv::Mat mask = detector.createROI(image);

    checkTest(
        !mask.empty() &&
        mask.size() == image.size() &&
        mask.type() == CV_8UC1 &&
        mask.at<unsigned char>(450, 640) == 255 &&
        mask.at<unsigned char>(50, 50) == 0,
        "ROI mask creation",
        passed,
        failed
    );

    // ========================================
    // Test 2: ROI Application
    // ========================================

    cv::Mat whiteImage(
        720,
        1280,
        CV_8UC1,
        cv::Scalar(255)
    );

    cv::Mat roiImage = detector.applyROI(
        whiteImage,
        mask
    );

    checkTest(
        roiImage.at<unsigned char>(450, 640) == 255 &&
        roiImage.at<unsigned char>(50, 50) == 0 &&
        roiImage.at<unsigned char>(700, 640) == 0 &&
        cv::countNonZero(roiImage != mask) == 0,
        "ROI filtering functionality",
        passed,
        failed
    );

    // ========================================
    // Test 3: Hough Line Detection
    // ========================================

    cv::Mat syntheticImage = cv::Mat::zeros(
        720,
        1280,
        CV_8UC1
    );

    cv::line(
        syntheticImage,
        cv::Point(400, 550),
        cv::Point(600, 370),
        cv::Scalar(255),
        2
    );

    cv::line(
        syntheticImage,
        cv::Point(900, 550),
        cv::Point(680, 370),
        cv::Scalar(255),
        2
    );

    vector<cv::Vec4i> detectedLines =
        detector.detectLines(syntheticImage);

    bool negativeSlopeFound = false;
    bool positiveSlopeFound = false;

    for (const auto& line : detectedLines) {

        double dx = line[2] - line[0];
        double dy = line[3] - line[1];

        if (dx == 0) {
            continue;
        }

        double slope = dy / dx;

        if (slope < -0.3) {
            negativeSlopeFound = true;
        }

        if (slope > 0.3) {
            positiveSlopeFound = true;
        }
    }

    checkTest(
        negativeSlopeFound && positiveSlopeFound,
        "Hough line detection",
        passed,
        failed
    );

    // ========================================
    // Test 4: Lane Classification
    // ========================================

    vector<cv::Vec4i> testLines = {

        cv::Vec4i(400, 550, 600, 370),
        cv::Vec4i(420, 540, 580, 380),

        cv::Vec4i(900, 550, 680, 370),
        cv::Vec4i(880, 540, 700, 380)
    };

    vector<cv::Vec4i> leftLines;
    vector<cv::Vec4i> rightLines;

    detector.classifyLines(
        testLines,
        leftLines,
        rightLines,
        1280
    );

    checkTest(
        leftLines.size() == 2 &&
        rightLines.size() == 2 &&
        leftLines[0] == testLines[0] &&
        leftLines[1] == testLines[1] &&
        rightLines[0] == testLines[2] &&
        rightLines[1] == testLines[3],
        "Left and right lane classification",
        passed,
        failed
    );

    // ========================================
    // Test 5: Horizontal Line Rejection
    // ========================================

    vector<cv::Vec4i> horizontalLines = {

        cv::Vec4i(100, 300, 500, 300),
        cv::Vec4i(700, 400, 1000, 400)
    };

    detector.classifyLines(
        horizontalLines,
        leftLines,
        rightLines,
        1280
    );

    checkTest(
        leftLines.empty() &&
        rightLines.empty(),
        "Horizontal line rejection",
        passed,
        failed
    );

    // ========================================
    // Test 6: Vertical Line Rejection
    // ========================================

    vector<cv::Vec4i> verticalLines = {

        cv::Vec4i(300, 100, 300, 600),
        cv::Vec4i(900, 100, 900, 600)
    };

    detector.classifyLines(
        verticalLines,
        leftLines,
        rightLines,
        1280
    );

    checkTest(
        leftLines.empty() &&
        rightLines.empty(),
        "Vertical line rejection",
        passed,
        failed
    );

    // ========================================
    // Test 7: Lane Coordinate Calculation
    // ========================================

    vector<cv::Vec4i> laneSegments = {

        cv::Vec4i(400, 560, 500, 460),
        cv::Vec4i(500, 460, 600, 360),
        cv::Vec4i(450, 510, 550, 410)
    };

    Lane calculatedLane = detector.calculateLane(
        laneSegments,
        1280,
        720
    );

    int expectedTopY =
        static_cast<int>(720 * config.roiTopY);

    int expectedBottomY =
        static_cast<int>(720 * config.roiBottomY);

    int expectedTopX = 960 - expectedTopY;

    int expectedBottomX = 960 - expectedBottomY;

    checkTest(
        calculatedLane.valid &&
        calculatedLane.top.y == expectedTopY &&
        calculatedLane.bottom.y == expectedBottomY &&
        abs(calculatedLane.top.x - expectedTopX) <= 1 &&
        abs(calculatedLane.bottom.x - expectedBottomX) <= 1,
        "Lane coordinate calculation",
        passed,
        failed
    );

    // ========================================
    // Test 8: Insufficient Line Data
    // ========================================

    vector<cv::Vec4i> insufficientLines = {

        cv::Vec4i(400, 550, 600, 370)
    };

    Lane invalidLane = detector.calculateLane(
        insufficientLines,
        1280,
        720
    );

    checkTest(
        !invalidLane.valid &&
        invalidLane.top == cv::Point(0, 0) &&
        invalidLane.bottom == cv::Point(0, 0),
        "Insufficient line data handling",
        passed,
        failed
    );

    // ========================================
    // Test Summary
    // ========================================

    cout << endl;
    cout << "========== RESULTS ==========" << endl;
    cout << "Total Tests : " << passed + failed << endl;
    cout << "Passed      : " << passed << endl;
    cout << "Failed      : " << failed << endl;
    cout << "=============================" << endl;

    return failed == 0 ? 0 : 1;
}