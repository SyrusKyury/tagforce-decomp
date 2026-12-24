/* The three functions that the vector code of the game takes from the C library: there is no 32-bit one to include. */
#ifndef FIELD_TEST_MATH_H
#define FIELD_TEST_MATH_H
#define sqrtf __builtin_sqrtf
float sinf(float x);
float cosf(float x);
#endif
