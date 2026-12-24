/**
 * TEST: Diagnose of call-argument-count-mismatch.
 *
 * AI: Generated.
 */
void f(int a, int b);

void test(void) {
    f(1); // --diagnose call-argument-count-mismatch
}
