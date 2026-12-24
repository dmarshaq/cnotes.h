/**
 * TEST: Diagnose of member-access-incomplete-type.
 *
 * AI: Generated.
 */
struct T;

void test(struct T *p) {
    p->x; // --diagnose member-access-incomplete-type
}
