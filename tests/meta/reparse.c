#include "meta_test_extensions.h"


Cn_Hook_Response reparse_hook(Cn_Ast_Node **node_ptr, bool *ast_is_modified, bool first) {
    if ((*node_ptr)->kind == CN_AST_FUNCTION && first) {
        *ast_is_modified = true;
    }

    return CN_HOOK_RESPONSE_NONE;
}

bool reparse_extension(Cn_Hooks *hooks) {
    cn_array_list_append(&hooks->ast_parsed_hooks, reparse_hook);
    return true;
}
