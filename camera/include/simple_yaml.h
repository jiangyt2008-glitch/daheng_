#ifndef SIMPLE_YAML_H
#define SIMPLE_YAML_H

/*
 * 一个够用的极简 yaml 读取器：
 *   只支持 "键: 值" 这种一层结构、'#' 注释、行尾空格。
 *   相机配置就这几项，没必要为它引入 libyaml。
 *
 * 用法：
 *   yaml_t *y = yaml_load("config/camera.yaml");
 *   int v = yaml_get_int(y, "exposure_time", 20000);
 *   yaml_free(y);
 */

typedef struct yaml_s yaml_t;

yaml_t *yaml_load(const char *path);
void yaml_free(yaml_t *y);

/* 取不到或者格式不对时返回默认值 */
int yaml_get_int(const yaml_t *y, const char *key, int def);
float yaml_get_float(const yaml_t *y, const char *key, float def);
const char *yaml_get_string(const yaml_t *y, const char *key, const char *def);

#endif
