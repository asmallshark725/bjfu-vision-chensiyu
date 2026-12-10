#pragma once

#include <opencv2/core.hpp>
#include <opencv2/video/tracking.hpp>

class Tracker {
public:
    Tracker();

    // center 是当前检测中心，detected 表示本帧是否检测成功。
    // filtered、predicted 用引用带回滤波中心与下一帧预测点。
    // 返回 false 表示还没开始跟踪，或已经连续丢失太久。
    bool update(const cv::Point2f& center, bool detected, float dt,
                cv::Point2f& filtered, cv::Point2f& predicted);

private:
    cv::KalmanFilter kalman;
    bool initialized = false;
    int missedFrames = 0;
};
