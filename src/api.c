#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "api.h"

String_View get_api_key(void) {
    const char *key = getenv("NASA_API_KEY");
    if (key == NULL) {
        fprintf(stderr, "No API key available\n");
        return (String_View){ .data = NULL, .count = 0 };
    }

    return (String_View){ .data = key, .count = strlen(key) };
}
