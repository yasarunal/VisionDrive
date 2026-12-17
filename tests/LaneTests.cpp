#include <iostream>
#include <string>
#include <cmath>

#include "Lane.h"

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
// Lane Unit Tests
// ========================================

int main() {

    int passed = 0;
    int failed = 0;

    Lane lane;

    cout << "================================" << endl;
    cout << "      VisionDrive Lane Tests    " << endl;
    cout << "================================" << endl;

    // Test 1: Default initialization
    checkTest(
        lane.top == cv::Point(0, 0) &&
        lane.bottom == cv::Point(0, 0) &&
        lane.valid == false,
        "Default initialization",
        passed,
        failed
    );

    // Test 2: Euclidean distance
    lane.top = cv::Point(0, 0);
    lane.bottom = cv::Point(3, 4);

    checkTest(
        checkEqual(lane.getLength(), 5.0),
        "Euclidean distance calculation",
        passed,
        failed
    );

    // Test 3: Midpoint calculation
    lane.top = cv::Point(100, 200);
    lane.bottom = cv::Point(300, 400);

    cv::Point2d midpoint = lane.getMidpoint();

    checkTest(
        checkEqual(midpoint.x, 200.0) &&
        checkEqual(midpoint.y, 300.0),
        "Midpoint calculation",
        passed,
        failed
    );

    // Test 4: Floating point midpoint
    lane.top = cv::Point(1, 1);
    lane.bottom = cv::Point(4, 6);

    midpoint = lane.getMidpoint();

    checkTest(
        checkEqual(midpoint.x, 2.5) &&
        checkEqual(midpoint.y, 3.5),
        "Floating point midpoint precision",
        passed,
        failed
    );

    // Test 5: Reset functionality
    lane.valid = true;

    lane.reset();

    checkTest(
        lane.top == cv::Point(0, 0) &&
        lane.bottom == cv::Point(0, 0) &&
        lane.valid == false &&
        checkEqual(lane.getLength(), 0.0),
        "Lane reset functionality",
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