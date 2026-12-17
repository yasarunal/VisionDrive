#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <vector>
#include <chrono>
#include <sstream>
#include <string>
#include <cstdint>

#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include "Config.h"
#include "VideoEngine.h"
#include "VideoInfo.h"
#include "ImageProcessor.h"
#include "LaneDetector.h"
#include "LaneAnalyzer.h"
#include "LaneAnalysis.h"
#include "LaneSmoother.h"
#include "Visualizer.h"

#include "FrameMetrics.h"
#include "PerformanceMetrics.h"
#include "PerformanceMonitor.h"
#include "PerformanceTimer.h"
#include "FPSCounter.h"
#include "FramePacer.h"
#include "MetricsExporter.h"
#include <fstream>
#include <locale>
#include "PerformanceOverlay.h"

using namespace std;

// ========================================
// Video Configuration
// ========================================

Config createVideoConfig() {

    Config config;

    config.roiBottomLeftX = 0.12;
    config.roiTopLeftX = 0.465;
    config.roiTopRightX = 0.55;
    config.roiBottomRightX = 0.95;

    config.roiTopY = 0.60;
    config.roiBottomY = 0.92;

    return config;
}

// ========================================
// Video Information
// ========================================

void printVideoInfo(const VideoInfo& info) {

    cout << fixed << setprecision(2);

    cout << "========================================" << endl;
    cout << "       VisionDrive Video Engine         " << endl;
    cout << "              v0.3.1                    " << endl;
    cout << "========================================" << endl;

    cout << "File Name       : "
         << info.fileName << endl;

    cout << "Resolution      : "
         << info.width << " x "
         << info.height << endl;

    cout << "Source FPS      : "
         << info.fps << endl;

    cout << "Total Frames    : "
         << info.totalFrames << endl;

    cout << "Duration        : "
         << info.getDurationSeconds()
         << " seconds" << endl;

    cout << "Aspect Ratio    : "
         << info.getAspectRatio() << endl;

    cout << "Frame Interval  : "
         << info.getFrameIntervalMs()
         << " ms" << endl;

    cout << "========================================" << endl;
}

// ========================================
// Keyboard Controls
// ========================================

void printControls() {

    cout << endl;

    cout << "========== CONTROLS ==========" << endl;
    cout << "[1] Original Video" << endl;
    cout << "[2] Grayscale" << endl;
    cout << "[3] Gaussian Blur" << endl;
    cout << "[4] Canny Edge Detection" << endl;
    cout << "[5] ROI Mask" << endl;
    cout << "[6] ROI Preview" << endl;
    cout << "[7] ROI Edges" << endl;
    cout << "[8] Hough Lines" << endl;
    cout << "[9] Lane Classification" << endl;
    cout << "[0] Lane Detection" << endl;
    cout << "[A] Lane Analysis" << endl;

    cout << "------------------------------" << endl;

    cout << "[S] Toggle EMA Smoothing" << endl;
    cout << "[+] Increase Alpha" << endl;
    cout << "[-] Decrease Alpha" << endl;
    cout << "[D] Default Alpha" << endl;

    cout << "------------------------------" << endl;

    cout << "[F] Toggle Performance Overlay" << endl;
    cout << "[E] Export CSV and TXT report" << endl;
    cout << "[P] Performance Report" << endl;

    cout << "------------------------------" << endl;

    cout << "[SPACE] Pause / Resume" << endl;
    cout << "[N] Next Frame" << endl;
    cout << "[B] Previous Frame" << endl;
    cout << "[J] Backward 5 Seconds" << endl;
    cout << "[L] Forward 5 Seconds" << endl;
    cout << "[R] Restart Video" << endl;
    cout << "[ESC] Exit" << endl;

    cout << "==============================" << endl;
}

// ========================================
// Performance Report
// ========================================

void printPerformanceReport(
    const PerformanceMetrics& metrics
) {

    if (!metrics.hasData()) {

        cout << endl;
        cout << "No performance data available." << endl;

        return;
    }

    cout << fixed << setprecision(3);

    cout << endl;
    cout << endl;

    cout << "============================================" << endl;
    cout << "       VISIONDRIVE PERFORMANCE REPORT       " << endl;
    cout << "============================================" << endl;

    // Frame statistics
    cout << "Total Frames          : "
         << metrics.totalFrames << endl;

    cout << "Valid Frames          : "
         << metrics.validFrames << endl;

    cout << "Invalid Frames        : "
         << metrics.invalidFrames << endl;

    cout << "Detection Rate        : "
         << metrics.detectionRate
         << " %" << endl;

    // FPS statistics
    cout << endl;
    cout << "---------------- FPS -----------------------" << endl;

    cout << "Source FPS            : "
         << metrics.sourceFPS << endl;

    cout << "Processing FPS        : "
         << metrics.averageProcessingFPS << endl;

    cout << "Frame Throughput FPS  : "
         << metrics.averageFPS << endl;

    cout << "Minimum Throughput    : "
         << metrics.minimumFPS << endl;

    cout << "Maximum Throughput    : "
         << metrics.maximumFPS << endl;

    // Latency statistics
    cout << endl;
    cout << "-------------- LATENCY ---------------------" << endl;

    cout << "Average               : "
         << metrics.averageProcessingTimeMs
         << " ms" << endl;

    cout << "Minimum               : "
         << metrics.minimumProcessingTimeMs
         << " ms" << endl;

    cout << "Maximum               : "
         << metrics.maximumProcessingTimeMs
         << " ms" << endl;

    cout << "Median                : "
         << metrics.medianProcessingTimeMs
         << " ms" << endl;

    cout << "Standard Deviation    : "
         << metrics.processingStdDevMs
         << " ms" << endl;

    cout << "P95                   : "
         << metrics.p95ProcessingTimeMs
         << " ms" << endl;

    cout << "P99                   : "
         << metrics.p99ProcessingTimeMs
         << " ms" << endl;

    // Algorithm profiling
    cout << endl;
    cout << "------------- PROFILING --------------------" << endl;

    cout << "Video Decode          : "
         << metrics.averageDecodeTimeMs
         << " ms" << endl;

    cout << "Resize                : "
         << metrics.averageResizeTimeMs
         << " ms" << endl;

    cout << "Grayscale             : "
         << metrics.averageGrayscaleTimeMs
         << " ms" << endl;

    cout << "Gaussian Blur         : "
         << metrics.averageGaussianBlurTimeMs
         << " ms" << endl;

    cout << "Canny                 : "
         << metrics.averageCannyTimeMs
         << " ms" << endl;

    cout << "ROI                   : "
         << metrics.averageROITimeMs
         << " ms" << endl;

    cout << "Hough Transform       : "
         << metrics.averageHoughTimeMs
         << " ms" << endl;

    cout << "Classification        : "
         << metrics.averageClassificationTimeMs
         << " ms" << endl;

    cout << "Lane Calculation      : "
         << metrics.averageLaneCalculationTimeMs
         << " ms" << endl;

    cout << "EMA Smoothing         : "
         << metrics.averageSmoothingTimeMs
         << " ms" << endl;

    cout << "Lane Analysis         : "
         << metrics.averageAnalysisTimeMs
         << " ms" << endl;

    cout << "Visualization         : "
         << metrics.averageVisualizationTimeMs
         << " ms" << endl;

    // Lane detection statistics
    cout << endl;
    cout << "------------- DETECTION --------------------" << endl;

    cout << "Average Lines         : "
         << metrics.averageDetectedLines << endl;

    cout << "Average Left Lines    : "
         << metrics.averageLeftLines << endl;

    cout << "Average Right Lines   : "
         << metrics.averageRightLines << endl;

    // Stability statistics
    cout << endl;
    cout << "------------- STABILITY --------------------" << endl;

    cout << "Valid Frame Pairs     : "
         << metrics.validFramePairs << endl;

    cout << "Average Raw Offset    : "
         << metrics.averageRawOffsetPixels
         << " px" << endl;

    cout << "Average Smooth Offset : "
         << metrics.averageSmoothedOffsetPixels
         << " px" << endl;

    cout << "Raw Variation         : "
         << metrics.averageRawVariationPixels
         << " px" << endl;

    cout << "Smoothed Variation    : "
         << metrics.averageSmoothedVariationPixels
         << " px" << endl;

    cout << "Smoothing Reduction   : "
         << metrics.smoothingReductionPercent
         << " %" << endl;

    // Frame budget statistics
    cout << endl;
    cout << "------------- FRAME BUDGET -----------------" << endl;

    cout << "Frame Budget          : "
         << metrics.frameBudgetMs
         << " ms" << endl;

    cout << "Average Frame Time    : "
         << metrics.averageFrameTimeMs
         << " ms" << endl;

    cout << "Over Budget Frames    : "
         << metrics.overBudgetFrames << endl;

    cout << "Over Budget Rate      : "
         << metrics.overBudgetPercentage
         << " %" << endl;

    cout << "Total Processing Time : "
         << metrics.totalProcessingTimeMs
         << " ms" << endl;

    cout << "Total Frame Work Time : "
         << metrics.totalActiveTimeSeconds
         << " s" << endl;

    cout << "============================================" << endl;

    cout << endl;
    cout << setprecision(2);
}

// ========================================
// Draw Smoothing Information
// ========================================

void drawSmoothingInfo(
    cv::Mat& image,
    bool enabled,
    double alpha
) {

    if (image.empty() ||
        image.cols < 350 ||
        image.rows < 140) {

        return;
    }

    cv::Rect panelRect(25, 75, 300, 55);

    cv::Mat panel = image(panelRect);

    cv::Mat background(
        panel.size(),
        panel.type(),
        cv::Scalar(15, 15, 15)
    );

    cv::addWeighted(
        panel,
        0.25,
        background,
        0.75,
        0,
        panel
    );

    cv::Scalar statusColor = enabled
        ? cv::Scalar(100, 230, 100)
        : cv::Scalar(80, 80, 255);

    string status = enabled
        ? "EMA ON"
        : "EMA OFF";

    cv::putText(
        image,
        status,
        cv::Point(38, 109),
        cv::FONT_HERSHEY_SIMPLEX,
        0.65,
        statusColor,
        2,
        cv::LINE_AA
    );

    ostringstream alphaText;

    alphaText << fixed
              << setprecision(2)
              << "Alpha: "
              << alpha;

    cv::putText(
        image,
        alphaText.str(),
        cv::Point(165, 109),
        cv::FONT_HERSHEY_SIMPLEX,
        0.60,
        cv::Scalar(69, 154, 217),
        2,
        cv::LINE_AA
    );

    cv::rectangle(
        image,
        panelRect,
        cv::Scalar(69, 154, 217),
        1
    );
}

// ========================================
// Main Application
// ========================================

int main(int argc, char* argv[]) {

    const bool legacyTiming =
        argc == 2 && std::string(argv[1]) == "--legacy-timing";

    if (argc > 1 && !legacyTiming) {
        cerr << "Usage: VideoPlayback.exe [--legacy-timing]" << endl;
        return 1;
    }

    try {

        Config config = createVideoConfig();

        const double defaultAlpha =
            config.smoothingAlpha;

        // Initialize objects
        VideoEngine video;

        ImageProcessor processor(config);
        LaneDetector detector(config);
        LaneAnalyzer analyzer;
        Visualizer visualizer(config);

        LaneSmoother leftSmoother(
            config.smoothingAlpha
        );

        LaneSmoother rightSmoother(
            config.smoothingAlpha
        );

        // Open video
        if (!video.open("assets/videos/road.mp4")) {

            cerr << "Video could not be opened!"
                 << endl;

            return 1;
        }

        const VideoInfo& info = video.getVideoInfo();

        // Initialize performance monitor
        PerformanceMonitor monitor(info.fps);

        if (info.totalFrames > 0) {

            monitor.reserve(
                static_cast<size_t>(info.totalFrames)
            );
        }

        printVideoInfo(info);
        printControls();

        // Window configuration
        const string windowName =
            "VisionDrive - Video Analysis";

        cv::namedWindow(
            windowName,
            cv::WINDOW_NORMAL
        );

        cv::resizeWindow(
            windowName,
            config.windowWidth,
            config.windowHeight
        );

        double frameInterval =
            info.getFrameIntervalMs();

        if (!std::isfinite(frameInterval) || frameInterval <= 0.0) {

            frameInterval = 33.0;
        }

        // Image data
        cv::Mat frame;
        cv::Mat resizedImage;
        cv::Mat grayImage;
        cv::Mat blurredImage;
        cv::Mat edgeImage;
        cv::Mat roiMask;
        cv::Mat roiImage;
        cv::Mat displayImage;

        // Line segments
        vector<cv::Vec4i> lines;
        vector<cv::Vec4i> leftLines;
        vector<cv::Vec4i> rightLines;

        // Lane data
        Lane rawLeftLane;
        Lane rawRightLane;

        Lane smoothLeftLane;
        Lane smoothRightLane;

        Lane leftLane;
        Lane rightLane;

        LaneAnalysis rawAnalysis;
        LaneAnalysis smoothAnalysis;
        LaneAnalysis analysis;

        // Application state
        bool paused = false;
        bool finished = false;
        bool readNext = true;
        bool refreshDisplay = false;

        bool smoothingEnabled =
            config.smoothingEnabled;

        int currentMode = 10;

        FPSCounter fpsCounter;
        const double targetFPS = std::isfinite(info.fps) && info.fps > 0.0
            ? info.fps : 1000.0 / frameInterval;
        FramePacer pacer(targetFPS);

        // Playback stats cover continuous playback since the last seek.
        // Repainting a paused frame and manual stepping are excluded.
        auto printTiming = [&](std::ostream& out) {
            out << fixed << setprecision(3)
                 << "\n========== PLAYBACK TIMING ==========\n"
                 << "Timing mode          : "
                 << (legacyTiming ? "Legacy" : "FramePacer") << '\n'
                 << "Target FPS           : " << targetFPS << '\n'
                 << "Playback frames      : " << fpsCounter.getTotalFrames() << '\n'
                 << "Active intervals (s) : " << fpsCounter.getElapsedSeconds() << '\n'
                 << "Average Actual FPS   : ";
            if (fpsCounter.getElapsedSeconds() > 0.0)
                out << fpsCounter.getAverageFPS() << '\n';
            else
                out << "N/A\n";

            if (!legacyTiming) {
                out << "Scheduled deadlines  : " << pacer.getScheduledFrames() << '\n'
                     << "Late (>1 ms)         : " << pacer.getLateFrames() << '\n'
                     << "Late rate (%)        : " << pacer.getLateFrameRate() << '\n'
                     << "Mean wait (ms)       : " << pacer.getAverageWaitTimeMs() << '\n'
                     << "Mean lateness (ms)   : " << pacer.getAverageLatenessMs() << '\n'
                     << "Max lateness (ms)    : " << pacer.getMaximumLatenessMs() << '\n'
                     << "Resync count         : " << pacer.getResyncCount() << '\n';
            }
            out << "=====================================" << endl;
        };

        MetricsExporter exporter;
        auto exportMetrics = [&]() {
            if (monitor.empty()) {
                cout << "\nNo frames available for export." << endl;
                return;
            }
            cout << "\nExporting " << monitor.getFrameCount() << " samples..." << endl;
            try {
                const auto csvPath = exporter.exportCSV(monitor);
                cout << "CSV saved: " << csvPath << endl;
            } catch (const std::exception& ex) {
                cerr << "CSV export failed: " << ex.what() << endl;
            }

            try {
                const auto reportPath = exporter.exportSummary(monitor);
                cout << "Summary saved: " << reportPath << endl;
                try {
                    std::ofstream report;
                    report.exceptions(std::ios::badbit | std::ios::failbit);
                    report.imbue(std::locale::classic());
                    report.open(reportPath, std::ios::app);
                    report << "\nFrame metrics: all samples since restart.\n"
                           << "Playback timing: since last seek or restart, excluding manual steps.\n";
                    printTiming(report);
                    report.close();
                    cout << "Playback timing appended." << endl;
                } catch (const std::exception& ex) {
                    cerr << "Timing section incomplete: " << ex.what() << endl;
                }
            } catch (const std::exception& ex) {
                cerr << "Summary export failed: " << ex.what() << endl;
            }
        };

        PerformanceOverlay overlay;
        FrameMetrics displayedMetrics{};
        double previousWorkMs = 0.0;
        cv::Mat panelImage;

        // Start a new timing window after a discontinuous seek.
        auto resetPlaybackTiming = [&]() {
            fpsCounter.reset();
            pacer.reset();
            if (paused) {
                fpsCounter.pause();
                pacer.pause();
            }
            displayedMetrics = FrameMetrics{};
            previousWorkMs = 0.0;
        };

        // ========================================
        // Reset Filters
        // ========================================

        auto resetFilters = [&]() {

            leftSmoother.reset();
            rightSmoother.reset();

            smoothLeftLane.reset();
            smoothRightLane.reset();

            smoothAnalysis.reset();
        };

        // ========================================
        // Select Analysis Output
        // ========================================

        auto updateAnalysis = [&]() {

            if (smoothingEnabled) {

                leftLane = smoothLeftLane;
                rightLane = smoothRightLane;

                analysis = smoothAnalysis;
            }

            else {

                leftLane = rawLeftLane;
                rightLane = rawRightLane;

                analysis = rawAnalysis;
            }
        };

        // ========================================
        // Change Alpha
        // ========================================

        auto updateAlpha = [&](double newAlpha) {

            config.smoothingAlpha = clamp(
                newAlpha,
                config.smoothingMinAlpha,
                config.smoothingMaxAlpha
            );

            leftSmoother.setAlpha(
                config.smoothingAlpha
            );

            rightSmoother.setAlpha(
                config.smoothingAlpha
            );

            monitor.startNewSegment();

            cout << endl;

            cout << "EMA Alpha: "
                 << config.smoothingAlpha
                 << endl;

            refreshDisplay = true;
        };

        // ========================================
        // Render Selected Display Mode
        // ========================================

        auto renderFrame = [&](const FrameMetrics& sample) {

            switch (currentMode) {

                case 1:
                    displayImage = resizedImage;
                    break;

                case 2:
                    displayImage = grayImage;
                    break;

                case 3:
                    displayImage = blurredImage;
                    break;

                case 4:
                    displayImage = edgeImage;
                    break;

                case 5:
                    displayImage = roiMask;
                    break;

                case 6:

                    displayImage =
                        visualizer.drawROIPreview(
                            resizedImage,
                            roiMask
                        );

                    break;

                case 7:
                    displayImage = roiImage;
                    break;

                case 8:

                    displayImage =
                        visualizer.drawLines(
                            resizedImage,
                            lines
                        );

                    break;

                case 9:

                    displayImage =
                        visualizer.drawClassifiedLines(
                            resizedImage,
                            leftLines,
                            rightLines
                        );

                    break;

                case 0:

                    displayImage =
                        visualizer.drawLaneOverlay(
                            resizedImage,
                            leftLane,
                            rightLane
                        );

                    drawSmoothingInfo(
                        displayImage,
                        smoothingEnabled,
                        config.smoothingAlpha
                    );

                    break;

                case 10:

                    displayImage =
                        visualizer.drawLaneAnalysis(
                            resizedImage,
                            leftLane,
                            rightLane,
                            analysis
                        );

                    drawSmoothingInfo(
                        displayImage,
                        smoothingEnabled,
                        config.smoothingAlpha
                    );

                    break;
            }

            if (!overlay.isEnabled()) {
                cv::imshow(windowName, displayImage);
                return;
            }

            // The source may alias a cached frame or the persistent ROI mask.
            if (displayImage.channels() == 1) {
                cv::cvtColor(displayImage, panelImage, cv::COLOR_GRAY2BGR);
            } else {
                displayImage.copyTo(panelImage);
            }

            overlay.draw(panelImage, sample, info.fps,
                         fpsCounter.getFPS(), previousWorkMs);
            cv::imshow(windowName, panelImage);
        };

        // ========================================
        // Main Processing Loop
        // ========================================

        while (true) {

            PerformanceTimer loopTimer;

            loopTimer.start();

            if (readNext) {

                // Anchor the first deadline before decoding, outside work timing.
                if (!legacyTiming && !paused && !pacer.isInitialized()) {
                    pacer.start();
                }
                FrameMetrics metrics{};

                PerformanceTimer frameTimer;

                frameTimer.start();

                // ========================================
                // Video Decoding
                // ========================================

                cv::Mat nextFrame;

                bool readSuccess = false;

                metrics.decodeTimeMs =
                    PerformanceTimer::measure([&]() {

                        readSuccess =
                            video.readFrame(nextFrame);
                    });

                if (!readSuccess) {

                    if (frame.empty()) {

                        cerr << "No frames decoded."
                             << endl;

                        return 1;
                    }

                    paused = true;
                    finished = true;
                    fpsCounter.pause();
                    pacer.pause();
                    refreshDisplay = true;
                    readNext = false;

                    cout << endl;
                    cout << "Playback stopped." << endl;

                    printPerformanceReport(
                        monitor.calculateMetrics()
                    );
                    printTiming(cout);

                    cout << "Press R to restart." << endl;
                }

                else {

                    frame = nextFrame;

                    metrics.frameIndex =
                        video.getCurrentFrame() - 1;

                    metrics.timestampSeconds =
                        info.fps > 0.0
                        ? metrics.frameIndex / info.fps
                        : 0.0;

                    metrics.smoothingEnabled =
                        smoothingEnabled;

                    metrics.smoothingAlpha =
                        config.smoothingAlpha;

                    // ========================================
                    // Resize
                    // ========================================

                    metrics.resizeTimeMs =
                        PerformanceTimer::measure([&]() {

                            resizedImage =
                                processor.resizeImage(
                                    frame
                                );
                        });

                    // ========================================
                    // Grayscale
                    // ========================================

                    metrics.grayscaleTimeMs =
                        PerformanceTimer::measure([&]() {

                            grayImage =
                                processor.convertToGray(
                                    resizedImage
                                );
                        });

                    // ========================================
                    // Gaussian Blur
                    // ========================================

                    metrics.gaussianBlurTimeMs =
                        PerformanceTimer::measure([&]() {

                            blurredImage =
                                processor.applyGaussianBlur(
                                    grayImage
                                );
                        });

                    // ========================================
                    // Canny Edge Detection
                    // ========================================

                    metrics.cannyTimeMs =
                        PerformanceTimer::measure([&]() {

                            edgeImage =
                                processor.detectEdges(
                                    blurredImage
                                );
                        });

                    // ========================================
                    // Region of Interest
                    // ========================================

                    metrics.roiTimeMs =
                        PerformanceTimer::measure([&]() {

                            if (roiMask.empty()) {

                                roiMask =
                                    detector.createROI(
                                        resizedImage
                                    );
                            }

                            roiImage =
                                detector.applyROI(
                                    edgeImage,
                                    roiMask
                                );
                        });

                    // ========================================
                    // Hough Transform
                    // ========================================

                    metrics.houghTimeMs =
                        PerformanceTimer::measure([&]() {

                            lines =
                                detector.detectLines(
                                    roiImage
                                );
                        });

                    // ========================================
                    // Lane Classification
                    // ========================================

                    metrics.classificationTimeMs =
                        PerformanceTimer::measure([&]() {

                            detector.classifyLines(
                                lines,
                                leftLines,
                                rightLines,
                                resizedImage.cols
                            );
                        });

                    // ========================================
                    // Lane Calculation
                    // ========================================

                    metrics.laneCalculationTimeMs =
                        PerformanceTimer::measure([&]() {

                            rawLeftLane =
                                detector.calculateLane(
                                    leftLines,
                                    resizedImage.cols,
                                    resizedImage.rows
                                );

                            rawRightLane =
                                detector.calculateLane(
                                    rightLines,
                                    resizedImage.cols,
                                    resizedImage.rows
                                );
                        });

                    // ========================================
                    // Raw Lane Analysis
                    // ========================================

                    metrics.analysisTimeMs =
                        PerformanceTimer::measure([&]() {

                            rawAnalysis =
                                analyzer.analyze(
                                    rawLeftLane,
                                    rawRightLane,
                                    resizedImage.cols
                                );
                        });

                    // ========================================
                    // EMA Smoothing
                    // ========================================

                    metrics.smoothingTimeMs =
                        PerformanceTimer::measure([&]() {

                            if (rawAnalysis.valid) {

                                smoothLeftLane =
                                    leftSmoother.smooth(
                                        rawLeftLane
                                    );

                                smoothRightLane =
                                    rightSmoother.smooth(
                                        rawRightLane
                                    );
                            }

                            else {

                                resetFilters();
                            }
                        });

                    // ========================================
                    // Smoothed Lane Analysis
                    // ========================================

                    metrics.analysisTimeMs +=
                        PerformanceTimer::measure([&]() {

                            smoothAnalysis =
                                analyzer.analyze(
                                    smoothLeftLane,
                                    smoothRightLane,
                                    resizedImage.cols
                                );

                            updateAnalysis();
                        });

                    // ========================================
                    // Detection Statistics
                    // ========================================

                    metrics.detectedLines =
                        static_cast<int>(lines.size());

                    metrics.leftLines =
                        static_cast<int>(leftLines.size());

                    metrics.rightLines =
                        static_cast<int>(rightLines.size());

                    metrics.detectionValid =
                        rawAnalysis.valid &&
                        smoothAnalysis.valid;

                    metrics.rawOffsetPixels =
                        rawAnalysis.offsetPixels;

                    metrics.smoothedOffsetPixels =
                        smoothAnalysis.offsetPixels;

                    metrics.laneWidthPixels =
                        analysis.laneWidthPixels;

                    // ========================================
                    // Visualization
                    // ========================================

                    metrics.visualizationTimeMs =
                        PerformanceTimer::measure([&]() {

                            // Only sample newly played frames, never paused redraws.
                            if (!paused) fpsCounter.update();
                            previousWorkMs = displayedMetrics.totalFrameTimeMs;
                            renderFrame(metrics);
                        });

                    // ========================================
                    // Complete Frame Measurement
                    // ========================================

                    metrics.totalFrameTimeMs =
                        frameTimer.stop();

                    displayedMetrics = metrics;
                    monitor.addFrame(metrics);

                    // ========================================
                    // Live Terminal Information
                    // ========================================

                    cout << "\r";

                    cout << "Frame: "
                         << video.getCurrentFrame()
                         << "/"
                         << info.totalFrames;

                    cout << " | Processing: "
                         << metrics.getProcessingTimeMs()
                         << " ms";

                    cout << " | Actual FPS: ";
                    if (fpsCounter.getFPS() > 0.0) {
                        cout << fpsCounter.getFPS();
                    } else {
                        cout << "--";
                    }

                    cout << " | EMA: "
                         << (smoothingEnabled ? "ON" : "OFF");

                    cout << " | Offset: ";

                    if (analysis.valid) {

                        cout << analysis.offsetPixels
                             << " px";
                    }

                    else {

                        cout << "N/A";
                    }

                    cout << "        " << flush;

                    readNext = false;
                    refreshDisplay = false;
                }
            }

            // Refresh paused frame without recording it again
            if (refreshDisplay && !frame.empty()) {

                renderFrame(displayedMetrics);

                refreshDisplay = false;
            }

            // ========================================
            // Playback Timing
            // ========================================

            double elapsedMs = loopTimer.stop();

            int delay = max(
                1,
                static_cast<int>(
                    round(frameInterval - elapsedMs)
                )
            );

            // Pump the GUI once. Only legacy playback uses waitKey as its timer.
            const int key = cv::waitKey(paused ? 30 : (legacyTiming ? delay : 1));

            // ========================================
            // Safe Window Exit
            // ========================================

            if (key == 27) {

                break;
            }

            try {

                double visibility =
                    cv::getWindowProperty(
                        windowName,
                        cv::WND_PROP_VISIBLE
                    );

                if (visibility < 1) {

                    break;
                }
            }

            catch (const cv::Exception& error) {

                if (error.code == cv::Error::StsNullPtr &&
                    error.func == "cvGetPropVisible_QT") {

                    break;
                }

                throw;
            }

            // ========================================
            // Display Mode Selection
            // ========================================

            if (key >= '0' && key <= '9') {

                currentMode = key - '0';

                refreshDisplay = true;
            }

            // ========================================
            // Keyboard Controls
            // ========================================

            switch (key) {

                case 'a':
                case 'A':

                    currentMode = 10;
                    refreshDisplay = true;

                    break;

                case 'f':
                case 'F':
                    overlay.toggle();
                    refreshDisplay = true;
                    cout << endl << "Performance overlay: "
                         << (overlay.isEnabled() ? "ON" : "OFF") << endl;
                    break;

                case 'e':
                case 'E':
                {
                    // Exclude synchronous disk I/O from active playback intervals.
                    const bool playing = !paused && !finished;
                    if (playing) {
                        fpsCounter.pause();
                        if (!legacyTiming) pacer.pause();
                    }
                    exportMetrics();
                    if (playing) {
                        fpsCounter.resume();
                        if (!legacyTiming) pacer.resume();
                        readNext = true;
                    }
                    break;
                }

                // Performance report
                case 'p':
                case 'P':

                    printPerformanceReport(
                        monitor.calculateMetrics()
                    );
                    printTiming(cout);

                    break;

                // Toggle EMA
                case 's':
                case 'S':

                    smoothingEnabled =
                        !smoothingEnabled;

                    monitor.startNewSegment();

                    updateAnalysis();

                    refreshDisplay = true;

                    cout << endl;

                    cout << "EMA Smoothing: "
                         << (smoothingEnabled ? "ON" : "OFF")
                         << endl;

                    break;

                // Increase alpha
                case '+':
                case '=':

                    updateAlpha(
                        config.smoothingAlpha
                        + config.smoothingAlphaStep
                    );

                    break;

                // Decrease alpha
                case '-':

                    updateAlpha(
                        config.smoothingAlpha
                        - config.smoothingAlphaStep
                    );

                    break;

                // Default alpha
                case 'd':
                case 'D':

                    updateAlpha(defaultAlpha);

                    break;

                // Pause / Resume
                case ' ':

                    if (!finished) {

                        paused = !paused;
                        if (paused) {
                            fpsCounter.pause();
                            pacer.pause();
                        } else {
                            fpsCounter.resume();
                            if (!legacyTiming) pacer.resume();
                            readNext = true;
                        }
                        refreshDisplay = true;

                        cout << endl;

                        cout << (
                            paused
                            ? "Video paused."
                            : "Video resumed."
                        ) << endl;
                    }

                    break;

                // Next frame
                case 'n':
                case 'N':

                    if (!finished) {

                        paused = true;
                        fpsCounter.pause();
                        pacer.pause();
                        readNext = true;
                    }

                    break;

                // Previous frame
                case 'b':
                case 'B':
                {
                    int64_t targetFrame =
                        max<int64_t>(
                            0,
                            video.getCurrentFrame() - 2
                        );

                    if (video.seekFrame(targetFrame)) {

                        resetFilters();

                        monitor.startNewSegment();

                        paused = true;
                        finished = false;
                        resetPlaybackTiming();
                        readNext = true;
                    }

                    break;
                }

                // Seek backward or forward
                case 'j':
                case 'J':
                case 'l':
                case 'L':
                {
                    if (info.fps <= 0.0 ||
                        info.totalFrames <= 0) {

                        break;
                    }

                    int64_t jumpFrames =
                        static_cast<int64_t>(
                            round(info.fps * 5.0)
                        );

                    int64_t targetFrame =
                        video.getCurrentFrame() - 1;

                    if (key == 'j' || key == 'J') {

                        targetFrame -= jumpFrames;
                    }

                    else {

                        targetFrame += jumpFrames;
                    }

                    targetFrame = clamp<int64_t>(
                        targetFrame,
                        0,
                        info.totalFrames - 1
                    );

                    if (video.seekFrame(targetFrame)) {

                        resetFilters();

                        monitor.startNewSegment();

                        finished = false;
                        resetPlaybackTiming();
                        readNext = true;
                    }

                    break;
                }

                // Restart video
                case 'r':
                case 'R':

                    if (video.restart()) {

                        resetFilters();

                        monitor.reset();

                        paused = false;
                        finished = false;
                        resetPlaybackTiming();
                        readNext = true;

                        cout << endl;

                        cout << "Video restarted."
                             << endl;

                        cout << "Performance data reset."
                             << endl;
                    }

                    break;
            }

            if (!paused && !finished) {
                // Resume, seek and restart already requested an immediate frame.
                // Do not add a second delay to the legacy path.
                if (!legacyTiming && !readNext) {
                    pacer.waitForNextFrame();
                }
                readNext = true;
            }
        }

        // ========================================
        // Final Performance Report
        // ========================================

        if (!finished && !monitor.empty()) {

            printPerformanceReport(
                monitor.calculateMetrics()
            );
            printTiming(cout);
        }

        // ========================================
        // Resource Cleanup
        // ========================================

        video.close();

        cv::destroyAllWindows();

        cout << endl;

        cout << "VisionDrive terminated successfully."
             << endl;

        return 0;
    }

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