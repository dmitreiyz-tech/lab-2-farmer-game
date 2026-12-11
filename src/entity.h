#ifndef ENTITY_H
#define ENTITY_H

#include "utils.h"

#define ENTITY_DENSITY_PERCENT 18
#define MIN_ENTITIES_PER_FLOOR 4
#define MAX_ENTITIES_PER_FLOOR 40

#define BASE_TREE_HP 10
#define BASE_ROCK_HP 15
#define BASE_MONSTER_HP 14
#define BASE_MONSTER_ATTACK 5
#define BASE_MONSTER_DEFENSE 2
#define BASE_MONSTER_GOLD 12
#define MIMIC_DEPTH_OFFSET 3
#define MIMIC_CHANCE_PERCENT 30
#define CHEST_TREASURE_GOLD 25
#define CHEST_HEAL_AMOUNT 15
#define HEAL_ITEM_HP 20
#define HEAL_ITEM_STAMINA 12
#define LEVEL_SCALING_STEP 0.25
#define ROLL_PERCENT_MAX 100

#define ITEM_WOOD_ID 1
#define ITEM_STONE_ID 2
#define ITEM_APPLE_ID 5
#define ITEM_FERTILIZER_ID 8
#define ITEM_GOLD_ID 9

#define SYM_TREE 'T'
#define SYM_ROCK 'R'
#define SYM_HEAL '+'
#define SYM_MONSTER 'M'
#define SYM_CHEST 'C'

struct Map;
struct Player;

enum EntityType {
    ENT_TREE = 0,
    ENT_ROCK = 1,
    ENT_HEAL = 2,
    ENT_MONSTER = 3,
    ENT_CHEST = 4
};

struct Entity {
    enum EntityType type;
    char symbol;
    int x;
    int y;
    int hp;
    int max_hp;
    int attack;
    int defense;
    int gold_reward;
    int drop_item_id;
    int is_alive;
    int is_mimic;
};

struct Entity* create_entities_array(int count);
void destroy_entities_array(struct Entity** entities);
int populate_floor_entities(struct Map* map, const struct Player* player, int floor_depth, struct Entity** out_entities, int* out_count);
int find_alive_entity_at(const struct Entity* entities, int count, int x, int y);

#endif