/**
 * TEST: Diagnose of empty-member-declaration.
 *
 * AI: Generated.
 */
struct S {
    int x;
    int; // --diagnose empty-member-declaration
};
