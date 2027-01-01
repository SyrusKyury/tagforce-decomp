#pragma once
#define M_PI 3.14159265358979323846
#define M_SQRT1_2 0.70710678118654752440
#define M_SQRT2 1.41421356237309504880
#define INFINITY __builtin_inff()
#define NAN __builtin_nanf("")
#define isnan __builtin_isnan
#define isinf __builtin_isinf
double sin(double), cos(double), exp2(double), pow(double, double), fmod(double, double);
float sinf(float), cosf(float), exp2f(float), powf(float, float);
#define sqrt __builtin_sqrt
#define sqrtf __builtin_sqrtf
#define fabs __builtin_fabs
#define fabsf __builtin_fabsf
#define floor __builtin_floor
#define lrintf(x) ((long)__builtin_rintf(x))
#define lrint(x) ((long)__builtin_rint(x))
#define llrint(x) ((long long)__builtin_rint(x))
#define llrintf(x) ((long long)__builtin_rintf(x))
#define rint __builtin_rint
#define ceil __builtin_ceil
#define trunc __builtin_trunc
#define round __builtin_round
#define roundf __builtin_roundf
#define isfinite __builtin_isfinite
