/**
 * TEST: Diagnose of asm-labels-without-goto.
 *
 * AI: Generated.
 *
 * --gnu
 */
void test(void) {
    x: ;
    __asm__("nop" : : : : x); // --diagnose asm-labels-without-goto
}
