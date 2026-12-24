/**
 * TEST: Diagnose of ternary-incompatible-operands.
 *
 * AI: Generated.
 */
struct S { int x; };
struct S s;

void test(void) {
    1 ? s : 1; // --diagnose ternary-incompatible-operands
}
