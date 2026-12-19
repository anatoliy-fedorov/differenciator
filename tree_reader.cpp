#ifndef TREE_READER_CPP
#define TREE_READER_CPP
#include "diff_conf.h"

tree_t* prev_reed_tree(const char* name) {
    assert(name);
    if (name == NULL) return NULL;
    tree_t* tree = (tree_t*)calloc(1, sizeof(tree_t));
    if (tree == NULL) return NULL;

    line_info line = {};
    init_line_from_file(name, &line);

    errors_tree error = init_var_table(&tree->table);
    if (error != ET_NO_ERRORS) return NULL;

    error = init_prev_root_node(&line, tree);
    if (error != ET_NO_ERRORS) return NULL;
    tree->size = build_prev_tree(&tree->table, tree->root_node, &line) + 1;

    verify_result result = verify_tree(tree);
    assert(result.count_errors == 0);
    if (result.count_errors != 0) {
        free(tree);
        return NULL;
    }
    return tree;
}

tree_t* inf_read_tree(const char* name) {
    assert(name);
    if(name == NULL) return NULL;
    tree_t* tree = (tree_t*)calloc(1, sizeof(tree_t));
    if (tree == NULL) return NULL;

    line_info line = {};
    init_line_from_file(name, &line);

    errors_tree error = init_var_table(&tree->table);
    if (error != ET_NO_ERRORS) return NULL;

    verify_result result = verify_tree(tree);
    assert(result.count_errors == 0);
    if (result.count_errors != 0) {
        free(tree);
        return NULL;
    }
    return tree;

}
errors_tree init_prev_root_node(line_info* line, tree_t* tree) {
    assert(line);
    assert(tree);
    if (line == NULL || tree == NULL || line->str == NULL) return ET_INVALID_ARGUMENT;

    skip_bracket(line);

    line_info root_line = get_value_from_str(line);
    if (is_poison_line(root_line)) return ET_INVALID_VALUE;

    elem_t parse_result = get_parse_line_result(&tree->table, &root_line);
    if (is_poison(parse_result)) return ET_INVALID_VALUE;

    tree->root_node = create_node(parse_result, NULL, NULL);
    if (tree->root_node == NULL) return ET_CALLOC_NULL;

    return ET_NO_ERRORS;
}

void skip_bracket(line_info* line) {
    assert(line);

    if (line->len > 0 && (*line->str == '{' || *line->str == '}')) {
        line->str++;
        line->len--;
    }
}

errors_tree init_line_from_file(const char* name, line_info* line) {
    assert(name);
    assert(line);
    if (name == NULL || line == NULL) return ET_INVALID_ARGUMENT;

    *line = read_str_from_file(name);
    if (is_poison_line(*line)) return ET_FILE_READ_ERROR;

    delete_spaces(line);
    if (line->len == 0) {
        free(line->str);
        *line = POISON_LINE;
        return ET_ERROR_INPUT;
    }

    errors_tree error = check_brackets(*line);
    if (error != ET_NO_ERRORS) {
        free(line->str);
        *line = POISON_LINE;
        return error;
    }

    return ET_NO_ERRORS;
}

size_t build_prev_tree(var_table* table, tree_node_t* node, line_info* line) {
    assert(node);
    assert(line);
    if (node == NULL || line == NULL || line->str == NULL) return 0;

    size_t size_of_tree = 0;

    size_of_tree += build_subtree(table, node, line, FLAG_LEFT);

    size_of_tree += build_subtree(table, node, line, FLAG_RIGHT);

    skip_bracket(line);

    return size_of_tree;
}

size_t build_subtree(var_table* table, tree_node_t* node, line_info* line, int flag) {
    assert(node);
    assert(line);
    if (node == NULL || line == NULL || line->str == NULL) return 0;

    if (*line->str == '{' && line->len) {
        line->str++;
        line->len--;

        line_info line_to_parse = get_value_from_str(line);

        if (!is_poison_line(line_to_parse)) {
            elem_t parse_result = get_parse_line_result(table, &line_to_parse);
            if (is_poison(parse_result)) return 0;

            tree_node_t* child = create_node(parse_result, NULL, NULL);
            if (child == NULL) return 0;

            if (link_nodes(node, child, flag).count_errors != 0) {
                free(child);
                return 0;
            }

            return build_prev_tree(table, child, line) + 1;
        }
        else if (line->len > 0 && *line->str == '}') {
            line->str++;
            line->len--;
        }
        else return 0;
    }

    return 0;
}

line_info get_value_from_str (line_info* line) {
    assert(line);
    assert(line->str);
    if (line == NULL || line->str == NULL) return POISON_LINE;

    ssize_t line_size = 0;
    line_info ans = {};
    ans.str = line->str;

    while (line_size < line->len && line->str[line_size] != '{' && line->str[line_size] != '}') {
        line_size++;
    }

    line->str += line_size;
    line->len -= line_size;
    ans.len = line_size;

    if (line_size == 0) return POISON_LINE;
    return ans;
}

int is_line_equal(line_info* line, const char* name) {
    assert(line);
    assert(name);
    if (line == NULL || name == NULL) return 0;

    size_t name_len = strlen(name);
    return ((size_t)line->len == name_len && strncmp(line->str, name, name_len) == 0);
}

int is_line_info_equal(line_info* first_line, line_info* second_line) {
    assert(first_line);
    assert(second_line);

    return (first_line->len == second_line->len && strncmp(first_line->str, second_line->str, (size_t)first_line->len) == 0);
}

int parse_number(line_info* line, double* num) {
    assert(line);
    assert(line->str);
    if (line == NULL || line->str == NULL) return 0;

    char* end_of_line = NULL;
    double value = strtod(line->str, &end_of_line);
    if (end_of_line != line->str + line->len) return 0;

    *num = value;
    return 1;
}

line_info read_str_from_file(const char* name) {
    assert(name);

    FILE* input_file = fopen(name, "r");
    if (input_file == NULL) {
        DUMP_ERRORS(print_all_errors(make_error_result(ET_FILE_NULL), get_output_stream());)
        return POISON_LINE;
    }

    size_t size_of_input = get_size_of_file(name);
    if (size_of_input == 0) {
        fprintf(get_output_stream(), "File <%s> is empty\n", name);
        fclose(input_file);
        return POISON_LINE;
    }

    line_info line = POISON_LINE;

    line.str = (char*)calloc(size_of_input + 1, sizeof(char));
    if (line.str == NULL) {
        print_all_errors(make_error_result(ET_CALLOC_NULL), get_output_stream());
        fclose(input_file);
        return POISON_LINE;
    }

    line.len = (ssize_t)fread(line.str, sizeof(char), size_of_input, input_file);
    fclose(input_file);

    return line;
}

void delete_spaces(line_info* line){
    assert(line);
    assert(line->str);

    ssize_t real_index = 0;
    for(ssize_t index = 0; index < line->len; index++) {
        if (line->str[index] == ' ') continue;
        line->str[real_index] = line->str[index];
        real_index++;
    }

    line->str[real_index] = '\0';
    line->len = real_index;
}

verify_result write_tree_in_file(tree_t* tree, const char* name) {
    assert(tree);
    if (tree == NULL) return make_error_result(ET_TREE_NULL);
    if (name == NULL) return make_error_result(ET_INVALID_ARGUMENT);
    if (tree->root_node == NULL) return make_error_result(ET_NODE_NULL);

    FILE* file_output = fopen(name, "w");
    if (file_output == NULL) {
        DUMP_ERRORS(print_all_errors(FILE_NULL, get_output_stream());)
        return FILE_NULL;
    }

    errors_tree write_error = write_node_in_file(tree->root_node, file_output);

    if (write_error != ET_NO_ERRORS) {
        DUMP_ERRORS(print_all_errors(make_error_result(write_error), get_output_stream());)
        return make_error_result(write_error);
    }
    fclose(file_output);
    return verify_tree(tree);
}

errors_tree write_node_in_file(tree_node_t* node, FILE* file) {
    assert(node);
    assert(file);
    if (node == NULL) return ET_NODE_NULL;
    if (file == NULL) return ET_FILE_NULL;
    if (is_poison(node->data)) return ET_INVALID_VALUE;

    errors_tree error = print_line(node->data, file);
    if (error != ET_NO_ERRORS) return error;
    if (node->left == NULL && node->right == NULL) return ET_NO_ERRORS;

    fprintf(file, "{");
    if (node->left) {
        error = write_node_in_file(node->left, file);
        if (error != ET_NO_ERRORS) return error;
    }
    fprintf(file, "}");

    fprintf(file, "{");
    if (node->right) {
        error = write_node_in_file(node->right, file);
        if (error != ET_NO_ERRORS) return error;
    }
    fprintf(file, "}");

    return ET_NO_ERRORS;
}

void skip_spaces(line_info* line) {
    assert(line);
    assert(line->str);

    while (*line->str == ' ' && line->len) {
        line->str++;
        line->len--;
    }
}

errors_tree make_duplicate_file (const char* name) {
    file_information information = {};

    FI_init_file_info(&information, name);

    size_t len_new_name = strlen(name) + 20;
    char* new_name = (char*)calloc(len_new_name, sizeof(char));
    if (new_name == NULL) return ET_CALLOC_NULL;
    snprintf(new_name, len_new_name, "%s_copy.txt", name);

    FILE* file_copy = fopen (new_name, "w");
    if (file_copy == NULL) {
        DUMP_ERRORS(print_all_errors(make_error_result(ET_FILE_NULL), get_output_stream());)
        free(new_name);
        return ET_FILE_NULL;
    }

    fwrite(information.buffer, sizeof(char), information.size_file, file_copy);
    fclose(file_copy);

    free(new_name);
    return ET_NO_ERRORS;
}

errors_tree check_brackets(line_info line) {
    if (line.str == NULL) return ET_INVALID_VALUE;

    size_t bracket_count = 0;
    for (ssize_t index = 0; index < line.len; index++) {
        if (line.str[index] == '{') bracket_count++;
        else if (line.str[index] == '}' && bracket_count > 0) bracket_count--;
        else if (line.str[index] == '}') return ET_BAD_BRACKETS;
    }

    if (bracket_count != 0) return ET_BAD_BRACKETS;
    return ET_NO_ERRORS;
}

int is_poison_line(line_info line) {
    return (line.str == NULL || line.len <= 0);
}

#endif
