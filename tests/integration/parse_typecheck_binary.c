/**
 * TEST: Parsing and typechecking of binary expressions.
 *
 * Goes over few binary operations like addition, subtraction, array sub,
 * multiplication, division, relational, logical, and sets up test cases to
 * see if typechecking properly handles arithmetic conversions, pointer types,
 * array decays to pointers, in binary expressions.
 */
int a, b, *p1, *p2, arr[1] = {0};
float c, d;
short e;
_Bool is;
enum E {
    RED,
    GREEN,
    BLUE,
};

void addition() {
    a + b;
    p2 + a;
    b + p2;
    arr + a;
    a + arr;
}

void subtraction() {
    b - a;
    p1 - a;
    p2 - p1;
    arr - p1;
    p1 - arr;
    arr - a;
}

void array_sub() {
    arr[a];
    p1[b];
}

void mult_div() {
    a * b;
    c * d;
    a * c;
    d / a;
    e / a;
    e / c;
}

void relational() {
    a > b;
    p1 < b;
    c < d;
    e >= p2;
    e != arr;
    p2 != e;
    arr == b;
}

void logical() {
    p1 && arr;
    a && b;
    a || e;
    c || p2;
    d || e;
    arr && d;
}

void bool_and_enum() {
    a + is;
    is & a;
    b - RED;
    GREEN && is;
    is * BLUE;
}


