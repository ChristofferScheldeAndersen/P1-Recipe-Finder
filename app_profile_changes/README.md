# Changes to the meal planner menu (`zaynab.c`)

This covers the changes made on top of the base version of `zaynab.c` (the menu
with a single ingredient search, and no user profile function).

## Summary

| Area | Before | Now |
|---|---|---|
| User Profile | Nothing happened on Enter | Arrow-key menu: no profile, new profile or saved profile |
| Information window (top right) | Description only | Also shows the selected profile on the User Profile item |
| Type in Ingredients | One search, showing up to 5 matches | Repeated searches with a tick list |
| Main menu | No progress indication | User Profile and Type in Ingredients turn green |
| Ingredient counter | Always `(4)` | Number of ticked ingredients, starting at `(0)` |
| Preferences | Not implemented | Unchanged |
| Calculate Best Recipes | Not implemented | Unchanged |

## Build and run

Run these from this folder, because the program opens its data files by name.

```bash
make zaynab_app
```

```bash
./zaynab_app
```

The build shows two warnings (`text` in `text_parser` and `width` in
`input_ingredients` are unused). They do not stop the program.

Use a terminal with **at least 22 rows**. See "Known limits".

## Files

| File | Change |
|---|---|
| `zaynab.c` | Edited (details below) |
| `ui_curses.c`, `ui_curses.h` | New: ncurses versions of the functions in `ui.c` |
| `Makefile` | New `zaynab_app` target |
| `backend.c`, `backend.h`, `ui.c`, `ui.h`, `main.c` | Unchanged |

`brugere.txt` is written to when you create a new profile.

## 1. User profile

### What you do
Highlight **User Profile** and press Enter. Use up and down to move, Enter to
select, and the left arrow or ESC to go back without changing anything.

| Option | Result |
|---|---|
| Continue without user profile | Clears the selected profile and preferences |
| Create new user profile | Asks for a name, then preferences, then saves |
| A saved name | Selects that profile and loads its preferences |

An empty name cancels the new profile. The program holds at most 20 profiles.

When creating a profile, the preference screens use typed numbers:

1. Allowed categories (numbers separated by spaces; Enter keeps, `0` clears).
2. Allergies: search for ingredients, then press Enter on an empty search to finish.
3. Favourite categories.
4. Favourite areas.

### How it works
- At startup `read_users` loads `brugere.txt` into `users`.
- `profile_menu` draws the list and returns `0` (no profile), `1` (create),
  `2` or higher (saved profile, index + 2), or `-1` (went back).
- `ask_name` reads the new name in the bottom window.
- `ui_choose_preferences` (in `ui_curses.c`) runs the preference screens, and
  `save_all_users` writes the file.
- `selected_user` points to the chosen profile. `preferences` holds a copy of its
  preferences.

## 2. Selected profile in the information window

While **User Profile** is highlighted, the top right window shows
"Selected profile:" followed by:

| Situation | Text |
|---|---|
| Nothing chosen yet | `None chosen yet` |
| Continued without a profile | `No profile` |
| Profile picked or created | The profile's name |

The block runs each time the menu is redrawn and only when `selected == 0`.
`%.*s` shortens long names so they stay inside the window.

## 3. Type in Ingredients

### What you do
1. Type a search word and press Enter.
2. Move with up and down. Press Enter to tick `[x]` or untick `[ ]` a match.
3. Choose **[ADD MORE INGREDIENTS]** to search again, or **[DONE]** to return.

Pressing Enter on an empty search also returns to the menu.

### How it works
- `input_ingredients(action, &chosen_ingredients)` edits the list directly, so
  ticks are kept between searches and between visits to the tab.
- `search_ingredients` (backend) finds the matches.
- `string_add` (backend) adds a ticked ingredient. `string_remove`, a new helper
  in `zaynab.c`, removes an unticked one.
- The menu counter is set to `chosen_ingredients.count`.

## 4. Green menu items

Two flags, `profile_activated` and `ingredients_activated`, start at `0`. The
menu drawing loop switches on colour pair 3 (green) for an item when its flag is
set.

| Item | Turns green when |
|---|---|
| User Profile | A choice is made. Going back or cancelling does not count. |
| Type in Ingredients | The tab is opened, even if nothing is ticked. |

## 5. Supporting changes

- **Includes:** added `stdlib.h`, `string.h` and `ui_curses.h`.
  `<ncurses/ncurses.h>` became `<ncurses.h>` so it builds on macOS.
- **Recipe data:** `recipes_with_portions.json` is loaded to get the category and
  area lists for the preference screens.
- **Windows:** a full-screen `work` window is used by the preference screens, and
  arrow keys are enabled in the bottom window (`keypad`).
- **Why `ui_curses.c` exists:** `ui.c` uses `printf` and `scanf`, which break an
  ncurses screen. `ui_curses.c` has the same logic with ncurses input and output.
- **Cleanup:** the new lists, profiles and recipe data are freed on exit.

## Known limits

- **Small terminals:** the program accepts 18 rows, but the profile and
  ingredient lists need at least 22. Below that the lists are drawn incorrectly,
  and at 21 rows or fewer the layout calculation is invalid and may crash on some
  systems.
- **Many matches:** columns that do not fit the window width are not visible.
- The selected `preferences` and `chosen_ingredients` are not used yet. They are
  ready for the Calculate Best Recipes tab.
- The footer says "Right arrow to select", but Enter is what selects.
- Ticked ingredients are not saved when the program exits.
