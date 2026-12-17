#include <iostream>
#include <string>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include "Config.h"
#include "Lane.h"
#include "Visualizer.h"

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
// Visualizer Unit Tests
// ========================================

int main() {

    int passed = 0;
    int failed = 0;

    Config config;
    Visualizer visualizer(config);

    cout << "====================================" << endl;
    cout << "    VisionDrive Visualizer Tests    " << endl;
    cout << "====================================" << endl;

    // Create synthetic image
    cv::Mat image = cv::Mat::zeros(
        720,
        1280,
        CV_8UC3
    );

    cv::Mat originalImage = image.clone();

    // ========================================
    // Test 1: ROI Visualization
    // ========================================

    cv::Mat mask = cv::Mat::zeros(
        720,
        1280,
        CV_8UC1
    );

    cv::rectangle(
        mask,
        cv::Point(400, 300),
        cv::Point(900, 600),
        cv::Scalar(255),
        cv::FILLED
    );

    cv::Mat roiPreview =
        visualizer.drawROIPreview(image, mask);

    cv::Vec3b roiPixel =
        roiPreview.at<cv::Vec3b>(450, 640);

    cv::Vec3b outsidePixel =
        roiPreview.at<cv::Vec3b>(100, 100);

    checkTest(
        roiPreview.size() == image.size() &&
        roiPreview.type() == image.type() &&
        roiPixel[0] == 0 &&
        roiPixel[1] >= 76 &&
        roiPixel[1] <= 77 &&
        roiPixel[2] == 0 &&
        outsidePixel == cv::Vec3b(0, 0, 0),
        "ROI visualization and transparency",
        passed,
        failed
    );

    // ========================================
    // Test 2: Raw Line Drawing
    // ========================================

    vector<cv::Vec4i> lines = {

        cv::Vec4i(100, 200, 500, 200)
    };

    cv::Mat lineImage =
        visualizer.drawLines(image, lines);

    cv::Vec3b linePixel =
        lineImage.at<cv::Vec3b>(200, 300);

    checkTest(
        linePixel == cv::Vec3b(0, 255, 0) &&
        cv::norm(
            image,
            originalImage,
            cv::NORM_INF
        ) == 0,
        "Raw line drawing and image preservation",
        passed,
        failed
    );

    // ========================================
    // Test 3: Classified Line Colors
    // ========================================

    vector<cv::Vec4i> leftLines = {

        cv::Vec4i(200, 500, 400, 300)
    };

    vector<cv::Vec4i> rightLines = {

        cv::Vec4i(800, 300, 1000, 500)
    };

    cv::Mat classifiedImage =
        visualizer.drawClassifiedLines(
            image,
            leftLines,
            rightLines
        );

    cv::Vec3b leftPixel =
        classifiedImage.at<cv::Vec3b>(400, 300);

    cv::Vec3b rightPixel =
        classifiedImage.at<cv::Vec3b>(400, 900);

    checkTest(
        leftPixel == cv::Vec3b(0, 0, 255) &&
        rightPixel == cv::Vec3b(255, 100, 0),
        "Left and right lane color classification",
        passed,
        failed
    );

    // ========================================
    // Test 4: Lane Overlay
    // ========================================

    Lane leftLane;
    Lane rightLane;

    leftLane.top = cv::Point(550, 350);
    leftLane.bottom = cv::Point(350, 600);
    leftLane.valid = true;

    rightLane.top = cv::Point(730, 350);
    rightLane.bottom = cv::Point(930, 600);
    rightLane.valid = true;

    cv::Mat laneImage =
        visualizer.drawLaneOverlay(
            image,
            leftLane,
            rightLane
        );

    cv::Vec3b centerPixel =
        laneImage.at<cv::Vec3b>(500, 640);

    cv::Vec3b outerPixel =
        laneImage.at<cv::Vec3b>(500, 100);

    checkTest(
        centerPixel == cv::Vec3b(0, 60, 0) &&
        outerPixel == cv::Vec3b(0, 0, 0) &&
        laneImage.size() == image.size() &&
        cv::norm(
            image,
            originalImage,
            cv::NORM_INF
        ) == 0,
        "Lane overlay and transparency",
        passed,
        failed
    );

    // ========================================
    // Test 5: Invalid Lane Handling
    // ========================================

    Lane invalidLeft;
    Lane invalidRight;

    cv::Mat invalidResult =
        visualizer.drawLaneOverlay(
            image,
            invalidLeft,
            invalidRight
        );

    cv::Vec3b invalidCenter =
        invalidResult.at<cv::Vec3b>(500, 640);

    cv::Mat warningArea =
        invalidResult(cv::Rect(0, 0, 600, 100));

    vector<cv::Mat> channels;

    cv::split(warningArea, channels);

    checkTest(
        invalidCenter == cv::Vec3b(0, 0, 0) &&
        cv::countNonZero(channels[2]) > 0 &&
        cv::countNonZero(channels[1]) == 0 &&
        cv::countNonZero(channels[0]) == 0,
        "Invalid lane warning handling",
        passed,
        failed
    );

    // ========================================
    // Test Summary
    // ========================================

    cout << endl;
    cout << "========== RESULTS ==========" << endl;
    cout << "Total Tests : " << passed << " + "
         << failed << endl;
    cout << "Passed      : " << passed << endl;
    cout << "Failed      : " << failed << endl;
    cout << "=============================" << endl;

    return failed == 0 ? 0 : 1;
}