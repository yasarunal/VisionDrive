#include "PerformanceOverlay.h"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace std;

// ========================================
// VALUE FORMATTING
// ========================================

string PerformanceOverlay::formatValue(
    double value,
    int precision
) const
{
    if (!isfinite(value))
    {
        return "N/A";
    }

    ostringstream stream;

    stream << fixed
           << setprecision(precision)
           << value;

    return stream.str();
}

// ========================================
// BUDGET COLOR
// ========================================

cv::Scalar PerformanceOverlay::getBudgetColor(
    double usagePercent
) const
{
    if (usagePercent < 70.0)
    {
        return greenColor;
    }

    if (usagePercent <= 90.0)
    {
        return yellowColor;
    }

    return redColor;
}

// ========================================
// TEXT RENDERING
// ========================================

void PerformanceOverlay::drawText(
    cv::Mat& image,
    const string& text,
    int x,
    int y,
    double fontScale,
    const cv::Scalar& color,
    int thickness
) const
{
    cv::putText(
        image,
        text,
        cv::Point(x, y),
        cv::FONT_HERSHEY_SIMPLEX,
        fontScale,
        color,
        thickness,
        cv::LINE_AA
    );
}

// ========================================
// METRIC ROW
// ========================================

void PerformanceOverlay::drawMetric(
    cv::Mat& image,
    const string& label,
    const string& value,
    int x,
    int y,
    int valueX,
    double fontScale,
    const cv::Scalar& color
) const
{
    drawText(
        image,
        label,
        x,
        y,
        fontScale,
        labelColor
    );

    drawText(
        image,
        value,
        valueX,
        y,
        fontScale,
        color
    );
}

// ========================================
// FRAME BUDGET BAR
// ========================================

void PerformanceOverlay::drawBudgetBar(
    cv::Mat& image,
    const cv::Rect& area,
    double usagePercent
) const
{
    if (area.width <= 0 || area.height <= 0)
    {
        return;
    }

    cv::rectangle(
        image,
        area,
        cv::Scalar(65, 65, 65),
        cv::FILLED
    );

    if (!isfinite(usagePercent))
    {
        return;
    }

    const double normalizedUsage =
        clamp(usagePercent / 100.0, 0.0, 1.0);

    const int filledWidth =
        static_cast<int>(
            round(area.width * normalizedUsage)
        );

    if (filledWidth > 0)
    {
        const cv::Rect filledArea(
            area.x,
            area.y,
            filledWidth,
            area.height
        );

        cv::rectangle(
            image,
            filledArea,
            getBudgetColor(usagePercent),
            cv::FILLED
        );
    }
}

// ========================================
// PERFORMANCE PANEL
// ========================================

void PerformanceOverlay::draw(
    cv::Mat& image,
    const FrameMetrics& metrics,
    double sourceFPS,
    double actualFPS,
    double previousFrameTimeMs,
    Layout layout
) const
{
    if (!enabled || image.empty())
    {
        return;
    }

    if (image.type() != CV_8UC3)
    {
        return;
    }

    if (image.cols < 320 || image.rows < 240)
    {
        return;
    }

    // Resolution scaling

    const double scale = clamp(
        min(
            image.cols / 1280.0,
            image.rows / 720.0
        ),
        0.65,
        2.0
    );

    const auto scaled = [scale](int value)
    {
        return static_cast<int>(
            round(value * scale)
        );
    };

    // Panel geometry

    const bool exporting = layout == Layout::Export;
    const int panelWidth = scaled(exporting ? 304 : 350);
    const int panelHeight = scaled(exporting ? 275 : 300);

    const int margin = scaled(20);
    const int padding = scaled(15);

    const int panelX = margin;

    const int panelY =
        exporting ? scaled(128) : image.rows - panelHeight - margin;

    if (panelX < 0 ||
        panelY < 0 ||
        panelX + panelWidth > image.cols ||
        panelY + panelHeight > image.rows)
    {
        return;
    }

    const cv::Rect panelArea(
        panelX,
        panelY,
        panelWidth,
        panelHeight
    );

    // Transparent background

    cv::Mat panelROI = image(panelArea);

    cv::Mat background(
        panelROI.size(),
        panelROI.type(),
        backgroundColor
    );

    cv::addWeighted(
        background,
        opacity,
        panelROI,
        1.0 - opacity,
        0.0,
        panelROI
    );

    // Panel border

    cv::rectangle(
        image,
        panelArea,
        borderColor,
        max(1, scaled(1)),
        cv::LINE_AA
    );

    // Layout

    const int labelX = panelX + padding;

    const int valueX =
        panelX + scaled(exporting ? 178 : 205);

    const int rightX =
        panelX + panelWidth - padding;

    const double titleFont = 0.62 * scale;
    const double metricFont = 0.46 * scale;

    // Title

    drawText(
        image,
        "PERFORMANCE",
        labelX,
        panelY + scaled(28),
        titleFont,
        titleColor,
        max(1, scaled(2))
    );

    cv::line(
        image,
        cv::Point(
            labelX,
            panelY + scaled(40)
        ),
        cv::Point(
            rightX,
            panelY + scaled(40)
        ),
        borderColor,
        1,
        cv::LINE_AA
    );

    // Performance calculations

    const double processingTimeMs =
        metrics.getProcessingTimeMs();

    const double processingFPS =
        metrics.getProcessingFPS();

    const bool validSourceFPS =
        isfinite(sourceFPS) &&
        sourceFPS > 0.0;

    const bool validActualFPS =
        isfinite(actualFPS) &&
        actualFPS > 0.0;

    const bool validFrameTime =
        isfinite(previousFrameTimeMs) &&
        previousFrameTimeMs > 0.0;

    const double frameBudgetMs =
        validSourceFPS
            ? 1000.0 / sourceFPS
            : 0.0;

    const bool budgetAvailable =
        validSourceFPS &&
        validFrameTime &&
        isfinite(frameBudgetMs) &&
        frameBudgetMs > 0.0;

    const double budgetUsage =
        budgetAvailable
            ? (previousFrameTimeMs / frameBudgetMs) * 100.0
            : 0.0;

    // Actual FPS color

    cv::Scalar actualFPSColor = valueColor;

    if (validSourceFPS && validActualFPS)
    {
        if (actualFPS >= sourceFPS * 0.95)
        {
            actualFPSColor = greenColor;
        }
        else if (actualFPS >= sourceFPS * 0.80)
        {
            actualFPSColor = yellowColor;
        }
        else
        {
            actualFPSColor = redColor;
        }
    }

    // Source FPS

    drawMetric(
        image,
        "Source FPS",
        validSourceFPS
            ? formatValue(sourceFPS)
            : "N/A",
        labelX,
        panelY + scaled(63),
        valueX,
        metricFont,
        valueColor
    );

    // Offline encoding has no live playback clock.
    if (!exporting)
    {
        // Actual FPS

        drawMetric(
            image,
            "Actual FPS",
            validActualFPS
                ? formatValue(actualFPS)
                : "--",
            labelX,
            panelY + scaled(88),
            valueX,
            metricFont,
            actualFPSColor
        );
    }

    const auto rowY = [&](int y) {
        return panelY + scaled(y - (exporting ? 25 : 0));
    };

    // Processing FPS

    drawMetric(
        image,
        "Processing FPS",
        formatValue(processingFPS),
        labelX,
        rowY(113),
        valueX,
        metricFont,
        cyanColor
    );

    // Processing time

    drawMetric(
        image,
        "Processing Time",
        formatValue(processingTimeMs) + " ms",
        labelX,
        rowY(138),
        valueX,
        metricFont,
        cyanColor
    );

    // Canny edge detection

    drawMetric(
        image,
        "Canny",
        formatValue(metrics.cannyTimeMs) + " ms",
        labelX,
        rowY(163),
        valueX,
        metricFont,
        valueColor
    );

    // Hough transform

    drawMetric(
        image,
        "Hough Transform",
        formatValue(metrics.houghTimeMs) + " ms",
        labelX,
        rowY(188),
        valueX,
        metricFont,
        valueColor
    );

    // Separator

    cv::line(
        image,
        cv::Point(
            labelX,
            rowY(201)
        ),
        cv::Point(
            rightX,
            rowY(201)
        ),
        cv::Scalar(90, 90, 90),
        1,
        cv::LINE_AA
    );

    // Frame budget usage

    drawMetric(
        image,
        "Frame Budget",
        budgetAvailable
            ? formatValue(budgetUsage) + "%"
            : "--",
        labelX,
        rowY(224),
        valueX,
        metricFont,
        budgetAvailable
            ? getBudgetColor(budgetUsage)
            : valueColor
    );

    // Budget progress bar

    const cv::Rect budgetBar(
        labelX,
        rowY(237),
        panelWidth - 2 * padding,
        max(1, scaled(10))
    );

    drawBudgetBar(
        image,
        budgetBar,
        budgetUsage
    );

    // Lane detection status

    drawMetric(
        image,
        "Lane Detection",
        metrics.detectionValid
            ? "VALID"
            : "INVALID",
        labelX,
        rowY(278),
        valueX,
        metricFont,
        metrics.detectionValid
            ? greenColor
            : redColor
    );
}

// ========================================
// OVERLAY CONTROLS
// ========================================

void PerformanceOverlay::toggle()
{
    enabled = !enabled;
}

void PerformanceOverlay::setEnabled(bool state)
{
    enabled = state;
}

bool PerformanceOverlay::isEnabled() const
{
    return enabled;
}

// ========================================
// OPACITY CONTROL
// ========================================

void PerformanceOverlay::setOpacity(double value)
{
    if (!isfinite(value) ||
        value < 0.0 ||
        value > 1.0)
    {
        throw invalid_argument(
            "Overlay opacity must be between 0.0 and 1.0."
        );
    }

    opacity = value;
}

double PerformanceOverlay::getOpacity() const
{
    return opacity;
}
