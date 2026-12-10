#pragma once

#include <opencv2/core.hpp>
#include <vector>

// 一块装甲板的最终检测结果，供后续 PnP 和跟踪模块使用。
struct armor_detection {
    cv::Point2f center;                   // 图像中的中心，单位：像素。
    std::vector<cv::Point2f> imagePoints; // 配对后填写四个端点，顺序：左上、右上、右下、左下。
};
