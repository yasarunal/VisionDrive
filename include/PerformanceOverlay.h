#pragma once

#include <opencv2/core.hpp>
#include <string>
#include "FrameMetrics.h"

class PerformanceOverlay
{
private:
    bool enabled = true;
    double opacity = 0.80;

    cv::Scalar backgroundColor{20, 20, 20};
    cv::Scalar borderColor{45, 155, 217};
    cv::Scalar titleColor{45, 155, 217};
    cv::Scalar labelColor{220, 220, 220};
    cv::Scalar valueColor{255, 255, 255};
    cv::Scalar greenColor{90, 230, 90};
    cv::Scalar yellowColor{0, 215, 255};
    cv::Scalar redColor{70, 70, 255};
    cv::Scalar cyanColor{255, 210, 50};

    std::string formatValue(double value, int precision = 2) const;
    cv::Scalar getBudgetColor(double usagePercent) const;
    void drawText(cv::Mat& image, const std::string& text, int x, int y,
                  double fontScale, const cv::Scalar& color, int thickness = 1) const;
    void drawMetric(cv::Mat& image, const std::string& label, const std::string& value,
                    int x, int y, int valueX, double fontScale, const cv::Scalar& color) const;
    void drawBudgetBar(cv::Mat& image, const cv::Rect& area, double usagePercent) const;

public:
    enum class Layout { Playback, Export };
    PerformanceOverlay() = default;

    void draw(cv::Mat& image, const FrameMetrics& metrics,
              double sourceFPS, double actualFPS, double previousFrameTimeMs,
              Layout layout = Layout::Playback) const;

    void toggle();
    void setEnabled(bool state);
    bool isEnabled() const;
    void setOpacity(double value);
    double getOpacity() const;
};
