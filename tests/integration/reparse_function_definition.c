/**
 * TEST: Test on meta program which reparses function bodies.
 *
 * --meta=reparse.c
 */
typedef struct Point {
    int x, y;
} Point;

typedef unsigned long int Size;

struct Wrapper {
    Point p;
    union cn__union_0 {
        int i;
        float f;
    } u;
    unsigned int bits : 3;
    const char *name;
    int matrix[2][3];
};

enum Color {
    RED,
    GREEN = 4,
    BLUE = (GREEN + 1),
};

[[deprecated]] int global_counter = (1 + (2 * 3));

static const Point origin = { .x = 0, .y = 1 };

int table[3] = { [0] = 1, 2, 3 };

int helper(int a, int b);
int helper(int a, int b);
int variadic(const char *fmt, ...);

[[reparse]] int helper(int a, int b) {
    return (a + b);
}

[[reparse]] [[my::note("text", 1)]] int driver(int n, Point *p, int (*fn)(int, int)) {
    int local = n;
    Size size = sizeof(struct Wrapper);

    typedef int Alias;
    Alias aliased = ((Alias)size);

    enum Color c = BLUE;
    struct Wrapper w = { .name = "abcdef" };
    Point compound = (Point) { .x = 1, .y = 2 };

    int same = local;
    int *ptr = &local;

    char buffer[(sizeof(Point) * 2)];

    (p->x = compound.x);

    (w.p.x = c);

    (same = (((*ptr + aliased) + ((int)size)) + ((int)(buffer[0]))));

    if ((local > 0)) {
        (local = (local - 1));
    } else if ((local < 0)) {
        (local = fn(local, 2));
    } else {
        (local = helper(1, 2));
    }
    switch (c) {
        case RED: 
            (local = (local + 1));
        break;
        case (1 << 2): 
            (local = (local + 2));
        break;
        default: 
            break;
        
    }
    while ((local > 0)) 
        (local = (local - 1));
    do {
        (local = (local + 1));
        
    } while ((local < 3));

    for ([[unroll]] int i = 0; (i < 3); (i = (i + 1))) {
        if (i == 1) 
            continue;
        if (i == 2) 
            break;
        (local = (local + i));
        
    }
    for (;;) 
        break;
    local = local > 0 ? local++ : --local;
    local = local, n;
    goto done;

    [[note]] done:;

    return local;
    
}

[[reparse]] int recursive(int n) {
    struct Local {
        int a;
        enum Inner {
            ONE = 1,
        } e;
    } l = { 1, ONE };

    typedef int (*Callback)(int, int);
    Callback cb = &helper;
    static int counter = 0;
    (counter = ((counter + l.a) + cb(1, 2)));
    {
        int shadow = n;
        {
            char shadow = ((char)n);
            (counter = (counter + shadow));
        }
        (counter = (counter + shadow));
        
    }

    if ((n <= 0)) 
        return counter;

    return recursive((n - 1));
}
