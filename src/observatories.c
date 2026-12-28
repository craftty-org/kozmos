#define JSON_IMPLEMENTATION
#include "../thirdparty/json.h"

#include <notcurses/notcurses.h>
#include "../thirdparty/table.h"
#include "api.h"
#include "http.h"
#include "window.h"
#include "observatories.h"


/*
 * Build table from the SSC obervatories JSON
 * Returns NULL on failure
 */

table_t *build_observatories_table(const char *json) {
    size_t err_line = 0;

    struct json_value *root = json_parse_string(json, &err_line);

    if (!root) {
        fprintf(stderr, "JSON parse error near line %zu\n", err_line);
        return NULL;
    }

    /* Structure: [ "type", { "Observatory": [ "ArrayList", [ [type, obj], ... ] ] } ] */
    /* Path to the inner array of descriptions: [1].Observatory[1] */

    const struct json_value *list = json_get(root, "[1].Observatory[1]");
    if (!list || list -> type != JSON_ARRAY) {
        fprintf(stderr, "Unexpected JSON structure\n");
        json_free(root);
        return NULL;
    }

    table_t *t = table_new(4);
    if (!t) {
        json_free(root);
        return NULL;
    }

    table_set_separators(t, "|", "-");
    TABLE_ADD_ROW(t, "Id", "Name", "Resolution", "Time Range");

    size_t n = json_length(list);

    for (size_t i = 0; i < n; i++) {
        /* each entry is [ "type", { ... } ] */
        const struct json_value *entry = json_at(list, i);
        const struct json_value *obj = json_at(entry, 1);
        if (!obj) continue;

        const char *id   = json_get_string(obj, "Id", "");
        const char *name = json_get_string(obj, "Name", "");
        long res         = json_get_int(obj, "Resolution", 0);

        const char *start = json_get_string(obj, "StartTime[1]", "");
        const char *end   = json_get_string(obj, "EndTime[1]", "");

        char res_buf[32];
        snprintf(res_buf, sizeof(res_buf), "%ld s", res);

        char range[128];
        char sdate[11] = {0}, edate[11] = {0};

        if (strlen(start) >= 10) memcpy(sdate, start, 10);
        if (strlen(end) >= 10) memcpy(edate, end, 10);

        snprintf(range, sizeof(range), "%s -> %s", sdate, edate);

        TABLE_ADD_ROW(t, id, name, res_buf, range);
    }

    json_free(root);

    return t;
}


void draw_table(struct ncplane *plane, const TableView *tv) {
    ncplane_erase(plane);

    unsigned rows, cols;
    ncplane_dim_yx(plane, &rows, &cols);

    table_t *view = table_new(tv -> table -> ncols);
    if (!view) return;

    table_set_separators(view, "|", "-");

    TABLE_ADD_ROW(view, 
                  tv -> table -> cells[0],
                  tv -> table -> cells[1],
                  tv -> table -> cells[2],
                  tv -> table -> cells[3],
    );

    int data_rows = (int)tv -> table -> nrows - 1;
    int start = tv -> scroll;
    int end = start + tv -> visible_rows;
    if (end > data_rows) end = data_rows;

    for (int r = start; r < end; r++) {
        size_t base = (size_t)(r + 1) * tv -> table -> ncols;
        TABLE_ADD_ROW(view, 
                      tv -> table -> cells[base + 0],
                      tv -> table -> cells[base + 1],
                      tv -> table -> cells[base + 2],
                      tv -> table -> cells[base + 3],
        );
    }

    char *buf = NULL;

    size_t bufsz = 0;

    FILE *mem = open_memstream(&buf, &bufsz);

    if (mem) {
        table_print_boxed(view, mem);
        fclose(mem);

        unsigned y = 0;

        const char *p = buf;
        while (y < rows && p && *p) {
            const char *nl = strchr(p, '\n');
            size_t len = nl ? (size_t)(nl - p) : strlen(p);
            if (len > cols) len = cols;
            ncplane_putnstr_yx(plane, y, 0, len, p);
            y++;
            p = nl ? nl + 1 : NULL;
        }
        free(buf);
    }
    table_free(view);
}


void run_ui(struct notcurses *nc) {
    struct ncplane *stdn = notcurses_stdplane(nc);

    WIN win = {0};
    init_win_params(nc, &win);

    static const char url[] =
        "https://sscweb.gsfc.nasa.gov/WS/sscr/2/observatories";

    String_View api_endpoint = {
        .data = url,
        .count = sizeof(url) - 1
    };

    String_View api_output = get_api_output(api_endpoint);

    if (!api_output.data) {
        fprintf(stderr, "Could not get API response\n");
        notcurses_stop(nc);
        return;
    }

    table_t *tbl = build_observatories_table(api_output.data);
    free((void *)api_output.data);

    if (!tbl) {
        notcurses_stop(nc);
        return;
    }

    unsigned term_rows, term_cols;
    notcurses_term_dim_yx(nc, &term_rows, &term_cols);

    ncplane_options nopts = {
        .y = 1,
        .x = 0,
        .rows = term_rows - 2,
        .cols = term_cols,
    };

    struct ncplane *table_plane = ncplane_create(stdn, &nopts);

    TableView tv = {
        .table = tbl,
        .scroll = 0,
        .visible_rows = (int)(term_rows - 4),
    };

    if (tv.visible_rows < 1) tv.visible_rows = 1;

    /* status line */
    ncplane_set_fg_rgb8(stdn, 0, 255, 255);
    ncplane_putstr_yx(stdn, 0, 0, "Up/Down scroll   PgUp/PgDn   q/F1 Quit");

    draw_table(table_plane, &tv);
    notcurses_render(nc);

    ncinput ni;
    uint32_t id;
    int max_scroll = (int)tbl -> nrows - 1 - tv.visible_rows;

    if (max_scroll < 0) max_scroll = 0;

    while ((id = notcurses_get_blocking(nc, &ni)) != 'q' && id != NCKEY_F01) {
        bool redraw = false;

        switch (id) {
            case NCKEY_UP:
                if (tv.scroll > 0) { tv.scroll--; redraw = true; }
                break;
            case NCKEY_DOWN:
                if (tv.scroll < max_scroll) { tv.scroll++; redraw = true; }
                break;
            case NCKEY_PGDOWN:
                tv.scroll += tv.visible_rows;
                if (tv.scroll > max_scroll) tv.scroll = max_scroll;
                redraw = true;
                break;
            case NCKEY_PGUP:
                tv.scroll -= tv.visible_rows;
                if (tv.scroll < 0) tv.scroll = 0;
                redraw = true;
                break;
            case NCKEY_HOME:
                tv.scroll = 0;
                redraw = true;
                break;
            case NCKEY_END:
                tv.scroll = max_scroll;
                redraw = true;
                break;
        }

        if (redraw) {
            draw_table(table_plane, &tv);
            notcurses_render(nc);
        }
    }

    table_free(tbl);
    notcurses_stop(nc);
}
