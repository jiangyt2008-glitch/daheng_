#ifndef CAMERA_H
#define CAMERA_H

#include <stdint.h>
#include <stdbool.h>

#include "GXDef.h"
/* GXDef.h 里这个枚举只写了 enum 标签没写 typedef 别名，C 下补一下 */
typedef enum GX_WINDOWS_ID GX_WINDOWS_ID;
#include "GxIAPI.h"

/* 从 yaml 读出来的相机参数 */
typedef struct {
    const char *device_index;   // 打开第几台设备，从 "1" 开始
    int exposure_us;            // 曝光时间，微秒
    float gain_db;              // 增益，dB
    float frame_rate;           // 目标帧率
    int run_seconds;            // 连续采集跑多久
    int save_frames;            // 保存前多少帧为 pgm（0 = 不存）
    const char *save_dir;       // 存图的目录
} camera_config_t;

int  camera_open(GX_DEV_HANDLE *dev, const camera_config_t *cfg);
void camera_apply_config(GX_DEV_HANDLE dev, const camera_config_t *cfg);
int  camera_start(GX_DEV_HANDLE dev, const camera_config_t *cfg);
void camera_wait(GX_DEV_HANDLE dev, const camera_config_t *cfg);
int  camera_stop(GX_DEV_HANDLE dev);
void camera_close(GX_DEV_HANDLE dev);

#endif
