#pragma once

#include <opencv2/core.hpp>
#include <vector>

class PnPSolver {
public:
    PnPSolver();

    // 输入四个图像端点，输出旋转向量和平移向量。
    bool solve(const std::vector<cv::Point2f>& imagePoints,
               cv::Mat& rvec, cv::Mat& tvec);

private:
    cv::Mat cameraMatrix;
    cv::Mat distCoeffs;
    std::vector<cv::Point3f> objectPoints;
};
