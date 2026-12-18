/**
 * TEST: Float literal suffixes decide the literal type.
 *
 * No suffix is `double`, `f`/`F` is `float`, `l`/`L` is `long double`, for decimal and hex
 * floats. Values with `f` suffix are rounded to `float`, hex ones to nearest with ties to even.
 */
_Static_assert(__cn_type_equals(1.0, double), "no suffix");
_Static_assert(__cn_type_equals(1.0f, float), "f");
_Static_assert(__cn_type_equals(1.0F, float), "F");
_Static_assert(__cn_type_equals(1.0l, long double), "l");
_Static_assert(__cn_type_equals(1.0L, long double), "L");
_Static_assert(__cn_type_equals(0x1p3, double), "hex no suffix");
_Static_assert(__cn_type_equals(0x1p3F, float), "hex F");
_Static_assert(__cn_type_equals(0x1p3L, long double), "hex L");

_Static_assert(sizeof(1.0)  == sizeof(double), "sizeof double");
_Static_assert(sizeof(1.0f) == sizeof(float), "sizeof float");
_Static_assert(sizeof(1.0L) == sizeof(long double), "sizeof long double");

_Static_assert((int)(0x1.fffffffffffffp+1023 / 0x1p+1023) == 1, "max double fits double");
_Static_assert(0.1f != 0.1, "f rounded to float");
_Static_assert(0x1.000001p0f == 1.0f, "tie rounds to even");
_Static_assert(0x1.000003p0f == 0x1.000004p0, "tie rounds up to even");

float  x = 493.595f;
float  y = 0x1p-149f;
double z = 1.5;
long double w = 2.5L;
