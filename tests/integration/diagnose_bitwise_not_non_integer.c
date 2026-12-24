/**
 * TEST: Diagnose of bitwise-not-non-integer.
 *
 * AI: Generated.
 */
void test(double d) {
    ~d; // --diagnose bitwise-not-non-integer
}
