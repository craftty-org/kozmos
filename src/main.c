#include <ncurses.h>

#include <stdio.h>

int main(void) {
    initscr();     // Init
    noecho();      // Do not echo user input
    cbreak();      // Do not buffer user input, retain CTRL-Z and CTRL-C functions
    keypad(stdscr, TRUE);    // Enable extended character (eg: Fn-Keys, numpad) input
    curs_set(1);   // Change cursor appearance, 0 - invisible, 1 - normal, 2 - strong

    if (has_colors() == FALSE) {
        endwin();
        fprintf(stderr, "Your terminal does not support colors\n");
        return 1;
    }

    start_color();
    init_pair(1, COLOR_WHITE, COLOR_BLUE);   // foreground and background colors
    
    attron(COLOR_PAIR(1));

    int y, x;
    getmaxyx(stdscr, y, x);

    y = y * 0.5;
    x = (x * 0.5) - 6;
    mvwprintw(stdscr, y, x, "Hello World");
    mvwprintw(stdscr, 2, 2, "Hello World");
    refresh();

    attroff(COLOR_PAIR(1));

    getch();

    endwin();

    return 0;
}
