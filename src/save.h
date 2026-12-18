#ifndef SAVE_H
#define SAVE_H

#include "player.h"

int save_game(const char* filename, const struct Player* player, int day, int hour, double session_elapsed);
int load_game(const char* filename, struct Player** player, int* day, int* hour);

#endif