#pragma once

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

#include <string>
#include <cstdint>

#include "VideoInfo.h"

class VideoEngine {

private:

    // ========================================
    // Video Capture
    // ========================================

    cv::VideoCapture capture;

    // ========================================
    // Video Information
    // ========================================

    VideoInfo videoInfo;

    // ========================================
    // Frame Tracking
    // ========================================

    std::int64_t currentFrame = 0;

    // ========================================
    // Private Methods
    // ========================================

    void extractVideoInfo();

public:

    // ========================================
    // Constructor and Destructor
    // ========================================

    VideoEngine() = default;

    ~VideoEngine();

    // ========================================
    // Disable Copy Operations
    // ========================================

    VideoEngine(const VideoEngine&) = delete;

    VideoEngine& operator=(
        const VideoEngine&
    ) = delete;

    // ========================================
    // Video Management
    // ========================================

    bool open(const std::string& filePath);

    void close();

    bool isOpened() const;

    // ========================================
    // Frame Operations
    // ========================================

    bool readFrame(cv::Mat& frame);

    bool seekFrame(std::int64_t frameIndex);

    bool restart();

    // ========================================
    // Video Information
    // ========================================

    const VideoInfo& getVideoInfo() const;

    std::int64_t getCurrentFrame() const;

    double getCurrentTimeSeconds() const;

    double getProgressPercentage() const;
};