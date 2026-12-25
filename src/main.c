#include <ncurses.h>

#include <string.h>

__unsafe int main(void) {
    const char *mesg = "Enter a string: ";
    char str[80];

    int row, col;

    initscr();
    getmaxyx(stdscr, row, col);
    mvprintw(row / 2, (col - strlen(mesg)) / 2, "%s", mesg);

    getnstr(str, sizeof(str) - 1);
    mvprintw(LINES - 2, 0, "You entered %s: ", str);
    getch();
    endwin();

    return 0;
}
