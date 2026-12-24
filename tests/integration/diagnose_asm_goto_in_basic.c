/**
 * TEST: Diagnose of asm-goto-in-basic.
 *
 * AI: Generated.
 *
 * --gnu
 */
void test(void) {
    __asm__ goto ("nop"); // --diagnose asm-goto-in-basic
}
