
#include "diff_conf.h"
#include "tree_dump.cpp"
#include "tree_func.cpp"
#include "tree_reader.cpp"
#include "diff_func.cpp"


FILE* log_file = NULL;

int main(int argc, char* argv[]) {
    log_file = fopen("log_file.html", "w");
    system("mkdir images");
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    make_duplicate_file(argv[1]);

    tree_t* tree = prev_reed_tree("input.txt");
    //request_var_values(tree);

   /* double result_calc = 0;
    errors_tree error = start_calculation(tree, &result_calc);
    if (error == ET_NO_ERRORS) printf("%lg", result_calc);
*/

    tree_t diff_tree = {};
    start_differentiation(tree, &diff_tree, "tex_file.tex");



    print_picture(tree, NULL);
    return 0;
}

FILE* get_output_stream () {
    if (log_file != NULL) {
        return log_file;
    }
    return stdout;
}

size_t get_size_of_file(const char* name_file) {
    assert(name_file);

    struct stat inf_file = {};
    stat(name_file, &inf_file);
    return inf_file.st_size;
}

verify_result make_error_result(errors_tree code) {
    verify_result result = {};
    if (code != ET_NO_ERRORS && code < ET_COUNT) {
        result.count_errors = 1;
        result.error_codes[code] = 1;
    }

    return result;
}
