/**
 * TEST: Parsing and typechecking of predefined funtion name idenitifers.
 * 
 * For example: `__func__`, `__FUNCTION__` and ` __PRETTY_FUNCTION_`.
 */

int main() {
    const char *name1 = __func__;
    const char *name2 = __FUNCTION__;
    const char *name3 = __PRETTY_FUNCTION__;

    _Static_assert(sizeof(__func__) == 5, "__func__ sizeof correctness.");
    _Static_assert(sizeof(__FUNCTION__) == 5, "__FUNCTION__ sizeof correctness.");

    return 0;
}
