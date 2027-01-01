#pragma once
#include <stdarg.h>
#include <stddef.h>
typedef struct FILE FILE;
int snprintf(char *, size_t, const char *, ...); int sscanf(const char *, const char *, ...); int printf(const char *, ...);
