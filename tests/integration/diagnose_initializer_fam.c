/**
 * TEST: Diagnose of initializer-fam.
 *
 * AI: Generated.
 */
struct S {
    int x;
    int a[];
};
struct S s = { 1, .a = { 1 } }; // --diagnose initializer-fam
