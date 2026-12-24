/**
 * TEST: Diagnose of offsetof-range-designator.
 *
 * AI: Generated.
 *
 * --gnu
 */
struct S { int a[4]; };
int a = __builtin_offsetof(struct S, a[1 ... 2]); // --diagnose offsetof-range-designator
