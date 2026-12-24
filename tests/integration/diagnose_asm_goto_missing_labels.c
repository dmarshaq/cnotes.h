/**
 * TEST: Diagnose of asm-goto-missing-labels.
 *
 * AI: Generated.
 *
 * --gnu
 */
void test(void) {
    __asm__ goto ("nop" : : : ); // --diagnose asm-goto-missing-labels
}
