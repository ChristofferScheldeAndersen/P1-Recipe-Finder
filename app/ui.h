#ifndef MEAL_PLANNING_UI_H
#define MEAL_PLANNING_UI_H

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

// Struct which contains the program's three windows
typedef struct {
    WINDOW *menu;
    WINDOW *info;
    WINDOW *action;
} Windows;

// Initialization and cleanup
int initialize_ncurses(void);
void initialize_colors(void);
void show_welcome_screen(void);
int create_windows(Windows *windows);
void cleanup_ncurses(Windows windows);

// Windows and text
void draw_window(WINDOW *window, const char *title);
void print_line(WINDOW *window, int row, int col, const char *text);
void show_message(WINDOW *action, const char *message);
int read_input(WINDOW *action, char *input, int size);
int read_search(WINDOW *action, char *input, int size);

// Main menu
void draw_menu(WINDOW *menu, int selected, int ingredient_count,
    int profile_activated, int preferences_activated, const int visible[]);
void draw_information(Windows windows, int selected);
void run_menu(Windows windows, cJSON *meals);

// Ingredients
void input_ingredients(WINDOW *action, StringList *chosen);
void display_ingredients(WINDOW *action, const char *title, StringList found, StringList *chosen,
    int selected, int first, int search, const char *labels[], int buttons);
int select_ingredients(WINDOW *action, StringList found, StringList *chosen);

// Recipes
void display_best_recipes(WINDOW *action, cJSON *meals, StringList chosen, UserPreferences preferences);
void show_recipe(WINDOW *action, cJSON *recipe);
void print_recipe_text(WINDOW *action, const char *text, int *row, int offset);

// User profile
int profile_menu(WINDOW *action, User users[], int count);
int create_user(WINDOW *action, User *user, StringList categories, StringList areas);
void user_profile(WINDOW *action, StringList categories, StringList areas, User users[], int *user_count,
    User **selected_user, UserPreferences *preferences, int *profile_activated, int *preferences_activated);
void draw_profile_status(Windows windows, int selected, User *selected_user, int profile_activated);

// Editing user profiles
int profile_options(WINDOW *action, const char *name);
int edit_list(WINDOW *action, const char *title, StringList options, StringList *chosen, int search,
    const char *next_label, const char *save_label);
int edit_allergy_search(WINDOW *action, StringList *chosen, const char *save_label);
int edit_user(WINDOW *action, User *user, StringList categories, StringList areas,
    const char *save_label, int save_every_step);

#endif
