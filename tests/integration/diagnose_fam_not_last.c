/**
 * TEST: Diagnose of fam-not-last.
 *
 * AI: Generated.
 */
struct S {
    int x;
    int a[];
    int y; // --diagnose fam-not-last
};
