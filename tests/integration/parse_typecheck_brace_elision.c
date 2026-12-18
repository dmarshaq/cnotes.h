/**
 * TEST: Initializer brace elision and designator cursor.
 *
 * Flat lists filling nested arrays and structs, partially braced lists, strings and whole
 * structs initializing aggregate subobjects directly, positional elements continuing after
 * nested designators, unions taking a single element, braced scalars, and structs with
 * flattened anonymous members.
 */
struct P { int x, y; };
struct W { struct P p; int k; char name[4]; };
union U { int i; float f; };
struct With_Fam { int n; int data[]; };
typedef union { struct { float x, y; }; float e[2]; } V2;

int flat_matrix[2][2] = {1, 2, 3, 4};
int partly_braced[2][2] = {{1}, 3, 4};
struct W flat_struct = {1, 2, 3, "abc"};
struct W braced_struct = {{1, 2}, 3, {'a'}};
struct W nested_designator = {.p.y = 2, 3, "xy"};
struct W index_designator = {.p = {1}, .name[1] = 'q', 'r'};
union U first_member = {1};
union U designated_member = {.f = 1.0f};
struct { union U u; int z; } union_member = {1, 2};
int braced_scalar = {5};
V2 anonymous_flat = {1, 2};
V2 anonymous_braced = {{1, 2}};
V2 anonymous_designated = {.e = {1, 2}};
struct With_Fam fam_left_out = {1};

int whole_struct(struct P param) {
    struct W w = {param, 1};
    return w.k;
}
