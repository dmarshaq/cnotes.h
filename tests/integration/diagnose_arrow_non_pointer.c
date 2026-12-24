/**
 * TEST: Diagnose of arrow-non-pointer.
 *
 * AI: Generated.
 */
void test(int a) {
    a->x; // --diagnose arrow-non-pointer
}
