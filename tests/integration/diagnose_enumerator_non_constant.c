/**
 * TEST: Diagnose of enumerator-non-constant.
 *
 * AI: Generated.
 */
int n;
enum E {
    A = n, // --diagnose enumerator-non-constant
};
