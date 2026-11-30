#include "ncurses.h"

int main(void) {

    initialize_ncurses();
    initialize_colors();
    show_welcome_screen();

    Windows windows;
    create_windows(&windows);

    cJSON *root = load_recipes("recipes_with_portions.json");

    if (root == NULL) {
        cleanup_ncurses(windows);
        return 1;
    }

    cJSON *meals = cJSON_GetObjectItem(root, "meals");

    if (!cJSON_IsArray(meals)) {
        cJSON_Delete(root);
        cleanup_ncurses(windows);
        return 1;
    }

        if (meals == NULL) {
            cleanup_ncurses(windows);
            return 1;
        }
    run_menu(windows, meals);

    cJSON_Delete(root);
    cleanup_ncurses(windows);

    return 0;
}