#include "FPSCounter.h"

#include <iostream>
#include <chrono>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

using namespace std;

using Clock = chrono::steady_clock;
using TimePoint = Clock::time_point;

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
    double tolerance = 0.0001)
{
    return abs(a - b) <= tolerance;
}

TimePoint createTimePoint(double seconds)
{
    return TimePoint{} +
        chrono::duration_cast<Clock::duration>(
            chrono::duration<double>(seconds)
        );
}

void simulateFPS(FPSCounter& counter, int fps)
{
    for (int i = 0; i <= fps * 2; i++)
    {
        counter.updateAt(
            createTimePoint(
                static_cast<double>(i) / fps
            )
        );
    }
}

bool rejectsInterval(double interval)
{
    try
    {
        FPSCounter counter(interval);
        return false;
    }
    catch (const invalid_argument&)
    {
        return true;
    }
}

int main()
{
    cout << "====================================" << endl;
    cout << "     VisionDrive FPSCounter Tests   " << endl;
    cout << "====================================" << endl;

    // Test 1
    {
        FPSCounter counter;

        check(
            counter.getFPS() == 0.0 &&
            counter.getAverageFPS() == 0.0 &&
            counter.getTotalFrames() == 0 &&
            !counter.isInitialized() &&
            !counter.isPaused(),
            "Initial counter state"
        );
    }

    // Test 2
    {
        FPSCounter counter;

        counter.updateAt(createTimePoint(0.0));

        check(
            counter.isInitialized() &&
            counter.getTotalFrames() == 1 &&
            counter.getFPS() == 0.0,
            "First frame initialization"
        );
    }

    // Test 3
    {
        FPSCounter counter;

        simulateFPS(counter, 25);

        check(
            approximatelyEqual(counter.getFPS(), 25.0),
            "25 FPS simulation"
        );
    }

    // Test 4
    {
        FPSCounter counter;

        simulateFPS(counter, 30);

        check(
            approximatelyEqual(counter.getFPS(), 30.0),
            "30 FPS simulation"
        );
    }

    // Test 5
    {
        FPSCounter counter;

        simulateFPS(counter, 60);

        check(
            approximatelyEqual(counter.getFPS(), 60.0),
            "60 FPS simulation"
        );
    }

    // Test 6
    {
        FPSCounter counter;

        counter.updateAt(createTimePoint(0.0));
        counter.updateAt(createTimePoint(0.04));

        check(
            approximatelyEqual(
                counter.getLastFrameTimeMs(),
                40.0
            ),
            "Frame time calculation"
        );
    }

    // Test 7
    {
        FPSCounter counter;

        simulateFPS(counter, 25);

        check(
            approximatelyEqual(
                counter.getAverageFPS(),
                25.0
            ),
            "Average FPS calculation"
        );
    }

    // Test 8
    {
        FPSCounter counter;

        simulateFPS(counter, 30);

        check(
            counter.getTotalFrames() == 61,
            "Total frame counting"
        );
    }

    // Test 9
    {
        FPSCounter counter;

        simulateFPS(counter, 60);

        check(
            approximatelyEqual(
                counter.getElapsedSeconds(),
                2.0
            ),
            "Elapsed time calculation"
        );
    }

    // Test 10
    {
        FPSCounter counter(0.5);

        counter.updateAt(createTimePoint(0.0));
        counter.updateAt(createTimePoint(0.2));
        counter.updateAt(createTimePoint(0.4));

        check(
            counter.getFPS() == 0.0,
            "FPS update interval enforcement"
        );
    }

    // Test 11
    {
        FPSCounter counter;

        simulateFPS(counter, 25);

        counter.pause();

        check(
            counter.isPaused() &&
            counter.getFPS() == 0.0,
            "Pause functionality"
        );
    }

    // Test 12
    {
        FPSCounter counter;

        counter.updateAt(createTimePoint(0.0));

        counter.pause();

        counter.updateAt(createTimePoint(1.0));
        counter.updateAt(createTimePoint(2.0));

        check(
            counter.getTotalFrames() == 1 &&
            counter.getElapsedSeconds() == 0.0,
            "Paused frame rejection"
        );
    }

    // Test 13
    {
        FPSCounter counter;

        counter.updateAt(createTimePoint(0.0));
        counter.updateAt(createTimePoint(0.04));

        counter.pause();
        counter.resume();

        counter.updateAt(createTimePoint(10.0));
        counter.updateAt(createTimePoint(10.04));

        check(
            !counter.isPaused() &&
            approximatelyEqual(
                counter.getAverageFPS(),
                25.0
            ) &&
            approximatelyEqual(
                counter.getElapsedSeconds(),
                0.08
            ),
            "Resume without pause time contamination"
        );
    }

    // Test 14
    {
        FPSCounter counter;

        simulateFPS(counter, 60);

        counter.pause();
        counter.reset();

        check(
            !counter.isInitialized() &&
            !counter.isPaused() &&
            counter.getFPS() == 0.0 &&
            counter.getAverageFPS() == 0.0 &&
            counter.getTotalFrames() == 0 &&
            counter.getElapsedSeconds() == 0.0 &&
            counter.getLastFrameTimeMs() == 0.0,
            "Complete counter reset"
        );
    }

    // Test 15
    {
        FPSCounter counter;

        counter.updateAt(createTimePoint(1.0));
        counter.updateAt(createTimePoint(1.0));
        counter.updateAt(createTimePoint(0.5));

        check(
            counter.getTotalFrames() == 1 &&
            counter.getElapsedSeconds() == 0.0,
            "Duplicate and backward timestamp rejection"
        );
    }

    // Test 16
    {
        check(
            rejectsInterval(0.0) &&
            rejectsInterval(-1.0) &&
            rejectsInterval(
                numeric_limits<double>::infinity()
            ) &&
            rejectsInterval(
                numeric_limits<double>::quiet_NaN()
            ),
            "Invalid update interval rejection"
        );
    }

    // Test 17
    {
        FPSCounter counter(1.0);

        counter.updateAt(createTimePoint(0.0));
        counter.updateAt(createTimePoint(0.5));

        bool beforeInterval =
            counter.getFPS() == 0.0;

        counter.updateAt(createTimePoint(1.0));

        check(
            beforeInterval &&
            approximatelyEqual(counter.getFPS(), 2.0),
            "Custom update interval"
        );
    }

    // Test 18
    {
        FPSCounter first;
        FPSCounter second;

        simulateFPS(first, 25);
        simulateFPS(second, 60);

        check(
            approximatelyEqual(first.getFPS(), 25.0) &&
            approximatelyEqual(second.getFPS(), 60.0),
            "Independent FPS counters"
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