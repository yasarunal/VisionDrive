#include <iostream>
#include <string>
#include <cmath>
#include <stdexcept>

#include "FrameMetrics.h"
#include "PerformanceMetrics.h"
#include "PerformanceMonitor.h"

using namespace std;

// ========================================
// Floating Point Comparison
// ========================================

bool checkEqual(
    double actual,
    double expected,
    double tolerance = 0.0001
) {

    return abs(actual - expected) < tolerance;
}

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
// Synthetic Frame Generator
// ========================================

FrameMetrics createTestFrame(
    int index,
    double processingTime,
    double frameTime,
    bool valid,
    double rawOffset,
    double smoothedOffset
) {

    FrameMetrics frame;

    frame.frameIndex = index;

    frame.timestampSeconds =
        static_cast<double>(index - 1) / 25.0;

    frame.cannyTimeMs = processingTime;

    frame.totalFrameTimeMs = frameTime;

    frame.detectionValid = valid;

    frame.rawOffsetPixels = rawOffset;

    frame.smoothedOffsetPixels = smoothedOffset;

    frame.smoothingEnabled = true;

    frame.smoothingAlpha = 0.35;

    return frame;
}

// ========================================
// Performance Monitor Tests
// ========================================

int main() {

    int passed = 0;
    int failed = 0;

    cout << "========================================" << endl;
    cout << "    VisionDrive Performance Tests       " << endl;
    cout << "========================================" << endl;

    PerformanceMonitor monitor(25.0);

    // ========================================
    // Test 1: Initial State
    // ========================================

    checkTest(
        monitor.empty() &&
        monitor.getFrameCount() == 0 &&
        checkEqual(monitor.getSourceFPS(), 25.0) &&
        !monitor.calculateMetrics().hasData(),
        "Initial monitor state",
        passed,
        failed
    );

    // ========================================
    // Prepare Synthetic Frame Data
    // ========================================

    monitor.reserve(5);

    monitor.addFrame(
        createTestFrame(
            1, 2.0, 20.0, true, 0.0, 0.0
        )
    );

    monitor.addFrame(
        createTestFrame(
            2, 4.0, 30.0, true, 10.0, 5.0
        )
    );

    monitor.addFrame(
        createTestFrame(
            3, 6.0, 40.0, true, 20.0, 10.0
        )
    );

    monitor.addFrame(
        createTestFrame(
            4, 8.0, 50.0, true, 30.0, 15.0
        )
    );

    monitor.addFrame(
        createTestFrame(
            5, 10.0, 60.0, false, 0.0, 0.0
        )
    );

    PerformanceMetrics metrics =
        monitor.calculateMetrics();

    // ========================================
    // Test 2: Frame Insertion
    // ========================================

    checkTest(
        !monitor.empty() &&
        monitor.getFrameCount() == 5 &&
        metrics.totalFrames == 5 &&
        metrics.hasData(),
        "Frame insertion",
        passed,
        failed
    );

    // ========================================
    // Test 3: Arithmetic Mean
    // ========================================

    checkTest(
        checkEqual(
            metrics.averageProcessingTimeMs,
            6.0
        ) &&
        checkEqual(
            metrics.totalProcessingTimeMs,
            30.0
        ) &&
        checkEqual(
            metrics.averageCannyTimeMs,
            6.0
        ),
        "Arithmetic mean calculation",
        passed,
        failed
    );

    // ========================================
    // Test 4: Minimum and Maximum
    // ========================================

    checkTest(
        checkEqual(
            metrics.minimumProcessingTimeMs,
            2.0
        ) &&
        checkEqual(
            metrics.maximumProcessingTimeMs,
            10.0
        ),
        "Minimum and maximum calculation",
        passed,
        failed
    );

    // ========================================
    // Test 5: Median
    // ========================================

    checkTest(
        checkEqual(
            metrics.medianProcessingTimeMs,
            6.0
        ),
        "Median calculation",
        passed,
        failed
    );

    // ========================================
    // Test 6: Standard Deviation
    // ========================================

    checkTest(
        checkEqual(
            metrics.processingStdDevMs,
            sqrt(8.0)
        ),
        "Standard deviation calculation",
        passed,
        failed
    );

    // ========================================
    // Test 7: P95
    // ========================================

    checkTest(
        checkEqual(
            metrics.p95ProcessingTimeMs,
            9.6
        ),
        "P95 percentile calculation",
        passed,
        failed
    );

    // ========================================
    // Test 8: P99
    // ========================================

    checkTest(
        checkEqual(
            metrics.p99ProcessingTimeMs,
            9.92
        ),
        "P99 percentile calculation",
        passed,
        failed
    );

    // ========================================
    // Test 9: Processing FPS
    // ========================================

    checkTest(
        checkEqual(
            metrics.averageProcessingFPS,
            1000.0 / 6.0
        ),
        "Processing FPS calculation",
        passed,
        failed
    );

    // ========================================
    // Test 10: Average FPS
    // ========================================

    checkTest(
        checkEqual(
            metrics.averageFPS,
            25.0
        ) &&
        checkEqual(
            metrics.minimumFPS,
            1000.0 / 60.0
        ) &&
        checkEqual(
            metrics.maximumFPS,
            50.0
        ) &&
        checkEqual(
            metrics.totalActiveTimeSeconds,
            0.2
        ),
        "Average FPS and frame timing",
        passed,
        failed
    );

    // ========================================
    // Test 11: Detection Rate
    // ========================================

    checkTest(
        metrics.validFrames == 4 &&
        metrics.invalidFrames == 1 &&
        checkEqual(
            metrics.detectionRate,
            80.0
        ),
        "Detection rate calculation",
        passed,
        failed
    );

    // ========================================
    // Test 12: Frame Budget
    // ========================================

    checkTest(
        checkEqual(
            metrics.frameBudgetMs,
            40.0
        ) &&
        metrics.overBudgetFrames == 2 &&
        checkEqual(
            metrics.overBudgetPercentage,
            40.0
        ),
        "Frame budget analysis",
        passed,
        failed
    );

    // ========================================
    // Test 13: Smoothing Reduction
    // ========================================

    checkTest(
        metrics.validFramePairs == 3 &&
        checkEqual(
            metrics.averageRawVariationPixels,
            10.0
        ) &&
        checkEqual(
            metrics.averageSmoothedVariationPixels,
            5.0
        ) &&
        checkEqual(
            metrics.smoothingReductionPercent,
            50.0
        ),
        "Smoothing reduction calculation",
        passed,
        failed
    );

    // ========================================
    // Test 14: Invalid Timing Rejection
    // ========================================

    bool exceptionCaught = false;

    try {

        FrameMetrics invalidFrame;

        invalidFrame.frameIndex = 6;

        invalidFrame.cannyTimeMs = -5.0;

        monitor.addFrame(invalidFrame);
    }

    catch (const invalid_argument&) {

        exceptionCaught = true;
    }

    checkTest(
        exceptionCaught &&
        monitor.getFrameCount() == 5,
        "Invalid timing rejection",
        passed,
        failed
    );

    // ========================================
    // Test 15: Reset Functionality
    // ========================================

    monitor.reset();

    PerformanceMetrics resetMetrics =
        monitor.calculateMetrics();

    checkTest(
        monitor.empty() &&
        monitor.getFrameCount() == 0 &&
        !resetMetrics.hasData() &&
        resetMetrics.totalFrames == 0 &&
        checkEqual(
            monitor.getSourceFPS(),
            25.0
        ),
        "Performance monitor reset",
        passed,
        failed
    );

    // ========================================
    // Test Summary
    // ========================================

    cout << endl;

    cout << "========== RESULTS ==========" << endl;

    cout << "Total Tests : "
         << passed + failed << endl;

    cout << "Passed      : "
         << passed << endl;

    cout << "Failed      : "
         << failed << endl;

    cout << "=============================" << endl;

    return failed == 0 ? 0 : 1;
}