/* The few C library functions the tested sources call, for a module without a C library. */
typedef unsigned long size;
extern unsigned char __heap_base[];
static size used;
void *__libc_malloc(size n) { unsigned char *p = __heap_base + used; used += (n + 31) & ~15ul; return p; }
void __libc_free(void *p) { (void)p; }
void reset_heap(void) { used = 0; }
void *memcpy(void *d, const void *s, size n) { size i; for (i = 0; i < n; i++) ((char *)d)[i] = ((const char *)s)[i]; return d; }
void *memset(void *d, int c, size n) { size i; for (i = 0; i < n; i++) ((char *)d)[i] = (char)c; return d; }
int strcmp(const char *a, const char *b)
{
    while (*a != 0 && *a == *b)
        a++, b++;
    return (unsigned char)*a - (unsigned char)*b;
}

int memcmp(const void *a, const void *b, size n)
{
    const unsigned char *x = a, *y = b;
    for (; n; n--, x++, y++)
        if (*x != *y) return *x - *y;
    return 0;
}
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)) {} return r; }
char *strcat(char *d, const char *s) { char *r = d; while (*d) d++; strcpy(d, s); return r; }
int fprintf(void *f, const char *s, ...) { (void)f; (void)s; return 0; }

/* Data that lives in the original executable. */
int card_db[15], card_db_ready;
void *card_db_pack;
unsigned char card_db_buffer[16], pack_recipes[16];
unsigned short card_limit_table[0xA6];
