/**
 * TEST: Parsing of access expression and its correct lvalue analysis.
 *
 * Makes chain of access operators, to check if analysis correctly
 * identifies if lvalue is modifiable, even though parent struct is const
 * and it's pointer is const.
 */

struct S {
    int m;
};

typedef struct {
    int x, y;
    struct S *s;
} P;

int main()
{
    const P p = {0};
    const P *ptr = &p;
    ptr->s->m = 0;

    return 0;
}
