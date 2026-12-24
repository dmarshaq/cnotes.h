/**
 * TEST: Diagnose of ternary-condition-non-scalar.
 *
 * AI: Generated.
 */
struct S { int x; };
struct S s;

void test(void) {
    s ? 1 : 2; // --diagnose ternary-condition-non-scalar
}
