#ifndef CO1_STACK_QUEUE_H
#define CO1_STACK_QUEUE_H

#include "common.h"

#define MAX_Q_CAP 32
#define MAX_STACK_CAP 128
#define MAX_JOBS 24

/* 1. Linear Queue (First-In, First-Out) */
typedef struct {
    int queueArray[MAX_Q_CAP];
    int front;
    int rear;
    int maxSize;
} LinearQueue;

/* 2. Circular Queue (Modulo Wrap-Around) */
typedef struct {
    int queueArray[MAX_Q_CAP];
    int front;
    int rear;
    int count;
    int maxSize;
} CircularQueue;

/* 3. Double-Ended Queue (Deque) */
typedef struct {
    int queueArray[MAX_Q_CAP];
    int front;
    int rear;
    int count;
    int maxSize;
} Deque;

/* 4. Priority Queue (Smallest priority number = Highest priority) */
typedef struct {
    int value;
    int priority;
} PqNode;

typedef struct {
    PqNode queueArray[MAX_Q_CAP];
    int size;
    int maxSize;
} PriorityQueue;

/* 5. CPU Process / Job Record */
typedef struct {
    char name[16];
    int id;
    int arrival;
    int burst;
    int remaining;
    int priority;
    int urgent;
    int completion;
    int turnaround;
    int waiting;
    int enqueued;
} SchedJob;

/* 6. Array-Based Stack (Last-In, First-Out) */
typedef struct {
    int stackArray[MAX_STACK_CAP];
    int top;
    int maxSize;
} ArrayStack;

/* Queue Operations */
void lq_init(LinearQueue *queue, int maxSize);
int lq_is_empty(const LinearQueue *queue);
int lq_is_full(const LinearQueue *queue);
int lq_enqueue(LinearQueue *queue, int item);
int lq_dequeue(LinearQueue *queue, int *removedItem);

void cq_init(CircularQueue *queue, int maxSize);
int cq_is_empty(const CircularQueue *queue);
int cq_is_full(const CircularQueue *queue);
int cq_enqueue(CircularQueue *queue, int item);
int cq_dequeue(CircularQueue *queue, int *removedItem);

void dq_init(Deque *deque, int maxSize);
int dq_is_empty(const Deque *deque);
int dq_is_full(const Deque *deque);
int dq_insert_front(Deque *deque, int item);
int dq_insert_rear(Deque *deque, int item);
int dq_delete_front(Deque *deque, int *removedItem);
int dq_delete_rear(Deque *deque, int *removedItem);

void pq_init(PriorityQueue *pq, int maxSize);
int pq_is_empty(const PriorityQueue *pq);
int pq_is_full(const PriorityQueue *pq);
int pq_enqueue(PriorityQueue *pq, int item, int priority);
int pq_dequeue(PriorityQueue *pq, PqNode *removedNode);

/* Stack Operations */
void stack_init(ArrayStack *stack, int maxSize);
int stack_is_empty(const ArrayStack *stack);
int stack_is_full(const ArrayStack *stack);
int stack_push(ArrayStack *stack, int item);
int stack_pop(ArrayStack *stack, int *poppedItem);
int stack_peek(const ArrayStack *stack, int *topItem);

/* Module Runners producing JSON trace */
void co1_run_queue_ops(const char *payload, JsonBuf *out);
void co1_run_schedule(const char *payload, JsonBuf *out);
void co1_run_stack_ops(const char *payload, JsonBuf *out);
void co1_run_reverse(const char *payload, JsonBuf *out);
void co1_run_delimiters(const char *payload, JsonBuf *out);
void co1_run_infix_postfix(const char *payload, JsonBuf *out);
void co1_run_postfix_eval(const char *payload, JsonBuf *out);

#endif /* CO1_STACK_QUEUE_H */
