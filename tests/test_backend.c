/*
Tests for the most important functions in backend.c.
Compile and run from the tests folder:
    gcc -std=c11 -Wall -Wextra test_backend.c ../app/backend.c ../app/cJSON.c -I../app -o test_backend -lm
    ./test_backend
If a test fails, assert stops the program and prints the line that failed.
*/

#define _POSIX_C_SOURCE 200809L // makes chdir available with -std=c11

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "backend.h"

// Defined in backend.c, but not declared in backend.h
int recipe_is_allowed(cJSON *recipe, UserPreferences preferences);

static void test_string_list(void)
{
    StringList chosen = {0};
    string_add(&chosen, "Tomato");
    string_add(&chosen, "tomato");
    assert(chosen.count == 1);
    assert(list_contains(chosen, "TOMATO") == 1);
    string_free(chosen);
    printf("[PASS] StringList case-insensitivity and duplicates\n");
}

static void test_search(void)
{
    StringList matches = search_ingredients("tomato");
    StringList preselected = {0};
    add_preselected(&preselected, "tomato", matches);

    assert(matches.count == 17);
    assert(preselected.count == 2);
    assert(list_contains(preselected, "tomato") == 1);
    assert(list_contains(preselected, "tomatoes") == 1);

    string_free(preselected);
    string_free(matches);
    printf("[PASS] Ingredient search and preselection\n");
}

static void test_hard_rules(void)
{
    UserPreferences prefs = {0};
    string_add(&prefs.allergies, "peanuts");
    string_add(&prefs.allowed_categories, "Beef");

    cJSON *ok = cJSON_Parse("{\"category\":\"Beef\",\"ingredients\":[{\"name\":\"Beef\"}]}");
    cJSON *allergy = cJSON_Parse("{\"category\":\"Beef\",\"ingredients\":[{\"name\":\"Peanuts\"}]}");
    cJSON *category = cJSON_Parse("{\"category\":\"Pork\",\"ingredients\":[{\"name\":\"Pork\"}]}");

    assert(recipe_is_allowed(ok, prefs) == 1);
    assert(recipe_is_allowed(allergy, prefs) == 0);
    assert(recipe_is_allowed(category, prefs) == 0);

    preferences_free(prefs);
    cJSON_Delete(ok);
    cJSON_Delete(allergy);
    cJSON_Delete(category);
    printf("[PASS] Allergy and category filtering\n");
}

static void test_ranking(void)
{
    // With onion and carrots chosen, Stew matches two ingredients and Cake one.
    cJSON *meals = cJSON_Parse(
        "[{\"name\":\"Stew\",\"category\":\"Beef\",\"area\":\"Irish\","
        "  \"ingredients\":[{\"name\":\"onion\"},{\"name\":\"carrots\"},{\"name\":\"beef\"}]},"
        " {\"name\":\"Cake\",\"category\":\"Dessert\",\"area\":\"British\","
        "  \"ingredients\":[{\"name\":\"carrots\"},{\"name\":\"flour\"}]}]");

    StringList chosen = {0};
    string_add(&chosen, "onion");
    string_add(&chosen, "carrots");

    UserPreferences prefs = {0};
    string_add(&prefs.favorite_categories, "Dessert");
    string_add(&prefs.favorite_areas, "British");

    RecipeResult best[2];
    choose_best_recipes(meals, chosen, prefs, 2, best);

    // Favourites add 0.1 each, but never outrank a recipe with more matches
    assert(strcmp(cJSON_GetObjectItem(best[0].recipe, "name")->valuestring, "Stew") == 0);
    assert(fabs(best[0].score - 2.0) < 0.001);
    assert(fabs(best[1].score - 1.2) < 0.001);

    string_free(best[0].matching);
    string_free(best[1].matching);
    preferences_free(prefs);
    string_free(chosen);
    cJSON_Delete(meals);
    printf("[PASS] Ranking and favourite bonus\n");
}

static void test_scaling(void)
{
    cJSON *recipe = cJSON_Parse(
        "{\"portions\":4,\"ingredients\":["
        "{\"name\":\"Minced Beef\",\"amount\":500,\"unit\":\"g\"},"
        "{\"name\":\"Worcestershire Sauce\",\"note\":\"Dash\"}]}");
    cJSON *ingredients = cJSON_GetObjectItem(recipe, "ingredients");

    scale_recipe(recipe, 8);

    assert(cJSON_GetObjectItem(recipe, "portions")->valuedouble == 8);
    assert(cJSON_GetObjectItem(cJSON_GetArrayItem(ingredients, 0), "amount")->valuedouble == 1000);
    assert(cJSON_GetObjectItem(cJSON_GetArrayItem(ingredients, 1), "amount") == NULL);

    cJSON_Delete(recipe);
    printf("[PASS] Scaling from 4 to 8 portions\n");
}

static void test_profiles(void)
{
    char line[] = "Christoffer|peanuts;shrimp|Beef;Chicken;Pasta|Pasta|Italian;Thai";
    User user = {0};
    assert(read_user(line, &user) == 1);

    save_all_users("test_users.txt", &user, 1);
    User loaded[1] = {0};
    int count = read_users("test_users.txt", loaded, 1);
    remove("test_users.txt");

    assert(count == 1);
    assert(strcmp(loaded[0].name, "Christoffer") == 0);
    assert(loaded[0].preferences.allergies.count == 2);
    assert(loaded[0].preferences.allowed_categories.count == 3);
    assert(loaded[0].preferences.favorite_categories.count == 1);
    assert(loaded[0].preferences.favorite_areas.count == 2);

    char broken[] = "Broken|peanuts|Beef";
    User rejected = {0};
    assert(read_user(broken, &rejected) == 0);

    preferences_free(user.preferences);
    preferences_free(loaded[0].preferences);
    preferences_free(rejected.preferences);
    printf("[PASS] Saving and reading profiles\n");
}

int main(void)
{
    // search_ingredients reads ingredients.txt from the current folder,
    // so the tests run inside the app folder
    if (chdir("../app") != 0) {
        printf("Could not find the app folder. Run the tests from the tests folder.\n");
        return 1;
    }

    test_string_list();
    test_search();
    test_hard_rules();
    test_ranking();
    test_scaling();
    test_profiles();
    printf("=== All backend tests passed ===\n");
    return 0;
}
