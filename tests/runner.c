#define CN_IMPLEMENTATION
#include "../cnotes.h"
#include "meta/meta_test_extensions.h"

#define shift(argc, argv) (CN_ASSERT((argc) > 0), (argc)--, (argv)++)
/**
 * Possible arguments:
 *
 *  [1]         FILE        input file path, required.
 *  [2-3] opt   -o FILE     output file path, if not given, no output is emitted.
 *  [4..] opt   FILE...     wired meta programs, each is enabled before processing.
 */
int main(int argc, char **argv) {
    shift(argc, argv);
    
    if (argc == 0) {
        fprintf(stderr, "runner: expected at least parsing test input.\n");
        return -1;
    }
    char *input = *argv;
    shift(argc, argv);

    char *output = NULL;
    if (argc > 0 && strcmp(*argv, "-o") == 0) {
        shift(argc, argv);

        output = *argv;
        shift(argc, argv);
        fprintf(stderr, "runner: emit output is set to %s\n", output);
    }

    Cn_Extension **extensions = cn_array_list_make(Cn_Extension *, 8);
    if (argc > 0) {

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

    }
    
    // Is always enabled.
    cn_array_list_append(&extensions, diagnose_extension);

    cn__extension_register(extensions, cn_array_list_length(&extensions));


    Cn_Translation_Unit tu = {0};
    cn_tu_init(
            &tu, 
            input, 
            .flags = (output == NULL ? CN_TU_NO_CODE_OUTPUT : 0) | CN_TU_LEXER_IGNORE_ERRORS, 
            .output_path = output,
            );

    cn_tu_process(&tu);

    if (!diagnose_compare_results())
         return 1;

    return 0;
}

