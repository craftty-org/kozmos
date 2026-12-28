/*
 * json.h - minimal single-header JSON parser
 *
 * Usage:
 *   In exactly ONE .c file, do:
 *       #define JSON_IMPLEMENTATION
 *       #include "json.h"
 *   In every other file, just:
 *       #include "json.h"
 *
 * Nesting depth is limited only by available memory: parsing, lookup and
 * freeing are all iterative, so deep input can't overflow the stack.
 *
 * Paths: "key", "a.b.c", "list[0]", "a.list[2][0].name", "[1].id"
 * An empty path "" means the node you passed in.
 */

#ifndef JSON_H
#define JSON_H

#include <stddef.h>
#include <stdbool.h>

#define JSON_H_VERSION "0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

enum json_type { JSON_NULL, JSON_BOOL, JSON_NUMBER, JSON_STRING, JSON_ARRAY, JSON_OBJECT };

struct json_value {
    enum json_type type;
    char *key;                 /* member name if inside an object, else NULL */
    char *text;                /* decoded string, or the number/bool as written */
    struct json_value *child;  /* first element/member of an array/object */
    struct json_value *next;   /* next sibling */
    struct json_value *last;   /* last child (used while building) */
    struct json_value *parent;
};

/* Both return NULL on failure. error_line may be NULL; otherwise it receives
 * the 1-based line of a syntax error, or 0 if the failure was not a syntax
 * error (file couldn't be read) or there was no failure. */
struct json_value *json_parse_file(const char *path, size_t *error_line);
struct json_value *json_parse_string(const char *src, size_t *error_line);
void json_free(struct json_value *root); /* pass only the root */

/* Navigation. All return NULL if not found. */
const struct json_value *json_get(const struct json_value *node, const char *path);
const struct json_value *json_member(const struct json_value *object, const char *key);
const struct json_value *json_at(const struct json_value *array, size_t index);
size_t json_length(const struct json_value *node);

/* Typed getters: return default_value if missing or of a different type. */
const char *json_get_string(const struct json_value *node, const char *path, const char *default_value);
long json_get_int(const struct json_value *node, const char *path, long default_value);
double json_get_double(const struct json_value *node, const char *path, double default_value);
bool json_get_bool(const struct json_value *node, const char *path, bool default_value);

#ifdef __cplusplus
}
#endif

#endif // !JSON_H

/* ------------------------------------------------------------------------ */
/* Implementation                                                           */
/* ------------------------------------------------------------------------ */

#ifdef JSON_IMPLEMENTATION

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <math.h>

static void json__skip_ws(const char **p)
{
    while (**p == ' ' || **p == '\t' || **p == '\n' || **p == '\r')
        (*p)++;
}

static int json__hex4(const char *s, unsigned long *out)
{
    unsigned long v = 0;
    for (int i = 0; i < 4; i++) {
        char c = s[i];
        v <<= 4;
        if (c >= '0' && c <= '9')
            v |= (unsigned long)(c - '0');
        else if (c >= 'a' && c <= 'f')
            v |= (unsigned long)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F')
            v |= (unsigned long)(c - 'A' + 10);
        else
            return -1; /* also catches an early '\0' */
    }
    *out = v;
    return 0;
}

static char *json__utf8(char *d, unsigned long cp)
{
    if (cp < 0x80) {
        *d++ = (char)cp;
    } else if (cp < 0x800) {
        *d++ = (char)(0xC0 | (cp >> 6));
        *d++ = (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        *d++ = (char)(0xE0 | (cp >> 12));
        *d++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *d++ = (char)(0x80 | (cp & 0x3F));
    } else {
        *d++ = (char)(0xF0 | (cp >> 18));
        *d++ = (char)(0x80 | ((cp >> 12) & 0x3F));
        *d++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *d++ = (char)(0x80 | (cp & 0x3F));
    }
    return d;
}

/* *p must point at the opening quote. Returns a malloc'd decoded string. */
static char *json__string(const char **p)
{
    const char *s = *p + 1;
    const char *end = s;
    while (*end && *end != '"') {
        if (*end == '\\' && end[1])
            end++;
        end++;
    }
    if (*end != '"')
        return NULL;

    /* decoding never makes a string longer than its source */
    char *out = (char *)malloc((size_t)(end - s) + 1);
    if (!out)
        return NULL;
    char *d = out;

    while (s < end) {
        unsigned char c = (unsigned char)*s++;
        if (c < 0x20)
            goto fail; /* raw control characters are not allowed */
        if (c != '\\') {
            *d++ = (char)c;
            continue;
        }
        switch (*s++) {
        case '"':  *d++ = '"';  break;
        case '\\': *d++ = '\\'; break;
        case '/':  *d++ = '/';  break;
        case 'b':  *d++ = '\b'; break;
        case 'f':  *d++ = '\f'; break;
        case 'n':  *d++ = '\n'; break;
        case 'r':  *d++ = '\r'; break;
        case 't':  *d++ = '\t'; break;
        case 'u': {
            unsigned long cp, lo;
            if (json__hex4(s, &cp) != 0)
                goto fail;
            s += 4;
            if (cp >= 0xD800 && cp <= 0xDBFF) { /* surrogate pair */
                if (s[0] != '\\' || s[1] != 'u' || json__hex4(s + 2, &lo) != 0 || lo < 0xDC00 || lo > 0xDFFF)
                    goto fail;
                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                s += 6;
            } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                goto fail;
            }
            if (cp == 0)
                goto fail; /* can't be represented in a C string */
            d = json__utf8(d, cp);
            break;
        }
        default:
            goto fail;
        }
    }
    *d = '\0';
    *p = end + 1;
    return out;
fail:
    free(out);
    return NULL;
}

static bool json__digit(char c) { return c >= '0' && c <= '9'; }

/* length of a valid JSON number at s, or 0 */
static size_t json__number_len(const char *s)
{
    const char *p = s;
    if (*p == '-')
        p++;
    if (*p == '0') {
        p++;
    } else if (json__digit(*p)) {
        while (json__digit(*p))
            p++;
    } else {
        return 0;
    }
    if (*p == '.') {
        p++;
        if (!json__digit(*p))
            return 0;
        while (json__digit(*p))
            p++;
    }
    if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-')
            p++;
        if (!json__digit(*p))
            return 0;
        while (json__digit(*p))
            p++;
    }
    return (size_t)(p - s);
}

static char *json__copy(const char *s, size_t n)
{
    char *out = (char *)malloc(n + 1);
    if (!out)
        return NULL;
    memcpy(out, s, n);
    out[n] = '\0';
    return out;
}

/* parses a null/bool/number/string into v, or just opens an array/object */
static int json__value(const char **p, struct json_value *v)
{
    const char *s = *p;
    size_t n;

    if (*s == '{' || *s == '[') {
        v->type = *s == '{' ? JSON_OBJECT : JSON_ARRAY;
        *p = s + 1;
        return 0;
    }
    if (*s == '"') {
        v->type = JSON_STRING;
        v->text = json__string(p);
        return v->text ? 0 : -1;
    }
    if (strncmp(s, "null", 4) == 0) {
        v->type = JSON_NULL;
        n = 4;
    } else if (strncmp(s, "true", 4) == 0) {
        v->type = JSON_BOOL;
        n = 4;
    } else if (strncmp(s, "false", 5) == 0) {
        v->type = JSON_BOOL;
        n = 5;
    } else {
        v->type = JSON_NUMBER;
        n = json__number_len(s);
        if (n == 0)
            return -1;
    }
    v->text = json__copy(s, n);
    *p = s + n;
    return v->text ? 0 : -1;
}

struct json_value *json_parse_string(const char *src, size_t *error_line)
{
    if (error_line)
        *error_line = 0;
    if (!src)
        return NULL;

    const char *p = src;
    struct json_value *root = NULL;
    struct json_value *open = NULL; /* innermost unclosed array/object */

    if (strncmp(p, "\xEF\xBB\xBF", 3) == 0)
        p += 3; /* UTF-8 BOM */

    for (;;) {
        /* 1. read one value (preceded by "key": if inside an object) */
        struct json_value *v = (struct json_value *)calloc(1, sizeof(*v));
        if (!v)
            goto fail;

        /* link it in immediately so json_free(root) cleans up on any error */
        v->parent = open;
        if (!open)
            root = v;
        else if (open->last)
            open->last = open->last->next = v;
        else
            open->child = open->last = v;

        json__skip_ws(&p);
        if (open && open->type == JSON_OBJECT) {
            if (*p != '"' || !(v->key = json__string(&p)))
                goto fail;
            json__skip_ws(&p);
            if (*p != ':')
                goto fail;
            p++;
            json__skip_ws(&p);
        }
        if (json__value(&p, v) != 0)
            goto fail;

        /* 2. descend into a non-empty array/object */
        if (v->type == JSON_ARRAY || v->type == JSON_OBJECT) {
            json__skip_ws(&p);
            if (*p != (v->type == JSON_OBJECT ? '}' : ']')) {
                open = v;
                continue;
            }
            p++; /* empty */
        }

        /* 3. close as many containers as end here, then expect ',' */
        for (;;) {
            json__skip_ws(&p);
            if (!open) {
                if (*p != '\0')
                    goto fail; /* trailing garbage */
                return root;
            }
            if (*p == ',') {
                p++;
                break;
            }
            if (*p != (open->type == JSON_OBJECT ? '}' : ']'))
                goto fail;
            p++;
            open = open->parent;
        }
    }

fail:
    if (error_line) {
        *error_line = 1;
        for (const char *s = src; s < p; s++)
            if (*s == '\n')
                (*error_line)++;
    }
    json_free(root);
    return NULL;
}

struct json_value *json_parse_file(const char *path, size_t *error_line)
{
    if (error_line)
        *error_line = 0;

    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;

    /* read in chunks: works for pipes too, unlike fseek/ftell */
    char *buf = NULL;
    size_t len = 0, cap = 0;
    for (;;) {
        if (len + 1 >= cap) {
            size_t new_cap = cap ? cap * 2 : 4096;
            char *nb = (char *)realloc(buf, new_cap);
            if (!nb)
                goto fail;
            buf = nb;
            cap = new_cap;
        }
        size_t n = fread(buf + len, 1, cap - len - 1, f);
        len += n;
        if (n == 0)
            break;
    }
    if (ferror(f))
        goto fail;
    fclose(f);
    buf[len] = '\0';

    /* an embedded NUL would silently cut the document short */
    const char *nul = (const char *)memchr(buf, '\0', len);
    if (nul) {
        if (error_line) {
            *error_line = 1;
            for (const char *s = buf; s < nul; s++)
                if (*s == '\n')
                    (*error_line)++;
        }
        free(buf);
        return NULL;
    }

    struct json_value *root = json_parse_string(buf, error_line);
    free(buf);
    return root;

fail:
    free(buf);
    fclose(f);
    return NULL;
}

void json_free(struct json_value *root)
{
    struct json_value *v = root;
    while (v) {
        if (v->child) { /* detach children and free them first */
            struct json_value *c = v->child;
            v->child = NULL;
            v = c;
            continue;
        }
        struct json_value *up = v == root ? NULL : (v->next ? v->next : v->parent);
        free(v->key);
        free(v->text);
        free(v);
        v = up;
    }
}

/* key given as pointer + length so paths needn't be copied. Last duplicate wins. */
static const struct json_value *json__member_n(const struct json_value *o, const char *key, size_t n)
{
    const struct json_value *found = NULL;
    if (!o || o->type != JSON_OBJECT)
        return NULL;
    for (const struct json_value *c = o->child; c; c = c->next)
        if (strncmp(c->key, key, n) == 0 && c->key[n] == '\0')
            found = c;
    return found;
}

const struct json_value *json_member(const struct json_value *object, const char *key)
{
    return json__member_n(object, key, strlen(key));
}

const struct json_value *json_at(const struct json_value *array, size_t index)
{
    if (!array || array->type != JSON_ARRAY)
        return NULL;
    const struct json_value *c = array->child;
    while (c && index--)
        c = c->next;
    return c;
}

size_t json_length(const struct json_value *node)
{
    size_t n = 0;
    if (node)
        for (const struct json_value *c = node->child; c; c = c->next)
            n++;
    return n;
}

const struct json_value *json_get(const struct json_value *node, const char *path)
{
    const char *p = path;
    while (node && *p) {
        if (*p == '[') {
            p++;
            if (!json__digit(*p))
                return NULL;
            size_t index = 0;
            while (json__digit(*p)) {
                if (index > ((size_t)-1 - 9) / 10)
                    return NULL;
                index = index * 10 + (size_t)(*p++ - '0');
            }
            if (*p++ != ']')
                return NULL;
            node = json_at(node, index);
        } else {
            size_t n = strcspn(p, ".[");
            node = json__member_n(node, p, n);
            p += n;
        }
        if (*p == '.') {
            p++;
            if (*p == '\0' || *p == '.' || *p == '[')
                return NULL;
        } else if (*p && *p != '[') {
            return NULL;
        }
    }
    return node;
}

const char *json_get_string(const struct json_value *node, const char *path, const char *def)
{
    const struct json_value *v = json_get(node, path);
    return v && v->type == JSON_STRING ? v->text : def;
}

long json_get_int(const struct json_value *node, const char *path, long def)
{
    const struct json_value *v = json_get(node, path);
    if (!v || v->type != JSON_NUMBER)
        return def;
    errno = 0;
    char *end = NULL;
    long result = strtol(v->text, &end, 10);
    if (*end != '\0' || errno == ERANGE)
        return def; /* fraction, exponent, or out of range */
    return result;
}

double json_get_double(const struct json_value *node, const char *path, double def)
{
    const struct json_value *v = json_get(node, path);
    if (!v || v->type != JSON_NUMBER)
        return def;
    double result = strtod(v->text, NULL);
    return isfinite(result) ? result : def;
}

bool json_get_bool(const struct json_value *node, const char *path, bool def)
{
    const struct json_value *v = json_get(node, path);
    return v && v->type == JSON_BOOL ? v->text[0] == 't' : def;
}

#endif // JSON_IMPLEMENTATION
