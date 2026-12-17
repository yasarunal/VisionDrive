#include <iostream>
#include <string>
#include <stdexcept>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include "Config.h"
#include "ImageProcessor.h"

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
// ImageProcessor Unit Tests
// ========================================

int main() {

    int passed = 0;
    int failed = 0;

    Config config;
    ImageProcessor processor(config);

    cout << "======================================" << endl;
    cout << "   VisionDrive ImageProcessor Tests   " << endl;
    cout << "======================================" << endl;

    // ========================================
    // Test 1: Image Resize
    // ========================================

    cv::Mat image(
        480,
        640,
        CV_8UC3,
        cv::Scalar(255, 255, 255)
    );

    cv::Mat resized = processor.resizeImage(image);

    checkTest(
        resized.cols == config.imageWidth &&
        resized.rows == config.imageHeight &&
        resized.channels() == 3 &&
        image.cols == 640 &&
        image.rows == 480,
        "Image resize functionality",
        passed,
        failed
    );

    // ========================================
    // Test 2: Grayscale Conversion
    // ========================================

    cv::Mat redImage(
        100,
        100,
        CV_8UC3,
        cv::Scalar(0, 0, 255)
    );

    cv::Mat gray = processor.convertToGray(redImage);

    checkTest(
        gray.type() == CV_8UC1 &&
        gray.size() == redImage.size() &&
        gray.at<unsigned char>(50, 50) == 76,
        "Grayscale conversion accuracy",
        passed,
        failed
    );

    // ========================================
    // Test 3: Gaussian Blur
    // ========================================

    cv::Mat impulseImage = cv::Mat::zeros(
        100,
        100,
        CV_8UC1
    );

    impulseImage.at<unsigned char>(50, 50) = 255;

    cv::Mat blurred =
        processor.applyGaussianBlur(impulseImage);

    checkTest(
        blurred.size() == impulseImage.size() &&
        blurred.type() == CV_8UC1 &&
        blurred.at<unsigned char>(50, 50) < 255 &&
        blurred.at<unsigned char>(50, 50) > 0 &&
        blurred.at<unsigned char>(50, 51) > 0 &&
        blurred.at<unsigned char>(0, 0) == 0,
        "Gaussian blur pixel distribution",
        passed,
        failed
    );

    // ========================================
    // Test 4: Canny Edge Detection
    // ========================================

    cv::Mat rectangleImage = cv::Mat::zeros(
        200,
        200,
        CV_8UC1
    );

    cv::rectangle(
        rectangleImage,
        cv::Point(50, 50),
        cv::Point(150, 150),
        cv::Scalar(255),
        cv::FILLED
    );

    cv::Mat blurredRectangle =
        processor.applyGaussianBlur(rectangleImage);

    cv::Mat edges =
        processor.detectEdges(blurredRectangle);

    checkTest(
        edges.type() == CV_8UC1 &&
        edges.size() == rectangleImage.size() &&
        cv::countNonZero(edges) > 0 &&
        edges.at<unsigned char>(100, 100) == 0 &&
        edges.at<unsigned char>(0, 0) == 0,
        "Canny edge detection",
        passed,
        failed
    );

    // ========================================
    // Test 5: Empty Image Exception
    // ========================================

    bool emptyImageException = false;

    try {

        cv::Mat emptyImage;

        processor.resizeImage(emptyImage);
    }

    catch (const invalid_argument&) {

        emptyImageException = true;
    }

    checkTest(
        emptyImageException,
        "Empty image exception handling",
        passed,
        failed
    );

    // ========================================
    // Test 6: Invalid Kernel Size
    // ========================================

    bool invalidKernelException = false;

    config.blurKernelSize = 4;

    try {

        processor.applyGaussianBlur(gray);
    }

    catch (const invalid_argument&) {

        invalidKernelException = true;
    }

    checkTest(
        invalidKernelException,
        "Invalid Gaussian kernel exception",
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