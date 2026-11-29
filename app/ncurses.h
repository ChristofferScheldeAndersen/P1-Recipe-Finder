#ifndef MEAL_PLANNING_NCURSES_H
#define MEAL_PLANNING_NCURSES_H

#include <ncurses/ncurses.h>
#include "backend.h"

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

#endif