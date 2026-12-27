#ifndef API_H
#define API_H

#include <stddef.h>

typedef struct {
    const char *data;
    size_t count;
} String_View;

String_View get_api_key(void);

#endif /* ifdef MACRO */
