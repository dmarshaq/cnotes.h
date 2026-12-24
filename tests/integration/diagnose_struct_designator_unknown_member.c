/**
 * TEST: Diagnose of struct-designator-unknown-member.
 *
 * AI: Generated.
 */
struct S { int x; };
struct S s = { .y = 1 }; // --diagnose struct-designator-unknown-member
