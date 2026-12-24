/**
 * TEST: Diagnose of cast-from-non-scalar.
 *
 * AI: Generated.
 */
struct S { int x; };
struct S s;

void test(void) {
    (int)s; // --diagnose cast-from-non-scalar
}
