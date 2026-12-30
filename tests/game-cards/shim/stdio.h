typedef struct FILE FILE;
#define stderr ((FILE *)2)
int fprintf(FILE *, const char *, ...);
int printf(const char *, ...);
