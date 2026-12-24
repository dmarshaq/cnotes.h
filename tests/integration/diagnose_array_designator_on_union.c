/**
 * TEST: Diagnose of array-designator-on-union.
 *
 * AI: Generated.
 */
union U { int x; };
union U u = { [0] = 1 }; // --diagnose array-designator-on-union
