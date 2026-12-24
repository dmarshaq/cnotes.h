/**
 * TEST: Diagnose of initializer-variable-length-array.
 *
 * AI: Generated.
 */
void test(int n) {
    int a[n] = { 1 }; // --diagnose initializer-variable-length-array
}
