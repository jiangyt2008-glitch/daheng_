#ifndef _WIN32
#define _POSIX_C_SOURCE 199309L
#include <sys/stat.h>
#define MKDIR(p) mkdir((p), 0777)
#else
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#endif

#include "camera.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#define SLEEP_MS(ms) Sleep(ms)
#else
#include <time.h>
static void sleep_ms_impl(long ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}
#define SLEEP_MS(ms) sleep_ms_impl(ms)
#endif

static volatile int g_stop = 0;
static volatile int g_frame_count = 0;
static int g_saved = 0;
static int g_save_limit = 0;
static char g_save_dir[256];

/* 把一帧存成 pgm（P5，8 位灰度），用普通看图软件就能打开 */
static void save_pgm(const GX_FRAME_CALLBACK_PARAM *frame, int index)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/frame_%04d.pgm", g_save_dir, index);

    FILE *fp = fopen(path, "wb");
    if (!fp) {
        fprintf(stderr, "[camera] 存图失败: %s\n", path);
        return;
    }

    fprintf(fp, "P5\n%u %u\n255\n", frame->nWidth, frame->nHeight);
    fwrite(frame->pImgBuf, 1, (size_t)frame->nWidth * frame->nHeight, fp);
    fclose(fp);
}

/* 采集回调：SDK 每来一帧调一次 */
static void GX_STDC on_frame(GX_FRAME_CALLBACK_PARAM *frame)
{
    if (frame->status != GX_FRAME_STATUS_SUCCESS) {
        return;
    }

    ++g_frame_count;

    if (g_saved < g_save_limit) {
        save_pgm(frame, g_saved);
        ++g_saved;

        // 第一帧打一下基本信息，方便确认分辨率、像素格式
        if (g_saved == 1) {
            printf("[camera] 第一帧: %u x %u, pixel_format=%lld\n",
                   frame->nWidth, frame->nHeight,
                   (long long)frame->nPixelFormat);
        }
    }

    if (g_saved >= g_save_limit && !g_stop) {
        g_stop = 1;   // 存够了就通知主线程收工
    }
}

static void print_status(const char *what, GX_STATUS status, int *err)
{
    if (status != GX_STATUS_SUCCESS) {
        printf("[camera] %s 失败，status = %d\n", what, (int)status);
        ++(*err);
    }
}

int camera_open(GX_DEV_HANDLE *dev, const camera_config_t *cfg)
{
    GX_STATUS status = GXInitLib();
    if (status != GX_STATUS_SUCCESS) {
        printf("[camera] GXInitLib 失败，status = %d\n", (int)status);
        return -1;
    }

    uint32_t device_num = 0;
    status = GXUpdateDeviceList(&device_num, 1000);
    if (status != GX_STATUS_SUCCESS) {
        printf("[camera] 枚举设备失败，status = %d\n", (int)status);
        GXCloseLib();
        return -1;
    }

    printf("[camera] 找到 %u 台设备\n", device_num);
    if (device_num == 0) {
        GXCloseLib();
        return -1;
    }

    GX_OPEN_PARAM open_param;
    open_param.accessMode = GX_ACCESS_EXCLUSIVE;
    open_param.openMode = GX_OPEN_INDEX;
    open_param.pszContent = (char *)cfg->device_index;

    status = GXOpenDevice(&open_param, dev);
    if (status != GX_STATUS_SUCCESS) {
        printf("[camera] 打开设备 %s 失败，status = %d\n",
               cfg->device_index, (int)status);
        GXCloseLib();
        return -1;
    }

    printf("[camera] 已打开设备 %s\n", cfg->device_index);
    return 0;
}

void camera_apply_config(GX_DEV_HANDLE dev, const camera_config_t *cfg)
{
    int err = 0;

    // 连续采集模式
    print_status("设置采集模式",
                 GXSetEnum(dev, GX_ENUM_ACQUISITION_MODE, GX_ACQ_MODE_CONTINUOUS), &err);

    // 曝光时间
    print_status("设置曝光",
                 GXSetFloat(dev, GX_FLOAT_EXPOSURE_TIME, (double)cfg->exposure_us), &err);

    // 增益
    print_status("设置增益",
                 GXSetFloat(dev, GX_FLOAT_GAIN, (double)cfg->gain_db), &err);

    // 帧率：先允许手动帧率，再设值
    print_status("启用帧率控制",
                 GXSetEnum(dev, GX_ENUM_ACQUISITION_FRAME_RATE_MODE,
                           GX_ACQUISITION_FRAME_RATE_MODE_ON), &err);
    print_status("设置帧率",
                 GXSetFloat(dev, GX_FLOAT_ACQUISITION_FRAME_RATE, (double)cfg->frame_rate), &err);

    // 像素格式尽量用 8 位灰度，存出来的 pgm 直接能看
    print_status("设置像素格式",
                 GXSetEnum(dev, GX_ENUM_PIXEL_FORMAT, GX_PIXEL_FORMAT_MONO8), &err);

    // 读回来确认一下真的生效了
    double exposure = 0.0;
    double gain = 0.0;
    double fps = 0.0;
    GXGetFloat(dev, GX_FLOAT_EXPOSURE_TIME, &exposure);
    GXGetFloat(dev, GX_FLOAT_GAIN, &gain);
    GXGetFloat(dev, GX_FLOAT_ACQUISITION_FRAME_RATE, &fps);

    printf("[camera] 当前参数: exposure = %.0f us, gain = %.2f dB, fps = %.2f\n",
           exposure, gain, fps);

    if (err > 0) {
        printf("[camera] 有 %d 项参数没设上，检查 yaml 里的值是否超出相机范围\n", err);
    }
}

int camera_start(GX_DEV_HANDLE dev, const camera_config_t *cfg)
{
    g_stop = 0;
    g_frame_count = 0;
    g_saved = 0;
    g_save_limit = cfg->save_frames;

    snprintf(g_save_dir, sizeof(g_save_dir), "%s", cfg->save_dir);
    if (MKDIR(g_save_dir) != 0) {
        // 目录已存在也算正常，存图时再报错
    }

    GX_STATUS status = GXRegisterCaptureCallback(dev, NULL, on_frame);
    if (status != GX_STATUS_SUCCESS) {
        printf("[camera] 注册回调失败，status = %d\n", (int)status);
        return -1;
    }

    status = GXSendCommand(dev, GX_COMMAND_ACQUISITION_START);
    if (status != GX_STATUS_SUCCESS) {
        printf("[camera] 开始采集失败，status = %d\n", (int)status);
        GXUnregisterCaptureCallback(dev);
        return -1;
    }

    printf("[camera] 开始连续采集\n");
    return 0;
}

void camera_wait(GX_DEV_HANDLE dev, const camera_config_t *cfg)
{
    (void)dev;

    // 按秒数跑，或者存够帧数提前结束
    for (int i = 0; i < cfg->run_seconds * 10; ++i) {
        if (g_stop) {
            break;
        }
        SLEEP_MS(100);
    }

    printf("[camera] 采集结束，共收到 %d 帧，保存 %d 帧到 %s\n",
           g_frame_count, g_saved, g_save_dir);
}

int camera_stop(GX_DEV_HANDLE dev)
{
    GX_STATUS status = GXSendCommand(dev, GX_COMMAND_ACQUISITION_STOP);
    if (status != GX_STATUS_SUCCESS) {
        printf("[camera] 停止采集失败，status = %d\n", (int)status);
    }

    GXUnregisterCaptureCallback(dev);
    return 0;
}

void camera_close(GX_DEV_HANDLE dev)
{
    GXCloseDevice(dev);
    GXCloseLib();
    printf("[camera] 设备已关闭\n");
}
