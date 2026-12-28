#include <notcurses/nckeys.h>
#include <notcurses/notcurses.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "observatories.h"
#include "window.h"
#include "observatories.h"

struct notcurses *init_ui(void) {
    notcurses_options opts = {
        .flags = NCOPTION_SUPPRESS_BANNERS,
    };

    struct notcurses *nc = notcurses_init(&opts, NULL);
    if (nc == NULL) {
        fprintf(stderr, "Failed to initialize notcurses\n");
        exit(1);
    }

    // Hide cursor
    notcurses_cursor_disable(nc);

    return nc;
}

void init_win_params(struct notcurses *nc, WIN *p_win) {
    unsigned rows, cols;
    notcurses_term_dim_yx(nc, &rows, &cols);

    p_win -> height = 5;
    p_win -> width = 20;
    p_win -> starty = (rows - p_win -> height) / 2;
    p_win -> startx = (cols - p_win -> width) / 2;

    ncplane_options nopts = {
        .y = p_win -> starty,
        .x = p_win -> startx,
        .rows = p_win -> height,
        .cols = p_win -> width,
    };

    p_win -> plane = ncplane_create(notcurses_stdplane(nc), &nopts);
}

void create_box(WIN *p_win, bool show) {
    if (!show) {
        ncplane_erase(p_win -> plane);
        return;
    }

    nccell ul, ur, ll, lr, hl, vl;
    nccell_init(&ul); nccell_init(&ur);
    nccell_init(&ll); nccell_init(&lr);
    nccell_init(&hl); nccell_init(&vl);

    nccell_load_char(p_win -> plane, &ul, '+');
    nccell_load_char(p_win -> plane, &ur, '+');
    nccell_load_char(p_win -> plane, &ll, '+');
    nccell_load_char(p_win -> plane, &lr, '+');
    nccell_load_char(p_win -> plane, &hl, '-');
    nccell_load_char(p_win -> plane, &vl, '|');

    // Cyan color
    nccell_set_fg_rgb8(&ul, 255, 255, 255);
    nccell_set_fg_rgb8(&ur, 255, 255, 255);
    nccell_set_fg_rgb8(&ll, 255, 255, 255);
    nccell_set_fg_rgb8(&lr, 255, 255, 255);
    nccell_set_fg_rgb8(&hl, 255, 255, 255);
    nccell_set_fg_rgb8(&vl, 255, 255, 255);

    ncplane_perimeter(p_win -> plane, &ul, &ur, &ll, &lr, &hl, &vl, 0);
}


int main(void) {
    struct notcurses *nc = init_ui();
    run_ui(nc);
    return 0;
}
