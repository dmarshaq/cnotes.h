/**
 * TEST: Parsing and typechecking of unary expressions.
 */
const int c = 5;
int i = 3;

void main() {
    ~c;
    -c;
    +c;
    ++i;
    --i;
    &i;
    &c;
    i = -(*(&c));
}
