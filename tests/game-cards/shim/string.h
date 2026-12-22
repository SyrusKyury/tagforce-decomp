#ifndef SHIM_STRING_H
#define SHIM_STRING_H
#ifndef _SIZE_T
#define _SIZE_T
typedef unsigned long size_t;
#endif
void *memcpy(void *, const void *, unsigned long);
void *memset(void *, int, unsigned long);
int strcmp(const char *, const char *);
int memcmp(const void *, const void *, unsigned long);
#endif
