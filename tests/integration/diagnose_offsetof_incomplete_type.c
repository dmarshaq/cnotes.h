/**
 * TEST: Diagnose of offsetof-incomplete-type.
 *
 * AI: Generated.
 */
struct T;
int a = __builtin_offsetof(struct T, x); // --diagnose offsetof-incomplete-type
