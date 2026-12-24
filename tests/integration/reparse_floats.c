/**
 * TEST: Small test that checks if library can reparse its own emitted float literals.
 *
 * --meta=reparse.c
 */
[[reparse]]
int main() {
    float x = 493.595f;
    float y = 3.14f;
    float z = 0.0f;
    return 0;
}
