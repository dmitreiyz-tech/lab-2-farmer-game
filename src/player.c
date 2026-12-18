#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "player.h"

static void init_default_inventory(int inventory[INVENTORY_SIZE]) {
    int preset[INVENTORY_SIZE] = { 1, 2, 3, 0, 4, 5, 0, 7, 1, 9 };
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        inventory[i] = preset[i];
    }
}

struct Player* create_player_empty(void) {
    struct Player* p = (struct Player*)malloc(sizeof(struct Player));
    if (p == NULL) {
        printf("Ошибка выделения памяти под персонажа!\n");
        return NULL;
    }
    memset(p, 0, sizeof(struct Player));
    p->buff.type = EFFECT_HEALTHY;
    p->buff.turns_left = 0;
    p->stats.best_floor_time_sec = -1.0;
    p->session_start_time = time(NULL);
    return p;
}

void init_player(struct Player* player, const char* name) {
    if (player == NULL) {
        return;
    }
    if (name != NULL && name[0] != '\0') {
        strncpy(player->name, name, NAME_LEN - 1);
        player->name[NAME_LEN - 1] = '\0';
    }
    else {
        strcpy(player->name, "Фермер");
    }
    player->max_hp = BASE_MAX_HP;
    player->hp = player->max_hp;
    player->max_stamina = BASE_MAX_STAMINA;
    player->stamina = player->max_stamina;
    player->attack = BASE_PLAYER_ATTACK;
    player->defense = BASE_PLAYER_DEFENSE;
    player->gold = START_GOLD;
    player->x = 0;
    player->y = 0;
    player->buff.type = EFFECT_HEALTHY;
    player->buff.turns_left = 0;
    init_default_inventory(player->inventory);
    memset(&player->stats, 0, sizeof(player->stats));
    player->stats.best_floor_time_sec = -1.0;
    player->session_start_time = time(NULL);
}

struct Player* create_player(void) {
    struct Player* p = create_player_empty();
    if (p == NULL) {
        return NULL;
    }

    char name[NAME_LEN];
    printf("Введите имя фермера: ");
    if (scanf("%31s", name) != 1) {
        strcpy(name, "Фермер");
        while (getchar() != '\n');
    }
    init_player(p, name);

    printf("Персонаж \"%s\" создан!\n", p->name);
    return p;
}

void print_player_stats(const struct Player* player, double play_time_sec) {
    int total_sec = (int)(play_time_sec >= 0.0 ? play_time_sec : 0.0);

    printf("\n=== Статистика героя: %s ===\n", player->name);
    printf("Шагов сделано: %d\n", player->stats.total_steps);
    printf("Ресурсов добыто: %d\n", player->stats.resources_gathered);
    printf("Аптечек собрано: %d\n", player->stats.heals_collected);
    printf("Противников побеждено: %d\n", player->stats.monsters_defeated);
    printf("Максимальный этаж: %d\n", player->stats.max_floor);
    printf("Макс. нанесённый урон: %d\n", player->stats.max_damage_dealt);
    printf("Макс. полученный урон: %d\n", player->stats.max_damage_taken);
    if (player->stats.best_floor_time_sec >= 0.0) {
        printf("Рекорд скорости этажа: %.0f сек.\n", player->stats.best_floor_time_sec);
    }
    else {
        printf("Рекорд скорости этажа: нет данных\n");
    }
    printf("Суммарное время в игре: %d мин %d сек (%.0f сек.)\n",
        total_sec / 60, total_sec % 60, play_time_sec);
}

void destroy_player(struct Player** player) {
    if (player == NULL || *player == NULL) {
        return;
    }
    void* addr = (void*)(*player);
    (*player)->stats.total_play_time_sec += difftime(time(NULL), (*player)->session_start_time);
    print_player_stats(*player, (*player)->stats.total_play_time_sec);
    free(*player);
    *player = NULL;
    printf("Память структуры по адресу %p освобождена\n", addr);
}

const char* get_effect_name(enum StatusEffect effect) {
    switch (effect) {
    case EFFECT_HEALTHY:
        return "Здоров";
    case EFFECT_SPRAIN:
        return "Растяжение";
    case EFFECT_POISON:
        return "Отравление";
    case EFFECT_VIGOR:
        return "Бодрость";
    default:
        return "Неизвестно";
    }
}

int ensure_player_exists(const struct Player* player) {
    if (player == NULL) {
        printf("Сначала создайте персонажа (пункт [1])!\n");
        return 0;
    }
    return 1;
}

void show_player_card(const struct Player* player, int day, int hour, const char item_names[TOTAL_ITEMS][NAME_LEN]) {
    if (!ensure_player_exists(player)) {
        return;
    }

    printf("\n=== КАРТОЧКА ПЕРСОНАЖА ===\n");
    printf("Имя: %s\n", player->name);
    printf("Здоровье: %d/%d | Выносливость: %d/%d | Атака: %d | Защита: %d | Золото: %d\n",
        player->hp, player->max_hp, player->stamina, player->max_stamina, player->attack, player->defense, player->gold);
    if (player->buff.type != EFFECT_HEALTHY && player->buff.turns_left > 0) {
        printf("Состояние: %s (осталось ходов: %d)\n", get_effect_name(player->buff.type), player->buff.turns_left);
    }
    else {
        printf("Состояние: %s\n", get_effect_name(EFFECT_HEALTHY));
    }
    printf("Дата и время: День %d, %02d:00\n", day, hour);
    printf("--- Инвентарь ---\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = player->inventory[i];
        const char* item_label = (id >= 0 && id < TOTAL_ITEMS) ? item_names[id] : "Неизвестно";
        printf("Слот %d: [%d] (%s)\n", i, id, item_label);
    }
}

static int hours_until_curfew(int hour) {
    if (hour == CURFEW_HOUR) {
        return 0;
    }
    if (hour > CURFEW_HOUR) {
        return (HOURS_IN_DAY - hour) + CURFEW_HOUR;
    }
    return CURFEW_HOUR - hour;
}

static void wait_until_curfew(int* day, int* hour) {
    int max_allowed = hours_until_curfew(*hour);
    if (max_allowed <= 0) {
        printf("Уже 02:00 ночи! Пора ложиться спать.\n");
        return;
    }

    printf("До 02:00 ночи можно пропустить не более %d ч.\n", max_allowed);
    int hours = get_safe_int("Сколько часов подождать? ", 1, MAX_WAIT_HOURS);

    if (hours > max_allowed) {
        printf("Нельзя бодрствовать дальше 02:00 ночи без сна! Проматываем время до 02:00 (%d ч.).\n", max_allowed);
        hours = max_allowed;
    }

    *hour += hours;
    if (*hour >= HOURS_IN_DAY) {
        *day += *hour / HOURS_IN_DAY;
        *hour %= HOURS_IN_DAY;
    }
    printf("Время обновлено: День %d, %02d:00\n", *day, *hour);
}

static void sleep_until_morning(struct Player* player, int* day, int* hour) {
    *day += 1;
    *hour = SLEEP_HOUR;
    player->hp = player->max_hp;
    player->stamina = player->max_stamina;
    player->buff.type = EFFECT_HEALTHY;
    player->buff.turns_left = 0;
    printf("Вы выспались! Наступил День %d, %02d:00. Здоровье и выносливость полностью восстановлены.\n", *day, *hour);
}

void manage_time_menu(struct Player* player, int* day, int* hour) {
    if (!ensure_player_exists(player)) {
        return;
    }

    while (1) {
        printf("\n--- УПРАВЛЕНИЕ ВРЕМЕНЕМ (День %d, %02d:00) ---\n", *day, *hour);
        printf("[1] Посмотреть на часы\n");
        printf("[2] Пропустить время (Ждать, но не дальше 02:00)\n");
        printf("[3] Отдых (Лечь спать до 08:00 следующего дня)\n");
        printf("[0] Назад в меню\n");

        int sub = get_safe_int("Выберите действие: ", 0, 3);
        if (sub == 0) {
            return;
        }
        if (sub == 1) {
            printf("Сейчас: День %d, %02d:00\n", *day, *hour);
        }
        else if (sub == 2) {
            wait_until_curfew(day, hour);
        }
        else if (sub == 3) {
            sleep_until_morning(player, day, hour);
        }
    }
}

void place_item_in_slot(struct Player* player) {
    if (!ensure_player_exists(player)) {
        return;
    }
    int slot = get_safe_int("Слот (0-9): ", 0, INVENTORY_SIZE - 1);
    int id = get_safe_int("ID предмета (0-9): ", 0, TOTAL_ITEMS - 1);
    player->inventory[slot] = id;
    printf("Предмет успешно добавлен в слот %d!\n", slot);
}

void clear_inventory_slot(struct Player* player) {
    if (!ensure_player_exists(player)) {
        return;
    }
    int slot = get_safe_int("Слот для очистки (0-9): ", 0, INVENTORY_SIZE - 1);
    player->inventory[slot] = 0;
    printf("Слот %d очищен!\n", slot);
}

void audit_resource_by_id(const struct Player* player) {
    if (!ensure_player_exists(player)) {
        return;
    }
    int target = get_safe_int("ID предмета для поиска (0-9): ", 0, TOTAL_ITEMS - 1);
    printf("Слоты: ");
    int count = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == target) {
            printf("%d ", i);
            count++;
        }
    }
    printf("\nВсего: %d\n", count);
}

void search_item_by_name(const struct Player* player, const char item_names[TOTAL_ITEMS][NAME_LEN]) {
    if (!ensure_player_exists(player)) {
        return;
    }
    char query[NAME_LEN];
    printf("Введите название для поиска: ");
    if (scanf("%31s", query) != 1) {
        while (getchar() != '\n');
        return;
    }

    int found_id = -1;
    for (int i = 0; i < TOTAL_ITEMS; i++) {
        if (strcmp(item_names[i], query) == 0) {
            found_id = i;
            break;
        }
    }

    if (found_id == -1) {
        printf("Предмет не найден в каталоге!\n");
        return;
    }

    printf("Найден в слотах: ");
    int count = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == found_id) {
            printf("%d ", i);
            count++;
        }
    }
    printf("(Всего: %d)\n", count);
}

void apply_step_effects(struct Player* player, int base_stamina_cost, int roll_max) {
    int stamina_cost = base_stamina_cost;

    if (player->buff.type == EFFECT_SPRAIN && player->buff.turns_left > 0) {
        stamina_cost = base_stamina_cost * 2;
    }
    else if (player->buff.type == EFFECT_VIGOR && player->buff.turns_left > 0) {
        stamina_cost = 0;
    }

    player->stamina -= stamina_cost;

    if (player->buff.type == EFFECT_POISON && player->buff.turns_left > 0) {
        player->hp -= POISON_HP_DAMAGE;
        if (player->hp < 0) {
            player->hp = 0;
        }
        printf("Отравление отняло %d HP (текущее HP: %d/%d).\n", POISON_HP_DAMAGE, player->hp, player->max_hp);
    }

    if (player->buff.type != EFFECT_HEALTHY && player->buff.turns_left > 0) {
        player->buff.turns_left--;
        if (player->buff.turns_left == 0) {
            printf("Эффект \"%s\" закончился.\n", get_effect_name(player->buff.type));
            player->buff.type = EFFECT_HEALTHY;
        }
    }

    if (rand() % roll_max < EFFECT_CHANCE_PERCENT) {
        int pick = rand() % 3;
        if (pick == 0) {
            player->buff.type = EFFECT_SPRAIN;
            printf("Вы наступили на колючку — получено состояние \"Растяжение\" на %d шагов!\n", BUFF_DURATION_STEPS);
        }
        else if (pick == 1) {
            player->buff.type = EFFECT_POISON;
            printf("Вы съели странную ягоду — получено состояние \"Отравление\" на %d шагов!\n", BUFF_DURATION_STEPS);
        }
        else {
            player->buff.type = EFFECT_VIGOR;
            printf("Свежий лесной воздух придал сил — получено состояние \"Бодрость\" на %d шагов!\n", BUFF_DURATION_STEPS);
        }
        player->buff.turns_left = BUFF_DURATION_STEPS;
    }
}

int add_item_to_inventory(struct Player* player, int item_id) {
    if (player == NULL || item_id <= 0 || item_id >= TOTAL_ITEMS) {
        return 0;
    }
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == 0) {
            player->inventory[i] = item_id;
            return 1;
        }
    }
    return 0;
}

void record_damage_dealt(struct Player* player, int damage) {
    if (player != NULL && damage > player->stats.max_damage_dealt) {
        player->stats.max_damage_dealt = damage;
    }
}

void record_damage_taken(struct Player* player, int damage) {
    if (player != NULL && damage > player->stats.max_damage_taken) {
        player->stats.max_damage_taken = damage;
    }
}

void record_floor_time(struct Player* player, int floor_num, double elapsed_sec) {
    if (player == NULL) {
        return;
    }
    if (floor_num > player->stats.max_floor) {
        player->stats.max_floor = floor_num;
    }
    if (elapsed_sec >= 0.0 && (player->stats.best_floor_time_sec < 0.0 || elapsed_sec < player->stats.best_floor_time_sec)) {
        player->stats.best_floor_time_sec = elapsed_sec;
    }
}