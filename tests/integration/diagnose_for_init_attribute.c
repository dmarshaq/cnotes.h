/**
 * TEST: Diagnose of for-init-attribute.
 *
 * AI: Generated.
 */
void test(int i) {
    for ([[unused]] i = 0; ; ) {} // --diagnose for-init-attribute
}
