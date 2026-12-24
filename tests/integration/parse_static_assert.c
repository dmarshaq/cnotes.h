/**
 * TEST: Static assertions and `__cn_type_equals` builtin.
 *
 * `_Static_assert` at file and block scope, with and without message, checked on constant
 * expressions. `__cn_type_equals` compares resulting type of an expression to a type name,
 * as an integer constant expression usable in static assertions and array lengths.
 *
 * `__CNOTES__` guards are used to prevent other static code analyzer like clangd from
 * getting into the code where library builtins like `__cn_type_equals` are used.
 */
typedef unsigned long int size_t;

enum { A = 3, B = A * 2 };

struct S { int x; char c; };

_Static_assert(B == 6, "enum constant arithmetic");
_Static_assert(1 + 2 * 3 == 7);
_Static_assert(sizeof(struct S) == 8, "struct layout");

#ifdef __CNOTES__
_Static_assert(__cn_type_equals(1, int), "plain literal");
_Static_assert(__cn_type_equals(1u, unsigned int), "unsigned suffix");
_Static_assert(__cn_type_equals(1l, long int), "long suffix");
_Static_assert(__cn_type_equals(1, long int) == 0, "int is not long");
_Static_assert(__cn_type_equals(sizeof(int), size_t), "sizeof result");
_Static_assert(__cn_type_equals((struct S){0}.c, char), "member access");

int lengths[__cn_type_equals(1, int) ? 2 : -1];
_Static_assert(sizeof(lengths) == 2 * sizeof(int), "builtin in array length");

int main(void) {
    const int ci = 1;
    int arr[4];

    _Static_assert(__cn_type_equals(ci, const int), "qualifiers are kept");
    _Static_assert(__cn_type_equals(ci, int) == 0, "qualifiers are compared");
    _Static_assert(__cn_type_equals(&arr[0], int *), "address of element");
    _Static_assert(__cn_type_equals((char)ci, char), "cast");

    // Operand is only typechecked, so it can be any expression.
    int x = __cn_type_equals(arr[0]++, int);

    return x;
}
#endif // __CNOTES__
