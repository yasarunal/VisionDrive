#include "PerformanceOverlay.h"
#include "FrameMetrics.h"

#include <opencv2/core.hpp>

#include <iostream>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

using namespace std;

int passedTests = 0;
int failedTests = 0;

void check(bool condition, const string& testName)
{
    if (condition)
    {
        cout << "[PASS] " << testName << endl;
        passedTests++;
    }
    else
    {
        cout << "[FAIL] " << testName << endl;
        failedTests++;
    }
}

cv::Mat createTestImage()
{
    return cv::Mat(
        720,
        1280,
        CV_8UC3,
        cv::Scalar(100, 100, 100)
    );
}

FrameMetrics createTestMetrics()
{
    FrameMetrics metrics{};

    metrics.resizeTimeMs = 2.0;
    metrics.grayscaleTimeMs = 0.5;
    metrics.gaussianBlurTimeMs = 0.4;
    metrics.cannyTimeMs = 2.5;
    metrics.roiTimeMs = 0.5;
    metrics.houghTimeMs = 4.0;
    metrics.classificationTimeMs = 0.1;
    metrics.laneCalculationTimeMs = 0.1;
    metrics.smoothingTimeMs = 0.1;
    metrics.analysisTimeMs = 0.1;

    metrics.detectionValid = true;

    return metrics;
}

bool imagesEqual(
    const cv::Mat& first,
    const cv::Mat& second)
{
    return first.size() == second.size() &&
           first.type() == second.type() &&
           cv::norm(first, second, cv::NORM_INF) == 0.0;
}

bool rejectsOpacity(double value)
{
    PerformanceOverlay overlay;

    try
    {
        overlay.setOpacity(value);
        return false;
    }
    catch (const invalid_argument&)
    {
        return true;
    }
}

int main()
{
    cout << "========================================" << endl;
    cout << "  VisionDrive PerformanceOverlay Tests  " << endl;
    cout << "========================================" << endl;

    const FrameMetrics metrics = createTestMetrics();

    // Test 1
    {
        PerformanceOverlay overlay;

        check(
            overlay.isEnabled(),
            "Default overlay state"
        );
    }

    // Test 2
    {
        PerformanceOverlay overlay;

        check(
            abs(overlay.getOpacity() - 0.80) < 0.0001,
            "Default opacity"
        );
    }

    // Test 3
    {
        PerformanceOverlay overlay;

        overlay.toggle();

        bool disabled = !overlay.isEnabled();

        overlay.toggle();

        check(
            disabled && overlay.isEnabled(),
            "Toggle functionality"
        );
    }

    // Test 4
    {
        PerformanceOverlay overlay;

        overlay.setEnabled(false);

        bool disabled = !overlay.isEnabled();

        overlay.setEnabled(true);

        check(
            disabled && overlay.isEnabled(),
            "Manual visibility control"
        );
    }

    // Test 5
    {
        PerformanceOverlay overlay;

        overlay.setOpacity(0.45);

        check(
            abs(overlay.getOpacity() - 0.45) < 0.0001,
            "Custom opacity"
        );
    }

    // Test 6
    {
        PerformanceOverlay overlay;

        overlay.setOpacity(0.0);

        bool minimum = overlay.getOpacity() == 0.0;

        overlay.setOpacity(1.0);

        check(
            minimum && overlay.getOpacity() == 1.0,
            "Opacity boundary values"
        );
    }

    // Test 7
    {
        check(
            rejectsOpacity(-0.1) &&
            rejectsOpacity(1.1) &&
            rejectsOpacity(
                numeric_limits<double>::infinity()
            ) &&
            rejectsOpacity(
                numeric_limits<double>::quiet_NaN()
            ),
            "Invalid opacity rejection"
        );
    }

    // Test 8
    {
        PerformanceOverlay overlay;

        cv::Mat image = createTestImage();
        cv::Mat original = image.clone();

        overlay.draw(
            image, metrics, 25.0, 24.9, 16.0
        );

        check(
            !imagesEqual(image, original),
            "Overlay rendering"
        );
    }

    // Test 9
    {
        PerformanceOverlay overlay;

        overlay.setEnabled(false);

        cv::Mat image = createTestImage();
        cv::Mat original = image.clone();

        overlay.draw(
            image, metrics, 25.0, 24.9, 16.0
        );

        check(
            imagesEqual(image, original),
            "Disabled overlay preserves image"
        );
    }

    // Test 10
    {
        PerformanceOverlay overlay;

        cv::Mat image;

        overlay.draw(
            image, metrics, 25.0, 25.0, 15.0
        );

        check(
            image.empty(),
            "Empty image handling"
        );
    }

    // Test 11
    {
        PerformanceOverlay overlay;

        cv::Mat image(
            720,
            1280,
            CV_8UC1,
            cv::Scalar(100)
        );

        cv::Mat original = image.clone();

        overlay.draw(
            image, metrics, 25.0, 25.0, 15.0
        );

        check(
            imagesEqual(image, original),
            "Grayscale image protection"
        );
    }

    // Test 12
    {
        PerformanceOverlay overlay;

        cv::Mat image(
            100,
            100,
            CV_8UC3,
            cv::Scalar(100, 100, 100)
        );

        cv::Mat original = image.clone();

        overlay.draw(
            image, metrics, 25.0, 25.0, 15.0
        );

        check(
            imagesEqual(image, original),
            "Small image protection"
        );
    }

    // Test 13
    {
        PerformanceOverlay overlay;

        cv::Mat image = createTestImage();

        overlay.draw(
            image, metrics, 25.0, 25.0, 16.0
        );

        check(
            image.cols == 1280 &&
            image.rows == 720 &&
            image.type() == CV_8UC3,
            "Image dimensions and type preservation"
        );
    }

    // Test 14
    {
        PerformanceOverlay overlay;

        cv::Mat image = createTestImage();
        cv::Mat original = image.clone();

        overlay.draw(
            image, metrics, 25.0, 25.0, 16.0
        );

        cv::Rect protectedArea(
            400,
            0,
            880,
            720
        );

        check(
            imagesEqual(
                image(protectedArea),
                original(protectedArea)
            ),
            "Outside panel region preservation"
        );
    }

    // Test 15
    {
        PerformanceOverlay overlay;

        cv::Mat image = createTestImage();

        overlay.draw(
            image, metrics, 25.0, 25.0, 16.0
        );

        cv::Vec3b pixel =
            image.at<cv::Vec3b>(642, 50);

        check(
            pixel == cv::Vec3b(90, 230, 90),
            "Green budget indicator"
        );
    }

    // Test 16
    {
        PerformanceOverlay overlay;

        cv::Mat image = createTestImage();

        overlay.draw(
            image, metrics, 25.0, 25.0, 32.0
        );

        cv::Vec3b pixel =
            image.at<cv::Vec3b>(642, 50);

        check(
            pixel == cv::Vec3b(0, 215, 255),
            "Yellow budget indicator"
        );
    }

    // Test 17
    {
        PerformanceOverlay overlay;

        cv::Mat image = createTestImage();

        overlay.draw(
            image, metrics, 25.0, 25.0, 45.0
        );

        cv::Vec3b pixel =
            image.at<cv::Vec3b>(642, 50);

        check(
            pixel == cv::Vec3b(70, 70, 255),
            "Red budget indicator"
        );
    }

    // Test 18
    {
        PerformanceOverlay overlay;

        cv::Mat validImage = createTestImage();
        cv::Mat invalidImage = createTestImage();

        FrameMetrics invalidMetrics = metrics;

        invalidMetrics.detectionValid = false;

        overlay.draw(
            validImage, metrics, 25.0, 25.0, 16.0
        );

        overlay.draw(
            invalidImage,
            invalidMetrics,
            25.0,
            25.0,
            16.0
        );

        check(
            !imagesEqual(validImage, invalidImage),
            "Detection status visualization"
        );
    }

    // Test 19
    {
        PerformanceOverlay overlay;

        cv::Mat image = createTestImage();
        cv::Mat original = image.clone();

        overlay.draw(
            image, metrics, 0.0, 0.0, 0.0
        );

        check(
            !imagesEqual(image, original),
            "Zero FPS handling"
        );
    }

    // Test 20
    {
        PerformanceOverlay overlay;

        cv::Mat image(
            1080,
            1920,
            CV_8UC3,
            cv::Scalar(100, 100, 100)
        );

        cv::Mat original = image.clone();

        overlay.draw(
            image, metrics, 60.0, 59.8, 12.0
        );

        check(
            !imagesEqual(image, original) &&
            image.cols == 1920 &&
            image.rows == 1080,
            "Full HD resolution rendering"
        );
    }

    cout << endl;
    cout << "========== RESULTS ==========" << endl;

    cout << "Total Tests : "
         << passedTests + failedTests << endl;

    cout << "Passed      : "
         << passedTests << endl;

    cout << "Failed      : "
         << failedTests << endl;

    cout << "=============================" << endl;

    return failedTests == 0 ? 0 : 1;
}