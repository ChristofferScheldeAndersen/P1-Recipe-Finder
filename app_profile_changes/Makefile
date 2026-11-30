# Hjælpefilen i compat/ bruges kun på Mac. Andre systemer bygger som før.
ifeq ($(shell uname),Darwin)
MAC_FLAGS = -Icompat
endif

recipe_finder: main.c ncurses.c ncurses.h backend.c backend.h cJSON.c cJSON.h
	gcc -std=c11 -Wall -Wextra $(MAC_FLAGS) main.c ncurses.c backend.c cJSON.c -o recipe_finder -lncurses -lm
