/**
 * TEST: Diagnose of member-access-unknown-member.
 *
 * AI: Generated.
 */
struct S { int x; };
struct S s;

void test(void) {
    s.y; // --diagnose member-access-unknown-member
}
