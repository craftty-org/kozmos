#include <stdlib.h>
#define JSON_IMPLEMENTATION
#include "../thirdparty/json.h"

#include <curl/curl.h>
#include <stdio.h>
#include "api.h"
#include "http.h"

static size_t write_response(char *incoming, size_t size, size_t nmemb, void *user_data) {
    Buffer *buffer = user_data;
    size_t bytes = size * nmemb;

    char *new_data = realloc(buffer->data, buffer->count + bytes + 1);
    if (!new_data) return 0;  // Tells libcurl the write failed.

    buffer->data = new_data;
    for (size_t i = 0; i < bytes; ++i)
        buffer->data[buffer->count + i] = incoming[i];

    buffer->count += bytes;
    buffer->data[buffer->count] = '\0';  // Convenient, though the view uses count.
    return bytes;
}

String_View get_api_output(String_View api_endpoint) {
    CURL *curl = curl_easy_init();
    if (!curl) return (String_View){ .data = NULL, .count = 0 };

    // CURLOPT_URL expects a NUL-terminated string; String_View may not be.
    char *url = malloc(api_endpoint.count + 1);
    if (!url) {
        curl_easy_cleanup(curl);
        return (String_View){ .data = NULL, .count = 0 };
    }
    memcpy(url, api_endpoint.data, api_endpoint.count);
    url[api_endpoint.count] = '\0';

    Buffer response = {0};
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Accept: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_response);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode result = curl_easy_perform(curl);

    free(url);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK) {
        fprintf(stderr, "Request failed: %s\n", curl_easy_strerror(result));
        free(response.data);
        return (String_View){ .data = NULL, .count = 0 };
    }

    return (String_View){ .data = response.data, .count = response.count };
}
