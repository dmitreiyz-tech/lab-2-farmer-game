#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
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

static void trigger_faint_rescue(
    struct Player* player,
    struct Map** map,
    struct Entity** entities,
    int day,
    int harvested_count,
    int monsters_defeated,
    const char* reason,
    char* last_event,
    size_t event_cap)
{
    int current_floor = (*map != NULL) ? (*map)->floor : 1;
    int lost_gold = player->gold / 2;
    player->gold -= lost_gold;
    if (player->stamina < 0) player->stamina = 0;
    if (player->hp < 0) player->hp = 0;
    snprintf(last_event, event_cap, "Обморок: %s Потеряно %d золота.", reason, lost_gold);
    printf("\nОБМОРОК! %s Спасательная служба доставила вас домой и взяла %d золота (осталось: %d).\n",
        reason, lost_gold, player->gold);
    destroy_entities_array(entities);
    destroy_map(map);
    write_adventure_diary_summary(player->name, day, current_floor, harvested_count, monsters_defeated, "Обморок");
}

static int start_floor(
    struct Player* player,
    int floor_num,
    struct Map** out_map,
    struct Entity** out_entities,
    int* out_entity_count)
{
    int h = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    int w = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    struct Map* next_map = create_map(h, w, floor_num);
    if (next_map == NULL) {
        return 0;
    }
    generate_forest_floor(next_map, player);

    struct Entity* ents = NULL;
    int ent_count = 0;
    if (!populate_floor_entities(next_map, player, floor_num, &ents, &ent_count)) {
        destroy_map(&next_map);
        return 0;
    }

    if (floor_num > player->stats.max_floor) {
        player->stats.max_floor = floor_num;
    }

    *out_map = next_map;
    *out_entities = ents;
    *out_entity_count = ent_count;
    return 1;
}

static int calc_damage(int attacker_atk, int defender_def) {
    int dmg = attacker_atk - (defender_def / 2);
    return (dmg < 1) ? 1 : dmg;
}

static void handle_resource_harvest(
    struct Player* player,
    struct Entity* ent,
    const char item_names[TOTAL_ITEMS][NAME_LEN],
    char* last_event,
    size_t event_cap,
    int* harvested_count)
{
    player->stamina -= ACTION_STAMINA_COST;
    ent->hp -= player->attack;
    record_damage_dealt(player, player->attack);
    const char* item_label = (ent->drop_item_id >= 0 && ent->drop_item_id < TOTAL_ITEMS)
        ? item_names[ent->drop_item_id]
        : "Ресурс";

    if (ent->hp <= 0) {
        ent->is_alive = 0;
        (*harvested_count)++;
        player->stats.resources_gathered++;
        if (add_item_to_inventory(player, ent->drop_item_id)) {
            snprintf(last_event, event_cap, "Вы разрубили %c и получили: %s!", ent->symbol, item_label);
        }
        else {
            snprintf(last_event, event_cap, "Рюкзак полон! %s пропал.", item_label);
        }
    }
    else {
        snprintf(last_event, event_cap, "Удар по %c на %d урона (осталось прочности: %d).", ent->symbol, player->attack, ent->hp);
    }
}

static void handle_heal_pickup(
    struct Player* player,
    struct Entity* ent,
    int new_x,
    int new_y,
    char* last_event,
    size_t event_cap)
{
    player->stamina -= ACTION_STAMINA_COST;
    player->x = new_x;
    player->y = new_y;
    ent->is_alive = 0;
    player->stats.heals_collected++;

    player->hp += HEAL_ITEM_HP;
    if (player->hp > player->max_hp) player->hp = player->max_hp;

    player->stamina += HEAL_ITEM_STAMINA;
    if (player->stamina > player->max_stamina) player->stamina = player->max_stamina;

    snprintf(last_event, event_cap, "Подобрана аптечка (+): восстановлено до %d HP и %d выносливости.", player->hp, player->stamina);
}

static void handle_monster_combat(
    struct Player* player,
    struct Entity* ent,
    const char item_names[TOTAL_ITEMS][NAME_LEN],
    char* last_event,
    size_t event_cap,
    int* monsters_defeated)
{
    player->stamina -= ACTION_STAMINA_COST;
    int to_monster = calc_damage(player->attack, ent->defense);
    ent->hp -= to_monster;
    record_damage_dealt(player, to_monster);

    if (ent->hp <= 0) {
        ent->is_alive = 0;
        (*monsters_defeated)++;
        player->stats.monsters_defeated++;
        player->gold += ent->gold_reward;
        const char* label = ent->is_mimic ? "Мимик" : "Монстр";
        if (add_item_to_inventory(player, ent->drop_item_id)) {
            const char* item_label = (ent->drop_item_id >= 0 && ent->drop_item_id < TOTAL_ITEMS)
                ? item_names[ent->drop_item_id]
                : "Трофей";
            snprintf(last_event, event_cap, "%s повержен! Нанесено %d урона, получено +%d золота и %s.",
                label, to_monster, ent->gold_reward, item_label);
        }
        else {
            snprintf(last_event, event_cap, "%s повержен! Нанесено %d урона, получено +%d золота (рюкзак полон).",
                label, to_monster, ent->gold_reward);
        }
        return;
    }

    int to_player = calc_damage(ent->attack, player->defense);
    player->hp -= to_player;
    record_damage_taken(player, to_player);
    if (player->hp < 0) player->hp = 0;

    snprintf(last_event, event_cap, "Бой с %c: вы нанесли %d урона (HP врага: %d), получено %d урона (ваше HP: %d).",
        ent->symbol, to_monster, ent->hp, to_player, player->hp);
}

static void handle_chest_interaction(
    struct Player* player,
    struct Entity* ent,
    int floor_depth,
    const char item_names[TOTAL_ITEMS][NAME_LEN],
    char* last_event,
    size_t event_cap)
{
    player->stamina -= ACTION_STAMINA_COST;

    if (rand() % ROLL_PERCENT_MAX < MIMIC_CHANCE_PERCENT) {
        int mimic_depth = floor_depth + MIMIC_DEPTH_OFFSET;
        double factor = 1.0 + (double)(mimic_depth - 1) * LEVEL_SCALING_STEP;
        ent->type = ENT_MONSTER;
        ent->symbol = SYM_MONSTER;
        ent->is_mimic = 1;
        ent->max_hp = (int)(BASE_MONSTER_HP * factor);
        if (ent->max_hp < 1) ent->max_hp = 1;
        ent->hp = ent->max_hp;
        ent->attack = (int)(BASE_MONSTER_ATTACK * factor);
        if (ent->attack < 1) ent->attack = 1;
        ent->defense = (int)(BASE_MONSTER_DEFENSE * factor);
        if (ent->defense < 1) ent->defense = 1;
        ent->gold_reward = (int)(BASE_MONSTER_GOLD * factor);
        if (ent->gold_reward < 1) ent->gold_reward = 1;
        ent->drop_item_id = ITEM_GOLD_ID;

        int ambush_dmg = calc_damage(ent->attack, player->defense);
        player->hp -= ambush_dmg;
        record_damage_taken(player, ambush_dmg);
        if (player->hp < 0) player->hp = 0;

        snprintf(last_event, event_cap, "Сундук оказался Мимиком (уровень этажа %d)! Он куснул вас на %d урона (HP: %d).",
            mimic_depth, ambush_dmg, player->hp);
        return;
    }

    ent->is_alive = 0;
    player->gold += ent->gold_reward;
    player->hp += CHEST_HEAL_AMOUNT;
    if (player->hp > player->max_hp) player->hp = player->max_hp;

    if (add_item_to_inventory(player, ent->drop_item_id)) {
        const char* item_label = (ent->drop_item_id >= 0 && ent->drop_item_id < TOTAL_ITEMS)
            ? item_names[ent->drop_item_id]
            : "Клад";
        snprintf(last_event, event_cap, "Клад в сундуке! +%d золота, +%d HP и %s в рюкзак.",
            ent->gold_reward, CHEST_HEAL_AMOUNT, item_label);
    }
    else {
        snprintf(last_event, event_cap, "Клад в сундуке! +%d золота и +%d HP (рюкзак полон).",
            ent->gold_reward, CHEST_HEAL_AMOUNT);
    }
}

static int adventure_update(
    struct Player* player,
    struct Map** map,
    struct Entity** entities,
    int* entity_count,
    int* day,
    int* hour,
    int* wraps,
    int* portal_spawned,
    int* harvested_count,
    int* monsters_defeated,
    const char item_names[TOTAL_ITEMS][NAME_LEN],
    char* last_event,
    size_t event_cap,
    enum MoveDir dir)
{
    if (dir == MOVE_QUIT) {
        if ((*map)->grid[player->y][player->x] == CELL_CAMPFIRE) {
            int current_floor = (*map)->floor;
            printf("Вы вернулись домой с костра (^)! Золото сохранено: %d.\n", player->gold);
            destroy_entities_array(entities);
            destroy_map(map);
            write_adventure_diary_summary(player->name, *day, current_floor, *harvested_count, *monsters_defeated, "Штатный выход");
            return 0;
        }
        snprintf(last_event, event_cap, "Выйти по Q можно только стоя на костре (^).");
        return 1;
    }

    int new_x = player->x;
    int new_y = player->y;
    player->stats.total_steps++;
    if (dir == MOVE_UP) new_y--;
    else if (dir == MOVE_DOWN) new_y++;
    else if (dir == MOVE_LEFT) new_x--;
    else if (dir == MOVE_RIGHT) new_x++;

    int crossed = wrap_torus_coords(&new_x, &new_y, (*map)->width, (*map)->height);
    if ((*map)->grid[new_y][new_x] == CELL_WALL) {
        snprintf(last_event, event_cap, "Путь преграждает стена (#).");
        return 1;
    }

    int ent_idx = find_alive_entity_at(*entities, *entity_count, new_x, new_y);
    if (ent_idx != -1) {
        struct Entity* ent = &(*entities)[ent_idx];
        if (ent->type == ENT_TREE || ent->type == ENT_ROCK) {
            handle_resource_harvest(player, ent, item_names, last_event, event_cap, harvested_count);
        }
        else if (ent->type == ENT_HEAL) {
            handle_heal_pickup(player, ent, new_x, new_y, last_event, event_cap);
        }
        else if (ent->type == ENT_MONSTER) {
            handle_monster_combat(player, ent, item_names, last_event, event_cap, monsters_defeated);
        }
        else if (ent->type == ENT_CHEST) {
            handle_chest_interaction(player, ent, (*map)->floor, item_names, last_event, event_cap);
        }
    }
    else {
        player->x = new_x;
        player->y = new_y;
        apply_step_effects(player, STEP_STAMINA_COST, ROLL_PERCENT_MAX);
        snprintf(last_event, event_cap, "Шаг на (%d, %d).", player->x, player->y);
        if (crossed) {
            (*wraps)++;
            spawn_portal_if_ready(*map, player, *wraps, portal_spawned);
            snprintf(last_event, event_cap, "Переход через край леса (%d/%d).", *wraps, REQUIRED_WRAPS_FOR_PORTAL);
        }
    }

    if (player->hp <= 0) {
        trigger_faint_rescue(player, map, entities, *day, *harvested_count, *monsters_defeated, "Здоровье упало до нуля!", last_event, event_cap);
        return 0;
    }
    if (player->stamina <= 0) {
        trigger_faint_rescue(player, map, entities, *day, *harvested_count, *monsters_defeated, "Вы слишком устали!", last_event, event_cap);
        return 0;
    }

    if ((*map)->grid[player->y][player->x] == CELL_PORTAL) {
        int reward = BASE_GOLD_PER_FLOOR * (*map)->floor;
        player->gold += reward;
        player->stamina -= FLOOR_STAMINA_COST;
        advance_hour_and_check_curfew(day, hour, FLOOR_TIME_COST);
        snprintf(last_event, event_cap, "Портал пройден! +%d золота, новый этаж %d.", reward, (*map)->floor + 1);

        if (player->stamina <= 0) {
            trigger_faint_rescue(player, map, entities, *day, *harvested_count, *monsters_defeated, "Не хватило сил на новом участке леса!", last_event, event_cap);
            return 0;
        }
        if (*hour == CURFEW_HOUR) {
            trigger_faint_rescue(player, map, entities, *day, *harvested_count, *monsters_defeated, "Наступила глубокая ночь (02:00)!", last_event, event_cap);
            return 0;
        }

        int next_floor = (*map)->floor + 1;
        destroy_entities_array(entities);
        destroy_map(map);
        if (!start_floor(player, next_floor, map, entities, entity_count)) {
            return 0;
        }
        *wraps = 0;
        *portal_spawned = 0;
    }

    return 1;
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
            if (rand() % ROLL_PERCENT_MAX < OBSTACLE_CHANCE_PERCENT) {
                map->grid[i][j] = CELL_WALL;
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

void render_adventure_hud(
    const struct Player* player,
    const struct Map* map,
    const struct Entity* entities,
    int entity_count,
    int day,
    int hour,
    int wraps,
    int portal_spawned,
    const char* last_event)
{
    printf("\nHP: %d/%d | Выносливость: %d/%d | Атака: %d | Защита: %d | Золото: %d | Этаж: %d | Время: %02d:00 (День %d)\n",
        player->hp, player->max_hp, player->stamina, player->max_stamina, player->attack, player->defense, player->gold, map->floor, hour, day);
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
                int ent_idx = find_alive_entity_at(entities, entity_count, j, i);
                if (ent_idx != -1) {
                    printf("%c ", entities[ent_idx].symbol);
                }
                else {
                    printf("%c ", map->grid[i][j]);
                }
            }
        }
        printf("\n");
    }
    printf("Последнее событие: %s\n", last_event);
}

void run_adventure(struct Player* player, int* day, int* hour, const char item_names[TOTAL_ITEMS][NAME_LEN]) {
    if (!ensure_player_exists(player)) {
        return;
    }
    if (player->stamina <= 0 || player->hp <= 0) {
        printf("Недостаточно сил или здоровья для похода! Отдохните в меню времени.\n");
        return;
    }
    if (*hour == CURFEW_HOUR) {
        printf("На часах 02:00 ночи — время спать, в поход идти нельзя!\n");
        return;
    }

    struct Map* map = NULL;
    struct Entity* entities = NULL;
    int entity_count = 0;
    if (!start_floor(player, 1, &map, &entities, &entity_count)) {
        return;
    }
    time_t floor_start_time = time(NULL);
    int timed_floor = map->floor;

    struct FloorLog floor_log;
    floor_log_open(&floor_log, player, map->floor, player->x, player->y);

    int wraps = 0;
    int portal_spawned = 0;
    int harvested_count = 0;
    int monsters_defeated = 0;
    char last_event[LINE_BUF_LEN] = "Вы вошли в лес.";

    render_adventure_hud(player, map, entities, entity_count, *day, *hour, wraps, portal_spawned, last_event);

    int running = 1;
    while (running) {
        enum MoveDir dir = read_move_dir();

        running = adventure_update(
            player, &map, &entities, &entity_count,
            day, hour, &wraps, &portal_spawned,
            &harvested_count, &monsters_defeated,
            item_names, last_event, sizeof(last_event), dir
        );

        floor_log_write(&floor_log, last_event);

        if (!running) {
            record_floor_time(player, timed_floor, difftime(time(NULL), floor_start_time));
        }
        else if (map != NULL && map->floor != timed_floor) {
            record_floor_time(player, timed_floor, difftime(time(NULL), floor_start_time));
            timed_floor = map->floor;
            floor_start_time = time(NULL);
            floor_log_close(&floor_log);
            floor_log_open(&floor_log, player, map->floor, player->x, player->y);
        }

        if (running) {
            render_adventure_hud(player, map, entities, entity_count, *day, *hour, wraps, portal_spawned, last_event);
        }
    }

    floor_log_close(&floor_log);
}