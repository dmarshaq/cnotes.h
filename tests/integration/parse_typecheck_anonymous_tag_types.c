/**
 * TEST: Anonymous tag types as well nested anonymouse tag types.
 *
 * Tests flatenning of the inner types into outer type, as
 * well as member access through inner anonymous unnamed tag types.
 * Tests whether inner tag declaration properly declares new tag
 * into current scope.
 *
 * --emit
 */

struct S {
    union {
        int a, x;
    };
};

union U {
    struct {
        float b, y;
        union {
            float o, i;
        };
    };

    struct K {
        const char *name;
    } k;
};

int main(void) {

    struct  S s;
    union   U u;
    struct  K k;

    s.a = (int)u.b;
    u.i = u.o;

    k.name = u.k.name;
    
    return 0;
}
