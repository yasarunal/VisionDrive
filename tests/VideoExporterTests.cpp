#include "VideoExporter.h"
#include "VideoExportConfig.h"
#include "VideoExportResult.h"

#include <iostream>
#include <string>
#include <cmath>
#include <limits>
#include <stdexcept>

using namespace std;

int passedTests = 0;
int failedTests = 0;

// ========================================
// Test Helpers
// ========================================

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

bool approximatelyEqual(
    double a,
    double b,
    double tolerance = 0.0001
)
{
    return abs(a - b) <= tolerance;
}

template<typename Function>
bool rejectsInvalidArgument(Function function)
{
    try
    {
        function();

        return false;
    }
    catch (const invalid_argument&)
    {
        return true;
    }
}

// ========================================
// Synthetic Export Result
// ========================================

VideoExportResult createValidResult()
{
    VideoExportResult result{};

    result.successful = true;

    result.inputPath = "assets/videos/road.mp4";

    result.outputPath = "outputs/videos/test.mp4";

    result.fileSizeBytes = 10485760;

    result.codec = "mp4v";

    result.mode = VideoExportMode::FULL_TELEMETRY;

    result.inputWidth = 960;
    result.inputHeight = 540;

    result.sourceFPS = 25.0;
    result.sourceFrames = 250;

    result.outputWidth = 1280;
    result.outputHeight = 720;

    result.outputFPS = 25.0;

    result.expectedFrames = 250;
    result.exportedFrames = 250;

    result.validFrames = 240;
    result.invalidFrames = 10;

    result.elapsedSeconds = 5.0;

    result.totalEncodingTimeMs = 500.0;

    result.smoothingEnabled = true;
    result.smoothingAlpha = 0.35;

    result.validationPerformed = true;
    result.validationPassed = true;

    result.verifiedFrames = 250;

    result.verifiedWidth = 1280;
    result.verifiedHeight = 720;

    result.verifiedFPS = 25.0;

    return result;
}

// ========================================
// Main Test Suite
// ========================================

int main()
{
    cout << "========================================" << endl;
    cout << "     VisionDrive VideoExporter Tests    " << endl;
    cout << "========================================" << endl;

    try
    {
        // Test 1
        {
            VideoExportConfig config;

            check(
                config.outputWidth == 1280 &&
                config.outputHeight == 720,
                "Default output resolution"
            );
        }

        // Test 2
        {
            VideoExportConfig config;

            check(
                config.codec == "mp4v" &&
                config.fileExtension == ".mp4",
                "Default codec and container"
            );
        }

        // Test 3
        {
            VideoExportConfig config;

            check(
                config.mode ==
                    VideoExportMode::FULL_TELEMETRY,
                "Default export mode"
            );
        }

        // Test 4
        {
            VideoExportConfig config;

            check(
                config.smoothingEnabled &&
                approximatelyEqual(
                    config.smoothingAlpha,
                    0.35
                ),
                "Default EMA configuration"
            );
        }

        // Test 5
        {
            VideoExportConfig config;

            check(
                config.validateOutput &&
                config.showProgress &&
                config.progressUpdateInterval == 10,
                "Default export management settings"
            );
        }

        // Test 6
        {
            VideoExportConfig config;

            check(
                approximatelyEqual(
                    config.resolveFPS(60.0),
                    60.0
                ),
                "Source FPS preservation"
            );
        }

        // Test 7
        {
            VideoExportConfig config;

            check(
                approximatelyEqual(
                    config.resolveFPS(0.0),
                    25.0
                ) &&
                approximatelyEqual(
                    config.resolveFPS(-10.0),
                    25.0
                ),
                "Fallback FPS calculation"
            );
        }

        // Test 8
        {
            VideoExportConfig config;

            check(
                config.resolveFPS(
                    numeric_limits<double>::quiet_NaN()
                ) == 25.0 &&
                config.resolveFPS(
                    numeric_limits<double>::infinity()
                ) == 25.0,
                "Non-finite source FPS handling"
            );
        }

        // Test 9
        {
            VideoExportConfig config;

            config.mode = VideoExportMode::LANE_ONLY;

            check(
                config.getModeName() == "LANE_ONLY" &&
                !config.usesLaneAnalysis() &&
                !config.usesPerformanceOverlay(),
                "Lane only mode"
            );
        }

        // Test 10
        {
            VideoExportConfig config;

            config.mode =
                VideoExportMode::LANE_ANALYSIS;

            check(
                config.getModeName() ==
                    "LANE_ANALYSIS" &&
                config.usesLaneAnalysis() &&
                !config.usesPerformanceOverlay(),
                "Lane analysis mode"
            );
        }

        // Test 11
        {
            VideoExportConfig config;

            config.mode =
                VideoExportMode::FULL_TELEMETRY;

            check(
                config.usesLaneAnalysis() &&
                config.usesPerformanceOverlay() &&
                !config.isSideBySide(),
                "Full telemetry mode"
            );
        }

        // Test 12
        {
            VideoExportConfig config;

            config.mode =
                VideoExportMode::SIDE_BY_SIDE;

            check(
                config.getModeName() ==
                    "SIDE_BY_SIDE" &&
                config.isSideBySide() &&
                config.usesLaneAnalysis() &&
                !config.usesPerformanceOverlay(),
                "Side-by-side mode"
            );
        }

        // Test 13
        {
            VideoExportConfig config;

            config.inputPath.clear();

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Empty input path rejection"
            );
        }

        // Test 14
        {
            VideoExportConfig config;

            config.outputDirectory.clear();

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Empty output directory rejection"
            );
        }

        // Test 15
        {
            VideoExportConfig config;

            config.filePrefix = "invalid:name";

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Invalid filename rejection"
            );
        }

        // Test 16
        {
            VideoExportConfig config;

            config.fileExtension = ".avi";

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Unsupported container rejection"
            );
        }

        // Test 17
        {
            VideoExportConfig config;

            config.codec = "ABC";

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Invalid FourCC length rejection"
            );
        }

        // Test 18
        {
            VideoExportConfig config;

            config.outputWidth = 320;
            config.outputHeight = 180;

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Minimum resolution enforcement"
            );
        }

        // Test 19
        {
            VideoExportConfig config;

            config.outputWidth = 1281;

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Odd output width rejection"
            );
        }

        // Test 20
        {
            VideoExportConfig config;

            config.outputHeight = 721;

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Odd output height rejection"
            );
        }

        // Test 21
        {
            VideoExportConfig config;

            config.mode =
                VideoExportMode::SIDE_BY_SIDE;

            config.outputWidth = 1282;

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Invalid comparison width rejection"
            );
        }

        // Test 22
        {
            VideoExportConfig config;

            config.fallbackFPS = 0.0;

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Invalid fallback FPS rejection"
            );
        }

        // Test 23
        {
            VideoExportConfig config;

            config.smoothingAlpha = 1.5;

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Invalid EMA alpha rejection"
            );
        }

        // Test 24
        {
            VideoExportConfig config;

            config.performanceOverlayOpacity = -0.1;

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Invalid overlay opacity rejection"
            );
        }

        // Test 25
        {
            VideoExportConfig config;

            config.progressUpdateInterval = 0;

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Invalid progress interval rejection"
            );
        }

        // Test 26
        {
            VideoExportConfig config;

            config.maxFrames = -1;

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Negative frame limit rejection"
            );
        }

        // Test 27
        {
            VideoExportResult result{};

            check(
                !result.successful &&
                !result.isValid() &&
                result.exportedFrames == 0 &&
                result.getExportFPS() == 0.0,
                "Initial export result state"
            );
        }

        // Test 28
        {
            auto result = createValidResult();

            check(
                result.isValid(),
                "Complete export result validation"
            );
        }

        // Test 29
        {
            auto result = createValidResult();

            check(
                approximatelyEqual(
                    result.getOutputDurationSeconds(),
                    10.0
                ),
                "Output duration calculation"
            );
        }

        // Test 30
        {
            auto result = createValidResult();

            check(
                approximatelyEqual(
                    result.getExportFPS(),
                    50.0
                ),
                "Export FPS calculation"
            );
        }

        // Test 31
        {
            auto result = createValidResult();

            check(
                approximatelyEqual(
                    result.getRealtimeFactor(),
                    2.0
                ),
                "Export real-time factor"
            );
        }

        // Test 32
        {
            auto result = createValidResult();

            check(
                approximatelyEqual(
                    result.getAverageFrameTimeMs(),
                    20.0
                ),
                "Average export frame time"
            );
        }

        // Test 33
        {
            auto result = createValidResult();

            check(
                approximatelyEqual(
                    result.getAverageEncodingTimeMs(),
                    2.0
                ),
                "Average encoding time"
            );
        }

        // Test 34
        {
            auto result = createValidResult();

            check(
                approximatelyEqual(
                    result.getFileSizeMiB(),
                    10.0
                ),
                "File size conversion"
            );
        }

        // Test 35
        {
            auto result = createValidResult();

            check(
                approximatelyEqual(
                    result.getAverageBitrateMbps(),
                    8.388608
                ),
                "Average bitrate calculation"
            );
        }

        // Test 36
        {
            auto result = createValidResult();

            check(
                approximatelyEqual(
                    result.getDetectionRate(),
                    96.0
                ),
                "Detection rate calculation"
            );
        }

        // Test 37
        {
            auto result = createValidResult();

            check(
                approximatelyEqual(
                    result.getCompletionPercentage(),
                    100.0
                ),
                "Export completion percentage"
            );
        }

        // Test 38
        {
            auto result = createValidResult();

            result.expectedFrames = 300;

            check(
                !result.hasMatchingFrameCount() &&
                !result.isValid(),
                "Missing frame detection"
            );
        }

        // Test 39
        {
            auto result = createValidResult();

            result.verifiedWidth = 1920;

            check(
                !result.hasMatchingResolution() &&
                !result.isValid(),
                "Resolution mismatch detection"
            );
        }

        // Test 40
        {
            auto result = createValidResult();

            result.verifiedFPS = 30.0;

            check(
                !result.hasMatchingFPS() &&
                !result.isValid(),
                "FPS mismatch detection"
            );
        }

        // Test 41
        {
            auto result = createValidResult();

            result.verifiedFrames = 249;

            check(
                !result.isValid(),
                "Decoded frame mismatch detection"
            );
        }

        // Test 42
        {
            auto result = createValidResult();

            result.fileSizeBytes = 0;

            check(
                !result.isValid(),
                "Empty output file rejection"
            );
        }

        // Test 43
        {
            auto result = createValidResult();

            result.validFrames = 100;

            check(
                !result.isValid(),
                "Inconsistent detection count rejection"
            );
        }

        // Test 44
        {
            auto result = createValidResult();

            result.validationPassed = false;

            check(
                !result.isValid(),
                "Failed output validation rejection"
            );
        }

        // Test 45
        {
            auto result = createValidResult();

            result.reset();

            check(
                !result.successful &&
                result.exportedFrames == 0 &&
                result.fileSizeBytes == 0 &&
                result.outputPath.empty() &&
                !result.validationPerformed &&
                !result.isValid(),
                "Complete export result reset"
            );
        }

        // Test 46
        {
            VideoExportConfig config;

            VideoExporter exporter(config);

            check(
                exporter.getConfig().outputWidth ==
                    1280 &&
                exporter.getConfig().outputHeight ==
                    720,
                "Exporter initialization"
            );
        }

        // Test 47
        {
            VideoExporter exporter;

            VideoExportConfig config;

            config.outputWidth = 1920;
            config.outputHeight = 1080;

            config.mode =
                VideoExportMode::LANE_ANALYSIS;

            exporter.setConfig(config);

            check(
                exporter.getConfig().outputWidth ==
                    1920 &&
                exporter.getConfig().outputHeight ==
                    1080 &&
                exporter.getConfig().mode ==
                    VideoExportMode::LANE_ANALYSIS,
                "Dynamic exporter configuration"
            );
        }

        // Test 48
        {
            VideoExporter exporter;

            VideoExportConfig invalid;

            invalid.outputWidth = -1;

            bool rejected =
                rejectsInvalidArgument([&]()
                {
                    exporter.setConfig(invalid);
                });

            check(
                rejected &&
                exporter.getConfig().outputWidth ==
                    1280,
                "Invalid configuration state protection"
            );
        }

        // Test 49
        {
            VideoExportConfig config;

            config.mode =
                static_cast<VideoExportMode>(999);

            check(
                rejectsInvalidArgument([&]()
                {
                    config.validate();
                }),
                "Unknown export mode rejection"
            );
        }

        // Test 50
        {
            auto result = createValidResult();

            result.elapsedSeconds = 0.0;
            result.outputFPS = 0.0;
            result.exportedFrames = 0;

            check(
                result.getExportFPS() == 0.0 &&
                result.getRealtimeFactor() == 0.0 &&
                result.getAverageFrameTimeMs() == 0.0 &&
                result.getAverageEncodingTimeMs() == 0.0 &&
                result.getOutputDurationSeconds() == 0.0 &&
                result.getAverageBitrateMbps() == 0.0 &&
                result.getDetectionRate() == 0.0,
                "Division by zero protection"
            );
        }
    }

    catch (const exception& error)
    {
        cerr << "[ERROR] "
             << error.what() << endl;

        failedTests++;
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