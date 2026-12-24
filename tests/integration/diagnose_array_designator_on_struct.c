/**
 * TEST: Diagnose of array-designator-on-struct.
 *
 * AI: Generated.
 */
struct S { int x; };
struct S s = { [0] = 1 }; // --diagnose array-designator-on-struct
