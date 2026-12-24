/**
 * TEST: Parsing and typechecking of Flexible Array Members.
 *
 * This test case is very small, only basics.
 */
struct A { int n; char c; char a[]; };
struct B { char c; int a[]; };
struct S { struct { int x; }; int a[]; };

_Static_assert(__builtin_offsetof(struct A, a) == 5 && sizeof(struct A) == 8, "");
_Static_assert(__builtin_offsetof(struct B, a) == 4 && sizeof(struct B) == 4, "");
_Static_assert(_Alignof(struct B) == 4, "");
