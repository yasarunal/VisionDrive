#include "VideoExporter.h"
#include "PerformanceTimer.h"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace {
using Clock = std::chrono::steady_clock;

double elapsed(Clock::time_point start)
{
    return std::chrono::duration<double>(Clock::now() - start).count();
}

// All labels are drawn on the processing canvas before final scaling.
void badge(cv::Mat& img, const std::string& text, int x, int y,
           double scale, cv::Scalar color, int thickness = 1)
{
    int base = 0;
    const auto size = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX,
                                      scale, thickness, &base);
    const int w = size.width + 28;
    const int h = size.height + base + 18;
    if (x < 0) x = img.cols - w - 20;
    if (y < 0) y = img.rows - h - 20;
    if (x < 0 || y < 0 || x + w > img.cols || y + h > img.rows) return;
    cv::Mat area = img(cv::Rect(x, y, w, h));
    cv::Mat bg(area.size(), area.type(), cv::Scalar(22, 20, 18));
    cv::addWeighted(bg, 0.82, area, 0.18, 0.0, area);
    cv::rectangle(area, cv::Rect(0, 0, 3, h), cv::Scalar(69,154,217), cv::FILLED);
    cv::putText(area, text, cv::Point(14, size.height + 9),
                cv::FONT_HERSHEY_SIMPLEX, scale, color, thickness, cv::LINE_AA);
}
} // namespace

VideoExporter::VideoExporter(const VideoExportConfig& c) : config(c)
{
    config.validate();
}

void VideoExporter::setConfig(const VideoExportConfig& c)
{
    c.validate();
    config = c;
}

const VideoExportConfig& VideoExporter::getConfig() const { return config; }

Config VideoExporter::createProcessingConfig() const
{
    Config c{};
    // Use the same normalized ROI and processing resolution as the road benchmark.
    c.roiBottomLeftX = 0.12;
    c.roiTopLeftX = 0.465;
    c.roiTopRightX = 0.55;
    c.roiBottomRightX = 0.95;
    c.roiTopY = 0.60;
    c.roiBottomY = 0.92;
    c.smoothingEnabled = config.smoothingEnabled;
    c.smoothingAlpha = config.smoothingAlpha;
    return c;
}

void VideoExporter::ensureOutputDirectory() const
{
    fs::create_directories(config.outputDirectory);
    if (!fs::is_directory(config.outputDirectory))
        throw std::runtime_error("Output path is not a directory.");
}

std::string VideoExporter::generateTimestamp() const
{
    const auto now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &now) != 0)
#else
    if (!localtime_r(&now, &local))
#endif
        throw std::runtime_error("Cannot read local time.");
    std::ostringstream out;
    out << std::put_time(&local, "%Y%m%d_%H%M%S");
    return out.str();
}

fs::path VideoExporter::generateOutputPath() const
{
    const auto stem = config.filePrefix + "_" + config.getModeName() + "_" + generateTimestamp();
    for (std::size_t i = 0; ; ++i) {
        const auto name = stem + (i ? "_" + std::to_string(i) : "") + config.fileExtension;
        const auto candidate = config.outputDirectory / name;
        if (!fs::exists(candidate) && !fs::exists(candidate.string() + ".work"))
            return candidate;
    }
}

int VideoExporter::createFourCC() const
{
    const auto& c = config.codec;
    return cv::VideoWriter::fourcc(c.at(0), c.at(1), c.at(2), c.at(3));
}

void VideoExporter::initializeWriter(cv::VideoWriter& writer, const fs::path& path,
                                     double fps) const
{
    if (!writer.open(path.string(), createFourCC(), fps,
                     cv::Size(config.outputWidth, config.outputHeight), true)
        || !writer.isOpened())
        throw std::runtime_error("Cannot open MP4 writer. Check codec " + config.codec +
                                 ", video backend and output permissions.");
}

std::string VideoExporter::formatValue(double value, int precision) const
{
    if (!std::isfinite(value)) return "N/A";
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

std::string VideoExporter::formatTime(double seconds) const
{
    if (!std::isfinite(seconds) || seconds < 0 || seconds > 1e12) return "--:--";
    const auto ms = std::llround(seconds * 1000.0);
    std::ostringstream out;
    out << std::setfill('0');
    if (ms >= 3600000) out << std::setw(2) << ms / 3600000 << ':';
    out << std::setw(2) << ms / 60000 % 60 << ':'
        << std::setw(2) << ms / 1000 % 60 << '.' << std::setw(3) << ms % 1000;
    return out.str();
}

cv::Mat VideoExporter::resizeWithAspectRatio(const cv::Mat& image, int w, int h) const
{
    if (image.empty() || w < 1 || h < 1)
        throw std::invalid_argument("Invalid image or target size.");
    if (image.cols == w && image.rows == h) return image.clone();
    const double scale = std::min(double(w) / image.cols, double(h) / image.rows);
    const int width = std::clamp(int(std::round(image.cols * scale)), 1, w);
    const int height = std::clamp(int(std::round(image.rows * scale)), 1, h);
    cv::Mat canvas(h, w, image.type(), cv::Scalar(16, 15, 14));
    cv::Mat target = canvas(cv::Rect((w-width)/2, (h-height)/2, width, height));
    cv::resize(image, target, target.size(), 0, 0,
               scale < 1 ? cv::INTER_AREA : cv::INTER_LINEAR);
    return canvas;
}

void VideoExporter::drawTitle(cv::Mat& image) const
{
    badge(image, "VisionDrive | Lane Detection", 20, 20, 0.70, cv::Scalar(245,245,245), 2);
}

void VideoExporter::drawSmoothingInfo(cv::Mat& image) const
{
    const auto label = config.smoothingEnabled
        ? "EMA ON   |   Alpha " + formatValue(config.smoothingAlpha) : "EMA OFF";
    badge(image, label, 20, config.showTitle ? 76 : 20, 0.56,
          config.smoothingEnabled ? cv::Scalar(95,235,120) : cv::Scalar(80,150,255));
}

void VideoExporter::drawFrameInformation(cv::Mat& image, const FrameMetrics& m) const
{
    std::string text;
    if (config.showFrameCounter) text = "Frame " + std::to_string(m.frameIndex + 1);
    if (config.showTimestamp) {
        if (!text.empty()) text += "  |  ";
        text += formatTime(m.timestampSeconds);
    }
    if (!text.empty()) badge(image, text, -1, -1, 0.56, cv::Scalar(235,235,235));
}

void VideoExporter::drawComparisonLabel(cv::Mat& image, const std::string& label) const
{
    badge(image, label, 20, 20, 0.68, cv::Scalar(90,190,255), 2);
}

cv::Mat VideoExporter::createSideBySide(const cv::Mat& original,
                                        const cv::Mat& processed) const
{
    cv::Mat left = original.clone();
    cv::Mat right = processed.clone();
    if (config.showTitle) {
        drawComparisonLabel(left, "ORIGINAL");
        drawComparisonLabel(right, "VISIONDRIVE");
    }
    cv::Mat combined;
    cv::hconcat(left, right, combined);
    return resizeWithAspectRatio(combined, config.outputWidth, config.outputHeight);
}

cv::Mat VideoExporter::renderFrame(const cv::Mat& original, const Lane& left,
    const Lane& right, const LaneAnalysis& analysis, const FrameMetrics& m,
    Visualizer& visualizer, PerformanceOverlay& panel, double fps, double previousMs) const
{
    cv::Mat image = config.usesLaneAnalysis()
        ? visualizer.drawLaneAnalysis(original, left, right, analysis)
        : visualizer.drawLaneOverlay(original, left, right);

    // On the 1280 x 720 processing canvas the shared renderer adds
    // a title here. Restore this small region before applying export labels.
    // It is above the road ROI and clear of the analysis panel.
    const cv::Rect titleArea(0, 0, std::min(image.cols, 440), std::min(image.rows, 72));
    cv::Mat titlePixels = image(titleArea);
    original(titleArea).copyTo(titlePixels);

    // Keep LANE_ONLY free of labels and telemetry.
    if (config.mode != VideoExportMode::LANE_ONLY) {
        if (!config.isSideBySide() && config.showTitle) drawTitle(image);
        if (config.showSmoothingInfo) drawSmoothingInfo(image);
        drawFrameInformation(image, m);
        if (config.usesPerformanceOverlay()) {
            panel.draw(image, m, fps, 0.0, previousMs, PerformanceOverlay::Layout::Export);
        }
    }
    if (config.isSideBySide()) return createSideBySide(original, image);
    if (image.cols == config.outputWidth && image.rows == config.outputHeight) return image;
    return resizeWithAspectRatio(image, config.outputWidth, config.outputHeight);
}

cv::Mat VideoExporter::processFrame(const cv::Mat& frame, FrameMetrics& m,
    ImageProcessor& processor, LaneDetector& detector, LaneAnalyzer& analyzer,
    LaneSmoother& leftEMA, LaneSmoother& rightEMA, Visualizer& visualizer,
    PerformanceOverlay& panel, cv::Mat& mask, double fps, double previousMs) const
{
    cv::Mat resized, gray, blurred, edges, roi;
    const bool enabled = config.smoothingEnabled;
    m.resizeTimeMs = PerformanceTimer::measure([&] {
        const Config canvas = createProcessingConfig();
        if (std::int64_t(frame.cols) * canvas.imageHeight ==
            std::int64_t(frame.rows) * canvas.imageWidth)
            resized = processor.resizeImage(frame);
        else
            resized = resizeWithAspectRatio(frame, canvas.imageWidth, canvas.imageHeight);
    });
    m.grayscaleTimeMs = PerformanceTimer::measure([&] {
        gray = processor.convertToGray(resized);
    });
    m.gaussianBlurTimeMs = PerformanceTimer::measure([&] {
        blurred = processor.applyGaussianBlur(gray);
    });
    m.cannyTimeMs = PerformanceTimer::measure([&] {
        edges = processor.detectEdges(blurred);
    });
    m.roiTimeMs = PerformanceTimer::measure([&] {
        if (mask.empty()) mask = detector.createROI(resized);
        roi = detector.applyROI(edges, mask);
    });

    std::vector<cv::Vec4i> lines, left, right;
    m.houghTimeMs = PerformanceTimer::measure([&] {
        lines = detector.detectLines(roi);
    });
    m.classificationTimeMs = PerformanceTimer::measure([&] {
        detector.classifyLines(lines, left, right, resized.cols);
    });
    Lane l{}, rr{};
    m.laneCalculationTimeMs = PerformanceTimer::measure([&] {
        l = detector.calculateLane(left, resized.cols, resized.rows);
        rr = detector.calculateLane(right, resized.cols, resized.rows);
    });
    LaneAnalysis raw{};
    m.analysisTimeMs = PerformanceTimer::measure([&] {
        raw = analyzer.analyze(l, rr, resized.cols);
    });
    LaneAnalysis output = raw;
    if (enabled) {
        m.smoothingTimeMs = PerformanceTimer::measure([&] {
            if (raw.valid) {
                l = leftEMA.smooth(l);
                rr = rightEMA.smooth(rr);
            } else {
                leftEMA.reset();
                rightEMA.reset();
            }
        });
        if (raw.valid) {
            m.analysisTimeMs += PerformanceTimer::measure([&] {
                output = analyzer.analyze(l, rr, resized.cols);
            });
        }
    }
    m.detectedLines = static_cast<int>(lines.size());
    m.leftLines = static_cast<int>(left.size());
    m.rightLines = static_cast<int>(right.size());
    m.detectionValid = raw.valid && output.valid;
    m.rawOffsetPixels = raw.offsetPixels;
    m.smoothedOffsetPixels = output.offsetPixels;
    m.laneWidthPixels = output.laneWidthPixels;
    cv::Mat rendered;
    m.visualizationTimeMs = PerformanceTimer::measure([&] {
        rendered = renderFrame(resized, l, rr, output, m, visualizer, panel, fps, previousMs);
    });
    return rendered;
}

double VideoExporter::calculateRemainingTime(std::int64_t current, std::int64_t total,
                                             double seconds) const
{
    if (current <= 0 || total <= current || seconds <= 0 || !std::isfinite(seconds))
        return 0.0;
    return seconds * (total-current) / current;
}

void VideoExporter::printProgress(std::int64_t current, std::int64_t total, double seconds) const
{
    std::cout << "\rFrames: " << current;
    if (total > 0)
        std::cout << '/' << total << "  " << formatValue(100.0 * current / total, 1)
                  << "%  ETA " << formatTime(calculateRemainingTime(current, total, seconds));
    std::cout << "  Elapsed " << formatTime(seconds) << "     " << std::flush;
}

bool VideoExporter::validateOutputVideo(VideoExportResult& r) const
{
    r.validationPerformed = true;
    r.validationPassed = false;
    r.verifiedFrames = 0;
    cv::VideoCapture check(r.outputPath.string());
    if (!check.isOpened()) return false;
    r.verifiedFPS = check.get(cv::CAP_PROP_FPS);
    cv::Mat frame;
    while (check.read(frame)) {
        if (frame.empty()) return false;
        r.verifiedWidth = frame.cols;
        r.verifiedHeight = frame.rows;
        if (!r.hasMatchingResolution()) return false;
        ++r.verifiedFrames;
    }
    r.validationPassed = r.verifiedFrames > 0 &&
        r.verifiedFrames == r.exportedFrames && r.hasMatchingFPS();
    return r.validationPassed;
}

VideoExportResult VideoExporter::exportVideo() const
{
    VideoExportResult r{};
    r.inputPath = config.inputPath;
    r.outputWidth = config.outputWidth;
    r.outputHeight = config.outputHeight;
    r.codec = config.codec;
    r.mode = config.mode;
    r.smoothingEnabled = config.smoothingEnabled;
    r.smoothingAlpha = config.smoothingAlpha;
    fs::path work;
    bool ownWork = false;
    try {
        config.validate();
        VideoEngine video;
        if (!video.open(config.inputPath.string()))
            throw std::runtime_error("Cannot open source: " + config.inputPath.string());
        const auto& info = video.getVideoInfo();
        r.inputWidth = info.width;
        r.inputHeight = info.height;
        r.sourceFPS = info.fps;
        r.outputFPS = config.resolveFPS(info.fps);
        r.sourceFrames = info.totalFrames;
        r.expectedFrames = std::max<std::int64_t>(0, r.sourceFrames);
        if (config.maxFrames > 0 && r.expectedFrames > config.maxFrames)
            r.expectedFrames = config.maxFrames;

        Config c = createProcessingConfig();
        ImageProcessor processor(c);
        LaneDetector detector(c);
        LaneAnalyzer analyzer;
        LaneSmoother leftEMA(c.smoothingAlpha), rightEMA(c.smoothingAlpha);
        Visualizer visualizer(c);
        PerformanceOverlay panel;
        panel.setOpacity(config.performanceOverlayOpacity);
        PerformanceMonitor monitor(r.outputFPS);

        // Encode in a private staging directory. Publish only after validation.
        ensureOutputDirectory();
        const fs::path destination = generateOutputPath();
        work = destination;
        work += ".work";
        ownWork = fs::create_directory(work);
        if (!ownWork) throw std::runtime_error("Cannot reserve output path.");
        r.outputPath = work / "video.mp4";
        cv::VideoWriter writer;
        const auto start = Clock::now();
        initializeWriter(writer, r.outputPath, r.outputFPS);
        cv::Mat mask, frame;
        double previousMs = 0;
        while (config.maxFrames == 0 || r.exportedFrames < config.maxFrames) {
            PerformanceTimer timer;
            timer.start();
            FrameMetrics m{};
            bool ok = false;
            m.decodeTimeMs = PerformanceTimer::measure([&] { ok = video.readFrame(frame); });
            if (!ok) break;
            if (frame.empty()) throw std::runtime_error("Empty input frame.");
            m.frameIndex = r.exportedFrames;
            m.timestampSeconds = m.frameIndex / r.outputFPS;
            m.smoothingEnabled = config.smoothingEnabled;
            m.smoothingAlpha = config.smoothingAlpha;
            const auto image = processFrame(frame, m, processor, detector, analyzer,
                leftEMA, rightEMA, visualizer, panel, mask, r.outputFPS, previousMs);
            if (image.type() != CV_8UC3 || image.cols != r.outputWidth || image.rows != r.outputHeight)
                throw std::runtime_error("Unexpected writer frame size or type.");
            r.totalEncodingTimeMs += PerformanceTimer::measure([&] { writer.write(image); });
            previousMs = m.totalFrameTimeMs = timer.stop();
            monitor.addFrame(m);
            ++r.exportedFrames;
            if (m.detectionValid) ++r.validFrames;
            else ++r.invalidFrames;
            if (config.showProgress && r.exportedFrames % config.progressUpdateInterval == 0)
                printProgress(r.exportedFrames, r.expectedFrames, elapsed(start));
        }
        r.totalEncodingTimeMs += PerformanceTimer::measure([&] { writer.release(); });
        r.elapsedSeconds = elapsed(start);
        video.close();
        if (config.showProgress) {
            printProgress(r.exportedFrames, r.expectedFrames, r.elapsedSeconds);
            std::cout << '\n';
        }
        if (r.exportedFrames == 0) throw std::runtime_error("No frames exported.");
        if (r.expectedFrames > 0 && !r.hasMatchingFrameCount())
            throw std::runtime_error("Input frame count differs from expected count.");
        r.fileSizeBytes = fs::file_size(r.outputPath);
        if (!r.fileSizeBytes) throw std::runtime_error("Empty MP4 file.");
        r.metrics = monitor.calculateMetrics();
        if (config.validateOutput && !validateOutputVideo(r))
            throw std::runtime_error("MP4 validation failed. Check decoded count, resolution and FPS.");
        r.successful = true;
        if (!r.isValid()) throw std::runtime_error("Inconsistent export result.");
        if (fs::exists(destination)) throw std::runtime_error("Destination already exists.");
        fs::rename(r.outputPath, destination);
        r.outputPath = destination;
    } catch (const std::exception& ex) {
        r.successful = false;
        r.errorMessage = ex.what();
        r.outputPath.clear();
    }
    if (ownWork) {
        std::error_code ec;
        fs::remove(work / "video.mp4", ec);
        fs::remove(work, ec);
        if (ec) std::cerr << "\nCould not clean staging directory: " << work << '\n';
    }
    return r;
}

void VideoExporter::printConfiguration() const
{
    std::cout << "\nVisionDrive MP4 export\nSource: " << config.inputPath
              << "\nOutput directory: " << config.outputDirectory
              << "\nMode: " << config.getModeName() << " | Codec: " << config.codec
              << " | Size: " << config.outputWidth << 'x' << config.outputHeight
              << "\nAudio: none | Output validation: " << (config.validateOutput ? "ON" : "OFF")
              << '\n';
}

void VideoExporter::printExportResult(const VideoExportResult& r) const
{
    if (!r.successful) std::cerr << "\nExport failed: " << r.errorMessage << '\n';
    else std::cout << "\nMP4 saved: " << r.outputPath << '\n';
    std::cout << "Frames written: " << r.exportedFrames << " | Expected: " << r.expectedFrames
              << "\nOutput: " << r.outputWidth << 'x' << r.outputHeight
              << " @ " << formatValue(r.outputFPS, 3) << " FPS"
              << "\nDuration: " << formatTime(r.getOutputDurationSeconds())
              << " | Size: " << formatValue(r.getFileSizeMiB()) << " MiB"
              << " | Bitrate: " << formatValue(r.getAverageBitrateMbps()) << " Mbps"
              << "\nExport time (excludes validation): " << formatTime(r.elapsedSeconds)
              << " | Export FPS: " << formatValue(r.getExportFPS())
              << " | Speed: " << formatValue(r.getRealtimeFactor()) << "x"
              << "\nWriter ms/frame (includes flush): " << formatValue(r.getAverageEncodingTimeMs(), 3)
              << "\nValid detections: " << r.validFrames << " (" << formatValue(r.getDetectionRate()) << "%)"
              << "\nValidation: " << (!r.validationPerformed ? "SKIPPED" :
                                       (r.validationPassed ? "PASS" : "FAIL"));
    if (r.validationPerformed)
        std::cout << " | Frames read: " << r.verifiedFrames << " | "
                  << r.verifiedWidth << 'x' << r.verifiedHeight << " @ "
                  << formatValue(r.verifiedFPS, 3) << " FPS";
    std::cout << std::endl;
}
