/**
 * TEST: Lexing and parsing of hex float literals and floats starting with '.'.
 *
 * Hex mantissa with and without a fraction or integer part, upper case `0X` and `P`,
 * signed exponents, `f`/`L` suffixes, '.' starting decimal floats, and member access
 * after a subscript, which must not be lexed as a float.
 */
struct S { int x; } s_arr[2];

double a = 0x1p4;
double b = 0X1.8P+1;
double c = 0x.8p1L;
double d = 0xAp-2F;
double e = 0x1.p-2;
double f = .5;
double g = .5e1f;

_Static_assert((int)0x1p4 == 16, "integer mantissa");
_Static_assert((int)(0x1.8p1 * 2) == 6, "fraction");
_Static_assert((int)(0x.8p1 * 4) == 4, "no integer part");
_Static_assert((int)(0xAp-2 * 4) == 10, "negative exponent");
_Static_assert((int)(0x1.p-2 * 8) == 2, "empty fraction");
_Static_assert((int)(.5 * 4) == 2, "dot start");
_Static_assert((int).5e1 == 5, "dot start exponent");
_Static_assert(0x1F == 31, "hex integer still integer");

int member_after_subscript(void) {
    return s_arr[1].x;
}
