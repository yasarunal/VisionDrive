#include <iostream>
#include <iomanip>
#include <string>
#include <filesystem>
#include <stdexcept>
#include <exception>
#include <limits>

#include <opencv2/core.hpp>

#include "VideoExporter.h"
#include "VideoExportConfig.h"
#include "VideoExportResult.h"

using namespace std;

namespace fs = std::filesystem;

// ========================================
// Application Banner
// ========================================

void printBanner()
{
    cout << endl;
    cout << "============================================" << endl;
    cout << "         VISIONDRIVE VIDEO EXPORTER         " << endl;
    cout << "                    v0.3.1                  " << endl;
    cout << "============================================" << endl;

    cout << "OpenCV Version : "
         << CV_VERSION << endl;

    cout << endl;
}

// ========================================
// Command Line Help
// ========================================

void printHelp()
{
    cout << "Usage: VisionExport.exe [options]" << endl;

    cout << endl;

    cout << "Available options:" << endl;
    cout << endl;

    cout << "  --help              Display help" << endl;
    cout << "  --input PATH        Input video path" << endl;
    cout << "  --output PATH       Output directory" << endl;
    cout << "  --mode MODE         Export mode" << endl;
    cout << "  --width VALUE       Output width" << endl;
    cout << "  --height VALUE      Output height" << endl;
    cout << "  --alpha VALUE       EMA smoothing alpha" << endl;
    cout << "  --frames VALUE      Maximum frame count" << endl;
    cout << "  --codec VALUE       FourCC video codec" << endl;
    cout << "  --no-ema            Disable EMA smoothing" << endl;
    cout << "  --no-title          Disable title" << endl;
    cout << "  --no-counter        Disable frame counter" << endl;
    cout << "  --no-timestamp      Disable timestamp" << endl;

    cout << endl;

    cout << "Export modes:" << endl;
    cout << endl;

    cout << "  lane       Lane detection only" << endl;
    cout << "  analysis   Lane geometry analysis" << endl;
    cout << "  full       Full telemetry" << endl;
    cout << "  compare    Side-by-side comparison" << endl;

    cout << endl;
}

// ========================================
// Integer Argument Parser
// ========================================

int parseInteger(const string& value)
{
    size_t position = 0;

    int result = stoi(value, &position);

    if (position != value.size())
    {
        throw invalid_argument(
            "Invalid integer argument: " + value
        );
    }

    return result;
}

// ========================================
// Double Argument Parser
// ========================================

double parseDouble(const string& value)
{
    size_t position = 0;

    double result = stod(value, &position);

    if (position != value.size())
    {
        throw invalid_argument(
            "Invalid numeric argument: " + value
        );
    }

    return result;
}

// ========================================
// Export Mode Parser
// ========================================

VideoExportMode parseMode(const string& mode)
{
    if (mode == "lane")
    {
        return VideoExportMode::LANE_ONLY;
    }

    if (mode == "analysis")
    {
        return VideoExportMode::LANE_ANALYSIS;
    }

    if (mode == "full")
    {
        return VideoExportMode::FULL_TELEMETRY;
    }

    if (mode == "compare")
    {
        return VideoExportMode::SIDE_BY_SIDE;
    }

    throw invalid_argument(
        "Unknown export mode: " + mode
    );
}

// ========================================
// Command Line Configuration
// ========================================

VideoExportConfig parseArguments(
    int argc,
    char* argv[]
)
{
    VideoExportConfig config;

    bool customWidth = false;
    bool customHeight = false;

    for (int i = 1; i < argc; i++)
    {
        const string argument = argv[i];

        auto nextValue = [&]() -> string
        {
            if (i + 1 >= argc)
            {
                throw invalid_argument(
                    "Missing value for: " + argument
                );
            }

            return argv[++i];
        };

        if (argument == "--input")
        {
            config.inputPath = nextValue();
        }

        else if (argument == "--output")
        {
            config.outputDirectory = nextValue();
        }

        else if (argument == "--mode")
        {
            config.mode = parseMode(nextValue());
        }

        else if (argument == "--width")
        {
            config.outputWidth =
                parseInteger(nextValue());

            customWidth = true;
        }

        else if (argument == "--height")
        {
            config.outputHeight =
                parseInteger(nextValue());

            customHeight = true;
        }

        else if (argument == "--alpha")
        {
            config.smoothingAlpha =
                parseDouble(nextValue());
        }

        else if (argument == "--frames")
        {
            config.maxFrames =
                parseInteger(nextValue());
        }

        else if (argument == "--codec")
        {
            config.codec = nextValue();
        }

        else if (argument == "--no-ema")
        {
            config.smoothingEnabled = false;
        }

        else if (argument == "--no-title")
        {
            config.showTitle = false;
        }

        else if (argument == "--no-counter")
        {
            config.showFrameCounter = false;
        }

        else if (argument == "--no-timestamp")
        {
            config.showTimestamp = false;
        }

        else
        {
            throw invalid_argument(
                "Unknown argument: " + argument
            );
        }
    }

    // Default side-by-side resolution

    if (config.isSideBySide() &&
        !customWidth &&
        !customHeight)
    {
        config.outputWidth = 2560;
        config.outputHeight = 720;
    }

    config.validate();

    return config;
}

// ========================================
// Output Verification Summary
// ========================================

void printValidationSummary(
    const VideoExportResult& result
)
{
    cout << endl;

    cout << "============= VALIDATION ===================" << endl;

    cout << "Expected Frames      : "
         << result.expectedFrames << endl;

    cout << "Exported Frames      : "
         << result.exportedFrames << endl;

    cout << "Verified Frames      : "
         << result.verifiedFrames << endl;

    cout << "Verified Resolution  : "
         << result.verifiedWidth
         << " x "
         << result.verifiedHeight << endl;

    cout << "Verified FPS         : "
         << result.verifiedFPS << endl;

    cout << "Frame Count Match    : "
         << (
             result.expectedFrames <= 0
             ? "N/A"
             : result.hasMatchingFrameCount()
                 ? "PASS"
                 : "FAIL"
         ) << endl;

    if (result.validationPerformed)
    {
        cout << "Resolution Match     : "
             << (
                 result.hasMatchingResolution()
                 ? "PASS"
                 : "FAIL"
             ) << endl;

        cout << "FPS Match            : "
             << (
                 result.hasMatchingFPS()
                 ? "PASS"
                 : "FAIL"
             ) << endl;

        cout << "Decoded Frame Match  : "
             << (
                 result.verifiedFrames ==
                 result.exportedFrames
                 ? "PASS"
                 : "FAIL"
             ) << endl;
    }

    cout << "Final Status         : "
         << (
             result.isValid()
             ? "SUCCESS"
             : "FAILED"
         ) << endl;

    cout << "============================================" << endl;

    cout << endl;
}

// ========================================
// Main Application
// ========================================

int main(int argc, char* argv[])
{
    try
    {
        printBanner();

        for (int i = 1; i < argc; i++)
        {
            const string argument = argv[i];

            if (argument == "--help" ||
                argument == "-h")
            {
                printHelp();

                return 0;
            }
        }

        const VideoExportConfig config =
            parseArguments(argc, argv);

        if (!fs::is_regular_file(config.inputPath))
        {
            cerr << "Input video not found: "
                 << config.inputPath.string()
                 << endl;

            return 1;
        }

        VideoExporter exporter(config);

        exporter.printConfiguration();

        cout << endl;
        cout << "Starting video export..." << endl;
        cout << endl;

        const VideoExportResult result =
            exporter.exportVideo();

        exporter.printExportResult(result);

        printValidationSummary(result);

        if (!result.isValid())
        {
            cerr << "Video export failed."
                 << endl;

            return 1;
        }

        cout << "Video export completed successfully."
             << endl;

        cout << "Output file: "
             << fs::absolute(
                    result.outputPath
                ).string()
             << endl;

        return 0;
    }

    catch (const cv::Exception& error)
    {
        cerr << "OpenCV Error: "
             << error.what() << endl;

        return 1;
    }

    catch (const exception& error)
    {
        cerr << "Export Error: "
             << error.what() << endl;

        return 1;
    }
}