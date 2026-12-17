#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include <cstddef>

#include "FrameMetrics.h"
#include "PerformanceMetrics.h"
#include "PerformanceMonitor.h"

class MetricsExporter
{
private:

    // ========================================
    // Output Directories
    // ========================================

    std::filesystem::path metricsDirectory;

    std::filesystem::path reportsDirectory;

    // ========================================
    // Export Configuration
    // ========================================

    int precision = 6;

    char delimiter = ',';

    // ========================================
    // File Management
    // ========================================

    void ensureDirectoryExists(
        const std::filesystem::path& directory
    ) const;

    std::string generateTimestamp() const;

    std::filesystem::path generateUniqueFilePath(
        const std::filesystem::path& directory,
        const std::string& prefix,
        const std::string& extension
    ) const;

    // ========================================
    // Data Formatting
    // ========================================

    std::string formatDouble(
        double value
    ) const;

    std::string escapeCSV(
        const std::string& value
    ) const;

    // ========================================
    // CSV Generation
    // ========================================

    std::string generateCSVHeader() const;

    std::string generateCSVRow(
        const FrameMetrics& frame,
        double sourceFPS
    ) const;

    // ========================================
    // Summary Report Generation
    // ========================================

    std::string generateSummaryReport(
        const PerformanceMetrics& metrics
    ) const;

public:

    // ========================================
    // Constructor
    // ========================================

    explicit MetricsExporter(
        std::filesystem::path metricsPath =
            "outputs/metrics",

        std::filesystem::path reportsPath =
            "outputs/reports"
    );

    // ========================================
    // CSV Export
    // ========================================

    std::filesystem::path exportCSV(
        const PerformanceMonitor& monitor
    ) const;

    std::filesystem::path exportCSV(
        const std::vector<FrameMetrics>& frames,
        double sourceFPS
    ) const;

    // ========================================
    // Performance Report Export
    // ========================================

    std::filesystem::path exportSummary(
        const PerformanceMonitor& monitor
    ) const;

    std::filesystem::path exportSummary(
        const PerformanceMetrics& metrics
    ) const;

    // ========================================
    // Export Configuration
    // ========================================

    void setPrecision(int value);

    int getPrecision() const;

    void setDelimiter(char value);

    char getDelimiter() const;

    // ========================================
    // Directory Configuration
    // ========================================

    void setMetricsDirectory(
        const std::filesystem::path& directory
    );

    void setReportsDirectory(
        const std::filesystem::path& directory
    );

    const std::filesystem::path&
    getMetricsDirectory() const;

    const std::filesystem::path&
    getReportsDirectory() const;
};