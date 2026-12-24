/**
 * TEST: Diagnose of prefix-non-scalar.
 *
 * AI: Generated.
 */
struct S { int x; };
struct S s;

void test(void) {
    ++s; // --diagnose prefix-non-scalar
}
