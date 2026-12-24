/**
 * TEST: Diagnose of asm-duplicate-label.
 *
 * AI: Generated.
 *
 * --gnu
 */
int a __asm__("x") __asm__("y"); // --diagnose asm-duplicate-label
