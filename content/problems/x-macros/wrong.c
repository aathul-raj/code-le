/* A hand-copied table that has already drifted: 418 is missing. */
#include <string.h>
#include "problem.h"

static const struct { const char *name; int code; const char *reason; } T[] = {
    {"CONTINUE", 100, "Continue"}, {"SWITCHING_PROTOCOLS", 101, "Switching Protocols"},
    {"OK", 200, "OK"}, {"CREATED", 201, "Created"}, {"ACCEPTED", 202, "Accepted"},
    {"NO_CONTENT", 204, "No Content"}, {"PARTIAL_CONTENT", 206, "Partial Content"},
    {"MOVED_PERMANENTLY", 301, "Moved Permanently"}, {"FOUND", 302, "Found"},
    {"SEE_OTHER", 303, "See Other"}, {"NOT_MODIFIED", 304, "Not Modified"},
    {"TEMPORARY_REDIRECT", 307, "Temporary Redirect"}, {"PERMANENT_REDIRECT", 308, "Permanent Redirect"},
    {"BAD_REQUEST", 400, "Bad Request"}, {"UNAUTHORIZED", 401, "Unauthorized"},
    {"FORBIDDEN", 403, "Forbidden"}, {"NOT_FOUND", 404, "Not Found"},
    {"METHOD_NOT_ALLOWED", 405, "Method Not Allowed"}, {"NOT_ACCEPTABLE", 406, "Not Acceptable"},
    {"REQUEST_TIMEOUT", 408, "Request Timeout"}, {"CONFLICT", 409, "Conflict"}, {"GONE", 410, "Gone"},
    {"LENGTH_REQUIRED", 411, "Length Required"}, {"CONTENT_TOO_LARGE", 413, "Content Too Large"},
    {"URI_TOO_LONG", 414, "URI Too Long"}, {"UNSUPPORTED_MEDIA_TYPE", 415, "Unsupported Media Type"},
    {"RANGE_NOT_SATISFIABLE", 416, "Range Not Satisfiable"},
    {"UNPROCESSABLE_CONTENT", 422, "Unprocessable Content"}, {"TOO_MANY_REQUESTS", 429, "Too Many Requests"},
    {"INTERNAL_SERVER_ERROR", 500, "Internal Server Error"}, {"NOT_IMPLEMENTED", 501, "Not Implemented"},
    {"BAD_GATEWAY", 502, "Bad Gateway"}, {"SERVICE_UNAVAILABLE", 503, "Service Unavailable"},
    {"GATEWAY_TIMEOUT", 504, "Gateway Timeout"}, {"VERSION_NOT_SUPPORTED", 505, "HTTP Version Not Supported"},
};
#define N (sizeof T / sizeof T[0])

const char *status_name(int code)
{
    for (size_t i = 0; i < N; i++) if (T[i].code == code) return T[i].name;
    return NULL;
}

const char *status_reason(int code)
{
    for (size_t i = 0; i < N; i++) if (T[i].code == code) return T[i].reason;
    return "Unknown";
}

int status_from_name(const char *name)
{
    for (size_t i = 0; i < N; i++) if (strcmp(T[i].name, name) == 0) return T[i].code;
    return -1;
}

size_t status_count(void) { return N; }

#define DEFINE_STACK(NAME, T)                                           \
    void stack_##NAME##_init(struct stack_##NAME *s) { s->len = 0; }    \
    int stack_##NAME##_push(struct stack_##NAME *s, T v)                \
    {                                                                   \
        if (s->len == STACK_CAP) return -1;                             \
        s->items[s->len++] = v;                                         \
        return 0;                                                       \
    }                                                                   \
    int stack_##NAME##_pop(struct stack_##NAME *s, T *out)              \
    {                                                                   \
        if (s->len == 0) return -1;                                     \
        *out = s->items[--s->len];                                      \
        return 0;                                                       \
    }

DEFINE_STACK(int, int)
DEFINE_STACK(dbl, double)
DEFINE_STACK(str, const char *)
