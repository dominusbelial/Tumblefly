// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_HTTP_H
#define TUMBLEFLY_HTTP_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { HTTP_HEADER=8192 };
typedef struct {
    char *method, *target, *host, *origin, *cookie, *range, *replace, *expect;
    int64_t length;
    bool head;
} Request;

// Parse one complete, mutable CRLF header. Pointers borrow the buffer.
bool http_parse(Request *r, char *buf, size_t n);
bool http_path(char *path);
bool http_range(const char *range, int64_t size, int64_t *first, int64_t *last);
#endif
