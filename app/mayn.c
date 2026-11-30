#include "ncurses.h"

int main(void) {
    initialize_ncurses();
    initialize_colors();

    show_welcome_screen();

    Windows windows;
    create_windows(&windows);

    cJSON *meals = load_recipes("recipes.Json");

    if (meals == NULL) {
        cleanup_ncurses(windows);
        return 1;
    }

    run_menu(windows, meals);

    cJSON_Delete(meals);
    cleanup_ncurses(windows);

    return 0;
}