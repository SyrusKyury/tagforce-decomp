/* The i386 programs of test_speed.py have no C library. */
static int sys(int n, int a, int b, int c) { int r; __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory"); return r; }
static void say(const char *s) { int n = 0; while (s[n]) n++; sys(4, 1, (int)s, n); }
static void number(int v) { char b[12]; int i = 11; unsigned u = v < 0 ? -v : v; b[i] = 0; do b[--i] = '0' + u % 10; while (u /= 10); if (v < 0) b[--i] = '-'; say(b + i); }
void *memcpy(void *d, const void *s, unsigned int n) { unsigned int i; for (i = 0; i < n; i++) ((char *)d)[i] = ((const char *)s)[i]; return d; }
void *memset(void *d, int c, unsigned int n) { unsigned int i; for (i = 0; i < n; i++) ((char *)d)[i] = c; return d; }
char scratch[1 << 20];                                                   /* what the undefined functions give back: test_speed.py */
__asm__(".globl _start\n_start: mov %esp, %eax\n push %eax\n call start\n");
