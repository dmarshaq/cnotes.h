#define CN_IMPLEMENTATION

#include "../cnotes.h"
#include "../testing_utility.h"
#include "meta/meta_test_extensions.h"

int main(int argc, char **argv) {
    cn_diagnostic_handler = &cn_test_diagnostic_handler;

    argc--;
    argv++;

    if (argc == 0) {
        fprintf(stderr, "runner: expected at least parsing test input.\n");
        return -1;
    }

    char *input = *argv;

    argc--;
    argv++;

    Cn_Extension **extensions = cn_array_list_make(Cn_Extension *, 8);
    
    for (int i = 0; i < argc; i++) {
        for (size_t j = 0; j < CN_ARRAY_LENGTH(META_PROGRAMS); j++) {
            if (strcmp(META_PROGRAMS[j].file, argv[i]) == 0) {
                fprintf(stderr, "runner: enabled '%s' extension.\n", META_PROGRAMS[j].file);
                cn_array_list_append(&extensions, META_PROGRAMS[j].extension);
                argv[i] = NULL;
                break;
            }
        }

        if (argv[i] != NULL) {
            fprintf(stderr, "runner: WARNING: received unknown '%s' extension name.\n", argv[i]);
        }
    }

    cn__extension_register(extensions, cn_array_list_length(&extensions));

    Cn_Translation_Unit tu = {0};
    cn_tu_init(&tu, input, .flags = CN_TU_NO_CODE_OUTPUT);
    cn_tu_process(&tu);
    return 0;
}

