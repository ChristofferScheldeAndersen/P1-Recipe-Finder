# Hjælpefilen i compat/ bruges kun på Mac. Andre systemer bygger som før.
ifeq ($(shell uname),Darwin)
MAC_FLAGS = -Icompat -I/opt/homebrew/include -L/opt/homebrew/lib
endif

recipe_finder: main.c ncurses.c ncurses.h backend.c backend.h cJSON.c cJSON.h pdf_generator.c pdf_generator.h
	gcc -std=c11 -Wall -Wextra -Wno-format-truncation $(MAC_FLAGS) main.c ncurses.c backend.c cJSON.c pdf_generator.c -o recipe_finder -lncurses -lhpdf -lm