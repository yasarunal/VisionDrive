#pragma once

#include <filesystem>
#include <vector>
#include <string>
#include <cstddef>
#include <cstdint>

#include "Config.h"
#include "BenchmarkConfig.h"
#include "BenchmarkResult.h"
#include "BenchmarkSummary.h"

#include "FrameMetrics.h"
#include "PerformanceMetrics.h"
#include "PerformanceMonitor.h"

class BenchmarkEngine
{
private:

    // ========================================
    // Benchmark Configuration
    // ========================================

    BenchmarkConfig config;

    // ========================================
    // Processing Configuration
    // ========================================

    Config createProcessingConfig(
        bool smoothingEnabled
    ) const;

    // ========================================
    // Scenario Management
    // ========================================

    std::vector<bool> createScenarioOrder(
        int iteration
    ) const;

    // ========================================
    // Single Benchmark Execution
    // ========================================

    BenchmarkResult runSingleBenchmark(
        bool smoothingEnabled,
        int iteration,
        int executionOrder,
        bool warmup
    ) const;

    // ========================================
    // Benchmark Execution Management
    // ========================================

    void runWarmupPhase(
        BenchmarkSummary& summary,
        int& executionOrder
    ) const;

    void runMeasurementPhase(
        BenchmarkSummary& summary,
        int& executionOrder
    ) const;

    // ========================================
    // Statistical Calculations
    // ========================================

    double calculateMean(
        const std::vector<double>& values
    ) const;

    double calculateMedian(
        const std::vector<double>& sortedValues
    ) const;

    double calculateStandardDeviation(
        const std::vector<double>& values,
        double mean
    ) const;

    double calculatePercentile(
        const std::vector<double>& sortedValues,
        double percentile
    ) const;

    // ========================================
    // Scenario Analysis
    // ========================================

    BenchmarkScenarioSummary calculateScenarioSummary(
        const std::vector<BenchmarkResult>& results,
        bool smoothingEnabled
    ) const;

    void calculateOverallSummary(
        BenchmarkSummary& summary
    ) const;

    // ========================================
    // Console Output
    // ========================================

    void printRunResult(
        const BenchmarkResult& result
    ) const;

    void printScenarioSummary(
        const BenchmarkScenarioSummary& scenario
    ) const;

    void printComparison(
        const BenchmarkSummary& summary
    ) const;

    // ========================================
    // File Management
    // ========================================

    void ensureOutputDirectory() const;

    std::string generateTimestamp() const;

    std::filesystem::path generateUniqueFilePath(
        const std::string& prefix,
        const std::string& extension
    ) const;

    // ========================================
    // Report Generation
    // ========================================

    std::string generateCSVHeader() const;

    std::string generateCSVRow(
        const BenchmarkResult& result
    ) const;

    std::string generateSummaryReport(
        const BenchmarkSummary& summary
    ) const;

public:

    // ========================================
    // Constructor
    // ========================================

    explicit BenchmarkEngine(
        const BenchmarkConfig& benchmarkConfig =
            BenchmarkConfig{}
    );

    // ========================================
    // Configuration Management
    // ========================================

    void setConfig(
        const BenchmarkConfig& benchmarkConfig
    );

    const BenchmarkConfig& getConfig() const;

    // ========================================
    // Benchmark Execution
    // ========================================

    BenchmarkSummary run() const;

    // ========================================
    // Statistical Analysis
    // ========================================

    BenchmarkStatistics calculateStatistics(
        const std::vector<double>& values
    ) const;

    BenchmarkSummary analyzeResults(
        const std::vector<BenchmarkResult>& results
    ) const;

    // ========================================
    // Console Reporting
    // ========================================

    void printConfiguration() const;

    void printSummary(
        const BenchmarkSummary& summary
    ) const;

    // ========================================
    // File Export
    // ========================================

    std::filesystem::path exportCSV(
        const BenchmarkSummary& summary
    ) const;

    std::filesystem::path exportSummary(
        const BenchmarkSummary& summary
    ) const;
};