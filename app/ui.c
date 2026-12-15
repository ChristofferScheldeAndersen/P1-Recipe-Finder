#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "backend.h"
#include "ui.h"
#include "pdf_generator.h"
#include "cJSON.h"

/* Defines named constants instead of repeating numeric values. */
#define ESC 27
#define MENU_COUNT 5
#define RECIPE_COUNT 3
#define MAX_USERS 20

/* The user's selection in a list (returned by edit_list). */
#define LIST_BACK -1
#define LIST_NEXT 0
#define LIST_SAVE 1
#define LIST_ADD 2
#define LIST_STAY 3

static void erase_scroll_indicator(WINDOW *window);
static void draw_scroll_indicator(WINDOW *window,
                                  int position,
                                  int visible,
                                  int total);
static void clear_scroll_indicator(WINDOW *window);

/* Initializes ncurses and checks the terminal size. */

int initialize_ncurses(void) {
    if (initscr() == NULL) {
        return 0;
    }

    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);

    if (LINES < 26 || COLS < 80) {
        endwin();
        puts("Terminal must be at least 80x26.");
        return 0;
    }

    return 1;
}


/* Defines the program's colors. */
void initialize_colors(void) {
    if (has_colors()) {
        start_color();

        init_pair(1, COLOR_WHITE, COLOR_BLACK);
        init_pair(3, COLOR_GREEN, COLOR_BLACK);
        init_pair(5, COLOR_YELLOW, COLOR_BLACK);

        bkgd(COLOR_PAIR(1));
        erase();
        refresh();
    }
}


/* Displays the welcome screen and waits for Space. */

void show_welcome_screen(void) {
    const char *title = "[ MEAL PLANNING PROGRAM ]";
    const char *welcome = "Welcome to our meal planning program";
    const char *prompt = "Press SPACE to show menu";

    int height = LINES - 3;
    int width = COLS - 4;
    int start_y = 1;
    int start_x = 2;

    WINDOW *welcome_win = newwin(height, width, start_y, start_x);

    if (welcome_win == NULL) {
        return;
    }

    wbkgd(welcome_win, COLOR_PAIR(1));

    int middle = height / 2 - 2;
    int welcome_x = (width - strlen(welcome)) / 2;
    int title_x = (width - strlen(title)) / 2;
    int prompt_x = (width - strlen(prompt)) / 2;

    for (int i = 1; i <= middle; i++) {

        werase(welcome_win);
        box(welcome_win, 0, 0);

        mvwprintw(welcome_win, 0, title_x, "%s", title);
        mvwprintw(welcome_win, i, welcome_x, "%s", welcome);

        wrefresh(welcome_win);
        napms(60);
    }

    napms(500);

    wattron(welcome_win, COLOR_PAIR(3));

    mvwprintw(welcome_win, middle + 2, prompt_x, "%s", prompt);

    wattroff(welcome_win, COLOR_PAIR(3));

    wrefresh(welcome_win);

    int key;

    while ((key = wgetch(welcome_win)) != ' ') {
    }

    delwin(welcome_win);

    clear();
    refresh();
}


/* Creates the program's three windows. */
int create_windows(Windows *windows) {
    windows->menu = newwin(10, 35, 1, 2);
    windows->info = newwin(10, COLS - 40, 1, 38);
    windows->action = newwin(LINES - 13, COLS - 4, 11, 2);

    // Checks whether all windows were created
    if (windows->menu == NULL ||
        windows->info == NULL ||
        windows->action == NULL) {

        return 0;
    }

    // Sets the window background colors
    wbkgd(windows->menu, COLOR_PAIR(1));
    wbkgd(windows->info, COLOR_PAIR(1));
    wbkgd(windows->action, COLOR_PAIR(1));

    // Enables arrow key input
    keypad(windows->menu, TRUE);
    keypad(windows->action, TRUE);

    return 1;
}


/* Deletes the windows and shuts down ncurses. */
void cleanup_ncurses(Windows windows) {
    if (windows.menu != NULL) {
        delwin(windows.menu);
    }

    if (windows.info != NULL) {
        delwin(windows.info);
    }

    if (windows.action != NULL) {
        delwin(windows.action);
    }

    endwin();
}

/* Windows and text */
/* Clears a window and draws its border and heading. */
void draw_window(WINDOW *window, const char *title) {
    clear_scroll_indicator(window);

    werase(window);
    box(window, 0, 0);

    mvwaddnstr(window, 0, 2, title,
               getmaxx(window) - 4);
}

void print_text(WINDOW *parent, const char *text) {
    WINDOW *child = derwin(parent, getmaxy(parent) - 4, getmaxx(parent) - 6, 2, 3);

    if (child == NULL) return;

    waddstr(child, text);
    delwin(child);

}

/* Prints text without overwriting the window border. */
void print_line(WINDOW *window, int row, int col,
                const char *text) {
    int space = getmaxx(window) - col - 1;

    if (row > 0 &&
        row < getmaxy(window) - 1 &&
        space > 0) {

        mvwaddnstr(window, row, col, text, space);
    }
}

/* Displays a message and waits for a key press. */
void show_message(WINDOW *action, const char *message) {
    draw_window(action, "[ INFORMATION ]");

    print_line(action, 2, 3, message);

    print_line(action, getmaxy(action) - 3, 3,
               "Press any key to return.");

    wrefresh(action);
    wgetch(action);
}


/* Reads text input from the user. */
int read_input(WINDOW *action, char *input, int size) {
    int available = getmaxx(action) - 5;
    int limit = size - 1;

    // Limits input to the window width
    if (limit > available) {
        limit = available;
    }

    if (limit < 1) {
        return 0;
    }

    input[0] = '\0';

    wmove(action, 3, 3);
    wrefresh(action);

    echo();
    curs_set(1);

    int result = wgetnstr(action, input, limit);

    noecho();
    curs_set(0);

    // Returns 0 on error or empty input
    if (result == ERR || input[0] == '\0') {
        return 0;
    }

    return 1;
}


/* Reads a search query; Escape goes back.
   Returns 1 for text, 0 for an empty Enter and -1 for Escape. */
int read_search(WINDOW *action, char *input, int size) {
    wmove(action, 3, 3);
    curs_set(1);
    wrefresh(action);

    // Escape as the first key
    int key = wgetch(action);

    if (key == ESC || key == KEY_LEFT) {
        curs_set(0);
        return -1;
    }

    // Passes other keys to text input
    ungetch(key);

    if (!read_input(action, input, size)) {
        return 0;
    }

    // Escape pressed while entering text
    if (strchr(input, ESC) != NULL) {
        return -1;
    }

    return 1;
}


/* Main menu */
/* Draws the main menu and highlights the selected item.
   Menu items where the user has made a selection turn green. */
void draw_menu(WINDOW *menu, int selected, int ingredient_count,
               int profile_activated, int preferences_activated,
               const int visible[]) { // Needed to make interaction flow better; allows interaction with visibility
    const char *items[MENU_COUNT] = {
        "User Profile",
        "Preferences",
        "Type in Ingredients",
        "Calculate Best Recipes",
        "Exit"
    };

    // Which menu items are green (1 = green)
    int change_colour[MENU_COUNT] = {
        profile_activated,
        preferences_activated,
        ingredient_count > 0,
        0,
        0
    };

    draw_window(menu, "[ SELECTION MENU ]");

    for (int i = 0; i < MENU_COUNT; i++) {

        int row = i + 2;

        // Move Exit down by one row
        if (i == MENU_COUNT - 1) {
            row++;
        }

        // Leaves this menu row empty
        if (!visible[i]) {
            continue;
        }

        // Highlights the selected menu item
        if (i == selected) {
            wattron(menu, A_REVERSE);
        }

        // Colors the menu item green if the user has made a selection
        if (change_colour[i]) {
            wattron(menu, COLOR_PAIR(3));
        }

        mvwprintw(menu, row, 3, "%-29s", items[i]);

        // Displays the number of selected ingredients
        if (i == 2) {
            mvwprintw(menu, row , 24,
                      "(%d)", ingredient_count);
        }

        wattroff(menu, A_REVERSE);
        wattroff(menu, COLOR_PAIR(3));
    }

    wrefresh(menu);
}


/* Updates the information and action windows for the selected menu item. */
void draw_information(Windows windows, int selected) {
    const char *titles[MENU_COUNT] = {
        "[ USER PROFILES ]",
        "[ PREFERENCES ]",
        "[ INGREDIENT SEARCH ]",
        "[ 3 BEST RECIPES ]",
        "[ EXIT ]"
    };

    const char *descriptions[MENU_COUNT] = {
        "Create a user profile.",
        "Change preferences temporarily.",
        "Search for ingredients you have at home.",
        "Find recipes matching your ingredients.",
        "Exit the program."
    };

    int row = 2;

    draw_window(windows.info, "[ INFORMATION ]");

    print_recipe_text(windows.info,
                      descriptions[selected], &row, 0);

    draw_window(windows.action, titles[selected]);

    if (selected == 4) {
        print_line(windows.action, 2, 3,
               "Press ENTER or RIGHT to exit.");
    }
    else {
         print_line(windows.action, 2, 3,
               "Press ENTER or RIGHT to open.");
    }

    wrefresh(windows.info);
    wrefresh(windows.action);
}


/* Controls the main menu loop and calls the relevant functions. */
void run_menu(Windows windows, cJSON *meals) {
    StringList chosen = {0};
    UserPreferences preferences = {0};

    int selected = 0;
    int running = 1;

    // User profiles and available categories and cuisines
    User users[MAX_USERS] = {0};
    int user_count = read_users("users.txt", users, MAX_USERS);
    User *selected_user = NULL;
    int profile_activated = 0;
    int preferences_activated = 0;
    StringList categories = recipe_options(meals, "category");
    StringList areas = recipe_options(meals, "area");

    while (running) {

        int visible[MENU_COUNT] = {
            1,                  // User Profile
            1,                  // Preferences
            1,                  // Type in Ingredients
            chosen.count > 0,   // Calculate Best Recipes
            1                   // Exit
        };

        mvprintw(LINES - 2, 5,
                 "UP/DOWN: Navigate & Scroll | ENTER/RIGHT: Select | ESC/LEFT: Return");

        refresh();

        draw_menu(windows.menu, selected, chosen.count,
                  profile_activated, preferences_activated,
                  visible);
        draw_information(windows, selected);
        draw_profile_status(windows, selected,
                            selected_user, profile_activated);

        int key = wgetch(windows.menu);

        // Up arrow
        if (key == KEY_UP) {
            do {
                selected--;

                if (selected < 0) {
                    selected = MENU_COUNT - 1;
                }
            }
            while (!visible[selected]);
        }

        // Down arrow
        else if (key == KEY_DOWN) {
            do {
                selected++;

                if (selected == MENU_COUNT) {
                    selected = 0;
                }
            }
            while (!visible[selected]);
        }

        // Opens the selected menu item
        else if (key == '\n' ||
                 key == KEY_ENTER ||
                 key == KEY_RIGHT) {

            // Redraw menu without a highlighted item while using action window
            draw_menu(windows.menu, -1, chosen.count,
                      profile_activated, preferences_activated,
                      visible);

            switch (selected) {

                case 0:
                    user_profile(windows.action, categories, areas,
                                 users, &user_count, &selected_user,
                                 &preferences, &profile_activated,
                                 &preferences_activated);
                    break;

                case 1:
                    // Uses a temporary user to avoid modifying the saved profile
                    User temporary = {0};
                    temporary.preferences = preferences;

                    // The menu item turns green when changes are applied
                    if (edit_user(windows.action, &temporary,
                                  categories, areas,
                                  "[S = APPLY CHANGES AND EXIT]", 1)) {
                        preferences_activated = 1;
                    }

                    preferences = temporary.preferences;
                    break;

                case 2: {
                    input_ingredients(windows.action, &chosen);
                    break;
                }

                case 3:
                    display_best_recipes(windows.action,
                                         meals,
                                         chosen,
                                         preferences);
                    break;

                case 4:
                    running = 0;
                    break;
            }
        }
    }

    /* Frees ingredients and preferences */
    string_free(chosen);
    preferences_free(preferences);

    for (int i = 0; i < user_count; i++) {
        preferences_free(users[i].preferences);
    }

    string_free(categories);
    string_free(areas);
}

/* Ingredients */
/*  Ingredient search: calls the backend. */
void input_ingredients(WINDOW *action, StringList *chosen) {
    char input[100];

    // Checks whether the ingredient file exists
    FILE *file = fopen("ingredients.txt", "r");

    if (file == NULL) {
        show_message(action, "Could not open ingredients.txt.");
        return;
    }

    fclose(file);

    while (1) {

        draw_window(action, "[ INGREDIENT SEARCH ]");

        print_line(action, 2, 3,
                   "Type in your ingredients:");
        // Escape or an empty Enter returns to the menu
        if (read_search(action, input, sizeof(input)) != 1) {
            return;
        }

        /* Searches for ingredients in the backend */
        StringList found = search_ingredients(input);

        // Adds preselected ingredients
        add_preselected(chosen, input, found);

        // The user selects or deselects ingredients
        int add_more = select_ingredients(action, found, chosen);

        // Frees the temporary search results
        string_free(found);

        if (!add_more) {
            return;
        }
    }
}


/* Displays a checklist with buttons at the bottom.
   Used for ingredients, allergies, categories and cuisines.
   search indicates whether the list contains search results. */
void display_ingredients(WINDOW *action, const char *title,
                         StringList found, StringList *chosen,
                         int selected, int first, int search,
                         const char *labels[], int buttons) {
    int height = getmaxy(action);
    int visible = height - 7;

    // Three buttons require an extra line
    if (buttons > 2) {
        visible--;
    }

    char line[512];

    draw_window(action, title);

    if (search && found.count == 0) {
        print_line(action, 2, 3, "No matches found.");
    }

    else {
        snprintf(line, sizeof(line),
                 search ? "Matches: %d | Chosen: %d"
                        : "Options: %d | Chosen: %d",
                 found.count, chosen->count);

        print_line(action, 2, 3, line);
    }

    // Displays the options that fit in the window
    for (int i = first;
         i < found.count && i < first + visible;
         i++) {

        int checked = list_contains(*chosen, found.items[i]);

        // Highlights the option under the cursor
        if (i == selected) {
            wattron(action, A_REVERSE);
        }

        // Colors selected options green
        if (checked) {
            wattron(action, COLOR_PAIR(3));
        }

        char mark = ' ';

        if (checked) {
            mark = 'x';
        }

        snprintf(line, sizeof(line),
                 "%d. [%c] %s",
                 i + 1, mark, found.items[i]);

        print_line(action, 3 + i - first, 3, line);

        if (checked) {
            wattroff(action, COLOR_PAIR(3));
        }

        if (i == selected) {
            wattroff(action, A_REVERSE);
        }
    }

    // Displays the buttons at the bottom
    for (int j = 0; j < buttons; j++) {

        wattron(action, COLOR_PAIR(5));

        if (selected == found.count + j) {
            wattron(action, A_REVERSE);
        }

        print_line(action, height - 2 - buttons + j, 3, labels[j]);

        wattroff(action, A_REVERSE);
        wattroff(action, COLOR_PAIR(5));
    }
    wrefresh(action);
}


/* Handles the user's ingredient selection.
   Returns 1 for a new search and 0 to finish. */
int select_ingredients(WINDOW *action, StringList found,
                       StringList *chosen) {
    int result = edit_list(action, "[ CHOOSE INGREDIENTS ]",
                           found, chosen, 1, "[D = DONE]", NULL);

    // ADD MORE starts a new search
    return result == LIST_ADD;
}

/* Recipes */
/* Displays the three best recipes calculated by the backend. */
void display_best_recipes(WINDOW *action, cJSON *meals,
                          StringList chosen,
                          UserPreferences preferences) {
    if (chosen.count == 0) {

        show_message(action, "Please select ingredients first.");
        return;
    }

    RecipeResult best[RECIPE_COUNT] = {0};

    // Calculates the best recipes in the backend
    choose_best_recipes(meals, chosen, preferences,
                        RECIPE_COUNT, best);

    int available = 0;

    // Counts the recipes found
    for (int i = 0; i < RECIPE_COUNT; i++) {

        if (best[i].recipe != NULL) {
            available++;
        }
    }

    if (available == 0) {

        show_message(action, "No matching recipes found.");
    }

    else {
        int selected = 0;
        int opened = -1;
        int first = 0;
        int available_rows = getmaxy(action) - 4;
        int visible = (available_rows + 1) / 3;

        while (1) {
            if (selected < first) {
                first = selected;
            }

            if (selected >= first + visible) {
                first = selected - visible + 1;
            }

            draw_window(action, "[ YOUR BEST RECIPES ]");

            for (int i = first;
                 i < available && i < first + visible;
                 i++) {

                cJSON *name =
                    cJSON_GetObjectItem(best[i].recipe, "name");

                const char *recipe_name = "Unnamed recipe";

                if (cJSON_IsString(name)) {
                    recipe_name = name->valuestring;
                }

                // Combines the recipe name and number of matches
                char matches_string[1000];
                build_matches_string(best, i, matches_string);

                cJSON *category = cJSON_GetObjectItem(best[i].recipe, "category");
                char *recipe_category;
                if (cJSON_IsString(category)) {
                    recipe_category = category->valuestring;
                }

                cJSON *area = cJSON_GetObjectItem(best[i].recipe, "area");
                cJSON *country = cJSON_GetObjectItem(best[i].recipe, "country");
                char *recipe_area;
                if (cJSON_IsString(area)) {
                    recipe_area = area->valuestring;
                }
                else {
                    recipe_area = country->valuestring;
                }

                char first_line[512];
                char second_line[512];

                snprintf(first_line, sizeof(first_line),
                        "%d. %s - %s %s | Score: %.1lf",
                        i + 1,
                        recipe_name,
                        recipe_area,
                        recipe_category,
                        best[i].score);

                snprintf(second_line, sizeof(second_line),
                        "    Ingredient matches: %d/%d (%s)",
                        best[i].matching.count,
                        best[i].total_ingredients,
                        matches_string);

                // Previously opened recipe is green
                if (i == opened) {
                    wattron(action, COLOR_PAIR(3));
                }

                // Current cursor position is highlighted
                if (i == selected) {
                    wattron(action, A_REVERSE);
                }

                int row = 2 + (i - first) * 3;

                print_line(action, row, 3, first_line);
                print_line(action, row + 1, 3, second_line);

                if (i == selected) {
                    wattroff(action, A_REVERSE);
                }

                if (i == opened) {
                    wattroff(action, COLOR_PAIR(3));
                }
            }
            wrefresh(action);

            draw_scroll_indicator(action, first,
                                   visible, available);

            int key = wgetch(action);

            if (key == KEY_UP && selected > 0) {

                selected--;
            }

            else if (key == KEY_DOWN &&
                     selected < available - 1) {

                selected++;
            }

            else if (key == '\n' ||
                     key == KEY_ENTER ||
                     key == KEY_RIGHT) {

                opened = selected;

                cJSON *recipe_copy =
                    cJSON_Duplicate(best[selected].recipe, 1);

                if (recipe_copy != NULL) {
                    show_recipe(action, recipe_copy);
                    cJSON_Delete(recipe_copy);
                }
            }

            else if (key == ESC || key == KEY_LEFT) {

                break;
            }
        }
    }

    // Frees the temporary ingredient match lists
    for (int i = 0; i < RECIPE_COUNT; i++) {

        string_free(best[i].matching);
    }
}


/* Wraps longer text across multiple lines.
   Offset indicates how far the user has scrolled. */
void print_recipe_text(WINDOW *action, const char *text,
                       int *row, int offset) {
    int width = getmaxx(action) - 5;
    int bottom = getmaxy(action) - 2;

    while (*text) {

        int length = 0;

        // Determines how much text fits on the line
        while (length < width &&
               text[length] != '\0' &&
               text[length] != '\n') {

            length++;
        }

        // Attempts to split the text at a space
        if (length == width &&
            text[length] != '\0' &&
            text[length] != '\n') {

            int split = length;

            while (split > 0 && text[split] != ' ') {

                split--;
            }

            if (split > 0) {
                length = split;
            }
        }

        // Calculates the line position after scrolling
        int screen_row = *row - offset;

        if (screen_row >= 2 && screen_row < bottom) {

            mvwaddnstr(action, screen_row, 3, text, length);
        }

        (*row)++;

        // Moves on to the remaining text
        text += length;

        if (*text == '\n' || *text == ' ') {

            text++;
        }
    }
}

// Erases the scrollbar.
static void erase_scroll_indicator(WINDOW *window) {
    int x = getbegx(window) - 1;

    if (x < 0) {
        return;
    }

    int top = getbegy(window) + 1;
    int bottom = getbegy(window) + getmaxy(window) - 2;

    for (int y = top; y <= bottom; y++) {
        mvaddch(y, x, ' ');
    }
}

// Draws the scrollbar.
static void draw_scroll_indicator(WINDOW *window,
                                  int position,
                                  int visible,
                                  int total) {
    erase_scroll_indicator(window);

    // Everything fits, so no scrollbar is required
    if (total <= visible || visible <= 0) {
        refresh();
        return;
    }

    int x = getbegx(window) - 1;
    int top = getbegy(window) + 1;
    int bottom = getbegy(window) + getmaxy(window) - 2;

    int track_size = bottom - top + 1;
    int maximum = total - visible;

    /*
     *The scrollbar thumb becomes smaller when there is
     *more content relative to the visible area.
     */
    int thumb_size = (visible * track_size) / total;

    if (thumb_size < 1) {
        thumb_size = 1;
    }

    if (thumb_size > track_size) {
        thumb_size = track_size;
    }

    if (position < 0) {
        position = 0;
    }

    if (position > maximum) {
        position = maximum;
    }

    int travel = track_size - thumb_size;
    int thumb_y = top;

    if (maximum > 0) {
        thumb_y += (position * travel) / maximum;
    }

    for (int i = 0; i < thumb_size; i++) {
        mvaddch(thumb_y + i, x, ACS_CKBOARD);
    }

    refresh();
}

// Clears the scrollbar and refreshes the screen.
static void clear_scroll_indicator(WINDOW *window) {
    erase_scroll_indicator(window);
    refresh();
}

/* Displays the recipe name, ingredients and instructions. */
void show_recipe(WINDOW *action, cJSON *recipe) {
    // Retrieves the recipe's recommended number of servings
    cJSON *portions = cJSON_GetObjectItem(recipe, "portions");

    int recommended_portion_size = 1;

    if (cJSON_IsNumber(portions) && portions->valueint > 0) {
        recommended_portion_size = portions->valueint;
    }

    int your_portions = recommended_portion_size;
    int selected_control = 0;

    char portion_input[12];
    snprintf(portion_input, sizeof(portion_input),
             "%d", your_portions);

    int input_length = strlen(portion_input);
    int replace_input = 1;

    // Retrieves the recipe details
    cJSON *name =
        cJSON_GetObjectItem(recipe, "name");

    cJSON *ingredients =
        cJSON_GetObjectItem(recipe, "ingredients");

    cJSON *instructions =
        cJSON_GetObjectItem(recipe, "instructions");

    int offset = 0;

    while (1) {

        int row = 2;

        draw_window(action, "");

        int width = getmaxx(action);

        mvwprintw(action, 0, 2,
                "[ RECOMMENDED PORTIONS: %d"
                " | YOUR PORTIONS: ",
                recommended_portion_size);

        if (selected_control == 0) {
            wattron(action, A_REVERSE);
        }

        wprintw(action, "%-2s", portion_input);

        if (selected_control == 0) {
            wattroff(action, A_REVERSE);
        }

        wprintw(action, " ]");

        // Displays the print recipe control
        if (selected_control == 1) {
            wattron(action, A_REVERSE);
        }

        const char *print_label =
                   "[ PRESS P TO PRINT RECIPE ]";

        int print_x =
            width - (int)strlen(print_label) - 2;

        mvwprintw(action, 0, print_x,
                  "%s", print_label);

        if (selected_control == 1) {
            wattroff(action, A_REVERSE);
        }

        // Displays the recipe name
        if (cJSON_IsString(name)) {

            print_recipe_text(action, name->valuestring,
                              &row, offset);
        }

        row++;

        // Displays the ingredients heading
        print_recipe_text(action, "INGREDIENTS:",
                          &row, offset);

        // Iterates over all recipe ingredients
        cJSON *ingredient;

        cJSON_ArrayForEach(ingredient, ingredients) {

            cJSON *ingredient_name =
                cJSON_GetObjectItem(ingredient, "name");

            cJSON *amount =
                cJSON_GetObjectItem(ingredient, "amount");

            cJSON *unit =
                cJSON_GetObjectItem(ingredient, "unit");

            char line[512];

            if (!cJSON_IsString(ingredient_name)) {
                continue;
            }

            char amount_string[50];

            // Ingredient with an amount and unit
            if (cJSON_IsNumber(amount) &&
                cJSON_IsString(unit)) {

                round_amounts(amount->valuedouble, amount_string);

                snprintf(line, sizeof(line),
                         "- %s %s %s",
                         amount_string,
                         unit->valuestring,
                         ingredient_name->valuestring);
            }

            // Ingredient with an amount but no unit
            else if (cJSON_IsNumber(amount)) {

                round_amounts(amount->valuedouble, amount_string);

                snprintf(line, sizeof(line),
                         "- %s %s",
                         amount_string,
                         ingredient_name->valuestring);
            }

            // Ingredient with a unit but no amount
            else if (cJSON_IsString(unit)) {

                snprintf(line, sizeof(line),
                         "- %s %s",
                         unit->valuestring,
                         ingredient_name->valuestring);
            }

            // Ingredient without an amount or unit
            else {

                snprintf(line, sizeof(line),
                         "- %s",
                         ingredient_name->valuestring);
            }

            print_recipe_text(action, line, &row, offset);
        }

        // Displays the instructions
        if (cJSON_IsString(instructions)) {

            row++;

            print_recipe_text(action, "INSTRUCTIONS:",
                              &row, offset);

            print_recipe_text(action,
                              instructions->valuestring,
                              &row, offset);
        }

        // Displays navigation help at the bottom
        wrefresh(action);
        int visible_rows = getmaxy(action) - 4;
        int total_rows = row - 2;

        draw_scroll_indicator(action, offset,
                              visible_rows, total_rows);

        int key = wgetch(action);

        if (key == 'p' || key == 'P') {
            if (export_recipe_pdf(recipe)) {
                show_message(action, "Recipe exported to recipe.pdf successfully.");
            }
            else {
                show_message(action, "Failed create recipe.pdf.");
            }
            continue;
        }

        // The user edits the number of servings
        if (selected_control == 0) {

            if (key == KEY_UP && offset > 0) {
                offset--;
            }
            else if (key == KEY_DOWN &&
                    row - offset > getmaxy(action) - 2) {
                offset++;
            }
            else if (key >= '0' && key <= '9') {

                if (replace_input) {
                    input_length = 0;
                    portion_input[0] = '\0';
                    replace_input = 0;
                }

                if (input_length < 2) {
                    portion_input[input_length] = key;
                    input_length++;
                    portion_input[input_length] = '\0';
                }

            }
            else if (key == KEY_BACKSPACE || key == 127 || key == 8) {

                replace_input = 0;

                if (input_length > 0) {
                    input_length--;
                    portion_input[input_length] = '\0';
                }

            }
            else if (key == '\n' || key == KEY_ENTER) {

                if (input_length > 0) {

                    your_portions = atoi(portion_input);

                    if (your_portions < 1) {
                        your_portions = 1;
                    }

                    scale_recipe(recipe, your_portions);
                }

                snprintf(portion_input, sizeof(portion_input),
                         "%d", your_portions);

                input_length = strlen(portion_input);
                replace_input = 1;

            }
            else if (key == ESC) {
                break;
            }

        }
        else {

            if (key == KEY_UP && offset > 0) {
                offset--;
            }

            else if (key == KEY_DOWN &&
                     row - offset > getmaxy(action) - 2) {
                offset++;
            }

            else if (key == ESC || key == KEY_LEFT) {

                selected_control = 0;

                snprintf(portion_input, sizeof(portion_input),
                         "%d", your_portions);

                input_length = strlen(portion_input);
                replace_input = 1;
            }
        }
    }

    // Resets the cursor after the serving selector
    curs_set(0);
    werase(action);
    box(action, 0, 0);
    wrefresh(action);
}


/* User profiles: selection and creation */
/* Displays the profile menu. Returns 0 for no profile, 1 for a new profile,
   2 or higher for a saved profile and -1 if the user goes back. */
int profile_menu(WINDOW *action, User users[], int count) {
    int total = count + 2;
    int selected = 0;
    int first = 0;
    int visible = getmaxy(action) - 7;

    while (1) {

        // Adjusts the visible part of the list
        if (selected < first) {
            first = selected;
        }

        if (selected >= first + visible) {
            first = selected - visible + 1;
        }

        draw_window(action, "[ USER PROFILES ]");

        print_line(action, 5 - first, 3,
                   "Or select an existing profile:");

        for (int i = first;
             i < total && i < first + visible;
             i++) {

            const char *text = "Continue without user profile";

            if (i == 1) {
                text = "Create new user profile";
            }
            else if (i > 1) {
                text = users[i - 2].name;
            }

            if (i == selected) {
                wattron(action, A_REVERSE);
            }

            if (i <= 1) {
                print_line(action, 2 + i - first, 3, text);
            }
            else
                print_line(action, 4 + i - first, 3, text);

            if (i == selected) {
                wattroff(action, A_REVERSE);
            }
        }
        wrefresh(action);

        draw_scroll_indicator(action, first,
                              visible, total);

        int key = wgetch(action);

        if (key == KEY_UP && selected > 0) {
            selected--;
        }

        else if (key == KEY_DOWN && selected < total - 1) {
            selected++;
        }

        else if (key == '\n' || key == KEY_ENTER || key == KEY_RIGHT) {
            return selected;
        }

        else if (key == ESC || key == KEY_LEFT) {
            return -1;
        }
    }
}


/* Creates a new profile in the lower window.
   Uses the same steps as editing, but saving is only possible in the final step.
   Returns 0 if the user cancels. */
int create_user(WINDOW *action, User *user,
                StringList categories, StringList areas) {
    draw_window(action, "[ USER PROFILE ]");

    print_line(action, 2, 3, "Type in a name (empty = cancel):");

    if (!read_input(action, user->name, sizeof(user->name))) {
        return 0;
    }

    // The profile starts without any selections
    user->preferences = (UserPreferences){0};

    return edit_user(action, user, categories, areas,
                     "[S = SAVE AND EXIT]", 0);
}


/* Handles User Profile: no profile, new profile or saved profile. */
void user_profile(WINDOW *action,
                  StringList categories, StringList areas,
                  User users[], int *user_count,
                  User **selected_user,
                  UserPreferences *preferences,
                  int *profile_activated,
                  int *preferences_activated) {
    int choice;
    int option = 0;

    // A saved profile can be used or edited
    do {
        choice = profile_menu(action, users, *user_count);

        if (choice >= 2) {
            option = profile_options(action, users[choice - 2].name);
        }
    }
    while (choice >= 2 && option < 0);

    // The user went back
    if (choice < 0) {
        return;
    }

    // Continue without a profile
    if (choice == 0) {

        *selected_user = NULL;
        *profile_activated = 1;
        return;
    }

    // Create a new profile
    if (choice == 1) {

        if (*user_count >= MAX_USERS) {
            show_message(action, "Maximum number of profiles reached.");
            return;
        }

        if (!create_user(action, &users[*user_count],
                         categories, areas)) {
            return;
        }

        *selected_user = &users[*user_count];
        (*user_count)++;
        save_all_users("users.txt", users, *user_count);
    }

    // Saved profile
    else {

        if (option == 1) {

            // Nothing changes if the user cancels
            if (!edit_user(action, &users[choice - 2],
                           categories, areas,
                           "[S = SAVE CHANGES AND EXIT]", 1)) {
                return;
            }

            save_all_users("users.txt", users, *user_count);
        }

        *selected_user = &users[choice - 2];
    }

    preferences_free(*preferences);
    *preferences = preferences_copy((*selected_user)->preferences);
    *profile_activated = 1;
    *preferences_activated = 0;
}


/* Displays the selected profile in the information window. */
void draw_profile_status(Windows windows, int selected,
                         User *selected_user, int profile_activated) {
    // Displays the selected profile when the cursor is on User Profile
    if (selected == 0) {

        const char *current_profile = "None chosen yet";

        if (selected_user != NULL) {
            current_profile = selected_user->name;
        }
        else if (profile_activated) {
            current_profile = "No profile";
        }

        print_line(windows.info, 4, 3, "Selected profile:");
        print_line(windows.info, 5, 3, current_profile);

        wrefresh(windows.info);
    }
}


/* Editing a saved profile */


/* Choose whether to use or edit a saved profile.
   Returns 0 to use, 1 to edit and -1 to go back. */
int profile_options(WINDOW *action, const char *name) {
    const char *options[2] = {"Use profile", "Edit profile"};
    int selected = 0;

    while (1) {

        draw_window(action, "[ USER PROFILE ]");

        print_line(action, 2, 3, name);

        for (int i = 0; i < 2; i++) {

            if (i == selected) {
                wattron(action, A_REVERSE);
            }

            print_line(action, 3 + i, 3, options[i]);

            if (i == selected) {
                wattroff(action, A_REVERSE);
            }
        }
        int key = wgetch(action);

        if (key == KEY_UP && selected > 0) {
            selected--;
        }

        else if (key == KEY_DOWN && selected < 1) {
            selected++;
        }

        else if (key == '\n' || key == KEY_ENTER || key == KEY_RIGHT) {
            return selected;
        }

        else if (key == ESC || key == KEY_LEFT) {
            return -1;
        }
    }
}


/* Checklist with buttons. display_ingredients draws the list,
   and this function handles key input.
   search shows ADD MORE. next_label and save_label specify the text on
   the NEXT/DONE and SAVE buttons (NULL hides the button). */
int edit_list(WINDOW *action, const char *title,
              StringList options, StringList *chosen,
              int search, const char *next_label, const char *save_label) {
    const char *labels[3];
    int results[3];
    int buttons = 0;

    if (search) {
        labels[buttons] = "[A = ADD MORE]";
        results[buttons++] = LIST_ADD;
    }

    if (next_label != NULL) {
        labels[buttons] = next_label;
        results[buttons++] = LIST_NEXT;
    }

    if (save_label != NULL) {
        labels[buttons] = save_label;
        results[buttons++] = LIST_SAVE;
    }

    int visible = getmaxy(action) - 6;

    // Three buttons require an extra line (same rule as in display_ingredients)
    if (buttons > 2) {
        visible--;
    }

    int selected = 0;
    int first = 0;

    while (1) {

        // Adjusts the visible part of the list
        if (selected < options.count) {

            if (selected < first) {
                first = selected;
            }

            if (selected >= first + visible) {
                first = selected - visible + 1;
            }
        }

        display_ingredients(action, title, options, chosen,
                            selected, first, search, labels, buttons);

        draw_scroll_indicator(action, first,
                              visible, options.count);

        int key = wgetch(action);

        if (key == KEY_UP && selected > 0) {
            selected--;
        }

        else if (key == KEY_DOWN &&
                 selected < options.count + buttons - 1) {
            selected++;
        }

        else if ((key == 'a' || key == 'A') && search) {
            return LIST_ADD;
        }

        else if ((key == 'd' || key == 'D') && next_label != NULL) {
            return LIST_NEXT;
        }

        else if ((key == 's' || key == 'S') && save_label != NULL) {
            return LIST_SAVE;
        }

        else if (key == ESC || key == KEY_LEFT) {
            return LIST_BACK;
        }

        else if (key == '\n' || key == KEY_ENTER) {

            // A button has been selected
            if (selected >= options.count) {
                return results[selected - options.count];
            }

            if (list_contains(*chosen, options.items[selected])) {
                string_remove(chosen, options.items[selected]);
            }

            else {
                string_add(chosen, options.items[selected]);
            }
        }
    }
}


/* Searches for allergies when creating or editing a profile.
   Escape as the first key goes back one step. */
int edit_allergy_search(WINDOW *action, StringList *chosen,
                        const char *save_label) {
    char input[100];

    // Checks whether the ingredient file exists
    FILE *file = fopen("ingredients.txt", "r");

    if (file == NULL) {
        show_message(action, "Could not open ingredients.txt.");
        return LIST_NEXT;
    }

    fclose(file);

    while (1) {

        draw_window(action, "[ ADD ALLERGIES ]");

        print_line(action, 2, 3,
                   "Type in your allergies:");

        print_line(action, getmaxy(action) - 2, 3,
                   "Empty ENTER: Next step | ESC: Back");

        int status = read_search(action, input, sizeof(input));

        // Escape goes back one step; an empty Enter advances
        if (status == -1) {
            return LIST_BACK;
        }

        if (status == 0) {
            return LIST_NEXT;
        }

        /* Searches for ingredients in the backend */
        StringList found = search_ingredients(input);

        // Adds preselected ingredients
        add_preselected(chosen, input, found);

        int result = edit_list(action, "[ ALLERGY MATCHES ]",
                               found, chosen, 1, "[D = NEXT]", save_label);

        // Frees the temporary search results
        string_free(found);

        // ADD MORE and Escape return to the search field
        if (result == LIST_NEXT || result == LIST_SAVE) {
            return result;
        }
    }
}


/* Creates, edits or temporarily modifies a profile. Escape goes back one step.
   save_every_step = 1 shows SAVE in every step, 0 only in the final step.
   Returns 1 to save changes and 0 to discard them. */
int edit_user(WINDOW *action, User *user,
              StringList categories, StringList areas,
              const char *save_label, int save_every_step) {
    // Works on a copy so nothing changes before SAVE or APPLY
    UserPreferences edited = preferences_copy(user->preferences);
    StringList allergy_list = {0};

    // No selected categories means all, so all are displayed as selected
    if (edited.allowed_categories.count == 0) {
        edited.allowed_categories = string_copy(categories);
    }

    // The SAVE button in the steps before the final one
    const char *step_save = NULL;

    if (save_every_step) {
        step_save = save_label;
    }

    int step = 0;
    int result = LIST_NEXT;

    while (step >= 0 && result != LIST_SAVE) {

        switch (step) {

            case 0:
                result = edit_list(action,
                                   "[ ALLOWED CATEGORIES ]",
                                   categories, &edited.allowed_categories,
                                   0, "[D = NEXT]", step_save);

                // At least one category must be selected to advance
                if (result != LIST_BACK &&
                    edited.allowed_categories.count == 0) {

                    show_message(action, "Choose at least one category.");
                    result = LIST_STAY;
                }
                break;

            case 1:
                // Removed allergies remain in the list so they can be selected again
                for (int i = 0; i < edited.allergies.count; i++) {
                    string_add(&allergy_list, edited.allergies.items[i]);
                }

                // If there are no allergies, skips the step in the same direction
                if (allergy_list.count > 0) {
                    result = edit_list(action, "[ CURRENT ALLERGIES ]",
                                       allergy_list, &edited.allergies,
                                       0, "[D = NEXT]", step_save);
                }
                break;

            case 2:
                result = edit_allergy_search(action, &edited.allergies,
                                             step_save);
                break;

            case 3:
                result = edit_list(action, "[ FAVORITE CATEGORIES ]",
                                   categories, &edited.favorite_categories,
                                   0, "[D = NEXT]", step_save);
                break;

            case 4:
                // The final step only has SAVE
                result = edit_list(action, "[ FAVORITE AREAS ]",
                                   areas, &edited.favorite_areas,
                                   0, NULL, save_label);
                break;
        }

        if (result == LIST_NEXT) {
            step++;
        }
        else if (result == LIST_BACK) {
            step--;
        }
    }

    string_free(allergy_list);

    // Escape all the way back: discards the changes
    if (result != LIST_SAVE) {
        preferences_free(edited);
        return 0;
    }

    // Stores an empty list when all categories are selected (empty = all)
    if (edited.allowed_categories.count == categories.count) {
        string_free(edited.allowed_categories);
        edited.allowed_categories = (StringList){0};
    }

    preferences_free(user->preferences);
    user->preferences = edited;

    return 1;
}
