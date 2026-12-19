#ifndef TREE_DUMP_CPP
#define TREE_DUMP_CPP
#include "diff_conf.h"

void print_picture(tree_t* tree, tree_node_t* node_to_find) {
    assert(tree);

    Agraph_t* graph = agopen("graph", Agdirected, NULL);

    print_nodes_and_edges(tree->root_node, graph, NULL, node_to_find);
    FILE* file = fopen("graph.dot", "w");
    agwrite(graph, file);
    fclose(file);

    write_in_html();

}

void write_in_html() {

    char* name = get_name();
    char command[100] = "";
    sprintf(command, "dot -Tsvg graph.dot -o images/%s.svg", name);
    system(command);
    FILE* stream = get_output_stream();
    fprintf(stream, "<img src=\"images/%s.svg\">", name);
    fprintf(stream, "<pre>");
}

char* get_name() {

    static char name[MAX_IMAGE_NAME_SIZE] = "";
    static int counter = 0;

    sprintf(name, "img_%d", counter);
    counter++;
    return name;
}

char* get_name_for_img() {

    static char name[50] = "";
    static int counter = 0;

    sprintf(name, "img_%d", counter);
    counter++;
    return name;
}

void print_nodes_and_edges(tree_node_t* node, Agraph_t* graph, Agnode_t* prev_node, tree_node_t* node_to_find) {
    assert(node);
    assert(graph);

    char name[32];
    const char* color = DEFAULT_COLOR;
    if (node == node_to_find) color = NODE_FIND_COLOR;
    snprintf(name, sizeof(name), "%p", node);

    Agnode_t* graph_node = agnode(graph, name, 1);
    agsafeset(graph_node, "shape", "plaintext", "");
    agsafeset(graph_node, "label", make_html_tree_node(graph, node, color), "");

    if (prev_node) {
        Agedge_t* edge = agedge(graph, prev_node, graph_node, NULL, 1);
    }

    if (node->left) print_nodes_and_edges(node->left, graph, graph_node, node_to_find);
    if (node->right) print_nodes_and_edges(node->right, graph, graph_node, node_to_find);
}

char* make_html_tree_node (Agraph_t* graph, tree_node_t* node, const char* color) {
    assert(node);

    char value_buffer[MIN_SIZE] = "";
    get_node_value_str(node, value_buffer, MIN_SIZE);

    char temp_buffer[SIZE_OF_BUFFER] = "";
    sprintf_s(temp_buffer, SIZE_OF_BUFFER,
        "<TABLE BGCOLOR = \"%s\" BORDER= \"0\" CELLBORDER=\"1\" CELLSPACING=\"0\">"
        "<TR><TD COLSPAN= \"2\"> type: %s</TD></TR>"
        "<TR><TD COLSPAN= \"2\"> value: %s</TD></TR>"
        PRINT_ADDRESSES("<TR><TD COLSPAN= \"2\">address: %p</TD></TR>")
        PRINT_ADDRESSES("<TR><TD>left: %p</TD><TD>right: %p</TD></TR>")
      "</TABLE>", color, get_type_name(node->data.type), value_buffer, node, node->left, node->right);

    return agstrdup_html(graph, temp_buffer);
}

#endif
