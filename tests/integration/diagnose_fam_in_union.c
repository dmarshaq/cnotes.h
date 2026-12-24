/**
 * TEST: Diagnose of fam-in-union.
 *
 * AI: Generated.
 */
union U {
    int x;
    int a[]; // --diagnose fam-in-union
};
