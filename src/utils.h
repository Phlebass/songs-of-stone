#ifndef UTILS_H
#define UTILS_H

// the head of the list has no argument
// the proper list begins in the second node
// this is done to account for the possibility on an empty list
typedef struct list list;
struct list {
    void *arg;
    list *next;
};

list *new_list();
void list_add_front(list *lh, void *arg);
void list_add_back(list *lh, void *arg);
void list_remove(list *lh, void *arg);
void destroy_list(list *lh);

void print_list(list *lh);
#endif