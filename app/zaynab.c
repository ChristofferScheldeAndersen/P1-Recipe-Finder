#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ncurses.h>
#include "backend.h"
#include "ui_curses.h"

/*Kompiler sådan: gcc zaynab.c -o zaynab.exe -lncursesw*/

// struct for showing for example a "(number)" to the right of currently selected item
struct Display {
    char user_name[30];
    int ingredients_typed;
    int preferences;
    char erase;
};

void printText(WINDOW *parent, const char *text) {
    WINDOW *child = derwin(parent, getmaxy(parent) - 4, getmaxx(parent) - 6, 2, 3);

    if (child == NULL) return;

    waddstr(child, text);
    delwin(child);

    // check if text exceeds window character limit, call scrolling function if yes?
}

void input_ingredients(WINDOW *action, StringList *chosen);

static void string_remove(StringList *list, const char *text);

int profile_menu(WINDOW *action, User users[], int count);

int ask_name(WINDOW *action, char *name, int size);

int main(void) {
    // start ncurses


    initscr();
    cbreak();
    noecho();
    curs_set(0);

    // check terminal size
    if (LINES < 18 || COLS < 50) {
        endwin();
        puts("Terminal must be at least 50x18.");
        return 1;
    }

struct Display profile = {0};

profile.ingredients_typed = 0;
StringList chosen_ingredients = {0};

// User profile data
User users[20] = {0};
int user_count = read_users("brugere.txt", users, 20);
User *selected_user = NULL;
UserPreferences preferences = {0}; // preferences of the chosen profile

// categories and areas are needed when a new profile chooses preferences
cJSON *recipe_data = load_recipes("recipes_with_portions.json");
cJSON *meals = cJSON_GetObjectItem(recipe_data, "meals");
StringList categories = recipe_options(meals, "category");
StringList areas = recipe_options(meals, "area");

    // colors
    start_color();
    init_pair(1, COLOR_WHITE, COLOR_BLACK);
    init_pair(2, COLOR_BLUE, COLOR_BLACK);
    init_pair(3, COLOR_GREEN, COLOR_BLACK);
    init_pair(4, COLOR_RED, COLOR_BLACK);
    init_pair(5, COLOR_YELLOW, COLOR_BLACK);
    init_pair(6, COLOR_BLACK, COLOR_BLACK);
    bkgd(COLOR_PAIR(1));


 box(stdscr, 0, 0);
  int tast;
    for (int i = 0; i < 15; i++)

    {
    clear();
    mvprintw(i, 35, "Welcome to our meal planning program");
    refresh();
    napms(100);

    }
    attron(COLOR_PAIR(3));
    napms(500);
    mvprintw(10, 40, "Press SPACE to show menu");
    attroff(COLOR_PAIR(3));
    refresh();

    do
    {
        tast = getch();
    }
    while (tast != ' ');

     werase(stdscr);
     wrefresh(stdscr);


    // menu window
    int menu_h = 10, menu_w = 35, menu_y = 2, menu_x = 2;
    // information window
    int info_h = 10, info_w = COLS - 40, info_y = 2, info_x = 38; // You could also do (LINES-4)*0.2, but integer division truncates the decimal part
    // interaction window
    int action_h = (LINES-5)-info_h, action_w = COLS - 2, action_y = info_y+info_h, action_x = 2;

    // create windows
    // newwin(height, width, y, x)
    WINDOW *menu = newwin(menu_h, menu_w, menu_y, menu_x);
    WINDOW *info = newwin(info_h, info_w, info_y, info_x);
    WINDOW *action = newwin(action_h, action_w, action_y, action_x);
    // full-screen window the ui_curses functions draw into
    WINDOW *work = newwin(LINES, COLS, 0, 0);
    ui_set_window(work);

    // set the colors in each of our windows
    wbkgd(menu, COLOR_PAIR(1));
    wbkgd(info, COLOR_PAIR(1));
    wbkgd(action, COLOR_PAIR(1));

    // allows arrow keys in the menu window
    keypad(menu, TRUE);
    keypad(info, TRUE);
    keypad(action, TRUE);

    // menu selection items
    const char *menu_items[] = {
        "User Profile", "Type in Ingredients", "Preferences", "Calculate Best Recipes", "Exit"

    };

    // interaction window titles, only one that needs to update
    const char *action_titles[] = {
        "[ USER PROFILES ]", "[ INGREDIENTS SEARCH ]", "[ PREFERENCES ]", "[ 3 BEST RECIPES ]", "[ EXIT ]"
    };

    const char *info_action_contents[][2] = {
            {"Your user profile allows you to...", ""},
            {"Here you can type in your ingredients and...", "Input Ingredients: "},
            {"Here are your preferences...", "Toggled: "},
            {"Using your ingredients, we can calculate the best recipes...", "Three best recipes: "},
            {"Are you sure you want to exit?", ""}
    };


    /*
     *  index meanings:
     *  0 = User Profile, second index 0 = info and 1 = action
     *  1 = Type in Ingredients
     *  2 = Preferences
     *  3 = Calculate Best Recipes
     *  4 = Exit
     */

    int selected = 0; // the section you're hovering over in the menu
    int while_loop_running = 1; // enables or disables the while loop, 1 = enabled 0 = disabled, which ends the program
    int ingredients_activated = 0;
    int profile_activated = 0;

    /* WHILE LOOP */
    while (while_loop_running) {
        // constantly visible info
        mvprintw(LINES-3, 2, "Use arrow keys to navigate");
        mvprintw(LINES-2, 2, "Right arrow to select, left arrow to go back");
        refresh();

        // what?
        werase(menu);
        werase(action);
        werase(info);

        // draw borders
        box(menu, 0, 0);
        box(action, 0, 0);
        box(info, 0, 0);

        // window interaction for loop
   for (int i = 0; i < 5; i++) {

    if (i == selected) {
        wattron(menu, A_REVERSE);
    }

    if ((i == 0 && profile_activated) || (i == 1 && ingredients_activated)) {
        wattron(menu, COLOR_PAIR(3));
    }

    mvwprintw(menu, i + 2, 3, "%-*s",
              menu_w - 6, menu_items[i]);

    if (i == 1) {
        mvwprintw(menu, i + 2, 25, "(%d)",
                  profile.ingredients_typed);
    }

    if ((i == 0 && profile_activated) || (i == 1 && ingredients_activated)) {
        wattroff(menu, COLOR_PAIR(3));
    }

    if (i == selected) {
        wattroff(menu, A_REVERSE);
    }
}

        /* TEXT LOADING */
        // menu window title loader
        mvwprintw(menu, 0, 2, "[ SELECTION MENU ]");
        mvwprintw(info, 0, 2, "[ INFORMATION ]");
        mvwprintw(info, 0, 2, "[ INFORMATION ]");
        // both right windows' title loader);
        mvwprintw(action, 0, 2, "%s", action_titles[selected]);
        // contents (description) of windows
        mvwprintw(info, 2, 3, "%s", info_action_contents[selected][0]);
          if (selected == 0) {
            const char *current_profile = "None chosen yet";

            if (selected_user != NULL) {
                current_profile = selected_user->name;
            } else if (profile_activated) {
                current_profile = "No profile";
            }

            mvwprintw(info, 4, 3, "Selected profile:");
            mvwprintw(info, 5, 3, "%.*s", info_w - 6, current_profile);
        }
        mvwprintw(action, 2, 3, "%s", info_action_contents[selected][1]);

        // display
        wrefresh(menu);
        wrefresh(action);
        wrefresh(info);


        // wait for a key
        int menu_key_pressed = wgetch(menu);

         if (menu_key_pressed == KEY_UP && selected > 0) {
            selected--;
        } else if (menu_key_pressed == KEY_UP && selected == 0) {
            selected = 4;
        } else if (menu_key_pressed == KEY_DOWN && selected < 4) {
            selected++;
        } else if (menu_key_pressed == KEY_DOWN && selected == 4) {
            selected = 0;
        } 
        else if (menu_key_pressed == '\n' && selected == 1) {
        ingredients_activated = 1;
         input_ingredients(action, &chosen_ingredients);
         profile.ingredients_typed = chosen_ingredients.count;
}
        else if (menu_key_pressed == '\n' && selected == 0) {
            int choice = profile_menu(action, users, user_count);
            if (choice == 0) {
                profile_activated = 1;
                selected_user = NULL;
                preferences_free(preferences);
                preferences = (UserPreferences){0};
            }
            else if (choice == 1 && user_count < 20 && ask_name(action, users[user_count].name, sizeof(users[user_count].name))) {
                profile_activated = 1;
                selected_user = &users[user_count];
                selected_user->preferences = ui_choose_preferences((UserPreferences){0}, categories, areas);
                user_count++;
                save_all_users("brugere.txt", users, user_count);
                preferences_free(preferences);
                preferences = preferences_copy(selected_user->preferences);
            }
            else if (choice >= 2 && choice <= user_count + 1) {
                profile_activated = 1;
                selected_user = &users[choice - 2];
                preferences_free(preferences);
                preferences = preferences_copy(selected_user->preferences);
            }
            clear();
            refresh();
        }
        else if (menu_key_pressed == '\n' && selected == 4) {
            while_loop_running = 0;
        }
    }

    // clean up
    delwin(menu);
    delwin(info);
    delwin(action);
    delwin(work);
    endwin();

    string_free(chosen_ingredients);
    preferences_free(preferences);
    for (int i = 0; i < user_count; i++)
        preferences_free(users[i].preferences);
    string_free(categories);
    string_free(areas);
    cJSON_Delete(recipe_data);

    return 0;
}

void text_parser(char *text) {

    return;
}

// removes the first occurrence of text from the list (used when un-ticking an ingredient)
static void string_remove(StringList *list, const char *text)
{
    for (int i = 0; i < list->count; i++)
    {
        if (strcmp(list->items[i], text) == 0)
        {
            free(list->items[i]);
            for (int j = i; j < list->count - 1; j++)
                list->items[j] = list->items[j + 1];
            list->count--;
            return;
        }
    }
}

void input_ingredients(WINDOW *action, StringList *chosen)
{
    char input[100] = {0};

    keypad(action, TRUE);

    while (1) {

        input[0] = '\0';

        werase(action);
        box(action, 0, 0);

        mvwprintw(action, 2, 3, "Type in your ingredients:");
        wmove(action, 3, 3);
        wrefresh(action);
        echo();
        curs_set(1);

        wgetnstr(action, input, sizeof(input) - 1);

        noecho();
        curs_set(0);

        if (input[0] == '\0') {
            break;
        }

        StringList found = search_ingredients(input);

        int selected = 0;

        
while (1) {

    werase(action);
    box(action, 0, 0);

    mvwprintw(action, 1, 2, "[ INGREDIENT SEARCH ]");

    if (found.count == 0) {
        mvwprintw(action, 3, 3, "No matches found.");
    }
    int height = getmaxy(action);
    int width = getmaxx(action);

    // Display ingredients
    for (int i = 0; i < found.count; i++) {

        if (i == selected) {
            wattron(action, A_REVERSE);
        }
    int row = (i % (height - 6)) + 3;
    int col = (i / (height - 6)) * 30 + 3;

if (list_contains(*chosen, found.items[i])) {
    mvwprintw(action, row, col, "%d. [x] %s",
              i + 1, found.items[i]);
}
else {
    mvwprintw(action, row, col, "%d. [ ] %s",
              i + 1, found.items[i]);
}

        if (i == selected) {
            wattroff(action, A_REVERSE);
        }
    }
    int rows_per_column = height - 6;

    int last_row;
    int last_col;

if (found.count > 0) {
    last_row = ((found.count - 1) % rows_per_column) + 3;
    last_col = ((found.count - 1) / rows_per_column) * 30 + 3;
} else {
    last_row = 3;
    last_col = 3;
}

    // ADD MORE INGREDIENTS
    if (selected == found.count) {
        wattron(action, A_REVERSE);
       
    }

    wattron(action, COLOR_PAIR(5));
    mvwprintw(action, last_row + 1, last_col, "[ADD MORE INGREDIENTS]");
    wattroff(action, COLOR_PAIR(5));
    if (selected == found.count) {
        wattroff(action, A_REVERSE);
      
    }

    // DONE
    if (selected == found.count + 1) {
        wattron(action, A_REVERSE);
    }

wattron(action, COLOR_PAIR(5));
mvwprintw(action, last_row + 2, last_col, "[DONE]");
wattroff(action, COLOR_PAIR(5));

    if (selected == found.count + 1) {
        wattroff(action, A_REVERSE);
    }

    wrefresh(action);

    int key = wgetch(action);

    if (key == KEY_UP && selected > 0) {
        selected--;
    }
    else if (key == KEY_DOWN && selected < found.count + 1) {
        selected++;
    }
    else if ((key == '\n' || key == KEY_ENTER)
             && selected == found.count) {
        break;
    }
    else if ((key == '\n' || key == KEY_ENTER)
             && selected == found.count + 1) {
        string_free(found);
        return;
    }
    else if ((key == '\n' || key == KEY_ENTER)
             && selected < found.count) {

        if (list_contains(*chosen, found.items[selected])) {
            string_remove(chosen, found.items[selected]);
        }
        else {
            string_add(chosen, found.items[selected]);
        }

    }
} 
            string_free(found);


    }
        return;


}

// Interactive user profile menu (same layout and key handling as the ingredient list).
// Returns the same codes ui_profile() did: 0 = no profile, 1 = create new,
// 2.. = existing profile (index + 2). Returns -1 if the user goes back (left arrow / ESC).
int profile_menu(WINDOW *action, User users[], int count)
{
    int total = count + 2;
    int selected = 0;

    while (1)
    {
        werase(action);
        box(action, 0, 0);

        mvwprintw(action, 1, 2, "[ USER PROFILES ]");

        int height = getmaxy(action);

        for (int i = 0; i < total; i++)
        {
            if (i == selected)
            {
                wattron(action, A_REVERSE);
            }
            int row = (i % (height - 6)) + 3;
            int col = (i / (height - 6)) * 30 + 3;

            if (i == 0)
            {
                mvwprintw(action, row, col, "Continue without user profile");
            }
            else if (i == 1)
            {
                mvwprintw(action, row, col, "Create new user profile");
            }
            else
            {
                mvwprintw(action, row, col, "%s", users[i - 2].name);
            }

            if (i == selected)
            {
                wattroff(action, A_REVERSE);
            }
        }

        wrefresh(action);

        int key = wgetch(action);

        if (key == KEY_UP && selected > 0)
        {
            selected--;
        }
        else if (key == KEY_DOWN && selected < total - 1)
        {
            selected++;
        }
        else if (key == '\n' || key == KEY_ENTER)
        {
            return selected;
        }
        else if (key == KEY_LEFT || key == 27)
        {
            return -1;
        }
    }
}

// Asks for a name in the action window. Returns 1 if a name was entered, 0 if left empty (cancel).
int ask_name(WINDOW *action, char *name, int size)
{
    werase(action);
    box(action, 0, 0);

    mvwprintw(action, 1, 2, "[ USER PROFILES ]");
    mvwprintw(action, 2, 3, "Type in a name (empty = cancel):");
    wmove(action, 3, 3);
    wrefresh(action);

    echo();
    curs_set(1);

    wgetnstr(action, name, size - 1);

    noecho();
    curs_set(0);

    return name[0] != '\0';
}
