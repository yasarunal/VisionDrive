#include "VideoEngine.h"

#include <algorithm>
#include <filesystem>
#include <cmath>
#include <limits>

using namespace std;

// ========================================
// Destructor
// ========================================

VideoEngine::~VideoEngine() {

    close();
}

// ========================================
// Open Video
// ========================================

bool VideoEngine::open(
    const string& filePath
) {

    // Close previous video
    close();

    // Validate file path
    if (filePath.empty()) {

        return false;
    }

    // Open video file
    if (!capture.open(filePath)) {

        return false;
    }

    // Store file information
    videoInfo.filePath = filePath;

    videoInfo.fileName =
        filesystem::path(filePath).filename().string();

    // Extract video properties
    extractVideoInfo();

    if (!videoInfo.valid) {

        close();

        return false;
    }

    currentFrame = 0;

    return true;
}

// ========================================
// Close Video
// ========================================

void VideoEngine::close() {

    if (capture.isOpened()) {

        capture.release();
    }

    videoInfo.reset();

    currentFrame = 0;
}

// ========================================
// Check Video Status
// ========================================

bool VideoEngine::isOpened() const {

    return capture.isOpened();
}

// ========================================
// Extract Video Information
// ========================================

void VideoEngine::extractVideoInfo() {

    if (!capture.isOpened()) {

        videoInfo.valid = false;

        return;
    }

    // Video resolution
    double width =
        capture.get(cv::CAP_PROP_FRAME_WIDTH);

    double height =
        capture.get(cv::CAP_PROP_FRAME_HEIGHT);

    // Video FPS
    double fps =
        capture.get(cv::CAP_PROP_FPS);

    // Total frame count
    double frameCount =
        capture.get(cv::CAP_PROP_FRAME_COUNT);

    // Validate resolution
    if (!isfinite(width) ||
        !isfinite(height) ||
        width < 1.0 ||
        height < 1.0 ||
        width > numeric_limits<int>::max() ||
        height > numeric_limits<int>::max()) {

        videoInfo.valid = false;

        return;
    }

    videoInfo.width = static_cast<int>(width);

    videoInfo.height = static_cast<int>(height);

    // Validate FPS
    if (isfinite(fps) && fps > 0.0) {

        videoInfo.fps = fps;
    }

    else {

        videoInfo.fps = 0.0;
    }

    // Validate frame count
    if (isfinite(frameCount) &&
        frameCount > 0.0 &&
        frameCount < static_cast<double>(
            numeric_limits<int64_t>::max()
        )) {

        videoInfo.totalFrames =
            static_cast<int64_t>(frameCount);
    }

    else {

        videoInfo.totalFrames = 0;
    }

    videoInfo.valid = true;
}

// ========================================
// Read Next Frame
// ========================================

bool VideoEngine::readFrame(
    cv::Mat& frame
) {

    if (!capture.isOpened()) {

        frame.release();

        return false;
    }

    // Read and decode next frame
    bool success = capture.read(frame);

    if (!success || frame.empty()) {

        frame.release();

        return false;
    }

    currentFrame++;

    return true;
}

// ========================================
// Seek Specific Frame
// ========================================

bool VideoEngine::seekFrame(
    int64_t frameIndex
) {

    if (!capture.isOpened()) {

        return false;
    }

    // Validate frame index
    if (frameIndex < 0) {

        return false;
    }

    if (videoInfo.totalFrames > 0 &&
        frameIndex >= videoInfo.totalFrames) {

        return false;
    }

    // Change video position
    bool success = capture.set(
        cv::CAP_PROP_POS_FRAMES,
        static_cast<double>(frameIndex)
    );

    if (!success) {

        return false;
    }

    currentFrame = frameIndex;

    return true;
}

// ========================================
// Restart Video
// ========================================

bool VideoEngine::restart() {

    return seekFrame(0);
}

// ========================================
// Get Video Information
// ========================================

const VideoInfo& VideoEngine::getVideoInfo() const {

    return videoInfo;
}

// ========================================
// Get Current Frame Index
// ========================================

int64_t VideoEngine::getCurrentFrame() const {

    return currentFrame;
}

// ========================================
// Get Current Time in Seconds
// ========================================

double VideoEngine::getCurrentTimeSeconds() const {

    if (!capture.isOpened() ||
        videoInfo.fps <= 0.0) {

        return 0.0;
    }

    return static_cast<double>(currentFrame)
           / videoInfo.fps;
}

// ========================================
// Get Video Progress Percentage
// ========================================

double VideoEngine::getProgressPercentage() const {

    if (!capture.isOpened() ||
        videoInfo.totalFrames <= 0) {

        return 0.0;
    }

    double progress =

        (static_cast<double>(currentFrame)
        / videoInfo.totalFrames) * 100.0;

    return clamp(progress, 0.0, 100.0);
}