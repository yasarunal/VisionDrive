#include "BenchmarkEngine.h"
#include "BenchmarkConfig.h"
#include "BenchmarkResult.h"
#include "BenchmarkSummary.h"

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <limits>
#include <stdexcept>

using namespace std;

int passedTests = 0;
int failedTests = 0;

// ========================================
// Test Helpers
// ========================================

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
    double tolerance = 0.0001
)
{
    return abs(a - b) <= tolerance;
}

template<typename Function>
bool rejectsInvalidArgument(Function function)
{
    try
    {
        function();

        return false;
    }
    catch (const invalid_argument&)
    {
        return true;
    }
}

// ========================================
// Synthetic Benchmark Result
// ========================================

BenchmarkResult createResult(
    bool smoothingEnabled,
    double processingTimeMs,
    double executionFPS,
    bool warmup = false
)
{
    BenchmarkResult result{};

    result.iteration = 1;
    result.executionOrder = 1;

    result.warmup = warmup;

    result.smoothingEnabled = smoothingEnabled;

    result.smoothingAlpha =
        smoothingEnabled ? 0.35 : 0.0;

    result.videoWidth = 1280;
    result.videoHeight = 720;

    result.sourceFPS = 25.0;

    result.processedFrames = 100;

    result.elapsedSeconds =
        100.0 / executionFPS;

    result.successful = true;

    result.metrics.totalFrames = 100;
    result.metrics.validFrames = 100;
    result.metrics.invalidFrames = 0;

    result.metrics.sourceFPS = 25.0;

    result.metrics.averageProcessingTimeMs =
        processingTimeMs;

    result.metrics.averageProcessingFPS =
        1000.0 / processingTimeMs;

    result.metrics.averageFPS = executionFPS;

    result.metrics.averageFrameTimeMs =
        1000.0 / executionFPS;

    result.metrics.detectionRate = 100.0;

    result.metrics.validFramePairs = 99;

    result.metrics.averageRawVariationPixels =
        5.0;

    result.metrics.averageSmoothedVariationPixels =
        smoothingEnabled ? 2.0 : 5.0;

    result.metrics.smoothingReductionPercent =
        smoothingEnabled ? 60.0 : 0.0;

    result.metrics.frameBudgetMs = 40.0;

    result.metrics.overBudgetFrames = 0;

    result.metrics.overBudgetPercentage = 0.0;

    return result;
}

// ========================================
// Main Test Suite
// ========================================

int main()
{
    cout << "========================================" << endl;
    cout << "    VisionDrive BenchmarkEngine Tests   " << endl;
    cout << "========================================" << endl;

    try
    {
        BenchmarkConfig config;

        config.verbose = false;
        config.exportCSV = false;
        config.exportSummary = false;

        BenchmarkEngine engine(config);

        // Test 1
        {
            check(
                config.iterations == 10 &&
                config.warmupIterations == 1,
                "Default benchmark configuration"
            );
        }

        // Test 2
        {
            check(
                config.getScenarioCount() == 2,
                "Default scenario count"
            );
        }

        // Test 3
        {
            check(
                config.getTotalMeasuredRuns() == 20,
                "Measured run calculation"
            );
        }

        // Test 4
        {
            check(
                config.getTotalWarmupRuns() == 2,
                "Warmup run calculation"
            );
        }

        // Test 5
        {
            check(
                config.getTotalRuns() == 22,
                "Total execution count"
            );
        }

        // Test 6
        {
            BenchmarkConfig custom = config;

            custom.benchmarkWithEMA = false;

            check(
                custom.getScenarioCount() == 1 &&
                custom.getTotalRuns() == 11,
                "Single scenario configuration"
            );
        }

        // Test 7
        {
            BenchmarkConfig invalid = config;

            invalid.iterations = 0;

            check(
                rejectsInvalidArgument([&]()
                {
                    invalid.validate();
                }),
                "Zero iteration rejection"
            );
        }

        // Test 8
        {
            BenchmarkConfig invalid = config;

            invalid.warmupIterations = -1;

            check(
                rejectsInvalidArgument([&]()
                {
                    invalid.validate();
                }),
                "Negative warmup rejection"
            );
        }

        // Test 9
        {
            BenchmarkConfig invalid = config;

            invalid.maxFrames = -10;

            check(
                rejectsInvalidArgument([&]()
                {
                    invalid.validate();
                }),
                "Negative frame limit rejection"
            );
        }

        // Test 10
        {
            BenchmarkConfig invalid = config;

            invalid.benchmarkWithEMA = false;
            invalid.benchmarkWithoutEMA = false;

            check(
                rejectsInvalidArgument([&]()
                {
                    invalid.validate();
                }),
                "Empty scenario rejection"
            );
        }

        // Test 11
        {
            BenchmarkConfig invalid = config;

            invalid.smoothingAlpha = 1.5;

            check(
                rejectsInvalidArgument([&]()
                {
                    invalid.validate();
                }),
                "Invalid EMA alpha rejection"
            );
        }

        // Test 12
        {
            BenchmarkConfig invalid = config;

            invalid.videoPath.clear();

            check(
                rejectsInvalidArgument([&]()
                {
                    invalid.validate();
                }),
                "Empty video path rejection"
            );
        }

        // Test 13
        {
            BenchmarkConfig invalid = config;

            invalid.outputDirectory.clear();

            check(
                rejectsInvalidArgument([&]()
                {
                    invalid.validate();
                }),
                "Empty output directory rejection"
            );
        }

        // Test 14
        {
            BenchmarkResult result{};

            check(
                !result.isValid() &&
                !result.isMeasuredRun() &&
                result.getExecutionFPS() == 0.0,
                "Initial benchmark result state"
            );
        }

        // Test 15
        {
            auto result =
                createResult(false, 10.0, 100.0);

            check(
                approximatelyEqual(
                    result.getExecutionFPS(),
                    100.0
                ),
                "Execution FPS calculation"
            );
        }

        // Test 16
        {
            auto result =
                createResult(false, 10.0, 100.0);

            check(
                approximatelyEqual(
                    result.getAverageExecutionTimeMs(),
                    10.0
                ),
                "Average execution time calculation"
            );
        }

        // Test 17
        {
            auto result =
                createResult(false, 10.0, 100.0);

            check(
                approximatelyEqual(
                    result.getRealtimeFactor(),
                    4.0
                ),
                "Real-time factor calculation"
            );
        }

        // Test 18
        {
            auto fast =
                createResult(false, 10.0, 100.0);

            auto slow =
                createResult(false, 60.0, 15.0);

            check(
                fast.meetsAverageRealtimeTarget() &&
                !slow.meetsAverageRealtimeTarget(),
                "Real-time capability evaluation"
            );
        }

        // Test 19
        {
            auto result =
                createResult(true, 10.0, 90.0, true);

            check(
                result.isValid() &&
                !result.isMeasuredRun(),
                "Warmup eligibility exclusion"
            );
        }

        // Test 20
        {
            auto result =
                createResult(true, 10.0, 90.0);

            result.successful = false;

            check(
                !result.isValid() &&
                !result.isMeasuredRun(),
                "Failed result exclusion"
            );
        }

        // Test 21
        {
            auto result =
                createResult(true, 10.0, 90.0);

            result.reset();

            check(
                result.processedFrames == 0 &&
                !result.successful &&
                !result.metrics.hasData(),
                "Benchmark result reset"
            );
        }

        // Statistical dataset

        const vector<double> values =
        {
            10.0,
            20.0,
            30.0,
            40.0,
            50.0
        };

        const BenchmarkStatistics stats =
            engine.calculateStatistics(values);

        // Test 22
        {
            check(
                stats.sampleCount == 5 &&
                stats.hasData(),
                "Statistical sample count"
            );
        }

        // Test 23
        {
            check(
                approximatelyEqual(stats.mean, 30.0),
                "Arithmetic mean calculation"
            );
        }

        // Test 24
        {
            check(
                approximatelyEqual(stats.minimum, 10.0) &&
                approximatelyEqual(stats.maximum, 50.0),
                "Minimum and maximum calculation"
            );
        }

        // Test 25
        {
            check(
                approximatelyEqual(stats.median, 30.0),
                "Odd dataset median"
            );
        }

        // Test 26
        {
            const auto evenStats =
                engine.calculateStatistics(
                    {40.0, 10.0, 30.0, 20.0}
                );

            check(
                approximatelyEqual(
                    evenStats.median,
                    25.0
                ),
                "Even unsorted dataset median"
            );
        }

        // Test 27
        {
            check(
                approximatelyEqual(
                    stats.standardDeviation,
                    sqrt(200.0)
                ),
                "Population standard deviation"
            );
        }

        // Test 28
        {
            check(
                approximatelyEqual(stats.p95, 48.0),
                "P95 linear interpolation"
            );
        }

        // Test 29
        {
            check(
                approximatelyEqual(stats.p99, 49.6),
                "P99 linear interpolation"
            );
        }

        // Test 30
        {
            check(
                approximatelyEqual(
                    stats.getRange(),
                    40.0
                ),
                "Statistical range calculation"
            );
        }

        // Test 31
        {
            check(
                approximatelyEqual(
                    stats.getCoefficientOfVariation(),
                    (sqrt(200.0) / 30.0) * 100.0
                ),
                "Coefficient of variation"
            );
        }

        // Test 32
        {
            const auto empty =
                engine.calculateStatistics({});

            check(
                !empty.hasData() &&
                empty.mean == 0.0 &&
                empty.sampleCount == 0,
                "Empty dataset handling"
            );
        }

        // Test 33
        {
            const auto single =
                engine.calculateStatistics({42.0});

            check(
                single.mean == 42.0 &&
                single.median == 42.0 &&
                single.p95 == 42.0 &&
                single.p99 == 42.0 &&
                single.standardDeviation == 0.0,
                "Single sample statistics"
            );
        }

        // Test 34
        {
            check(
                rejectsInvalidArgument([&]()
                {
                    engine.calculateStatistics(
                        {
                            10.0,
                            numeric_limits<double>::quiet_NaN()
                        }
                    );
                }),
                "NaN statistical sample rejection"
            );
        }

        // Test 35
        {
            check(
                rejectsInvalidArgument([&]()
                {
                    engine.calculateStatistics(
                        {
                            10.0,
                            numeric_limits<double>::infinity()
                        }
                    );
                }),
                "Infinite statistical sample rejection"
            );
        }

        // ========================================
        // Scenario Comparison Dataset
        // ========================================

        vector<BenchmarkResult> results;

        results.push_back(
            createResult(false, 10.0, 100.0)
        );

        results.push_back(
            createResult(false, 10.0, 100.0)
        );

        results.push_back(
            createResult(true, 11.0, 90.0)
        );

        results.push_back(
            createResult(true, 11.0, 90.0)
        );

        results.push_back(
            createResult(false, 500.0, 2.0, true)
        );

        results.push_back(
            createResult(true, 500.0, 2.0, true)
        );

        const BenchmarkSummary summary =
            engine.analyzeResults(results);

        // Test 36
        {
            check(
                summary.totalRuns == 6 &&
                summary.successfulRuns == 4 &&
                summary.warmupRuns == 2 &&
                summary.failedRuns == 0,
                "Benchmark run classification"
            );
        }

        // Test 37
        {
            check(
                summary.totalMeasuredFrames == 400,
                "Measured frame aggregation"
            );
        }

        // Test 38
        {
            check(
                approximatelyEqual(
                    summary.emaDisabled.executionFPS.mean,
                    100.0
                ) &&
                approximatelyEqual(
                    summary.emaEnabled.executionFPS.mean,
                    90.0
                ),
                "Warmup contamination prevention"
            );
        }

        // Test 39
        {
            check(
                summary.canCompareScenarios() &&
                summary.hasData(),
                "Scenario comparison availability"
            );
        }

        // Test 40
        {
            check(
                approximatelyEqual(
                    summary.getEMAOverheadPercent(),
                    10.0
                ),
                "EMA processing overhead calculation"
            );
        }

        // Test 41
        {
            check(
                approximatelyEqual(
                    summary.getFPSDifferencePercent(),
                    -10.0
                ),
                "FPS difference calculation"
            );
        }

        // Test 42
        {
            check(
                approximatelyEqual(
                    summary.getStabilityImprovementPercent(),
                    60.0
                ),
                "Stability improvement calculation"
            );
        }

        // Test 43
        {
            check(
                approximatelyEqual(
                    summary.emaDisabled.getOverallFPS(),
                    100.0
                ),
                "Overall execution FPS aggregation"
            );
        }

        // Test 44
        {
            auto failedResults = results;

            failedResults.at(0).successful = false;

            const auto failedSummary =
                engine.analyzeResults(failedResults);

            check(
                failedSummary.failedRuns == 1 &&
                failedSummary.successfulRuns == 3 &&
                failedSummary.totalMeasuredFrames == 300,
                "Failed benchmark exclusion"
            );
        }

        // Test 45
        {
            const auto emptySummary =
                engine.analyzeResults({});

            check(
                !emptySummary.hasData() &&
                !emptySummary.canCompareScenarios() &&
                emptySummary.totalRuns == 0,
                "Empty benchmark summary handling"
            );
        }

        // Test 46
        {
            BenchmarkSummary resetSummary = summary;

            resetSummary.reset();

            check(
                !resetSummary.hasData() &&
                resetSummary.results.empty() &&
                resetSummary.totalRuns == 0 &&
                resetSummary.emaEnabled.smoothingEnabled &&
                !resetSummary.emaDisabled.smoothingEnabled,
                "Complete benchmark summary reset"
            );
        }
    }

    catch (const exception& error)
    {
        cerr << "[ERROR] "
             << error.what() << endl;

        failedTests++;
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