/**
 * TEST: Anonymous tag types as well nested anonymouse tag types.
 *
 */

struct S {
    union {
        int a, x;
    };
};

union U {
    struct {
        float b, y;
    };
};

int main(void) {

    struct S s;
    union U u;

    s.a;
    u.b;

    return 0;
}
