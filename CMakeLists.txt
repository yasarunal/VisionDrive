cmake_minimum_required(VERSION 3.20)

project(VisionDrive VERSION 0.3.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ========================================
# OpenCV Configuration
# ========================================

set(OpenCV_DIR "C:/msys64/ucrt64/lib/cmake/opencv5")

find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    highgui
    videoio
    imgcodecs
    geometry
)

# ========================================
# VisionDrive Core Library
# ========================================

add_library(VisionDriveCore STATIC
    src/ImageProcessor.cpp
    src/LaneDetector.cpp
    src/LaneAnalyzer.cpp
    src/LaneSmoother.cpp
    src/Visualizer.cpp
    src/VideoEngine.cpp
    src/PerformanceMonitor.cpp
    src/FPSCounter.cpp
    src/PerformanceOverlay.cpp
    src/FramePacer.cpp
    src/MetricsExporter.cpp
    src/BenchmarkEngine.cpp
    src/VideoExporter.cpp
)

target_include_directories(VisionDriveCore PUBLIC
    include
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(VisionDriveCore PUBLIC
    ${OpenCV_LIBS}
)

# ========================================
# Main Application
# ========================================

add_executable(VisionDrive
    src/main.cpp
)

target_link_libraries(VisionDrive PRIVATE
    VisionDriveCore
)

# ========================================
# Video Playback Application
# ========================================

add_executable(VideoPlayback
    src/VideoPlayback.cpp
)

target_link_libraries(VideoPlayback PRIVATE
    VisionDriveCore
)

# ========================================
# Unit Testing
# ========================================

include(CTest)

if(BUILD_TESTING)

    function(add_visiondrive_test TEST_NAME)

        add_executable(${TEST_NAME}
            tests/${TEST_NAME}.cpp
        )

        target_link_libraries(${TEST_NAME} PRIVATE
            VisionDriveCore
        )

        add_test(
            NAME ${TEST_NAME}
            COMMAND ${TEST_NAME}
        )

    endfunction()

           add_visiondrive_test(ConfigTests)
    add_visiondrive_test(LaneTests)
    add_visiondrive_test(ImageProcessorTests)
    add_visiondrive_test(LaneDetectorTests)
    add_visiondrive_test(VisualizerTests)
    add_visiondrive_test(LaneAnalyzerTests)
    add_visiondrive_test(LaneSmootherTests)
    add_visiondrive_test(VideoEngineTests)
    add_visiondrive_test(PerformanceMonitorTests)
    add_visiondrive_test(FPSCounterTests)
    add_visiondrive_test(PerformanceOverlayTests)
    add_visiondrive_test(FramePacerTests)
    add_visiondrive_test(MetricsExporterTests)
    add_visiondrive_test(BenchmarkEngineTests)
    add_visiondrive_test(VideoExporterTests)

endif()

# ========================================
# Project Information
# ========================================

message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "OpenCV Version: ${OpenCV_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Testing Enabled: ${BUILD_TESTING}")


# ========================================
# VisionDrive Benchmark Application
# ========================================

add_executable(VisionBenchmark
    src/BenchmarkMain.cpp
)

target_link_libraries(VisionBenchmark
    PRIVATE
        VisionDriveCore
)

# ========================================
# VisionDrive Video Export Application
# ========================================

add_executable(VisionExport
    src/VideoExportMain.cpp
)

target_link_libraries(VisionExport
    PRIVATE
        VisionDriveCore
)