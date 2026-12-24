#include "../../cnotes.h"

typedef struct {
    const char *file;
    Cn_Extension *extension;
} Meta_Program_Extension_Entry;

bool reparse_extension(Cn_Hooks *hooks);
bool introspect_extension(Cn_Hooks *hooks);
bool diagnose_extension(Cn_Hooks *hooks);       // Not recorded as entry, it is always enabled for tests.

static const Meta_Program_Extension_Entry META_PROGRAMS[] = {
    { "reparse.c", reparse_extension },
    { "introspect.c", introspect_extension },
};

/**
 * RETURNS: `true` if results all diagnostics came as expected.
 */
bool diagnose_compare_results(void);
