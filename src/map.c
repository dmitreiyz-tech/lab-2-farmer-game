#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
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

static void pick_random_spawn_cell(const struct Map* map, int* out_x, int* out_y) {
    while (1) {
        int r = rand() % map->height;
        int c = rand() % map->width;
        if (map->grid[r][c] == CELL_EMPTY) {
            *out_x = c;
            *out_y = r;
            break;
        }
    }
}

static enum MoveDir read_move_dir(void) {
    char buf[SMALL_BUF_LEN];
    while (1) {
        printf("Ход (W - вверх, A - влево, S - вниз, D - вправо, Q - выйти на костре): ");
        if (scanf("%63s", buf) != 1) {
            while (getchar() != '\n');
            continue;
        }
        if (strlen(buf) == 1) {
            char c = (char)toupper((unsigned char)buf[0]);
            if (c == 'W') return MOVE_UP;
            if (c == 'S') return MOVE_DOWN;
            if (c == 'A') return MOVE_LEFT;
            if (c == 'D') return MOVE_RIGHT;
            if (c == 'Q') return MOVE_QUIT;
        }
        printf("Ошибка: введите W, A, S, D или Q!\n");
    }
}

static int is_walkable_cell(char cell) {
    return (cell != CELL_TREE && cell != CELL_ROCK);
}

static int wrap_torus_coords(int* new_x, int* new_y, int width, int height) {
    int wrapped = 0;
    if (*new_y < 0 || *new_y >= height) {
        *new_y = (*new_y + height) % height;
        wrapped = 1;
    }
    if (*new_x < 0 || *new_x >= width) {
        *new_x = (*new_x + width) % width;
        wrapped = 1;
    }
    return wrapped;
}

static void advance_hour_and_check_curfew(int* day, int* hour, int add_hours) {
    *hour += add_hours;
    if (*hour >= HOURS_IN_DAY) {
        *day += *hour / HOURS_IN_DAY;
        *hour %= HOURS_IN_DAY;
    }
}

static void trigger_faint_rescue(struct Player* player, struct Map** map, const char* reason) {
    int lost_gold = player->gold / 2;
    player->gold -= lost_gold;
    if (player->stamina < 0) {
        player->stamina = 0;
    }
    if (player->hp < 0) {
        player->hp = 0;
    }
    printf("\nОБМОРОК! %s Спасательная служба доставила вас домой и взяла %d золота (осталось: %d).\n",
        reason, lost_gold, player->gold);
    destroy_map(map);
}

static struct Map* generate_next_floor_map(struct Player* player, int next_floor) {
    int h = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    int w = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    struct Map* next_map = create_map(h, w, next_floor);
    if (next_map == NULL) {
        return NULL;
    }
    generate_forest_floor(next_map, player);
    return next_map;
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
    pick_random_spawn_cell(map, &player->x, &player->y);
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

void run_adventure(struct Player* player, int* day, int* hour) {
    if (!ensure_player_exists(player)) {
        return;
    }
    if (player->stamina <= 0) {
        printf("Недостаточно выносливости для похода! Отдохните в меню времени.\n");
        return;
    }
    if (*hour == CURFEW_HOUR) {
        printf("На часах 02:00 ночи — время спать, в поход идти нельзя!\n");
        return;
    }

    struct Map* map = generate_next_floor_map(player, 1);
    if (map == NULL) {
        return;
    }

    int wraps = 0;
    int portal_spawned = 0;

    while (map != NULL) {
        render_adventure_hud(player, map, *day, *hour, wraps, portal_spawned);
        enum MoveDir dir = read_move_dir();

        if (dir == MOVE_QUIT) {
            if (map->grid[player->y][player->x] == CELL_CAMPFIRE) {
                printf("Вы вернулись домой с костра (^)! Золото сохранено: %d.\n", player->gold);
                destroy_map(&map);
                return;
            }
            printf("Выйти домой по Q можно только стоя на клетке костра (^)!\n");
            continue;
        }

        int new_x = player->x;
        int new_y = player->y;
        if (dir == MOVE_UP) new_y--;
        else if (dir == MOVE_DOWN) new_y++;
        else if (dir == MOVE_LEFT) new_x--;
        else if (dir == MOVE_RIGHT) new_x++;

        int crossed = wrap_torus_coords(&new_x, &new_y, map->width, map->height);
        if (!is_walkable_cell(map->grid[new_y][new_x])) {
            printf("Путь преграждает препятствие (%c)!\n", map->grid[new_y][new_x]);
            continue;
        }

        player->x = new_x;
        player->y = new_y;
        apply_step_effects(player, STEP_STAMINA_COST, ROLL_PERCENT_MAX);

        if (crossed) {
            wraps++;
            printf("Кольцевой переход через край леса! (%d)\n", wraps);
            spawn_portal_if_ready(map, player, wraps, &portal_spawned);
        }

        if (player->hp <= 0) {
            trigger_faint_rescue(player, &map, "Здоровье упало до нуля!");
            return;
        }
        if (player->stamina <= 0) {
            trigger_faint_rescue(player, &map, "Вы слишком устали!");
            return;
        }

        if (map->grid[player->y][player->x] == CELL_PORTAL) {
            int reward = BASE_GOLD_PER_FLOOR * map->floor;
            player->gold += reward;
            player->stamina -= FLOOR_STAMINA_COST;
            advance_hour_and_check_curfew(day, hour, FLOOR_TIME_COST);
            printf("Вы прошли через портал! Награда: +%d золота. Потрачено %d выносливости и %d ч.\n",
                reward, FLOOR_STAMINA_COST, FLOOR_TIME_COST);

            if (player->stamina <= 0) {
                trigger_faint_rescue(player, &map, "Не хватило сил на новом участке леса!");
                return;
            }
            if (*hour == CURFEW_HOUR) {
                trigger_faint_rescue(player, &map, "Наступила глубокая ночь (02:00)!");
                return;
            }

            int next_floor = map->floor + 1;
            destroy_map(&map);
            map = generate_next_floor_map(player, next_floor);
            wraps = 0;
            portal_spawned = 0;
        }
    }
}