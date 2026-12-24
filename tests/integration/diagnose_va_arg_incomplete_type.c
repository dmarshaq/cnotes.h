/**
 * TEST: Diagnose of va-arg-incomplete-type.
 *
 * AI: Generated.
 *
 * --gnu
 */
struct T;

void test(int n, ...) {
    __builtin_va_list ap;
    __builtin_va_arg(ap, struct T); // --diagnose va-arg-incomplete-type
}
