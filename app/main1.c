#include <stdio.h>
#include "ncurses.h"
#include "backend.h"

int main(void)
{
    // Indlæs opskrifterne
    cJSON *recipe_data = load_recipes("recipes.json");

    if (recipe_data == NULL) {
        puts("Could not load recipe database.");
        return 1;
    }

    cJSON *meals = cJSON_GetObjectItem(recipe_data, "meals");

    if (!cJSON_IsArray(meals)) {
        cJSON_Delete(recipe_data);
        puts("Recipe database does not contain a valid meals array.");
        return 1;
    }

    // Start ncurses
    if (!initialize_ncurses()) {
        cJSON_Delete(recipe_data);
        return 1;
    }

    initialize_colors();
    show_welcome_screen();

    // Opret programmets tre vinduer
    Windows windows = {0};

    if (!create_windows(&windows)) {
        cleanup_ncurses(windows);
        cJSON_Delete(recipe_data);
        puts("Could not create windows.");
        return 1;
    }

    // Start hovedmenuen
    run_menu(windows, meals);

    // Frigør vinduer og hukommelse
    cleanup_ncurses(windows);
    cJSON_Delete(recipe_data);

    return 0;
}