/**
 * TEST: Diagnose of compound-literal-incomplete-type.
 *
 * AI: Generated.
 */
struct T;

void test(void) {
    (struct T){0}; // --diagnose compound-literal-incomplete-type
}
