# Changes 1 December 2026

## Bug fixes

### The program froze when scaling portions
51 of 774 recipes had `portions: 0`, because none of their amounts are given in g or ml. When the user chose a number of portions, `scale_recipe` divided by 0, and `round_amounts` ended up in an infinite loop.

- `Data/data_processing/calculate_portions.c` (line 76): recipes without measurable amounts now get `portions: 1` instead of 0. The formula is otherwise unchanged.
- `recipes_with_portions.json` has been regenerated and copied to `app/`. Only the 51 recipes have changed.
- `Data/data_processing/README.md` describes the rounding up.

Limitation: the 51 recipes count as 1 portion, so scaled amounts can be too large.

### A favourite cuisine filtered out recipes
186 recipes have no cuisine (`area`). If a favourite cuisine was chosen, `choose_best_recipes` in `app/backend.c` skipped them entirely. Now they simply get no bonus. Categories have been fixed the same way.

### `ingredients.c` did not compile
`Data/data_processing/Ingredients_list/ingredients.c` was missing a `{` on line 51. The program now produces the same `ingredients.txt` as before.

## Clean-up in `app/ncurses.c`
The file has gone from 1,926 to 1,598 lines. Code that appeared several times has been merged:

- **Green menu:** `draw_menu` decides by itself which tabs are green (the `change_colour` array). `draw_preferences_status` has been removed.
- **Lists with checkboxes:** `display_ingredients` draws every list, and `edit_list` handles the keys. `select_ingredients` is a short call to `edit_list`.
- **Creating a profile:** `create_user` uses the same steps as editing (`edit_user`). `display_options`, `select_options` and `input_allergies` have been removed.
- **Unused code:** `make_user` has been removed.
- **Search input:** the ESC handling from the allergy search has moved into a new function, `read_search`, which both the ingredient search and the allergy search call.
it is now possible to exit the ingredient search by using the ESC key (this only works if it is the first key to be pressed!!!)

## Changed behaviour
- **Type in Ingredients:** ESC in the search field returns to the menu. Empty ENTER still works too. ESC typed after some text takes effect when ENTER is pressed, as in the allergy search.
- **Buttons:** `[D = NEXT]` in the profile steps; the ingredient list keeps `[D = DONE]`.
- **New profile:** you can only save in the last step (`[S = SAVE AND EXIT]`). ESC goes one step back, and ESC in the first step cancels.
- **Edit profile and Preferences:** you can still save or apply in every step.
- **Headings:** "EDIT:" has been removed.
- **Allowed categories:** all are selected from the start, and you untick the ones you don't want. At least one must be selected. If all are selected, the list is saved empty in `users.txt` (empty = all), as before.

## Other
- `categories.c` and `cuisines.c` (with their lists) have been deleted. The app builds the lists itself from the recipe file with `recipe_options`.
- An architecture diagram has been added: `arkitektur.png` and `arkitektur.svg`.

None of the changes have been committed yet.
