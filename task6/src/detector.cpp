#include "detector.hpp"
#include "armor.hpp"
#include "light.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>

std::vector<armor_detection> Detector::detect(const cv::Mat &frame, const std::string &targetColor,
                                              int minBrightness, int colorThreshold) {
    // 每次调用只处理一帧。局部列表重新创建，不混入上一帧的数据。
    std::vector<armor_detection> detections;
    std::vector<Light> lights;

    // 空图像没有可拆分的通道，直接返回空检测列表。
    if (frame.empty()) {
        return detections;
    }

    // 1. 颜色掩膜：OpenCV 默认按 B、G、R 排列三个通道。
    cv::Mat channels[3];
    cv::split(frame, channels);

    cv::Mat blueDifference;
    cv::Mat redDifference;
    cv::subtract(channels[0], channels[2], blueDifference);
    cv::subtract(channels[2], channels[0], redDifference);

    cv::Mat blueMask;
    cv::Mat redMask;
    // inRange 包含下限，因此 +1 对应差值严格大于 colorThreshold。
    cv::inRange(blueDifference, cv::Scalar(colorThreshold + 1), cv::Scalar(255), blueMask);
    cv::inRange(redDifference, cv::Scalar(colorThreshold + 1), cv::Scalar(255), redMask);

    // 2. 亮度掩膜：三个通道都达到门槛时为白色，用来寻找明亮灯芯。
    cv::Mat mask;
    cv::inRange(frame, cv::Scalar(minBrightness, minBrightness, minBrightness),
                cv::Scalar(255, 255, 255), mask);

    // 3. 寻找外轮廓，排除面积过小的候选。
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    double minArea = 25;
    std::vector<std::vector<cv::Point>> filteredContours;
    for (std::size_t i = 0; i < contours.size(); i++) {
        double area = cv::contourArea(contours[i]);
        if (area < minArea) {
            continue;
        }
        filteredContours.push_back(contours[i]);
    }

    // 4. 单根灯条筛选：长宽比、倾斜程度和颜色均合格后，保存为 Light。
    for (std::size_t i = 0; i < filteredContours.size(); i++) {
        cv::RotatedRect rect = cv::minAreaRect(filteredContours[i]);
        double length = std::max(rect.size.width, rect.size.height);
        double width = std::min(rect.size.width, rect.size.height);

        if (width <= 0) {
            continue;
        }
        double ratio = length / width;
        if (ratio < 2.0 || ratio > 15.0) {
            continue;
        }

        // 4.1 从两条相邻边中找长边，并统一使其朝向图像上方。
        cv::Point2f vertices[4];
        rect.points(vertices);
        cv::Point2f edge1 = vertices[1] - vertices[0];
        cv::Point2f edge2 = vertices[2] - vertices[1];
        cv::Point2f longEdge = edge1;
        if (cv::norm(edge2) > cv::norm(edge1)) {
            longEdge = edge2;
        }
        if (longEdge.y > 0) {
            longEdge = -longEdge;
        }

        // 相对竖直向上的方向角，单位为度；tilt 只表示倾斜程度。
        double angle = std::atan2(longEdge.x, -longEdge.y) * 180.0 / CV_PI;
        double tilt = std::abs(angle);
        if (tilt > 60.0) {
            continue;
        }

        // 4.2 扩大旋转采样框，统计白色灯芯附近的红蓝光。
        // 短边扩大到 3 倍，长边扩大到 1.1 倍，保留原矩形的方向。
        cv::RotatedRect sampleRect = rect;
        if (sampleRect.size.width < sampleRect.size.height) {
            sampleRect.size.width *= 3.0f;
            sampleRect.size.height *= 1.1f;
        } else {
            sampleRect.size.width *= 1.1f;
            sampleRect.size.height *= 3.0f;
        }

        // 水平外框与图像范围取交集，防止截取 blueMask、redMask 时越界。
        cv::Rect colorRegion = sampleRect.boundingRect();
        colorRegion = colorRegion & cv::Rect(0, 0, frame.cols, frame.rows);
        if (colorRegion.empty()) {
            continue;
        }

        // 顶点原本属于整张图；减去局部区域左上角，转换为局部坐标。
        cv::Point2f sampleVertices[4];
        sampleRect.points(sampleVertices);
        std::vector<cv::Point> polygon;
        for (int k = 0; k < 4; k++) {
            int x = cvRound(sampleVertices[k].x) - colorRegion.x;
            int y = cvRound(sampleVertices[k].y) - colorRegion.y;
            polygon.push_back(cv::Point(x, y));
        }

        // 只将旋转矩形内部填白，不把水平外框多出的角落纳入统计。
        cv::Mat sampleMask(colorRegion.size(), CV_8UC1, cv::Scalar(0));
        cv::fillConvexPoly(sampleMask, polygon, cv::Scalar(255));
        cv::Mat selectedBlue;
        cv::Mat selectedRed;
        cv::bitwise_and(blueMask(colorRegion), sampleMask, selectedBlue);
        cv::bitwise_and(redMask(colorRegion), sampleMask, selectedRed);

        // 4.3 数白色像素。颜色证据不足或红蓝比例接近时，保持 Unknown。
        int blueCount = cv::countNonZero(selectedBlue);
        int redCount = cv::countNonZero(selectedRed);
        int colorCount = blueCount + redCount;
        std::string colorName = "Unknown";
        if (colorCount >= 5) {
            double blueShare = 1.0 * blueCount / colorCount;
            if (blueShare >= 0.6) {
                colorName = "Blue";
            } else if (blueShare <= 0.4) {
                colorName = "Red";
            }
        }
        if (colorName == "Unknown" || colorName != targetColor) {
            continue;
        }

        // 本轮 light 的副本存入列表；后续配对使用列表内的对象。
        Light light(rect.center.x, rect.center.y, length, width, angle);
        light.setColor(colorName);
        lights.push_back(light);
    }

    // 5. 两两配对。j 从 i+1 开始，避免与自身配对及重复组合。
    for (std::size_t i = 0; i < lights.size(); i++) {
        for (std::size_t j = i + 1; j < lights.size(); j++) {
            Armor armor(lights[i], lights[j]);
            if (!armor.isParallel(22.0)) {
                continue;
            }

            // 5.1 检查长度相似度：短灯条至少达到长灯条的 60%。
            double shorterLength = std::min(lights[i].getLength(), lights[j].getLength());
            double longerLength = std::max(lights[i].getLength(), lights[j].getLength());
            if (longerLength <= 1e-6) {
                continue;
            }
            double lengthSimilarity = shorterLength / longerLength;
            if (lengthSimilarity < 0.6) {
                continue;
            }

            // 5.2 从保存的角度恢复朝上的单位方向，供投影和端点计算使用。
            double angleI = lights[i].getangle() * CV_PI / 180.0;
            double angleJ = lights[j].getangle() * CV_PI / 180.0;
            cv::Point2f directionI(std::sin(angleI), -std::cos(angleI));
            cv::Point2f directionJ(std::sin(angleJ), -std::cos(angleJ));

            cv::Point2f directionSum = directionI + directionJ;
            double directionLength = cv::norm(directionSum);
            if (directionLength < 1e-6) {
                continue;
            }
            cv::Point2f lightAxis = directionSum / directionLength;
            cv::Point2f acrossAxis(-lightAxis.y, lightAxis.x);
            cv::Point2f centerI(lights[i].getCenterX(), lights[i].getCenterY());
            cv::Point2f centerJ(lights[j].getCenterX(), lights[j].getCenterY());
            cv::Point2f centerDelta = centerJ - centerI;

            // 5.3 中心连线投影：沿灯条的错位、横跨灯条的间距，单位均为像素。
            double alongGap = std::abs(centerDelta.dot(lightAxis));
            double acrossGap = std::abs(centerDelta.dot(acrossAxis));
            if (acrossGap <= 1e-6) {
                continue;
            }
            double offsetRatio = alongGap / acrossGap;
            if (offsetRatio > 0.4) {
                continue;
            }

            double meanLength = (lights[i].getLength() + lights[j].getLength()) / 2.0;
            if (meanLength <= 1e-6) {
                continue;
            }
            double spacingRatio = acrossGap / meanLength;
            if (spacingRatio < 1.0 || spacingRatio > 4.0) {
                continue;
            }

            // 6. 从中心沿各自长轴移动半根灯条长度，得到上下端点。
            cv::Point2f topI = centerI + directionI * (lights[i].getLength() / 2.0);
            cv::Point2f bottomI = centerI - directionI * (lights[i].getLength() / 2.0);
            cv::Point2f topJ = centerJ + directionJ * (lights[j].getLength() / 2.0);
            cv::Point2f bottomJ = centerJ - directionJ * (lights[j].getLength() / 2.0);

            armor_detection detection;
            detection.center = cv::Point2f(armor.getCenterX(), armor.getCenterY());
            // 按中心横坐标确定左右，统一端点顺序，便于与 PnP 模型点对应。
            if (centerI.x < centerJ.x) {
                detection.imagePoints = {topI, topJ, bottomJ, bottomI};
            } else {
                detection.imagePoints = {topJ, topI, bottomI, bottomJ};
            }
            detections.push_back(detection);
        }
    }

    // 返回当前帧所有通过筛选的候选装甲板；没有结果时返回空列表。
    return detections;
}
