/**
 * TEST: Parsing of struct forward declarations, and completions.
 */

struct point *p1;

struct point {
    float x, y;
};

typedef struct x {
    int arr[5];
    const char *name;
} A, *B;

