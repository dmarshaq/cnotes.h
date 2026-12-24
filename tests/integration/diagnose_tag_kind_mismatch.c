/**
 * TEST: Diagnose of tag-kind-mismatch.
 *
 * AI: Generated.
 */
struct A { int x; };
union A { int x; }; // --diagnose tag-kind-mismatch
