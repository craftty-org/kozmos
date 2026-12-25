#include <ncurses.h>

#include <stddef.h>
#include <string.h>

__unsafe void ui(char *buf, size_t buflen) {
    const char *mesg = "Enter a string: ";
    int row, col;

    if (buf == NULL || buflen == 0) 
        return;

    initscr();
    getmaxyx(stdscr, row, col);
    mvprintw(row / 2, (col - strlen(mesg)) / 2, "%s", mesg);

    getnstr((char *)buf, buflen - 1);
    mvprintw(LINES - 2, 0, "You entered %s: ", buf);
    getch();
    endwin();

}

int main(void) {
    char input[256];
    ui(input, sizeof(input));
    return 0;
}
