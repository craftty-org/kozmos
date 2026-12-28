#ifndef WINDOW_H
#define WINDOW_H

#include <notcurses/notcurses.h>

typedef struct {
    int startx, starty;
    int height, width;
    struct ncplane *plane;
} WIN;

void init_win_params(struct notcurses *nc, WIN *p_win);

#endif /* ifndef WINDOW_H */
