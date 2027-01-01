#pragma once
#include <stddef.h>
void abort(void) __attribute__((noreturn)); int abs(int); void *malloc(size_t); void free(void *); void *realloc(void *, size_t); void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
