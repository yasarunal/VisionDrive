#include <iostream>
#include <string>
#include <cmath>
#include <stdexcept>
#include <limits>

#include "Lane.h"
#include "LaneSmoother.h"

using namespace std;

// ========================================
// Test Helpers
// ========================================

bool checkEqual(double actual, double expected) {

    return abs(actual - expected) < 0.0001;
}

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
// Create Synthetic Lane
// ========================================

Lane createLane(
    int topX,
    int bottomX
) {

    Lane lane;

    lane.top = cv::Point(topX, 350);
    lane.bottom = cv::Point(bottomX, 600);

    lane.valid = true;

    return lane;
}

// ========================================
// LaneSmoother Unit Tests
// ========================================

int main() {

    int passed = 0;
    int failed = 0;

    LaneSmoother smoother;

    cout << "====================================" << endl;
    cout << "   VisionDrive LaneSmoother Tests   " << endl;
    cout << "====================================" << endl;

    // Test 1: Default alpha
    checkTest(
        checkEqual(smoother.getAlpha(), 0.35),
        "Default alpha value",
        passed,
        failed
    );

    // Test 2: Initial state
    checkTest(
        !smoother.isInitialized(),
        "Initial filter state",
        passed,
        failed
    );

    // Test 3: First frame preservation
    Lane firstLane = createLane(600, 400);

    Lane firstResult = smoother.smooth(firstLane);

    checkTest(
        smoother.isInitialized() &&
        firstResult.valid &&
        firstResult.top == firstLane.top &&
        firstResult.bottom == firstLane.bottom,
        "First frame preservation",
        passed,
        failed
    );

    // Test 4: EMA calculation
    Lane secondLane = createLane(620, 420);

    Lane secondResult = smoother.smooth(secondLane);

    checkTest(
        secondResult.valid &&
        secondResult.top.x == 607 &&
        secondResult.bottom.x == 407 &&
        secondResult.top.y == 350 &&
        secondResult.bottom.y == 600,
        "EMA mathematical accuracy",
        passed,
        failed
    );

    // Test 5: Sequential smoothing
    Lane thirdLane = createLane(615, 415);

    Lane thirdResult = smoother.smooth(thirdLane);

    checkTest(
        thirdResult.valid &&
        thirdResult.top.x == 610 &&
        thirdResult.bottom.x == 410,
        "Sequential EMA filtering",
        passed,
        failed
    );

    // Test 6: Alpha equal to one
    smoother.setAlpha(1.0);

    Lane directLane = createLane(750, 550);

    Lane directResult = smoother.smooth(directLane);

    checkTest(
        directResult.valid &&
        directResult.top == directLane.top &&
        directResult.bottom == directLane.bottom,
        "Alpha 1.0 bypass behavior",
        passed,
        failed
    );

    // Test 7: Reset functionality
    smoother.setAlpha(0.35);

    smoother.reset();

    bool resetState = !smoother.isInitialized();

    Lane resetInput = createLane(500, 300);

    Lane resetResult = smoother.smooth(resetInput);

    checkTest(
        resetState &&
        resetResult.valid &&
        resetResult.top == resetInput.top &&
        resetResult.bottom == resetInput.bottom,
        "Filter reset functionality",
        passed,
        failed
    );

    // Test 8: Invalid lane handling
    Lane invalidLane;

    Lane invalidResult =
        smoother.smooth(invalidLane);

    checkTest(
        !invalidResult.valid &&
        !smoother.isInitialized(),
        "Invalid lane handling",
        passed,
        failed
    );

    // Test 9: Invalid alpha validation
    int rejectedValues = 0;

    double invalidValues[] = {

        -0.5,
        0.0,
        1.5,
        numeric_limits<double>::quiet_NaN(),
        numeric_limits<double>::infinity()
    };

    for (double value : invalidValues) {

        try {

            smoother.setAlpha(value);
        }

        catch (const invalid_argument&) {

            rejectedValues++;
        }
    }

    checkTest(
        rejectedValues == 5 &&
        checkEqual(smoother.getAlpha(), 0.35),
        "Invalid alpha rejection",
        passed,
        failed
    );

    // Test 10: Independent filters
    LaneSmoother leftSmoother(0.50);
    LaneSmoother rightSmoother(0.50);

    leftSmoother.smooth(
        createLane(500, 300)
    );

    rightSmoother.smooth(
        createLane(700, 900)
    );

    Lane leftResult = leftSmoother.smooth(
        createLane(600, 400)
    );

    Lane rightResult = rightSmoother.smooth(
        createLane(800, 1000)
    );

    checkTest(
        leftResult.valid &&
        rightResult.valid &&
        leftResult.top.x == 550 &&
        leftResult.bottom.x == 350 &&
        rightResult.top.x == 750 &&
        rightResult.bottom.x == 950,
        "Independent filter states",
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