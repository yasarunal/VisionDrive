#pragma once

struct Config {

    // ========================================
    // Image Configuration
    // ========================================

    int imageWidth = 1280;
    int imageHeight = 720;

    // ========================================
    // Window Configuration
    // ========================================

    int windowWidth = 960;
    int windowHeight = 540;

    // ========================================
    // Gaussian Blur Configuration
    // ========================================

    int blurKernelSize = 5;
    double blurSigma = 0.0;

    // ========================================
    // Canny Edge Detection Configuration
    // ========================================

    int lowThreshold = 50;
    int thresholdRatio = 3;

    int minThreshold = 5;
    int maxThreshold = 200;
    int thresholdStep = 5;
    int defaultThreshold = 50;

    int apertureSize = 3;
    bool useL2Gradient = true;

    // ========================================
    // Region of Interest Configuration
    // ========================================

    double roiBottomLeftX = 0.31;
    double roiTopLeftX = 0.465;
    double roiTopRightX = 0.536;
    double roiBottomRightX = 0.78;

    double roiTopY = 0.51;
    double roiBottomY = 0.78;

    // ========================================
    // Hough Transform Configuration
    // ========================================

    double houghRho = 1.0;
    double houghThetaDegrees = 1.0;

    int houghThreshold = 12;

    double minLineLength = 15.0;
    double maxLineGap = 10.0;

    // ========================================
    // Lane Detection Configuration
    // ========================================

    double minSlope = 0.3;
    double maxSlope = 2.0;

    int minLaneSegments = 2;

    // ========================================
    // Visualization Configuration
    // ========================================

    double overlayOpacity = 0.30;

    int rawLineThickness = 3;
    int classifiedLineThickness = 4;
    int laneLineThickness = 5;

    // ========================================
    // Lane Analysis Visualization
    // ========================================

    int laneCenterThickness = 4;

    int imageCenterThickness = 3;

    int offsetLineThickness = 3;

    int centerPointRadius = 6;

    double panelOpacity = 0.75;

    int panelWidth = 350;

    int panelHeight = 190;

// ========================================
// Temporal Smoothing Configuration
// ========================================

bool smoothingEnabled = true;

double smoothingAlpha = 0.35;

double smoothingMinAlpha = 0.05;

double smoothingMaxAlpha = 1.0;

double smoothingAlphaStep = 0.05;

    // ========================================
    // Keyboard and Display Configuration
    // ========================================

    int waitKeyDelay = 30;

    // ========================================
    // Calculated Parameters
    // ========================================

    int getHighThreshold() const {

        return lowThreshold * thresholdRatio;
    }
};