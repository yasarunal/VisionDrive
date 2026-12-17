#include "Visualizer.h"

#include <opencv2/imgproc.hpp>

#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <string>
#include <algorithm>

using namespace std;

// ========================================
// Constructor
// ========================================

Visualizer::Visualizer(const Config& config)
    : config(config) {
}

// ========================================
// ROI Visualization
// ========================================

cv::Mat Visualizer::drawROIPreview(
    const cv::Mat& image,
    const cv::Mat& mask
) const {

    if (image.empty() || mask.empty()) {

        throw invalid_argument(
            "Image or ROI mask is empty."
        );
    }

    if (image.size() != mask.size()) {

        throw invalid_argument(
            "Image and ROI mask sizes do not match."
        );
    }

    cv::Mat overlay = image.clone();
    cv::Mat result;

    overlay.setTo(roiColor, mask);

    cv::addWeighted(
        image,
        1.0 - config.overlayOpacity,
        overlay,
        config.overlayOpacity,
        0,
        result
    );

    return result;
}

// ========================================
// Draw Raw Hough Lines
// ========================================

cv::Mat Visualizer::drawLines(
    const cv::Mat& image,
    const vector<cv::Vec4i>& lines
) const {

    if (image.empty()) {

        throw invalid_argument(
            "Input image is empty."
        );
    }

    cv::Mat result = image.clone();

    for (const auto& line : lines) {

        cv::Point start(line[0], line[1]);
        cv::Point end(line[2], line[3]);

        cv::line(
            result,
            start,
            end,
            rawLineColor,
            config.rawLineThickness,
            cv::LINE_AA
        );
    }

    return result;
}

// ========================================
// Draw Classified Lines
// ========================================

cv::Mat Visualizer::drawClassifiedLines(
    const cv::Mat& image,
    const vector<cv::Vec4i>& leftLines,
    const vector<cv::Vec4i>& rightLines
) const {

    if (image.empty()) {

        throw invalid_argument(
            "Input image is empty."
        );
    }

    cv::Mat result = image.clone();

    // Left lane - Red
    for (const auto& line : leftLines) {

        cv::Point start(line[0], line[1]);
        cv::Point end(line[2], line[3]);

        cv::line(
            result,
            start,
            end,
            leftLaneColor,
            config.classifiedLineThickness,
            cv::LINE_AA
        );
    }

    // Right lane - Blue
    for (const auto& line : rightLines) {

        cv::Point start(line[0], line[1]);
        cv::Point end(line[2], line[3]);

        cv::line(
            result,
            start,
            end,
            rightLaneColor,
            config.classifiedLineThickness,
            cv::LINE_AA
        );
    }

    return result;
}

// ========================================
// Draw Final Lane Overlay
// ========================================

cv::Mat Visualizer::drawLaneOverlay(
    const cv::Mat& image,
    const Lane& leftLane,
    const Lane& rightLane
) const {

    if (image.empty()) {

        throw invalid_argument(
            "Input image is empty."
        );
    }

    cv::Mat result = image.clone();

    // Validate lane information
    if (!leftLane.valid ||
        !rightLane.valid ||
        leftLane.top.x >= rightLane.top.x ||
        leftLane.bottom.x >= rightLane.bottom.x) {

        cv::putText(
            result,
            "Insufficient lane data",
            cv::Point(30, 55),
            cv::FONT_HERSHEY_SIMPLEX,
            0.9,
            warningColor,
            2,
            cv::LINE_AA
        );

        return result;
    }

    // Create overlay
    cv::Mat overlay = image.clone();

    vector<cv::Point> polygon = {

        leftLane.top,
        rightLane.top,
        rightLane.bottom,
        leftLane.bottom
    };

    // Fill lane area
    cv::fillConvexPoly(
        overlay,
        polygon,
        laneAreaColor
    );

    // Apply transparency
    cv::addWeighted(
        image,
        1.0 - config.overlayOpacity,
        overlay,
        config.overlayOpacity,
        0,
        result
    );

    // Draw left boundary
    cv::line(
        result,
        leftLane.top,
        leftLane.bottom,
        laneBoundaryColor,
        config.laneLineThickness,
        cv::LINE_AA
    );

    // Draw right boundary
    cv::line(
        result,
        rightLane.top,
        rightLane.bottom,
        laneBoundaryColor,
        config.laneLineThickness,
        cv::LINE_AA
    );

    // Display title
    cv::putText(
        result,
        "VisionDrive | Lane Detection",
        cv::Point(30, 55),
        cv::FONT_HERSHEY_SIMPLEX,
        0.9,
        textColor,
        2,
        cv::LINE_AA
    );

    return result;
}

// ========================================
// Draw Center Lines
// ========================================

void Visualizer::drawCenterLines(
    cv::Mat& image,
    const LaneAnalysis& analysis
) const {

    if (!analysis.valid) {
        return;
    }

    // Lane center coordinates
    cv::Point laneTop(
        cvRound(analysis.centerTop.x),
        cvRound(analysis.centerTop.y)
    );

    cv::Point laneBottom(
        cvRound(analysis.centerBottom.x),
        cvRound(analysis.centerBottom.y)
    );

    // Image center coordinates
    cv::Point imageTop(
        cvRound(analysis.imageCenterX),
        laneTop.y
    );

    cv::Point imageBottom(
        cvRound(analysis.imageCenterX),
        laneBottom.y
    );

    // Lane center - Yellow
    cv::line(
        image,
        laneTop,
        laneBottom,
        laneCenterColor,
        config.laneCenterThickness,
        cv::LINE_AA
    );

    // Image center - Blue
    cv::line(
        image,
        imageTop,
        imageBottom,
        imageCenterColor,
        config.imageCenterThickness,
        cv::LINE_AA
    );

    // Offset indicator - Orange
    cv::line(
        image,
        imageBottom,
        laneBottom,
        offsetColor,
        config.offsetLineThickness,
        cv::LINE_AA
    );

    // Lane center point
    cv::circle(
        image,
        laneBottom,
        config.centerPointRadius,
        laneCenterColor,
        cv::FILLED,
        cv::LINE_AA
    );

    // Image center point
    cv::circle(
        image,
        imageBottom,
        config.centerPointRadius,
        imageCenterColor,
        cv::FILLED,
        cv::LINE_AA
    );

    // Offset text
    ostringstream offsetText;

    offsetText << fixed
               << setprecision(1)
               << analysis.offsetPixels
               << " px";

    int textX =
        (imageBottom.x + laneBottom.x) / 2 - 55;

    int textY = laneBottom.y + 35;

    cv::putText(
        image,
        offsetText.str(),
        cv::Point(textX, textY),
        cv::FONT_HERSHEY_SIMPLEX,
        0.7,
        offsetColor,
        2,
        cv::LINE_AA
    );
}

// ========================================
// Draw Analysis Information Panel
// ========================================

void Visualizer::drawAnalysisPanel(
    cv::Mat& image,
    const LaneAnalysis& analysis
) const {

    if (image.empty()) {

        throw invalid_argument(
            "Input image is empty."
        );
    }

    const int margin = 20;

    int panelWidth = config.panelWidth;
    int panelHeight = config.panelHeight;

    // Prevent invalid panel dimensions
    if (panelWidth <= 0 ||
        panelHeight <= 0 ||
        image.cols < panelWidth + margin ||
        image.rows < panelHeight + margin) {

        return;
    }

    int panelX =
        image.cols - panelWidth - margin;

    int panelY = margin;

    cv::Rect panelRect(
        panelX,
        panelY,
        panelWidth,
        panelHeight
    );

    // Select panel region
    cv::Mat panelRegion = image(panelRect);

    cv::Mat background(
        panelRegion.size(),
        panelRegion.type(),
        panelBackground
    );

    // Apply transparency
    cv::addWeighted(
        panelRegion,
        1.0 - config.panelOpacity,
        background,
        config.panelOpacity,
        0,
        panelRegion
    );

    // Panel border
    cv::rectangle(
        image,
        panelRect,
        panelBorder,
        1,
        cv::LINE_AA
    );

    // Panel title
    cv::putText(
        image,
        "LANE ANALYSIS",
        cv::Point(panelX + 15, panelY + 28),
        cv::FONT_HERSHEY_SIMPLEX,
        0.65,
        titleColor,
        2,
        cv::LINE_AA
    );

    // Separator
    cv::line(
        image,
        cv::Point(
            panelX + 15,
            panelY + 40
        ),
        cv::Point(
            panelX + panelWidth - 15,
            panelY + 40
        ),
        panelBorder,
        1,
        cv::LINE_AA
    );

    // Invalid analysis handling
    if (!analysis.valid) {

        cv::putText(
            image,
            "Analysis unavailable",
            cv::Point(panelX + 15, panelY + 80),
            cv::FONT_HERSHEY_SIMPLEX,
            0.6,
            warningColor,
            1,
            cv::LINE_AA
        );

        return;
    }

    // Format numerical values
    auto formatValue = [](
        double value,
        int precision
    ) {

        ostringstream stream;

        stream << fixed
               << setprecision(precision)
               << value;

        return stream.str();
    };

    // Draw information row
    auto drawRow = [&](
        const string& label,
        const string& value,
        int y,
        const cv::Scalar& color
    ) {

        cv::putText(
            image,
            label,
            cv::Point(panelX + 15, panelY + y),
            cv::FONT_HERSHEY_SIMPLEX,
            0.50,
            textColor,
            1,
            cv::LINE_AA
        );

        cv::putText(
            image,
            value,
            cv::Point(panelX + 205, panelY + y),
            cv::FONT_HERSHEY_SIMPLEX,
            0.50,
            color,
            1,
            cv::LINE_AA
        );
    };

    // Lane width
    drawRow(
        "Lane Width",
        formatValue(
            analysis.laneWidthPixels, 1
        ) + " px",
        65,
        textColor
    );

    // Image center
    drawRow(
        "Image Center",
        formatValue(
            analysis.imageCenterX, 1
        ) + " px",
        90,
        imageCenterColor
    );

    // Lane center
    drawRow(
        "Lane Center",
        formatValue(
            analysis.centerBottom.x, 1
        ) + " px",
        115,
        laneCenterColor
    );

    // Pixel offset
    drawRow(
        "Offset",
        formatValue(
            analysis.offsetPixels, 1
        ) + " px",
        140,
        offsetColor
    );

    // Normalized offset
    drawRow(
        "Normalized Offset",
        formatValue(
            analysis.normalizedOffset * 100.0, 2
        ) + "%",
        165,
        offsetColor
    );
}

// ========================================
// Draw Complete Lane Analysis
// ========================================

cv::Mat Visualizer::drawLaneAnalysis(
    const cv::Mat& image,
    const Lane& leftLane,
    const Lane& rightLane,
    const LaneAnalysis& analysis
) const {

    if (image.empty()) {

        throw invalid_argument(
            "Input image is empty."
        );
    }

    // Draw existing lane overlay
    cv::Mat result = drawLaneOverlay(
        image,
        leftLane,
        rightLane
    );

    // Draw center lines
    if (analysis.valid) {

        drawCenterLines(
            result,
            analysis
        );
    }

    // Draw information panel
    drawAnalysisPanel(
        result,
        analysis
    );

    return result;
}