/**
 * TEST: Parsing and typechecking of cast expressions.
 */
const int c = 5;
int i = 3;
int arr[5];

void func(void);

void main() {
    (void)c;
    (const void)c;
    (int *)arr;
    (void *)func;
    (void (*)(void))func;
}
