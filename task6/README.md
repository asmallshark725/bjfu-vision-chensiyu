# Task6：识别、解算与预测综合作业

把 Task4 的装甲板检测和 PnP，与 Task5 的卡尔曼滤波接起来。学校任务书中的综合任务建议目录叫 `final`，本仓库沿用学习时约定的 `task6`。

## 编译与运行

依赖 C++17、CMake 3.16 以上、OpenCV 4。使用 WSL 时，需要能显示 OpenCV 窗口。

在仓库根目录执行：

```bash
cmake -S task6 -B task6/build
cmake --build task6/build
./task6/build/armor_tracking
```

按 Esc 退出。视频路径写在 `main.cpp` 开头，默认沿用 Task4 的文件：

```text
/mnt/e/robomaster/school_training/hello_armor/video.avi
```

换电脑时按照 [素材说明](data/README.md) 下载，再修改 `videoPath` 并重新编译。

## 代码结构

```text
task6/
├── CMakeLists.txt
├── main.cpp                 读视频、调用三个模块、画结果
├── include/
│   ├── armor_detection.hpp  保存中心和四个端点
│   ├── detector.hpp
│   ├── light.hpp
│   ├── armor.hpp
│   ├── pnp_solver.hpp
│   └── tracker.hpp
├── src/                     对应类的实现
├── data/                    原视频和标定的来源说明
└── results/                 新版运行后的效果记录
```

## 三个模块的作用

| 模块 | 输入 | 输出 |
| --- | --- | --- |
| Detector | 当前帧、目标颜色、亮度和色差门槛 | 装甲板中心与四个端点 |
| PnPSolver | 当前装甲板四个端点 | rvec、tvec，供主程序计算距离 |
| Tracker | 当前中心、是否检测成功、dt | 滤波中心、下一帧预测点，以及是否仍在跟踪 |

主循环按这个顺序执行：读取一帧 → 检测 → 画框 → PnP 测距 → 卡尔曼滤波和预测 → 显示。

## 与以前学过的内容对应

- **检测**：保留 Task4 的掩膜、轮廓、旋转矩形、旋转颜色采样、灯条筛选与配对流程。端点顺序为左上、右上、右下、左下。
- **PnP**：相机内参、畸变系数和四个模型点放进构造函数，只初始化一次。`solve()` 里调用 `cv::solvePnP()`；主程序用 `cv::norm(tvec)` 计算距离。
- **滤波**：保留 Task5 的 `[x,y,vx,vy]` 状态、`[x,y]` 观测、固定 Q 和 R，以及 `predict()`、`correct()`。
- **预测**：仍然用“位置 + 速度 × dt”计算下一帧位置，不额外调用一次 `predict()`。
- **时间**：视频的 `dt = 1 / FPS`；课程视频是 30 FPS。它与鼠标实验测量循环耗时的做法不同，因为视频各帧的采样间隔已经确定。

## 参数放在哪里

| 位置 | 参数 |
| --- | --- |
| `main.cpp` | 视频路径、目标颜色 Red、亮度 200、色差 50 |
| `src/detector.cpp` | 面积、长宽比、角度、错位和间距等筛选门槛，沿用 Task4 |
| `src/pnp_solver.cpp` | 相机内参、畸变系数、宽 0.135 m、高 0.056 m 的模型 |
| `src/tracker.cpp` | Q、R、初始 P 和连续漏检门槛 |

Tracker 沿用 Task5 默认矩阵：Q 对角线为 `[0.01,0.01,100,100]`，R 对角线为 `[100,100]`；初始 P 对角线为 `[10000,10000,40000,40000]`。这些是学习时采用的经验参数，没有额外标定或引入加速度噪声模型。

第一次检测到目标时，从实际中心、零速度开始估计。漏检时只预测，不填假的 `(0,0)`；连续漏检超过 10 帧后等待重新初始化。

## 画面含义

- 绿色框和 0～3 编号：识别到的装甲板与四个端点。
- 红点：检测中心，也就是滤波器的测量。
- 蓝点：当前滤波估计。
- 黄色空心圈：下一帧预测位置。
- Distance：相机光心到装甲板模型中心的直线距离，单位米。
- Tracking / Predict only / Waiting：有检测、仅预测、等待检测。

## 作业范围与效果记录

本版先针对已有课程视频中的单块装甲板，直接取 `detections[0]`。多候选时没有身份关联，因此不保证始终跟着同一块装甲板。相机参数仅用于配套课程视频；输入不是原始 1280×1024 时，程序跳过 PnP。更换相机、裁剪或物理尺寸时仍需修改对应参数。

本次按要求仅修改代码，没有编译或运行新版。旧版程序生成的 GIF、视频、统计与测试代码已移出本作业目录，避免与新版结果混用。待自行运行观察后，将新版录屏 GIF 放入 `results/`，再补充效果图和实际观察。

素材与标定来源见 [data/README.md](data/README.md) 和 [data/sources.json](data/sources.json)，保留原素材 [MIT 许可证](data/LICENSE)。
