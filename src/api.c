#include "api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *stored_api_key = NULL;
void set_api_key(const char *key) {

  free(stored_api_key);
  stored_api_key = NULL;

  if (key == NULL)
    return;
  size_t n = strlen(key);

  stored_api_key = malloc(n + 1);
  if (stored_api_key == NULL) {

    fprintf(stderr, "Failed to allocate API key");
    return;
  }
  memcpy(stored_api_key, key, n + 1);
}

String_View get_api_key(void) {

  if (stored_api_key != NULL && stored_api_key[0] != '\0') {

    return (String_View){.data = stored_api_key,
                         .count = strlen(stored_api_key)};
  }

  const char *key = getenv("NASA_API_KEY");

  if (key == NULL || key[0] == '\0') {

    return (String_View){.data = key, .count = strlen(key)};
  }

  return (String_View){.data = key, .count = strlen(key)};
}
