/**
 * TEST: Diagnose of cast-to-non-scalar.
 *
 * AI: Generated.
 */
struct S { int x; };

void test(void) {
    (struct S)1; // --diagnose cast-to-non-scalar
}
