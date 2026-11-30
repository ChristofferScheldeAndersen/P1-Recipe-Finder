
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "backend.h"
#include "ncurses.h"
#include "cJSON.h"

/*Definerer værdien for konstanterne  i stedet for at skrive tallet hver gang*/
#define ESC 27
#define MENU_COUNT 5
#define RECIPE_COUNT 3
#define MAX_USERS 20


/* Starter ncurses og kontrollerer terminalens størrelse.*/

int initialize_ncurses(void)
{
    if (initscr() == NULL) {
        return 0;
    }

    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);

    if (LINES < 24 || COLS < 60) {
        endwin();
        puts("Terminal must be at least 60x24.");
        return 0;
    }

    return 1;
}


/* Definerer programmets farver.
*/
void initialize_colors(void)
{
    if (has_colors()) {
        start_color();

        init_pair(1, COLOR_WHITE, COLOR_BLACK);
        init_pair(3, COLOR_GREEN, COLOR_BLACK);
        init_pair(5, COLOR_YELLOW, COLOR_BLACK);

        bkgd(COLOR_PAIR(1));
    }
}


/* Viser velkomstskærmen og venter på SPACE. */

void show_welcome_screen(void)
{
    const char *title = "[ MEAL PLANNING PROGRAM ]";
    const char *welcome = "Welcome to our meal planning program";
    const char *prompt = "Press SPACE to show menu";

    int height = LINES - 3;
    int width = COLS - 4;
    int start_y = 2;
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



/* Opretter programmets tre vinduer. */
int create_windows(Windows *windows)
{
    windows->menu = newwin(10, 35, 2, 2);
    windows->info = newwin(10, COLS - 40, 2, 38);
    windows->action = newwin(LINES - 15, COLS - 4, 12, 2);

    // Kontrollerer om alle vinduer er oprettet
    if (windows->menu == NULL ||
        windows->info == NULL ||
        windows->action == NULL) {

        return 0;
    }

    // Angiver vinduernes baggrundsfarve
    wbkgd(windows->menu, COLOR_PAIR(1));
    wbkgd(windows->info, COLOR_PAIR(1));
    wbkgd(windows->action, COLOR_PAIR(1));

    // Aktiverer piletaster
    keypad(windows->menu, TRUE);
    keypad(windows->action, TRUE);

    return 1;
}


/* Sletter vinduerne og afslutter ncurses. */
void cleanup_ncurses(Windows windows)
{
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

/*Vinduer og tekst*/
/* Rydder et vindue og tegner ramme og overskrift. */
void draw_window(WINDOW *window, const char *title)
{
    werase(window);
    box(window, 0, 0);

    mvwaddnstr(window, 0, 2, title,
               getmaxx(window) - 4);
}


/* Skriver tekst uden at overskrive vinduets ramme. */
void print_line(WINDOW *window, int row, int col,
                const char *text)
{
    int space = getmaxx(window) - col - 1;

    if (row > 0 &&
        row < getmaxy(window) - 1 &&
        space > 0) {

        mvwaddnstr(window, row, col, text, space);
    }
}



/* Viser en besked og venter på brugerens tastetryk. */
void show_message(WINDOW *action, const char *message)
{
    draw_window(action, "[ INFORMATION ]");

    print_line(action, 2, 3, message);

    print_line(action, getmaxy(action) - 2, 3,
               "Press any key to return.");

    wrefresh(action);
    wgetch(action);
}


/* Modtager brugerens tekstinput. */
int read_input(WINDOW *action, char *input, int size)
{
    int available = getmaxx(action) - 5;
    int limit = size - 1;

    // Begrænser input til vinduets bredde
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

    // Returnerer 0 ved fejl eller tom indtastning
    if (result == ERR || input[0] == '\0') {
        return 0;
    }

    return 1;
}


/*Vores main menu*/
/* Tegner hovedmenuen og markerer det valgte menupunkt. */
void draw_menu(WINDOW *menu, int selected,
               int ingredient_count)
{
    const char *items[MENU_COUNT] = {
        "User Profile",
        "Type in Ingredients",
        "Preferences",
        "Calculate Best Recipes",
        "Exit"
    };

    draw_window(menu, "[ SELECTION MENU ]");

    for (int i = 0; i < MENU_COUNT; i++) {

        // Fremhæver det valgte menupunkt
        if (i == selected) {
            wattron(menu, A_REVERSE);
        }

        // Gør ingrediensmenuen grøn, hvis noget er valgt
        if (i == 1 && ingredient_count > 0) {
            wattron(menu, COLOR_PAIR(3));
        }

        mvwprintw(menu, i + 2, 3, "%-29s", items[i]);

        // Viser antallet af valgte ingredienser
        if (i == 1) {
            mvwprintw(menu, i + 2, 24,
                      "(%d)", ingredient_count);
        }

        wattroff(menu, A_REVERSE);
        wattroff(menu, COLOR_PAIR(3));
    }

    wrefresh(menu);
}


/* Opdaterer information og action efter det valgte menupunkt. */
void draw_information(Windows windows, int selected)
{
    const char *titles[MENU_COUNT] = {
        "[ USER PROFILES ]",
        "[ INGREDIENT SEARCH ]",
        "[ PREFERENCES ]",
        "[ 3 BEST RECIPES ]",
        "[ EXIT ]"
    };

    const char *descriptions[MENU_COUNT] = {
        "Create a user profile.",
        "Search for ingredients you have at home.",
        "Change preferences temporarily.",
        "Find recipes matching your ingredients.",
        "Exit the program."
    };

    int row = 2;

    draw_window(windows.info, "[ INFORMATION ]");

    print_recipe_text(windows.info,
                      descriptions[selected], &row, 0);

    draw_window(windows.action, titles[selected]);

    print_line(windows.action, 2, 3,
               "Press ENTER or RIGHT to open.");

    wrefresh(windows.info);
    wrefresh(windows.action);
}


/* Styrer hovedmenuens loop og kalder de relevante funktioner. */
void run_menu(Windows windows, cJSON *meals)
{
    StringList chosen = {0};
    UserPreferences preferences = {0};

    int selected = 0;
    int running = 1;

    // Brugerprofiler samt de kategorier og køkkener man kan vælge imellem
    User users[MAX_USERS] = {0};
    int user_count = read_users("brugere.txt", users, MAX_USERS);
    User *selected_user = NULL;
    int profile_activated = 0;
    int preferences_activated = 0;
    StringList categories = recipe_options(meals, "category");
    StringList areas = recipe_options(meals, "area");

    while (running) {

        mvprintw(LINES - 2, 2,
                 "UP/DOWN: Navigate | ENTER/RIGHT: Select | LEFT: Back");

        refresh();

        draw_menu(windows.menu, selected, chosen.count);
        draw_information(windows, selected);
        draw_profile_status(windows, selected,
                            selected_user, profile_activated);
        draw_preferences_status(windows, selected,
                                preferences_activated);

        int key = wgetch(windows.menu);

        // Pil op
        if (key == KEY_UP) {

            selected--;

            if (selected < 0) {
                selected = MENU_COUNT - 1;
            }
        }

        // Pil ned
        else if (key == KEY_DOWN) {

            selected++;

            if (selected == MENU_COUNT) {
                selected = 0;
            }
        }

        // Åbner det valgte menupunkt
        else if (key == '\n' ||
                 key == KEY_ENTER ||
                 key == KEY_RIGHT) {

            switch (selected) {

                case 0:
                    // make_user(windows.action);
                    user_profile(windows.action, categories, areas,
                                 users, &user_count, &selected_user,
                                 &preferences, &profile_activated,
                                 &preferences_activated);
                    break;

                case 1:
                    input_ingredients(windows.action, &chosen);
                    break;

                case 2: {
                    // Midlertidig bruger, så intet gemmes i profilen
                    User temporary = {0};
                    temporary.preferences = preferences;

                    // Fanen bliver grøn når ændringerne anvendes
                    if (edit_user(windows.action, &temporary,
                                  categories, areas,
                                  "[S = APPLY CHANGES AND EXIT]")) {
                        preferences_activated = 1;
                    }

                    preferences = temporary.preferences;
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

    /* Frigø ingredienser og præferencer*/
    string_free(chosen);
    preferences_free(preferences);

    for (int i = 0; i < user_count; i++) {
        preferences_free(users[i].preferences);
    }

    string_free(categories);
    string_free(areas);
}



/*Ingredienser*/
/*  ingredienssøgningen: her kaldes backend. */
void input_ingredients(WINDOW *action, StringList *chosen)
{
    char input[100];

    // Findes ingrediensfilen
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

        print_line(action, getmaxy(action) - 2, 3,
                   "Empty ENTER: Back to menu");

        // Afslutter hvis brugeren ikke indtaster noget
        if (!read_input(action, input, sizeof(input))) {
            return;
        }

        /* Søger efter ingredienser i backend*/
        StringList found = search_ingredients(input);

        // Til de prævalgte ingredienser
        add_preselected(chosen, input, found);

        // Brugeren vælger eller fravælger ingredienser
        int add_more = select_ingredients(action, found, chosen);

        // Frigør de midlertidige søgeresultater
        string_free(found);

        if (!add_more) {
            return;
        }
    }
}


/* Viser søgeresultater og markerer valgte ingredienser. */
void display_ingredients(WINDOW *action, StringList found,
                         StringList *chosen, int selected,
                         int first)
{
    int height = getmaxy(action);
    int visible = height - 6;

    char line[512];

    draw_window(action, "[ CHOOSE INGREDIENTS ]");

    if (found.count == 0) {
        print_line(action, 1, 3, "No matches found.");
    }

    else {
        snprintf(line, sizeof(line),
                 "Matches: %d | Chosen: %d",
                 found.count, chosen->count);

        print_line(action, 1, 3, line);
    }

    // Viser de ingredienser som der er plads til
    for (int i = first;
         i < found.count && i < first + visible;
         i++) {

        int checked = list_contains(*chosen, found.items[i]);

        // Fremhæver den ingrediens markøren står på
        if (i == selected) {
            wattron(action, A_REVERSE);
        }

        // Gør valgte ingredienser grønne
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

        print_line(action, 2 + i - first, 3, line);

        if (checked) {
            wattroff(action, COLOR_PAIR(3));
        }

        if (i == selected) {
            wattroff(action, A_REVERSE);
        }
    }

    // Viser ADD MORE
    wattron(action, COLOR_PAIR(5));

    if (selected == found.count) {
        wattron(action, A_REVERSE);
    }

    print_line(action, height - 4, 3, "[A = ADD MORE]");

    wattroff(action, A_REVERSE);

    // Viser DONE
    if (selected == found.count + 1) {
        wattron(action, A_REVERSE);
    }

    print_line(action, height - 3, 3, "[D = DONE]");

    wattroff(action, A_REVERSE);
    wattroff(action, COLOR_PAIR(5));

    print_line(action, height - 2, 3,
               "UP/DOWN: Move | ENTER: Select | ESC: Back");

    wrefresh(action);
}


/* Håndterer brugerens valg af ingredienser.
   Returnerer 1 for ny søgning og 0 for afslutning. */
int select_ingredients(WINDOW *action, StringList found,
                       StringList *chosen)
{
    int selected = 0;
    int first = 0;
    int visible = getmaxy(action) - 6;

    while (1) {

        // Justerer hvilken del af listen der vises
        if (selected < found.count) {

            if (selected < first) {
                first = selected;
            }

            if (selected >= first + visible) {
                first = selected - visible + 1;
            }
        }

        display_ingredients(action, found, chosen,
                            selected, first);

        int key = wgetch(action);

        // Navigation op
        if (key == KEY_UP && selected > 0) {
            selected--;
        }

        // Navigation ned
        else if (key == KEY_DOWN &&
                 selected < found.count + 1) {

            selected++;
        }

        // A starter en ny ingredienssøgning
        else if (key == 'a' || key == 'A') {
            return 1;
        }

        // D eller ESC afslutter ingrediensvalget
        else if (key == 'd' || key == 'D' ||
                 key == ESC || key == KEY_LEFT) {

            return 0;
        }

        // Enter vælger den markerede mulighed
        else if (key == '\n' || key == KEY_ENTER) {

            // ADD MORE
            if (selected == found.count) {
                return 1;
            }

            // DONE
            if (selected == found.count + 1) {
                return 0;
            }

            // Fjerner ingrediensen hvis den allerede er valgt
            if (list_contains(*chosen, found.items[selected])) {

                string_remove(chosen, found.items[selected]);
            }

            // Tilføjer ingrediensen hvis den ikke er valgt
            else {

                string_add(chosen, found.items[selected]);
            }
        }
    }
}


/*Opskrift*/
/* Viser de tre bedste opskrifter beregnet af backend. */
void display_best_recipes(WINDOW *action, cJSON *meals,
                          StringList chosen,
                          UserPreferences preferences)
{
    if (chosen.count == 0) {

        show_message(action, "Please select ingredients first.");
        return;
    }

    RecipeResult best[RECIPE_COUNT] = {0};

    // Beregner de bedste opskrifter i backend
    choose_best_recipes(meals, chosen, preferences,
                        RECIPE_COUNT, best);

    int available = 0;

    // Tæller antallet af fundne opskrifter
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

        while (1) {

            draw_window(action, "[ YOUR BEST RECIPES ]");

            for (int i = 0; i < available; i++) {

                cJSON *name =
                    cJSON_GetObjectItem(best[i].recipe, "name");

                char line[512];

                const char *recipe_name = "Unnamed recipe";

                if (cJSON_IsString(name)) {
                    recipe_name = name->valuestring;
                }

                // Samler opskriftens navn og antal matches
                snprintf(line, sizeof(line),
                         "%d. %s (%d/%d matches)",
                         i + 1,
                         recipe_name,
                         best[i].matching.count,
                         best[i].total_ingredients);

                if (i == selected) {
                    wattron(action, A_REVERSE);
                }

                print_line(action, 2 + i, 3, line);

                if (i == selected) {
                    wattroff(action, A_REVERSE);
                }
            }

            print_line(action, getmaxy(action) - 2, 3,
                       "ENTER: Open | ESC: Back");

            wrefresh(action);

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

    // Frigør opskrifternes midlertidige matchlister
    for (int i = 0; i < RECIPE_COUNT; i++) {

        string_free(best[i].matching);
    }
}


/* Fordeler længere tekst over flere linjer.
   Offset angiver hvor langt brugeren har scrollet. */
void print_recipe_text(WINDOW *action, const char *text,
                       int *row, int offset)
{
    int width = getmaxx(action) - 5;
    int bottom = getmaxy(action) - 2;

    while (*text) {

        int length = 0;

        // Finder hvor meget tekst der er plads til på linjen
        while (length < width &&
               text[length] != '\0' &&
               text[length] != '\n') {

            length++;
        }

        // Forsøger at dele teksten ved et mellemrum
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

        // Beregner linjens placering efter scroll
        int screen_row = *row - offset;

        if (screen_row >= 1 && screen_row < bottom) {

            mvwaddnstr(action, screen_row, 3, text, length);
        }

        (*row)++;

        // Går videre til den resterende tekst
        text += length;

        if (*text == '\n' || *text == ' ') {

            text++;
        }
    }
}


/* Viser opskriftens navn, ingredienser og instruktioner. */

void show_recipe(WINDOW *action, cJSON *recipe)
{
    // Henter opskriftens anbefalede antal portioner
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

    // Henter opskriftens oplysninger
    cJSON *name =
        cJSON_GetObjectItem(recipe, "name");

    cJSON *ingredients =
        cJSON_GetObjectItem(recipe, "ingredients");

    cJSON *instructions =
        cJSON_GetObjectItem(recipe, "instructions");

    int offset = 0;

    while (1) {

        int row = 4;

        draw_window(action, "[ RECIPE ]");

        int width = getmaxx(action);

        // Viser anbefalet antal portioner
        mvwprintw(action, 1, 15,
                  "[ RECOMMENDED PORTIONS: %d ]",
                  recommended_portion_size);

        // Viser brugerens valgte antal portioner
        if (selected_control == 0) {
            wattron(action, A_REVERSE | A_BLINK);
        }

        mvwprintw(action, 2, 3,
                  "[ YOUR PORTIONS: %-3s ]",
                  portion_input);

        if (selected_control == 0) {
            wattroff(action, A_REVERSE | A_BLINK);
        }

        // Viser print recipe-kontrollen
        if (selected_control == 1) {
            wattron(action, A_REVERSE | A_BLINK);
        }

        mvwprintw(action, 2, width - 18,
                  "[ PRINT RECIPE ]");

        if (selected_control == 1) {
            wattroff(action, A_REVERSE | A_BLINK);
        }

        // Viser opskriftens navn
        if (cJSON_IsString(name)) {

            print_recipe_text(action, name->valuestring,
                              &row, offset);
        }

        row++;

        // Viser ingrediensoverskriften
        print_recipe_text(action, "INGREDIENTS:",
                          &row, offset);

        // Gennemgår alle opskriftens ingredienser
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

            // Ingrediens med mængde og enhed
            if (cJSON_IsNumber(amount) &&
                cJSON_IsString(unit)) {

                round_amounts(amount->valuedouble, amount_string);

                snprintf(line, sizeof(line),
                         "- %s %s %s",
                         amount_string,
                         unit->valuestring,
                         ingredient_name->valuestring);
            }

            // Ingrediens med mængde, men uden enhed
            else if (cJSON_IsNumber(amount)) {

                round_amounts(amount->valuedouble, amount_string);

                snprintf(line, sizeof(line),
                         "- %s %s",
                         amount_string,
                         ingredient_name->valuestring);
            }

            // Ingrediens med enhed, men uden mængde
            else if (cJSON_IsString(unit)) {

                snprintf(line, sizeof(line),
                         "- %s %s",
                         unit->valuestring,
                         ingredient_name->valuestring);
            }

            // Ingrediens uden mængde og enhed
            else {

                snprintf(line, sizeof(line),
                         "- %s",
                         ingredient_name->valuestring);
            }

            print_recipe_text(action, line, &row, offset);
        }

        // Viser instruktionerne
        if (cJSON_IsString(instructions)) {

            row++;

            print_recipe_text(action, "INSTRUCTIONS:",
                              &row, offset);

            print_recipe_text(action,
                              instructions->valuestring,
                              &row, offset);
        }

        // Viser hjælp til navigation nederst
        if (selected_control == 0) {

            print_line(action, getmaxy(action) - 2, 3,
                       "TYPE PORTIONS | ENTER: Apply | ESC: Return");

            curs_set(1);
            wmove(action, 2, 19 + input_length);

        } else {

            print_line(action, getmaxy(action) - 2, 3,
                       "UP/DOWN: Scroll | ESC: Back to Portions");

            curs_set(0);
        }

        wrefresh(action);

        int key = wgetch(action);

        // Brugeren redigerer antal portioner
        if (selected_control == 0) {

            if (key >= '0' && key <= '9') {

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

            } else if (key == KEY_BACKSPACE || key == 127 || key == 8) {

                replace_input = 0;

                if (input_length > 0) {
                    input_length--;
                    portion_input[input_length] = '\0';
                }

            } else if (key == '\n' || key == KEY_ENTER) {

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
                selected_control = 1;

            } else if (key == ESC) {
                break;
            }

        } else {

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

    // Nulstiller cursor efter portionsvælgeren
    curs_set(0);
    werase(action);
    box(action, 0, 0);
    wrefresh(action);
}


/*Funktionen sættes ind senere:*/
/* Viser brugerprofilskærmen og modtager et navn.
   Profilen gemmes endnu ikke. */
void make_user(WINDOW *action)
{
    char input[500];

    draw_window(action, "[ USER PROFILE ]");

    wattron(action, A_REVERSE);

    print_line(action, 2, 3, "Create a user profile");

    wattroff(action, A_REVERSE);

    read_input(action, input, sizeof(input));
}


/*Brugerprofil: valg og oprettelse*/
/* Viser profilmenuen. Returnerer 0 for ingen profil, 1 for ny profil,
   2 eller højere for en gemt profil og -1 hvis brugeren går tilbage. */
int profile_menu(WINDOW *action, User users[], int count)
{
    int total = count + 2;
    int selected = 0;
    int first = 0;
    int visible = getmaxy(action) - 6;

    while (1) {

        // Justerer hvilken del af listen der vises
        if (selected < first) {
            first = selected;
        }

        if (selected >= first + visible) {
            first = selected - visible + 1;
        }

        draw_window(action, "[ USER PROFILES ]");

        for (int i = first;
             i < total && i < first + visible;
             i++) {

            const char *text = "Continue without user profile";

            if (i == 1) {
                text = "Create new user profile";
            } else if (i > 1) {
                text = users[i - 2].name;
            }

            if (i == selected) {
                wattron(action, A_REVERSE);
            }

            print_line(action, 2 + i - first, 3, text);

            if (i == selected) {
                wattroff(action, A_REVERSE);
            }
        }

        print_line(action, getmaxy(action) - 2, 3,
                   "UP/DOWN: Move | ENTER: Select | ESC: Back");

        wrefresh(action);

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


/* Viser en liste med valgmuligheder og markerer de valgte.
   Kopi af display_ingredients uden ADD MORE. */
void display_options(WINDOW *action, const char *title,
                     StringList options, StringList *chosen,
                     int selected, int first)
{
    int height = getmaxy(action);
    int visible = height - 6;

    char line[512];

    draw_window(action, title);

    snprintf(line, sizeof(line),
             "Options: %d | Chosen: %d",
             options.count, chosen->count);

    print_line(action, 1, 3, line);

    // Viser de muligheder som der er plads til
    for (int i = first;
         i < options.count && i < first + visible;
         i++) {

        int checked = list_contains(*chosen, options.items[i]);

        // Fremhæver den mulighed markøren står på
        if (i == selected) {
            wattron(action, A_REVERSE);
        }

        // Gør valgte muligheder grønne
        if (checked) {
            wattron(action, COLOR_PAIR(3));
        }

        char mark = ' ';

        if (checked) {
            mark = 'x';
        }

        snprintf(line, sizeof(line),
                 "%d. [%c] %s",
                 i + 1, mark, options.items[i]);

        print_line(action, 2 + i - first, 3, line);

        if (checked) {
            wattroff(action, COLOR_PAIR(3));
        }

        if (i == selected) {
            wattroff(action, A_REVERSE);
        }
    }

    // Viser DONE
    wattron(action, COLOR_PAIR(5));

    if (selected == options.count) {
        wattron(action, A_REVERSE);
    }

    print_line(action, height - 3, 3, "[D = DONE]");

    wattroff(action, A_REVERSE);
    wattroff(action, COLOR_PAIR(5));

    print_line(action, height - 2, 3,
               "UP/DOWN: Move | ENTER: Select | ESC: Next");

    wrefresh(action);
}


/* Håndterer valg i en liste. Kopi af select_ingredients. */
void select_options(WINDOW *action, const char *title,
                    StringList options, StringList *chosen)
{
    int selected = 0;
    int first = 0;
    int visible = getmaxy(action) - 6;

    while (1) {

        // Justerer hvilken del af listen der vises
        if (selected < options.count) {

            if (selected < first) {
                first = selected;
            }

            if (selected >= first + visible) {
                first = selected - visible + 1;
            }
        }

        display_options(action, title, options, chosen,
                        selected, first);

        int key = wgetch(action);

        // Navigation op
        if (key == KEY_UP && selected > 0) {
            selected--;
        }

        // Navigation ned
        else if (key == KEY_DOWN && selected < options.count) {
            selected++;
        }

        // D eller ESC afslutter valget
        else if (key == 'd' || key == 'D' ||
                 key == ESC || key == KEY_LEFT) {

            return;
        }

        // Enter vælger den markerede mulighed
        else if (key == '\n' || key == KEY_ENTER) {

            // DONE
            if (selected == options.count) {
                return;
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


/* Søgning efter allergier. Kopi af input_ingredients med anden tekst. */
void input_allergies(WINDOW *action, StringList *chosen)
{
    char input[100];

    // Findes ingrediensfilen
    FILE *file = fopen("ingredients.txt", "r");

    if (file == NULL) {
        show_message(action, "Could not open ingredients.txt.");
        return;
    }

    fclose(file);

    while (1) {

        draw_window(action, "[ ALLERGIES ]");

        print_line(action, 2, 3,
                   "Type in your allergies:");

        print_line(action, getmaxy(action) - 2, 3,
                   "Empty ENTER: Next step");

        // Går videre hvis brugeren ikke indtaster noget
        if (!read_input(action, input, sizeof(input))) {
            return;
        }

        /* Søger efter ingredienser i backend*/
        StringList found = search_ingredients(input);

        // Til de prævalgte ingredienser
        add_preselected(chosen, input, found);

        // Brugeren vælger eller fravælger ingredienser
        int add_more = select_ingredients(action, found, chosen);

        // Frigør de midlertidige søgeresultater
        string_free(found);

        if (!add_more) {
            return;
        }
    }
}


/* Opretter en ny profil i det nederste vindue.
   Returnerer 0 hvis brugeren annullerer med et tomt navn. */
int create_user(WINDOW *action, User *user,
                StringList categories, StringList areas)
{
    draw_window(action, "[ USER PROFILE ]");

    print_line(action, 2, 3, "Type in a name (empty = cancel):");

    if (!read_input(action, user->name, sizeof(user->name))) {
        return 0;
    }

    UserPreferences new_preferences = {0};

    select_options(action, "[ ALLOWED CATEGORIES (none = all) ]",
                   categories, &new_preferences.allowed_categories);

    input_allergies(action, &new_preferences.allergies);

    select_options(action, "[ FAVORITE CATEGORIES ]",
                   categories, &new_preferences.favorite_categories);

    select_options(action, "[ FAVORITE AREAS ]",
                   areas, &new_preferences.favorite_areas);

    user->preferences = new_preferences;

    return 1;
}


/* Styrer User Profile: ingen profil, ny profil eller gemt profil. */
void user_profile(WINDOW *action,
                  StringList categories, StringList areas,
                  User users[], int *user_count,
                  User **selected_user,
                  UserPreferences *preferences,
                  int *profile_activated,
                  int *preferences_activated)
{
    int choice;
    int option = 0;

    // En gemt profil kan enten bruges eller redigeres
    do {
        choice = profile_menu(action, users, *user_count);

        if (choice >= 2) {
            option = profile_options(action, users[choice - 2].name);
        }
    } while (choice >= 2 && option < 0);

    // Brugeren gik tilbage
    if (choice < 0) {
        return;
    }

    // Fortsæt uden profil
    if (choice == 0) {

        *selected_user = NULL;
        preferences_free(*preferences);
        *preferences = (UserPreferences){0};
        *profile_activated = 1;
        *preferences_activated = 0;
        return;
    }

    // Opret ny profil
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
        save_all_users("brugere.txt", users, *user_count);
    }

    // Gemt profil
    else {

        if (option == 1) {

            // Intet ændres hvis brugeren fortryder
            if (!edit_user(action, &users[choice - 2],
                           categories, areas,
                           "[S = SAVE CHANGES AND EXIT]")) {
                return;
            }

            save_all_users("brugere.txt", users, *user_count);
        }

        *selected_user = &users[choice - 2];
    }

    preferences_free(*preferences);
    *preferences = preferences_copy((*selected_user)->preferences);
    *profile_activated = 1;
    *preferences_activated = 0;
}


/* Gør User Profile grøn og viser den valgte profil. */
void draw_profile_status(Windows windows, int selected,
                         User *selected_user, int profile_activated)
{
    if (profile_activated) {

        if (selected == 0) {
            wattron(windows.menu, A_REVERSE);
        }

        wattron(windows.menu, COLOR_PAIR(3));

        mvwprintw(windows.menu, 2, 3, "%-29s", "User Profile");

        wattroff(windows.menu, A_REVERSE);
        wattroff(windows.menu, COLOR_PAIR(3));

        wrefresh(windows.menu);
    }

    // Viser den valgte profil når markøren står på User Profile
    if (selected == 0) {

        const char *current_profile = "None chosen yet";

        if (selected_user != NULL) {
            current_profile = selected_user->name;
        } else if (profile_activated) {
            current_profile = "No profile";
        }

        print_line(windows.info, 4, 3, "Selected profile:");
        print_line(windows.info, 5, 3, current_profile);

        wrefresh(windows.info);
    }
}


/*Redigering af en gemt profil*/
/* Hvad brugeren valgte i en liste under redigering */
#define LIST_BACK -1
#define LIST_NEXT 0
#define LIST_SAVE 1
#define LIST_ADD 2


/* Vælg om en gemt profil skal bruges eller redigeres.
   Returnerer 0 for brug, 1 for rediger og -1 for tilbage. */
int profile_options(WINDOW *action, const char *name)
{
    const char *options[2] = {"Use profile", "Edit profile"};
    int selected = 0;

    while (1) {

        draw_window(action, "[ USER PROFILE ]");

        print_line(action, 1, 3, name);

        for (int i = 0; i < 2; i++) {

            if (i == selected) {
                wattron(action, A_REVERSE);
            }

            print_line(action, 2 + i, 3, options[i]);

            if (i == selected) {
                wattroff(action, A_REVERSE);
            }
        }

        print_line(action, getmaxy(action) - 2, 3,
                   "UP/DOWN: Move | ENTER: Select | ESC: Back");

        wrefresh(action);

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


/* Liste med flueben og knapper til redigering.
   Kopi af select_options og display_ingredients med SAVE CHANGES.
   search viser ADD MORE, og has_next viser DONE. */
int edit_list(WINDOW *action, const char *title,
              StringList options, StringList *chosen,
              int search, int has_next, const char *save_label)
{
    const char *labels[3];
    int results[3];
    int buttons = 0;

    if (search) {
        labels[buttons] = "[A = ADD MORE]";
        results[buttons++] = LIST_ADD;
    }

    if (has_next) {
        labels[buttons] = "[D = DONE]";
        results[buttons++] = LIST_NEXT;
    }

    labels[buttons] = save_label;
    results[buttons++] = LIST_SAVE;

    int height = getmaxy(action);
    int visible = height - 6;

    // Tre knapper kræver en linje mere
    if (buttons > 2) {
        visible--;
    }

    int selected = 0;
    int first = 0;
    char line[512];

    while (1) {

        // Justerer hvilken del af listen der vises
        if (selected < options.count) {

            if (selected < first) {
                first = selected;
            }

            if (selected >= first + visible) {
                first = selected - visible + 1;
            }
        }

        draw_window(action, title);

        if (search && options.count == 0) {
            print_line(action, 1, 3, "No matches found.");
        }

        else {
            snprintf(line, sizeof(line),
                     search ? "Matches: %d | Chosen: %d"
                            : "Options: %d | Chosen: %d",
                     options.count, chosen->count);

            print_line(action, 1, 3, line);
        }

        // Viser de muligheder som der er plads til
        for (int i = first;
             i < options.count && i < first + visible;
             i++) {

            int checked = list_contains(*chosen, options.items[i]);

            if (i == selected) {
                wattron(action, A_REVERSE);
            }

            if (checked) {
                wattron(action, COLOR_PAIR(3));
            }

            snprintf(line, sizeof(line),
                     "%d. [%c] %s",
                     i + 1, checked ? 'x' : ' ', options.items[i]);

            print_line(action, 2 + i - first, 3, line);

            if (checked) {
                wattroff(action, COLOR_PAIR(3));
            }

            if (i == selected) {
                wattroff(action, A_REVERSE);
            }
        }

        // Viser knapperne nederst
        for (int j = 0; j < buttons; j++) {

            wattron(action, COLOR_PAIR(5));

            if (selected == options.count + j) {
                wattron(action, A_REVERSE);
            }

            print_line(action, height - 2 - buttons + j, 3, labels[j]);

            wattroff(action, A_REVERSE);
            wattroff(action, COLOR_PAIR(5));
        }

        print_line(action, height - 2, 3,
                   "UP/DOWN: Move | ENTER: Select | ESC: Back");

        wrefresh(action);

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

        else if ((key == 'd' || key == 'D') && has_next) {
            return LIST_NEXT;
        }

        else if (key == 's' || key == 'S') {
            return LIST_SAVE;
        }

        else if (key == ESC || key == KEY_LEFT) {
            return LIST_BACK;
        }

        else if (key == '\n' || key == KEY_ENTER) {

            // En knap er valgt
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


/* Søgning efter flere allergier under redigering.
   Kopi af input_allergies, hvor man også kan gå tilbage og gemme. */
int edit_allergy_search(WINDOW *action, StringList *chosen,
                        const char *save_label)
{
    char input[100];

    // Findes ingrediensfilen
    FILE *file = fopen("ingredients.txt", "r");

    if (file == NULL) {
        show_message(action, "Could not open ingredients.txt.");
        return LIST_NEXT;
    }

    fclose(file);

    while (1) {

        draw_window(action, "[ EDIT: ADD ALLERGIES ]");

        print_line(action, 2, 3,
                   "Type in your allergies:");

        print_line(action, getmaxy(action) - 2, 3,
                   "Empty ENTER: Next step | ESC: Back");

        wmove(action, 3, 3);
        curs_set(1);
        wrefresh(action);

        // ESC som første tast går et trin tilbage
        int key = wgetch(action);

        if (key == ESC || key == KEY_LEFT) {
            curs_set(0);
            return LIST_BACK;
        }

        // Andre taster sendes videre til tekstinput
        ungetch(key);

        if (!read_input(action, input, sizeof(input))) {
            return LIST_NEXT;
        }

        // ESC trykket midt i teksten
        if (strchr(input, ESC) != NULL) {
            return LIST_BACK;
        }

        /* Søger efter ingredienser i backend*/
        StringList found = search_ingredients(input);

        // Til de prævalgte ingredienser
        add_preselected(chosen, input, found);

        int result = edit_list(action, "[ EDIT: ALLERGY MATCHES ]",
                               found, chosen, 1, 1, save_label);

        // Frigør de midlertidige søgeresultater
        string_free(found);

        // ADD MORE og ESC går tilbage til søgefeltet
        if (result == LIST_NEXT || result == LIST_SAVE) {
            return result;
        }
    }
}


/* Redigerer en gemt profil. ESC går et trin tilbage.
   Returnerer 1 hvis ændringerne skal gemmes og 0 hvis de fortrydes. */
int edit_user(WINDOW *action, User *user,
              StringList categories, StringList areas,
              const char *save_label)
{
    // Der arbejdes på en kopi, så intet ændres før SAVE eller APPLY
    UserPreferences edited = preferences_copy(user->preferences);
    StringList allergy_list = {0};

    int step = 0;
    int result = LIST_NEXT;

    while (step >= 0 && result != LIST_SAVE) {

        switch (step) {

            case 0:
                result = edit_list(action,
                                   "[ EDIT: ALLOWED CATEGORIES (none = all) ]",
                                   categories, &edited.allowed_categories,
                                   0, 1, save_label);
                break;

            case 1:
                // Fjernede allergier bliver på listen, så de kan vælges igen
                for (int i = 0; i < edited.allergies.count; i++) {
                    string_add(&allergy_list, edited.allergies.items[i]);
                }

                // Uden allergier springes trinnet over i samme retning
                if (allergy_list.count > 0) {
                    result = edit_list(action, "[ EDIT: CURRENT ALLERGIES ]",
                                       allergy_list, &edited.allergies,
                                       0, 1, save_label);
                }
                break;

            case 2:
                result = edit_allergy_search(action, &edited.allergies,
                                             save_label);
                break;

            case 3:
                result = edit_list(action, "[ EDIT: FAVORITE CATEGORIES ]",
                                   categories, &edited.favorite_categories,
                                   0, 1, save_label);
                break;

            case 4:
                // Sidste trin har ingen DONE
                result = edit_list(action, "[ EDIT: FAVORITE AREAS ]",
                                   areas, &edited.favorite_areas,
                                   0, 0, save_label);
                break;
        }

        if (result == LIST_NEXT) {
            step++;
        } else if (result == LIST_BACK) {
            step--;
        }
    }

    string_free(allergy_list);

    // ESC hele vejen tilbage: ændringerne kasseres
    if (result != LIST_SAVE) {
        preferences_free(edited);
        return 0;
    }

    preferences_free(user->preferences);
    user->preferences = edited;

    return 1;
}


/* Gør Preferences grøn når der er anvendt midlertidige ændringer.
   Kopi af den grønne markering i draw_profile_status. */
void draw_preferences_status(Windows windows, int selected,
                             int preferences_activated)
{
    if (preferences_activated) {

        if (selected == 2) {
            wattron(windows.menu, A_REVERSE);
        }

        wattron(windows.menu, COLOR_PAIR(3));

        mvwprintw(windows.menu, 4, 3, "%-29s", "Preferences");

        wattroff(windows.menu, A_REVERSE);
        wattroff(windows.menu, COLOR_PAIR(3));

        wrefresh(windows.menu);
    }
}
