#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "save.h"

int save_game(const char* filename, const struct Player* player, int day, int hour, double session_elapsed) {
    if (filename == NULL || filename[0] == '\0' || player == NULL) {
        return 0;
    }
    FILE* f = fopen(filename, "w");
    if (f == NULL) {
        printf("Ошибка: не удалось открыть файл '%s' для записи.\n", filename);
        return 0;
    }

    double total_time = player->stats.total_play_time_sec + (session_elapsed > 0.0 ? session_elapsed : 0.0);

    fprintf(f, "SAVE_V1\n");
    fprintf(f, "%s\n", player->name);
    fprintf(f, "%d %d %d %d %d %d %d %d %d %d %d\n",
        player->hp, player->max_hp, player->stamina, player->max_stamina,
        player->attack, player->defense, player->gold, player->x, player->y, day, hour);

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(f, "%d%c", player->inventory[i], (i == INVENTORY_SIZE - 1) ? '\n' : ' ');
    }

    fprintf(f, "%d %d %d %d %d %d %d %.2f %.2f\n",
        player->stats.total_steps,
        player->stats.resources_gathered,
        player->stats.heals_collected,
        player->stats.monsters_defeated,
        player->stats.max_floor,
        player->stats.max_damage_dealt,
        player->stats.max_damage_taken,
        player->stats.best_floor_time_sec,
        total_time);

    fclose(f);
    return 1;
}

int load_game(const char* filename, struct Player** player, int* day, int* hour) {
    if (filename == NULL || filename[0] == '\0' || player == NULL || day == NULL || hour == NULL) {
        return 0;
    }

    FILE* f = fopen(filename, "r");
    if (f == NULL) {
        printf("Ошибка: файл сохранения '%s' не найден.\n", filename);
        return 0;
    }

    char header[32] = { 0 };
    if (fscanf(f, "%31s", header) != 1 || strcmp(header, "SAVE_V1") != 0) {
        printf("Ошибка: файл '%s' повреждён или имеет неверный формат.\n", filename);
        fclose(f);
        return 0;
    }

    int ch = fgetc(f);
    while (ch != '\n' && ch != EOF) {
        ch = fgetc(f);
    }

    char name[NAME_LEN] = { 0 };
    if (fgets(name, sizeof(name), f) == NULL) {
        printf("Ошибка: повреждено имя героя в '%s'.\n", filename);
        fclose(f);
        return 0;
    }
    size_t len = strlen(name);
    while (len > 0 && (name[len - 1] == '\n' || name[len - 1] == '\r')) {
        name[--len] = '\0';
    }
    if (len == 0) {
        printf("Ошибка: пустое имя героя в '%s'.\n", filename);
        fclose(f);
        return 0;
    }

    int hp, max_hp, stamina, max_stamina, attack, defense, gold, x, y, file_day, file_hour;
    if (fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d",
        &hp, &max_hp, &stamina, &max_stamina, &attack, &defense, &gold, &x, &y, &file_day, &file_hour) != 11) {
        printf("Ошибка: повреждены характеристики героя в '%s'.\n", filename);
        fclose(f);
        return 0;
    }

    int inv[INVENTORY_SIZE] = { 0 };
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (fscanf(f, "%d", &inv[i]) != 1 || inv[i] < 0) {
            printf("Ошибка: повреждён инвентарь в '%s'.\n", filename);
            fclose(f);
            return 0;
        }
    }

    struct Stats st;
    memset(&st, 0, sizeof(st));
    if (fscanf(f, "%d %d %d %d %d %d %d %lf %lf",
        &st.total_steps, &st.resources_gathered, &st.heals_collected,
        &st.monsters_defeated, &st.max_floor, &st.max_damage_dealt,
        &st.max_damage_taken, &st.best_floor_time_sec, &st.total_play_time_sec) != 9) {
        printf("Ошибка: повреждена статистика в '%s'.\n", filename);
        fclose(f);
        return 0;
    }
    fclose(f);

    if (max_hp <= 0 || max_stamina <= 0 || hp < 0 || stamina < 0 || file_day < 1 || file_hour < 0 || file_hour > 23) {
        printf("Ошибка: некорректные значения в файле '%s'.\n", filename);
        return 0;
    }

    struct Player* loaded = create_player();
    if (loaded == NULL) {
        return 0;
    }

    strncpy(loaded->name, name, NAME_LEN - 1);
    loaded->name[NAME_LEN - 1] = '\0';
    loaded->hp = hp;
    loaded->max_hp = max_hp;
    loaded->stamina = stamina;
    loaded->max_stamina = max_stamina;
    loaded->attack = attack;
    loaded->defense = defense;
    loaded->gold = gold;
    loaded->x = x;
    loaded->y = y;
    memcpy(loaded->inventory, inv, sizeof(inv));
    loaded->buff.type = EFFECT_HEALTHY;
    loaded->buff.turns_left = 0;
    loaded->stats = st;

    if (*player != NULL) {
        destroy_player(player);
    }

    *player = loaded;
    *day = file_day;
    *hour = file_hour;
    return 1;
}