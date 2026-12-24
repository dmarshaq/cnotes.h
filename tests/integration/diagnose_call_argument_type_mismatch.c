/**
 * TEST: Diagnose of call-argument-type-mismatch.
 *
 * AI: Generated.
 */
void f(int *p);

void test(void) {
    f(2.5); // --diagnose call-argument-type-mismatch
}
