/**
 * TEST: Diagnose of sizeof-incomplete-type.
 *
 * AI: Generated.
 */
struct T;

void test(void) {
    sizeof(struct T); // --diagnose sizeof-incomplete-type
}
