#include "FPSCounter.h"

#include <cmath>
#include <stdexcept>

using namespace std;

// ========================================
// Constructor
// ========================================

FPSCounter::FPSCounter(double updateInterval) {

    if (!isfinite(updateInterval) ||
        updateInterval <= 0.0) {

        throw invalid_argument(
            "Update interval must be positive."
        );
    }

    updateIntervalSeconds = updateInterval;
}

// ========================================
// Update FPS Counter
// ========================================

void FPSCounter::update() {

    updateAt(Clock::now());
}

// ========================================
// Update With Specific Time
// ========================================

void FPSCounter::updateAt(TimePoint now) {

    // Ignore updates while paused
    if (paused) {

        return;
    }

    // First frame initialization
    if (!initialized) {

        windowStart = now;

        lastFrameTime = now;

        initialized = true;

        totalFrames = 1;

        frameCount = 0;

        return;
    }

    // First frame after resume
    if (waitingForNextFrame) {

        windowStart = now;

        lastFrameTime = now;

        frameCount = 0;

        totalFrames++;

        waitingForNextFrame = false;

        return;
    }

    // Calculate frame duration
    double elapsedSeconds =
        chrono::duration<double>(
            now - lastFrameTime
        ).count();

    // Ignore invalid time intervals
    if (!isfinite(elapsedSeconds) ||
        elapsedSeconds <= 0.0) {

        return;
    }

    // Calculate frame time
    lastFrameTimeMs =
        elapsedSeconds * 1000.0;

    // Update elapsed time
    totalElapsedSeconds += elapsedSeconds;

    // Update frame counters
    frameCount++;

    totalFrames++;

    measuredIntervals++;

    // Calculate current measurement window
    double windowDuration =
        chrono::duration<double>(
            now - windowStart
        ).count();

    // Update FPS
    if (windowDuration >= updateIntervalSeconds) {

        currentFPS =
            static_cast<double>(frameCount)
            / windowDuration;

        frameCount = 0;

        windowStart = now;
    }

    // Store last frame time
    lastFrameTime = now;
}

// ========================================
// Pause FPS Counter
// ========================================

void FPSCounter::pause() {

    if (paused) {

        return;
    }

    paused = true;

    currentFPS = 0.0;

    lastFrameTimeMs = 0.0;

    frameCount = 0;
}

// ========================================
// Resume FPS Counter
// ========================================

void FPSCounter::resume() {

    if (!paused) {

        return;
    }

    paused = false;

    if (initialized) {

        waitingForNextFrame = true;
    }
}

// ========================================
// Reset FPS Counter
// ========================================

void FPSCounter::reset() {

    windowStart = TimePoint{};

    lastFrameTime = TimePoint{};

    frameCount = 0;

    totalFrames = 0;

    measuredIntervals = 0;

    currentFPS = 0.0;

    totalElapsedSeconds = 0.0;

    lastFrameTimeMs = 0.0;

    initialized = false;

    paused = false;

    waitingForNextFrame = false;
}

// ========================================
// Get Current FPS
// ========================================

double FPSCounter::getFPS() const {

    return currentFPS;
}

// ========================================
// Get Average FPS
// ========================================

double FPSCounter::getAverageFPS() const {

    if (totalElapsedSeconds <= 0.0 ||
        measuredIntervals == 0) {

        return 0.0;
    }

    return static_cast<double>(
        measuredIntervals
    ) / totalElapsedSeconds;
}

// ========================================
// Get Last Frame Time
// ========================================

double FPSCounter::getLastFrameTimeMs() const {

    return lastFrameTimeMs;
}

// ========================================
// Get Total Active Time
// ========================================

double FPSCounter::getElapsedSeconds() const {

    return totalElapsedSeconds;
}

// ========================================
// Get Total Frames
// ========================================

int64_t FPSCounter::getTotalFrames() const {

    return totalFrames;
}

// ========================================
// Check Initialization
// ========================================

bool FPSCounter::isInitialized() const {

    return initialized;
}

// ========================================
// Check Pause Status
// ========================================

bool FPSCounter::isPaused() const {

    return paused;
}