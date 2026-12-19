#ifndef DIFF_CONF_H
#define DIFF_CONF_H
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <malloc.h>
#include <stdint.h>
#include <graphviz/cgraph.h>
#include <windows.h>
#include "sourse/conf.h"

#define DUMP_ALWAYS
#define _WL(flag) if (error == ET_NO_ERRORS && (temp_error = write_tex_child(node->left, table, file, flag)) != ET_NO_ERRORS) error = temp_error
#define _WR(flag) if (error == ET_NO_ERRORS && (temp_error = write_tex_child(node->right, table, file, flag)) != ET_NO_ERRORS) error = temp_error
#define _NUM(val) create_num(val, NULL, NULL)
#define _VAR(code) create_var(code, NULL, NULL)
#define _MUL(first_node, second_node) create_op(ED_MUL, first_node, second_node)
#define _ADD(first_node, second_node) create_op(ED_ADD, first_node, second_node)
#define _SUB(first_node, second_node) create_op(ED_SUB, first_node, second_node)
#define _DIR(first_node, second_node) create_op(ED_DIV, first_node, second_node)
#define _DEG(first_node, second_node) create_op(ED_DEG, first_node, second_node)
#define _LOG(node) create_op(ED_LOG, node, NULL)
#define _E_NODE create_num(exp(1), NULL, NULL)
#define _COS(node) _MUL(_NUM(-1), create_op(ED_SIN, node, NULL))
#define _SIN(node) create_op(ED_COS, node, NULL)


#define _DL diff_node(table, node->left, tex_file, error)
#define _DR diff_node(table, node->right, tex_file, error)
#define _CL make_copy_node(node->left)
#define _CR make_copy_node(node->right)

//#define SHOW_ADDRESSES

#ifdef DUMP_ALWAYS
#define DUMP_ERRORS(...) __VA_ARGS__
#else
#define DUMP_ERRORS(...)
#endif

#ifdef SHOW_ADDRESSES
#define PRINT_ADDRESSES(...) __VA_ARGS__
#else
#define PRINT_ADDRESSES(...)
#endif

enum types {
    ED_OP,
    ED_NUM,
    ED_VAR,
    ED_ERROR
};

enum operands {
    ED_ADD,
    ED_SUB,
    ED_MUL,
    ED_DIV,
    ED_DEG,
    ED_LOG,
    ED_SIN,
    ED_COS,
    ED_TAN
};

union value_info {
    operands op;
    double num;
    int32_t var;
};

struct data_info {
    types type;
    value_info value;
};

struct var_info {
    line_info var_name;
    int32_t var_code;
    double var_value;
};

typedef data_info elem_t;

struct tree_node_t {
    elem_t data;
    tree_node_t* left;
    tree_node_t* right;
    tree_node_t* parent;
};

struct var_table {
    var_info* var_table;
    size_t size_of_table;
    size_t max_index;
};

struct tree_t {
    tree_node_t* root_node;
    size_t size;
    var_table table;
};


enum errors_tree {
    ET_NO_ERRORS,
    ET_NODE_NULL,
    ET_NO_LINKED_NODE,
    ET_TREE_NULL,
    ET_ROOT_HAS_PARENT,
    ET_ROOT_NULL_SIZE,
    ET_SELF_LOOP,
    ET_SAME_CHILDREN,
    ET_EXIST_CYCLE,
    ET_INVALID_VALUE,
    ET_RECALLOC_ERROR,
    ET_NOT_CORRECT_ANSWER_CODE,
    ET_ERROR_INPUT,
    ET_VALUE_NOT_FOUND,
    ET_CALLOC_NULL,
    ET_FILE_NULL,
    ET_FILE_READ_ERROR,
    ET_FILE_WRITE_ERROR,
    ET_INVALID_ARGUMENT,
    ET_BAD_BRACKETS,
    ET_COUNT
};

const char* et_error_messages[ET_COUNT] = {
    "no errors",
    "node is NULL",
    "parent and child links do not match",
    "tree is NULL",
    "root node has a parent",
    "root is NULL but size is not 0 (or vice versa)",
    "node indicates to itself",
    "left and right children are the same node",
    "cycle exist in tree",
    "node data not correct",
    "error in recalloc, new address not correct",
    "input code not correct",
    "you enter empty line",
    "value not found in tree",
    "calloc returned NULL",
    "file is NULL (fopen failed)",
    "error while reading file",
    "error while writing file",
    "invalid argument",
    "Фух бля, заебался, скобки неправильно сделаны"
};

struct verify_result {
    size_t count_errors;
    unsigned char error_codes[ET_COUNT];
};

struct op_info {
    const char* name;
    operands    code;
};

const op_info operations[] = {
    {"+", ED_ADD},
    {"-", ED_SUB},
    {"*", ED_MUL},
    {"/", ED_DIV},
    {"^", ED_DEG},
    {"sin", ED_SIN},
    {"cos", ED_COS},
    {"tg", ED_TAN},
    {"ln", ED_LOG}
};


tree_node_t*    create_node         (elem_t, tree_node_t*, tree_node_t*);
tree_node_t*    create_op           (operands, tree_node_t*, tree_node_t*);
tree_node_t*    create_num          (double, tree_node_t*, tree_node_t*);
tree_node_t*    create_var          (int32_t, tree_node_t*, tree_node_t*);
void            delete_node         (tree_node_t*);
verify_result link_nodes (tree_node_t* parent, tree_node_t* child, int flag);
verify_result   verify_tree         (tree_t*);
void            tree_dump           (tree_t*, verify_result);

tree_node_t*    find_elem           (tree_node_t*, elem_t);
size_t          get_size_tree       (tree_node_t*);
verify_result   verify_node         (tree_node_t*);
void            node_dump           (tree_node_t*, verify_result);
void            print_all_errors    (verify_result, FILE*);
size_t          get_deep            (tree_node_t*);
void            swap                (int*, int*);

FILE*           get_output_stream   ();
size_t          get_size_of_file    (const char*);
void            print_picture       (tree_t*, tree_node_t*);
void            write_in_html       ();
void            print_nodes_and_edges(tree_node_t*, Agraph_t*, Agnode_t*, tree_node_t*);
char*           make_html_tree_node (Agraph_t*, tree_node_t* , const char*);
char*           get_name_for_img    ();
FILE*           get_input_stream    ();
errors_tree     make_duplicate_file (const char*);

tree_t*         prev_reed_tree      (const char*);
size_t          build_prev_tree          (var_table*, tree_node_t*, line_info*);
line_info       get_value_from_str  (line_info*);
line_info       read_str_from_file  (const char*);
elem_t          get_parse_line_result(var_table*, line_info*);
int             parse_number        (line_info*, double*);
int             is_line_equal         (line_info*, const char*);
size_t          build_subtree       (var_table*, tree_node_t*, line_info*, int);
int             is_poison           (elem_t);
void            delete_spaces       (line_info*);
errors_tree     write_node_in_file  (tree_node_t*, FILE*);
verify_result   write_tree_in_file  (tree_t*, const char*);

int             is_more             (elem_t, elem_t);
int             is_equal            (elem_t, elem_t);
void            skip_spaces         (line_info*);
errors_tree     atoi_with_len       (line_info, int32_t*);
verify_result   make_error_result(errors_tree);
errors_tree     check_brackets(line_info);

char* get_name();
int is_poison_line(line_info line);
int is_equal_double(double, double);
errors_tree print_line(elem_t, FILE*);
const char* get_type_name(types);
const char* get_op_name(operands);
void get_node_value_str(tree_node_t*, char*, size_t);
errors_tree init_line_from_file(const char* name, line_info* line);
errors_tree init_prev_root_node(line_info* line, tree_t* tree);
void skip_bracket(line_info* line);
errors_tree init_var_table(var_table* table);
int32_t get_var_code(var_table* table, line_info* line);
int32_t add_var_to_table(var_table* table, line_info* line);
int is_line_info_equal(line_info* first_line, line_info* second_line);
errors_tree start_calculation(tree_t* tree, double* result);
double calculation_node(var_table* table, tree_node_t* node);
double get_result_operand(var_table* table, tree_node_t* node);
double get_var_value(var_table* table, tree_node_t* node);
errors_tree request_var_values(var_table* table);
FILE* open_tex_file(const char* name);
void close_tex_file(FILE* file);
errors_tree write_in_tex(tree_t* tree, FILE* file);
errors_tree write_node_in_tex(tree_node_t* node, var_table* table, FILE* file);
errors_tree write_operand_in_tex(tree_node_t* node, var_table* table, FILE* file);
int is_add_or_sub(tree_node_t* node);
errors_tree write_tex_child(tree_node_t* node, var_table* table, FILE* file, int need_brackets);
void print_line_info(line_info line, FILE* file);
errors_tree start_differentiation(tree_t* tree, tree_t* tree_for_diff, const char* name);
tree_node_t* diff_node(var_table* table, tree_node_t* node, FILE* tex_file, errors_tree* error);
tree_node_t* get_diff_var_node(var_table* table, tree_node_t* node, errors_tree* error);
tree_node_t* get_diff_op_node(var_table* table, tree_node_t* node, FILE* tex_file, errors_tree* error);
tree_node_t* make_copy_node(tree_node_t* node);
int is_exist_x_in_branch(var_table* table, tree_node_t* node);
int is_x(var_table* table, tree_node_t* node);
tree_node_t* get_degree_diff(var_table* table, tree_node_t* node, FILE* tex_file, errors_tree* error);
errors_tree write_equals_in_tex(tree_node_t* first_node, tree_node_t* second_node, var_table table, FILE* tex_file);
errors_tree make_simplification(tree_t* tree);
errors_tree calculate_constants(tree_node_t* node, var_table* table, int* is_some_change);
errors_tree collapse_node(tree_node_t* node, var_table* table);
errors_tree delete_some_constants(tree_node_t** node, int* is_some_change);
tree_node_t* replace_with_num(tree_node_t* node, double value);
tree_node_t* replace_with_child(tree_node_t* node, int flag);
int is_num_equal(tree_node_t* node, double value);
tree_node_t* get_node_after_delete_const(tree_node_t* node, operands op_type);

const verify_result FILE_NULL = make_error_result(ET_FILE_NULL);
const verify_result CALLOC_NULL = make_error_result(ET_CALLOC_NULL);
const verify_result NO_ERRORS = {};

const int FLAG_LEFT = 0;
const int FLAG_RIGHT = 1;
const size_t SIZE_OF_BUFFER = 500;
const size_t MIN_SIZE = 50;
const int32_t X_CODE = 1;
extern FILE* log_file;
const size_t SIZE_OF_OP_ARRAY = sizeof(operations) / sizeof(operations[0]);
const size_t MAX_IMAGE_NAME_SIZE = 50;

const char DEFAULT_COLOR[] = "white";
const char NODE_FIND_COLOR[] = "yellow";
const elem_t POISON_VALUE = {.type = ED_ERROR, .value = {.num = -1}};
const line_info POISON_LINE = {.str = NULL, .len = -1};
const double EPSILON = 0.0001;

#endif
