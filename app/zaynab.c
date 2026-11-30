#include <stdio.h>
#include <ncurses/ncurses.h>
#include "backend.h"
#include "cJSON.h"
#include "pdf_generator.h"

/*Kompiler sådan: gcc zaynab.c backend.c cJSON.c pdf_generator.c -o zaynab.exe -lncursesw -lhpdf*/

// struct for showing for example a "(number)" to the right of currently selected item
struct Display {
    char user_name[30];
    int ingredients_typed;
    UserPreferences preferences;
    char erase;
};



void input_ingredients(WINDOW *action, StringList *chosen);

void make_user(WINDOW *action);

void user_preferences(WINDOW *action);

void show_recipe(WINDOW *action, cJSON *recipe);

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
StringList chosen_ingredients = {0};
profile.ingredients_typed = 0;


// Load recipe database
cJSON *recipe_data = load_recipes("recipes.json");

if (recipe_data == NULL) {
    endwin();
    puts("Could not load recipe database.");
    return 1;
}

// Get the meals array from the JSON database
cJSON *meals = cJSON_GetObjectItem(recipe_data, "meals");

if (!cJSON_IsArray(meals)) {
    cJSON_Delete(recipe_data);
    endwin();
    puts("Recipe database does not contain a valid meals array.");
    return 1;
}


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
    /* WHILE LOOP */
    while (while_loop_running) {
        // constantly visible info
        mvprintw(LINES-3, 2, "Use arrow keys to navigate");
        mvprintw(LINES-2, 2, "Right arrow to select, left arrow to go back");
        refresh();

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

    if (i == 1 && ingredients_activated) {
        wattron(menu, COLOR_PAIR(3));
    }

    mvwprintw(menu, i + 2, 3, "%-*s",
              menu_w - 6, menu_items[i]);

    if (i == 1) {
        mvwprintw(menu, i + 2, 25, "(%d)",
                  profile.ingredients_typed);
    }

    if (i == 1 && ingredients_activated) {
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
            make_user(action);
        }


else if (menu_key_pressed == '\n' && selected == 3) {

    werase(action);
    box(action, 0, 0);

    if (chosen_ingredients.count == 0) {

        mvwprintw(action, 2, 3,
                  "Please select ingredients first.");
        mvwprintw(action, 4, 3,
                  "Press any key to return.");

        wrefresh(action);
        wgetch(action);
    }

    else {

        int number = 3;
        RecipeResult best[3] = {0};

        choose_best_recipes(
            meals,
            chosen_ingredients,
            profile.preferences,
            number,
            best
        );

        // Count how many recipes were found
        int available_recipes = 0;

        for (int i = 0; i < number; i++) {
            if (best[i].recipe != NULL) {
                available_recipes++;
            }
        }

        // Which recipe is currently selected
        int selected_recipe = 0;

        if (available_recipes == 0) {

            mvwprintw(action, 4, 3,
                      "No matching recipes found.");
            mvwprintw(action, 6, 3,
                      "Press any key to return.");

            wrefresh(action);
            wgetch(action);
        }

        else {

            // Recipe navigation loop
            while (1) {

                werase(action);
                box(action, 0, 0);

                mvwprintw(action, 2, 3,
                          "YOUR BEST RECIPES");

                // Display recipes
                for (int i = 0; i < available_recipes; i++) {

                    cJSON *name =
                        cJSON_GetObjectItem(best[i].recipe, "name");

                    if (!cJSON_IsString(name)) {
                        continue;
                    }

                    // Highlight selected recipe
                    if (i == selected_recipe) {
                        wattron(action, A_REVERSE);
                    }

                    mvwprintw(action, 4 + i, 3,
                        "%d. %s (%d/%d matches)",
                        i + 1,
                        name->valuestring,
                        best[i].matching.count,
                        best[i].total_ingredients);

                    if (i == selected_recipe) {
                        wattroff(action, A_REVERSE);
                    }
                }

                mvwprintw(action, action_h - 2, 3,
                    "ENTER: Open | ESC: Back");

                wrefresh(action);

                int key = wgetch(action);

                if (key == KEY_UP && selected_recipe > 0) {
                    selected_recipe--;
                }

                else if (key == KEY_DOWN &&
                         selected_recipe < available_recipes - 1) {
                    selected_recipe++;
                }

                else if (key == '\n' || key == KEY_ENTER) {
                    show_recipe(action, best[selected_recipe].recipe);
                }

                else if (key == 27) {
                    break;
                }
            }
        }

        // Free matching ingredient lists
        for (int i = 0; i < number; i++) {
            string_free(best[i].matching);
        }
    }
}


        else if (menu_key_pressed == '\n' && selected == 4) {
            while_loop_running = 0;
        }
    }

    // clean up
    delwin(menu);
    delwin(info);
    delwin(action);
   string_free(chosen_ingredients);
    cJSON_Delete(recipe_data);
    endwin();
    return 0;
}


void show_recipe(WINDOW *action, cJSON *recipe) {

    werase(action);
    box(action, 0, 0);

    cJSON *name = cJSON_GetObjectItem(recipe, "name");

    if (cJSON_IsString(name)) {
        mvwprintw(action, 1, 3, "%s", name->valuestring);
    }

    // Get ingredients
    cJSON *ingredients =
        cJSON_GetObjectItem(recipe, "ingredients");

    mvwprintw(action, 3, 3, "INGREDIENTS:");

    int row = 4;

    cJSON *ingredient;
    cJSON_ArrayForEach(ingredient, ingredients) {

        cJSON *ingredient_name =
            cJSON_GetObjectItem(ingredient, "name");

        cJSON *amount =
            cJSON_GetObjectItem(ingredient, "amount");

        cJSON *unit =
            cJSON_GetObjectItem(ingredient, "unit");

        if (cJSON_IsString(ingredient_name)) {

            if (cJSON_IsNumber(amount) && cJSON_IsString(unit)) {
                mvwprintw(action, row, 3, "- %g %s %s",
                    amount->valuedouble,
                    unit->valuestring,
                    ingredient_name->valuestring);
            }
            else if (cJSON_IsNumber(amount)) {
                mvwprintw(action, row, 3, "- %g %s",
                    amount->valuedouble,
                    ingredient_name->valuestring);
            }
            else if (cJSON_IsString(unit)) {
                mvwprintw(action, row, 3, "- %s %s",
                    unit->valuestring,
                    ingredient_name->valuestring);
            }
            else {
                mvwprintw(action, row, 3, "- %s",
                    ingredient_name->valuestring);
            }

            row++;
        }
    }

    cJSON *instructions =
        cJSON_GetObjectItem(recipe, "instructions");

    if (cJSON_IsString(instructions)) {

        mvwprintw(action, row + 1, 3, "INSTRUCTIONS:");

        mvwprintw(action, row + 2, 3, "%s",
            instructions->valuestring);
    }

    // New code for the PDF export feature 
    mvwprintw(action,getmaxy(action) - 2, 3, "Press P to export to PDF or ESC to return");

    wrefresh(action);

    int key;

    //New feature: Export to PDF
    while ((key = wgetch(action)) !=27){

        if (key == 'p' || key == 'P') {
            int success = export_recipe_pdf(recipe);
            int status_row = getmaxy(action) - 3;

            //Clear the previous status message
            mvwprintw(action, status_row, 3, "%*s", getmaxx(action) - 6, " ");

            if (success) {
                mvwprintw(action, status_row, 3, "Recipe exported to recipe.pdf successfully.");
            } else {
                mvwprintw(action, status_row, 3, "Failed to export recipe to PDF.");
            }

            wrefresh(action);
        }
    }

    werase(action);
    box(action, 0, 0);
    wrefresh(action);
}


void text_parser(char *text) {
    
    return;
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

// Automatically select an exact match
for (int i = 0; i < found.count; i++) {

    if (suggest_ingredient(found.items[i], input)) {
        string_add(chosen, found.items[i]);
    }
}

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
    wattron(action, COLOR_PAIR(3));

    mvwprintw(action, i + 3, 3, "%d. [x] %s",
              i + 1, found.items[i]);

    wattroff(action, COLOR_PAIR(3));
}
else {
    mvwprintw(action, i + 3, 3, "%d. [ ] %s",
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
    mvwprintw(action, last_row + 1, last_col, "[A = ADD]");
    wattroff(action, COLOR_PAIR(5));
    if (selected == found.count) {
        wattroff(action, A_REVERSE);
      
    }

    // DONE
    if (selected == found.count + 1) {
        wattron(action, A_REVERSE);
    }

wattron(action, COLOR_PAIR(5));
mvwprintw(action, last_row + 2, last_col, "[D = DONE]");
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

// ENTER på en ingrediens: vælg eller fravælg
else if ((key == '\n' || key == KEY_ENTER) && selected < found.count) {

    if (list_contains(*chosen, found.items[selected])) {
        string_remove(chosen, found.items[selected]);
    }
    else {
        string_add(chosen, found.items[selected]);
    }
}

// ENTER på ADD MORE INGREDIENTS
else if ((key == '\n' || key == KEY_ENTER) && selected == found.count) {
    break;
}

else if (key == 'a' || key == 'A') {
    break;
}

// ENTER på DONE
else if ((key == '\n' || key == KEY_ENTER) && selected == found.count + 1) {
    string_free(found);
    return;
}



// D eller d afslutter
else if (key == 'd' || key == 'D') {
    string_free(found);
    return;
}
}
    }}

void make_user(WINDOW *action) {
  char input[500] = {0};

    werase(action);
    box(action, 0, 0);

    mvwprintw(action, 1, 2, "USER PROFILE");

 {
    wattron(action, A_REVERSE);
    mvwprintw(action, 2, 3, "Create a user profile");
    wattroff(action, A_REVERSE);
}

    wmove(action, 3, 3);
    wrefresh(action);

    echo();
    curs_set(1);

    wgetnstr(action, input, sizeof(input) - 1);

    noecho();
    curs_set(0);
    
 
}



/*prævalg ingredienser med*/
/*se hvilke ingredienser som matcher i  (ik bare 3/10 matches)*/
/* done og add more ingredients skal tilgås nemmere for brugeren*/