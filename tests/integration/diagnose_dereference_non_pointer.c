/**
 * TEST: Diagnose of dereference-non-pointer.
 *
 * AI: Generated.
 */
void test(int a) {
    *a; // --diagnose dereference-non-pointer
}
