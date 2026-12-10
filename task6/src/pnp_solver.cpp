#include "pnp_solver.hpp"

#include <opencv2/calib3d.hpp>

PnPSolver::PnPSolver() {
    // 1. 沿用 Task4 的相机内参与畸变系数，只初始化一次。
    // 对应同济课程原始视频 1280×1024。
    double fx = 1286.307063384126;
    double fy = 1288.1400736562441;
    double cx = 645.34450819155256;
    double cy = 483.6163720308021;

    cameraMatrix = (cv::Mat_<double>(3, 3) <<
        fx, 0, cx,
        0, fy, cy,
        0, 0, 1
    );

    // 顺序为 k1、k2、p1、p2、k3。
    distCoeffs = (cv::Mat_<double>(1, 5) <<
        -0.47562935060124745,
        0.21831745829617311,
        0.0004957613589406044,
        -0.00034617769548693592,
        0.0
    );

    // 2. 模型原点在装甲板中心，尺寸单位是米。
    // 宽是两灯条中心线间距，高是灯条长度。
    float armorWidth = 0.135f;
    float lightLength = 0.056f;

    // 左上、右上、右下、左下，与 Detector 返回的图像端点一一对应。
    objectPoints.push_back(cv::Point3f(-armorWidth / 2, -lightLength / 2, 0));
    objectPoints.push_back(cv::Point3f(armorWidth / 2, -lightLength / 2, 0));
    objectPoints.push_back(cv::Point3f(armorWidth / 2, lightLength / 2, 0));
    objectPoints.push_back(cv::Point3f(-armorWidth / 2, lightLength / 2, 0));
}

bool PnPSolver::solve(const std::vector<cv::Point2f>& imagePoints,
                      cv::Mat& rvec, cv::Mat& tvec) {
    // 清空输出，防止失败时误用上一帧的数据。
    rvec.release();
    tvec.release();
    if (imagePoints.size() != 4) {
        return false;
    }

    bool solved = cv::solvePnP(objectPoints, imagePoints,
                               cameraMatrix, distCoeffs, rvec, tvec);
    if (!solved) {
        return false;
    }

    // 只接受位于相机前方的结果。
    if (tvec.at<double>(2, 0) <= 0.0) {
        rvec.release();
        tvec.release();
        return false;
    }
    return true;
}
