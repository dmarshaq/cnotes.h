#include "meta_test_extensions.h"
#include <stdint.h>

const Cn_String COMMENT_START = CN_STR_LIT("//");
const Cn_String COMMAND_START = CN_STR_LIT("--diagnose");

typedef struct {
    Cn_String name;
    int64_t   line;
    int64_t   count;    // Expected amount of diagnostics, not part of the entry identity.
} Diagnose_Entry;

uint64_t diagnose_entry_hash(Diagnose_Entry *entry) {
    return cn_hash_mix(cn_str_hash(&entry->name), cn_hash_u64(entry->line));
}

bool diagnose_equals(Diagnose_Entry *a, Diagnose_Entry *b) {
    if (a == b) return true;
    return cn_str_equals(&a->name, &b->name) && a->line == b->line;
}

Diagnose_Entry *expected_diagnose_set = NULL;
Diagnose_Entry *result_diagnostics    = NULL;


Cn_Hook_Response diagnose_lexer_hook(Cn_Token token) {
    if (token.kind == CN_TOKEN_COMMENT) {
        Cn_String comment = cn_source_to_str(&token.src);

        if (!cn_str_starts_with(comment, COMMENT_START)) {
            return CN_HOOK_RESPONSE_NONE;
        }
        comment = cn_str_eat_chars(comment, COMMENT_START.length);

        comment = cn_str_eat_spaces(comment);

        // Comment can contain multiple commands: --diagnose <name> [count] --diagnose <name> [count] ...
        while (cn_str_is(cn_str_get_until_space(comment), COMMAND_START)) {
            comment = cn_str_eat_chars(comment, COMMAND_START.length);
            comment = cn_str_eat_spaces(comment);

            Cn_String diagnostic_name = cn_str_get_until_space(comment);
            comment = cn_str_eat_chars(comment, diagnostic_name.length);
            comment = cn_str_eat_spaces(comment);

            // Optional count, one diagnostic is expected by default.
            int64_t   count     = 1;
            Cn_String count_str = cn_str_get_until_space(comment);
            if (cn_str_is_int(count_str)) {
                count   = cn_str_parse_int(count_str);
                comment = cn_str_eat_chars(comment, count_str.length);
                comment = cn_str_eat_spaces(comment);
            }

            // Pushing expected diagnostic.
            // If expected already exist, skipping, since lexer can process same comment
            // multiple times when its state is restored.
            Diagnose_Entry entry = {
                .name  = diagnostic_name,
                .line  = token.loc.line,
                .count = count,
            };

            (void)cn_hash_set_put(&expected_diagnose_set, entry);
        }
    }

    return CN_HOOK_RESPONSE_NONE;
}

Cn_Hook_Response diagnose_diagnostic_hook(Cn_Diagnostic *diagnostic, bool *silence_diagnostic) {
    
    cn_array_list_append(&result_diagnostics, ((Diagnose_Entry) {
        .name = diagnostic->code,
        .line = diagnostic->loc.line,
        }));

    return CN_HOOK_RESPONSE_NONE;
}

bool diagnose_extension(Cn_Hooks *hooks) {
    expected_diagnose_set = cn_hash_set_make(
            Diagnose_Entry, 
            8, 
            (Cn_Hash_Function *)diagnose_entry_hash, 
            (Cn_Equals_Function *)diagnose_equals
            );

    result_diagnostics = cn_array_list_make(Diagnose_Entry, 8);

    cn_array_list_append(&hooks->lex_token_hooks, diagnose_lexer_hook);
    cn_array_list_append(&hooks->diagnostic_hooks, diagnose_diagnostic_hook);

    return true;
}

CNDEF Cn_Hash_Set_Slot *hash_set_get_slot(Cn_Hash_Set_Header *header, int64_t idx) {
    return (Cn_Hash_Set_Slot *)( ((uint8_t *)(header + 1) + header->item_size) + (header->capacity * header->item_size) + (idx * (sizeof(Cn_Hash_Set_Slot))));
}

bool diagnose_compare_results(void) {
    bool ok = true;

    for (int64_t i = 0; i < cn_array_list_length(&result_diagnostics); i++) {
        if (!cn_hash_set_contains(&expected_diagnose_set, result_diagnostics[i])) {
            cn_log(CN_ERROR, "diagnose: unexpected diagnostic '%.*s' on line %"PRId64".", CN_STR_UNPACK(result_diagnostics[i].name), result_diagnostics[i].line);
            ok = false;
        }
    }

    Cn_Hash_Set_Header *header = cn_hash_set_header(&expected_diagnose_set);
    uint8_t *data = (uint8_t *)(header + 1) + header->item_size;

    for (int64_t i = 0; i < header->capacity; i++) {
        if (hash_set_get_slot(header, i)->state != CN_HASH_SET_SLOT_OCCUPIED) continue;

        Diagnose_Entry *expected = (Diagnose_Entry *)(data + i * header->item_size);

        int64_t received = 0;
        for (int64_t j = 0; j < cn_array_list_length(&result_diagnostics); j++) {
            if (diagnose_equals(expected, &result_diagnostics[j])) received++;
        }

        if (received != expected->count) {
            cn_log(CN_ERROR, "diagnose: line %"PRId64" expected %"PRId64" '%.*s', but received %"PRId64".", expected->line, expected->count, CN_STR_UNPACK(expected->name), received);
            ok = false;
        }
    }

    return ok;
}









