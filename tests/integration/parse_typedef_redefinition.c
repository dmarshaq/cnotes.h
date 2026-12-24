/**
 * TEST: Typedef redefinition with the same type.
 *
 * C11 6.7p3 allows a typedef name to be redefined if it denotes the same type.
 *
 * --emit
 */
typedef int INT;
typedef int INT;
typedef int (INT);

