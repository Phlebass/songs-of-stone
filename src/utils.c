#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

// the head of the list has no argument
// the proper list begins in the second node
// this is done to account for the possibility on an empty list
list *new_list()
{
    list *l = malloc(sizeof(list));
    l->arg = NULL;
    l->next = NULL;
    return l;
}

void list_add_front(list *l, void *arg)
{
    list *new1 = malloc(sizeof(list));
    new1->arg = arg;
    new1->next = l->next;
    l->next = new1;
};

void list_add_back(list *l, void *arg)
{
    while (l->next != NULL) {
        l = l->next;
    }
    l->next = malloc(sizeof(list));
    l->next->arg = arg;
    l->next->next = NULL;
}

void list_remove(list *l, void *arg)
{
    while (l->next != NULL) {
        if (l->next->arg == arg) {
            list *tmp = l->next->next;
            free(l->next);
            l->next = tmp;
            return;
        }
        l = l->next;
    }
}

void destroy_list(list *lh)
{
    list *keep = lh;
    list *destroy;
    while (keep->next != NULL) {
        destroy = keep;
        keep = keep->next;
        free(destroy);
    }
    free(keep);
}

void print_list(list *l)
{
    printf("Printig list...\n");
    while (l->next != NULL) {
        l = l->next;
        printf("  Arg address: %p\n", l->arg);
    }
}
