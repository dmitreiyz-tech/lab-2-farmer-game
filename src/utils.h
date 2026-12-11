#ifndef UTILS_H
#define UTILS_H

#define NAME_LEN 32
#define LINE_BUF_LEN 256
#define RECIPE_NAME_LEN 64
#define SMALL_BUF_LEN 64
#define INVENTORY_SIZE 10
#define TOTAL_ITEMS 10

#define START_DAY 3
#define START_HOUR 8
#define SLEEP_HOUR 8
#define CURFEW_HOUR 2
#define HOURS_IN_DAY 24
#define MAX_WAIT_HOURS 168

enum MenuChoice {
    MENU_EXIT = 0,
    MENU_CREATE_PLAYER = 1,
    MENU_PLAYER_CARD = 2,
    MENU_TIME = 3,
    MENU_PLACE_ITEM = 4,
    MENU_CLEAR_SLOT = 5,
    MENU_AUDIT_ID = 6,
    MENU_SEARCH_NAME = 7,
    MENU_DIARY = 8,
    MENU_CRAFT = 9,
    MENU_ADVENTURE = 10
};

int get_safe_int(const char* prompt, int min_val, int max_val);
void load_item_catalog(char item_names[TOTAL_ITEMS][NAME_LEN]);
void write_diary_entry(const char* farmer_name, int day, int hour, const int inventory[], const char item_names[TOTAL_ITEMS][NAME_LEN]);
void write_adventure_diary_summary(const char* farmer_name, int day, int floor, int harvested, int defeated, const char* outcome);
void check_crafting_recipes(const int inventory[], const char item_names[TOTAL_ITEMS][NAME_LEN]);

#endif