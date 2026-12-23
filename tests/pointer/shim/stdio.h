/* The little of <stdio.h> the port files under test use; the messages are counted by shim.c. */
#ifndef SHIM_STDIO_H
#define SHIM_STDIO_H
typedef struct ShimFile FILE;
extern FILE *stderr;
int fprintf(FILE *f, const char *format, ...);
#endif
