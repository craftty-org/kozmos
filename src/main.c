#include <ncurses.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "api.h"

typedef struct {
    int rows;
    int cols;
} ScreenSize;

typedef struct {
    chtype ls, rs, ts, bs, tl, tr, bl, br; 
} WIN_BORDER;

typedef struct {
    int startx, starty, height, width;
    WIN_BORDER border;
} WIN;



ScreenSize init_ui() {
    ScreenSize size;
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, true);
    curs_set(0);

    if (!has_colors()) {
        endwin();
        printf("You terminal does not have color support\n");
        exit(1);
    }

    start_color();
    init_pair(1, COLOR_CYAN, COLOR_BLACK);   // Text color and text background color
    getmaxyx(stdscr, size.rows, size.cols);     // Boundaries
    return size;
}

void init_win_params(WIN *p_win) {
    p_win -> height = 3;
    p_win -> width = 10;
    p_win -> starty = (LINES - p_win -> height) / 2;   /* Calculating for a center placement */
    p_win -> startx = (COLS - p_win -> width) / 2;     /* width of the window */

    p_win -> border.ls = '|';  // Left side of the window
    p_win -> border.rs = '|';  // Right side of the window
    p_win -> border.ts = '-';  // Top side of the window
    p_win -> border.bs = '-';  // Bottom side of the window
    p_win -> border.tl = '+';  // Top-Left corner of the window
    p_win -> border.tr = '+';  // Top-Right corner of the window
    p_win -> border.bl = '+';  // Bottom-Left corner of the window
    p_win -> border.br = '+';  // Bottom-Right corner of the window
}

void create_box(WIN *p_win, bool flag) {
    int i, j, x, y, w, h;

    x = p_win -> startx;
    y = p_win -> starty;
    w = p_win -> width;
    h = p_win -> height;

    if (flag == TRUE) {
        mvaddch(y, x, p_win -> border.tl);
        mvaddch(y, x + w, p_win -> border.tr);
        mvaddch(y + h, x, p_win -> border.bl);
        mvaddch(y + h, x + w, p_win -> border.br);

        mvhline(y, x + 1, p_win -> border.ts, w - 1);
        mvhline(y + h, x + 1, p_win -> border.bs, w - 1);
        mvvline(y + 1, x, p_win -> border.ls, h - 1);
        mvvline(y + 1, x + w, p_win -> border.rs, h - 1);
    } else {
        for (j = y; j <= y + h; ++j) {
            for (i = x; i <= x + w; ++i) {
                mvaddch(j, i, ' ');
            }
        }
    }

    refresh();
}

void run_ui() {
    WIN win;
    int ch;

    ScreenSize term = init_ui(); (void) term;
    
    init_win_params(&win);
    
    attron(COLOR_PAIR(1));
    printw("Press 'q' or F1 to exit");
    String_View key = get_api_key();
    printw("\nNASA_API_KEY: %s\n", key.data);
    refresh();
    attroff(COLOR_PAIR(1));

    create_box(&win, TRUE);

    while ((ch = getch()) != 'q' && ch != KEY_F(1)) {
        create_box(&win, FALSE);
        switch (ch) {
            case KEY_LEFT :
                --win.startx;
                break;
            case KEY_RIGHT :
                ++win.startx;
                break;
            case KEY_UP :
                --win.starty;
                break;
            case KEY_DOWN :
                ++win.starty;
                break;
        }
        create_box(&win, TRUE);
    }
    endwin();
}

int main() {
    run_ui();

    return 0;
}
