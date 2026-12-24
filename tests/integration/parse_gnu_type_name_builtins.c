/**
 * TEST: GNU builtins taking type names, `__builtin_va_arg` and `__builtin_types_compatible_p`.
 *
 * `__builtin_va_arg` with scalar, struct, pointer and function pointer type names, used in
 * expressions and initializers. `__builtin_types_compatible_p` as an integer constant expression,
 * ignoring only top level qualifiers, with typedefs, arrays, tags and `typeof`, negated with `!`.
 * `__builtin_offsetof` used inside arithmetic.
 *
 * --gnu
 */
typedef __builtin_va_list va_list;
typedef int Int;
struct P { int x, y; };
enum E { A };

int sum(int count, ...) {
    va_list ap;
    int total = 0;
    for (int i = 0; i < count; i++) total += __builtin_va_arg(ap, int);
    double d = __builtin_va_arg(ap, double);
    struct P p = __builtin_va_arg(ap, struct P);
    char *s = __builtin_va_arg(ap, char *);
    int (*fn)(int) = __builtin_va_arg(ap, int (*)(int));
    return total + (int)d + p.x + s[0] + fn(1);
}

_Static_assert(__builtin_types_compatible_p(int, int), "same");
_Static_assert(__builtin_types_compatible_p(Int, int), "typedef");
_Static_assert(__builtin_types_compatible_p(const int, int), "top level qualifiers ignored");
_Static_assert(!__builtin_types_compatible_p(const int *, int *), "pointee qualifiers matter");
_Static_assert(!__builtin_types_compatible_p(int *, const int *), "pointee qualifiers matter swapped");
_Static_assert(!__builtin_types_compatible_p(int, unsigned int), "signedness");
_Static_assert(!__builtin_types_compatible_p(int, double), "different arithmetic");
_Static_assert(__builtin_types_compatible_p(int[], int[5]), "incomplete array");
_Static_assert(!__builtin_types_compatible_p(int[4], int[5]), "array length");
_Static_assert(!__builtin_types_compatible_p(struct P, enum E), "different tags");
_Static_assert(__builtin_types_compatible_p(struct P *, struct P *), "same struct pointer");
_Static_assert(__builtin_types_compatible_p(__typeof__(1.0), double), "typeof");
_Static_assert(__builtin_types_compatible_p(int, int) * 2 + 1 == 3, "arithmetic");
_Static_assert(__builtin_offsetof(struct P, y) + 0 == sizeof(int), "offsetof in arithmetic");

_Static_assert(!0, "logical not of zero");
_Static_assert(!!5, "logical not of non zero");
