#ifndef FLOOR_LOG_H
#define FLOOR_LOG_H

#include <stdio.h>
#include <time.h>
#include "player.h"

struct FloorLog {
    FILE* file;
    time_t start_time;
    int enabled;
};

void floor_log_open(struct FloorLog* log, const struct Player* player, int floor_num, int x, int y);
void floor_log_write(struct FloorLog* log, const char* event_text);
double floor_log_elapsed_sec(const struct FloorLog* log);
void floor_log_close(struct FloorLog* log);

#endif