#include "simple_yaml.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ENTRIES 128

typedef struct {
    char key[64];
    char value[256];
} entry_t;

struct yaml_s {
    entry_t entries[MAX_ENTRIES];
    int count;
};

static char *trim(char *s)
{
    while (*s && isspace((unsigned char)*s)) {
        ++s;
    }
    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) {
        --end;
    }
    *end = '\0';
    return s;
}

yaml_t *yaml_load(const char *path)
{
    FILE *fp = fopen(path, "r");
    if (!fp) {
        fprintf(stderr, "[yaml] 打不开文件: %s\n", path);
        return NULL;
    }

    yaml_t *y = calloc(1, sizeof(yaml_t));
    if (!y) {
        fclose(fp);
        return NULL;
    }

    char line[512];
    while (fgets(line, sizeof(line), fp) && y->count < MAX_ENTRIES) {
        char *s = line;
        char *hash = strchr(s, '#');
        if (hash) {
            *hash = '\0';                  // 去掉注释
        }
        s = trim(s);
        if (*s == '\0') {
            continue;
        }

        char *colon = strchr(s, ':');
        if (!colon) {
            continue;
        }
        *colon = '\0';

        char *key = trim(s);
        char *val = trim(colon + 1);

        // 去掉值两边的引号
        size_t n = strlen(val);
        if (n >= 2 && ((val[0] == '"' && val[n - 1] == '"') ||
                       (val[0] == '\'' && val[n - 1] == '\''))) {
            val[n - 1] = '\0';
            ++val;
        }

        snprintf(y->entries[y->count].key, sizeof(y->entries[0].key), "%s", key);
        snprintf(y->entries[y->count].value, sizeof(y->entries[0].value), "%s", val);
        ++y->count;
    }

    fclose(fp);
    return y;
}

void yaml_free(yaml_t *y)
{
    free(y);
}

static const char *find(const yaml_t *y, const char *key)
{
    if (!y) {
        return NULL;
    }
    for (int i = 0; i < y->count; ++i) {
        if (strcmp(y->entries[i].key, key) == 0) {
            return y->entries[i].value;
        }
    }
    return NULL;
}

int yaml_get_int(const yaml_t *y, const char *key, int def)
{
    const char *v = find(y, key);
    if (!v) {
        return def;
    }
    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v) {
        return def;
    }
    return (int)n;
}

float yaml_get_float(const yaml_t *y, const char *key, float def)
{
    const char *v = find(y, key);
    if (!v) {
        return def;
    }
    char *end = NULL;
    double f = strtod(v, &end);
    if (end == v) {
        return def;
    }
    return (float)f;
}

const char *yaml_get_string(const yaml_t *y, const char *key, const char *def)
{
    const char *v = find(y, key);
    return v ? v : def;
}
