
#include "list.h"

#include <stdlib.h>


typedef struct lnode lnode_t;
struct lnode {
    lnode_t *next;
    lnode_t *prev;
    void *item;
};

struct list {
    lnode_t *head;
    lnode_t *tail;
    size_t length;
    cmp_fn cmpfn;
};

struct list_iter {
    list_t *list;
    lnode_t *node;
};


static lnode_t *newnode(void *item) {
    lnode_t *node = malloc(sizeof(lnode_t));
    if (!node) return NULL;

    node->item = item;
    node->next = NULL;
    node->prev = NULL;
    return node;
}

list_t *list_create(cmp_fn cmpfn) {
    list_t *result = calloc(1, sizeof(list_t));

    if(!result){
        return NULL;
    }

    result->cmpfn = cmpfn;
    return result;

}

void list_destroy(list_t *list, free_fn item_free) {
    lnode_t *current = list->head;
    while(current){
        lnode_t *next = current->next;
        if(item_free){
        item_free(current->item);
        }
        free(current);
        current = next;
    }
    free(list);   
}

size_t list_length(list_t *list) {
    if (!list) return 0;
    return list -> length;
}

int list_addfirst(list_t *list, void *item) {
    if (!list) return -1;

    lnode_t *node = newnode(item);
    if (!node) return -1;

    node->next = list->head;

    if (list->head)
        list->head->prev = node;
    else
        list->tail = node;

    list->head = node;
    list->length++;
    return 0;
}

int list_addlast(list_t *list, void *item) {
    if (!list) return -1;

    lnode_t *node = newnode(item);
    if (!node) return -1;

    node->prev = list->tail;

    if (list->tail)
        list->tail->next = node;
    else
        list->head = node;

    list->tail = node;
    list->length++;

    return 0;
}

void *list_popfirst(list_t *list) {
    if (list == NULL || list->head == NULL) return NULL;
    
    lnode_t *current = list->head;
    lnode_t *next = current->next;
    void *item = current->item;
    list->head = next;

    if (list->head){
        list->head->prev = NULL;
    }
    
    if(list->head == NULL){
        list->tail = NULL;
    }

    list->length--;
    free(current);

    return item;
}

void *list_poplast(list_t *list) {
    if (list == NULL || list->tail == NULL)
        return NULL;

    lnode_t *current = list->tail;
    lnode_t *prev = current->prev;
    void *item = current->item;
    list->tail = prev;

    if(list->tail == NULL){
        list->head = NULL;
    }
    else{
        list->tail->next = NULL;
    }

    list->length--;
    free(current);

    return item;
}

int list_contains(list_t *list, void *item) {
    lnode_t *current = list->head;
    while(current){
        lnode_t *next = current->next;
        if(list->cmpfn(current->item, item) == 0){
            return 1;
        }
        current = next;
    }

    return 0;
}
//helper
static lnode_t *split(lnode_t *head) {
    lnode_t *slow = head;
    lnode_t *fast = head;

    while (fast->next && fast->next->next) {
        slow = slow->next;
        fast = fast->next->next;
    }

    lnode_t *second = slow->next;
    slow->next = NULL;

    if (second)
        second->prev = NULL;

    return second;
}

//helper
static lnode_t *merge(lnode_t *a, lnode_t *b, cmp_fn cmp) {
    if (!a) return b;
    if (!b) return a;

    if (cmp(a->item, b->item) <= 0) {
        a->next = merge(a->next, b, cmp);
        if (a->next)
            a->next->prev = a;
        a->prev = NULL;
        return a;
    } else {
        b->next = merge(a, b->next, cmp);
        if (b->next)
            b->next->prev = b;
        b->prev = NULL;
        return b;
    }
}
//helper
static lnode_t *merge_sort(lnode_t *head, cmp_fn cmp) {
    if (!head || !head->next)
        return head;

    lnode_t *second = split(head);

    head = merge_sort(head, cmp);
    second = merge_sort(second, cmp);

    return merge(head, second, cmp);
}

void list_sort(list_t *list) {
    if (!list || list->length < 2 || !list->cmpfn)
        return;

    list->head = merge_sort(list->head, list->cmpfn);

    lnode_t *current = list->head;
    list->tail = NULL;

    while (current) {
        if (!current->next)
            list->tail = current;
        current = current->next;
    }
}

list_iter_t *list_createiter(list_t *list) {
    if(!list) return NULL;
    list_iter_t *iterator = malloc(sizeof(list_iter_t));
    lnode_t *current = list->head;
    if(!iterator) return NULL;
    iterator -> list = list;
    iterator -> node = current;
    return iterator;

}

void list_destroyiter(list_iter_t *iter) {
    if(!iter) return;
    free(iter);
}

int list_hasnext(list_iter_t *iter) {
    return iter && iter->node;
}

void *list_next(list_iter_t *iter) {
    if (!iter || !iter->node)
        return NULL;

    void *item = iter->node->item;
    iter->node = iter->node->next;
    return item;
}

void list_resetiter(list_iter_t *iter) {
    if(!iter) return;
    iter->node = iter->list->head;    
}
