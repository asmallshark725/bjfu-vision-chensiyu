#include "detector.hpp"
#include "pnp_solver.hpp"
#include "tracker.hpp"

#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <vector>

int main() {
    // 1. 打开 Task4 使用的同一个课程视频。
    std::string videoPath = "/mnt/e/robomaster/school_training/hello_armor/video.avi";
    cv::VideoCapture cap(videoPath);
    if (!cap.isOpened()) {
        std::cout << "视频打开失败：" << videoPath << std::endl;
        return 1;
    }

    // 参数直接放在这里，需要调节时修改并重新编译。
    std::string targetColor = "Red";
    int minBrightness = 200;
    int colorThreshold = 50;

    // 视频用自身帧率计算 dt，不使用程序处理一帧的耗时。
    double fps = cap.get(cv::CAP_PROP_FPS);
    if (fps <= 0) {
        fps = 30;
    }
    float dt = static_cast<float>(1.0 / fps);
    int delay = cvRound(1000.0 / fps);
    if (delay < 1) {
        delay = 1;
    }

    // 2. 三个对象都放在循环外。Tracker 才能保留上一帧的估计。
    Detector detector;
    PnPSolver pnpSolver;
    Tracker tracker;
    cv::Mat frame;

    while (cap.read(frame)) {
        // 3. 检测当前帧，返回装甲板中心与四个端点。
        std::vector<armor_detection> detections =
            detector.detect(frame, targetColor, minBrightness, colorThreshold);
        cv::Mat result = frame.clone();

        bool detected = !detections.empty();
        cv::Point2f center;
        std::string distanceText = "Distance: --";

        if (detected) {
            // 本作业先处理单个目标，取列表中的第一个候选。
            // 课程视频主要只有一块装甲板，不增加多目标关联逻辑。
            armor_detection armor = detections[0];
            center = armor.center;

            // 4. 按左上、右上、右下、左下的顺序连接四个端点。
            for (int k = 0; k < 4; k++) {
                cv::Point2f point = armor.imagePoints[k];
                cv::Point2f next = armor.imagePoints[(k + 1) % 4];
                cv::line(result, point, next, cv::Scalar(0, 255, 0), 2);
                cv::circle(result, point, 3, cv::Scalar(0, 255, 0), -1);
                cv::putText(result, std::to_string(k), point + cv::Point2f(5, -5),
                            cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 0), 1);
            }
            cv::circle(result, center, 4, cv::Scalar(0, 0, 255), -1);

            // 5. 直接沿用 Task4：PnP 求 tvec，再取长度得到米制距离。
            // 当前内参只对应原视频尺寸；换素材时还要换配套相机参数。
            cv::Mat rvec;
            cv::Mat tvec;
            if (frame.cols == 1280 && frame.rows == 1024) {
                bool solved = pnpSolver.solve(armor.imagePoints, rvec, tvec);
                if (solved) {
                    double distance = cv::norm(tvec);
                    distanceText = cv::format("Distance: %.2f m", distance);
                }
            }
        }

        // 6. 用检测中心作为观测。漏检时 detected=false，Tracker 不使用 center。
        cv::Point2f filtered;
        cv::Point2f predicted;
        bool tracking = tracker.update(center, detected, dt, filtered, predicted);
        if (tracking) {
            cv::circle(result, filtered, 5, cv::Scalar(255, 0, 0), -1);
            cv::circle(result, predicted, 8, cv::Scalar(0, 255, 255), 2);
        }

        // 7. 显示距离和状态。漏检时距离重新为 --，不显示旧距离。
        std::string statusText = "Waiting";
        if (tracking) {
            if (detected) {
                statusText = "Tracking";
            } else {
                statusText = "Predict only";
            }
        }
        cv::putText(result, distanceText, cv::Point(20, 40),
                    cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 255, 255), 2);
        cv::putText(result, statusText, cv::Point(20, 75),
                    cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 255), 2);
        cv::imshow("Task6", result);

        if (cv::waitKey(delay) == 27) {
            break;
        }
    }
    cv::destroyAllWindows();
    return 0;
}
