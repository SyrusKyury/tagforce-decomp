/* What a test sees: checks, and the messages the code printed. */
#ifndef POINTER_CHECK_H
#define POINTER_CHECK_H
void check_true(int ok, const char *text, const char *file, int line);
void check_equal(int got, int want, const char *text, const char *file, int line);
/* Starts a named case. */
void test_case(const char *name);
/* Messages printed to stderr since the program started. */
extern int shim_messages;
/* Written by the suite. */
void suite(void);
#define CHECK(x) check_true((x) != 0, #x, __FILE__, __LINE__)
#define EQUAL(got, want) check_equal((got), (want), #got, __FILE__, __LINE__)
#endif
