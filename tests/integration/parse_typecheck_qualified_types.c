/**
 * TEST: Qualifiers on non tag types, as seen by expression types.
 *
 * Stacked typedef qualifiers merge into one qualified type. Pointer qualifiers apply to the
 * pointer, pointee qualifiers survive dereference. Member access adds qualifiers of the struct
 * operand (C17 6.5.2.3p3). Ternary merges pointee qualifiers, including pointers to void.
 * Rvalues (arithmetic, casts, assignment results) are unqualified. Qualified typedef of an array
 * qualifies its element type, and completing a qualified incomplete array keeps its qualifiers.
 */

struct S { int a; const char *name; };

typedef const int C;
typedef volatile C VC;
typedef int A3[3];

int c;
int *p;
int *q;

const A3 a3 = { 1, 2, 3 };
const int completed[] = { 1, 2 };

_Static_assert(sizeof(a3) == 3 * sizeof(int), "qualified typedef array keeps its length");
_Static_assert(sizeof(completed) == 2 * sizeof(int), "qualified incomplete array completed");

#ifdef __CNOTES__
int main(void) {
    volatile C vc = 1;
    VC vc2 = 2;

    _Static_assert(__cn_type_equals(vc, const volatile int), "stacked typedef qualifiers merge");
    _Static_assert(__cn_type_equals(vc, volatile const int), "qualifier order does not matter");
    _Static_assert(__cn_type_equals(vc2, const volatile int), "typedef of qualified typedef");
    _Static_assert(__cn_type_equals(vc, int) == 0, "merged qualifiers are compared");

    int *const cp = p;
    const int *pc = p;
    int *restrict rp = p;
    const int *const cpc = p;

    _Static_assert(__cn_type_equals(cp, int *const), "qualified pointer");
    _Static_assert(__cn_type_equals(*cp, int), "pointer qualifier does not reach pointee");
    _Static_assert(__cn_type_equals(*pc, const int), "pointee qualifier survives dereference");
    _Static_assert(__cn_type_equals(pc[0], const int), "pointee qualifier survives subscript");
    _Static_assert(__cn_type_equals(rp, int *restrict), "restrict pointer");
    _Static_assert(__cn_type_equals(cpc, const int *const), "both levels qualified");
    _Static_assert(__cn_type_equals(cpc, const int *) == 0, "outer qualifier is compared");
    _Static_assert(__cn_type_equals(&cpc, const int *const *), "address of qualified pointer");

    const struct S s = { 1, "s" };
    const struct S *ps = &s;
    volatile struct S vs;

    _Static_assert(__cn_type_equals(s, const struct S), "qualified struct object");
    _Static_assert(__cn_type_equals(s.a, const int), "member inherits struct qualifiers");
    _Static_assert(__cn_type_equals(ps->a, const int), "arrow member inherits pointee qualifiers");
    _Static_assert(__cn_type_equals(vs.a, volatile int), "volatile member access");
    _Static_assert(__cn_type_equals(s.name, const char *const), "pointer member gets top level qualifier");

    _Static_assert(__cn_type_equals(c ? (const int *)p : (int *)q, const int *), "ternary merges pointee qualifiers");
    _Static_assert(__cn_type_equals(c ? (int *)p : (volatile int *)q, volatile int *), "ternary merges from other side");
    _Static_assert(__cn_type_equals(c ? (const int *)p : (volatile int *)q, const volatile int *), "ternary merges both");
    _Static_assert(__cn_type_equals(c ? (const void *)p : (int *)q, const void *), "ternary with qualified void pointer");
    _Static_assert(__cn_type_equals(c ? (void *)p : (const int *)q, const void *), "ternary void pointer takes other qualifiers");

    _Static_assert(__cn_type_equals(vc + 1, int), "arithmetic on qualified operand is unqualified");
    _Static_assert(__cn_type_equals((const int)c, int), "cast to qualified type is unqualified");
    _Static_assert(__cn_type_equals((const int){ 5 }, const int), "compound literal keeps qualifiers");

    volatile int vi = 0;
    _Static_assert(__cn_type_equals(vi = 1, int), "assignment result is unqualified");

    _Static_assert(__cn_type_equals(a3[0], const int), "qualified typedef array qualifies element");
    _Static_assert(__cn_type_equals(&a3, const int (*)[3]), "address of qualified typedef array");
    _Static_assert(__cn_type_equals(completed[0], const int), "completed array keeps element qualifiers");
    _Static_assert(__cn_type_equals(&completed, const int (*)[2]), "completed array type");

    _Static_assert(__cn_type_equals(__func__[0], const char), "__func__ element is const char");

    return *cp + *pc + *rp + *cpc + s.a + ps->a + vc + vc2;
}
#endif // __CNOTES__
