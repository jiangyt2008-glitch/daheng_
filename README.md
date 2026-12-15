# daheng_

感知组任务：大恒相机连续采集 + yaml 参数配置。

## 目录

```
daheng_/
└── camera/
    ├── include/
    │   ├── camera.h         相机封装
    │   └── simple_yaml.h    极简 yaml 读取
    ├── src/
    │   ├── main.c           主流程
    │   ├── camera.c         打开/设参/采集/关闭
    │   └── simple_yaml.c
    ├── config/
    │   └── camera.yaml      相机参数
    ├── CMakeLists.txt
    └── .gitignore
```

## 一、装大恒 SDK

1. 打开大恒官网 https://www.daheng-imaging.com/ ，进“下载中心”，选
   Galaxy 系列 SDK（页面上那排接口 aXPress / 2.5GigE / GigE / USB3.0 / 5GigE /
   10GigE / USB2.0 对应的那个就是全接口版），下 Windows 版。
2. 安装完默认在 `C:\Program Files\Daheng Imaging\GalaxySDK`，
   里面有 `Inc`（头文件）、`APIDll\Win64`（GxIAPI.dll / .lib）。

## 二、编译（Windows）

先装好 CMake（VS 里自带）和 Visual Studio 的 C++ 工具。

在 `daheng_` 目录里：

```
cmake -S camera -B camera/build -G "Visual Studio 17 2022" ^
  -DGALAXY_INCLUDE_DIR="C:/Program Files/Daheng Imaging/GalaxySDK/Inc" ^
  -DGALAXY_LIB_DIR="C:/Program Files/Daheng Imaging/GalaxySDK/APIDll/Win64"

cmake --build camera/build --config Release
```

路径以你机器上实际的为准，SDK 里 `GxIAPI.lib` 在哪一层就写哪一层。

## 三、运行

在 `camera/build/Release` 下：

```
daheng_camera.exe
```

或者指定配置文件：

```
daheng_camera.exe config/camera.yaml
```

终端会打出：找到几台设备、当前曝光/增益/帧率、第一帧的分辨率、
共收到多少帧、保存了多少帧。

照片存在 `frames/` 下，`frame_0000.pgm` 起，普通看图软件能打开。

## 四、参数怎么改

改 `config/camera.yaml`：

```yaml
device_index: "1"
exposure_time: 20000   # 微秒
gain: 0.0              # dB
frame_rate: 10.0
run_seconds: 5
save_frames: 10
save_dir: "frames"
```

改完重新跑，终端里那行“当前参数”就是从相机读回来的实际值，
对不上说明值超范围了，程序会提示哪一项没设上。

## 五、说明

- yaml 解析没引第三方库，`simple_yaml.c` 自己解析“键: 值”，
  只够这个配置用，不追求完整 yaml 语法。
- 没有相机时程序会打印“没有可用相机，退出”，不会崩。
- 采集用回调：每来一帧进一次 `on_frame`，计数、存图、打第一帧信息。
