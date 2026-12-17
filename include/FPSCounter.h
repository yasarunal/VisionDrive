#pragma once

#include <chrono>
#include <cstdint>

class FPSCounter {

private:

    // ========================================
    // Clock Configuration
    // ========================================

    using Clock = std::chrono::steady_clock;

    using TimePoint = Clock::time_point;

    // ========================================
    // Time Tracking
    // ========================================

    TimePoint windowStart{};

    TimePoint lastFrameTime{};

    // ========================================
    // Frame Statistics
    // ========================================

    std::int64_t frameCount = 0;

    std::int64_t totalFrames = 0;
    std::int64_t measuredIntervals = 0;

 bool waitingForNextFrame = false;

    // ========================================
    // FPS Statistics
    // ========================================

    double currentFPS = 0.0;

    double totalElapsedSeconds = 0.0;

    double lastFrameTimeMs = 0.0;

    // ========================================
    // Configuration
    // ========================================

    double updateIntervalSeconds = 0.5;

    // ========================================
    // Counter State
    // ========================================

    bool initialized = false;

    bool paused = false;

public:

    // ========================================
    // Constructor
    // ========================================

    explicit FPSCounter(
        double updateInterval = 0.5
    );

    // ========================================
    // Frame Management
    // ========================================

    void update();

    void updateAt(TimePoint now);

    // ========================================
    // Playback Management
    // ========================================

    void pause();

    void resume();

    void reset();

    // ========================================
    // FPS Information
    // ========================================

    double getFPS() const;

    double getAverageFPS() const;

    double getLastFrameTimeMs() const;

    double getElapsedSeconds() const;

    std::int64_t getTotalFrames() const;

    // ========================================
    // Status
    // ========================================

    bool isInitialized() const;

    bool isPaused() const;
};