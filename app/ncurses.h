#ifndef MEAL_PLANNING_NCURSES_H
#define MEAL_PLANNING_NCURSES_H

#include "backend.h"
#if __has_include(<ncurses.h>)
    #include <ncurses.h>
#elif __has_include(<ncurses/ncurses.h>)
    #include <ncurses/ncurses.h>
#elif __has_include(<ncursesw/ncurses.h>)
    #include <ncursesw/ncurses.h>
#else
    #error "ncurses header not found"
#endif

// Struct som indeholder programmets tre vinduer
typedef struct {
    WINDOW *menu;
    WINDOW *info;
    WINDOW *action;
} Windows;

// Opstart og afslutning
int initialize_ncurses(void);
void initialize_colors(void);
void show_welcome_screen(void);
int create_windows(Windows *windows);
void cleanup_ncurses(Windows windows);

// Vinduer og tekst
void draw_window(WINDOW *window, const char *title);
void print_line(WINDOW *window, int row, int col, const char *text);
void show_message(WINDOW *action, const char *message);
int read_input(WINDOW *action, char *input, int size);

// Hovedmenu
void draw_menu(WINDOW *menu, int selected, int ingredient_count);
void draw_information(Windows windows, int selected);
void run_menu(Windows windows, cJSON *meals);

// Ingredienser
void input_ingredients(WINDOW *action, StringList *chosen);
void display_ingredients(WINDOW *action, StringList found, StringList *chosen, int selected, int first);
int select_ingredients(WINDOW *action, StringList found, StringList *chosen);

// Opskrifter
void display_best_recipes(WINDOW *action, cJSON *meals, StringList chosen, UserPreferences preferences);
void show_recipe(WINDOW *action, cJSON *recipe);
void print_recipe_text(WINDOW *action, const char *text, int *row, int offset);

// Brugerprofil
void make_user(WINDOW *action);
int profile_menu(WINDOW *action, User users[], int count);
void display_options(WINDOW *action, const char *title, StringList options, StringList *chosen, int selected, int first);
void select_options(WINDOW *action, const char *title, StringList options, StringList *chosen);
void input_allergies(WINDOW *action, StringList *chosen);
int create_user(WINDOW *action, User *user, StringList categories, StringList areas);
void user_profile(WINDOW *action, StringList categories, StringList areas, User users[], int *user_count, User **selected_user, UserPreferences *preferences, int *profile_activated, int *preferences_activated);
void draw_profile_status(Windows windows, int selected, User *selected_user, int profile_activated);
void draw_preferences_status(Windows windows, int selected, int preferences_activated);

// Redigering af brugerprofil
int profile_options(WINDOW *action, const char *name);
int edit_list(WINDOW *action, const char *title, StringList options, StringList *chosen, int search, int has_next, const char *save_label);
int edit_allergy_search(WINDOW *action, StringList *chosen, const char *save_label);
int edit_user(WINDOW *action, User *user, StringList categories, StringList areas, const char *save_label);

#endif