/* Runs a suite without a C library: i386 Linux system calls only, so that no 32-bit library has to be installed. */
#include "check.h"
#include "stdio.h"

FILE *stderr;
int shim_messages;
static int checks, failures;
static const char *current = "";

static int syscall3(int n, int a, const void *b, int c)
{
    int r;

    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}

static void say(const char *s)
{
    int n = 0;

    while (s[n])
        n++;
    syscall3(4, 1, s, n);
}

static void say_number(int v)
{
    char t[12];
    int i = 11;
    unsigned int u = v < 0 ? 0u - (unsigned int)v : (unsigned int)v;

    t[i] = 0;
    do
        t[--i] = (char)('0' + u % 10);
    while (u /= 10);
    if (v < 0)
        t[--i] = '-';
    say(t + i);
}

void shim_unexpected(const char *name);

int fprintf(FILE *f, const char *format, ...)
{
    (void)f;
    (void)format;
    shim_messages++;
    return 0;
}

/* The game called a function that the test does not know. */
void shim_unexpected(const char *name)
{
    say("FAIL ");
    say(current);
    say(": unexpected call of ");
    say(name);
    say("\n");
    syscall3(1, 1, 0, 0);
}

void test_case(const char *name)
{
    current = name;
}

static void failed(const char *text, const char *file, int line)
{
    failures++;
    say("FAIL ");
    say(current);
    say(": ");
    say(text);
    say(" (");
    say(file);
    say(":");
    say_number(line);
    say(")");
}

void check_true(int ok, const char *text, const char *file, int line)
{
    checks++;
    if (!ok) {
        failed(text, file, line);
        say("\n");
    }
}

void check_equal(int got, int want, const char *text, const char *file, int line)
{
    checks++;
    if (got != want) {
        failed(text, file, line);
        say(": got ");
        say_number(got);
        say(", want ");
        say_number(want);
        say("\n");
    }
}

/* the code under test may copy or clear structures */
void *memset(void *d, int v, __SIZE_TYPE__ n)
{
    unsigned char *p = d;

    while (n--)
        *p++ = (unsigned char)v;
    return d;
}

void *memcpy(void *d, const void *s, __SIZE_TYPE__ n)
{
    unsigned char *p = d;
    const unsigned char *q = s;

    while (n--)
        *p++ = *q++;
    return d;
}

void start(void)
{
    suite();
    say_number(checks);
    say(" checks, ");
    say_number(failures);
    say(" failed\n");
    syscall3(1, failures || !checks, 0, 0);
}

__asm__(".globl _start\n_start:\n xor %ebp, %ebp\n and $-16, %esp\n call start\n");
