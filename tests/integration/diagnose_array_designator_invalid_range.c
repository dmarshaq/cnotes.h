/**
 * TEST: Diagnose of array-designator-invalid-range.
 *
 * AI: Generated.
 *
 * --gnu
 */
int a[4] = { [2 ... 1] = 1 }; // --diagnose array-designator-invalid-range
