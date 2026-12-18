#ifndef PLAYER_H
#define PLAYER_H

#include <time.h>
#include "utils.h"

#define BASE_MAX_HP 100
#define BASE_MAX_STAMINA 50
#define BASE_PLAYER_ATTACK 5
#define BASE_PLAYER_DEFENSE 2
#define START_GOLD 50
#define BUFF_DURATION_STEPS 10
#define EFFECT_CHANCE_PERCENT 5
#define POISON_HP_DAMAGE 2

enum StatusEffect {
    EFFECT_HEALTHY = 0,
    EFFECT_SPRAIN = 1,
    EFFECT_POISON = 2,
    EFFECT_VIGOR = 3
};

struct Buff {
    enum StatusEffect type;
    int turns_left;
};

struct Stats {
    int total_steps;
    int resources_gathered;
    int heals_collected;
    int monsters_defeated;
    int max_floor;
    int max_damage_dealt;
    int max_damage_taken;
    double best_floor_time_sec;
    double total_play_time_sec;
};

struct Player {
    char name[NAME_LEN];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int attack;
    int defense;
    int gold;
    int x;
    int y;
    int inventory[INVENTORY_SIZE];
    struct Buff buff;
    struct Stats stats;
    time_t session_start_time;
};

struct Player* create_player(void);
struct Player* create_player_empty(void);
void init_player(struct Player* player, const char* name);
void destroy_player(struct Player** player);
void print_player_stats(const struct Player* player, double play_time_sec);
const char* get_effect_name(enum StatusEffect effect);
int ensure_player_exists(const struct Player* player);
void show_player_card(const struct Player* player, int day, int hour, const char item_names[TOTAL_ITEMS][NAME_LEN]);
void manage_time_menu(struct Player* player, int* day, int* hour);
void place_item_in_slot(struct Player* player);
void clear_inventory_slot(struct Player* player);
void audit_resource_by_id(const struct Player* player);
void search_item_by_name(const struct Player* player, const char item_names[TOTAL_ITEMS][NAME_LEN]);
void apply_step_effects(struct Player* player, int base_stamina_cost, int roll_max);
int add_item_to_inventory(struct Player* player, int item_id);
void record_damage_dealt(struct Player* player, int damage);
void record_damage_taken(struct Player* player, int damage);
void record_floor_time(struct Player* player, int floor_num, double elapsed_sec);

#endif