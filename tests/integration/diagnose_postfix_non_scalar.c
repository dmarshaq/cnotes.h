/**
 * TEST: Diagnose of postfix-non-scalar.
 *
 * AI: Generated.
 */
struct S { int x; };
struct S s;

void test(void) {
    s++; // --diagnose postfix-non-scalar
}
