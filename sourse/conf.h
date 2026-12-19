#ifndef ONEGIN_CONF_H
#define ONEGIN_CONF_H
struct line_info {
    char* str;
    ssize_t len;
};

struct file_information {
    size_t size_file;
    const char* name_file;
    int count_str;
    char* buffer;
    ssize_t real_file_size;
    line_info* index;
};

#define IS_PERROR {if (errno != 0){printf("error in file %s line %d \n", __FILE__, __LINE__); perror("code error ");}}
#include "read_or_print_file.cpp"
#endif
