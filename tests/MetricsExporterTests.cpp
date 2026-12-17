#include "MetricsExporter.h"
#include "FrameMetrics.h"
#include "PerformanceMetrics.h"
#include "PerformanceMonitor.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <chrono>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace fs = std::filesystem;

int passedTests = 0;
int failedTests = 0;

// ========================================
// Test Helper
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

// ========================================
// Temporary Test Directory
// ========================================

class TestDirectory
{
public:

    fs::path path;

    TestDirectory()
    {
        const auto timestamp =
            chrono::steady_clock::now()
                .time_since_epoch()
                .count();

        path = fs::temp_directory_path() /
            (
                "VisionDriveTests_" +
                to_string(timestamp)
            );

        if (!fs::create_directory(path))
        {
            throw runtime_error(
                "Could not create test directory."
            );
        }
    }

    ~TestDirectory()
    {
        error_code error;

        fs::remove_all(path, error);

        if (error)
        {
            cerr << "Cleanup warning: "
                 << error.message()
                 << endl;
        }
    }

    TestDirectory(const TestDirectory&) = delete;

    TestDirectory& operator=(
        const TestDirectory&
    ) = delete;
};

// ========================================
// Synthetic Frame Metrics
// ========================================

FrameMetrics createFrame(int index)
{
    FrameMetrics frame{};

    frame.frameIndex = index;
    frame.timestampSeconds = index / 25.0;

    frame.decodeTimeMs = 1.0;
    frame.resizeTimeMs = 2.0;
    frame.grayscaleTimeMs = 0.5;
    frame.gaussianBlurTimeMs = 0.5;
    frame.cannyTimeMs = 2.0;
    frame.roiTimeMs = 0.5;
    frame.houghTimeMs = 4.0;
    frame.classificationTimeMs = 0.1;
    frame.laneCalculationTimeMs = 0.2;
    frame.smoothingTimeMs = 0.1;
    frame.analysisTimeMs = 0.1;
    frame.visualizationTimeMs = 5.0;

    frame.totalFrameTimeMs = 20.0;

    frame.detectedLines = 20;
    frame.leftLines = 9;
    frame.rightLines = 11;

    frame.detectionValid = true;

    frame.rawOffsetPixels = -30.0;
    frame.smoothedOffsetPixels = -25.0;
    frame.laneWidthPixels = 650.0;

    frame.smoothingEnabled = true;
    frame.smoothingAlpha = 0.35;

    return frame;
}

// ========================================
// File Reading
// ========================================

vector<string> readLines(const fs::path& path)
{
    ifstream file(path);

    if (!file.is_open())
    {
        throw runtime_error(
            "Could not read test file."
        );
    }

    vector<string> lines;
    string line;

    while (getline(file, line))
    {
        lines.push_back(line);
    }

    return lines;
}

string readFile(const fs::path& path)
{
    ifstream file(path);

    if (!file.is_open())
    {
        throw runtime_error(
            "Could not read test file."
        );
    }

    ostringstream stream;

    stream << file.rdbuf();

    return stream.str();
}

// ========================================
// CSV Parsing Helper
// ========================================

vector<string> splitRow(
    const string& line,
    char delimiter = ','
)
{
    vector<string> values;

    stringstream stream(line);

    string value;

    while (getline(stream, value, delimiter))
    {
        values.push_back(value);
    }

    return values;
}

// ========================================
// Exception Testing
// ========================================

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
// Main Test Suite
// ========================================

int main()
{
    cout << "========================================" << endl;
    cout << "    VisionDrive MetricsExporter Tests   " << endl;
    cout << "========================================" << endl;

    try
    {
        TestDirectory testDirectory;

        const fs::path metricsPath =
            testDirectory.path / "metrics";

        const fs::path reportsPath =
            testDirectory.path / "reports";

        MetricsExporter exporter(
            metricsPath,
            reportsPath
        );

        vector<FrameMetrics> frames;

        for (int i = 0; i < 10; i++)
        {
            frames.push_back(createFrame(i));
        }

        // Test 1
        {
            check(
                exporter.getPrecision() == 6,
                "Default decimal precision"
            );
        }

        // Test 2
        {
            check(
                exporter.getDelimiter() == ',',
                "Default CSV delimiter"
            );
        }

        // Test 3
        {
            check(
                exporter.getMetricsDirectory() ==
                    metricsPath &&
                exporter.getReportsDirectory() ==
                    reportsPath,
                "Custom output directories"
            );
        }

        // Test 4
        {
            exporter.setPrecision(3);

            check(
                exporter.getPrecision() == 3,
                "Custom decimal precision"
            );

            exporter.setPrecision(6);
        }

        // Test 5
        {
            check(
                rejectsInvalidArgument([&]()
                {
                    exporter.setPrecision(-1);
                }) &&
                rejectsInvalidArgument([&]()
                {
                    exporter.setPrecision(16);
                }),
                "Invalid precision rejection"
            );
        }

        // Test 6
        {
            exporter.setDelimiter(';');

            bool semicolon =
                exporter.getDelimiter() == ';';

            exporter.setDelimiter('\t');

            bool tab =
                exporter.getDelimiter() == '\t';

            check(
                semicolon && tab,
                "Custom delimiter configuration"
            );

            exporter.setDelimiter(',');
        }

        // Test 7
        {
            check(
                rejectsInvalidArgument([&]()
                {
                    exporter.setDelimiter('|');
                }),
                "Invalid delimiter rejection"
            );
        }

        // Test 8
        {
            check(
                rejectsInvalidArgument([&]()
                {
                    exporter.setMetricsDirectory("");
                }) &&
                rejectsInvalidArgument([&]()
                {
                    exporter.setReportsDirectory("");
                }),
                "Empty directory rejection"
            );
        }

        // Test 9
        {
            vector<FrameMetrics> emptyFrames;

            check(
                rejectsInvalidArgument([&]()
                {
                    exporter.exportCSV(
                        emptyFrames,
                        25.0
                    );
                }),
                "Empty frame collection rejection"
            );
        }

        // Test 10
        {
            PerformanceMetrics emptyMetrics{};

            check(
                rejectsInvalidArgument([&]()
                {
                    exporter.exportSummary(
                        emptyMetrics
                    );
                }),
                "Empty performance report rejection"
            );
        }

        // Generate CSV

        const fs::path csvPath =
            exporter.exportCSV(frames, 25.0);

        // Test 11
        {
            check(
                fs::exists(metricsPath) &&
                fs::is_directory(metricsPath),
                "Automatic metrics directory creation"
            );
        }

        // Test 12
        {
            check(
                fs::exists(csvPath) &&
                fs::is_regular_file(csvPath) &&
                csvPath.extension() == ".csv" &&
                fs::file_size(csvPath) > 0,
                "CSV file creation"
            );
        }

        const vector<string> lines =
            readLines(csvPath);

        // Test 13
        {
            check(
                lines.size() == frames.size() + 1,
                "CSV row count verification"
            );
        }

        const vector<string> header =
            splitRow(lines.at(0));

        const vector<string> firstRow =
            splitRow(lines.at(1));

        // Test 14
        {
            check(
                header.size() == 31 &&
                firstRow.size() == 31,
                "CSV column count verification"
            );
        }

                // Test 15
        {
            check(
                header.at(0) == "frame_index" &&
                header.at(1) == "timestamp_seconds" &&
                header.at(2) == "source_fps" &&
                header.at(11) == "canny_ms" &&
                header.at(13) == "hough_ms" &&
                header.at(30) == "over_budget",
                "CSV header integrity"
            );
        }

        // Test 16
        {
            check(
                firstRow.at(0) == "0" &&
                firstRow.at(1) == "0.000000" &&
                firstRow.at(2) == "25.000000",
                "Frame information integrity"
            );
        }

        // Test 17
        {
            check(
                firstRow.at(3) == "10.000000" &&
                firstRow.at(4) == "100.000000" &&
                firstRow.at(5) == "20.000000" &&
                firstRow.at(6) == "50.000000",
                "Performance calculation integrity"
            );
        }

        // Test 18
        {
            check(
                firstRow.at(19) == "20" &&
                firstRow.at(20) == "9" &&
                firstRow.at(21) == "11" &&
                firstRow.at(22) == "1",
                "Detection statistics integrity"
            );
        }

        // Test 19
        {
            check(
                firstRow.at(23) == "-30.000000" &&
                firstRow.at(24) == "-25.000000" &&
                firstRow.at(25) == "650.000000",
                "Lane geometry integrity"
            );
        }

        // Test 20
        {
            check(
                firstRow.at(26) == "1" &&
                firstRow.at(27) == "0.350000",
                "Smoothing configuration integrity"
            );
        }

        // Test 21
        {
            check(
                firstRow.at(28) == "40.000000" &&
                firstRow.at(29) == "50.000000" &&
                firstRow.at(30) == "0",
                "Frame budget calculation"
            );
        }

        // Test 22
        {
            FrameMetrics frame = createFrame(0);

            frame.totalFrameTimeMs = 50.0;

            const fs::path path =
                exporter.exportCSV(
                    vector<FrameMetrics>{frame},
                    25.0
                );

            const auto rows = readLines(path);

            const auto values =
                splitRow(rows.at(1));

            check(
                values.at(29) == "125.000000" &&
                values.at(30) == "1",
                "Over-budget frame detection"
            );
        }

        // Test 23
        {
            FrameMetrics frame = createFrame(0);

            frame.detectionValid = false;

            const fs::path path =
                exporter.exportCSV(
                    vector<FrameMetrics>{frame},
                    25.0
                );

            const auto rows = readLines(path);

            const auto values =
                splitRow(rows.at(1));

            check(
                values.at(22) == "0" &&
                values.at(23) == "N/A" &&
                values.at(24) == "N/A" &&
                values.at(25) == "N/A",
                "Invalid lane measurement handling"
            );
        }

        // Test 24
        {
            const fs::path path =
                exporter.exportCSV(
                    frames,
                    0.0
                );

            const auto rows = readLines(path);

            const auto values =
                splitRow(rows.at(1));

            check(
                values.at(2) == "N/A" &&
                values.at(28) == "N/A" &&
                values.at(29) == "N/A" &&
                values.at(30) == "N/A",
                "Zero source FPS handling"
            );
        }

                // Test 25
        {
            FrameMetrics frame = createFrame(0);

            frame.cannyTimeMs =
                numeric_limits<double>::quiet_NaN();

            frame.houghTimeMs =
                numeric_limits<double>::infinity();

            const fs::path path =
                exporter.exportCSV(
                    vector<FrameMetrics>{frame},
                    25.0
                );

            const auto rows = readLines(path);

            const auto values =
                splitRow(rows.at(1));

            check(
                values.at(11) == "N/A" &&
                values.at(13) == "N/A",
                "Non-finite value handling"
            );
        }

        // Test 26
        {
            const string originalContent =
                readFile(csvPath);

            const fs::path secondPath =
                exporter.exportCSV(frames, 25.0);

            check(
                csvPath != secondPath &&
                fs::exists(csvPath) &&
                fs::exists(secondPath) &&
                readFile(csvPath) == originalContent,
                "Unique filename and overwrite protection"
            );
        }

        // Test 27
        {
            exporter.setPrecision(3);
            exporter.setDelimiter(';');

            const fs::path path =
                exporter.exportCSV(frames, 25.0);

            const auto rows = readLines(path);

            const auto values =
                splitRow(rows.at(1), ';');

            check(
                values.size() == 31 &&
                values.at(2) == "25.000" &&
                values.at(27) == "0.350",
                "Custom CSV formatting"
            );

            exporter.setPrecision(6);
            exporter.setDelimiter(',');
        }

        // Performance monitor integration

        PerformanceMonitor monitor(25.0);

        for (const FrameMetrics& frame : frames)
        {
            monitor.addFrame(frame);
        }

        // Test 28
        {
            const fs::path path =
                exporter.exportCSV(monitor);

            const auto rows = readLines(path);

            check(
                fs::exists(path) &&
                rows.size() == 11 &&
                rows == lines,
                "PerformanceMonitor CSV integration"
            );
        }

        // Test 29
        {
            const fs::path reportPath =
                exporter.exportSummary(monitor);

            check(
                fs::exists(reportsPath) &&
                fs::exists(reportPath) &&
                reportPath.extension() == ".txt" &&
                fs::file_size(reportPath) > 0,
                "Summary report creation"
            );
        }

        // Test 30
        {
            const PerformanceMetrics metrics =
                monitor.calculateMetrics();

            const fs::path reportPath =
                exporter.exportSummary(metrics);

            const string content =
                readFile(reportPath);

            check(
                content.find(
                    "VISIONDRIVE PERFORMANCE REPORT"
                ) != string::npos &&

                content.find(
                    "Total Frames          : 10"
                ) != string::npos &&

                content.find(
                    "100.000000"
                ) != string::npos &&

                content.find(
                    "LATENCY"
                ) != string::npos &&

                content.find(
                    "PROFILING"
                ) != string::npos &&

                content.find(
                    "STABILITY"
                ) != string::npos &&

                content.find(
                    "FRAME BUDGET"
                ) != string::npos,

                "Summary report content verification"
            );
        }

        // Test 31
        {
            const fs::path blockedPath =
                testDirectory.path / "blocked";

            ofstream file(blockedPath);

            file << "This is a file.";
            file.close();

            if (file.fail())
            {
                throw runtime_error(
                    "Could not create blocking file."
                );
            }

            MetricsExporter invalidExporter(
                blockedPath,
                reportsPath
            );

            bool rejected = false;

            try
            {
                invalidExporter.exportCSV(
                    frames,
                    25.0
                );
            }
            catch (const runtime_error&)
            {
                rejected = true;
            }

            check(
                rejected &&
                readFile(blockedPath) ==
                    "This is a file.",
                "Invalid output path handling"
            );
        }

        // Test 32
        {
            bool consistent = true;

            for (size_t i = 1; i < lines.size(); i++)
            {
                const auto values =
                    splitRow(lines.at(i));

                if (values.size() != 31 ||
                    values.at(0) != to_string(i - 1))
                {
                    consistent = false;
                    break;
                }
            }

            check(
                consistent && lines.size() == 11,
                "Complete CSV dataset consistency"
            );
        }
    }

    catch (const exception& error)
    {
        cerr << "[ERROR] "
             << error.what()
             << endl;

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