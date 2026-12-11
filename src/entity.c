#include <stdio.h>
#include <stdlib.h>
#include "entity.h"

struct Entity* create_entities_array(int count) {
    if (count <= 0) {
        return NULL;
    }
    struct Entity* arr = (struct Entity*)malloc((size_t)count * sizeof(struct Entity));
    if (arr == NULL) {
        printf("Ошибка выделения памяти под массив сущностей!\n");
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        arr[i].type = ENT_TREE;
        arr[i].symbol = SYM_TREE;
        arr[i].x = -1;
        arr[i].y = -1;
        arr[i].hp = 0;
        arr[i].max_hp = 0;
        arr[i].attack = 0;
        arr[i].defense = 0;
        arr[i].gold_reward = 0;
        arr[i].drop_item_id = 0;
        arr[i].is_alive = 0;
        arr[i].is_mimic = 0;
    }
    return arr;
}

void destroy_entities_array(struct Entity** entities) {
    if (entities == NULL || *entities == NULL) {
        return;
    }
    void* addr = (void*)(*entities);
    free(*entities);
    *entities = NULL;
    printf("Память массива сущностей по адресу %p освобождена\n", addr);
}