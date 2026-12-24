/**
 * TEST: Diagnose of sizeof-function-type.
 *
 * AI: Generated.
 */
void f(void);

void test(void) {
    sizeof(f); // --diagnose sizeof-function-type
}
