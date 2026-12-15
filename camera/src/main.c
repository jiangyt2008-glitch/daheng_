/*
 * 大恒相机连续采集示例
 *
 * 流程：读 yaml -> 打开相机 -> 按 yaml 改参数 -> 连续采集 -> 存若干帧 pgm -> 关闭
 *
 * 用法：
 *   ./daheng_camera                 # 默认读 config/camera.yaml
 *   ./daheng_camera 别的配置.yaml
 */

#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "camera.h"
#include "simple_yaml.h"

static camera_config_t load_config(const char *path)
{
    camera_config_t cfg;
    cfg.device_index = "1";
    cfg.exposure_us  = 20000;
    cfg.gain_db      = 0.0f;
    cfg.frame_rate   = 10.0f;
    cfg.run_seconds  = 5;
    cfg.save_frames  = 10;
    cfg.save_dir     = "frames";

    yaml_t *y = yaml_load(path);
    if (!y) {
        printf("[config] 读不到 %s，用默认值\n", path);
        return cfg;
    }

    cfg.device_index = yaml_get_string(y, "device_index", cfg.device_index);
    cfg.exposure_us  = yaml_get_int(y, "exposure_time", cfg.exposure_us);
    cfg.gain_db      = yaml_get_float(y, "gain", cfg.gain_db);
    cfg.frame_rate   = yaml_get_float(y, "frame_rate", cfg.frame_rate);
    cfg.run_seconds  = yaml_get_int(y, "run_seconds", cfg.run_seconds);
    cfg.save_frames  = yaml_get_int(y, "save_frames", cfg.save_frames);
    cfg.save_dir     = yaml_get_string(y, "save_dir", cfg.save_dir);

    // simple_yaml 里的字符串指向 yaml_t 内部，这里要先拷贝出来
    static char device_index[64];
    static char save_dir[256];
    snprintf(device_index, sizeof(device_index), "%s", cfg.device_index);
    snprintf(save_dir, sizeof(save_dir), "%s", cfg.save_dir);
    cfg.device_index = device_index;
    cfg.save_dir = save_dir;

    yaml_free(y);
    return cfg;
}

int main(int argc, char **argv)
{
#ifdef _WIN32
    // 源码是 UTF-8，把控制台也切到 UTF-8，中文才不乱码
    SetConsoleOutputCP(65001);
#endif

    const char *config_path = (argc > 1) ? argv[1] : "config/camera.yaml";

    camera_config_t cfg = load_config(config_path);
    printf("[config] 使用配置: %s\n", config_path);
    printf("[config] exposure = %d us, gain = %.2f dB, fps = %.2f, run = %d s, save = %d 帧\n",
           cfg.exposure_us, cfg.gain_db, cfg.frame_rate, cfg.run_seconds, cfg.save_frames);

    GX_DEV_HANDLE dev = NULL;
    if (camera_open(&dev, &cfg) != 0) {
        printf("[main] 没有可用相机，退出\n");
        return 1;
    }

    camera_apply_config(dev, &cfg);

    if (camera_start(dev, &cfg) != 0) {
        camera_close(dev);
        return 1;
    }

    camera_wait(dev, &cfg);
    camera_stop(dev);
    camera_close(dev);

    return 0;
}
