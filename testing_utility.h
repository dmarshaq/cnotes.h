#ifndef CN_TESTING_UTILITY_H
#define CN_TESTING_UTILITY_H

#include "cnotes.h"
#include <stdio.h>

void cn__json_escape_str(FILE *f, Cn_String s) {
    if (cn_str_is_empty(s)) {
        fputs("null", f);
        return;
    }

    fputc('"', f);
    char *str = s.data;
    int64_t len = s.length;

    for (int64_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)str[i];

        switch (c) {
            // Escape other control chars.
            case '"':  fputs("\\\"", f); break;
            case '\\': fputs("\\\\", f); break;
            case '\b': fputs("\\b", f); break;
            case '\f': fputs("\\f", f); break;
            case '\n': fputs("\\n", f); break;
            case '\r': fputs("\\r", f); break;
            case '\t': fputs("\\t", f); break;

            default:
                if (c < 0x20) {
                    fprintf(f, "\\u%04x", c);
                } else {
                    fputc(c, f);
                }
                break;
        }
    }

    fputc('"', f);
}

void cn__json_escape_cstr(FILE *f, char *str) {
    cn__json_escape_str(f, CN_STR(strlen(str), str));
}

CNDEF void cn_test_diagnostic_handler(Cn_Diagnostic_Level level, Cn_Location *loc, Cn_Diagnostic_Code code, Cn_String span, Cn_Diagnostic_Annotation annotations[], size_t annotations_length, const char *format, va_list args) {
    // Also using default diagnostic handler to print human readable diagnostic immediately.
    // Usefull in debuging why certain test fails on emitted diagnostic.
    // This output is in stderr so its not impacting anything.
    // AI: Generated.
    // Passing a copy, since default handler consumes `args` and they are formatted again below.
    va_list args_copy;
    va_copy(args_copy, args);
    cn_default_diagnostic_handler(level, loc, code, span, annotations, annotations_length, format, args_copy);
    va_end(args_copy);

    if (level < cn_min_diagnostic_level)
        return;

    const char *level_str = NULL;
    switch (level) {
        // As of right now, since warnings and info diagnostics are still work in progress, I decided
        // to not include them in the text output of the test, so they don't bring recorded text ouput.
        // Meaning test only fails on hard error.
        case CN_DIAGNOSTIC_INFO:
        case CN_DIAGNOSTIC_WARNING:
            return;
        case CN_DIAGNOSTIC_ERROR: level_str     = "error";   break;
    }

    char *code_str;
    char code_buf[32];

    if (!cn_str_is_empty(CN_DIAGNOSTIC_CODES[code])) {
        snprintf(code_buf, sizeof(code_buf), "%.*s", CN_STR_UNPACK(CN_DIAGNOSTIC_CODES[code]));
        code_str = code_buf;
    } else {
        snprintf(code_buf, sizeof(code_buf), "CN%04d", code);
        code_str = code_buf;
    }

    char message[512];
    int64_t written = vsnprintf(message, sizeof(message), format, args);
    if (written < 0) {
        cn_log(CN_ERROR, "test: Couldn't write diagnostic message to the buffer of %lu size.", sizeof(message));
        exit(1);
    }

    fputs("{", stdout);

    /* level */
    fputs("\"level\":\"", stdout);
    fputs(level_str, stdout);
    fputs("\",", stdout);

    /* code */
    fputs("\"code\":", stdout);
    cn__json_escape_cstr(stdout, code_str);
    fputc(',', stdout);

    /* message */
    fputs("\"message\":", stdout);
    cn__json_escape_cstr(stdout, message);
    fputc(',', stdout);

    /* file */
    fputs("\"file\":", stdout);
    cn__json_escape_str(stdout, loc->file);
    fputc(',', stdout);

    /* numeric fields */
    fprintf(stdout,
        "\"line\":%"PRIi64","
        "\"column\":%"PRIi64",",
        loc->line,
        loc->column);

    fputs("}\n", stdout);
}



#endif // CN_TESTING_UTILITY_H


