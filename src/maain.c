#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "utils.h"
#include "player.h"

int main(void) {
    system("chcp 65001 > nul");
    srand((unsigned int)time(NULL));

    struct Player* player = NULL;
    int current_day = START_DAY;
    int current_hour = START_HOUR;

    char item_names[TOTAL_ITEMS][NAME_LEN] = {
        {"Пусто"}, {"Дерево"}, {"Камень"}, {"Семена"}, {"Пшеница"},
        {"Яблоко"}, {"Лопата"}, {"Вода"}, {"Удобрение"}, {"Золото"}
    };

    load_item_catalog(item_names);

    while (1) {
        printf("\n=== ВЕСЕЛЫЙ ФЕРМЕР [День: %d, %02d:00] ===\n", current_day, current_hour);
        if (player != NULL) {
            printf("Герой: %s | HP: %d/%d | Выносливость: %d/%d | Золото: %d\n",
                player->name, player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold);
        }
        else {
            printf("Герой: не создан\n");
        }

        printf("[1] Создать / пересоздать персонажа\n");
        printf("[2] Карточка персонажа\n");
        printf("[3] Управление временем\n");
        printf("[4] Положить предмет в слот\n");
        printf("[5] Выбросить предмет\n");
        printf("[6] Ревизия ресурсов\n");
        printf("[7] Поиск предмета по названию\n");
        printf("[8] Записать состояние в дневник (diary.txt)\n");
        printf("[9] Проверка рецептов крафта\n");
        printf("[10] Отправиться в приключение\n");
        printf("[0] Выход\n");

        int choice = get_safe_int("Выберите пункт: ", MENU_EXIT, MENU_ADVENTURE);

        switch (choice) {
        case MENU_EXIT:
            destroy_player(&player);
            printf("Выход из игры. До свидания!\n");
            return 0;
        case MENU_CREATE_PLAYER:
            if (player != NULL) {
                char answer[SMALL_BUF_LEN];
                printf("Персонаж уже существует. Удалить его и создать нового? (y/n): ");
                if (scanf("%63s", answer) != 1) {
                    while (getchar() != '\n');
                    break;
                }
                char first = (char)tolower((unsigned char)answer[0]);
                if (first != 'y') {
                    printf("Пересоздание отменено.\n");
                    break;
                }
                destroy_player(&player);
            }
            player = create_player();
            break;
        case MENU_PLAYER_CARD:
            show_player_card(player, current_day, current_hour, item_names);
            break;
        case MENU_TIME:
            manage_time_menu(player, &current_day, &current_hour);
            break;
        case MENU_PLACE_ITEM:
            place_item_in_slot(player);
            break;
        case MENU_CLEAR_SLOT:
            clear_inventory_slot(player);
            break;
        case MENU_AUDIT_ID:
            audit_resource_by_id(player);
            break;
        case MENU_SEARCH_NAME:
            search_item_by_name(player, item_names);
            break;
        case MENU_DIARY:
            if (ensure_player_exists(player)) {
                write_diary_entry(player->name, current_day, current_hour, player->inventory, item_names);
            }
            break;
        case MENU_CRAFT:
            if (ensure_player_exists(player)) {
                check_crafting_recipes(player->inventory, item_names);
            }
            break;
        case MENU_ADVENTURE:
            if (ensure_player_exists(player)) {
                printf("Приключение появится в следующих коммитах.\n");
            }
            break;
        default:
            printf("Неверный пункт!\n");
            break;
        }
    }
}