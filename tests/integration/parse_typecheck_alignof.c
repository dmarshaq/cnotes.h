/**
 * TEST: Parsing and typechecking _Alignof keyword.
 */
_Static_assert(_Alignof(char) == 1, "char");
_Static_assert(_Alignof(short) == 2, "short");
_Static_assert(_Alignof(int) == 4, "int");
_Static_assert(_Alignof(long) == 8, "long");
_Static_assert(_Alignof(long long) == 8, "long long");
_Static_assert(_Alignof(float) == 4, "float");
_Static_assert(_Alignof(double) == 8, "double");
_Static_assert(_Alignof(long double) == 16, "long double");
_Static_assert(_Alignof(void *) == 8, "pointer");
_Static_assert(_Alignof(int (*)(void)) == 8, "function pointer");
_Static_assert(_Alignof(const int) == 4, "const int");
_Static_assert(_Alignof(volatile double) == 8, "volatile double");
_Static_assert(_Alignof(char[10]) == 1, "char[10]");
_Static_assert(_Alignof(double[3]) == 8, "double[3]");
_Static_assert(_Alignof(int[2][3]) == 4, "int[2][3]");
struct S1 { char c; int i; };
struct S2 { char c; double d; };
struct S3 { char a, b, c; };
union U1 { char c; short s; };
_Static_assert(_Alignof(struct S1) == 4, "struct S1");
_Static_assert(_Alignof(struct S2) == 8, "struct S2");
_Static_assert(_Alignof(struct S3) == 1, "struct S3");
_Static_assert(_Alignof(union U1) == 2, "union U1");
typedef struct S2 T2;
_Static_assert(_Alignof(T2) == 8, "typedef");

struct [[gnu::packed]] S4 { char c; int i; };
_Static_assert(_Alignof(struct S4) == 1, "packed");

char buf[_Alignof(double)];
_Static_assert(sizeof buf == 8, "array size");
enum E { E_A = _Alignof(int) };
_Static_assert(E_A == 4, "enum");

_Static_assert(_Alignof(int) * 2 == 8, "expression");
