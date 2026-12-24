/**
 * TEST: Diagnose of local-variable-redeclaration.
 *
 * AI: Generated.
 */
void test(void) {
    int a;
    int a; // --diagnose local-variable-redeclaration
}
