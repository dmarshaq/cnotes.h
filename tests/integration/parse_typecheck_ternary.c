/**
 * TEST: Parsing and typechecking of ternary expressions.
 */
int c;
int *p;
int *q;

int main(void) {
    const int *r = c ? (const int *)p : (int *)q;

    return *r;
}
