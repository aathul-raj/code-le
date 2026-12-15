#ifndef X_MACROS_H
#define X_MACROS_H

#include <stddef.h>

/* ---- part 1: one table, many uses ---- */

#define HTTP_STATUS_TABLE(X)                                            \
    X(CONTINUE,                   100, "Continue")                      \
    X(SWITCHING_PROTOCOLS,        101, "Switching Protocols")           \
    X(OK,                         200, "OK")                            \
    X(CREATED,                    201, "Created")                       \
    X(ACCEPTED,                   202, "Accepted")                      \
    X(NO_CONTENT,                 204, "No Content")                    \
    X(PARTIAL_CONTENT,            206, "Partial Content")               \
    X(MOVED_PERMANENTLY,          301, "Moved Permanently")             \
    X(FOUND,                      302, "Found")                         \
    X(SEE_OTHER,                  303, "See Other")                     \
    X(NOT_MODIFIED,               304, "Not Modified")                  \
    X(TEMPORARY_REDIRECT,         307, "Temporary Redirect")            \
    X(PERMANENT_REDIRECT,         308, "Permanent Redirect")            \
    X(BAD_REQUEST,                400, "Bad Request")                   \
    X(UNAUTHORIZED,               401, "Unauthorized")                  \
    X(FORBIDDEN,                  403, "Forbidden")                     \
    X(NOT_FOUND,                  404, "Not Found")                     \
    X(METHOD_NOT_ALLOWED,         405, "Method Not Allowed")            \
    X(NOT_ACCEPTABLE,             406, "Not Acceptable")                \
    X(REQUEST_TIMEOUT,            408, "Request Timeout")               \
    X(CONFLICT,                   409, "Conflict")                      \
    X(GONE,                       410, "Gone")                          \
    X(LENGTH_REQUIRED,            411, "Length Required")               \
    X(CONTENT_TOO_LARGE,          413, "Content Too Large")             \
    X(URI_TOO_LONG,               414, "URI Too Long")                  \
    X(UNSUPPORTED_MEDIA_TYPE,     415, "Unsupported Media Type")        \
    X(RANGE_NOT_SATISFIABLE,      416, "Range Not Satisfiable")         \
    X(IM_A_TEAPOT,                418, "I'm a teapot")                  \
    X(UNPROCESSABLE_CONTENT,      422, "Unprocessable Content")         \
    X(TOO_MANY_REQUESTS,          429, "Too Many Requests")             \
    X(INTERNAL_SERVER_ERROR,      500, "Internal Server Error")         \
    X(NOT_IMPLEMENTED,            501, "Not Implemented")               \
    X(BAD_GATEWAY,                502, "Bad Gateway")                   \
    X(SERVICE_UNAVAILABLE,        503, "Service Unavailable")           \
    X(GATEWAY_TIMEOUT,            504, "Gateway Timeout")               \
    X(VERSION_NOT_SUPPORTED,      505, "HTTP Version Not Supported")

/* An enum generated from the table: HTTP_CONTINUE = 100, HTTP_OK = 200, ... */
enum http_status {
#define X(name, code, reason) HTTP_##name = code,
    HTTP_STATUS_TABLE(X)
#undef X
};

const char *status_name(int code);
const char *status_reason(int code);
int         status_from_name(const char *name);
size_t      status_count(void);

/* ---- part 2: one definition, many types ---- */

#define STACK_CAP 16

#define DECLARE_STACK(NAME, T)                                          \
    struct stack_##NAME {                                               \
        T items[STACK_CAP];                                             \
        size_t len;                                                     \
    };                                                                  \
    void stack_##NAME##_init(struct stack_##NAME *s);                   \
    int  stack_##NAME##_push(struct stack_##NAME *s, T v);              \
    int  stack_##NAME##_pop(struct stack_##NAME *s, T *out);

DECLARE_STACK(int, int)
DECLARE_STACK(dbl, double)
DECLARE_STACK(str, const char *)

#endif
