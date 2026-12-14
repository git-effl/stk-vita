#ifndef VITA_ERR_H
#define VITA_ERR_H

#include <stdio.h>
#include <stdarg.h>

static inline void warnx(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
}

#endif
