/**
 * TEST: Diagnose of logical-not-non-scalar.
 *
 * AI: Generated.
 */
struct S { int x; };
struct S s;

void test(void) {
    !s; // --diagnose logical-not-non-scalar
}
