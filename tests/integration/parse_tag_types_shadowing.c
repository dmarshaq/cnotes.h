/**
 * TEST: Tag types shadowing in different scopes.
 *
 * C11 6.7.2.3p7 The bare form `struct-or-union identifier ;` declares 
 * the identifier as the tag of that type.
 *
 * Always binds in the current scope, so it shadows any outer tag.
 */

struct S {
    int a, b;
};

struct X {
    const char *name;
};

int main(void) {
    struct S {
        unsigned long int x;
    } a;

    struct S arr[16];

    arr[0].x = sizeof(struct S);

    struct X;

    struct X *x;

    struct X {
        int a;
    };

    return x->a;
}
