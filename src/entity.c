#include <stdio.h>
#include <stdlib.h>
#include "entity.h"
#include "map.h"
#include "player.h"

static int scaled_stat(int base_val, int depth) {
    double factor = 1.0 + (double)(depth - 1) * LEVEL_SCALING_STEP;
    int val = (int)(base_val * factor);
    return (val < 1) ? 1 : val;
}

static void init_entity_by_type(struct Entity* ent, enum EntityType type, int depth, int x, int y) {
    ent->type = type;
    ent->x = x;
    ent->y = y;
    ent->is_alive = 1;
    ent->is_mimic = 0;

    if (type == ENT_TREE) {
        ent->symbol = SYM_TREE;
        ent->max_hp = scaled_stat(BASE_TREE_HP, depth);
        ent->hp = ent->max_hp;
        ent->attack = 0;
        ent->defense = 0;
        ent->gold_reward = 0;
        ent->drop_item_id = ITEM_WOOD_ID;
    }
    else if (type == ENT_ROCK) {
        ent->symbol = SYM_ROCK;
        ent->max_hp = scaled_stat(BASE_ROCK_HP, depth);
        ent->hp = ent->max_hp;
        ent->attack = 0;
        ent->defense = 0;
        ent->gold_reward = 0;
        ent->drop_item_id = ITEM_STONE_ID;
    }
    else if (type == ENT_HEAL) {
        ent->symbol = SYM_HEAL;
        ent->max_hp = 1;
        ent->hp = 1;
        ent->attack = 0;
        ent->defense = 0;
        ent->gold_reward = 0;
        ent->drop_item_id = 0;
    }
    else if (type == ENT_MONSTER) {
        ent->symbol = SYM_MONSTER;
        ent->max_hp = scaled_stat(BASE_MONSTER_HP, depth);
        ent->hp = ent->max_hp;
        ent->attack = scaled_stat(BASE_MONSTER_ATTACK, depth);
        ent->defense = scaled_stat(BASE_MONSTER_DEFENSE, depth);
        ent->gold_reward = scaled_stat(BASE_MONSTER_GOLD, depth);
        ent->drop_item_id = (rand() % 2 == 0) ? ITEM_APPLE_ID : ITEM_FERTILIZER_ID;
    }
    else {
        ent->symbol = SYM_CHEST;
        ent->max_hp = 1;
        ent->hp = 1;
        ent->attack = 0;
        ent->defense = 0;
        ent->gold_reward = CHEST_TREASURE_GOLD;
        ent->drop_item_id = ITEM_GOLD_ID;
    }
}

static enum EntityType pick_random_entity_type(void) {
    int roll = rand() % ROLL_PERCENT_MAX;
    if (roll < 35) return ENT_TREE;
    if (roll < 65) return ENT_ROCK;
    if (roll < 80) return ENT_MONSTER;
    if (roll < 92) return ENT_HEAL;
    return ENT_CHEST;
}

struct Entity* create_entities_array(int count) {
    if (count <= 0) {
        return NULL;
    }
    struct Entity* arr = (struct Entity*)malloc((size_t)count * sizeof(struct Entity));
    if (arr == NULL) {
        printf("Ошибка выделения памяти под массив сущностей!\n");
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        arr[i].type = ENT_TREE;
        arr[i].symbol = SYM_TREE;
        arr[i].x = -1;
        arr[i].y = -1;
        arr[i].hp = 0;
        arr[i].max_hp = 0;
        arr[i].attack = 0;
        arr[i].defense = 0;
        arr[i].gold_reward = 0;
        arr[i].drop_item_id = 0;
        arr[i].is_alive = 0;
        arr[i].is_mimic = 0;
    }
    return arr;
}

void destroy_entities_array(struct Entity** entities) {
    if (entities == NULL || *entities == NULL) {
        return;
    }
    void* addr = (void*)(*entities);
    free(*entities);
    *entities = NULL;
    printf("Память массива сущностей по адресу %p освобождена\n", addr);
}

int populate_floor_entities(struct Map* map, const struct Player* player, int floor_depth, struct Entity** out_entities, int* out_count) {
    *out_entities = NULL;
    *out_count = 0;

    int area = map->width * map->height;
    int desired = (area * ENTITY_DENSITY_PERCENT) / ROLL_PERCENT_MAX;
    if (desired < MIN_ENTITIES_PER_FLOOR) desired = MIN_ENTITIES_PER_FLOOR;
    if (desired > MAX_ENTITIES_PER_FLOOR) desired = MAX_ENTITIES_PER_FLOOR;

    int free_cells = 0;
    for (int r = 0; r < map->height; r++) {
        for (int c = 0; c < map->width; c++) {
            if (map->grid[r][c] == CELL_EMPTY && (c != player->x || r != player->y)) {
                free_cells++;
            }
        }
    }
    if (free_cells <= 0) {
        return 1;
    }
    if (desired > free_cells) {
        desired = free_cells;
    }

    struct Entity* arr = create_entities_array(desired);
    if (arr == NULL) {
        return 0;
    }

    int placed = 0;
    while (placed < desired) {
        int r = rand() % map->height;
        int c = rand() % map->width;
        if (map->grid[r][c] != CELL_EMPTY || (c == player->x && r == player->y)) {
            continue;
        }
        if (find_alive_entity_at(arr, placed, c, r) != -1) {
            continue;
        }
        enum EntityType t = pick_random_entity_type();
        init_entity_by_type(&arr[placed], t, floor_depth, c, r);
        placed++;
    }

    *out_entities = arr;
    *out_count = placed;
    return 1;
}

int find_alive_entity_at(const struct Entity* entities, int count, int x, int y) {
    if (entities == NULL) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) {
            return i;
        }
    }
    return -1;
}