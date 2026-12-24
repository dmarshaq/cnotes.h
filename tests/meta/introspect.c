#include "meta_test_extensions.h"

Cn_Hook_Response introspect_hook(Cn_Ast_Node **node_ptr, bool *ast_is_modified, bool first) {
    CN_UNUSED(ast_is_modified);
    if (!first)                               return CN_HOOK_RESPONSE_NONE;
    if ((*node_ptr)->kind != CN_AST_FUNCTION) return CN_HOOK_RESPONSE_NONE;
    
    Cn_Ast_Function *function = cn_ast_as(Function, *node_ptr);

    Cn_Ast_Identifier *identifer;
    cn_get_declarator_info(function->declarator, (Cn_Ast_Node **) &identifer);
    cn_log(CN_INFO, "introspect: function '%.*s', from '%.*s'.", CN_STR_UNPACK(identifer->name), CN_STR_UNPACK(function->loc.file));

    return CN_HOOK_RESPONSE_NONE;
}

bool introspect_extension(Cn_Hooks *hooks) {
    cn_array_list_append(&hooks->ast_parsed_hooks, introspect_hook);
    return true;
}

