#ifndef HTTP_H
#define HTTP_H

#include "api.h"


typedef struct {
    char *data;
    size_t count;
} Buffer;


String_View get_api_output(String_View api_endpoint);

#endif 
