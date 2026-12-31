/* The i386 programs of build.py have no C library: the calls to Linux, and platform/lab/host.h for the rest. */
#include "host.h"

static int sys(int n, int a, int b, int c)
{
    int r;

    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}
int open(const char *path, int flags, ...) { return sys(5, (int)path, flags, 0); }
int read(int fd, void *p, unsigned long n) { return sys(3, fd, (int)p, n); }
long lseek(int fd, long to, int from) { return sys(19, fd, to, from); }
int close(int fd) { return sys(6, fd, 0, 0); }
static void say(const char *s) { int n = 0; while (s[n]) n++; sys(4, 1, (int)s, n); }
static void number(int v) { char b[12]; int i = 11; unsigned u = v < 0 ? -v : v; b[i] = 0; do b[--i] = '0' + u % 10; while (u /= 10); if (v < 0) b[--i] = '-'; say(b + i); }
static void stop(void) { sys(1, 1, 0, 0); }
void unexpected(const char *name) { say("FAIL the engine called "); say(name); say("\n"); stop(); }
static char *cards_path;
char *getenv(const char *name) { (void)name; return cards_path; }
