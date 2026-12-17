#include <iostream>
#include <algorithm>
#include <vector>
#include <array>
#include <stdexcept>
#include <iomanip>

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>

#include "Config.h"
#include "Lane.h"
#include "LaneAnalysis.h"
#include "ImageProcessor.h"
#include "LaneDetector.h"
#include "LaneAnalyzer.h"
#include "Visualizer.h"

using namespace std;

// ========================================
// Application Information
// ========================================

void printHeader() {

    cout << "====================================" << endl;
    cout << "         VisionDrive v0.1.0         " << endl;
    cout << "====================================" << endl;

    cout << "OpenCV Version: "
         << CV_VERSION << endl;

    cout << endl;
}

// ========================================
// Keyboard Controls
// ========================================

void printControls() {

    cout << endl;

    cout << "========== CONTROLS ==========" << endl;
    cout << "[1] Original Image" << endl;
    cout << "[2] Grayscale" << endl;
    cout << "[3] Gaussian Blur" << endl;
    cout << "[4] Canny Edge Detection" << endl;
    cout << "[5] ROI Mask" << endl;
    cout << "[6] ROI Preview" << endl;
    cout << "[7] ROI Edge Detection" << endl;
    cout << "[8] Hough Lines" << endl;
    cout << "[9] Lane Classification" << endl;
    cout << "[0] Lane Detection" << endl;
    cout << "[A] Lane Analysis" << endl;
    cout << "[+] Increase Threshold" << endl;
    cout << "[-] Decrease Threshold" << endl;
    cout << "[R] Reset Threshold" << endl;
    cout << "[ESC] Exit" << endl;
    cout << "==============================" << endl;
}

// ========================================
// Lane Analysis Information
// ========================================

void printLaneAnalysis(
    const LaneAnalysis& analysis
) {

    cout << endl;

    cout << "========= LANE ANALYSIS =========" << endl;

    if (!analysis.valid) {

        cout << "Status            : INVALID" << endl;
        cout << "Insufficient lane data." << endl;
        cout << "=================================" << endl;

        return;
    }

    cout << fixed << setprecision(2);

    cout << "Status            : VALID" << endl;

    cout << "Center Top        : "
         << analysis.centerTop << endl;

    cout << "Center Bottom     : "
         << analysis.centerBottom << endl;

    cout << "Image Center      : "
         << analysis.imageCenterX
         << " px" << endl;

    cout << "Lane Width        : "
         << analysis.laneWidthPixels
         << " px" << endl;

    cout << "Pixel Offset      : "
         << analysis.offsetPixels
         << " px" << endl;

    cout << "Normalized Offset : "
         << analysis.normalizedOffset * 100.0
         << " %" << endl;

    if (analysis.offsetPixels < 0) {

        cout << "Image Center      : LEFT OF LANE CENTER"
             << endl;
    }

    else if (analysis.offsetPixels > 0) {

        cout << "Image Center      : RIGHT OF LANE CENTER"
             << endl;
    }

    else {

        cout << "Image Center      : CENTERED"
             << endl;
    }

    cout << "=================================" << endl;

    cout << defaultfloat << setprecision(6);
}

// ========================================
// Main Application
// ========================================

int main() {

    try {

        printHeader();

        // ========================================
        // Initialize Configuration and Classes
        // ========================================

        Config config;

        ImageProcessor processor(config);
        LaneDetector detector(config);
        LaneAnalyzer analyzer;
        Visualizer visualizer(config);

        // ========================================
        // Load Image
        // ========================================

        cv::Mat image = cv::imread("assets/road.png");

        if (image.empty()) {

            throw runtime_error(
                "Image could not be loaded."
            );
        }

        cout << "Image loaded successfully." << endl;

        // ========================================
        // Image Preprocessing
        // ========================================

        cv::Mat resizedImage =
            processor.resizeImage(image);

        cv::Mat grayImage =
            processor.convertToGray(resizedImage);

        cv::Mat blurredImage =
            processor.applyGaussianBlur(grayImage);

        // ========================================
        // Region of Interest
        // ========================================

        cv::Mat roiMask =
            detector.createROI(resizedImage);

        cv::Mat roiPreview =
            visualizer.drawROIPreview(
                resizedImage,
                roiMask
            );

        // ========================================
        // Processing Results
        // ========================================

        cv::Mat edgeImage;
        cv::Mat roiImage;
        cv::Mat lineImage;
        cv::Mat classifiedImage;
        cv::Mat laneImage;
        cv::Mat analysisImage;

        vector<cv::Vec4i> lines;
        vector<cv::Vec4i> leftLines;
        vector<cv::Vec4i> rightLines;

        Lane leftLane;
        Lane rightLane;

        LaneAnalysis analysis;

        // ========================================
        // Processing Pipeline
        // ========================================

        auto processImage = [&]() {

            // Canny Edge Detection
            edgeImage =
                processor.detectEdges(blurredImage);

            // Apply ROI
            roiImage =
                detector.applyROI(
                    edgeImage,
                    roiMask
                );

            // Hough Transform
            lines =
                detector.detectLines(roiImage);

            // Lane Classification
            detector.classifyLines(
                lines,
                leftLines,
                rightLines,
                resizedImage.cols
            );

            // Calculate Left Lane
            leftLane =
                detector.calculateLane(
                    leftLines,
                    resizedImage.cols,
                    resizedImage.rows
                );

            // Calculate Right Lane
            rightLane =
                detector.calculateLane(
                    rightLines,
                    resizedImage.cols,
                    resizedImage.rows
                );

            // Geometric Lane Analysis
            analysis =
                analyzer.analyze(
                    leftLane,
                    rightLane,
                    resizedImage.cols
                );

            // Draw Hough Lines
            lineImage =
                visualizer.drawLines(
                    resizedImage,
                    lines
                );

            // Draw Classified Lines
            classifiedImage =
                visualizer.drawClassifiedLines(
                    resizedImage,
                    leftLines,
                    rightLines
                );

            // Draw Lane Overlay
            laneImage =
                visualizer.drawLaneOverlay(
                    resizedImage,
                    leftLane,
                    rightLane
                );

            // Draw Lane Analysis
            analysisImage =
                visualizer.drawLaneAnalysis(
                    resizedImage,
                    leftLane,
                    rightLane,
                    analysis
                );

            // ========================================
            // Detection Statistics
            // ========================================

            cout << endl;

            cout << "======== DETECTION DATA ========" << endl;

            cout << "Low Threshold  : "
                 << config.lowThreshold << endl;

            cout << "High Threshold : "
                 << config.getHighThreshold() << endl;

            cout << "Total Edges    : "
                 << cv::countNonZero(edgeImage) << endl;

            cout << "ROI Edges      : "
                 << cv::countNonZero(roiImage) << endl;

            cout << "Detected Lines : "
                 << lines.size() << endl;

            cout << "Left Lines     : "
                 << leftLines.size() << endl;

            cout << "Right Lines    : "
                 << rightLines.size() << endl;

            cout << "Rejected Lines : "
                 << lines.size()
                    - leftLines.size()
                    - rightLines.size()
                 << endl;

            if (leftLane.valid) {

                cout << "Left Top       : "
                     << leftLane.top << endl;

                cout << "Left Bottom    : "
                     << leftLane.bottom << endl;

                cout << "Left Length    : "
                     << leftLane.getLength()
                     << " px" << endl;
            }

            if (rightLane.valid) {

                cout << "Right Top      : "
                     << rightLane.top << endl;

                cout << "Right Bottom   : "
                     << rightLane.bottom << endl;

                cout << "Right Length   : "
                     << rightLane.getLength()
                     << " px" << endl;
            }

            cout << "================================" << endl;

            // Print geometric analysis
            printLaneAnalysis(analysis);
        };

        // Initial processing
        processImage();

        printControls();

        // ========================================
        // Display Configuration
        // ========================================

        cv::namedWindow(
            "VisionDrive",
            cv::WINDOW_NORMAL
        );

        cv::resizeWindow(
            "VisionDrive",
            config.windowWidth,
            config.windowHeight
        );

        // Display modes
        array<const cv::Mat*, 11> displayModes = {

            &laneImage,          // 0
            &resizedImage,       // 1
            &grayImage,          // 2
            &blurredImage,       // 3
            &edgeImage,          // 4
            &roiMask,            // 5
            &roiPreview,         // 6
            &roiImage,           // 7
            &lineImage,          // 8
            &classifiedImage,    // 9
            &analysisImage       // A
        };

        int currentMode = 1;

        // ========================================
        // Application Loop
        // ========================================

        while (true) {

            cv::imshow(
                "VisionDrive",
                *displayModes[currentMode]
            );

            int key = cv::waitKey(
                config.waitKeyDelay
            );

            if (key == 27 ||
                cv::getWindowProperty(
                    "VisionDrive",
                    cv::WND_PROP_VISIBLE
                ) < 1) {

                break;
            }

            // Numeric display controls
            if (key >= '0' && key <= '9') {

                currentMode = key - '0';

                cout << "Mode: "
                     << currentMode << endl;
            }

            bool update = false;

            switch (key) {

                case 'a':
                case 'A':

                    currentMode = 10;

                    cout << "Mode: Lane Analysis"
                         << endl;

                    printLaneAnalysis(analysis);

                    break;

                case '+':
                case '=':

                    config.lowThreshold = min(
                        config.lowThreshold
                            + config.thresholdStep,
                        config.maxThreshold
                    );

                    update = true;
                    break;

                case '-':

                    config.lowThreshold = max(
                        config.lowThreshold
                            - config.thresholdStep,
                        config.minThreshold
                    );

                    update = true;
                    break;

                case 'r':
                case 'R':

                    config.lowThreshold =
                        config.defaultThreshold;

                    update = true;
                    break;
            }

            // Recalculate results
            if (update) {

                processImage();

                if (currentMode >= 1 &&
                    currentMode <= 3) {

                    currentMode = 0;
                }
            }
        }

        // Close application
        cv::destroyAllWindows();

        cout << endl;

        cout << "VisionDrive terminated successfully."
             << endl;

        return 0;
    }

    // ========================================
    // Exception Handling
    // ========================================

    catch (const cv::Exception& error) {

        cerr << "OpenCV Error: "
             << error.what() << endl;

        return 1;
    }

    catch (const exception& error) {

        cerr << "Application Error: "
             << error.what() << endl;

        return 1;
    }
}