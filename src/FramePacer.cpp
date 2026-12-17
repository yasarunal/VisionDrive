#include "FramePacer.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <thread>

using namespace std;

namespace
{
    constexpr double LATENESS_TOLERANCE_MS = 1.0;

    double toMilliseconds(FramePacer::Duration duration)
    {
        return chrono::duration<double, milli>(
            duration
        ).count();
    }
}

// ========================================
// Constructor
// ========================================

FramePacer::FramePacer(double fps)
{
    validateFPS(fps);

    targetFPS = fps;

    updateFrameDuration();
}

// ========================================
// FPS Validation
// ========================================

void FramePacer::validateFPS(double fps) const
{
    if (!isfinite(fps) || fps <= 0.0)
    {
        throw invalid_argument(
            "Target FPS must be finite and positive."
        );
    }

    const double intervalSeconds = 1.0 / fps;

    const double minimumSeconds =
        chrono::duration<double>(
            Duration{1}
        ).count();

    const double maximumSeconds =
        chrono::duration<double>(
            Duration::max() / 4
        ).count();

    if (!isfinite(intervalSeconds) ||
        intervalSeconds < minimumSeconds ||
        intervalSeconds > maximumSeconds)
    {
        throw invalid_argument(
            "Target FPS exceeds supported clock range."
        );
    }
}

// ========================================
// Frame Duration Calculation
// ========================================

void FramePacer::updateFrameDuration()
{
    frameIntervalMs = 1000.0 / targetFPS;

    frameDuration =
        chrono::round<Duration>(
            chrono::duration<double>(
                1.0 / targetFPS
            )
        );
}

// ========================================
// Initialization
// ========================================

void FramePacer::start()
{
    startAt(Clock::now());
}

void FramePacer::startAt(TimePoint now)
{
    reset();

    startTime = now;

    nextDeadline = now + frameDuration;

    initialized = true;
    paused = false;
}

// ========================================
// Absolute Deadline Scheduling
// ========================================

void FramePacer::scheduleNextFrame(TimePoint now)
{
    const double latenessMs =
        max(
            0.0,
            toMilliseconds(now - nextDeadline)
        );

    lastLatenessMs = latenessMs;

    totalLatenessMs += latenessMs;

    maximumLatenessMs = max(
        maximumLatenessMs,
        latenessMs
    );

    if (latenessMs > LATENESS_TOLERANCE_MS)
    {
        lateFrames++;
    }

    scheduledFrames++;

    // Recover from excessive scheduling delay

    if (latenessMs >= resyncThresholdMs)
    {
        nextDeadline = now + frameDuration;

        resyncCount++;

        return;
    }

    // Preserve the original scheduling timeline

    nextDeadline += frameDuration;
}

// ========================================
// Real-Time Frame Pacing
// ========================================

void FramePacer::waitForNextFrame()
{
    if (paused)
    {
        return;
    }

    if (!initialized)
    {
        start();
    }

    const TimePoint beforeWait = Clock::now();

    lastWaitTimeMs = 0.0;

    if (beforeWait < nextDeadline)
    {
        this_thread::sleep_until(nextDeadline);

        const TimePoint afterWait = Clock::now();

        lastWaitTimeMs =
            toMilliseconds(afterWait - beforeWait);

        totalWaitTimeMs += lastWaitTimeMs;

        scheduleNextFrame(afterWait);

        return;
    }

    // Frame processing already exceeded the deadline

    scheduleNextFrame(beforeWait);
}

// ========================================
// Deterministic Scheduling
// ========================================

void FramePacer::advanceAt(TimePoint now)
{
    if (paused)
    {
        return;
    }

    if (!initialized)
    {
        startAt(now);

        return;
    }

    if (now < nextDeadline)
    {
        return;
    }

    lastWaitTimeMs = 0.0;

    scheduleNextFrame(now);
}

// ========================================
// Pause
// ========================================

void FramePacer::pause()
{
    if (paused)
    {
        return;
    }

    paused = true;

    lastWaitTimeMs = 0.0;
    lastLatenessMs = 0.0;
}

// ========================================
// Resume
// ========================================

void FramePacer::resume()
{
    resumeAt(Clock::now());
}

void FramePacer::resumeAt(TimePoint now)
{
    if (!paused)
    {
        return;
    }

    if (!initialized)
    {
        startAt(now);

        return;
    }

    paused = false;

    nextDeadline = now + frameDuration;

    lastWaitTimeMs = 0.0;
    lastLatenessMs = 0.0;
}

// ========================================
// Reset
// ========================================

void FramePacer::reset()
{
    initialized = false;
    paused = false;

    startTime = TimePoint{};
    nextDeadline = TimePoint{};

    scheduledFrames = 0;
    lateFrames = 0;
    resyncCount = 0;

    lastWaitTimeMs = 0.0;
    lastLatenessMs = 0.0;

    totalWaitTimeMs = 0.0;
    totalLatenessMs = 0.0;

    maximumLatenessMs = 0.0;
}

// ========================================
// Target FPS Configuration
// ========================================

void FramePacer::setTargetFPS(double fps)
{
    validateFPS(fps);

    targetFPS = fps;

    updateFrameDuration();

    if (initialized)
    {
        nextDeadline =
            Clock::now() + frameDuration;
    }
}

double FramePacer::getTargetFPS() const
{
    return targetFPS;
}

double FramePacer::getFrameIntervalMs() const
{
    return frameIntervalMs;
}

// ========================================
// Resynchronization Configuration
// ========================================

void FramePacer::setResyncThresholdMs(
    double thresholdMs
)
{
    if (!isfinite(thresholdMs) ||
        thresholdMs <= 0.0)
    {
        throw invalid_argument(
            "Resync threshold must be finite and positive."
        );
    }

    resyncThresholdMs = thresholdMs;
}

double FramePacer::getResyncThresholdMs() const
{
    return resyncThresholdMs;
}

// ========================================
// Remaining Time
// ========================================

double FramePacer::getRemainingTimeMs() const
{
    return getRemainingTimeMsAt(
        Clock::now()
    );
}

double FramePacer::getRemainingTimeMsAt(
    TimePoint now
) const
{
    if (!initialized || paused)
    {
        return 0.0;
    }

    return max(
        0.0,
        toMilliseconds(nextDeadline - now)
    );
}

// ========================================
// Waiting Statistics
// ========================================

double FramePacer::getLastWaitTimeMs() const
{
    return lastWaitTimeMs;
}

double FramePacer::getAverageWaitTimeMs() const
{
    if (scheduledFrames == 0)
    {
        return 0.0;
    }

    return totalWaitTimeMs /
           static_cast<double>(scheduledFrames);
}

// ========================================
// Lateness Statistics
// ========================================

double FramePacer::getLastLatenessMs() const
{
    return lastLatenessMs;
}

double FramePacer::getAverageLatenessMs() const
{
    if (scheduledFrames == 0)
    {
        return 0.0;
    }

    return totalLatenessMs /
           static_cast<double>(scheduledFrames);
}

double FramePacer::getMaximumLatenessMs() const
{
    return maximumLatenessMs;
}

// ========================================
// Frame Statistics
// ========================================

int64_t FramePacer::getScheduledFrames() const
{
    return scheduledFrames;
}

int64_t FramePacer::getLateFrames() const
{
    return lateFrames;
}

int64_t FramePacer::getResyncCount() const
{
    return resyncCount;
}

double FramePacer::getLateFrameRate() const
{
    if (scheduledFrames == 0)
    {
        return 0.0;
    }

    return (
        static_cast<double>(lateFrames) /
        static_cast<double>(scheduledFrames)
    ) * 100.0;
}

// ========================================
// State Information
// ========================================

bool FramePacer::isInitialized() const
{
    return initialized;
}

bool FramePacer::isPaused() const
{
    return paused;
}