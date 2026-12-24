#include "meta_test_extensions.h"
#include <stdint.h>

const Cn_String COMMENT_START = CN_STR_LIT("//");
const Cn_String COMMAND_START = CN_STR_LIT("--diagnose");

typedef struct {
    Cn_String name;
    int64_t   line;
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

        Cn_String command = cn_str_get_until_space(comment);
        if (!cn_str_is(command, COMMAND_START)) {
            return CN_HOOK_RESPONSE_NONE;
        }
        comment = cn_str_eat_chars(comment, COMMAND_START.length);
        
        comment = cn_str_eat_spaces(comment);
        
        Cn_String diagnostic_name = cn_str_get_until_space(comment);


        // Pushing expected diagnostic.
        // If expected already exist, skipping.
        Diagnose_Entry entry = {
            .name = diagnostic_name,
            .line = token.loc.line,
        };

        (void)cn_hash_set_put(&expected_diagnose_set, entry);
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
        } else {
            cn_hash_set_remove(&expected_diagnose_set, result_diagnostics[i]);
        }
    }

    Cn_Hash_Set_Header *header = cn_hash_set_header(&expected_diagnose_set);
    if (header->count > 0) {
        ok = false;
        Cn_Hash_Set_Slot *slot;
        Diagnose_Entry   *item;
        uint8_t *data = (uint8_t *)(header + 1) + header->item_size;

        for (int64_t i = 0; i < header->capacity; i++) {
            slot = hash_set_get_slot(header, i);
            if (slot->state == CN_HASH_SET_SLOT_OCCUPIED) {
                item = (Diagnose_Entry *)(data + i * header->item_size);
                cn_log(CN_ERROR, "diagnose: on line %"PRId64" expected, but did NOT receive diagnostic '%.*s' on line.", item->line, CN_STR_UNPACK(item->name));
            }
        }
    }

    return ok;
}









