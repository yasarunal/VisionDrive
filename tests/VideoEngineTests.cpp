#include <iostream>
#include <string>
#include <cmath>
#include <filesystem>
#include <chrono>

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

#include "VideoEngine.h"
#include "VideoInfo.h"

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
// Create Synthetic Test Video
// ========================================

bool createTestVideo(const string& filePath) {

    const int width = 320;
    const int height = 240;

    const double fps = 25.0;

    const int frameCount = 100;

    cv::VideoWriter writer;

    int codec = cv::VideoWriter::fourcc(
        'M', 'J', 'P', 'G'
    );

    if (!writer.open(
            filePath,
            codec,
            fps,
            cv::Size(width, height),
            true
        )) {

        return false;
    }

    for (int i = 0; i < frameCount; i++) {

        cv::Mat frame(
            height,
            width,
            CV_8UC3,
            cv::Scalar(i * 2, i * 2, i * 2)
        );

        writer.write(frame);
    }

    writer.release();

    return true;
}

// ========================================
// VideoEngine Unit Tests
// ========================================

int main() {

    int passed = 0;
    int failed = 0;

    VideoEngine video;

    const auto timestamp =
        chrono::steady_clock::now()
            .time_since_epoch().count();

    string testVideoPath =
        "visiondrive_test_"
        + to_string(timestamp)
        + ".avi";

    cout << "====================================" << endl;
    cout << "   VisionDrive VideoEngine Tests    " << endl;
    cout << "====================================" << endl;

    // ========================================
    // Test 1: Initial State
    // ========================================

    checkTest(
        !video.isOpened() &&
        video.getCurrentFrame() == 0 &&
        !video.getVideoInfo().valid,
        "Initial video engine state",
        passed,
        failed
    );

    // ========================================
    // Test 2: Empty File Path
    // ========================================

    checkTest(
        !video.open("") &&
        !video.isOpened(),
        "Empty file path rejection",
        passed,
        failed
    );

    // Create temporary test video
    if (!createTestVideo(testVideoPath)) {

        cerr << "[ERROR] Test video creation failed."
             << endl;

        error_code error;

        filesystem::remove(testVideoPath, error);

        return 1;
    }

    // ========================================
    // Test 3: Open Video
    // ========================================

    bool opened = video.open(testVideoPath);

    checkTest(
        opened &&
        video.isOpened() &&
        video.getVideoInfo().valid,
        "Video opening functionality",
        passed,
        failed
    );

    if (!opened) {

        error_code error;

        filesystem::remove(testVideoPath, error);

        return 1;
    }

    const VideoInfo& info = video.getVideoInfo();

    // ========================================
    // Test 4: Video Resolution
    // ========================================

    checkTest(
        info.width == 320 &&
        info.height == 240 &&
        info.getPixelCount() == 76800,
        "Video resolution validation",
        passed,
        failed
    );

    // ========================================
    // Test 5: FPS and Frame Count
    // ========================================

    checkTest(
        checkEqual(info.fps, 25.0) &&
        info.totalFrames == 100,
        "FPS and frame count",
        passed,
        failed
    );

    // ========================================
    // Test 6: Video Duration
    // ========================================

    checkTest(
        checkEqual(
            info.getDurationSeconds(), 4.0
        ) &&
        checkEqual(
            info.getFrameIntervalMs(), 40.0
        ),
        "Video duration calculation",
        passed,
        failed
    );

    // ========================================
    // Test 7: Frame Reading
    // ========================================

    cv::Mat frame;

    bool frameRead = video.readFrame(frame);

    checkTest(
        frameRead &&
        !frame.empty() &&
        frame.cols == 320 &&
        frame.rows == 240 &&
        video.getCurrentFrame() == 1,
        "Frame reading functionality",
        passed,
        failed
    );

    // ========================================
    // Test 8: Frame Seeking
    // ========================================

    bool seekSuccess = video.seekFrame(50);

    bool seekRead =
        seekSuccess && video.readFrame(frame);

    checkTest(
        seekRead &&
        !frame.empty() &&
        video.getCurrentFrame() == 51 &&
        abs(cv::mean(frame)[0] - 100.0) <= 5.0,
        "Frame seeking functionality",
        passed,
        failed
    );

    // ========================================
    // Test 9: Video Restart
    // ========================================

    bool restartSuccess = video.restart();

    checkTest(
        restartSuccess &&
        video.getCurrentFrame() == 0 &&
        checkEqual(
            video.getCurrentTimeSeconds(), 0.0
        ),
        "Video restart functionality",
        passed,
        failed
    );

    // ========================================
    // Test 10: Progress Calculation
    // ========================================

    bool progressSeek = video.seekFrame(50);

    checkTest(
        progressSeek &&
        checkEqual(
            video.getProgressPercentage(), 50.0
        ) &&
        checkEqual(
            video.getCurrentTimeSeconds(), 2.0
        ),
        "Video progress calculation",
        passed,
        failed
    );

    // ========================================
    // Test 11: End of Video
    // ========================================

    bool lastSeek = video.seekFrame(99);

    bool lastFrameRead =
        lastSeek && video.readFrame(frame);

    bool endReached = !video.readFrame(frame);

    checkTest(
        lastFrameRead &&
        endReached &&
        frame.empty() &&
        video.getCurrentFrame() == 100 &&
        checkEqual(
            video.getProgressPercentage(), 100.0
        ),
        "End of video handling",
        passed,
        failed
    );

    // ========================================
    // Test 12: Resource Cleanup
    // ========================================

    video.close();

    checkTest(
        !video.isOpened() &&
        !video.getVideoInfo().valid &&
        video.getCurrentFrame() == 0 &&
        checkEqual(
            video.getProgressPercentage(), 0.0
        ),
        "Video resource cleanup",
        passed,
        failed
    );

    // ========================================
    // Remove Temporary Video
    // ========================================

    error_code error;

    filesystem::remove(testVideoPath, error);

    if (error) {

        cerr << "[WARNING] Temporary file cleanup failed."
             << endl;
    }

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