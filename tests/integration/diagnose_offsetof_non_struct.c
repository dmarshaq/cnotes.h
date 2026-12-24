/**
 * TEST: Diagnose of offsetof-non-struct.
 *
 * AI: Generated.
 */
int a = __builtin_offsetof(int, x); // --diagnose offsetof-non-struct
