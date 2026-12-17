#pragma once

#include <string>
#include <cstdint>
#include <cmath>

struct VideoInfo {

    // ========================================
    // File Information
    // ========================================

    std::string filePath;
    std::string fileName;

    // ========================================
    // Resolution
    // ========================================

    int width = 0;
    int height = 0;

    // ========================================
    // Video Properties
    // ========================================

    double fps = 0.0;

    std::int64_t totalFrames = 0;

    // ========================================
    // Video Status
    // ========================================

    bool valid = false;

    // ========================================
    // Calculate Duration in Seconds
    // ========================================

    double getDurationSeconds() const {

        if (!std::isfinite(fps) ||
            fps <= 0.0 ||
            totalFrames <= 0) {

            return 0.0;
        }

        return static_cast<double>(totalFrames) / fps;
    }

    // ========================================
    // Calculate Duration in Minutes
    // ========================================

    double getDurationMinutes() const {

        return getDurationSeconds() / 60.0;
    }

    // ========================================
    // Calculate Aspect Ratio
    // ========================================

    double getAspectRatio() const {

        if (width <= 0 || height <= 0) {

            return 0.0;
        }

        return static_cast<double>(width) / height;
    }

    // ========================================
    // Calculate Total Pixels Per Frame
    // ========================================

    std::int64_t getPixelCount() const {

        if (width <= 0 || height <= 0) {

            return 0;
        }

        return static_cast<std::int64_t>(width)
               * height;
    }

    // ========================================
    // Calculate Frame Interval
    // ========================================

    double getFrameIntervalMs() const {

        if (!std::isfinite(fps) || fps <= 0.0) {

            return 0.0;
        }

        return 1000.0 / fps;
    }

    // ========================================
    // Reset Video Information
    // ========================================

    void reset() {

        *this = VideoInfo{};
    }
};