#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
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