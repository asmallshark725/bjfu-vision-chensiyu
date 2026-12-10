#include "tracker.hpp"

Tracker::Tracker() : kalman(4, 2) {
    // 沿用 Task5：状态 [x, y, vx, vy]，观测 [x, y]。
    // 位置单位是像素，速度单位是像素/秒。
    kalman.transitionMatrix = (cv::Mat_<float>(4, 4) <<
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    );

    kalman.measurementMatrix = (cv::Mat_<float>(2, 4) <<
        1, 0, 0, 0,
        0, 1, 0, 0
    );

    // Q、R 直接沿用 Task5 的固定矩阵，不引入新的加速度噪声模型。
    kalman.processNoiseCov = (cv::Mat_<float>(4, 4) <<
        0.01f, 0,     0,      0,
        0,     0.01f, 0,      0,
        0,     0,     100.0f, 0,
        0,     0,     0,      100.0f
    );

    kalman.measurementNoiseCov = (cv::Mat_<float>(2, 2) <<
        100.0f, 0,
        0,      100.0f
    );
}

bool Tracker::update(const cv::Point2f& center, bool detected, float dt,
                     cv::Point2f& filtered, cv::Point2f& predicted) {
    // 1. 第一次检测到装甲板时，用实际中心初始化，而不是从画面中央开始。
    if (!initialized) {
        if (!detected) {
            return false;
        }

        kalman.statePost = (cv::Mat_<float>(4, 1) <<
            center.x, center.y, 0.0f, 0.0f
        );

        // 沿用 Task5 的初始 P。重新捕获时也重新设置。
        kalman.errorCovPost = (cv::Mat_<float>(4, 4) <<
            10000.0f, 0,        0,        0,
            0,        10000.0f, 0,        0,
            0,        0,        40000.0f, 0,
            0,        0,        0,        40000.0f
        );

        initialized = true;
        missedFrames = 0;
    }

    // 2. 把当前视频的帧间隔写进 F，每帧只调用一次 predict()。
    kalman.transitionMatrix.at<float>(0, 2) = dt;
    kalman.transitionMatrix.at<float>(1, 3) = dt;
    cv::Mat estimated = kalman.predict();

    // 3. 检测成功才用测量修正；漏检时只保留预测，不填入假的 (0,0)。
    if (detected) {
        cv::Mat measurement = (cv::Mat_<float>(2, 1) << center.x, center.y);
        estimated = kalman.correct(measurement);
        missedFrames = 0;
    } else {
        missedFrames++;
        if (missedFrames > 10) {
            initialized = false;
            return false;
        }
    }

    // 4. 读取当前估计，并用熟悉的“位置 + 速度 × 时间”算下一帧位置。
    filtered = cv::Point2f(estimated.at<float>(0, 0), estimated.at<float>(1, 0));
    float vx = estimated.at<float>(2, 0);
    float vy = estimated.at<float>(3, 0);
    predicted = cv::Point2f(filtered.x + vx * dt, filtered.y + vy * dt);
    return true;
}
