#include <opencv2/opencv.hpp>

#include <vector>

// Week7：用卡尔曼滤波跟踪带噪声的鼠标测量。
// 状态顺序固定为 [x, y, vx, vy]；观测顺序为 [x, y]。
// 位置单位为像素，速度单位为像素/秒，时间间隔 dt 的单位为秒。

// 鼠标移动时，更新 main() 中的 mousePosition。
// userdata 是注册回调时传入的对象地址；position 指向原来的对象，不是坐标副本。
void onMouse(int event, int x, int y, int flags, void* userdata) {
    if (event == cv::EVENT_MOUSEMOVE) {
        cv::Point2f* position = static_cast<cv::Point2f*>(userdata);
        position->x = x;
        position->y = y;
    }
}

int main() {
    // 1. 创建画布和历史轨迹。容器放在循环外，才能保留前面各轮的坐标。
    cv::Mat canvas(600, 800, CV_8UC3, cv::Scalar(0, 0, 0));
    std::vector<cv::Point2f> measurementTrail;
    std::vector<cv::Point2f> filteredTrail;
    std::vector<cv::Point2f> predictedTrail;

    // 程序启动时先取窗口中央；之后由鼠标回调更新这个坐标。
    cv::Point2f mousePosition(canvas.cols / 2.0f, canvas.rows / 2.0f);

    // 2. 配置滤波器：4 个状态分量，2 个观测分量。
    // 对象只创建一次，以便在各轮之间保存状态估计及其不确定性。
    cv::KalmanFilter kalman(4, 2);
    float dt = 0.02f;  // 初始化用的时间间隔，进入循环后改为实测值。

    // 初始状态：位置在窗口中央，速度暂定为零。
    // statePost 保存当前状态估计，后续由 correct() 更新。
    kalman.statePost = (cv::Mat_<float>(4, 1) <<
        mousePosition.x,
        mousePosition.y,
        0.0f,
        0.0f
    );

    // F：短时间匀速模型。每行依次计算新的 x、y、vx、vy。
    // x' = x + vx * dt，y' = y + vy * dt，速度保持原估计值。
    kalman.transitionMatrix = (cv::Mat_<float>(4, 4) <<
        1, 0, dt, 0,
        0, 1, 0, dt,
        0, 0, 1, 0,
        0, 0, 0, 1
    );

    // H：从四维状态中取出 x、y，作为预计观测值，与本轮测量比较。
    kalman.measurementMatrix = (cv::Mat_<float>(2, 4) <<
        1, 0, 0, 0,
        0, 1, 0, 0
    );

    // R：滤波器假设的测量噪声协方差。对角线是方差，不是标准差。
    // 当前实验设为 100，即假设标准差为 10 px。
    // 实际添加的噪声标准差仍为下方的 5 px，两者有意不同，用于参数对照。
    kalman.measurementNoiseCov = (cv::Mat_<float>(2, 2) <<
        100.0f, 0.0f,
        0.0f, 100.0f
    );

    // Q：每步预测新增的过程噪声协方差，用于描述模型未解释的运动变化。
    // 对角线按 x、y、vx、vy 排列；非对角线为零表示这些新增误差暂设为互不相关。
    // 这组数值是当前实验的离散模型设定，不是根据鼠标数据标定得到的参数。
    kalman.processNoiseCov = (cv::Mat_<float>(4, 4) <<
        0.01f, 0.0f,  0.0f,   0.0f,
        0.0f,  0.01f, 0.0f,   0.0f,
        0.0f,  0.0f,  100.0f,   0.0f,
        0.0f,  0.0f,  0.0f,   100.0f
    );

    // P：初始状态估计的误差协方差，表示对初始位置和速度有多大把握。
    // 位置标准差为 100 px，速度标准差为 200 px/s；后续 P 会随滤波过程更新。
    kalman.errorCovPost = (cv::Mat_<float>(4, 4) <<
        10000.0f, 0.0f,     0.0f,     0.0f,
        0.0f,     10000.0f, 0.0f,     0.0f,
        0.0f,     0.0f,     40000.0f, 0.0f,
        0.0f,     0.0f,     0.0f,     40000.0f
    );

    // 3. 先创建窗口，再登记回调；第三个参数把坐标对象的地址交给回调。
    cv::imshow("Mouse Tracking", canvas);
    cv::setMouseCallback("Mouse Tracking", onMouse, &mousePosition);

    // 固定种子便于重复实验；生成器只创建一次，每轮分别生成横、纵方向的噪声。
    cv::RNG rng(12345);
    float noiseStdDev = 5.0f;  // 实际添加噪声的标准差，对应方差为 25 px²。
    int64 previousTick = cv::getTickCount();

    while (true) {
        // 4. 计算两轮之间实测的秒数，包含上一轮绘图、等待和事件处理的耗时。
        int64 currentTick = cv::getTickCount();
        dt = static_cast<float>(
            (currentTick - previousTick) / cv::getTickFrequency()
        );
        previousTick = currentTick;

        // 初始化矩阵时复制的是 dt 当时的值，因此计算新 dt 后需要写回这两处。
        kalman.transitionMatrix.at<float>(0, 2) = dt;
        kalman.transitionMatrix.at<float>(1, 3) = dt;
        canvas.setTo(cv::Scalar(0, 0, 0));

        // 5. 模拟含噪测量。gaussian() 生成均值为零、指定标准差的随机数。
        // 新建 noisyPosition 保存测量值，mousePosition 继续作为原始位置参照。
        float noiseX = static_cast<float>(rng.gaussian(noiseStdDev));
        float noiseY = static_cast<float>(rng.gaussian(noiseStdDev));
        cv::Point2f noisyPosition(
            mousePosition.x + noiseX,
            mousePosition.y + noiseY
        );

        // 6. 每轮先预测到本轮时刻，再用本轮含噪测量更新状态。
        // predict() 使用 F、Q 和原有估计；correct() 使用 H、R 计算增益 K 并更新。
        kalman.predict();
        cv::Mat measurement = (cv::Mat_<float>(2, 1) <<
            noisyPosition.x,
            noisyPosition.y
        );
        cv::Mat estimated = kalman.correct(measurement);

        // 更新结果仍按 [x, y, vx, vy] 排列。at<float>(行, 列) 读取指定分量。
        cv::Point2f filteredPosition(
            estimated.at<float>(0, 0),
            estimated.at<float>(1, 0)
        );
        float vx = estimated.at<float>(2, 0);
        float vy = estimated.at<float>(3, 0);

        // 假设下一轮间隔与本轮相近，按匀速模型预测经过 dt 秒后的位置。
        // 这里仅为显示计算坐标，不额外调用 predict() 推进滤波器内部状态。
        cv::Point2f predictedPosition(
            filteredPosition.x + vx * dt,
            filteredPosition.y + vy * dt
        );

        // 7. 每组轨迹每轮各加入一个点，超过 200 个点时删除最旧的点。
        measurementTrail.push_back(noisyPosition);
        filteredTrail.push_back(filteredPosition);
        predictedTrail.push_back(predictedPosition);
        if (measurementTrail.size() > 200) {
            measurementTrail.erase(measurementTrail.begin());
            filteredTrail.erase(filteredTrail.begin());
            predictedTrail.erase(predictedTrail.begin());
        }

        // 8. 清空画布后，依据历史坐标重新绘制轨迹。i 从 1 开始，以便连接 i-1 和 i。
        for (std::size_t i = 1; i < measurementTrail.size(); ++i) {
            cv::line(canvas, measurementTrail[i - 1], measurementTrail[i],
                     cv::Scalar(0, 0, 255), 1);
            cv::line(canvas, filteredTrail[i - 1], filteredTrail[i],
                     cv::Scalar(255, 0, 0), 1);
            cv::line(canvas, predictedTrail[i - 1], predictedTrail[i],
                     cv::Scalar(0, 255, 255), 1);
        }

        // 最后绘制当前点，让标记显示在轨迹上方。OpenCV 的颜色顺序为 B、G、R。
        // 绿色：原始鼠标位置；红色：含噪测量；蓝色：当前估计；黄色空心圈：未来预测。
        cv::circle(canvas, mousePosition, 5, cv::Scalar(0, 255, 0), -1);
        cv::circle(canvas, noisyPosition, 3, cv::Scalar(0, 0, 255), -1);
        cv::circle(canvas, filteredPosition, 4, cv::Scalar(255, 0, 0), -1);
        cv::circle(canvas, predictedPosition, 7, cv::Scalar(0, 255, 255), 2);
        cv::imshow("Mouse Tracking", canvas);

        // waitKey() 处理鼠标和键盘等窗口事件；20 是等待设置，不代表整轮恰好 20 ms。
        int key = cv::waitKey(20);
        if (key == 27) {  // Esc 键的键码为 27。
            break;
        }
    }

    return 0;
}
