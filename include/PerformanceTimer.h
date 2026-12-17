#pragma once

#include <chrono>
#include <functional>
#include <utility>

class PerformanceTimer {

private:

    // ========================================
    // Clock Configuration
    // ========================================

    using Clock = std::chrono::steady_clock;

    using TimePoint = Clock::time_point;

    TimePoint startTime{};

    bool running = false;

public:

    // ========================================
    // Constructor
    // ========================================

    PerformanceTimer() = default;

    // ========================================
    // Start Timer
    // ========================================

    void start() {

        startTime = Clock::now();

        running = true;
    }

    // ========================================
    // Stop Timer
    // ========================================

    double stop() {

        if (!running) {

            return 0.0;
        }

        TimePoint endTime = Clock::now();

        running = false;

        return std::chrono::duration<
            double,
            std::milli
        >(
            endTime - startTime
        ).count();
    }

    // ========================================
    // Get Elapsed Time
    // ========================================

    double elapsedMs() const {

        if (!running) {

            return 0.0;
        }

        return std::chrono::duration<
            double,
            std::milli
        >(
            Clock::now() - startTime
        ).count();
    }

    // ========================================
    // Check Timer Status
    // ========================================

    bool isRunning() const {

        return running;
    }

    // ========================================
    // Reset Timer
    // ========================================

    void reset() {

        startTime = TimePoint{};

        running = false;
    }

    // ========================================
    // Measure Callable Execution Time
    // ========================================

    template <typename Function>
    static double measure(Function&& function) {

        const auto start = Clock::now();

        std::invoke(
            std::forward<Function>(function)
        );

        const auto end = Clock::now();

        return std::chrono::duration<
            double,
            std::milli
        >(
            end - start
        ).count();
    }
};