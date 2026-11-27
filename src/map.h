#ifndef MAP_H
#define MAP_H

#include "player.h"

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define OBSTACLE_CHANCE_PERCENT 20
#define REQUIRED_WRAPS_FOR_PORTAL 3
#define BASE_GOLD_PER_FLOOR 15
#define STEP_STAMINA_COST 1
#define FLOOR_STAMINA_COST 5
#define FLOOR_TIME_COST 1
#define ROLL_PERCENT_MAX 100
#define MIN_EMPTY_CELLS 3

#define CELL_EMPTY '.'
#define CELL_TREE 'T'
#define CELL_ROCK 'R'
#define CELL_HERO '@'
#define CELL_CAMPFIRE '^'
#define CELL_PORTAL 'P'

enum MoveDir {
    MOVE_NONE = 0,
    MOVE_UP,
    MOVE_DOWN,
    MOVE_LEFT,
    MOVE_RIGHT,
    MOVE_QUIT
};

struct Map {
    char** grid;
    int width;
    int height;
    int floor;
};

struct Map* create_map(int height, int width, int floor);
void destroy_map(struct Map** map);
void generate_forest_floor(struct Map* map, struct Player* player);
void spawn_portal_if_ready(struct Map* map, const struct Player* player, int wraps, int* portal_spawned);
void render_adventure_hud(const struct Player* player, const struct Map* map, int day, int hour, int wraps, int portal_spawned);
void run_adventure(struct Player* player, int* day, int* hour);

#endif