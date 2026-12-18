#define _CRT_SECURE_NO_WARNINGS
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "floor_log.h"

#ifdef _WIN32
#include <direct.h>
#define MKDIR_LOGS(dir) _mkdir(dir)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MKDIR_LOGS(dir) mkdir((dir), 0755)
#endif

#define LOG_PATH_LEN 256
#define LOG_TS_LEN 32

static void ensure_logs_dir(void) {
    MKDIR_LOGS("logs");
}

static void sanitize_hero_name(const char* src, char* dst, size_t cap) {
    size_t out = 0;
    for (size_t i = 0; src[i] != '\0' && out + 1 < cap; i++) {
        unsigned char ch = (unsigned char)src[i];
        if (isalnum(ch)) {
            dst[out++] = (char)ch;
        }
        else if (ch == ' ' || ch == '_') {
            dst[out++] = '_';
        }
    }
    dst[out] = '\0';
    if (out == 0) {
        snprintf(dst, cap, "Hero");
    }
}

void floor_log_open(struct FloorLog* log, const struct Player* player, int floor_num, int x, int y) {
    if (log == NULL) {
        return;
    }
    memset(log, 0, sizeof(*log));
    log->start_time = time(NULL);

    ensure_logs_dir();

    char ts[LOG_TS_LEN] = { 0 };
    struct tm* tm_info = localtime(&log->start_time);
    if (tm_info != NULL) {
        strftime(ts, sizeof(ts), "%Y-%m-%d_%H-%M-%S", tm_info);
    }
    else {
        snprintf(ts, sizeof(ts), "0");
    }

    char safe_name[NAME_LEN] = { 0 };
    sanitize_hero_name(player != NULL ? player->name : "Hero", safe_name, sizeof(safe_name));

    char path[LOG_PATH_LEN] = { 0 };
    snprintf(path, sizeof(path), "logs/%s_%s_Этаж%d.txt", ts, safe_name, floor_num);

    log->file = fopen(path, "w");
    if (log->file != NULL) {
        log->enabled = 1;
        fprintf(log->file, "00:00 Появились на клетке (%d, %d)\n", x, y);
        fflush(log->file);
    }
    else {
        printf("Предупреждение: не удалось открыть лог '%s'.\n", path);
    }
}

void floor_log_write(struct FloorLog* log, const char* event_text) {
    if (log == NULL || !log->enabled || log->file == NULL || event_text == NULL) {
        return;
    }
    double elapsed = difftime(time(NULL), log->start_time);
    int sec = elapsed > 0.0 ? (int)elapsed : 0;
    int mm = sec / 60;
    int ss = sec % 60;
    fprintf(log->file, "%02d:%02d %s\n", mm, ss, event_text);
    fflush(log->file);
}

double floor_log_elapsed_sec(const struct FloorLog* log) {
    if (log == NULL) {
        return 0.0;
    }
    double elapsed = difftime(time(NULL), log->start_time);
    return elapsed > 0.0 ? elapsed : 0.0;
}

void floor_log_close(struct FloorLog* log) {
    if (log != NULL && log->file != NULL) {
        fclose(log->file);
        log->file = NULL;
        log->enabled = 0;
    }
}