#ifndef CO2_LINKED_LIST_H
#define CO2_LINKED_LIST_H

#include "common.h"

/* Singly Linked List Node (Dynamic Memory Allocation) */
typedef struct SllNode {
    int id;
    int data;
    struct SllNode *next;
} SllNode;

typedef struct {
    SllNode *head;
    int length;
    int next_id;
} SinglyLinkedList;

/* Doubly Linked List Node for Polynomials */
typedef struct PolyNode {
    int id;
    int coeff;
    int exp;
    struct PolyNode *prev;
    struct PolyNode *next;
} PolyNode;

typedef struct {
    PolyNode *head;
    PolyNode *tail;
    int length;
    int next_id;
} PolyDLL;

/* Singly Linked List Operations */
void sll_init(SinglyLinkedList *list);
void sll_free_all(SinglyLinkedList *list);
SllNode *sll_create_node(SinglyLinkedList *list, int data);

/* Doubly Linked List Polynomial Operations */
void poly_init(PolyDLL *poly);
void poly_free_all(PolyDLL *poly);
void poly_insert_term(PolyDLL *poly, int coeff, int exp);
double poly_evaluate(const PolyDLL *poly, double x);

/* Module Runners producing JSON trace */
void co2_run_sll(const char *payload, JsonBuf *out);
void co2_run_poly(const char *payload, JsonBuf *out);

#endif /* CO2_LINKED_LIST_H */
