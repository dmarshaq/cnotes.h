/**
 * TEST: Diagnose of enumerator-opaque-value.
 *
 * AI: Generated.
 */
enum E {
    A = __builtin_opaque_value, // --diagnose enumerator-opaque-value --diagnose unknown-builtin
};
