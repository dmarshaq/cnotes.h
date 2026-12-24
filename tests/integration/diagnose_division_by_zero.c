/**
 * TEST: Diagnose of division-by-zero.
 *
 * AI: Generated.
 */
enum E {
    A = 1 / 0, // --diagnose division-by-zero --diagnose enumerator-non-constant
};
