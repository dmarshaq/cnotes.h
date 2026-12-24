/**
 * TEST: Diagnose of array-designator-out-of-bounds.
 *
 * AI: Generated.
 */
int a[2] = { [2] = 1 }; // --diagnose array-designator-out-of-bounds
