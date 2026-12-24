/**
 * TEST: Diagnose of dereference-void-pointer.
 *
 * AI: Generated.
 */
void test(void *p) {
    *p; // --diagnose dereference-void-pointer
}
