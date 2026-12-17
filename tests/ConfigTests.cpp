#include <iostream>
#include <string>

#include "Config.h"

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
// Config Unit Tests
// ========================================

int main() {

    int passed = 0;
    int failed = 0;

    Config config;

    cout << "================================" << endl;
    cout << "     VisionDrive Config Tests   " << endl;
    cout << "================================" << endl;

    // Test 1: Default image resolution
    checkTest(
        config.imageWidth == 1280 &&
        config.imageHeight == 720,
        "Default image resolution",
        passed,
        failed
    );

    // Test 2: Default Canny thresholds
    checkTest(
        config.lowThreshold == 50 &&
        config.getHighThreshold() == 150,
        "Default Canny thresholds",
        passed,
        failed
    );

    // Test 3: Dynamic threshold calculation
    config.lowThreshold = 70;

    checkTest(
        config.getHighThreshold() == 210,
        "Dynamic threshold calculation",
        passed,
        failed
    );

    config.lowThreshold = config.defaultThreshold;

    // Test 4: Gaussian kernel validation
    checkTest(
        config.blurKernelSize > 0 &&
        config.blurKernelSize % 2 == 1,
        "Gaussian kernel is positive and odd",
        passed,
        failed
    );

    // Test 5: ROI coordinate validation
    checkTest(
        config.roiBottomLeftX >= 0.0 &&
        config.roiBottomLeftX < config.roiTopLeftX &&
        config.roiTopLeftX < config.roiTopRightX &&
        config.roiTopRightX < config.roiBottomRightX &&
        config.roiBottomRightX <= 1.0 &&
        config.roiTopY >= 0.0 &&
        config.roiTopY < config.roiBottomY &&
        config.roiBottomY <= 1.0,
        "ROI coordinate validation",
        passed,
        failed
    );

    // Test summary
    cout << endl;
    cout << "========== RESULTS ==========" << endl;
    cout << "Total Tests : " << passed + failed << endl;
    cout << "Passed      : " << passed << endl;
    cout << "Failed      : " << failed << endl;
    cout << "=============================" << endl;

    return failed == 0 ? 0 : 1;
}