/**
 * TEST: Parsing and typechecking of unary expressions.
 */
const int c = 5;
int i = 3;
int arr[5];
void func(void);

void main() {
    ~c;
    -c;
    +c;
    ++i;
    --i;
    &i;
    &c;
    i = -(*(&c));
    *arr;
    *func;
#ifdef __CNOTES__
    _Static_assert(__cn_type_equals(&arr, int (*)[5]));
    _Static_assert(__cn_type_equals(&func, void (*)(void)));
#endif // __CNOTES__
}
