/**
 * TEST: Diagnose of label-redefinition.
 *
 * AI: Generated.
 */
// Same label name in different functions is allowed.
void f(void) {
    a: ;
}

void test(void) {
    int x;
    { a: ; }
    a: ; // --diagnose label-redefinition
}
