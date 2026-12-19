#ifndef TREE_FUNC_CPP
#define TREE_FUNC_CPP
#include "diff_conf.h"

tree_node_t* find_elem (tree_node_t* node, elem_t value) {
    assert(verify_node(node).count_errors == 0);

    if (is_equal(node->data, value)) {
        return node;
    }

    tree_node_t* find_elem_left = NULL;
    tree_node_t* find_elem_right = NULL;
    if (node->left) find_elem_left = find_elem(node->left, value);
    if (node->right) find_elem_right = find_elem(node->right, value);

    if (find_elem_left) return find_elem_left;
    else if (find_elem_right) return find_elem_right;

    return NULL;
}

void delete_node (tree_node_t* node) {
    if (node == NULL) {
        return;
    }

    if (node->left) node->left->parent = NULL;
    if (node->right) node->right->parent = NULL;

    delete_node(node->left);
    delete_node(node->right);

    node->data = POISON_VALUE;
    free(node);
}

verify_result link_nodes (tree_node_t* parent, tree_node_t* child, int flag) {
    if (parent == NULL || child == NULL) return make_error_result(ET_NODE_NULL);
    if (flag != FLAG_LEFT && flag != FLAG_RIGHT) return make_error_result(ET_INVALID_ARGUMENT);
    if (parent == child) return make_error_result(ET_SELF_LOOP);
    assert(verify_node(parent).count_errors == 0);
    assert(verify_node(child).count_errors == 0);

    if (flag) parent->right = child;
    else parent->left = child;

    child->parent = parent;
    return verify_node(parent);
}

verify_result verify_node(tree_node_t* node) {

    verify_result result = {};

    if (node == NULL) {
        result.count_errors++;
        result.error_codes[ET_NODE_NULL] = 1;
    }
    if (node && node->left && node->left->parent != node) {
        result.count_errors++;
        result.error_codes[ET_NO_LINKED_NODE] = 1;
    }
    if (node && node->right && node->right->parent != node) {
        result.count_errors++;
        result.error_codes[ET_NO_LINKED_NODE] = 1;
    }
    if (node && node->parent && node->parent->left != node && node->parent->right != node) {
        result.count_errors++;
        result.error_codes[ET_NO_LINKED_NODE] = 1;
    }
    if (node && (node->parent == node || node->left == node || node->right == node)) {
        result.count_errors++;
        result.error_codes[ET_SELF_LOOP] = 1;
    }
    if (node && node->left && node->right && node->left == node->right) {
        result.count_errors++;
        result.error_codes[ET_SAME_CHILDREN] = 1;
    }
    if (result.count_errors != 0) {
        node_dump(node, result);
    }

    return result;
}

verify_result verify_tree(tree_t* tree) {

    verify_result result = {};

    if (tree == NULL) {
        result.count_errors++;
        result.error_codes[ET_TREE_NULL] = 1;
    }
    if (tree && (tree->root_node == NULL) + (tree->size == 0) == 1) {
        result.count_errors++;
        result.error_codes[ET_ROOT_NULL_SIZE] = 1;
    }
    if (tree && tree->root_node && tree->root_node->parent != NULL) {
        result.count_errors++;
        result.error_codes[ET_ROOT_HAS_PARENT] = 1;
    }
    if (tree && tree->root_node && get_size_tree(tree->root_node) != tree->size) {
        result.count_errors++;
        result.error_codes[ET_EXIST_CYCLE] = 1;
    }
    if (result.count_errors != 0) {
        DUMP_ERRORS(tree_dump(tree, result));
    }
    return result;
}

size_t get_size_tree (tree_node_t* node) {

    if (node == NULL) return 0;

    return get_size_tree(node->left) + get_size_tree(node->right) + 1;
}

void tree_dump (tree_t* tree, verify_result result) {

    FILE* stream = get_output_stream();
    fprintf(stream, "<pre>\n");

    print_all_errors(result, stream);

    if (result.error_codes[ET_TREE_NULL]) {
        fprintf(stream, "<pre><hr>\n<hr>\n");
        fflush(stream);
        return;
    }

    if (tree->root_node) fprintf(stream, "root %p \n", tree->root_node);
    fprintf(stream, "size %llu \n", tree->size);
    if (tree->root_node) print_picture(tree, tree->root_node);
    fprintf(stream, "<pre><hr>\n");
    fflush(stream);
}

void print_all_errors(verify_result result, FILE* stream) {
    assert(stream);

    fprintf(stream, "erors:\n");
    for(size_t index = 0; index < ET_COUNT; index++) {
        if (result.error_codes[index]) {
            fprintf(stream, "%s\n", et_error_messages[index]);
        }
    }
}

FILE* get_input_stream() {
    return stdin;
}

errors_tree atoi_with_len(line_info line, int32_t* result) {
    if (result == NULL) return ET_INVALID_ARGUMENT;
    if (line.str == NULL || line.len < 0) return ET_ERROR_INPUT;

    char* end_of_str = NULL;
    FILE* write_file = get_output_stream();

    int32_t ans = (int32_t)strtol(line.str, &end_of_str, 10);

    if (end_of_str == line.str) return ET_NOT_CORRECT_ANSWER_CODE;

    if (end_of_str - line.str != (long long)line.len) {
        fprintf(write_file, "Error: Not correct len of int value\n");
        fprintf(write_file, "String: <%.*s>\n", (int)line.len, line.str);
        fprintf(write_file, "Read len: %lld\n\n", end_of_str - line.str);
        return ET_NOT_CORRECT_ANSWER_CODE;
    }
    *result = (int32_t)ans;

    return ET_NO_ERRORS;
}

size_t get_deep(tree_node_t* node) {
    assert(verify_node(node).count_errors == 0);
    if (node == NULL) return 0;

    size_t deep_left = 0, deep_right = 0;
    if (node->left) deep_left = get_deep(node->left);
    if (node->right) deep_right = get_deep(node->right);

    return __max(deep_left, deep_right) + 1;
}

#endif
