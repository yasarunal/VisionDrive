#pragma once

#include <chrono>
#include <cstdint>

class FramePacer
{
public:

    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using Duration = Clock::duration;

private:

    // Target timing configuration

    double targetFPS = 25.0;
    double frameIntervalMs = 40.0;

    Duration frameDuration{};

    // Scheduling state

    TimePoint nextDeadline{};
    TimePoint startTime{};

    bool initialized = false;
    bool paused = false;

    // Frame statistics

    std::int64_t scheduledFrames = 0;
    std::int64_t lateFrames = 0;
    std::int64_t resyncCount = 0;

    // Timing statistics

    double lastWaitTimeMs = 0.0;
    double lastLatenessMs = 0.0;

    double totalWaitTimeMs = 0.0;
    double totalLatenessMs = 0.0;
    double maximumLatenessMs = 0.0;

    // Recovery configuration

    double resyncThresholdMs = 200.0;

    // Internal helpers

    void validateFPS(double fps) const;

    void updateFrameDuration();

    void scheduleNextFrame(TimePoint now);

public:

    // Constructor

    explicit FramePacer(double fps = 25.0);

    // Initialization

    void start();

    void startAt(TimePoint now);

    // Frame scheduling

    void waitForNextFrame();

    void advanceAt(TimePoint now);

    // Playback controls

    void pause();

    void resume();

    void resumeAt(TimePoint now);

    void reset();

    // Configuration

    void setTargetFPS(double fps);

    double getTargetFPS() const;

    double getFrameIntervalMs() const;

    void setResyncThresholdMs(double thresholdMs);

    double getResyncThresholdMs() const;

    // Timing information

    double getRemainingTimeMs() const;

    double getRemainingTimeMsAt(
        TimePoint now
    ) const;

    double getLastWaitTimeMs() const;

    double getAverageWaitTimeMs() const;

    double getLastLatenessMs() const;

    double getAverageLatenessMs() const;

    double getMaximumLatenessMs() const;

    // Frame statistics

    std::int64_t getScheduledFrames() const;

    std::int64_t getLateFrames() const;

    std::int64_t getResyncCount() const;

    double getLateFrameRate() const;

    // State information

    bool isInitialized() const;

    bool isPaused() const;
};