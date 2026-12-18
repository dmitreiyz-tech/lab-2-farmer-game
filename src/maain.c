#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <locale.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "player.h"
#include "map.h"
#include "utils.h"
#include "save.h"

#define DEFAULT_SAVE_PATH "saves/save.txt"

static void print_farm_menu(const struct Player* player, int day, int hour) {
    printf("\n=== Весёлый фермер | День %d, %02d:00 ===\n", day, hour);
    if (player != NULL) {
        printf("Герой: %s | HP: %d/%d | Выносливость: %d/%d | Золото: %d\n",
            player->name, player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold);
    }
    else {
        printf("Герой: не создан\n");
    }
    printf("[1] / N - Создать нового персонажа\n");
    printf("[2] / C - Карточка персонажа и инвентарь\n");
    printf("[3] / T - Управление временем\n");
    printf("[4] - Положить предмет в слот\n");
    printf("[5] - Очистить слот инвентаря\n");
    printf("[6] - Ревизия ресурса по ID\n");
    printf("[7] - Поиск предмета по названию\n");
    printf("[8] - Запись в дневник\n");
    printf("[9] - Проверить рецепты крафта\n");
    printf("[10] / A - Отправиться в поход\n");
    printf("[S] - Сохранить персонажа (%s)\n", DEFAULT_SAVE_PATH);
    printf("[L] - Загрузить персонажа (%s)\n", DEFAULT_SAVE_PATH);
    printf("[P] - Показать статистику\n");
    printf("[0] / Q - Выход\n");
}

static int read_menu_token(char* out, size_t cap) {
    printf("Выбор: ");
    if (scanf("%63s", out) != 1) {
        while (getchar() != '\n');
        return 0;
    }
    if (strlen(out) + 1 > cap) {
        out[cap - 1] = '\0';
    }
    for (size_t i = 0; out[i] != '\0'; i++) {
        out[i] = (char)toupper((unsigned char)out[i]);
    }
    return 1;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    setlocale(LC_ALL, ".UTF-8");

    srand((unsigned int)time(NULL));

    char item_names[TOTAL_ITEMS][NAME_LEN];
    memset(item_names, 0, sizeof(item_names));
    load_item_catalog(item_names);

    struct Player* player = NULL;
    int day = START_DAY;
    int hour = START_HOUR;
    time_t session_start = time(NULL);

    if (argc > 1) {
        printf("Автозагрузка из аргумента: '%s'\n", argv[1]);
        if (load_game(argv[1], &player, &day, &hour)) {
            printf("Профиль загружен из '%s'.\n", argv[1]);
            session_start = time(NULL);
        }
        else {
            printf("Не удалось загрузить '%s'. Запуск в обычном режиме.\n", argv[1]);
        }
    }

    int running = 1;
    char cmd[SMALL_BUF_LEN];
    while (running) {
        print_farm_menu(player, day, hour);
        if (!read_menu_token(cmd, sizeof(cmd))) {
            continue;
        }

        if (strcmp(cmd, "0") == 0 || strcmp(cmd, "Q") == 0) {
            running = 0;
        }
        else if (strcmp(cmd, "1") == 0 || strcmp(cmd, "N") == 0) {
            char name[NAME_LEN];
            printf("Введите имя героя: ");
            while (getchar() != '\n');
            if (fgets(name, sizeof(name), stdin) != NULL) {
                size_t len = strlen(name);
                while (len > 0 && (name[len - 1] == '\n' || name[len - 1] == '\r')) {
                    name[--len] = '\0';
                }
                if (len == 0) {
                    snprintf(name, sizeof(name), "Фермер");
                }
                if (player != NULL) {
                    destroy_player(&player);
                }
                player = create_player_empty();
                if (player != NULL) {
                    init_player(player, name);
                    day = START_DAY;
                    hour = START_HOUR;
                    session_start = time(NULL);
                }
            }
        }
        else if (strcmp(cmd, "2") == 0 || strcmp(cmd, "C") == 0) {
            show_player_card(player, day, hour, item_names);
        }
        else if (strcmp(cmd, "3") == 0 || strcmp(cmd, "T") == 0) {
            manage_time_menu(player, &day, &hour);
        }
        else if (strcmp(cmd, "4") == 0) {
            place_item_in_slot(player);
        }
        else if (strcmp(cmd, "5") == 0) {
            clear_inventory_slot(player);
        }
        else if (strcmp(cmd, "6") == 0) {
            audit_resource_by_id(player);
        }
        else if (strcmp(cmd, "7") == 0) {
            search_item_by_name(player, item_names);
        }
        else if (strcmp(cmd, "8") == 0) {
            if (ensure_player_exists(player)) {
                write_diary_entry(player->name, day, hour, player->inventory, item_names);
            }
        }
        else if (strcmp(cmd, "9") == 0) {
            if (ensure_player_exists(player)) {
                check_crafting_recipes(player->inventory, item_names);
            }
        }
        else if (strcmp(cmd, "10") == 0 || strcmp(cmd, "A") == 0) {
            run_adventure(player, &day, &hour, item_names);
        }
        else if (strcmp(cmd, "S") == 0) {
            if (ensure_player_exists(player)) {
                double elapsed = difftime(time(NULL), session_start);
                if (save_game(DEFAULT_SAVE_PATH, player, day, hour, elapsed)) {
                    player->stats.total_play_time_sec += elapsed;
                    player->session_start_time = time(NULL);
                    session_start = time(NULL);
                    printf("Сохранено в %s.\n", DEFAULT_SAVE_PATH);
                }
            }
        }
        else if (strcmp(cmd, "L") == 0) {
            if (load_game(DEFAULT_SAVE_PATH, &player, &day, &hour)) {
                session_start = time(NULL);
                printf("Загружено из %s.\n", DEFAULT_SAVE_PATH);
            }
        }
        else if (strcmp(cmd, "P") == 0) {
            if (ensure_player_exists(player)) {
                double total_time = player->stats.total_play_time_sec + difftime(time(NULL), session_start);
                print_player_stats(player, total_time);
            }
        }
        else {
            printf("Неверный пункт меню.\n");
        }
    }

    if (player != NULL) {
        player->stats.total_play_time_sec += difftime(time(NULL), session_start);
        player->session_start_time = time(NULL);
        destroy_player(&player);
    }

    return 0;
}