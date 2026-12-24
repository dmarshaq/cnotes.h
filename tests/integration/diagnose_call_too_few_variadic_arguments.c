/**
 * TEST: Diagnose of call-too-few-variadic-arguments.
 *
 * AI: Generated.
 */
int f(int a, ...);

void test(void) {
    f(); // --diagnose call-too-few-variadic-arguments
}
