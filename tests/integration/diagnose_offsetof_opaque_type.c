/**
 * TEST: Diagnose of offsetof-opaque-type.
 *
 * AI: Generated.
 */
struct S { __builtin_va_list v; };
int a = __builtin_offsetof(struct S, v.x); // --diagnose offsetof-opaque-type
