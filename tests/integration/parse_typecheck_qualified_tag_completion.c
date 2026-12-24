/**
 * TEST: Qualified tag types created before completion are completed with their tag.
 *
 * Qualified versions of a struct or union made while it is incomplete (through pointers,
 * typedefs and stacked qualifiers) see size and members once the tag is completed. Type names
 * built after completion are the same types as the ones built before it. Self referencing
 * qualified members, tags shadowed in inner scopes, tags in sibling blocks and qualified
 * anonymous typedefs each keep their own type.
 */

struct S;
const struct S *p;
volatile struct S *vp;
const volatile struct S *cvp;

typedef const struct T CT;

typedef const struct R CR;
volatile CR *rp;

union U;
const union U *pu;

struct S { int a; double b; };
struct T { char c[3]; };
struct R { int x[4]; };
union U { int i; char c[8]; };

_Static_assert(sizeof(*p) == sizeof(struct S), "const view completed");
_Static_assert(sizeof(*vp) == sizeof(struct S), "volatile view completed");
_Static_assert(sizeof(*cvp) == sizeof(struct S), "const volatile view completed");
_Static_assert(sizeof(const struct S) == sizeof(struct S), "qualified type name after completion");
_Static_assert(sizeof(CT) == 3, "qualified typedef made before completion");
_Static_assert(sizeof(*rp) == 4 * sizeof(int), "stacked qualifiers made before completion");
_Static_assert(sizeof(*pu) == 8, "qualified union view completed");

struct N { const struct N *next; int v; };
struct N n;

_Static_assert(sizeof(*n.next) == sizeof(struct N), "self referencing qualified member");

typedef struct { int a, b; } Anon;
typedef struct { int a, b; } Anon2;
const Anon an = { 1, 2 };

_Static_assert(sizeof(an) == 2 * sizeof(int), "qualified anonymous typedef");

#ifdef __CNOTES__
_Static_assert(__cn_type_equals(*p, const struct S), "dereference gives qualified struct");
_Static_assert(__cn_type_equals(*p, struct S) == 0, "qualifiers are compared on tags");
_Static_assert(__cn_type_equals(p, const struct S *), "pointer made before completion equals one made after");
_Static_assert(__cn_type_equals(cvp, volatile const struct S *), "qualifier order on tags");
_Static_assert(__cn_type_equals(p->a, const int), "member of completed const view");
_Static_assert(__cn_type_equals(vp->b, volatile double), "member of completed volatile view");
_Static_assert(__cn_type_equals(*rp, const volatile struct R), "stacked qualifiers on tag merge");
_Static_assert(__cn_type_equals(pu->c, const char [8]), "member of completed union view");
_Static_assert(__cn_type_equals(n.next->v, const int), "member through self referencing pointer");
_Static_assert(__cn_type_equals(n.next->next, const struct N *const), "self reference through qualified view");
_Static_assert(__cn_type_equals(an.a, const int), "member of qualified anonymous struct");
_Static_assert(__cn_type_equals(an, const Anon), "qualified anonymous typedef type");
_Static_assert(__cn_type_equals(an, const Anon2) == 0, "distinct anonymous structs stay distinct");
#endif // __CNOTES__

int main(void) {
    struct S;
    const struct S *ip;
    struct S { char x; };

    _Static_assert(sizeof(*ip) == 1, "shadowing tag completes its own qualified view");
    _Static_assert(sizeof(*p) == sizeof(struct { int a; double b; }), "outer qualified view untouched");

    {
        struct Q { int a; };
        const struct Q q = { 0 };
        _Static_assert(sizeof(q) == sizeof(int), "first sibling block tag");
    }
    {
        struct Q { double d[2]; };
        const struct Q q = { 0 };
        _Static_assert(sizeof(q) == 2 * sizeof(double), "second sibling block tag");
    }

#ifdef __CNOTES__
    _Static_assert(__cn_type_equals(ip->x, const char), "member of shadowing tag view");
#endif // __CNOTES__

    return ip->x + p->a;
}
