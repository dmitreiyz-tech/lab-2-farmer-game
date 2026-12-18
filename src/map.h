#ifndef MAP_H
#define MAP_H

#include "player.h"
#include "entity.h"
#include "floor_log.h"

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define OBSTACLE_CHANCE_PERCENT 15
#define REQUIRED_WRAPS_FOR_PORTAL 3
#define BASE_GOLD_PER_FLOOR 15
#define STEP_STAMINA_COST 1
#define ACTION_STAMINA_COST 2
#define FLOOR_STAMINA_COST 5
#define FLOOR_TIME_COST 1
#define ROLL_PERCENT_MAX 100
#define MIN_EMPTY_CELLS 4

#define CELL_EMPTY '.'
#define CELL_WALL '#'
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
void render_adventure_hud(const struct Player* player, const struct Map* map, const struct Entity* entities, int entity_count, int day, int hour, int wraps, int portal_spawned, const char* last_event);
void run_adventure(struct Player* player, int* day, int* hour, const char item_names[TOTAL_ITEMS][NAME_LEN]);

#endif