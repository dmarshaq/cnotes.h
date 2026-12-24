/**
 * TEST: Diagnose of enum-redefinition.
 *
 * AI: Generated.
 */
enum E { A };
enum E { B }; // --diagnose enum-redefinition
