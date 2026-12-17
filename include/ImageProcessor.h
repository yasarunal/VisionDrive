#pragma once

#include <opencv2/core.hpp>
#include "Config.h"

class ImageProcessor {

private:

    // Configuration reference
    const Config& config;

public:

    // Constructor
    explicit ImageProcessor(const Config& config);

    // Resize image
    cv::Mat resizeImage(
        const cv::Mat& image
    ) const;

    // Convert image to grayscale
    cv::Mat convertToGray(
        const cv::Mat& image
    ) const;

    // Apply Gaussian Blur
    cv::Mat applyGaussianBlur(
        const cv::Mat& grayImage
    ) const;

    // Detect edges using Canny
    cv::Mat detectEdges(
        const cv::Mat& blurredImage
    ) const;
};