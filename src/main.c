#include <ncurses.h>

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int rows;
    int cols;
} ScreenSize;

__unsafe ScreenSize init_ui() {
    ScreenSize size;
    initscr();
    getmaxyx(stdscr, size.rows, size.cols);     // Boundaries
    return size;
}

__unsafe void ui(const char *path) {
    int ch, prev = EOF, y, x;

    FILE *f = fopen(path, "r");
    if (!f) {
        perror("Cannot open file");
        exit(1);
    }

    ScreenSize term = init_ui();

    int row = term.rows, cols = term.cols;
    (void)cols;

    while ((ch = fgetc(f)) != EOF) {
        getyx(stdscr, y, x);        // Current cursor position
        if (y == (row - 1)) {       // Are we at the end of the screen
            printw("<---Press any key--->");
            getch();
            clear();
            move(0, 0);
        }

        if (prev == '/' && ch == '*') {
            attron(A_BOLD);
            getyx(stdscr, y, x);
            move(y, x - 1);
            printw("%c%c", '/', ch);
        } else {
            printw("%c", ch);
        }
        refresh();
        if (prev == '*' && ch == '/')
            attroff(A_BOLD);

        prev = ch;
    }
    attroff(A_BOLD);
    printw("<---Press any key--->");
    refresh();
    getch();
    endwin();
    fclose(f);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage <file>\n");
        return 1;
    }
    ui(argv[1]);
    return 0;
}
