/**
 * TEST: Diagnose of member-incomplete-type.
 *
 * AI: Generated.
 */
struct T;
struct S {
    struct T t; // --diagnose member-incomplete-type
};
