/**
 * TEST: Diagnose of union-designator-unknown-member.
 *
 * AI: Generated.
 */
union U { int x; };
union U u = { .y = 1 }; // --diagnose union-designator-unknown-member
