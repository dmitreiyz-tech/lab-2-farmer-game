#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "player.h"
#include "map.h"
#include "utils.h"
#include "save.h"

static void print_farm_menu(const struct Player* player, int day, int hour) {
    printf("\n=== Весёлый фермер | День %d, %02d:00 ===\n", day, hour);
    if (player != NULL) {
        printf("Герой: %s | HP: %d/%d | Выносливость: %d/%d | Золото: %d\n",
            player->name, player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold);
    }
    else {
        printf("Герой: не создан\n");
    }
    printf("1 / N - Создать нового персонажа\n");
    printf("2 / A - Отправиться в поход\n");
    printf("S - Сохранить персонажа (save.txt)\n");
    printf("L - Загрузить персонажа (save.txt)\n");
    printf("P - Показать статистику\n");
    printf("0 / Q - Выход\n");
}

static char read_menu_cmd(void) {
    char buf[64];
    while (1) {
        printf("Выбор: ");
        if (scanf("%63s", buf) != 1) {
            while (getchar() != '\n');
            continue;
        }
        if (strlen(buf) == 1) {
            return (char)toupper((unsigned char)buf[0]);
        }
        printf("Неверный пункт меню.\n");
    }
}

int main(int argc, char* argv[]) {
    srand((unsigned int)time(NULL));

    char item_names[TOTAL_ITEMS][NAME_LEN];
    load_item_catalog("items.txt", item_names);

    struct Player* player = NULL;
    int day = 1;
    int hour = 8;
    time_t session_start = time(NULL);

    if (argc > 1) {
        if (load_game(argv[1], &player, &day, &hour)) {
            printf("Профиль загружен из '%s'.\n", argv[1]);
            session_start = time(NULL);
        }
    }

    int running = 1;
    while (running) {
        print_farm_menu(player, day, hour);
        char cmd = read_menu_cmd();

        if (cmd == '0' || cmd == 'Q') {
            running = 0;
        }
        else if (cmd == '1' || cmd == 'N') {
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
                player = create_player();
                if (player != NULL) {
                    init_player(player, name);
                    day = 1;
                    hour = 8;
                    session_start = time(NULL);
                }
            }
        }
        else if (cmd == '2' || cmd == 'A') {
            run_adventure(player, &day, &hour, item_names);
        }
        else if (cmd == 'S') {
            if (ensure_player_exists(player)) {
                double elapsed = difftime(time(NULL), session_start);
                if (save_game("save.txt", player, day, hour, elapsed)) {
                    player->stats.total_play_time_sec += elapsed;
                    session_start = time(NULL);
                    printf("Сохранено в save.txt.\n");
                }
            }
        }
        else if (cmd == 'L') {
            if (load_game("save.txt", &player, &day, &hour)) {
                session_start = time(NULL);
                printf("Загружено из save.txt.\n");
            }
        }
        else if (cmd == 'P') {
            if (ensure_player_exists(player)) {
                print_player_stats(player);
            }
        }
    }

    if (player != NULL) {
        player->stats.total_play_time_sec += difftime(time(NULL), session_start);
        destroy_player(&player);
    }

    return 0;
}