/**
 * TEST: Diagnose of enum-constant-redefinition.
 *
 * AI: Generated.
 */
enum A { X };
enum B { X }; // --diagnose enum-constant-redefinition
