#include "FramePacer.h"

#include <iostream>
#include <chrono>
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

bool approximatelyEqual(
    double a,
    double b,
    double tolerance = 0.0001
)
{
    return abs(a - b) <= tolerance;
}

FramePacer::TimePoint timeAt(double milliseconds)
{
    return FramePacer::TimePoint{} +
        chrono::round<FramePacer::Duration>(
            chrono::duration<double, milli>(
                milliseconds
            )
        );
}

bool rejectsFPS(double fps)
{
    try
    {
        FramePacer pacer(fps);
        return false;
    }
    catch (const invalid_argument&)
    {
        return true;
    }
}

bool rejectsThreshold(double threshold)
{
    try
    {
        FramePacer pacer;

        pacer.setResyncThresholdMs(threshold);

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
    cout << "     VisionDrive FramePacer Tests       " << endl;
    cout << "========================================" << endl;

    // Test 1
    {
        FramePacer pacer;

        check(
            approximatelyEqual(
                pacer.getTargetFPS(), 25.0
            ),
            "Default target FPS"
        );
    }

    // Test 2
    {
        FramePacer pacer;

        check(
            approximatelyEqual(
                pacer.getFrameIntervalMs(), 40.0
            ),
            "Default frame interval"
        );
    }

    // Test 3
    {
        FramePacer pacer;

        check(
            !pacer.isInitialized() &&
            !pacer.isPaused() &&
            pacer.getScheduledFrames() == 0 &&
            pacer.getLateFrames() == 0 &&
            pacer.getResyncCount() == 0,
            "Initial scheduling state"
        );
    }

    // Test 4
    {
        FramePacer pacer(30.0);

        check(
            approximatelyEqual(
                pacer.getFrameIntervalMs(),
                1000.0 / 30.0
            ),
            "30 FPS interval calculation"
        );
    }

    // Test 5
    {
        FramePacer pacer(60.0);

        check(
            approximatelyEqual(
                pacer.getFrameIntervalMs(),
                1000.0 / 60.0
            ),
            "60 FPS interval calculation"
        );
    }

    // Test 6
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        check(
            pacer.isInitialized() &&
            approximatelyEqual(
                pacer.getRemainingTimeMsAt(
                    timeAt(0.0)
                ),
                40.0
            ),
            "Scheduler initialization"
        );
    }

    // Test 7
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        check(
            approximatelyEqual(
                pacer.getRemainingTimeMsAt(
                    timeAt(15.0)
                ),
                25.0
            ),
            "Remaining time calculation"
        );
    }

    // Test 8
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        check(
            pacer.getRemainingTimeMsAt(
                timeAt(55.0)
            ) == 0.0,
            "Negative remaining time prevention"
        );
    }

    // Test 9
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(40.0));

        check(
            pacer.getScheduledFrames() == 1 &&
            pacer.getLateFrames() == 0 &&
            approximatelyEqual(
                pacer.getLastLatenessMs(),
                0.0
            ),
            "On-time frame scheduling"
        );
    }

    // Test 10
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(20.0));

        check(
            pacer.getScheduledFrames() == 0 &&
            approximatelyEqual(
                pacer.getRemainingTimeMsAt(
                    timeAt(20.0)
                ),
                20.0
            ),
            "Early frame rejection"
        );
    }

    // Test 11
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(45.0));

        check(
            pacer.getLateFrames() == 1 &&
            approximatelyEqual(
                pacer.getLastLatenessMs(),
                5.0
            ),
            "Late frame detection"
        );
    }

    // Test 12
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(45.0));

        check(
            approximatelyEqual(
                pacer.getRemainingTimeMsAt(
                    timeAt(45.0)
                ),
                35.0
            ),
            "Scheduling drift compensation"
        );
    }

    // Test 13
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(40.5));

        check(
            pacer.getLateFrames() == 0 &&
            approximatelyEqual(
                pacer.getLastLatenessMs(),
                0.5
            ),
            "Sub-millisecond delay tolerance"
        );
    }

    // Test 14
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(45.0));
        pacer.advanceAt(timeAt(90.0));
        pacer.advanceAt(timeAt(135.0));

        check(
            approximatelyEqual(
                pacer.getAverageLatenessMs(),
                10.0
            ),
            "Average lateness calculation"
        );
    }

    // Test 15
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(42.0));
        pacer.advanceAt(timeAt(95.0));
        pacer.advanceAt(timeAt(125.0));

        check(
            approximatelyEqual(
                pacer.getMaximumLatenessMs(),
                15.0
            ),
            "Maximum lateness calculation"
        );
    }

    // Test 16
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(40.0));
        pacer.advanceAt(timeAt(85.0));
        pacer.advanceAt(timeAt(120.0));
        pacer.advanceAt(timeAt(165.0));

        check(
            approximatelyEqual(
                pacer.getLateFrameRate(),
                50.0
            ),
            "Late frame percentage calculation"
        );
    }

    // Test 17
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(300.0));

        check(
            pacer.getResyncCount() == 1 &&
            approximatelyEqual(
                pacer.getRemainingTimeMsAt(
                    timeAt(300.0)
                ),
                40.0
            ),
            "Automatic resynchronization"
        );
    }

    // Test 18
    {
        FramePacer pacer;

        pacer.setResyncThresholdMs(50.0);

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(90.0));

        check(
            pacer.getResyncCount() == 1 &&
            approximatelyEqual(
                pacer.getResyncThresholdMs(),
                50.0
            ),
            "Custom resynchronization threshold"
        );
    }

    // Test 19
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.pause();

        pacer.advanceAt(timeAt(500.0));

        check(
            pacer.isPaused() &&
            pacer.getScheduledFrames() == 0 &&
            pacer.getRemainingTimeMsAt(
                timeAt(500.0)
            ) == 0.0,
            "Pause functionality"
        );
    }

    // Test 20
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(40.0));

        pacer.pause();

        pacer.resumeAt(timeAt(5000.0));

        check(
            !pacer.isPaused() &&
            pacer.getScheduledFrames() == 1 &&
            pacer.getResyncCount() == 0 &&
            approximatelyEqual(
                pacer.getRemainingTimeMsAt(
                    timeAt(5000.0)
                ),
                40.0
            ),
            "Resume without pause contamination"
        );
    }

    // Test 21
    {
        FramePacer pacer;

        pacer.startAt(timeAt(0.0));

        pacer.advanceAt(timeAt(60.0));
        pacer.advanceAt(timeAt(500.0));

        pacer.pause();
        pacer.reset();

        check(
            !pacer.isInitialized() &&
            !pacer.isPaused() &&
            pacer.getScheduledFrames() == 0 &&
            pacer.getLateFrames() == 0 &&
            pacer.getResyncCount() == 0 &&
            pacer.getAverageLatenessMs() == 0.0 &&
            pacer.getMaximumLatenessMs() == 0.0 &&
            pacer.getAverageWaitTimeMs() == 0.0,
            "Complete scheduler reset"
        );
    }

    // Test 22
    {
        FramePacer pacer;

        pacer.setTargetFPS(50.0);

        pacer.startAt(timeAt(0.0));

        check(
            approximatelyEqual(
                pacer.getTargetFPS(),
                50.0
            ) &&
            approximatelyEqual(
                pacer.getRemainingTimeMsAt(
                    timeAt(0.0)
                ),
                20.0
            ),
            "Dynamic target FPS configuration"
        );
    }

    // Test 23
    {
        check(
            rejectsFPS(0.0) &&
            rejectsFPS(-25.0) &&
            rejectsFPS(
                numeric_limits<double>::infinity()
            ) &&
            rejectsFPS(
                numeric_limits<double>::quiet_NaN()
            ),
            "Invalid FPS rejection"
        );
    }

    // Test 24
    {
        check(
            rejectsThreshold(0.0) &&
            rejectsThreshold(-100.0) &&
            rejectsThreshold(
                numeric_limits<double>::infinity()
            ) &&
            rejectsThreshold(
                numeric_limits<double>::quiet_NaN()
            ),
            "Invalid resync threshold rejection"
        );
    }

    // Test 25
    {
        FramePacer pacer(25.0);

        pacer.startAt(timeAt(0.0));

        for (int i = 1; i <= 10000; i++)
        {
            pacer.advanceAt(
                timeAt(i * 40.0)
            );
        }

        check(
            pacer.getScheduledFrames() == 10000 &&
            pacer.getLateFrames() == 0 &&
            pacer.getResyncCount() == 0 &&
            approximatelyEqual(
                pacer.getRemainingTimeMsAt(
                    timeAt(400000.0)
                ),
                40.0
            ),
            "Long-term scheduling stability"
        );
    }

    // Test 26
    {
        FramePacer first(25.0);
        FramePacer second(50.0);

        first.startAt(timeAt(0.0));
        second.startAt(timeAt(0.0));

        first.advanceAt(timeAt(40.0));
        second.advanceAt(timeAt(20.0));

        check(
            approximatelyEqual(
                first.getRemainingTimeMsAt(
                    timeAt(40.0)
                ),
                40.0
            ) &&
            approximatelyEqual(
                second.getRemainingTimeMsAt(
                    timeAt(20.0)
                ),
                20.0
            ),
            "Independent frame pacers"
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