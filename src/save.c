#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "save.h"

#ifdef _WIN32
#include <direct.h>
#define MKDIR_SAVE_DIR(dir) _mkdir(dir)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MKDIR_SAVE_DIR(dir) mkdir((dir), 0755)
#endif

#define SAVE_DIR_NAME "saves"
#define SAVE_PATH_CAP 260

static int ensure_saves_dir_exists(void) {
    if (MKDIR_SAVE_DIR(SAVE_DIR_NAME) == 0) {
        return 1;
    }
    FILE* probe = fopen(SAVE_DIR_NAME "/.probe", "w");
    if (probe != NULL) {
        fclose(probe);
        remove(SAVE_DIR_NAME "/.probe");
        return 1;
    }
    return 0;
}

static void build_saves_path(const char* filename, char* out, size_t cap) {
    if (strncmp(filename, "saves/", 6) == 0 || strncmp(filename, "saves\\", 6) == 0 ||
        strchr(filename, '/') != NULL || strchr(filename, '\\') != NULL) {
        snprintf(out, cap, "%s", filename);
    }
    else {
        snprintf(out, cap, "%s/%s", SAVE_DIR_NAME, filename);
    }
}

static FILE* open_save_for_read(const char* filename, char* resolved_path, size_t cap) {
    FILE* f = fopen(filename, "r");
    if (f != NULL) {
        snprintf(resolved_path, cap, "%s", filename);
        return f;
    }

    char fallback[SAVE_PATH_CAP];
    build_saves_path(filename, fallback, sizeof(fallback));
    if (strcmp(fallback, filename) != 0) {
        f = fopen(fallback, "r");
        if (f != NULL) {
            snprintf(resolved_path, cap, "%s", fallback);
            return f;
        }
    }

    snprintf(resolved_path, cap, "%s", fallback);
    return NULL;
}

int save_game(const char* filename, const struct Player* player, int day, int hour, double session_elapsed) {
    if (filename == NULL || filename[0] == '\0' || player == NULL) {
        return 0;
    }

    char path[SAVE_PATH_CAP];
    build_saves_path(filename, path, sizeof(path));

    if (!ensure_saves_dir_exists()) {
        printf("Ошибка: не удалось создать или открыть папку '%s'.\n", SAVE_DIR_NAME);
        return 0;
    }

    FILE* f = fopen(path, "w");
    if (f == NULL) {
        printf("Ошибка: не удалось открыть файл '%s' для записи.\n", path);
        return 0;
    }

    double total_time = player->stats.total_play_time_sec + (session_elapsed > 0.0 ? session_elapsed : 0.0);

    fprintf(f, "SAVE_V2\n");
    fprintf(f, "%s\n", player->name);
    fprintf(f, "%d %d %d %d %d %d %d %d %d %d %d\n",
        player->hp, player->max_hp, player->stamina, player->max_stamina,
        player->attack, player->defense, player->gold, player->x, player->y, day, hour);

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(f, "%d%c", player->inventory[i], (i == INVENTORY_SIZE - 1) ? '\n' : ' ');
    }

    fprintf(f, "%d %d\n", (int)player->buff.type, player->buff.turns_left);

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

    char path[SAVE_PATH_CAP];
    FILE* f = open_save_for_read(filename, path, sizeof(path));
    if (f == NULL) {
        printf("Ошибка: файл сохранения '%s' не найден (проверьте папку '%s').\n", path, SAVE_DIR_NAME);
        return 0;
    }

    char header[32] = { 0 };
    if (fscanf(f, "%31s", header) != 1 ||
        (strcmp(header, "SAVE_V2") != 0 && strcmp(header, "SAVE_V1") != 0)) {
        printf("Ошибка: файл '%s' повреждён или имеет неверный формат.\n", path);
        fclose(f);
        return 0;
    }
    int is_v2 = (strcmp(header, "SAVE_V2") == 0);

    int ch = fgetc(f);
    while (ch != '\n' && ch != EOF) {
        ch = fgetc(f);
    }

    char name[NAME_LEN] = { 0 };
    if (fgets(name, sizeof(name), f) == NULL) {
        printf("Ошибка: повреждено имя героя в '%s'.\n", path);
        fclose(f);
        return 0;
    }
    size_t len = strlen(name);
    while (len > 0 && (name[len - 1] == '\n' || name[len - 1] == '\r')) {
        name[--len] = '\0';
    }
    if (len == 0) {
        printf("Ошибка: пустое имя героя в '%s'.\n", path);
        fclose(f);
        return 0;
    }

    int hp, max_hp, stamina, max_stamina, attack, defense, gold, x, y, file_day, file_hour;
    if (fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d",
        &hp, &max_hp, &stamina, &max_stamina, &attack, &defense, &gold, &x, &y, &file_day, &file_hour) != 11) {
        printf("Ошибка: повреждены характеристики героя в '%s'.\n", path);
        fclose(f);
        return 0;
    }

    int inv[INVENTORY_SIZE] = { 0 };
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (fscanf(f, "%d", &inv[i]) != 1 || inv[i] < 0) {
            printf("Ошибка: повреждён инвентарь в '%s'.\n", path);
            fclose(f);
            return 0;
        }
    }

    enum StatusEffect buff_type = EFFECT_HEALTHY;
    int buff_turns = 0;
    if (is_v2) {
        int raw_type = 0;
        if (fscanf(f, "%d %d", &raw_type, &buff_turns) != 2 ||
            raw_type < EFFECT_HEALTHY || raw_type > EFFECT_VIGOR || buff_turns < 0) {
            printf("Ошибка: повреждены эффекты героя в '%s'.\n", path);
            fclose(f);
            return 0;
        }
        buff_type = (enum StatusEffect)raw_type;
        if (buff_turns == 0) {
            buff_type = EFFECT_HEALTHY;
        }
    }

    struct Stats st;
    memset(&st, 0, sizeof(st));
    if (fscanf(f, "%d %d %d %d %d %d %d %lf %lf",
        &st.total_steps, &st.resources_gathered, &st.heals_collected,
        &st.monsters_defeated, &st.max_floor, &st.max_damage_dealt,
        &st.max_damage_taken, &st.best_floor_time_sec, &st.total_play_time_sec) != 9) {
        printf("Ошибка: повреждена статистика в '%s'.\n", path);
        fclose(f);
        return 0;
    }
    fclose(f);

    if (max_hp <= 0 || max_stamina <= 0 || hp < 0 || stamina < 0 || file_day < 1 || file_hour < 0 || file_hour > 23) {
        printf("Ошибка: некорректные значения в файле '%s'.\n", path);
        return 0;
    }

    struct Player* loaded = create_player_empty();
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
    loaded->buff.type = buff_type;
    loaded->buff.turns_left = buff_turns;
    loaded->stats = st;

    if (*player != NULL) {
        destroy_player(player);
    }

    *player = loaded;
    *day = file_day;
    *hour = file_hour;
    return 1;
}