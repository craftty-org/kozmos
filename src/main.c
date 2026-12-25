#include <ncurses.h>

#include <stdio.h>

int main(void) {
    initscr();     // Init
    raw();         // Line buffering disabled
    keypad(stdscr, TRUE);    // Enable extended character (eg: Fn-Keys, numpad) input
    curs_set(1);   // Change cursor appearance, 0 - invisible, 1 - normal, 2 - strong
    noecho();      // Do not echo user input

    if (has_colors() == FALSE) {
        endwin();
        fprintf(stderr, "Your terminal does not support colors\n");
        return 1;
    }

    printw("Type a character to see it in bold\n");
    int ch = getch();

    if (ch == KEY_F(1)) {
        printw("F1 key pressed\n");
    } else {
        printw("The pressed key is ");
        attron(A_BOLD);
        printw("%c", ch);
        attroff(A_BOLD);
    }

    refresh();
    getch();
    endwin();

    return 0;
}
