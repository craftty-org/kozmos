#ifndef OBSERVATORIES_H
#define OBSERVATORIES_H

#include "../thirdparty/table.h"

typedef struct {
    table_t *table;
    int scroll;              /* First visible data row (0-based, after header) */
    int visible_rows;        /* how many data rows fit on the plane */
} TableView;

table_t *build_observatories_table(const char *json);
void draw_table(struct ncplane *plane, const TableView *tv);
void run_ui(struct notcurses *nc);

#endif /* ifndef OBSERVATORIES_H */
