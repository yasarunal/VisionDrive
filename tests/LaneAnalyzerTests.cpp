#include <iostream>
#include <string>
#include <cmath>

#include "Lane.h"
#include "LaneAnalysis.h"
#include "LaneAnalyzer.h"

using namespace std;

// ========================================
// Floating Point Comparison
// ========================================

bool checkEqual(double actual, double expected) {

    return abs(actual - expected) < 0.0001;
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
// LaneAnalyzer Unit Tests
// ========================================

int main() {

    int passed = 0;
    int failed = 0;

    LaneAnalyzer analyzer;

    Lane leftLane;
    Lane rightLane;

    cout << "====================================" << endl;
    cout << "   VisionDrive LaneAnalyzer Tests   " << endl;
    cout << "====================================" << endl;

    // Reference lane coordinates
    leftLane.top = cv::Point(597, 367);
    leftLane.bottom = cv::Point(428, 561);
    leftLane.valid = true;

    rightLane.top = cv::Point(666, 367);
    rightLane.bottom = cv::Point(1000, 561);
    rightLane.valid = true;

    LaneAnalysis analysis = analyzer.analyze(
        leftLane,
        rightLane,
        1280
    );

    // ========================================
    // Test 1: Lane Center Calculation
    // ========================================

    checkTest(
        analysis.valid &&
        checkEqual(analysis.centerTop.x, 631.5) &&
        checkEqual(analysis.centerTop.y, 367.0) &&
        checkEqual(analysis.centerBottom.x, 714.0) &&
        checkEqual(analysis.centerBottom.y, 561.0),
        "Lane center calculation",
        passed,
        failed
    );

    // ========================================
    // Test 2: Lane Width Calculation
    // ========================================

    checkTest(
        analysis.valid &&
        checkEqual(analysis.laneWidthPixels, 572.0),
        "Lane width calculation",
        passed,
        failed
    );

    // ========================================
    // Test 3: Negative Offset
    // ========================================

    checkTest(
        analysis.valid &&
        checkEqual(analysis.imageCenterX, 640.0) &&
        checkEqual(analysis.offsetPixels, -74.0),
        "Negative pixel offset",
        passed,
        failed
    );

    // ========================================
    // Test 4: Positive Offset
    // ========================================

    leftLane.bottom = cv::Point(300, 561);
    rightLane.bottom = cv::Point(900, 561);

    LaneAnalysis positiveOffset = analyzer.analyze(
        leftLane,
        rightLane,
        1280
    );

    checkTest(
        positiveOffset.valid &&
        checkEqual(positiveOffset.centerBottom.x, 600.0) &&
        checkEqual(positiveOffset.offsetPixels, 40.0),
        "Positive pixel offset",
        passed,
        failed
    );

    // ========================================
    // Test 5: Zero Offset
    // ========================================

    leftLane.bottom = cv::Point(340, 561);
    rightLane.bottom = cv::Point(940, 561);

    LaneAnalysis centered = analyzer.analyze(
        leftLane,
        rightLane,
        1280
    );

    checkTest(
        centered.valid &&
        checkEqual(centered.centerBottom.x, 640.0) &&
        checkEqual(centered.offsetPixels, 0.0) &&
        checkEqual(centered.normalizedOffset, 0.0),
        "Zero offset calculation",
        passed,
        failed
    );

    // ========================================
    // Test 6: Normalized Offset
    // ========================================

    checkTest(
        analysis.valid &&
        checkEqual(
            analysis.normalizedOffset,
            -74.0 / 286.0
        ),
        "Normalized offset calculation",
        passed,
        failed
    );

    // ========================================
    // Test 7: Invalid Lane Data
    // ========================================

    leftLane.valid = false;

    LaneAnalysis invalidAnalysis = analyzer.analyze(
        leftLane,
        rightLane,
        1280
    );

    checkTest(
        !invalidAnalysis.valid &&
        checkEqual(invalidAnalysis.offsetPixels, 0.0) &&
        checkEqual(invalidAnalysis.laneWidthPixels, 0.0) &&
        checkEqual(invalidAnalysis.normalizedOffset, 0.0),
        "Invalid lane data handling",
        passed,
        failed
    );

    // ========================================
    // Test 8: Crossing Lane Boundaries
    // ========================================

    leftLane.valid = true;
    rightLane.valid = true;

    leftLane.top = cv::Point(550, 350);
    leftLane.bottom = cv::Point(900, 600);

    rightLane.top = cv::Point(730, 350);
    rightLane.bottom = cv::Point(400, 600);

    LaneAnalysis crossingAnalysis = analyzer.analyze(
        leftLane,
        rightLane,
        1280
    );

    checkTest(
        !crossingAnalysis.valid,
        "Crossing lane boundary rejection",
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