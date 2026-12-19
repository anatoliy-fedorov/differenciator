#ifndef DIFF_FUNC_CPP
#define DIFF_FUNC_CPP
#include "diff_conf.h"

tree_node_t* create_node(elem_t value, tree_node_t* left, tree_node_t* right) {
    if (value.type == ED_ERROR || is_poison(value)) return NULL;

    tree_node_t* new_node = (tree_node_t*)calloc(1, sizeof(tree_node_t));

    if (new_node == NULL) return NULL;

    new_node->data = value;

    if (left != NULL) link_nodes(new_node, left, FLAG_LEFT);
    if (right != NULL) link_nodes(new_node, right, FLAG_RIGHT);

    return new_node;
}

void print_line_info(line_info line, FILE* file) {
    assert(line.str);

    fprintf(file, "%.*s", (int)line.len, line.str);
}

tree_node_t* create_op(operands op, tree_node_t* left, tree_node_t* right) {
    elem_t data = {};
    data.type = ED_OP;
    data.value.op = op;

    return create_node(data, left, right);
}

tree_node_t* create_var(int32_t var, tree_node_t* left, tree_node_t* right) {
    elem_t data = {};
    data.type = ED_VAR;
    data.value.var = var;

    return create_node(data, left, right);
}

tree_node_t* create_num(double num, tree_node_t* left, tree_node_t* right) {
    elem_t data = {};
    data.type = ED_NUM;
    data.value.num = num;

    return create_node(data, left, right);
}

int is_poison(elem_t data) {
    return (data.type == POISON_VALUE.type && data.value.num == POISON_VALUE.value.num);
}

errors_tree start_calculation(tree_t* tree, double* result) {
    assert(tree);
    assert(result);
    if (tree == NULL) return ET_TREE_NULL;
    if (result == NULL) return ET_INVALID_ARGUMENT;
    if (tree->root_node == NULL) return ET_NODE_NULL;

    double value = calculation_node(&tree->table, tree->root_node);
    if (isnan(value)) return ET_INVALID_VALUE;

    *result = value;
    return ET_NO_ERRORS;
}

double calculation_node(var_table* table, tree_node_t* node) {
    assert(table);
    assert(node);
    if (table == NULL) return NAN;
    if (node == NULL) return NAN;

    if (node->data.type == ED_NUM) return node->data.value.num;
    else if (node->data.type == ED_VAR) return get_var_value(table, node);
    else if (node->data.type == ED_OP) {
        double result = get_result_operand(table, node);
        return isfinite(result) ? result : NAN;
    }

    return NAN;
}

double get_result_operand(var_table* table, tree_node_t* node) {
    assert(table);
    assert(node);
    if (table == NULL) return NAN;
    if (node == NULL) return NAN;

    operands operand_type = node->data.value.op;
    switch (operand_type) {
        case ED_ADD:
            return calculation_node(table, node->left) + calculation_node(table, node->right);
        case ED_SUB:
            return calculation_node(table, node->left) - calculation_node(table, node->right);
        case ED_MUL:
            return calculation_node(table, node->left) * calculation_node(table, node->right);
        case ED_DIV: {
            double denominator = calculation_node(table, node->right);
            if (denominator == 0.0) return NAN;
            return calculation_node(table, node->left) / denominator;
        }
        case ED_DEG: {
            double base = calculation_node(table, node->left);
            double exponent = calculation_node(table, node->right);
            // pow(NAN, 0) and pow(1, NAN) would hide invalid subexpressions.
            if (!isfinite(base) || !isfinite(exponent)) return NAN;
            return pow(base, exponent);
        }
        case ED_LOG:
            return log(calculation_node(table, node->left));
        case ED_SIN:
            return sin(calculation_node(table, node->left));
        case ED_COS:
            return cos(calculation_node(table, node->left));
        case ED_TAN:
            return tan(calculation_node(table, node->left));
        default:
            return NAN;
    }
}

double get_var_value(var_table* table, tree_node_t* node) {
    assert(table);
    assert(node);
    if (table == NULL || node == NULL) return NAN;

    int32_t code = node->data.value.var;
    if (code < 0 || (size_t)code >= table->max_index) return NAN;

    return table->var_table[code].var_value;
}

errors_tree request_var_values(var_table* table) {
    assert(table);
    if (table == NULL) return ET_TREE_NULL;
    if (table->var_table == NULL) return ET_INVALID_ARGUMENT;

    FILE* input = get_input_stream();

    for (size_t index = 0; index < table->max_index; index++) {
        var_info* var = &table->var_table[index];
        printf("Введите значение %.*s: ", (int)var->var_name.len, var->var_name.str);

        double value = 0;
        if (fscanf(input, "%lg", &value) != 1) return ET_ERROR_INPUT;
        var->var_value = value;
    }

    return ET_NO_ERRORS;
}

errors_tree init_var_table(var_table* table) {
    assert(table);

    var_info* var_table = (var_info*)calloc(MIN_SIZE, sizeof(var_info));
    if (var_table == NULL) return ET_CALLOC_NULL;

    table->size_of_table = MIN_SIZE;
    table->var_table = var_table;
    table->max_index = 0;
    return ET_NO_ERRORS;
}

void node_dump (tree_node_t* node, verify_result result) {

    FILE* stream = get_output_stream();

    fprintf(stream, "<pre>\n");

    print_all_errors(result, stream);

    if (result.error_codes[ET_NODE_NULL]) {
        fprintf(stream, "<pre><hr>\n<hr>\n");
        fflush(stream);
        return;
    }

    if (node->data.type == ED_OP) fprintf(stream, "data [%d] \n", node->data.value.op);

    else if (node->data.type == ED_NUM) fprintf(stream, "data [%lg] \n", node->data.value.num);

    else if (node->data.type == ED_VAR) fprintf(stream, "data [%d] \n", node->data.value.var);

    fprintf(stream, "parent [%p]\n", node->parent);
    fprintf(stream, "left [%p] right [%p]\n", node->left, node->right);
    fprintf(stream, "<pre><hr>\n");
    fflush(stream);
}

int is_equal_double(double a, double b) {
    if (isnan(a) || isnan(b)) return -1;
    return fabs(a - b) < EPSILON;
}

int is_equal (elem_t first_val, elem_t second_val) {
    return (first_val.type == second_val.type && is_equal_double(first_val.value.num, second_val.value.num));
}

elem_t get_parse_line_result(var_table* table, line_info* line) {
    assert(line);
    assert(line->str);
    if (line == NULL || line->str == NULL || line->len <= 0) return POISON_VALUE;

    double num = 0;
    if (parse_number(line, &num)) return {.type = ED_NUM, .value = {.num = num}};

    for (size_t i = 0; i < SIZE_OF_OP_ARRAY; i++) {
        if (is_line_equal(line, operations[i].name)) return {.type = ED_OP, .value = {.op = operations[i].code}};
    }

    if (*line->str >= 'a' && *line->str <= 'z') {
        int32_t var_code = get_var_code(table, line);
        if (var_code < 0) return POISON_VALUE;
        return {.type = ED_VAR, .value = {.var = var_code}};
    }
    return POISON_VALUE;
}

int32_t get_var_code (var_table* table, line_info* line) {
    assert(table);
    assert(line);
    if (table == NULL || line == NULL || line->str == NULL) return -1;

    for(int32_t index = 0; index < table->max_index; index++) {
        if (is_line_info_equal(line, &table->var_table[index].var_name)) {
            return index;
        }
    }

    return add_var_to_table(table, line);
}

int32_t add_var_to_table(var_table* table, line_info* line) {
    assert(table);
    assert(line);
    if (table == NULL || line == NULL || table->var_table == NULL) return -1;

    if (table->max_index >= table->size_of_table) {
        size_t new_size = table->size_of_table * 2;
        var_info* new_table = (var_info*)realloc(table->var_table, new_size * sizeof(var_info));
        if (new_table == NULL) return -1;

        table->var_table = new_table;
        table->size_of_table = new_size;
    }

    size_t new_index = table->max_index;

    table->var_table[new_index].var_name  = *line;
    table->var_table[new_index].var_code  = (int32_t)new_index;
    table->var_table[new_index].var_value = 0;
    table->max_index++;

    return (int32_t)new_index;
}

errors_tree print_line(elem_t data, FILE* file) {
    assert(file);
    if (file == NULL) return ET_FILE_NULL;

    switch (data.type) {
        case ED_OP:
            fprintf(file, "%s", get_op_name(data.value.op));
            return ET_NO_ERRORS;
        case ED_NUM:
            fprintf(file, "%lg", data.value.num);
            return ET_NO_ERRORS;
        case ED_VAR:
            fprintf(file, "x");
            return ET_NO_ERRORS;
        case ED_ERROR:
        default:
            return ET_INVALID_VALUE;
    }
}

const char* get_type_name(types type) {
    switch (type) {
        case ED_OP:
            return "OP";
        case ED_NUM:
            return "NUM";
        case ED_VAR:
            return "VAR";
        case ED_ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
    }
}

const char* get_op_name(operands op) {
    for (size_t i = 0; i < SIZE_OF_OP_ARRAY; i++) {
        if (operations[i].code == op) return operations[i].name;
    }
    return "?";
}

void get_node_value_str(tree_node_t* node, char* buffer, size_t size) {
    assert(node);
    assert(buffer);

    switch (node->data.type) {
        case ED_OP:
            snprintf(buffer, size, "%s", get_op_name(node->data.value.op));
            break;
        case ED_NUM:
            snprintf(buffer, size, "%lg", node->data.value.num);
            break;
        case ED_VAR:
            snprintf(buffer, size, "%d", node->data.value.var);
            break;
        default:
            snprintf(buffer, size, "Error");
            break;
    }
}

FILE* open_tex_file(const char* name) {
    assert(name);

    FILE* tex_file = fopen(name, "w");
    if (tex_file == NULL) return NULL;
    fprintf(tex_file, "\\documentclass{article}\n\\begin{document}\n");
    return tex_file;
}

void close_tex_file(FILE* file) {
    fprintf(file, "\n\\end{document}");
    fclose(file);
}

errors_tree write_in_tex(tree_t* tree, FILE* file) {
    assert(tree);
    assert(file);
    if (tree == NULL) return ET_TREE_NULL;
    if (file == NULL) return ET_FILE_NULL;

    fprintf(file, "\\[");
    errors_tree error =  write_node_in_tex(tree->root_node, &tree->table, file);
    fprintf(file, "\\]");

    return error;
}

errors_tree write_node_in_tex(tree_node_t* node, var_table* table, FILE* file) {
    assert(node);
    assert(file);
    if (node == NULL) return ET_NODE_NULL;
    if (file == NULL) return ET_FILE_NULL;

    if (node->data.type == ED_NUM) {
        if (node->data.value.num < 0) fprintf(file, "\\left(%lg\\right)", node->data.value.num);
        else fprintf(file, "%lg", node->data.value.num);

        return ET_NO_ERRORS;
    }
    else if (node->data.type == ED_VAR) {
        print_line_info(table->var_table[node->data.value.var].var_name, file);
        return ET_NO_ERRORS;
    }
    else if (node->data.type == ED_OP) {
        return write_operand_in_tex(node, table, file);
    }

    return ET_INVALID_ARGUMENT;
}

errors_tree write_operand_in_tex(tree_node_t* node, var_table* table, FILE* file) {
    assert(node);
    assert(file);
    if (node == NULL) return ET_NODE_NULL;
    if (file == NULL) return ET_FILE_NULL;

    errors_tree error = ET_NO_ERRORS, temp_error = ET_NO_ERRORS;
    operands operand_type = node->data.value.op;
    switch (operand_type) {
        case ED_ADD:
            _WL(0);
            fprintf(file, " + ");
            _WR(0);
            return error;

        case ED_SUB:
            _WL(0);
            fprintf(file, " - ");
            _WR(is_add_or_sub(node->right));
            return error;

        case ED_MUL:
            _WL(is_add_or_sub(node->left));
            fprintf(file, " \\cdot ");
            _WR(is_add_or_sub(node->right));
            return error;

        case ED_DIV:
            fprintf(file, "\\frac{");
            _WL(0);
            fprintf(file, "}{");
            _WR(0);
            fprintf(file, "}");
            return error;

        case ED_DEG:
            _WL(node->left != NULL && node->left->data.type == ED_OP);
            fprintf(file, "^{");
            _WR(0);
            fprintf(file, "}");
            return error;

        case ED_LOG:
            fprintf(file, "\\ln");
            _WL(1);
            return error;

        case ED_SIN:
            fprintf(file, "\\sin");
            _WL(1);
            return error;

        case ED_COS:
            fprintf(file, "\\cos");
            _WL(1);
            return error;

        case ED_TAN:
            fprintf(file, "\\tan");
            _WL(1);
            return error;

        default:
            return ET_INVALID_ARGUMENT;
    }
}

int is_add_or_sub(tree_node_t* node) {
    return (node != NULL && node->data.type == ED_OP &&
           (node->data.value.op == ED_ADD || node->data.value.op == ED_SUB));
}

errors_tree write_tex_child(tree_node_t* node, var_table* table, FILE* file, int need_brackets) {
    if (need_brackets) fprintf(file, "\\left(");
    errors_tree error = write_node_in_tex(node, table, file);
    if (need_brackets) fprintf(file, "\\right)");

    return error;
}

errors_tree start_differentiation(tree_t* tree, tree_t* tree_for_diff, const char* name) {
    assert(tree);
    assert(tree_for_diff);
    assert(name);
    if (tree == NULL || tree_for_diff == NULL) return ET_TREE_NULL;
    if (name == NULL) return ET_INVALID_ARGUMENT;
    if (tree->root_node == NULL) return ET_NODE_NULL;

    tree_for_diff->table = tree->table;

    errors_tree error = ET_NO_ERRORS;
    FILE* tex_file = open_tex_file(name);
    if (tex_file == NULL) return ET_FILE_NULL;

    tree_for_diff->root_node = diff_node(&tree->table, tree->root_node, tex_file, &error);

    if (error != ET_NO_ERRORS) {
        close_tex_file(tex_file);
        return error;
    }

    tree_for_diff->size = get_size_tree(tree_for_diff->root_node);

    make_simplification(tree_for_diff);
    error = write_equals_in_tex(tree->root_node, tree_for_diff->root_node, tree->table, tex_file);

    close_tex_file(tex_file);
    return error;
}

errors_tree write_equals_in_tex(tree_node_t* first_node, tree_node_t* second_node, var_table table, FILE* tex_file) {
    assert(first_node);
    assert(second_node);
    assert(tex_file);
    if (first_node == NULL || second_node == NULL) return ET_NODE_NULL;
    if (tex_file == NULL) return ET_FILE_NULL;

    errors_tree error = ET_NO_ERRORS;

    fprintf(tex_file, "\\[\\left(");
    error = write_node_in_tex(first_node, &table, tex_file);
    fprintf(tex_file, "\\right)' = ");

    if (error == ET_NO_ERRORS) {
        error = write_node_in_tex(second_node, &table, tex_file);
    }
    fprintf(tex_file, "\\]");

    return error;
}

tree_node_t* diff_node(var_table* table, tree_node_t* node, FILE* tex_file, errors_tree* error) {
    assert(table);
    assert(node);
    assert(tex_file);
    if (error != NULL && *error != ET_NO_ERRORS) return NULL;
    if (table == NULL || tex_file == NULL) {
        if (error != NULL) *error = ET_INVALID_ARGUMENT;
        return NULL;
    }
    if (node == NULL) {
        if (error != NULL) *error = ET_NODE_NULL;
        return NULL;
    }

    tree_node_t* node_to_ret = NULL;
    if (node->data.type == ED_NUM) {
        node_to_ret = _NUM(0);
    }
    else if (node->data.type == ED_VAR) {
        node_to_ret = get_diff_var_node(table, node, error);
    }
    else if (node->data.type == ED_OP) {
        node_to_ret = get_diff_op_node(table, node, tex_file, error);
    }
    else {
        if (error != NULL) *error = ET_INVALID_VALUE;
        return NULL;
    }

    if (node_to_ret == NULL && error != NULL && *error == ET_NO_ERRORS) *error = ET_CALLOC_NULL;

    write_equals_in_tex(node, node_to_ret, *table, tex_file);

    return node_to_ret;
}

tree_node_t* get_diff_var_node(var_table* table, tree_node_t* node, errors_tree* error) {
    assert(node);
    if (node == NULL) {
        if (error != NULL) *error = ET_NODE_NULL;
        return NULL;
    }

    if (node->data.type == ED_VAR && is_x(table, node)) {
        return _NUM(1);
    }

    return _NUM(0);
}

tree_node_t* get_diff_op_node(var_table* table, tree_node_t* node, FILE* tex_file, errors_tree* error) {
    assert(node);
    if (node == NULL) {
        if (error != NULL) *error = ET_NODE_NULL;
        return NULL;
    }

    operands operand_type = node->data.value.op;
    switch (operand_type) {
        case ED_ADD:
            return _ADD(_DL, _DR);
        case ED_SUB:
            return _SUB(_DL, _DR);

        case ED_MUL:
            return _ADD(_MUL(_DL, _CR), _MUL(_CL, _DR));

        case ED_DIV:
            return _DIR(_SUB(_MUL(_DL, _CR), _MUL(_CL, _DR)), _DEG(_CR, _NUM(2)));

        case ED_DEG:
            return get_degree_diff(table, node, tex_file, error);

        case ED_LOG:
            return _DIR(_DL, _CL);

        case ED_SIN:
            return _MUL(_DL, _SIN(_CL));

        case ED_COS:
            return _MUL(_DL, _COS(_CL));

        default:
            if (error != NULL) *error = ET_INVALID_VALUE;
            return NULL;
    }
}

tree_node_t* make_copy_node(tree_node_t* node) {
    if (node == NULL) {
        return NULL;
    }

    return create_node(node->data, make_copy_node(node->left), make_copy_node(node->right));
}

int is_exist_x_in_branch (var_table* table, tree_node_t* node) {
    assert(node);
    if(node == NULL) return 0;

    if (is_x(table, node)) return 1;

    int result = 0;
    if (node->left) result += is_exist_x_in_branch(table, node->left);
    if (node->right) result += is_exist_x_in_branch(table, node->right);

    return result;
}

int is_x (var_table* table, tree_node_t* node) {
    assert(node);
    if(node == NULL) return 0;

    line_info x_line = {};
    x_line.len = 1;
    x_line.str = "x";

    if (node->data.type == ED_VAR && node->data.value.var == get_var_code(table, &x_line)) {
        return 1;
    }
    return 0;
}

tree_node_t* get_degree_diff(var_table* table, tree_node_t* node, FILE* tex_file, errors_tree* error) {
    assert(node);
    if(node == NULL) {
        if (error != NULL) *error = ET_NODE_NULL;
        return NULL;
    }

    if (node->left == NULL || node->right == NULL) return _NUM(0);

    if (!is_exist_x_in_branch(table, node->left) && !is_exist_x_in_branch(table, node->right)) return _NUM(0);

    else if (is_x(table, node->left) && !is_exist_x_in_branch(table, node->right)){
        return _MUL(_CR, _DEG(_CL, _SUB(_CR, _NUM(1))));
    }
    else if (is_exist_x_in_branch(table, node->left) && !is_exist_x_in_branch(table, node->right)) {
        return _MUL(_DL, _MUL(_CR, _DEG(_CL, _SUB(_CR, _NUM(1)))));
    }

    else if (!is_exist_x_in_branch(table, node->left) && is_x(table, node->right)) {
        return _MUL(make_copy_node(node), _LOG(_CL));
    }
    else if (!is_exist_x_in_branch(table, node->left) && is_exist_x_in_branch(table, node->right)) {
        return _MUL(_MUL(make_copy_node(node), _LOG(_CL)), _DR);
    }

    if (is_exist_x_in_branch(table, node->left) && is_exist_x_in_branch(table, node->right)) {
        return get_degree_diff(table, _DEG(_E_NODE, _MUL(_LOG(_CL), _CR)), tex_file, error);
    }

    return _NUM(0);
}

errors_tree make_simplification(tree_t* tree) {
    assert(tree);
    if (tree == NULL) return ET_TREE_NULL;
    if (tree->root_node == NULL) return ET_NODE_NULL;

    errors_tree error = ET_NO_ERRORS;
    int is_some_change = 1;

    while (is_some_change && error == ET_NO_ERRORS) {
        is_some_change = 0;

        error = calculate_constants(tree->root_node, &tree->table, &is_some_change);
        if (error == ET_NO_ERRORS) error = delete_some_constants(&tree->root_node, &is_some_change);
    }

    if (error == ET_NO_ERRORS && verify_tree(tree).count_errors != 0) error = ET_INVALID_VALUE;

    return error;
}

errors_tree calculate_constants(tree_node_t* node, var_table* table, int* is_some_change) {
    assert(node);
    assert(table);
    assert(is_some_change);
    if (node == NULL) return ET_TREE_NULL;
    if (table == NULL || is_some_change == NULL) return ET_INVALID_ARGUMENT;

    if (node->data.type == ED_OP) {
        int is_x_in_branches = 0;
        if (node->left) is_x_in_branches += is_exist_x_in_branch(table, node->left);
        if (node->right) is_x_in_branches += is_exist_x_in_branch(table, node->right);

        if (is_x_in_branches == 0){
            *is_some_change = 1;
            return collapse_node(node, table);
        }
    }

    errors_tree error = ET_NO_ERRORS;
    if (node->left) error = calculate_constants(node->left, table, is_some_change);
    if (node->right && error == ET_NO_ERRORS) error = calculate_constants(node->right, table, is_some_change);

    return error;
}

errors_tree collapse_node(tree_node_t* node, var_table* table) {
    assert(node);
    assert(table);
    if (node == NULL) return ET_TREE_NULL;
    if (table == NULL) return ET_INVALID_ARGUMENT;

    double result_calc = calculation_node(table, node);
    if (isnan(result_calc)) return ET_INVALID_VALUE;

    delete_node(node->left);
    delete_node(node->right);

    node->data.type = ED_NUM;
    node->data.value.num = result_calc;

    node->left = NULL;
    node->right = NULL;

    return ET_NO_ERRORS;
}

errors_tree delete_some_constants(tree_node_t** node, int* is_some_change) {
    assert(node);
    assert(is_some_change);
    if (node == NULL || *node == NULL) return ET_NODE_NULL;
    if (is_some_change == NULL) return ET_INVALID_ARGUMENT;

    errors_tree error = ET_NO_ERRORS;
    if ((*node)->left) error = delete_some_constants(&(*node)->left, is_some_change);
    if ((*node)->right && error == ET_NO_ERRORS) error = delete_some_constants(&(*node)->right, is_some_change);
    if (error != ET_NO_ERRORS) return error;

    if ((*node)->data.type == ED_OP) {
        operands op_type = (*node)->data.value.op;
        tree_node_t* parent = (*node)->parent;

        tree_node_t* new_node = get_node_after_delete_const(*node, op_type);
        if (new_node != NULL) {
            new_node->parent = parent;
            *node = new_node;
            *is_some_change = 1;
        }
    }

    return error;
}

tree_node_t* replace_with_num(tree_node_t* node, double value) {
    assert(node);
    if (node == NULL) return NULL;

    tree_node_t* new_node = _NUM(value);
    if (new_node) delete_node(node);

    return new_node;
}

tree_node_t* replace_with_child(tree_node_t* node, int flag) {
    assert(node);
    if (node == NULL) return NULL;

    tree_node_t* child = NULL;
    if (flag == FLAG_LEFT) {
        child = node->left;
        node->left = NULL;
    }
    else if (flag == FLAG_RIGHT) {
        child = node->right;
        node->right = NULL;
    }
    if (child == NULL) return NULL;

    child->parent = NULL;
    delete_node(node);

    return child;
}

int is_num_equal(tree_node_t* node, double value) {
    assert(node);
    if(node == NULL || isnan(value)) return 0;

    if (node->data.type == ED_NUM) return is_equal_double(node->data.value.num, value);

    return 0;
}

tree_node_t* get_node_after_delete_const(tree_node_t* node, operands op_type) {
    assert(node);
    if (node == NULL) return NULL;

    switch (op_type) {
        case ED_ADD:
            if (is_num_equal(node->left, 0)) {
                return replace_with_child(node, FLAG_RIGHT);
            }
            else if (is_num_equal(node->right, 0)) {
                return replace_with_child(node, FLAG_LEFT);
            }
            return NULL;

        case ED_SUB:
            if (is_num_equal(node->right, 0)) {
                return replace_with_child(node, FLAG_LEFT);
            }
            return NULL;

        case ED_MUL:
            if (is_num_equal(node->left, 0) || is_num_equal(node->right, 0)) {
                return replace_with_num(node, 0);
            }
            else if (is_num_equal(node->right, 1)) {
                return replace_with_child(node, FLAG_LEFT);
            }
            else if (is_num_equal(node->left, 1)) {
                return replace_with_child(node, FLAG_RIGHT);
            }
            return NULL;

        case ED_DIV:
            if (is_num_equal(node->left, 0)) {
                return replace_with_num(node, 0);
            }
            else if (is_num_equal(node->right, 1)) {
                return replace_with_child(node, FLAG_LEFT);
            }
            return NULL;

        case ED_DEG:
            if (is_num_equal(node->right, 0) || is_num_equal(node->left, 1)) {
                return replace_with_num(node, 1);
            }
            else if (is_num_equal(node->left, 0)) {
                return replace_with_num(node, 0);
            }
            else if (is_num_equal(node->right, 1)) {
                return replace_with_child(node, FLAG_LEFT);
            }
            return NULL;

        default:
            return NULL;
    }

    return NULL;
}
#endif
