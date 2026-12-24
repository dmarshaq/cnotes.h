/**
 * TEST: Diagnose of cast-float-pointer.
 *
 * AI: Generated.
 */
void test(int *p) {
    (double)p; // --diagnose cast-float-pointer
}
