recipe_finder: main.c backend.c backend.h ui.c ui.h cJSON.c cJSON.h
	gcc -std=c11 -Wall -Wextra main.c backend.c ui.c cJSON.c -o recipe_finder

zaynab_app: zaynab.c backend.c backend.h ui_curses.c ui_curses.h ui.h cJSON.c cJSON.h
	gcc -std=c11 -Wall -Wextra zaynab.c backend.c ui_curses.c cJSON.c -o zaynab_app -lncurses
