#ifndef UI_CURSES_H
#define UI_CURSES_H

#include <ncurses.h>
#include "ui.h"

// Sets the window the ncurses ui functions draw into (call before using them).
void ui_set_window(WINDOW *w);

// ncurses versions of ask() and create_user() from backend.c
void ui_ask(const char *question, char *answer, int size);
void ui_create_user(User *u);

#endif
