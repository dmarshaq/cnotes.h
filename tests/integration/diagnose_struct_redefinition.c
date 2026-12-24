/**
 * TEST: Diagnose of struct-redefinition.
 */
struct S {
    int x, y;
};

struct S {  // --diagnose struct-redefinition
    int x, y;
};
