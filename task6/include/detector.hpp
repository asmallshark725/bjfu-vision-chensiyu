#pragma once

#include "armor_detection.hpp"
#include <string>
#include <vector>

// 处理单帧图像，返回该帧检测到的装甲板结果列表。
class Detector {
  public:
    std::vector<armor_detection> detect(const cv::Mat &frame, const std::string &targetColor,
                                        int minBrightness, int colorThreshold);
};
