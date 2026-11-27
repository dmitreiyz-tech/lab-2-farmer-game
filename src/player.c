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

struct Player* create_player(void) {
    struct Player* p = (struct Player*)malloc(sizeof(struct Player));
    if (p == NULL) {
        printf("Ошибка выделения памяти под персонажа!\n");
        return NULL;
    }

    printf("Введите имя фермера: ");
    if (scanf("%31s", p->name) != 1) {
        strcpy(p->name, "Фермер");
        while (getchar() != '\n');
    }

    p->max_hp = BASE_MAX_HP;
    p->hp = p->max_hp;
    p->max_stamina = BASE_MAX_STAMINA;
    p->stamina = p->max_stamina;
    p->gold = START_GOLD;
    p->x = 0;
    p->y = 0;
    p->buff.type = EFFECT_HEALTHY;
    p->buff.turns_left = 0;
    init_default_inventory(p->inventory);

    printf("Персонаж \"%s\" создан!\n", p->name);
    return p;
}

void destroy_player(struct Player** player) {
    if (player == NULL || *player == NULL) {
        return;
    }
    void* addr = (void*)(*player);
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
    printf("Здоровье: %d/%d | Выносливость: %d/%d | Золото: %d\n",
        player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold);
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