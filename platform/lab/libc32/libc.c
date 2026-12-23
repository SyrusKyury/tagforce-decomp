/* What Lua (platform/pc/card_script.c) needs of a C library, for a program without one: i386 and wasm32, and only as good as scripts of cards need. */
typedef unsigned long size;
typedef unsigned long long u64;
typedef long long i64;
typedef __builtin_va_list va_list;

size strlen(const char *s) { size n = 0; while (s[n]) n++; return n; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return 0; } }
int strncmp(const char *a, const char *b, size n) { for (; n; n--, a++, b++) if (*a != *b || !*a) return (unsigned char)*a - (unsigned char)*b; return 0; }
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)) ; return r; }
size strspn(const char *s, const char *set) { size n = 0; while (s[n] && strchr(set, s[n])) n++; return n; }
char *strpbrk(const char *s, const char *set) { for (; *s; s++) if (strchr(set, *s)) return (char *)s; return 0; }
void *memchr(const void *p, int c, size n) { const unsigned char *s = p; for (; n; n--, s++) if (*s == (unsigned char)c) return (void *)s; return 0; }
char *strerror(int e) { return "error"; }
int *__errno_location(void) { static int e; return &e; }
void *stderr, *stdin;
long time(long *t) { return 1; }
long clock(void) { return 1; }

static unsigned short kinds[384];
static int lower[384], upper[384];
static void ctype(void)
{
    int c;

    for (c = 0; c < 128; c++) {
        int up = c >= 'A' && c <= 'Z', low = c >= 'a' && c <= 'z', digit = c >= '0' && c <= '9', space = c == ' ' || (c >= 9 && c <= 13), print = c >= 32 && c < 127;
        kinds[128 + c] = up << 8 | low << 9 | (up || low) << 10 | digit << 11 | (digit || (c | 32) >= 'a' && (c | 32) <= 'f') << 12 | space << 13 | print << 14 |
                         (print && c != ' ') << 15 | (c == ' ' || c == 9) | (c < 32 || c == 127) << 1 | (print && c != ' ' && !up && !low && !digit) << 2 | (up || low || digit) << 3;
        lower[128 + c] = up ? c + 32 : c;
        upper[128 + c] = low ? c - 32 : c;
    }
}
const unsigned short **__ctype_b_loc(void) { static const unsigned short *p = kinds + 128; if (!kinds[128 + 'A']) ctype(); return &p; }
const int **__ctype_tolower_loc(void) { static const int *p = lower + 128; __ctype_b_loc(); return &p; }
const int **__ctype_toupper_loc(void) { static const int *p = upper + 128; __ctype_b_loc(); return &p; }

/* 64-bit division: the compiler calls these */
u64 __udivmoddi4(u64 a, u64 b, u64 *rest)
{
    u64 q = 0, r = 0;
    int i;

    for (i = 63; i >= 0; i--) {
        r = r << 1 | (a >> i & 1);
        if (r >= b) { r -= b; q |= 1ull << i; }
    }
    if (rest) *rest = r;
    return q;
}
u64 __udivdi3(u64 a, u64 b) { return __udivmoddi4(a, b, 0); }
u64 __umoddi3(u64 a, u64 b) { u64 r; __udivmoddi4(a, b, &r); return r; }
i64 __divdi3(i64 a, i64 b) { u64 q = __udivdi3(a < 0 ? -a : a, b < 0 ? -b : b); return (a < 0) != (b < 0) ? -(i64)q : (i64)q; }
i64 __moddi3(i64 a, i64 b) { u64 r = __umoddi3(a < 0 ? -a : a, b < 0 ? -b : b); return a < 0 ? -(i64)r : (i64)r; }

double floor(double x) { i64 n = (i64)x; return (double)n > x ? (double)n - 1 : (double)n; }
double ceil(double x) { return -floor(-x); }
double fmod(double x, double y) { return x - (double)(i64)(x / y) * y; }
double pow(double x, double y) { double r = 1; int n = y < 0 ? -y : y; while (n--) r *= x; return y < 0 ? 1 / r : r; }
double frexp(double x, int *e) { *e = 0; if (x == 0) return 0; while (x >= 1 || x <= -1) { x /= 2; ++*e; } while (x < .5 && x > -.5) { x *= 2; --*e; } return x; }
#define NONE(name) double name(double x) { return 0; }
NONE(sin) NONE(cos) NONE(tan) NONE(asin) NONE(acos) NONE(exp) NONE(log) NONE(log2) NONE(log10) NONE(sqrt)
double atan2(double x, double y) { return 0; }
#ifdef __wasm__                              /* gcc has these of its own */
int abs(int n) { return n < 0 ? -n : n; }
double fabs(double x) { return x < 0 ? -x : x; }
double ldexp(double x, int e) { for (; e > 0; e--) x *= 2; for (; e < 0; e++) x /= 2; return x; }
#define WIDEST double                        /* long double is software there; lua_wasm.h asks for this one */
#define strtold lab_strtod
#else
#define WIDEST long double
#endif

WIDEST strtold(const char *s, char **end)
{
    WIDEST v = 0, part = 1;
    const char *from = s;
    int minus, digits = 0;

    while (*s == ' ') s++;
    minus = *s == '-';
    if (*s == '-' || *s == '+') s++;
    for (; *s >= '0' && *s <= '9'; s++, digits++) v = v * 10 + (*s - '0');
    if (*s == '.') for (s++; *s >= '0' && *s <= '9'; s++, digits++) v += (part /= 10) * (*s - '0');
    if (end) *end = (char *)(digits ? s : from);
    return minus ? -v : v;
}

int vsnprintf(char *out, size room, const char *f, va_list ap)
{
    size n = 0;
#define PUT(c) do { char c_ = (c); if (n + 1 < room) out[n] = c_; n++; } while (0)
    for (; *f; f++) {
        char b[24];
        const char *s;
        int i = 24, wide = 0, minus = 0, most = -1;
        u64 v;

        if (*f != '%') { PUT(*f); continue; }
        f++;
        while (*f && strchr("0123456789.-+ #lz", *f)) {
            if (*f == '.') { most = 0; while (f[1] >= '0' && f[1] <= '9') most = most * 10 + *++f - '0'; }
            wide += *f == 'l';
            f++;
        }
        switch (*f) {
        case 'c': PUT(__builtin_va_arg(ap, int)); break;
        case 's': for (s = __builtin_va_arg(ap, const char *); *s && most--; s++) PUT(*s); break;
        case 'd': case 'i': case 'g': case 'f': {
            i64 d = *f == 'g' || *f == 'f' ? (i64)__builtin_va_arg(ap, double) : wide > 1 ? __builtin_va_arg(ap, i64) : __builtin_va_arg(ap, int);

            minus = d < 0;
            v = minus ? -(u64)d : (u64)d;
            b[--i] = 0;
            do b[--i] = '0' + (int)__umoddi3(v, 10); while ((v = __udivdi3(v, 10)));
            if (minus) b[--i] = '-';
            while (b[i]) PUT(b[i++]);
            break;
        }
        default: PUT(*f);
        }
    }
    if (room) out[n < room ? n : room - 1] = 0;
    return (int)n;
}

#ifdef __i386__
/* ebx, esi, edi, ebp, esp and where to go on */
__asm__(".text\n.globl _setjmp\n_setjmp:\n mov 4(%esp), %eax\n mov %ebx, (%eax)\n mov %esi, 4(%eax)\n mov %edi, 8(%eax)\n mov %ebp, 12(%eax)\n"
        " lea 4(%esp), %ecx\n mov %ecx, 16(%eax)\n mov (%esp), %ecx\n mov %ecx, 20(%eax)\n xor %eax, %eax\n ret\n"
        ".globl longjmp\nlongjmp:\n mov 4(%esp), %edx\n mov 8(%esp), %eax\n mov (%edx), %ebx\n mov 4(%edx), %esi\n mov 8(%edx), %edi\n mov 12(%edx), %ebp\n"
        " mov 16(%edx), %esp\n jmp *20(%edx)\n");
#endif
