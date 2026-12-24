/**
 * TEST: Diagnose of union-redefinition.
 *
 * AI: Generated.
 */
union U {
    int x, y;
};

union U { // --diagnose union-redefinition
    int x, y;
};
