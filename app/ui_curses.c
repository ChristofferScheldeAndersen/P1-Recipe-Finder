#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ncurses.h>
#include "ui.h"
#include "ui_curses.h"

/*
 * ncurses port of ui.c. Same functions, same logic, same signatures (ui.h),
 * but printf/scanf/fgets are replaced by ncurses output/input in a window.
 * Link this file INSTEAD of ui.c when building the ncurses program.
 */

static WINDOW *outer = NULL; // window with border
static WINDOW *inner = NULL; // scrolling text area inside the border

void ui_set_window(WINDOW *w) {
    if (inner != NULL) delwin(inner);
    outer = w;
    inner = derwin(w, getmaxy(w) - 2, getmaxx(w) - 2, 1, 1);
    scrollok(inner, TRUE);
    keypad(inner, TRUE);
}

// ---------- helpers ----------

static void clear_screen(void) {
    werase(outer);
    box(outer, 0, 0);
    werase(inner);
    wmove(inner, 0, 0);
    wrefresh(outer);
    wrefresh(inner);
}

static void put(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vw_printw(inner, fmt, args);
    va_end(args);
    wrefresh(inner);
}

// Prints a line and pages the output when the window is nearly full.
static void putln(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vw_printw(inner, fmt, args);
    va_end(args);
    waddch(inner, '\n');
    if (getcury(inner) >= getmaxy(inner) - 2) {
        wprintw(inner, "-- press any key for more --");
        wrefresh(inner);
        wgetch(inner);
        werase(inner);
        wmove(inner, 0, 0);
    }
    wrefresh(inner);
}

// Reads a line of text. Returns 1 on success, 0 on failure (buffer is then empty).
static int read_line(char *buffer, int size) {
    wrefresh(inner);
    echo();
    curs_set(1);
    int result = wgetnstr(inner, buffer, size - 1);
    noecho();
    curs_set(0);
    if (result == ERR) {
        buffer[0] = '\0';
        return 0;
    }
    return 1;
}

// ---------- ui.c functions ----------

StringList ui_chose_from(StringList starting_list, const char *lookup_string) {
    /*
    Displays the ingredients matching the lookupstring sortet by number of words.
    Ingredients with the same number of words are suggested by default.
    The user can then add or remove choices.
    Takes as arguments a stringlist containing all matching ingredients and the users lookupstring.
    Returns a stringlist with the chosen ingredients.
    */

    // Display options
    StringList chosen = {0};
    putln("Found the following ingredient matches (0 for all):");
    for (int i = 0; i < starting_list.count; i++)
        putln("%d: %s", i + 1, starting_list.items[i]);

    // Create a string containing the suggested indexes
    char defaults[100] = "";
    for (int i = 0; i < starting_list.count; i++) {
        if (suggest_ingredient(starting_list.items[i], lookup_string)) {
            char number[16];
            snprintf(number, sizeof(number), "%d ", i + 1);
            if (strlen(defaults) + strlen(number) < sizeof(defaults))
                strcat(defaults, number);
        }
    }

    // Enter accepts the suggested numbers.
    put("Enter numbers (Enter = %s): ", defaults);
    char input[300];
    if (!read_line(input, sizeof(input))) return chosen;
    input[strcspn(input, "\r\n")] = '\0';
    if (input[0] == '\0') strcpy(input, defaults);

    // Convert user input to a stringlist of chosen ingredients and return it.
    if (strcmp(input, "0") == 0) {
        for (int i = 0; i < starting_list.count; i++)
            string_add(&chosen, starting_list.items[i]);
    } else {
        char *token = strtok(input, " \t");
        while (token != NULL) {
            int number = atoi(token);
            if (number >= 1 && number <= starting_list.count){
                string_add(&chosen, starting_list.items[number - 1]);
            }
            token = strtok(NULL, " \t");
        }
    }
    return chosen;
}


void ui_show_best_recipes(RecipeResult best[], int number) {
    /*
    Displays the the best found recipe options.
    Takes as arguments an array of recipe results and a number indicating how many to display.
    */

    clear_screen();
    putln("Best matches:");
    for (int i = 0; i < number; i++) {
        if (best[i].recipe == NULL){
            continue;
        }
        cJSON *name = cJSON_GetObjectItem(best[i].recipe, "name");
        put("%d: %s (score: %.2f, %d matching ingredients - ", i + 1,
            name->valuestring, best[i].score, best[i].matching.count);

        for (int j = 0; j < best[i].matching.count; j++) {
            if (j > 0) put(", ");
            put("%s", best[i].matching.items[j]);
        }
        if (best[i].matching.count == 0) put("none");
        putln(")");
    }
    putln("");
    put("Press any key to return.");
    wgetch(inner);
}


int ui_profile(User users[], int count) {
    /*
    Displays the user profile menu.
    */
    int profile;
    clear_screen();
    putln("Welcome. How would you like to start the meal planner?:");
    putln("- 0 Continue without user profile");
    putln("- 1 Create new user profile");
    for (int i = 0; i < count; i++) {
        putln("- %d Use existing profile - %s", i + 2, users[i].name);
    }
    char input[50];
    if (!read_line(input, sizeof(input))) return -1;
    char *end;
    profile = (int)strtol(input, &end, 10);
    if (end == input) return -1;

    return profile;
}

StringList ui_search_and_choose(const char *prompt, int finish_on_empty) {
    /*
    Lets the user search and select ingredients or allergies.
    Returns a stringlist of all selected ingredients.
    */
    StringList all_chosen = {0};
    char lookup[100];
    while (1) {
        put("%s", prompt);
        if (!read_line(lookup, sizeof(lookup))) {
            break;
        }
        lookup[strcspn(lookup, "\r\n")] = '\0';
        if (strcmp(lookup, "d") == 0){
            break;
        }
        if (lookup[0] == '\0'){
            if (finish_on_empty) {
                break;
            }
            continue;
        }

        // Find ingredients with a word starting with the lookup string.
        StringList found = search_ingredients(lookup);
        putln("Found %d ingredients matching the lookup string", found.count);

        // For each search let the user choose ingredients to add to the total chosen ingredients and display the updates.
        if (found.count > 0) {
            StringList chosen = ui_chose_from(found, lookup);
            int before = all_chosen.count;
            for (int i = 0; i < chosen.count; i++)
                string_add(&all_chosen, chosen.items[i]);
            putln("Added %d ingredients. Total is now %d",
                  all_chosen.count - before, all_chosen.count);
            string_free(chosen);
        } else {
            putln("Added 0 ingredients. Total is now %d", all_chosen.count);
        }
        string_free(found);
    }
    return all_chosen;
}

StringList ui_choose_ingredients(void) {
    /*
    Controlls the flow allowing the user to search for and choose ingredients in a loop untill they are done.
    The choice of selected ingredients is handled by the choose_from() function which is called inside this function.
    Returns a stringlist of the combined chosen ingredients.
    */
    clear_screen();
    putln("Enter the ingredients you have:");
    return ui_search_and_choose("Enter ingredient (d = done): ", 0);
}


// Preference selection UI

StringList ui_select_options(StringList options, const char *title, StringList current) {
    /*
    Displays a list of options and lets the user select multiple numbers.
    Pressing Enter keeps the current selection; 0 clears it.
    */
    StringList selected = {0};

    clear_screen();
    putln("%s", title);
    for (int i = 0; i < options.count; i++) {
        put("%d: %s", i + 1, options.items[i]);
        if (list_contains(current, options.items[i])) put(" (selected)");
        putln("");
    }
    put("Enter numbers separated by spaces (Enter = keep, 0 = clear): ");

    char input[300];
    if (!read_line(input, sizeof(input))) {
        input[0] = '\0';
    }
    input[strcspn(input, "\r\n")] = '\0';

    if (input[0] == '\0') {
        selected = string_copy(current);
    } else if (strcmp(input, "0") != 0) {
        char *token = strtok(input, " \t");
        while (token != NULL) {
            int index = atoi(token);
            if (index >= 1 && index <= options.count) {
                string_add(&selected, options.items[index - 1]);
            }
            token = strtok(NULL, " \t");
        }
    }

    return selected;
}

StringList ui_choose_allergies(StringList current) {
    /*
    Lets the user search and select excluded ingredients.
    Press Enter to keep existing allergies, or 0 to replace them.
    */
    clear_screen();
    if (current.count > 0) {
        put("Current excluded ingredients: ");
        for (int i = 0; i < current.count; i++) {
            if (i > 0) put(", ");
            put("%s", current.items[i]);
        }
        putln("");
        put("Enter = keep, 0 = choose new list: ");
        char answer[20] = "";
        read_line(answer, sizeof(answer));
        if (answer[0] != '0') return string_copy(current);
        clear_screen();
    }
    putln("Allergies / excluded ingredients (Enter = none / done)");
    return ui_search_and_choose("Search for an ingredient (Enter = done): ", 1);
}

UserPreferences ui_choose_preferences(UserPreferences current, StringList categories, StringList areas) {
    /*
    Returns user preferences. Enter keeps the current selection.
    An empty allowed_categories list means all categories are allowed.
    */
    UserPreferences preferences = {0};

    clear_screen();
    putln("Choose your preferences (press Enter to accept each default).");
    put("Press any key to continue.");
    wgetch(inner);
    preferences.allowed_categories = ui_select_options(categories, "Allowed categories (empty = all)", current.allowed_categories);
    preferences.allergies = ui_choose_allergies(current.allergies);
    preferences.favorite_categories = ui_select_options(categories, "Favorite categories", current.favorite_categories);
    preferences.favorite_areas = ui_select_options(areas, "Favorite areas", current.favorite_areas);

    return preferences;
}

// ncurses versions of ask() and create_user() (those in backend.c use printf/stdin)

void ui_ask(const char *question, char *answer, int size) {
    put("%s", question);
    if (!read_line(answer, size)) {
        answer[0] = '\0';
        return;
    }
    answer[strcspn(answer, "\n")] = '\0';
}

void ui_create_user(User *u) {
    clear_screen();
    do {
        ui_ask("Name: ", u->name, sizeof(u->name));
    } while (u->name[0] == '\0');
}
