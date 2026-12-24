/**
 * TEST: Parser and constant evaluation of logical binary operations.
 *
 * This case is from parsing SDL3 headers.
 */
typedef int and_ok[(1 && 1) * 2 - 1];            // Expected length 1, cnotes folds to -1.

int main(void) {
    int arr[(sizeof(int) == 4 && 1) ? 4 : -1];   // expected 4, cnotes folds to -1.
    arr[0] = 0;
    return arr[0];
}
