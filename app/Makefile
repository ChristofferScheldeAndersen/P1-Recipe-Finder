# The helper file in compat/ is only used on Mac. Other systems build as before.
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wno-format-truncation
LIBS = -lncursesw -lhpdf -lm

TARGET = recipe_finder.exe
SOURCES = main.c ui.c backend.c cJSON.c pdf_generator.c
HEADERS = ui.h backend.h cJSON.h pdf_generator.h

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(LIBS)

# Previous Makefile contents:
#ifeq ($(shell uname),Darwin)
#MAC_FLAGS = -Icompat
#endif

#recipe_finder: main.c ui.c ui.h backend.c backend.h cJSON.c cJSON.h pdf_generator.c pdf_generator.h
#	gcc -std=c11 -Wall -Wextra -Wno-format-truncation $(MAC_FLAGS) main.c ui.c backend.c cJSON.c pdf_generator.c -o recipe_finder -lncurses -lhpdf -lm