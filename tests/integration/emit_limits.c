/**
 * TEST: Parser and emitter value limits testing.
 *
 * --emit
 */

int main(void) {
    // Simple under singed int cases:
    int         s32max  = 2147483647;
    int         s32min  = -2147483648;

    short int   s16max  = 32767;
    short int   s16min  = -32768;

    signed char s8max   = 127;
    signed char s8min   = -128;
    
    // Unsigned max int cases:
    unsigned int        u32max  = 4294967295;
    unsigned short int  u16max  = 65535;
    unsigned char       u8max   = 255;

    // Long 64 bit signed and unsgined cases.
    signed long long int    s64max = 9223372036854775807;
    signed long long int    s64min = -9223372036854775807 - 1;
    unsigned long long int  u64max = 18446744073709551615U;

    return 0;
}
