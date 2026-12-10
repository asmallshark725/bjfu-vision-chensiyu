# 配套视频与标定来源

沿用 Task4 的同济课程示例：`TongjiSuperPower/sp_vision_tutorial_26`，固定版本 `2bb6179ef9900bd1e5e815c287994d7357e62fe4`。

在仓库根目录下载：

```bash
curl --fail --location \
  "https://raw.githubusercontent.com/TongjiSuperPower/sp_vision_tutorial_26/2bb6179ef9900bd1e5e815c287994d7357e62fe4/lecture4/class/video.avi" \
  --output task6/data/video.avi
sha256sum task6/data/video.avi
```

预期 SHA256：`70d04ce4a73197ee1d5e0e771c148f8f883866bc8a3a9dee86125dffde06533b`。

视频为 1280×1024、30 FPS、752 帧，约 55 MB。原视频由 `.gitignore` 忽略，不重复放入 Git。本机已有文件为 `/mnt/e/robomaster/school_training/hello_armor/video.avi`。

相机内参、畸变系数、两灯条中心线间距 0.135 m、灯条长度 0.056 m 来自该版本 `lecture4/class/src/main.cpp`。本程序将其保存在 `src/pnp_solver.cpp`，只用于匹配的相机和图像几何。

完整来源和标定数值见 [sources.json](sources.json)，原素材 MIT 许可证见 [LICENSE](LICENSE)。
