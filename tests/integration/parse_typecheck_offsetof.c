/**
 * TEST: Parsing, typechecking and evaluation of `offsetof` builtin.
 *
 * Assumes `sizeof(int) == 4` and `sizeof(double) == 8` are both true.
 */
struct S1 { char c; int i; double d; };
_Static_assert(__builtin_offsetof(struct S1, c) == 0, "S1.c");
_Static_assert(__builtin_offsetof(struct S1, i) == 4, "S1.i");
_Static_assert(__builtin_offsetof(struct S1, d) == 8, "S1.d");

union U2 { char c; int i; double d; };
_Static_assert(__builtin_offsetof(union U2, c) == 0, "U2.c");
_Static_assert(__builtin_offsetof(union U2, d) == 0, "U2.d");

typedef struct { short a; int b; } T3;
_Static_assert(__builtin_offsetof(T3, b) == 4, "T3.b");

struct Inner { int x; int y; };
struct Outer { char pad; struct Inner in; };
_Static_assert(__builtin_offsetof(struct Outer, in) == 4, "Outer.in");
_Static_assert(__builtin_offsetof(struct Outer, in.y) == 8, "Outer.in.y");

struct S5 { int n; int arr[4]; struct Inner items[3]; };
_Static_assert(__builtin_offsetof(struct S5, arr) == 4, "S5.arr");
_Static_assert(__builtin_offsetof(struct S5, arr[2]) == 12, "S5.arr[2]");
_Static_assert(__builtin_offsetof(struct S5, items[1].y) == 32, "S5.items[1].y");

struct S6 { int tag; union { int ival; double dval; }; };
_Static_assert(__builtin_offsetof(struct S6, ival) == 8, "S6.ival");
_Static_assert(__builtin_offsetof(struct S6, dval) == 8, "S6.dval");

enum E { E_D = __builtin_offsetof(struct S1, d) };
_Static_assert(E_D == 8, "enum value");

char buf[__builtin_offsetof(struct S1, d)];
_Static_assert(sizeof buf == 8, "array size");
