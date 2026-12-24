/**
 * TEST: Diagnose of array-designator-non-constant.
 *
 * AI: Generated.
 */
int n;
int a[2] = { [n] = 1 }; // --diagnose array-designator-non-constant
