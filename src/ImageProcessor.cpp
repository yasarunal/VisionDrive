#include "ImageProcessor.h"

#include <opencv2/imgproc.hpp>
#include <stdexcept>

using namespace std;

// ========================================
// Constructor
// ========================================

ImageProcessor::ImageProcessor(const Config& config)
    : config(config) {
}

// ========================================
// Resize Image
// ========================================

cv::Mat ImageProcessor::resizeImage(
    const cv::Mat& image
) const {

    if (image.empty()) {
        throw invalid_argument("Input image is empty.");
    }

    cv::Mat resizedImage;

    cv::resize(
        image,
        resizedImage,
        cv::Size(
            config.imageWidth,
            config.imageHeight
        ),
        0,
        0,
        cv::INTER_AREA
    );

    return resizedImage;
}

// ========================================
// Grayscale Conversion
// ========================================

cv::Mat ImageProcessor::convertToGray(
    const cv::Mat& image
) const {

    if (image.empty()) {
        throw invalid_argument("Input image is empty.");
    }

    cv::Mat grayImage;

    cv::cvtColor(
        image,
        grayImage,
        cv::COLOR_BGR2GRAY
    );

    return grayImage;
}

// ========================================
// Gaussian Blur
// ========================================

cv::Mat ImageProcessor::applyGaussianBlur(
    const cv::Mat& grayImage
) const {

    if (grayImage.empty()) {
        throw invalid_argument("Grayscale image is empty.");
    }

    if (config.blurKernelSize <= 0 ||
        config.blurKernelSize % 2 == 0) {

        throw invalid_argument(
            "Gaussian kernel size must be positive and odd."
        );
    }

    cv::Mat blurredImage;

    cv::GaussianBlur(
        grayImage,
        blurredImage,
        cv::Size(
            config.blurKernelSize,
            config.blurKernelSize
        ),
        config.blurSigma
    );

    return blurredImage;
}

// ========================================
// Canny Edge Detection
// ========================================

cv::Mat ImageProcessor::detectEdges(
    const cv::Mat& blurredImage
) const {

    if (blurredImage.empty()) {
        throw invalid_argument("Blurred image is empty.");
    }

    cv::Mat edgeImage;

    cv::Canny(
        blurredImage,
        edgeImage,
        config.lowThreshold,
        config.getHighThreshold(),
        config.apertureSize,
        config.useL2Gradient
    );

    return edgeImage;
}