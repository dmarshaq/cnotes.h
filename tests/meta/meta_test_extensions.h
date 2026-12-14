#include "../../cnotes.h"



typedef struct {
    const char *file;
    Cn_Extension *extension;
} Meta_Program_Extension_Entry;

bool reparse_extension(Cn_Hooks *hooks);
bool introspect_extension(Cn_Hooks *hooks);

static const Meta_Program_Extension_Entry META_PROGRAMS[] = {
    { "reparse.c", reparse_extension },
    { "introspect.c", introspect_extension },
};
