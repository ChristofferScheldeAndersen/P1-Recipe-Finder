#include "ui.h"

int main(void) {

    if (!initialize_ncurses()) {
        return 1;
    }

    initialize_colors();
    show_welcome_screen();

    Windows windows = {0};

    if (!create_windows(&windows)) {
        cleanup_ncurses(windows);
        puts("Could not create interface windows.");
        return 1;
    }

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