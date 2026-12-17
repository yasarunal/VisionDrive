#include "MetricsExporter.h"

#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <utility>

using namespace std;

namespace fs = std::filesystem;

// ========================================
// Constructor
// ========================================

MetricsExporter::MetricsExporter(
    fs::path metricsPath,
    fs::path reportsPath
)
{
    setMetricsDirectory(metricsPath);
    setReportsDirectory(reportsPath);
}

// ========================================
// Directory Management
// ========================================

void MetricsExporter::ensureDirectoryExists(
    const fs::path& directory
) const
{
    if (directory.empty())
    {
        throw invalid_argument(
            "Output directory cannot be empty."
        );
    }

    fs::create_directories(directory);

    if (!fs::is_directory(directory))
    {
        throw runtime_error(
            "Invalid output directory: " +
            directory.string()
        );
    }
}

// ========================================
// Timestamp Generation
// ========================================

string MetricsExporter::generateTimestamp() const
{
    const auto now =
        chrono::system_clock::now();

    const time_t currentTime =
        chrono::system_clock::to_time_t(now);

    tm localTime{};

#ifdef _WIN32

    if (localtime_s(&localTime, &currentTime) != 0)
    {
        throw runtime_error(
            "Failed to generate local timestamp."
        );
    }

#else

    if (localtime_r(&currentTime, &localTime) == nullptr)
    {
        throw runtime_error(
            "Failed to generate local timestamp."
        );
    }

#endif

    ostringstream stream;

    stream << put_time(
        &localTime,
        "%Y%m%d_%H%M%S"
    );

    return stream.str();
}

// ========================================
// Unique File Path Generation
// ========================================

fs::path MetricsExporter::generateUniqueFilePath(
    const fs::path& directory,
    const string& prefix,
    const string& extension
) const
{
    const string baseName =
        prefix + "_" + generateTimestamp();

    fs::path filePath =
        directory / (baseName + extension);

    size_t counter = 1;

    while (fs::exists(filePath))
    {
        filePath =
            directory /
            (
                baseName +
                "_" +
                to_string(counter) +
                extension
            );

        counter++;
    }

    return filePath;
}

// ========================================
// Floating Point Formatting
// ========================================

string MetricsExporter::formatDouble(
    double value
) const
{
    if (!isfinite(value))
    {
        return "N/A";
    }

    ostringstream stream;

    stream.imbue(locale::classic());

    stream << fixed
           << setprecision(precision)
           << value;

    return stream.str();
}

// ========================================
// CSV Character Escaping
// ========================================

string MetricsExporter::escapeCSV(
    const string& value
) const
{
    const bool requiresQuotes =
        value.find(delimiter) != string::npos ||
        value.find('"') != string::npos ||
        value.find('\n') != string::npos ||
        value.find('\r') != string::npos;

    if (!requiresQuotes)
    {
        return value;
    }

    string escaped = "\"";

    for (char character : value)
    {
        if (character == '"')
        {
            escaped += "\"\"";
        }
        else
        {
            escaped += character;
        }
    }

    escaped += '"';

    return escaped;
}

// ========================================
// CSV Header Generation
// ========================================

string MetricsExporter::generateCSVHeader() const
{
    const vector<string> columns =
    {
        "frame_index",
        "timestamp_seconds",
        "source_fps",

        "processing_time_ms",
        "processing_fps",
        "frame_time_ms",
        "frame_throughput_fps",

        "decode_ms",
        "resize_ms",
        "grayscale_ms",
        "gaussian_blur_ms",
        "canny_ms",
        "roi_ms",
        "hough_ms",
        "classification_ms",
        "lane_calculation_ms",
        "smoothing_ms",
        "analysis_ms",
        "visualization_ms",

        "detected_lines",
        "left_lines",
        "right_lines",
        "detection_valid",

        "raw_offset_px",
        "smoothed_offset_px",
        "lane_width_px",

        "smoothing_enabled",
        "smoothing_alpha",

        "frame_budget_ms",
        "budget_usage_percent",
        "over_budget"
    };

    ostringstream stream;

    for (size_t i = 0; i < columns.size(); i++)
    {
        if (i > 0)
        {
            stream << delimiter;
        }

        stream << escapeCSV(columns[i]);
    }

    return stream.str();
}

// ========================================
// CSV Row Generation
// ========================================

string MetricsExporter::generateCSVRow(
    const FrameMetrics& frame,
    double sourceFPS
) const
{
    const bool validSourceFPS =
        isfinite(sourceFPS) &&
        sourceFPS > 0.0;

    const double frameBudgetMs =
        validSourceFPS
            ? 1000.0 / sourceFPS
            : 0.0;

    const bool validBudget =
        validSourceFPS &&
        isfinite(frameBudgetMs) &&
        frameBudgetMs > 0.0;

    const bool validFrameTime =
        isfinite(frame.totalFrameTimeMs) &&
        frame.totalFrameTimeMs > 0.0;

    const bool budgetAvailable =
        validBudget && validFrameTime;

    const double budgetUsage =
        budgetAvailable
            ? (frame.totalFrameTimeMs /
               frameBudgetMs) * 100.0
            : 0.0;

    const bool overBudget =
        budgetAvailable &&
        frame.totalFrameTimeMs > frameBudgetMs;

    ostringstream stream;

    stream.imbue(locale::classic());

    // Frame information

    stream << frame.frameIndex
           << delimiter;

    stream << formatDouble(frame.timestampSeconds)
           << delimiter;

    stream << (
        validSourceFPS
            ? formatDouble(sourceFPS)
            : "N/A"
    ) << delimiter;

    // Performance information

    stream << formatDouble(
        frame.getProcessingTimeMs()
    ) << delimiter;

    stream << formatDouble(
        frame.getProcessingFPS()
    ) << delimiter;

    stream << formatDouble(
        frame.totalFrameTimeMs
    ) << delimiter;

    stream << formatDouble(
        frame.getFrameFPS()
    ) << delimiter;

    // Algorithm profiling

    stream << formatDouble(frame.decodeTimeMs)
           << delimiter;

    stream << formatDouble(frame.resizeTimeMs)
           << delimiter;

    stream << formatDouble(frame.grayscaleTimeMs)
           << delimiter;

    stream << formatDouble(frame.gaussianBlurTimeMs)
           << delimiter;

    stream << formatDouble(frame.cannyTimeMs)
           << delimiter;

    stream << formatDouble(frame.roiTimeMs)
           << delimiter;

    stream << formatDouble(frame.houghTimeMs)
           << delimiter;

    stream << formatDouble(frame.classificationTimeMs)
           << delimiter;

    stream << formatDouble(frame.laneCalculationTimeMs)
           << delimiter;

    stream << formatDouble(frame.smoothingTimeMs)
           << delimiter;

    stream << formatDouble(frame.analysisTimeMs)
           << delimiter;

    stream << formatDouble(frame.visualizationTimeMs)
           << delimiter;

    // Detection statistics

    stream << frame.detectedLines
           << delimiter;

    stream << frame.leftLines
           << delimiter;

    stream << frame.rightLines
           << delimiter;

    stream << (frame.detectionValid ? 1 : 0)
           << delimiter;

    // Geometric measurements

    stream << (
        frame.detectionValid
            ? formatDouble(frame.rawOffsetPixels)
            : "N/A"
    ) << delimiter;

    stream << (
        frame.detectionValid
            ? formatDouble(frame.smoothedOffsetPixels)
            : "N/A"
    ) << delimiter;

    stream << (
        frame.detectionValid
            ? formatDouble(frame.laneWidthPixels)
            : "N/A"
    ) << delimiter;

    // Smoothing configuration

    stream << (frame.smoothingEnabled ? 1 : 0)
           << delimiter;

    stream << formatDouble(frame.smoothingAlpha)
           << delimiter;

    // Frame budget

    stream << (
        validBudget
            ? formatDouble(frameBudgetMs)
            : "N/A"
    ) << delimiter;

    stream << (
        budgetAvailable
            ? formatDouble(budgetUsage)
            : "N/A"
    ) << delimiter;

    if (budgetAvailable)
    {
        stream << (overBudget ? 1 : 0);
    }
    else
    {
        stream << "N/A";
    }

    return stream.str();
}

// ========================================
// Summary Report Generation
// ========================================

string MetricsExporter::generateSummaryReport(
    const PerformanceMetrics& metrics
) const
{
    ostringstream stream;

    stream.imbue(locale::classic());

    stream << "============================================\n";
    stream << "       VISIONDRIVE PERFORMANCE REPORT       \n";
    stream << "============================================\n";

    stream << "Generated             : "
           << generateTimestamp() << "\n";

    stream << "Total Frames          : "
           << metrics.totalFrames << "\n";

    stream << "Valid Frames          : "
           << metrics.validFrames << "\n";

    stream << "Invalid Frames        : "
           << metrics.invalidFrames << "\n";

    stream << "Detection Rate        : "
           << formatDouble(metrics.detectionRate)
           << " %\n";

    // FPS

    stream << "\n---------------- FPS -----------------------\n";

    stream << "Source FPS            : "
           << formatDouble(metrics.sourceFPS)
           << "\n";

    stream << "Processing FPS        : "
           << formatDouble(metrics.averageProcessingFPS)
           << "\n";

    stream << "Frame Throughput FPS  : "
           << formatDouble(metrics.averageFPS)
           << "\n";

    stream << "Minimum Throughput    : "
           << formatDouble(metrics.minimumFPS)
           << "\n";

    stream << "Maximum Throughput    : "
           << formatDouble(metrics.maximumFPS)
           << "\n";

    // Latency

    stream << "\n-------------- LATENCY ---------------------\n";

    stream << "Average               : "
           << formatDouble(metrics.averageProcessingTimeMs)
           << " ms\n";

    stream << "Minimum               : "
           << formatDouble(metrics.minimumProcessingTimeMs)
           << " ms\n";

    stream << "Maximum               : "
           << formatDouble(metrics.maximumProcessingTimeMs)
           << " ms\n";

    stream << "Median                : "
           << formatDouble(metrics.medianProcessingTimeMs)
           << " ms\n";

    stream << "Standard Deviation    : "
           << formatDouble(metrics.processingStdDevMs)
           << " ms\n";

    stream << "P95                   : "
           << formatDouble(metrics.p95ProcessingTimeMs)
           << " ms\n";

    stream << "P99                   : "
           << formatDouble(metrics.p99ProcessingTimeMs)
           << " ms\n";

    // Profiling

    stream << "\n------------- PROFILING --------------------\n";

    stream << "Video Decode          : "
           << formatDouble(metrics.averageDecodeTimeMs)
           << " ms\n";

    stream << "Resize                : "
           << formatDouble(metrics.averageResizeTimeMs)
           << " ms\n";

    stream << "Grayscale             : "
           << formatDouble(metrics.averageGrayscaleTimeMs)
           << " ms\n";

    stream << "Gaussian Blur         : "
           << formatDouble(metrics.averageGaussianBlurTimeMs)
           << " ms\n";

    stream << "Canny                 : "
           << formatDouble(metrics.averageCannyTimeMs)
           << " ms\n";

    stream << "ROI                   : "
           << formatDouble(metrics.averageROITimeMs)
           << " ms\n";

    stream << "Hough Transform       : "
           << formatDouble(metrics.averageHoughTimeMs)
           << " ms\n";

    stream << "Classification        : "
           << formatDouble(metrics.averageClassificationTimeMs)
           << " ms\n";

    stream << "Lane Calculation      : "
           << formatDouble(metrics.averageLaneCalculationTimeMs)
           << " ms\n";

    stream << "EMA Smoothing         : "
           << formatDouble(metrics.averageSmoothingTimeMs)
           << " ms\n";

    stream << "Lane Analysis         : "
           << formatDouble(metrics.averageAnalysisTimeMs)
           << " ms\n";

    stream << "Visualization         : "
           << formatDouble(metrics.averageVisualizationTimeMs)
           << " ms\n";

    // Detection

    stream << "\n------------- DETECTION --------------------\n";

    stream << "Average Lines         : "
           << formatDouble(metrics.averageDetectedLines)
           << "\n";

    stream << "Average Left Lines    : "
           << formatDouble(metrics.averageLeftLines)
           << "\n";

    stream << "Average Right Lines   : "
           << formatDouble(metrics.averageRightLines)
           << "\n";

    // Stability

    stream << "\n------------- STABILITY --------------------\n";

    stream << "Valid Frame Pairs     : "
           << metrics.validFramePairs
           << "\n";

    stream << "Average Raw Offset    : "
           << formatDouble(metrics.averageRawOffsetPixels)
           << " px\n";

    stream << "Average Smooth Offset : "
           << formatDouble(metrics.averageSmoothedOffsetPixels)
           << " px\n";

    stream << "Raw Variation         : "
           << formatDouble(metrics.averageRawVariationPixels)
           << " px\n";

    stream << "Smoothed Variation    : "
           << formatDouble(
               metrics.averageSmoothedVariationPixels
           )
           << " px\n";

    stream << "Smoothing Reduction   : "
           << formatDouble(metrics.smoothingReductionPercent)
           << " %\n";

    // Frame budget

    stream << "\n------------- FRAME BUDGET -----------------\n";

    stream << "Frame Budget          : "
           << formatDouble(metrics.frameBudgetMs)
           << " ms\n";

    stream << "Average Frame Time    : "
           << formatDouble(metrics.averageFrameTimeMs)
           << " ms\n";

    stream << "Over Budget Frames    : "
           << metrics.overBudgetFrames
           << "\n";

    stream << "Over Budget Rate      : "
           << formatDouble(metrics.overBudgetPercentage)
           << " %\n";

    stream << "Total Processing Time : "
           << formatDouble(metrics.totalProcessingTimeMs)
           << " ms\n";

    stream << "Total Frame Work Time : "
           << formatDouble(metrics.totalActiveTimeSeconds)
           << " s\n";

    stream << "============================================\n";

    return stream.str();
}

// ========================================
// CSV Export - Performance Monitor
// ========================================

fs::path MetricsExporter::exportCSV(
    const PerformanceMonitor& monitor
) const
{
    return exportCSV(
        monitor.getFrameHistory(),
        monitor.getSourceFPS()
    );
}

// ========================================
// CSV Export - Frame Collection
// ========================================

fs::path MetricsExporter::exportCSV(
    const vector<FrameMetrics>& frames,
    double sourceFPS
) const
{
    if (frames.empty())
    {
        throw invalid_argument(
            "Cannot export empty frame collection."
        );
    }

    ensureDirectoryExists(metricsDirectory);

    const fs::path filePath =
        generateUniqueFilePath(
            metricsDirectory,
            "metrics",
            ".csv"
        );

    ofstream file(filePath);

    if (!file.is_open())
    {
        throw runtime_error(
            "Could not create CSV file: " +
            filePath.string()
        );
    }

    file << generateCSVHeader() << '\n';

    for (const FrameMetrics& frame : frames)
    {
        file << generateCSVRow(
            frame,
            sourceFPS
        ) << '\n';
    }

    file.close();

    if (file.fail())
    {
        throw runtime_error(
            "Failed to write CSV file: " +
            filePath.string()
        );
    }

    return filePath;
}

// ========================================
// Summary Export - Performance Monitor
// ========================================

fs::path MetricsExporter::exportSummary(
    const PerformanceMonitor& monitor
) const
{
    return exportSummary(
        monitor.calculateMetrics()
    );
}

// ========================================
// Summary Export - Performance Metrics
// ========================================

fs::path MetricsExporter::exportSummary(
    const PerformanceMetrics& metrics
) const
{
    if (!metrics.hasData())
    {
        throw invalid_argument(
            "Cannot export empty performance report."
        );
    }

    ensureDirectoryExists(reportsDirectory);

    const fs::path filePath =
        generateUniqueFilePath(
            reportsDirectory,
            "report",
            ".txt"
        );

    ofstream file(filePath);

    if (!file.is_open())
    {
        throw runtime_error(
            "Could not create report file: " +
            filePath.string()
        );
    }

    file << generateSummaryReport(metrics);

    file.close();

    if (file.fail())
    {
        throw runtime_error(
            "Failed to write report file: " +
            filePath.string()
        );
    }

    return filePath;
}

// ========================================
// Precision Configuration
// ========================================

void MetricsExporter::setPrecision(int value)
{
    if (value < 0 || value > 15)
    {
        throw invalid_argument(
            "Precision must be between 0 and 15."
        );
    }

    precision = value;
}

int MetricsExporter::getPrecision() const
{
    return precision;
}

// ========================================
// Delimiter Configuration
// ========================================

void MetricsExporter::setDelimiter(char value)
{
    if (value != ',' &&
        value != ';' &&
        value != '\t')
    {
        throw invalid_argument(
            "Unsupported CSV delimiter."
        );
    }

    delimiter = value;
}

char MetricsExporter::getDelimiter() const
{
    return delimiter;
}

// ========================================
// Metrics Directory Configuration
// ========================================

void MetricsExporter::setMetricsDirectory(
    const fs::path& directory
)
{
    if (directory.empty())
    {
        throw invalid_argument(
            "Metrics directory cannot be empty."
        );
    }

    metricsDirectory = directory;
}

const fs::path&
MetricsExporter::getMetricsDirectory() const
{
    return metricsDirectory;
}

// ========================================
// Reports Directory Configuration
// ========================================

void MetricsExporter::setReportsDirectory(
    const fs::path& directory
)
{
    if (directory.empty())
    {
        throw invalid_argument(
            "Reports directory cannot be empty."
        );
    }

    reportsDirectory = directory;
}

const fs::path&
MetricsExporter::getReportsDirectory() const
{
    return reportsDirectory;
}