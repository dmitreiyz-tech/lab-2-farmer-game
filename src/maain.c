#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define INVENTORY_SIZE 10
#define TOTAL_ITEMS 10
#define MAX_MENU_CHOICE 10

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define OBSTACLE_CHANCE_PERCENT 20
#define REQUIRED_WRAPS_FOR_PORTAL 3

#define CELL_EMPTY '.'
#define CELL_TREE 'T'
#define CELL_ROCK 'R'
#define CELL_HERO '@'
#define CELL_CAMPFIRE '^'
#define CELL_PORTAL 'P'

void load_item_catalog(char item_names[TOTAL_ITEMS][32]);
void show_clock(int current_day, int current_hour);
void pass_time(int* current_day, int* current_hour);
void show_inventory(const int inventory[], const char item_names[TOTAL_ITEMS][32]);
void place_item(int inventory[]);
void clear_slot(int inventory[]);
void audit_resource_by_id(const int inventory[]);
void search_item_by_name(const int inventory[], const char item_names[TOTAL_ITEMS][32]);
void write_diary(const char* farmer_name, int current_day, int current_hour, const int inventory[], const char item_names[TOTAL_ITEMS][32]);
void check_crafting_recipes(const int inventory[], const char item_names[TOTAL_ITEMS][32]);

char** create_map(int height, int width);
void free_map(char** map, int height);
void place_random_object(char** map, int height, int width, char symbol, int* out_y, int* out_x);
void generate_forest_map(char** map, int height, int width);
void spawn_hero(char** map, int height, int width, int* hero_y, int* hero_x);
void render_map(char** map, int height, int width, int hero_y, int hero_x, int distance, int wraps, int portal_active);
char get_safe_command(void);
int is_walkable(char cell);
int apply_torus_coords(int* new_y, int* new_x, int height, int width);
void start_adventure(void);

int get_safe_int(const char* prompt, int min_val, int max_val) {
    int value;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &value) != 1) {
            printf("Ошибка: введено не число! Попробуйте снова: ");
            while (getchar() != '\n');
            continue;
        }
        if (value < min_val || value > max_val) {
            printf("Ошибка: выберите число от %d до %d: ", min_val, max_val);
            continue;
        }
        return value;
    }
}

int main() {
    system("chcp 65001 > nul");
    srand((unsigned int)time(NULL));

    char farmer_name[32];
    printf("Введите имя вашего фермера: ");
    if (scanf("%31s", farmer_name) != 1) {
        strcpy(farmer_name, "Фермер");
    }

    int current_day = 3;
    int current_hour = 8;
    int inventory[INVENTORY_SIZE] = { 1, 2, 3, 0, 4, 5, 0, 7, 1, 9 };

    char item_names[TOTAL_ITEMS][32] = {
        {"Пусто"}, {"Дерево"}, {"Камень"}, {"Семена"}, {"Пшеница"},
        {"Яблоко"}, {"Лопата"}, {"Вода"}, {"Удобрение"}, {"Золото"}
    };

    load_item_catalog(item_names);

    int choice = -1;

    while (1) {
        printf("\n=== ВЕСЕЛЫЙ ФЕРМЕР (Имя: %s) [День: %d] ===\n", farmer_name, current_day);
        printf("[1] Посмотреть на часы\n");
        printf("[2] Промотать время (Поработать)\n");
        printf("[3] Посмотреть инвентарь\n");
        printf("[4] Положить предмет в слот\n");
        printf("[5] Выбросить предмет\n");
        printf("[6] Ревизия ресурсов\n");
        printf("[7] Поиск предмета по названию\n");
        printf("[8] Записать состояние в дневник (diary.txt)\n");
        printf("[9] Проверка рецептов крафта\n");
        printf("[10] Отправиться в приключение (Лес-кольцо)\n");
        printf("[0] Выход\n");

        choice = get_safe_int("Выберите пункт: ", 0, MAX_MENU_CHOICE);

        switch (choice) {
        case 0:
            printf("Выход из игры. До свидания!\n");
            return 0;
        case 1:
            show_clock(current_day, current_hour);
            break;
        case 2:
            pass_time(&current_day, &current_hour);
            break;
        case 3:
            show_inventory(inventory, item_names);
            break;
        case 4:
            place_item(inventory);
            break;
        case 5:
            clear_slot(inventory);
            break;
        case 6:
            audit_resource_by_id(inventory);
            break;
        case 7:
            search_item_by_name(inventory, item_names);
            break;
        case 8:
            write_diary(farmer_name, current_day, current_hour, inventory, item_names);
            break;
        case 9:
            check_crafting_recipes(inventory, item_names);
            break;
        case 10:
            start_adventure();
            break;
        default:
            printf("Неверный пункт!\n");
        }
    }
    return 0;
}

void load_item_catalog(char item_names[TOTAL_ITEMS][32]) {
    FILE* f = fopen("items.txt", "r");
    if (f == NULL) return;
    int id;
    char name[32];
    while (fscanf(f, "%d %31s", &id, name) == 2) {
        if (id >= 0 && id < TOTAL_ITEMS) {
            strncpy(item_names[id], name, sizeof(item_names[id]) - 1);
            item_names[id][sizeof(item_names[id]) - 1] = '\0';
        }
    }
    fclose(f);
}

// --- ПУНКТ 1: ПОСМОТРЕТЬ НА ЧАСЫ
void show_clock(int current_day, int current_hour) {
    printf("День %d, %02d:00\n", current_day, current_hour);
}

// --- ПУНКТ 2: ПРОМОТАТЬ ВРЕМЯ
void pass_time(int* current_day, int* current_hour) {
    int hours = get_safe_int("Сколько часов поработать? ", 1, 168);
    *current_hour += hours;
    if (*current_hour >= 24) {
        *current_day += *current_hour / 24;
        *current_hour %= 24;
    }
    printf("Время обновлено. День %d, %02d:00\n", *current_day, *current_hour);
}

// --- ПУНКТ 3: ПОСМОТРЕТЬ ИНВЕНТАРЬ
void show_inventory(const int inventory[], const char item_names[TOTAL_ITEMS][32]) {
    printf("--- Инвентарь ---\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = inventory[i];
        const char* name = (id >= 0 && id < TOTAL_ITEMS) ? item_names[id] : "Неизвестно";
        printf("Слот %d: [%d] (%s)\n", i, id, name);
    }
}

// --- ПУНКТ 4: ПОЛОЖИТЬ ПРЕДМЕТ В СЛОТ
void place_item(int inventory[]) {
    int slot = get_safe_int("Слот (0-9): ", 0, INVENTORY_SIZE - 1);
    int id = get_safe_int("ID предмета (0-9): ", 0, TOTAL_ITEMS - 1);
    inventory[slot] = id;
    printf("Предмет успешно добавлен в слот %d!\n", slot);
}

// --- ПУНКТ 5: ВЫБРОСИТЬ ПРЕДМЕТ
void clear_slot(int inventory[]) {
    int slot = get_safe_int("Слот для очистки (0-9): ", 0, INVENTORY_SIZE - 1);
    inventory[slot] = 0;
    printf("Слот %d очищен!\n", slot);
}

// --- ПУНКТ 6: РЕВИЗИЯ РЕСУРСОВ ПО ID
void audit_resource_by_id(const int inventory[]) {
    int target = get_safe_int("ID предмета для поиска (0-9): ", 0, TOTAL_ITEMS - 1);
    printf("Слоты: ");
    int count = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inventory[i] == target) {
            printf("%d ", i);
            count++;
        }
    }
    printf("\nВсего: %d\n", count);
}

// --- ПУНКТ 7: ПОИСК ПРЕДМЕТА ПО НАЗВАНИЮ
void search_item_by_name(const int inventory[], const char item_names[TOTAL_ITEMS][32]) {
    char query[32];
    printf("Введите название для поиска: ");
    if (scanf("%31s", query) != 1) return;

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
        if (inventory[i] == found_id) {
            printf("%d ", i);
            count++;
        }
    }
    printf("(Всего: %d)\n", count);
}

// --- ПУНКТ 8: ЗАПИСАТЬ СОСТОЯНИЕ
void write_diary(const char* farmer_name, int current_day, int current_hour, const int inventory[], const char item_names[TOTAL_ITEMS][32]) {
    FILE* df = fopen("diary.txt", "a");
    if (df == NULL) {
        printf("Ошибка открытия diary.txt!\n");
        return;
    }

    fprintf(df, "Фермер: %s | День: %d, Время: %02d:00\n", farmer_name, current_day, current_hour);
    fprintf(df, "Инвентарь: ");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(df, "[%d:%s] ", inventory[i], item_names[inventory[i]]);
    }
    fprintf(df, "\n-------------------\n");
    fclose(df);

    printf("\n--- Запись в дневнике (diary.txt) ---\n");
    printf("Фермер: %s | День: %d, Время: %02d:00\n", farmer_name, current_day, current_hour);
    printf("Инвентарь: ");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        printf("[%d:%s] ", inventory[i], item_names[inventory[i]]);
    }
    printf("\n-----------------------------------\n");
    printf("Успешно записано в diary.txt и выведено на экран!\n");
}

// --- ПУНКТ 9: ПРОВЕРКА РЕЦЕПТОВ КРАФТА
void check_crafting_recipes(const int inventory[], const char item_names[TOTAL_ITEMS][32]) {
    FILE* in = fopen("input.txt", "r");
    if (in == NULL) {
        printf("Ошибка: файл input.txt не найден!\n");
        return;
    }

    FILE* out = fopen("output.txt", "w");
    if (out == NULL) {
        printf("Ошибка: не удалось создать output.txt!\n");
        fclose(in);
        return;
    }

    int inv_counts[TOTAL_ITEMS] = { 0 };
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = inventory[i];
        if (id >= 0 && id < TOTAL_ITEMS) {
            inv_counts[id]++;
        }
    }

    char line[256];
    fprintf(out, "=== РЕЗУЛЬТАТЫ ПРОВЕРКИ РЕЦЕПТОВ КРАФТА ===\n");

    while (fgets(line, sizeof(line), in) != NULL) {
        line[strcspn(line, "\r\n")] = 0;
        if (strlen(line) == 0) continue;

        char recipe_name[64];
        char* colon = strchr(line, ':');
        if (colon == NULL) continue;

        int name_len = (int)(colon - line);
        if (name_len >= (int)sizeof(recipe_name)) name_len = (int)sizeof(recipe_name) - 1;
        strncpy(recipe_name, line, name_len);
        recipe_name[name_len] = '\0';

        int req_counts[TOTAL_ITEMS] = { 0 };
        char* ptr = colon + 1;
        int req_id;
        while (sscanf(ptr, "%d", &req_id) == 1) {
            if (req_id >= 0 && req_id < TOTAL_ITEMS) {
                req_counts[req_id]++;
            }
            while (*ptr != '\0' && *ptr != ' ' && *ptr != '\t') ptr++;
            while (*ptr == ' ' || *ptr == '\t') ptr++;
        }

        int possible = 1;
        char missing_details[256] = "";
        int first_missing = 1;

        for (int i = 0; i < TOTAL_ITEMS; i++) {
            if (req_counts[i] > inv_counts[i]) {
                possible = 0;
                int diff = req_counts[i] - inv_counts[i];
                const char* miss_name = (i >= 0 && i < TOTAL_ITEMS) ? item_names[i] : "Неизвестно";

                char temp[64];
                snprintf(temp, sizeof(temp), "%s (%d шт.)", miss_name, diff);

                if (first_missing) {
                    snprintf(missing_details, sizeof(missing_details), "%s", temp);
                    first_missing = 0;
                }
                else {
                    strncat(missing_details, ", ", sizeof(missing_details) - strlen(missing_details) - 1);
                    strncat(missing_details, temp, sizeof(missing_details) - strlen(missing_details) - 1);
                }
            }
        }

        if (possible) {
            fprintf(out, "Рецепт \"%s\": [ДОСТУПНО]\n", recipe_name);
        }
        else {
            fprintf(out, "Рецепт \"%s\": [НЕ ХВАТАЕТ РЕСУРСОВ] (не хватает: %s)\n", recipe_name, missing_details);
        }
    }

    fclose(in);
    fclose(out);
    printf("Проверка рецептов завершена! Результаты записаны в output.txt.\n");
}

// --- ПУНКТ 10: ПРИКЛЮЧЕНИЕ (ЛЕС-КОЛЬЦО) ---
char** create_map(int height, int width) {
    char** map = (char**)malloc(height * sizeof(char*));
    if (map == NULL) {
        printf("Ошибка выделения памяти под строки карты!\n");
        return NULL;
    }
    for (int i = 0; i < height; i++) {
        map[i] = (char*)mall33333oc(width * sizeof(char));
        if (map[i] == NULL) {
            printf("Ошибка выделения памяти под столбцы карты!\n");
            for (int j = 0; j < i; j++) {
                free(map[j]);
            }
            free(map);
            return NULL;
        }
    }
    return map;
}
// Очистка карты и освобождение памяти
void free_map(char** map, int height) {
    if (map == NULL) return;
    for (int i = 0; i < height; i++) {
        free(map[i]);
    }
    free(map);
}

void place_random_object(char** map, int height, int width, char symbol, int* out_y, int* out_x) {
    while (1) {
        int r = rand() % height;
        int c = rand() % width;
        if (map[r][c] == CELL_EMPTY) {
            map[r][c] = symbol;
            if (out_y != NULL) *out_y = r;
            if (out_x != NULL) *out_x = c;
            break;
        }
    }
}

void generate_forest_map(char** map, int height, int width) {
    int empty_count = 0;
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            int roll = rand() % 100;
            if (roll < OBSTACLE_CHANCE_PERCENT) {
                map[i][j] = (rand() % 2 == 0) ? CELL_TREE : CELL_ROCK;
            }
            else {
                map[i][j] = CELL_EMPTY;
                empty_count++;
            }
        }
    }

    if (empty_count < 3) {
        map[0][0] = CELL_EMPTY;
        map[0][1] = CELL_EMPTY;
        map[1][0] = CELL_EMPTY;
    }

    place_random_object(map, height, width, CELL_CAMPFIRE, NULL, NULL);
}

void spawn_hero(char** map, int height, int width, int* hero_y, int* hero_x) {
    while (1) {
        int r = rand() % height;
        int c = rand() % width;
        if (map[r][c] == CELL_EMPTY) {
            *hero_y = r;
            *hero_x = c;
            break;
        }
    }
}

void render_map(char** map, int height, int width, int hero_y, int hero_x, int distance, int wraps, int portal_active) {
    printf("\n=== ЛЕС-КОЛЬЦО (%dx%d) | Дальность от дома: %d ===\n", height, width, distance);
    printf("Переходов через край: %d/%d | Портал (P): %s\n",
        wraps, REQUIRED_WRAPS_FOR_PORTAL, portal_active ? "ОТКРЫТ" : "Скрыт");
    printf("Обозначения: [@] Герой | [^] Костер (выход Q) | [P] Портал | [T]/[R] Препятствия\n\n");

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            if (i == hero_y && j == hero_x) {
                printf("%c ", CELL_HERO);
            }
            else {
                printf("%c ", map[i][j]);
            }
        }
        printf("\n");
    }
}

char get_safe_command(void) {
    char buffer[32];
    while (1) {
        printf("\nВаш ход (W - вверх, A - влево, S - вниз, D - вправо, Q - домой с костра): ");
        if (scanf("%31s", buffer) != 1) {
            while (getchar() != '\n');
            continue;
        }
        if (strlen(buffer) == 1) {
            char cmd = (char)toupper((unsigned char)buffer[0]);
            if (cmd == 'W' || cmd == 'A' || cmd == 'S' || cmd == 'D' || cmd == 'Q') {
                return cmd;
            }
        }
        printf("Ошибка: введите одну букву (W, A, S, D или Q)!\n");
    }
}

int is_walkable(char cell) {
    return (cell != CELL_TREE && cell != CELL_ROCK);
}

int apply_torus_coords(int* new_y, int* new_x, int height, int width) {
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

void start_adventure(void) {
    int height = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    int width = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);

    char** map = create_map(height, width);
    if (map == NULL) return;

    int hero_y = 0, hero_x = 0;
    int distance_from_home = 0;
    int border_crossings = 0;
    int portal_spawned = 0;

    generate_forest_map(map, height, width);
    spawn_hero(map, height, width, &hero_y, &hero_x);

    int running = 1;
    while (running) {
        render_map(map, height, width, hero_y, hero_x, distance_from_home, border_crossings, portal_spawned);
        char cmd = get_safe_command();

        if (cmd == 'Q') {
            if (map[hero_y][hero_x] == CELL_CAMPFIRE) {
                printf("Вы отдохнули у костра (^) и вернулись домой! Пройдено карт леса: %d\n", distance_from_home);
                running = 0;
            }
            else {
                printf("Выход домой (Q) работает только на клетке лагеря/костра (^)!\n");
            }
            continue;
        }

        int new_y = hero_y;
        int new_x = hero_x;

        if (cmd == 'W') new_y--;
        else if (cmd == 'S') new_y++;
        else if (cmd == 'A') new_x--;
        else if (cmd == 'D') new_x++;

        int crossed_edge = apply_torus_coords(&new_y, &new_x, height, width);

        if (!is_walkable(map[new_y][new_x])) {
            printf("Путь преграждает препятствие (%c)!\n", map[new_y][new_x]);
            continue;
        }

        hero_y = new_y;
        hero_x = new_x;

        if (crossed_edge) {
            border_crossings++;
            printf("Кольцевой переход через край леса! Всего переходов: %d\n", border_crossings);

            if (border_crossings >= REQUIRED_WRAPS_FOR_PORTAL && !portal_spawned) {
                while (1) {
                    int py = rand() % height;
                    int px = rand() % width;
                    if (map[py][px] == CELL_EMPTY && (py != hero_y || px != hero_x)) {
                        map[py][px] = CELL_PORTAL;
                        portal_spawned = 1;
                        printf("Вы заблудились! В лесу появился портал (P)!\n");
                        break;
                    }
                }
            }
        }

        if (map[hero_y][hero_x] == CELL_PORTAL) {
            printf("Вы вошли в портал (P)! Генерация нового участка леса...\n");

            free_map(map, height);

            height = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
            width = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);

            map = create_map(height, width);
            if (map == NULL) {
                return;
            }

            distance_from_home++;
            border_crossings = 0;
            portal_spawned = 0;

            generate_forest_map(map, height, width);
            spawn_hero(map, height, width, &hero_y, &hero_x);
        }
    }

    free_map(map, height);
}