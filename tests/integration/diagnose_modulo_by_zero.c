/**
 * TEST: Diagnose of modulo-by-zero.
 *
 * AI: Generated.
 */
enum E {
    A = 1 % 0, // --diagnose modulo-by-zero --diagnose enumerator-non-constant
};
