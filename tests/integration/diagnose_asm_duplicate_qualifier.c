/**
 * TEST: Diagnose of asm-duplicate-qualifier.
 *
 * AI: Generated.
 *
 * --gnu
 */
void test(void) {
    __asm__ volatile volatile ("nop"); // --diagnose asm-duplicate-qualifier
}
