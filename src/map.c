#include <stdio.h>
#include <stdlib.h>
#include "map.h"

static void place_random_empty_cell(struct Map* map, char symbol, int avoid_x, int avoid_y, int* out_x, int* out_y) {
    while (1) {
        int r = rand() % map->height;
        int c = rand() % map->width;
        if (map->grid[r][c] == CELL_EMPTY && (c != avoid_x || r != avoid_y)) {
            map->grid[r][c] = symbol;
            if (out_x != NULL) *out_x = c;
            if (out_y != NULL) *out_y = r;
            break;
        }
    }
}

struct Map* create_map(int height, int width, int floor) {
    struct Map* m = (struct Map*)malloc(sizeof(struct Map));
    if (m == NULL) {
        printf("Ошибка выделения памяти под структуру карты!\n");
        return NULL;
    }

    m->height = height;
    m->width = width;
    m->floor = floor;
    m->grid = (char**)malloc((size_t)height * sizeof(char*));
    if (m->grid == NULL) {
        printf("Ошибка выделения памяти под строки карты!\n");
        free(m);
        return NULL;
    }

    for (int i = 0; i < height; i++) {
        m->grid[i] = (char*)malloc((size_t)width * sizeof(char));
        if (m->grid[i] == NULL) {
            printf("Ошибка выделения памяти под столбцы карты!\n");
            for (int j = 0; j < i; j++) {
                free(m->grid[j]);
            }
            free(m->grid);
            free(m);
            return NULL;
        }
    }

    return m;
}

void destroy_map(struct Map** map) {
    if (map == NULL || *map == NULL) {
        return;
    }
    struct Map* m = *map;
    if (m->grid != NULL) {
        for (int i = 0; i < m->height; i++) {
            free(m->grid[i]);
        }
        free(m->grid);
    }
    void* addr = (void*)m;
    free(m);
    *map = NULL;
    printf("Память структуры по адресу %p освобождена\n", addr);
}

void generate_forest_floor(struct Map* map, struct Player* player) {
    int empty_count = 0;
    for (int i = 0; i < map->height; i++) {
        for (int j = 0; j < map->width; j++) {
            int roll = rand() % ROLL_PERCENT_MAX;
            if (roll < OBSTACLE_CHANCE_PERCENT) {
                map->grid[i][j] = (rand() % 2 == 0) ? CELL_TREE : CELL_ROCK;
            }
            else {
                map->grid[i][j] = CELL_EMPTY;
                empty_count++;
            }
        }
    }

    if (empty_count < MIN_EMPTY_CELLS) {
        map->grid[0][0] = CELL_EMPTY;
        if (map->width > 1) map->grid[0][1] = CELL_EMPTY;
        if (map->height > 1) map->grid[1][0] = CELL_EMPTY;
    }

    place_random_empty_cell(map, CELL_CAMPFIRE, -1, -1, NULL, NULL);
    place_random_empty_cell(map, CELL_HERO, -1, -1, &player->x, &player->y);
}

void spawn_portal_if_ready(struct Map* map, const struct Player* player, int wraps, int* portal_spawned) {
    if (wraps >= REQUIRED_WRAPS_FOR_PORTAL && !(*portal_spawned)) {
        place_random_empty_cell(map, CELL_PORTAL, player->x, player->y, NULL, NULL);
        *portal_spawned = 1;
        printf("Вы заблудились! На карте появился портал (%c)!\n", CELL_PORTAL);
    }
}

void render_adventure_hud(const struct Player* player, const struct Map* map, int day, int hour, int wraps, int portal_spawned) {
    printf("\nHP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00 (День %d)\n",
        player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold, map->floor, hour, day);
    printf("Состояние: %s", get_effect_name(player->buff.type));
    if (player->buff.type != EFFECT_HEALTHY && player->buff.turns_left > 0) {
        printf(" (%d ходов)", player->buff.turns_left);
    }
    printf(" | Переходов через край: %d/%d | Портал: %s\n",
        wraps, REQUIRED_WRAPS_FOR_PORTAL, portal_spawned ? "открыт" : "скрыт");

    for (int i = 0; i < map->height; i++) {
        for (int j = 0; j < map->width; j++) {
            if (i == player->y && j == player->x) {
                printf("%c ", CELL_HERO);
            }
            else {
                printf("%c ", map->grid[i][j]);
            }
        }
        printf("\n");
    }
}