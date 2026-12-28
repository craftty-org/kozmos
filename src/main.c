#include <notcurses/nckeys.h>
#include <notcurses/notcurses.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "api.h"
#include "http.h"

typedef struct {
    int startx, starty;
    int height, width;
    struct ncplane *plane;
} WIN;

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

void run_ui(void) {
    struct notcurses *nc = init_ui();
    struct ncplane *stdn = notcurses_stdplane(nc);

    WIN win = {0};
    init_win_params(nc, &win);

    ncplane_set_fg_rgb8(stdn, 0, 255, 255);
    ncplane_putstr_yx(stdn, 0, 0, "Press 'q' or F1 to exit");

    // String_View key = get_api_key();
    //
    // if (key.data) {
    //     ncplane_printf_yx(stdn, 1, 0, "NASA_API_KEY: %.*s", (int)key.count, key.data);
    // } else {
    //     ncplane_putstr_yx(stdn, 1, 0, "NASA_API_KEY: (not set)");
    // }

    create_box(&win, true);

    notcurses_render(nc);

    ncinput ni;
    uint32_t id;

    while ((id = notcurses_get_blocking(nc, &ni)) != 'q' && id != NCKEY_F01) {
        create_box(&win, false);

        switch (id) {
            case NCKEY_LEFT: --win.startx; break;        
            case NCKEY_RIGHT: ++win.startx; break;        
            case NCKEY_UP: --win.starty; break;        
            case NCKEY_DOWN: ++win.starty; break;        
        }

        // Move the plane
        ncplane_move_yx(win.plane, win.starty, win.startx);

        create_box(&win, true);
        notcurses_render(nc);
    }

    notcurses_stop(nc);
}

int main(void) {
    static const char url[] =
        "https://sscweb.gsfc.nasa.gov/WS/sscr/2/observatories";

    String_View api_endpoint = {
        .data = url,
        .count = sizeof(url) - 1
    };

    String_View api_output = get_api_output(api_endpoint);

    if (!api_output.data) {
        fprintf(stderr, "Could not get API response\n");
        return 1;
    }

    fwrite(api_output.data, 1, api_output.count, stdout);
    putchar('\n');

    free((void *)api_output.data);  // get_api_output allocates this buffer
    return 0;
}
