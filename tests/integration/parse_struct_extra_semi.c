/**
 * TEST: Parsing of the struct member declarations, with extra semicolon on the end.
 */
struct S {
    ;
    ;;
    struct { 
        int a, b; 
    };;;;
    int x;
    ;;
};
