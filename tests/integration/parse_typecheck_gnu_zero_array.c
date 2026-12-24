/**
 * TEST: Parsing and typechecking of GNU zero length array cases.
 *
 * --gnu
 */
struct M { char c; int z[0]; char d; };
_Static_assert(__builtin_offsetof(struct M, z) == 4, "");
_Static_assert(__builtin_offsetof(struct M, d) == 4, "");   // same offset as z
_Static_assert(sizeof(struct M) == 8, "");

struct E { int z[0]; };
_Static_assert(sizeof(struct E) == 0 && _Alignof(struct E) == 4, "");

union U { int n; char z[0]; };
_Static_assert(sizeof(union U) == 4, "");

struct E arr[3];
_Static_assert(sizeof arr == 0, "");
