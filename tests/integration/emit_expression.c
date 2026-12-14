/**
 * TEST: Parser and emitter round-trip test, expressions only.
 *
 * Every statement in test_expressions() is an expression statement.
 * Declarations exist only so the expressions type-check.
 *
 * Covered:
 *   literals, parentheses, arithmetic, unary, increment/decrement,
 *   sizeof, casts, postfix (index, call, member, arrow), shifts,
 *   relational, equality, bitwise, logical, conditional, assignment,
 *   compound assignment, comma, precedence and associativity corners.
 *
 * Spacing and redundant parentheses are deliberately inconsistent;
 * the emitter is expected to normalize them.
 *
 * --emit
 */

struct point {
    int x;
    int y;
};

int add(int x, int y);
int negate(int x);

void test_expressions(void)
{
    int a;
    int b;
    int c;
    int i;
    unsigned int u;
    long l;
    double d;
    float f;
    char ch;
    int arr[10];
    int *p;
    int **pp;
    struct point pt;
    struct point *ppt;
    const char *s;
    int (*fp)(int);

    /* ---- literals ---- */
    a = 42;
    a = 0x2A;
    a = 052;
    a = 0;
    u = 42u;
    u = 0xFFFFFFFFu;
    l = 42L;
    d = 3.14;
    d = 1e10;
    d = 2.5e-3;
    f = 2.5f;
    ch = 'a';
    ch = '\n';
    ch = '\'';
    ch = '\0';
    s = "hello";
    s = "tab\tquote\"end";
    s = "";

    /* ---- redundant parentheses ---- */
    a = (b);
    a = ((((b))));
    a = (1);
    (a) = b;

    /* ---- arithmetic: precedence ---- */
    a = 1 + b * 3;
    a=1+b*3;
    a = (1 + b) * 3;
    a = 1 + (b * 3);
    a = 1+2*3-4/5%6;
    a = (a + b) * (c - i) / 2;

    /* ---- arithmetic: associativity ---- */
    a = a - b - c;
    a = (a - b) - c;
    a = a - (b - c);
    a = a / b * c;
    a = a / (b * c);
    a = a % b % c;
    a = a % (b % c);

    /* ---- unary ---- */
    a = -b;
    a = +b;
    a = !b;
    a = ~b;
    a = - -b;
    a = -(-b);
    a = -(+b);
    a = !!b;
    a = ~-b;
    a = -~b;
    a = -b + c;
    a = -(b + c);
    a = a - -b;
    a = a + +b;

    /* ---- pointers: dereference and address-of ---- */
    a = *p;
    p = &a;
    a = **pp;
    a = *&a;
    p = &arr[0];
    a = -*p;
    a = *p + 1;
    a = *(p + 1);
    pp = &p;

    /* ---- increment / decrement ---- */
    ++a;
    --a;
    a++;
    a--;
    a = ++b;
    a = b--;
    a = -a++;
    a = a+++b;
    a = a++ + ++b;
    a = a - --b;
    a = (*p)++;
    a = *p++;
    a = ++*p;
    a = ++(*p);

    /* ---- sizeof ---- */
    l = sizeof a;
    l = sizeof(a);
    l = sizeof(int);
    l = sizeof(int *);
    l = sizeof(struct point);
    l = sizeof(a + b);
    l = sizeof arr / sizeof arr[0];
    l = sizeof pt.x;
    l = sizeof *p;
    l = sizeof -a;

    /* ---- casts ---- */
    a = (int)d;
    a = (int) d;
    d = (double)a / b;
    d = (double)(a / b);
    ch = (char)(a + 1);
    p = (int *)0;
    u = (unsigned int)a;
    l = (long)(unsigned char)ch;
    a = (int)-d;
    a = -(int)d;
    u = (unsigned int)-1 >> 1;
    (void)a;

    /* ---- postfix: index, call, member ---- */
    a = arr[1];
    a = arr[i + 1];
    a = arr[arr[i]];
    a = pt.x;
    a = ppt->y;
    a = (*ppt).x;
    a = (&pt)->x;
    p = &ppt->x;
    a = ppt->x++;
    a = -arr[0];
    a = pt.x + ppt->y * arr[2];
    a = add(a, b);
    a = add( a , b );
    a = add(add(1, 2), 3);
    a = add(a + b, c * i);
    a = add((a, b), c);
    add(a, b);
    fp = negate;
    fp = &negate;
    a = fp(a);
    a = (*fp)(a);

    /* ---- shifts ---- */
    a = a << 2;
    a = a >> b + 1;
    a = (a >> b) + 1;
    a = 1 << b << c;
    a = 1 << (b << c);

    /* ---- relational / equality ---- */
    a = a < b;
    a = a <= b;
    a = a > b;
    a = a >= b;
    a = a == b;
    a = a != b;
    a = a < b == c < i;
    a = (a == b) == c;
    a = a == (b == c);
    a = a + 1 < b * 2;

    /* ---- bitwise ---- */
    a = a & b;
    a = a | b;
    a = a ^ b;
    a = a & b | c ^ i;
    a = a & (b | c);
    a = (a | b) & c;
    a = a & b == c;
    a = (a & b) == c;
    a = ~(a | b) & 0x0F;
    a = ((a & 0xFF) << 8) | ((b >> 8) & 0xFF);

    /* ---- logical ---- */
    a = a && b;
    a = a || b;
    a = a || b && c;
    a = a || (b && c);
    a = (a || b) && c;
    a = !a && !b;
    a = !(a && b);
    a = p && *p > 0;
    a = a < b && b < c || a == c;

    /* ---- conditional ---- */
    a = a ? b : c;
    a = a > b ? a : b;
    a = a ? b : c ? i : 0;
    a = a ? b : (c ? i : 0);
    a = a ? (b ? c : i) : 0;
    a = (a ? b : c) ? 1 : 0;
    a = (a, b) ? c : i;
    a = !p ? 0 : *p;
    a = a ? b + 1 : c * 2;

    /* ---- assignment ---- */
    a = b = c;
    a = (b = c);
    a = (b += 1) * 2;
    a += 1;
    a -= 1;
    a *= 2;
    a /= 2;
    a %= 3;
    a <<= 1;
    a >>= 1;
    a &= 0xF;
    a |= 0x10;
    a ^= b;
    a += b *= 2;
    *p = 5;
    *p++ = 0;
    arr[i] = a;
    arr[i + 1] = arr[i] + 1;
    pt.x = 1;
    ppt->y = pt.x;
    a = (b < c);

    /* ---- comma ---- */
    a = 1, b = 2;
    (a = 1), (b = 2);
    a = (b, c);
    a = (b = 1, c = 2, b + c);

    /* ---- mixed ---- */
    d = (double)a * f + d / 2.0;
    a = arr[(i + 1) % 10] * -b;
    a = add(-a, ~b) << (c & 3);
    a = *p++ + *--p;
}
