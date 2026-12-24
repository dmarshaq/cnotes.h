/**
 * TEST: Incomplete array type is completed by its initializer.
 *
 * Length from positional elements, from the highest designated index, from a string literal
 * with and without braces, from brace elided elements of a multidimensional array, in compound
 * literals, at block scope, for `static` and `const` arrays, and for a completed `extern` array.
 */
struct P { int x, y; };

int positional[] = {1, 2, 3};
_Static_assert(sizeof(positional) == 3 * sizeof(int), "positional");

int designated[] = {[5] = 1, 2};
_Static_assert(sizeof(designated) == 7 * sizeof(int), "designator then positional");

int highest[] = {[3] = 1, [1] = 2};
_Static_assert(sizeof(highest) == 4 * sizeof(int), "highest index");

char string[] = "abc";
_Static_assert(sizeof(string) == 4, "string literal");

char braced_string[] = {"abc"};
_Static_assert(sizeof(braced_string) == 4, "braced string literal");

const char *pointers[] = {"abc", "de"};
_Static_assert(sizeof(pointers) == 2 * sizeof(char *), "strings as pointer elements");

int matrix[][2] = {1, 2, 3};
_Static_assert(sizeof(matrix) == 4 * sizeof(int), "brace elision rounds up outer length");

char names[][4] = {"ab", "cde"};
_Static_assert(sizeof(names) == 8, "string per row");

struct P points[] = {1, 2, 3, 4, 5};
_Static_assert(sizeof(points) == 3 * sizeof(struct P), "struct elements");

const int constant[] = {1, 2};
_Static_assert(sizeof(constant) == 2 * sizeof(int), "const elements");

extern int completed_extern[];
int completed_extern[] = {1, 2};
_Static_assert(sizeof(completed_extern) == 2 * sizeof(int), "extern completed");

_Static_assert(sizeof((int[]){1, 2, 3}) == 3 * sizeof(int), "compound literal");

int block_scope(void) {
    int local[] = {1, 2, 3, 4};
    static const char message[] = "hello";
    _Static_assert(sizeof(local) == 4 * sizeof(int), "local");
    _Static_assert(sizeof(message) == 6, "static local string");
    return local[0] + message[0];
}
