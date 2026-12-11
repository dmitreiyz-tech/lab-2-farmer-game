#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "utils.h"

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

void load_item_catalog(char item_names[TOTAL_ITEMS][NAME_LEN]) {
    FILE* f = fopen("items.txt", "r");
    if (f == NULL) return;

    int id;
    char name[NAME_LEN];
    while (fscanf(f, "%d %31s", &id, name) == 2) {
        if (id >= 0 && id < TOTAL_ITEMS) {
            strncpy(item_names[id], name, NAME_LEN - 1);
            item_names[id][NAME_LEN - 1] = '\0';
        }
    }
    fclose(f);
}

void write_diary_entry(const char* farmer_name, int day, int hour, const int inventory[], const char item_names[TOTAL_ITEMS][NAME_LEN]) {
    FILE* df = fopen("diary.txt", "a");
    if (df == NULL) {
        printf("Ошибка открытия diary.txt!\n");
        return;
    }

    fprintf(df, "Фермер: %s | День: %d, Время: %02d:00\n", farmer_name, day, hour);
    fprintf(df, "Инвентарь: ");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = inventory[i];
        const char* label = (id >= 0 && id < TOTAL_ITEMS) ? item_names[id] : "Неизвестно";
        fprintf(df, "[%d:%s] ", id, label);
    }
    fprintf(df, "\n-------------------\n");
    fclose(df);

    printf("\n--- Запись в дневнике (diary.txt) ---\n");
    printf("Фермер: %s | День: %d, Время: %02d:00\n", farmer_name, day, hour);
    printf("Инвентарь: ");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = inventory[i];
        const char* label = (id >= 0 && id < TOTAL_ITEMS) ? item_names[id] : "Неизвестно";
        printf("[%d:%s] ", id, label);
    }
    printf("\n-----------------------------------\n");
    printf("Успешно записано в diary.txt и выведено на экран!\n");
}

void write_adventure_diary_summary(const char* farmer_name, int day, int floor, int harvested, int defeated, const char* outcome) {
    FILE* df = fopen("diary.txt", "a");
    if (df == NULL) {
        printf("Ошибка открытия diary.txt для записи отчёта о походе!\n");
        return;
    }

    fprintf(df, "[ПОХОД] Фермер: %s | День: %d | Этаж: %d | Добыто ресурсов: %d | Побеждено врагов: %d | Итог: %s\n",
        farmer_name, day, floor, harvested, defeated, outcome);
    fclose(df);
}

void check_crafting_recipes(const int inventory[], const char item_names[TOTAL_ITEMS][NAME_LEN]) {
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

    char line[LINE_BUF_LEN];
    fprintf(out, "=== РЕЗУЛЬТАТЫ ПРОВЕРКИ РЕЦЕПТОВ КРАФТА ===\n");

    while (fgets(line, sizeof(line), in) != NULL) {
        line[strcspn(line, "\r\n")] = 0;
        if (strlen(line) == 0) continue;

        char recipe_name[RECIPE_NAME_LEN];
        char* colon = strchr(line, ':');
        if (colon == NULL) continue;

        int name_len = (int)(colon - line);
        if (name_len >= (int)sizeof(recipe_name)) {
            name_len = (int)sizeof(recipe_name) - 1;
        }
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
        char missing_details[LINE_BUF_LEN] = "";
        int first_missing = 1;

        for (int i = 0; i < TOTAL_ITEMS; i++) {
            if (req_counts[i] > inv_counts[i]) {
                possible = 0;
                int diff = req_counts[i] - inv_counts[i];
                const char* miss_name = (i >= 0 && i < TOTAL_ITEMS) ? item_names[i] : "Неизвестно";

                char temp[SMALL_BUF_LEN];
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