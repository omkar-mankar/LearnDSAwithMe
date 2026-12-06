#include "co1_stack_queue.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================================
 * Section A: JSON Trace Logging Helpers (Separated from Core DSA Logic)
 * ========================================================================= */

static void logQueueStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *queueType,
                         const char *operationTag, const char *explanation, const int *slots,
                         const int *occupied, const int *priorities, int maxSize,
                         int front, int rear, int count, int highlightIndex) {
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"queueType\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, queueType);
    jb_append(steps, ",\"action\":");
    jb_append_json_str(steps, operationTag);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, operationTag);
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_appendf(steps, ",\"front\":%d,\"rear\":%d,\"count\":%d,\"capacity\":%d,\"highlightIndex\":%d",
               front, rear, count, maxSize, highlightIndex);
    jb_appendf(steps, ",\"variables\":{\"front\":%d,\"rear\":%d,\"count\":%d,\"maxSize\":%d,\"highlightIndex\":%d}",
               front, rear, count, maxSize, highlightIndex);

    jb_append(steps, ",\"slots\":[");
    for (int i = 0; i < maxSize; ++i) {
        if (i > 0) {
            jb_append_char(steps, ',');
        }
        if (occupied[i]) {
            if (priorities != NULL) {
                jb_appendf(steps, "{\"value\":%d,\"priority\":%d,\"occupied\":true}", slots[i], priorities[i]);
            } else {
                jb_appendf(steps, "{\"value\":%d,\"occupied\":true}", slots[i]);
            }
        } else {
            jb_append(steps, "{\"value\":null,\"occupied\":false}");
        }
    }
    jb_append(steps, "]}");
}

static void logScheduleStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *algo,
                            const char *operationTag, const char *explanation, int currentTime,
                            int front, int rear, const char *queueLabels[], int queueLength,
                            const SchedJob *jobs, int numJobs, const char *runningJob) {
    const char *activeName = (runningJob != NULL) ? runningJob : "IDLE";
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"algo\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, algo);
    jb_append(steps, ",\"action\":");
    jb_append_json_str(steps, operationTag);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, operationTag);
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_appendf(steps, ",\"time\":%d,\"front\":%d,\"rear\":%d,\"running\":", currentTime, front, rear);
    jb_append_json_str(steps, activeName);
    jb_appendf(steps, ",\"variables\":{\"time\":%d,\"front\":%d,\"rear\":%d,\"queueLength\":%d,\"running\":",
               currentTime, front, rear, queueLength);
    jb_append_json_str(steps, activeName);
    jb_append_char(steps, '}');

    jb_append(steps, ",\"queue\":[");
    for (int i = 0; i < queueLength; ++i) {
        if (i > 0) {
            jb_append_char(steps, ',');
        }
        jb_append_json_str(steps, queueLabels[i]);
    }
    jb_append(steps, "],\"remaining\":[");
    for (int i = 0; i < numJobs; ++i) {
        if (i > 0) {
            jb_append_char(steps, ',');
        }
        jb_append(steps, "{\"name\":");
        jb_append_json_str(steps, jobs[i].name);
        jb_appendf(steps, ",\"rem\":%d,\"done\":%s}",
                   jobs[i].remaining, jobs[i].remaining == 0 ? "true" : "false");
    }
    jb_append(steps, "]}");
}

static void logStackStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *operationTag,
                         const char *explanation, int scanIndex, const char *token,
                         const ArrayStack *stack, int printAsChars, const char *outputText) {
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"action\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, operationTag);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, operationTag);
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_appendf(steps, ",\"scanIndex\":%d,\"top\":%d,\"capacity\":%d,\"token\":",
               scanIndex, stack->top, stack->maxSize);
    jb_append_json_str(steps, token != NULL ? token : "");
    jb_append(steps, ",\"output\":");
    jb_append_json_str(steps, outputText != NULL ? outputText : "");
    jb_appendf(steps, ",\"variables\":{\"top\":%d,\"maxSize\":%d,\"scanIndex\":%d,\"token\":",
               stack->top, stack->maxSize, scanIndex);
    jb_append_json_str(steps, token != NULL ? token : "");
    jb_append_char(steps, '}');

    jb_append(steps, ",\"stack\":[");
    for (int i = 0; i <= stack->top; ++i) {
        if (i > 0) {
            jb_append_char(steps, ',');
        }
        if (printAsChars) {
            char chStr[2];
            chStr[0] = (char)stack->stackArray[i];
            chStr[1] = '\0';
            jb_append_json_str(steps, chStr);
        } else {
            jb_appendf(steps, "%d", stack->stackArray[i]);
        }
    }
    jb_append(steps, "]}");
}

static void logExprStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *phase,
                        const char *operationTag, const char *explanation, int scanIndex,
                        const char *token, const ArrayStack *opStack,
                        const double *evalStack, int evalTop, const char *postfixText) {
    int currentTop = (strcmp(phase, "EVAL") == 0) ? evalTop : opStack->top;
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"phase\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, phase);
    jb_append(steps, ",\"action\":");
    jb_append_json_str(steps, operationTag);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, operationTag);
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_appendf(steps, ",\"scanIndex\":%d,\"token\":", scanIndex);
    jb_append_json_str(steps, token != NULL ? token : "");
    jb_append(steps, ",\"postfix\":");
    jb_append_json_str(steps, postfixText != NULL ? postfixText : "");
    jb_appendf(steps, ",\"top\":%d", currentTop);
    jb_appendf(steps, ",\"variables\":{\"top\":%d,\"scanIndex\":%d,\"phase\":", currentTop, scanIndex);
    jb_append_json_str(steps, phase);
    jb_append(steps, ",\"token\":");
    jb_append_json_str(steps, token != NULL ? token : "");
    jb_append_char(steps, '}');

    jb_append(steps, ",\"stack\":[");
    if (strcmp(phase, "EVAL") == 0) {
        for (int i = 0; i <= evalTop; ++i) {
            if (i > 0) {
                jb_append_char(steps, ',');
            }
            jb_appendf(steps, "\"%.4g\"", evalStack[i]);
        }
    } else {
        for (int i = 0; i <= opStack->top; ++i) {
            if (i > 0) {
                jb_append_char(steps, ',');
            }
            char opStr[2];
            opStr[0] = (char)opStack->stackArray[i];
            opStr[1] = '\0';
            jb_append_json_str(steps, opStr);
        }
    }
    jb_append(steps, "]}");
}

static void recordGanttBlock(JsonBuf *gantt, int *blockCount, const char *jobName,
                             const char *workerName, int startTime, int endTime) {
    if (*blockCount > 0) {
        jb_append_char(gantt, ',');
    }
    (*blockCount)++;
    jb_append(gantt, "{\"job\":");
    jb_append_json_str(gantt, jobName);
    jb_append(gantt, ",\"worker\":");
    jb_append_json_str(gantt, workerName);
    jb_appendf(gantt, ",\"start\":%d,\"end\":%d}", startTime, endTime);
}

/* =========================================================================
 * Section B: Core Queue Implementations (Linear, Circular, Deque, Priority)
 * ========================================================================= */

/*
 * Linear Queue (FIFO)
 * Core Idea: Elements enter at rear and leave from front in straight array order.
 * Time Complexity: Best O(1) | Average O(1) | Worst O(1) per enqueue/dequeue.
 * Real-World Analogy: A single-file ticket counter line.
 */
void lq_init(LinearQueue *queue, int maxSize) {
    if (maxSize > 0 && maxSize <= MAX_Q_CAP) {
        queue->maxSize = maxSize;
    } else {
        queue->maxSize = 8;
    }
    queue->front = -1;
    queue->rear = -1;
    for (int i = 0; i < MAX_Q_CAP; ++i) {
        queue->queueArray[i] = 0;
    }
}

int lq_is_empty(const LinearQueue *queue) {
    return (queue->front == -1) || (queue->front > queue->rear);
}

int lq_is_full(const LinearQueue *queue) {
    return queue->rear >= queue->maxSize - 1;
}

int lq_enqueue(LinearQueue *queue, int item) {
    if (lq_is_full(queue)) {
        return 0;
    }
    // Set front to 0 when inserting the very first element
    if (queue->front == -1) {
        queue->front = 0;
    }
    queue->rear = queue->rear + 1;
    queue->queueArray[queue->rear] = item;
    return 1;
}

int lq_dequeue(LinearQueue *queue, int *removedItem) {
    if (lq_is_empty(queue)) {
        return 0;
    }
    if (removedItem != NULL) {
        *removedItem = queue->queueArray[queue->front];
    }
    queue->front = queue->front + 1;
    // Reset pointers when the last element is removed
    if (queue->front > queue->rear) {
        queue->front = -1;
        queue->rear = -1;
    }
    return 1;
}

/*
 * Circular Queue
 * Core Idea: Uses modulo (%) arithmetic so rear wraps back to index 0 when free.
 * Time Complexity: Best O(1) | Average O(1) | Worst O(1) per operation.
 * Real-World Analogy: A circular merry-go-round of fixed seats.
 */
void cq_init(CircularQueue *queue, int maxSize) {
    if (maxSize > 0 && maxSize <= MAX_Q_CAP) {
        queue->maxSize = maxSize;
    } else {
        queue->maxSize = 6;
    }
    queue->front = -1;
    queue->rear = -1;
    queue->count = 0;
    for (int i = 0; i < MAX_Q_CAP; ++i) {
        queue->queueArray[i] = 0;
    }
}

int cq_is_empty(const CircularQueue *queue) {
    return queue->count == 0;
}

int cq_is_full(const CircularQueue *queue) {
    return queue->count == queue->maxSize;
}

int cq_enqueue(CircularQueue *queue, int item) {
    if (cq_is_full(queue)) {
        return 0;
    }
    if (queue->front == -1) {
        queue->front = 0;
    }
    // Wrap rear around to the beginning if it reaches the end
    queue->rear = (queue->rear + 1) % queue->maxSize;
    queue->queueArray[queue->rear] = item;
    queue->count = queue->count + 1;
    return 1;
}

int cq_dequeue(CircularQueue *queue, int *removedItem) {
    if (cq_is_empty(queue)) {
        return 0;
    }
    if (removedItem != NULL) {
        *removedItem = queue->queueArray[queue->front];
    }
    queue->count = queue->count - 1;
    if (queue->count == 0) {
        queue->front = -1;
        queue->rear = -1;
    } else {
        queue->front = (queue->front + 1) % queue->maxSize;
    }
    return 1;
}

/*
 * Double-Ended Queue (Deque)
 * Core Idea: Allows adding and removing elements from both front and rear ends.
 * Time Complexity: Best O(1) | Average O(1) | Worst O(1) per operation.
 * Real-World Analogy: A deck of cards where you can draw from top or bottom.
 */
void dq_init(Deque *deque, int maxSize) {
    if (maxSize > 0 && maxSize <= MAX_Q_CAP) {
        deque->maxSize = maxSize;
    } else {
        deque->maxSize = 6;
    }
    deque->front = -1;
    deque->rear = -1;
    deque->count = 0;
    for (int i = 0; i < MAX_Q_CAP; ++i) {
        deque->queueArray[i] = 0;
    }
}

int dq_is_empty(const Deque *deque) {
    return deque->count == 0;
}

int dq_is_full(const Deque *deque) {
    return deque->count == deque->maxSize;
}

int dq_insert_front(Deque *deque, int item) {
    if (dq_is_full(deque)) {
        return 0;
    }
    if (deque->count == 0) {
        deque->front = 0;
        deque->rear = 0;
    } else {
        // Move front backward circularly (add maxSize to avoid negative modulo)
        deque->front = (deque->front - 1 + deque->maxSize) % deque->maxSize;
    }
    deque->queueArray[deque->front] = item;
    deque->count = deque->count + 1;
    return 1;
}

int dq_insert_rear(Deque *deque, int item) {
    if (dq_is_full(deque)) {
        return 0;
    }
    if (deque->count == 0) {
        deque->front = 0;
        deque->rear = 0;
    } else {
        deque->rear = (deque->rear + 1) % deque->maxSize;
    }
    deque->queueArray[deque->rear] = item;
    deque->count = deque->count + 1;
    return 1;
}

int dq_delete_front(Deque *deque, int *removedItem) {
    if (dq_is_empty(deque)) {
        return 0;
    }
    if (removedItem != NULL) {
        *removedItem = deque->queueArray[deque->front];
    }
    deque->count = deque->count - 1;
    if (deque->count == 0) {
        deque->front = -1;
        deque->rear = -1;
    } else {
        deque->front = (deque->front + 1) % deque->maxSize;
    }
    return 1;
}

int dq_delete_rear(Deque *deque, int *removedItem) {
    if (dq_is_empty(deque)) {
        return 0;
    }
    if (removedItem != NULL) {
        *removedItem = deque->queueArray[deque->rear];
    }
    deque->count = deque->count - 1;
    if (deque->count == 0) {
        deque->front = -1;
        deque->rear = -1;
    } else {
        deque->rear = (deque->rear - 1 + deque->maxSize) % deque->maxSize;
    }
    return 1;
}

/*
 * Priority Queue (Ordered Array)
 * Core Idea: Keeps elements sorted by priority so the most urgent item is at index 0.
 * Time Complexity: Insert O(N) | Dequeue O(1) (shifted O(N)).
 * Real-World Analogy: A hospital emergency room treating critical patients first.
 */
void pq_init(PriorityQueue *pq, int maxSize) {
    if (maxSize > 0 && maxSize <= MAX_Q_CAP) {
        pq->maxSize = maxSize;
    } else {
        pq->maxSize = 8;
    }
    pq->size = 0;
}

int pq_is_empty(const PriorityQueue *pq) {
    return pq->size == 0;
}

int pq_is_full(const PriorityQueue *pq) {
    return pq->size >= pq->maxSize;
}

int pq_enqueue(PriorityQueue *pq, int item, int priority) {
    if (pq_is_full(pq)) {
        return 0;
    }
    // Shift lower-priority elements one step right to keep sorted order
    int pos = pq->size - 1;
    while (pos >= 0 && pq->queueArray[pos].priority > priority) {
        pq->queueArray[pos + 1] = pq->queueArray[pos];
        pos = pos - 1;
    }
    pq->queueArray[pos + 1].value = item;
    pq->queueArray[pos + 1].priority = priority;
    pq->size = pq->size + 1;
    return 1;
}

int pq_dequeue(PriorityQueue *pq, PqNode *removedNode) {
    if (pq_is_empty(pq)) {
        return 0;
    }
    if (removedNode != NULL) {
        *removedNode = pq->queueArray[0];
    }
    for (int i = 1; i < pq->size; ++i) {
        pq->queueArray[i - 1] = pq->queueArray[i];
    }
    pq->size = pq->size - 1;
    return 1;
}

/* =========================================================================
 * Section C: Array-Based Stack Implementation
 * ========================================================================= */

/*
 * Array Stack (LIFO)
 * Core Idea: Elements are added and removed only from one end called 'top'.
 * Time Complexity: Push O(1) | Pop O(1) | Peek O(1).
 * Real-World Analogy: A stack of cafeteria plates — last plate on, first plate off.
 */
void stack_init(ArrayStack *stack, int maxSize) {
    if (maxSize > 0 && maxSize <= MAX_STACK_CAP) {
        stack->maxSize = maxSize;
    } else {
        stack->maxSize = 16;
    }
    stack->top = -1;
    for (int i = 0; i < MAX_STACK_CAP; ++i) {
        stack->stackArray[i] = 0;
    }
}

int stack_is_empty(const ArrayStack *stack) {
    return stack->top == -1;
}

int stack_is_full(const ArrayStack *stack) {
    return stack->top >= stack->maxSize - 1;
}

int stack_push(ArrayStack *stack, int item) {
    if (stack_is_full(stack)) {
        return 0;
    }
    stack->top = stack->top + 1;
    stack->stackArray[stack->top] = item;
    return 1;
}

int stack_pop(ArrayStack *stack, int *poppedItem) {
    if (stack_is_empty(stack)) {
        return 0;
    }
    if (poppedItem != NULL) {
        *poppedItem = stack->stackArray[stack->top];
    }
    stack->top = stack->top - 1;
    return 1;
}

int stack_peek(const ArrayStack *stack, int *topItem) {
    if (stack_is_empty(stack)) {
        return 0;
    }
    if (topItem != NULL) {
        *topItem = stack->stackArray[stack->top];
    }
    return 1;
}

/* =========================================================================
 * Section D: Queue Operations Runner
 * ========================================================================= */

static void copyLinearSlots(const LinearQueue *queue, int *slots, int *occupied) {
    for (int i = 0; i < queue->maxSize; ++i) {
        if (!lq_is_empty(queue) && i >= queue->front && i <= queue->rear) {
            slots[i] = queue->queueArray[i];
            occupied[i] = 1;
        } else {
            slots[i] = 0;
            occupied[i] = 0;
        }
    }
}

static void copyCircularSlots(const int *queueArray, int front, int count, int maxSize,
                              int *slots, int *occupied) {
    for (int i = 0; i < maxSize; ++i) {
        slots[i] = 0;
        occupied[i] = 0;
    }
    for (int k = 0; k < count; ++k) {
        int slotIndex = (front + k) % maxSize;
        slots[slotIndex] = queueArray[slotIndex];
        occupied[slotIndex] = 1;
    }
}

static void copyPrioritySlots(const PriorityQueue *pq, int *slots, int *priorities, int *occupied) {
    for (int i = 0; i < pq->maxSize; ++i) {
        if (i < pq->size) {
            slots[i] = pq->queueArray[i].value;
            priorities[i] = pq->queueArray[i].priority;
            occupied[i] = 1;
        } else {
            slots[i] = 0;
            priorities[i] = 0;
            occupied[i] = 0;
        }
    }
}

void co1_run_queue_ops(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char queueType[32] = "circular";
    char opsBuffer[2048] = "ENQ 10,ENQ 20,ENQ 30,DEQ,ENQ 40";
    extract_kv_str(payload, "queue_type", queueType, sizeof(queueType));
    extract_kv_str(payload, "ops", opsBuffer, sizeof(opsBuffer));
    int maxSize = extract_kv_int(payload, "capacity", 6);
    if (maxSize < 2) maxSize = 2;
    if (maxSize > 16) maxSize = 16;

    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;

    int slots[MAX_Q_CAP];
    int occupied[MAX_Q_CAP];
    int priorities[MAX_Q_CAP];

    LinearQueue linearQueue;
    CircularQueue circularQueue;
    Deque deque;
    PriorityQueue priorityQueue;

    lq_init(&linearQueue, maxSize);
    cq_init(&circularQueue, maxSize);
    dq_init(&deque, maxSize);
    pq_init(&priorityQueue, maxSize);

    if (strcmp(queueType, "linear") == 0) {
        copyLinearSlots(&linearQueue, slots, occupied);
        logQueueStep(&steps, &stepCount, __LINE__, queueType, "INIT",
                     "Created empty Linear Queue (front = -1, rear = -1).",
                     slots, occupied, NULL, maxSize, linearQueue.front, linearQueue.rear, 0, -1);
    } else if (strcmp(queueType, "circular") == 0) {
        copyCircularSlots(circularQueue.queueArray, circularQueue.front, circularQueue.count, maxSize, slots, occupied);
        logQueueStep(&steps, &stepCount, __LINE__, queueType, "INIT",
                     "Created empty Circular Queue ready for wrap-around.",
                     slots, occupied, NULL, maxSize, circularQueue.front, circularQueue.rear, circularQueue.count, -1);
    } else if (strcmp(queueType, "deque") == 0) {
        copyCircularSlots(deque.queueArray, deque.front, deque.count, maxSize, slots, occupied);
        logQueueStep(&steps, &stepCount, __LINE__, queueType, "INIT",
                     "Created empty Double-Ended Queue (Deque).",
                     slots, occupied, NULL, maxSize, deque.front, deque.rear, deque.count, -1);
    } else {
        strcpy(queueType, "priority");
        copyPrioritySlots(&priorityQueue, slots, priorities, occupied);
        logQueueStep(&steps, &stepCount, __LINE__, queueType, "INIT",
                     "Created empty Priority Queue (smaller number = higher priority).",
                     slots, occupied, priorities, maxSize, -1, -1, 0, -1);
    }

    char *token = strtok(opsBuffer, ",;");
    while (token != NULL) {
        while (*token == ' ') {
            token++;
        }
        char command[32] = {0};
        int item = 0;
        int priority = 1;
        if (sscanf(token, "%31s %d:%d", command, &item, &priority) < 1) {
            token = strtok(NULL, ",;");
            continue;
        }
        char msg[160];

        if (strcmp(queueType, "linear") == 0) {
            if (strcmp(command, "ENQ") == 0) {
                int success = lq_enqueue(&linearQueue, item);
                int count = lq_is_empty(&linearQueue) ? 0 : (linearQueue.rear - linearQueue.front + 1);
                copyLinearSlots(&linearQueue, slots, occupied);
                if (success) {
                    snprintf(msg, sizeof(msg), "Enqueued %d at rear = %d.", item, linearQueue.rear);
                    logQueueStep(&steps, &stepCount, __LINE__, queueType, "ENQUEUE", msg,
                                 slots, occupied, NULL, maxSize, linearQueue.front, linearQueue.rear, count, linearQueue.rear);
                } else {
                    snprintf(msg, sizeof(msg), "Queue Overflow! No room to enqueue %d.", item);
                    logQueueStep(&steps, &stepCount, __LINE__, queueType, "OVERFLOW", msg,
                                 slots, occupied, NULL, maxSize, linearQueue.front, linearQueue.rear, count, -1);
                }
            } else if (strcmp(command, "DEQ") == 0) {
                int oldFront = linearQueue.front;
                int removedItem = 0;
                int success = lq_dequeue(&linearQueue, &removedItem);
                int count = lq_is_empty(&linearQueue) ? 0 : (linearQueue.rear - linearQueue.front + 1);
                copyLinearSlots(&linearQueue, slots, occupied);
                if (success) {
                    snprintf(msg, sizeof(msg), "Dequeued %d from front = %d.", removedItem, oldFront);
                    logQueueStep(&steps, &stepCount, __LINE__, queueType, "DEQUEUE", msg,
                                 slots, occupied, NULL, maxSize, linearQueue.front, linearQueue.rear, count, oldFront);
                } else {
                    logQueueStep(&steps, &stepCount, __LINE__, queueType, "UNDERFLOW",
                                 "Queue Underflow! Queue is already empty.",
                                 slots, occupied, NULL, maxSize, linearQueue.front, linearQueue.rear, count, -1);
                }
            }
        } else if (strcmp(queueType, "circular") == 0) {
            if (strcmp(command, "ENQ") == 0) {
                int success = cq_enqueue(&circularQueue, item);
                copyCircularSlots(circularQueue.queueArray, circularQueue.front, circularQueue.count, maxSize, slots, occupied);
                if (success) {
                    snprintf(msg, sizeof(msg), "Enqueued %d at circular rear = %d.", item, circularQueue.rear);
                    logQueueStep(&steps, &stepCount, __LINE__, queueType, "ENQUEUE", msg,
                                 slots, occupied, NULL, maxSize, circularQueue.front, circularQueue.rear, circularQueue.count, circularQueue.rear);
                } else {
                    snprintf(msg, sizeof(msg), "Circular Queue is full! Cannot add %d.", item);
                    logQueueStep(&steps, &stepCount, __LINE__, queueType, "OVERFLOW", msg,
                                 slots, occupied, NULL, maxSize, circularQueue.front, circularQueue.rear, circularQueue.count, -1);
                }
            } else if (strcmp(command, "DEQ") == 0) {
                int oldFront = circularQueue.front;
                int removedItem = 0;
                int success = cq_dequeue(&circularQueue, &removedItem);
                copyCircularSlots(circularQueue.queueArray, circularQueue.front, circularQueue.count, maxSize, slots, occupied);
                if (success) {
                    snprintf(msg, sizeof(msg), "Dequeued %d from front = %d (new front = %d).", removedItem, oldFront, circularQueue.front);
                    logQueueStep(&steps, &stepCount, __LINE__, queueType, "DEQUEUE", msg,
                                 slots, occupied, NULL, maxSize, circularQueue.front, circularQueue.rear, circularQueue.count, oldFront);
                } else {
                    logQueueStep(&steps, &stepCount, __LINE__, queueType, "UNDERFLOW",
                                 "Circular Queue is empty!",
                                 slots, occupied, NULL, maxSize, circularQueue.front, circularQueue.rear, circularQueue.count, -1);
                }
            }
        } else if (strcmp(queueType, "deque") == 0) {
            int removedItem = 0;
            if (strcmp(command, "IF") == 0 || strcmp(command, "ENQ_FRONT") == 0) {
                int success = dq_insert_front(&deque, item);
                copyCircularSlots(deque.queueArray, deque.front, deque.count, maxSize, slots, occupied);
                snprintf(msg, sizeof(msg), success ? "Inserted %d at FRONT = %d." : "Deque is full!", item, deque.front);
                logQueueStep(&steps, &stepCount, __LINE__, queueType, success ? "INSERT_FRONT" : "OVERFLOW", msg,
                             slots, occupied, NULL, maxSize, deque.front, deque.rear, deque.count, success ? deque.front : -1);
            } else if (strcmp(command, "IR") == 0 || strcmp(command, "ENQ") == 0 || strcmp(command, "ENQ_REAR") == 0) {
                int success = dq_insert_rear(&deque, item);
                copyCircularSlots(deque.queueArray, deque.front, deque.count, maxSize, slots, occupied);
                snprintf(msg, sizeof(msg), success ? "Inserted %d at REAR = %d." : "Deque is full!", item, deque.rear);
                logQueueStep(&steps, &stepCount, __LINE__, queueType, success ? "INSERT_REAR" : "OVERFLOW", msg,
                             slots, occupied, NULL, maxSize, deque.front, deque.rear, deque.count, success ? deque.rear : -1);
            } else if (strcmp(command, "DF") == 0 || strcmp(command, "DEQ") == 0 || strcmp(command, "DEQ_FRONT") == 0) {
                int oldFront = deque.front;
                int success = dq_delete_front(&deque, &removedItem);
                copyCircularSlots(deque.queueArray, deque.front, deque.count, maxSize, slots, occupied);
                snprintf(msg, sizeof(msg), success ? "Removed %d from FRONT = %d." : "Deque is empty!", removedItem, oldFront);
                logQueueStep(&steps, &stepCount, __LINE__, queueType, success ? "DELETE_FRONT" : "UNDERFLOW", msg,
                             slots, occupied, NULL, maxSize, deque.front, deque.rear, deque.count, success ? oldFront : -1);
            } else if (strcmp(command, "DR") == 0 || strcmp(command, "DEQ_REAR") == 0) {
                int oldRear = deque.rear;
                int success = dq_delete_rear(&deque, &removedItem);
                copyCircularSlots(deque.queueArray, deque.front, deque.count, maxSize, slots, occupied);
                snprintf(msg, sizeof(msg), success ? "Removed %d from REAR = %d." : "Deque is empty!", removedItem, oldRear);
                logQueueStep(&steps, &stepCount, __LINE__, queueType, success ? "DELETE_REAR" : "UNDERFLOW", msg,
                             slots, occupied, NULL, maxSize, deque.front, deque.rear, deque.count, success ? oldRear : -1);
            }
        } else {
            if (strcmp(command, "ENQ") == 0) {
                int success = pq_enqueue(&priorityQueue, item, priority);
                copyPrioritySlots(&priorityQueue, slots, priorities, occupied);
                int frontIdx = (priorityQueue.size > 0) ? 0 : -1;
                snprintf(msg, sizeof(msg), success ? "Inserted %d with priority %d." : "Priority Queue is full!", item, priority);
                logQueueStep(&steps, &stepCount, __LINE__, queueType, success ? "ENQUEUE" : "OVERFLOW", msg,
                             slots, occupied, priorities, maxSize, frontIdx, priorityQueue.size - 1, priorityQueue.size, -1);
            } else if (strcmp(command, "DEQ") == 0) {
                PqNode removedNode = {0, 0};
                int success = pq_dequeue(&priorityQueue, &removedNode);
                copyPrioritySlots(&priorityQueue, slots, priorities, occupied);
                int frontIdx = (priorityQueue.size > 0) ? 0 : -1;
                snprintf(msg, sizeof(msg), success ? "Dequeued highest-priority %d (priority %d)." : "Priority Queue is empty!",
                         removedNode.value, removedNode.priority);
                logQueueStep(&steps, &stepCount, __LINE__, queueType, success ? "DEQUEUE" : "UNDERFLOW", msg,
                             slots, occupied, priorities, maxSize, frontIdx, priorityQueue.size - 1, priorityQueue.size, 0);
            }
        }
        token = strtok(NULL, ",;");
    }

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co1_stack_queue\",\"op\":\"queue_ops\",\"queueType\":");
    jb_append_json_str(out, queueType);
    jb_appendf(out, ",\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[", elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");
    jb_free(&steps);
}

/* =========================================================================
 * Section E: CPU / Job Scheduling Simulator
 * ========================================================================= */

static int parseJobList(const char *inputStr, SchedJob *jobs, int maxJobs) {
    if (inputStr == NULL || *inputStr == '\0') {
        return 0;
    }
    char copy[1024];
    snprintf(copy, sizeof(copy), "%s", inputStr);

    int count = 0;
    char *token = strtok(copy, ",;");
    while (token != NULL && count < maxJobs) {
        while (*token == ' ') {
            token++;
        }
        SchedJob job;
        memset(&job, 0, sizeof(job));
        job.id = count + 1;
        int parsedFields = sscanf(token, "%15[^:]:%d:%d:%d:%d",
                                  job.name, &job.arrival, &job.burst, &job.priority, &job.urgent);
        if (parsedFields >= 3) {
            if (parsedFields < 4) job.priority = 1;
            if (parsedFields < 5) job.urgent = (job.priority <= 1) ? 1 : 0;
            if (job.burst < 1) job.burst = 1;
            job.remaining = job.burst;
            jobs[count++] = job;
        }
        token = strtok(NULL, ",;");
    }
    return count;
}

/*
 * First-Come, First-Served (FCFS) Scheduling via Linear Queue
 * Core Idea: Runs each job to completion in the exact order it arrives.
 * Time Complexity: O(N) scheduling steps.
 * Real-World Analogy: A bank teller serving customers strictly by arrival order.
 */
static void runFcfsScheduling(SchedJob *jobs, int numJobs, JsonBuf *steps, int *stepCount,
                              JsonBuf *gantt, int *ganttCount) {
    LinearQueue readyQueue;
    lq_init(&readyQueue, MAX_Q_CAP);
    const char *queueLabels[MAX_Q_CAP];
    char msg[256];

    int completed = 0;
    int currentTime = 0;

    while (completed < numJobs) {
        for (int i = 0; i < numJobs; ++i) {
            if (!jobs[i].enqueued && jobs[i].arrival <= currentTime) {
                lq_enqueue(&readyQueue, i);
                jobs[i].enqueued = 1;
                int qLen = 0;
                for (int k = readyQueue.front; !lq_is_empty(&readyQueue) && k <= readyQueue.rear; ++k) {
                    queueLabels[qLen++] = jobs[readyQueue.queueArray[k]].name;
                }
                snprintf(msg, sizeof(msg), "t=%d: Job %.15s arrived and joined the Linear Queue.", currentTime, jobs[i].name);
                logScheduleStep(steps, stepCount, __LINE__, "fcfs", "ENQUEUE", msg, currentTime,
                                readyQueue.front, readyQueue.rear, queueLabels, qLen, jobs, numJobs, "IDLE");
            }
        }

        if (lq_is_empty(&readyQueue)) {
            recordGanttBlock(gantt, ganttCount, "IDLE", "CPU-1", currentTime, currentTime + 1);
            currentTime = currentTime + 1;
            continue;
        }

        int jobIndex = 0;
        lq_dequeue(&readyQueue, &jobIndex);
        int startTime = currentTime;
        int endTime = currentTime + jobs[jobIndex].burst;

        jobs[jobIndex].remaining = 0;
        jobs[jobIndex].completion = endTime;
        jobs[jobIndex].turnaround = endTime - jobs[jobIndex].arrival;
        jobs[jobIndex].waiting = jobs[jobIndex].turnaround - jobs[jobIndex].burst;
        completed = completed + 1;

        for (int tick = startTime + 1; tick <= endTime; ++tick) {
            for (int i = 0; i < numJobs; ++i) {
                if (!jobs[i].enqueued && jobs[i].arrival <= tick) {
                    lq_enqueue(&readyQueue, i);
                    jobs[i].enqueued = 1;
                }
            }
        }
        currentTime = endTime;
        recordGanttBlock(gantt, ganttCount, jobs[jobIndex].name, "CPU-1", startTime, endTime);

        int qLen = 0;
        for (int k = readyQueue.front; !lq_is_empty(&readyQueue) && k <= readyQueue.rear; ++k) {
            queueLabels[qLen++] = jobs[readyQueue.queueArray[k]].name;
        }
        snprintf(msg, sizeof(msg), "Ran %.15s from t=%d to t=%d (Wait=%d).",
                 jobs[jobIndex].name, startTime, endTime, jobs[jobIndex].waiting);
        logScheduleStep(steps, stepCount, __LINE__, "fcfs", "DISPATCH", msg, currentTime,
                        readyQueue.front, readyQueue.rear, queueLabels, qLen, jobs, numJobs, jobs[jobIndex].name);
    }
}

/*
 * Round Robin (RR) Scheduling via Circular Queue
 * Core Idea: Gives every waiting job a fair time slice (quantum), cycling via a Circular Queue.
 * Time Complexity: O(TotalBurst / Quantum) steps.
 * Real-World Analogy: Players taking equal 2-minute turns in a board game.
 */
static void runRoundRobinScheduling(SchedJob *jobs, int numJobs, int quantum, JsonBuf *steps,
                                    int *stepCount, JsonBuf *gantt, int *ganttCount) {
    CircularQueue readyQueue;
    cq_init(&readyQueue, MAX_Q_CAP);
    const char *queueLabels[MAX_Q_CAP];
    char msg[256];

    int completed = 0;
    int currentTime = 0;

    while (completed < numJobs) {
        for (int i = 0; i < numJobs; ++i) {
            if (!jobs[i].enqueued && jobs[i].arrival <= currentTime) {
                cq_enqueue(&readyQueue, i);
                jobs[i].enqueued = 1;
                int qLen = 0;
                for (int k = 0; k < readyQueue.count; ++k) {
                    int slot = (readyQueue.front + k) % readyQueue.maxSize;
                    queueLabels[qLen++] = jobs[readyQueue.queueArray[slot]].name;
                }
                snprintf(msg, sizeof(msg), "t=%d: Job %.15s arrived into Circular Queue.", currentTime, jobs[i].name);
                logScheduleStep(steps, stepCount, __LINE__, "rr", "ENQUEUE", msg, currentTime,
                                readyQueue.front, readyQueue.rear, queueLabels, qLen, jobs, numJobs, "IDLE");
            }
        }

        if (cq_is_empty(&readyQueue)) {
            recordGanttBlock(gantt, ganttCount, "IDLE", "CPU-1", currentTime, currentTime + 1);
            currentTime = currentTime + 1;
            continue;
        }

        int jobIndex = 0;
        cq_dequeue(&readyQueue, &jobIndex);
        int slice = (jobs[jobIndex].remaining < quantum) ? jobs[jobIndex].remaining : quantum;
        int startTime = currentTime;
        int endTime = currentTime + slice;
        jobs[jobIndex].remaining = jobs[jobIndex].remaining - slice;

        // Admit newly arrived jobs before re-queuing the preempted job
        for (int i = 0; i < numJobs; ++i) {
            if (!jobs[i].enqueued && jobs[i].arrival <= endTime) {
                cq_enqueue(&readyQueue, i);
                jobs[i].enqueued = 1;
            }
        }
        if (jobs[jobIndex].remaining > 0) {
            cq_enqueue(&readyQueue, jobIndex);
        } else {
            jobs[jobIndex].completion = endTime;
            jobs[jobIndex].turnaround = endTime - jobs[jobIndex].arrival;
            jobs[jobIndex].waiting = jobs[jobIndex].turnaround - jobs[jobIndex].burst;
            completed = completed + 1;
        }
        currentTime = endTime;
        recordGanttBlock(gantt, ganttCount, jobs[jobIndex].name, "CPU-1", startTime, endTime);

        int qLen = 0;
        for (int k = 0; k < readyQueue.count; ++k) {
            int slot = (readyQueue.front + k) % readyQueue.maxSize;
            queueLabels[qLen++] = jobs[readyQueue.queueArray[slot]].name;
        }
        if (jobs[jobIndex].remaining > 0) {
            snprintf(msg, sizeof(msg), "Ran %.15s [%d..%d], %d left -> moved back to rear=%d.",
                     jobs[jobIndex].name, startTime, endTime, jobs[jobIndex].remaining, readyQueue.rear);
            logScheduleStep(steps, stepCount, __LINE__, "rr", "PREEMPT", msg, currentTime,
                            readyQueue.front, readyQueue.rear, queueLabels, qLen, jobs, numJobs, jobs[jobIndex].name);
        } else {
            snprintf(msg, sizeof(msg), "Ran %.15s [%d..%d] -> finished!",
                     jobs[jobIndex].name, startTime, endTime);
            logScheduleStep(steps, stepCount, __LINE__, "rr", "COMPLETE", msg, currentTime,
                            readyQueue.front, readyQueue.rear, queueLabels, qLen, jobs, numJobs, jobs[jobIndex].name);
        }
    }
}

/*
 * Work-Stealing Scheduling via Deque
 * Core Idea: Urgent tasks enter at FRONT; normal tasks enter at REAR; idle workers steal from REAR.
 * Time Complexity: O(N) deque operations.
 * Real-World Analogy: A fast checkout helper pulling the last waiting shopper from the back of the line.
 */
static void runDequeStealScheduling(SchedJob *jobs, int numJobs, JsonBuf *steps,
                                    int *stepCount, JsonBuf *gantt, int *ganttCount) {
    Deque deque;
    dq_init(&deque, MAX_Q_CAP);
    const char *queueLabels[MAX_Q_CAP];
    char msg[256];

    int completed = 0;
    int currentTime = 0;

    while (completed < numJobs) {
        for (int i = 0; i < numJobs; ++i) {
            if (!jobs[i].enqueued && jobs[i].arrival <= currentTime) {
                if (jobs[i].urgent) {
                    dq_insert_front(&deque, i);
                } else {
                    dq_insert_rear(&deque, i);
                }
                jobs[i].enqueued = 1;
                int qLen = 0;
                for (int k = 0; k < deque.count; ++k) {
                    int slot = (deque.front + k) % deque.maxSize;
                    queueLabels[qLen++] = jobs[deque.queueArray[slot]].name;
                }
                snprintf(msg, sizeof(msg),
                         jobs[i].urgent ? "t=%d: Urgent %.15s inserted at FRONT." : "t=%d: Normal %.15s inserted at REAR.",
                         currentTime, jobs[i].name);
                logScheduleStep(steps, stepCount, __LINE__, "deque_steal",
                                jobs[i].urgent ? "INSERT_FRONT" : "INSERT_REAR", msg,
                                currentTime, deque.front, deque.rear, queueLabels, qLen, jobs, numJobs, "IDLE");
            }
        }

        if (dq_is_empty(&deque)) {
            recordGanttBlock(gantt, ganttCount, "IDLE", "CPU-1", currentTime, currentTime + 1);
            currentTime = currentTime + 1;
            continue;
        }

        int cpuJob = -1;
        int stolenJob = -1;
        dq_delete_front(&deque, &cpuJob);
        int didSteal = 0;
        if (!dq_is_empty(&deque)) {
            dq_delete_rear(&deque, &stolenJob);
            didSteal = 1;
        }

        int startTime = currentTime;
        int endCpu = startTime + jobs[cpuJob].burst;
        jobs[cpuJob].remaining = 0;
        jobs[cpuJob].completion = endCpu;
        jobs[cpuJob].turnaround = endCpu - jobs[cpuJob].arrival;
        jobs[cpuJob].waiting = jobs[cpuJob].turnaround - jobs[cpuJob].burst;
        completed = completed + 1;
        recordGanttBlock(gantt, ganttCount, jobs[cpuJob].name, "CPU-1 (Front)", startTime, endCpu);

        int maxEnd = endCpu;
        if (didSteal) {
            int endSteal = startTime + jobs[stolenJob].burst;
            jobs[stolenJob].remaining = 0;
            jobs[stolenJob].completion = endSteal;
            jobs[stolenJob].turnaround = endSteal - jobs[stolenJob].arrival;
            jobs[stolenJob].waiting = jobs[stolenJob].turnaround - jobs[stolenJob].burst;
            completed = completed + 1;
            if (endSteal > maxEnd) {
                maxEnd = endSteal;
            }
            recordGanttBlock(gantt, ganttCount, jobs[stolenJob].name, "Worker-2 (Steal Rear)", startTime, endSteal);
        }

        currentTime = maxEnd;
        for (int i = 0; i < numJobs; ++i) {
            if (!jobs[i].enqueued && jobs[i].arrival <= currentTime) {
                if (jobs[i].urgent) dq_insert_front(&deque, i);
                else dq_insert_rear(&deque, i);
                jobs[i].enqueued = 1;
            }
        }

        int qLen = 0;
        for (int k = 0; k < deque.count; ++k) {
            int slot = (deque.front + k) % deque.maxSize;
            queueLabels[qLen++] = jobs[deque.queueArray[slot]].name;
        }
        if (didSteal) {
            snprintf(msg, sizeof(msg), "CPU-1 took %.15s from FRONT; Worker-2 stole %.15s from REAR.",
                     jobs[cpuJob].name, jobs[stolenJob].name);
        } else {
            snprintf(msg, sizeof(msg), "CPU-1 ran %.15s from FRONT [%d..%d].",
                     jobs[cpuJob].name, startTime, endCpu);
        }
        logScheduleStep(steps, stepCount, __LINE__, "deque_steal", didSteal ? "WORK_STEAL" : "DELETE_FRONT",
                        msg, currentTime, deque.front, deque.rear, queueLabels, qLen, jobs, numJobs, jobs[cpuJob].name);
    }
}

/*
 * Priority / Shortest Job First (SJF) CPU Scheduling via Priority Queue
 * Core Idea: Always dispatches the waiting job with the smallest key (priority or burst time) first.
 * Time Complexity: O(N^2) with ordered-array Priority Queue.
 * Real-World Analogy: Boarding a plane or shortest-checkout express lane first.
 */
static void runPriorityScheduling(SchedJob *jobs, int numJobs, int useBurstAsKey, JsonBuf *steps,
                                  int *stepCount, JsonBuf *gantt, int *ganttCount) {
    PriorityQueue pq;
    pq_init(&pq, MAX_Q_CAP);
    const char *queueLabels[MAX_Q_CAP];
    char msg[256];
    const char *algoName = useBurstAsKey ? "sjf" : "priority";

    int completed = 0;
    int currentTime = 0;

    while (completed < numJobs) {
        for (int i = 0; i < numJobs; ++i) {
            if (!jobs[i].enqueued && jobs[i].arrival <= currentTime) {
                int keyVal = useBurstAsKey ? jobs[i].burst : jobs[i].priority;
                pq_enqueue(&pq, i, keyVal);
                jobs[i].enqueued = 1;
                int qLen = 0;
                for (int k = 0; k < pq.size; ++k) {
                    queueLabels[qLen++] = jobs[pq.queueArray[k].value].name;
                }
                snprintf(msg, sizeof(msg),
                         useBurstAsKey ? "t=%d: Job %.15s (burst=%d) added to SJF Priority Queue."
                                       : "t=%d: Job %.15s (priority=%d) added to Priority Queue.",
                         currentTime, jobs[i].name, keyVal);
                logScheduleStep(steps, stepCount, __LINE__, algoName, "ENQUEUE", msg, currentTime,
                                pq.size > 0 ? 0 : -1, pq.size - 1, queueLabels, qLen, jobs, numJobs, "IDLE");
            }
        }

        if (pq_is_empty(&pq)) {
            recordGanttBlock(gantt, ganttCount, "IDLE", "CPU-1", currentTime, currentTime + 1);
            currentTime = currentTime + 1;
            continue;
        }

        PqNode topNode;
        pq_dequeue(&pq, &topNode);
        int jobIndex = topNode.value;
        int startTime = currentTime;
        int endTime = currentTime + jobs[jobIndex].burst;

        jobs[jobIndex].remaining = 0;
        jobs[jobIndex].completion = endTime;
        jobs[jobIndex].turnaround = endTime - jobs[jobIndex].arrival;
        jobs[jobIndex].waiting = jobs[jobIndex].turnaround - jobs[jobIndex].burst;
        completed = completed + 1;
        currentTime = endTime;

        for (int i = 0; i < numJobs; ++i) {
            if (!jobs[i].enqueued && jobs[i].arrival <= currentTime) {
                int keyVal = useBurstAsKey ? jobs[i].burst : jobs[i].priority;
                pq_enqueue(&pq, i, keyVal);
                jobs[i].enqueued = 1;
            }
        }
        recordGanttBlock(gantt, ganttCount, jobs[jobIndex].name, "CPU-1", startTime, endTime);

        int qLen = 0;
        for (int k = 0; k < pq.size; ++k) {
            queueLabels[qLen++] = jobs[pq.queueArray[k].value].name;
        }
        snprintf(msg, sizeof(msg),
                 useBurstAsKey ? "Dispatched shortest job %.15s (burst=%d) [%d..%d]."
                               : "Dispatched highest-priority %.15s (prio=%d) [%d..%d].",
                 jobs[jobIndex].name, useBurstAsKey ? jobs[jobIndex].burst : jobs[jobIndex].priority,
                 startTime, endTime);
        logScheduleStep(steps, stepCount, __LINE__, algoName, "DISPATCH", msg, currentTime,
                        pq.size > 0 ? 0 : -1, pq.size - 1, queueLabels, qLen, jobs, numJobs, jobs[jobIndex].name);
    }
}

/*
 * Deque Scheduling (Shorter Burst at Front, Longer Burst at Rear)
 * Core Idea: Place shorter jobs at the front of the Deque and longer jobs at the rear, then dispatch from front.
 * Time Complexity: O(N) total deque operations.
 * Real-World Analogy: Express lane at front for small baskets, regular lane at rear for full carts.
 */
static void runDequeSjfScheduling(SchedJob *jobs, int numJobs, JsonBuf *steps,
                                  int *stepCount, JsonBuf *gantt, int *ganttCount) {
    Deque deque;
    dq_init(&deque, MAX_Q_CAP);
    const char *queueLabels[MAX_Q_CAP];
    char msg[256];

    int completed = 0;
    int currentTime = 0;

    while (completed < numJobs) {
        for (int i = 0; i < numJobs; ++i) {
            if (!jobs[i].enqueued && jobs[i].arrival <= currentTime) {
                int toFront = dq_is_empty(&deque) ||
                              (jobs[i].burst <= jobs[deque.queueArray[deque.front]].burst);
                if (toFront) {
                    dq_insert_front(&deque, i);
                } else {
                    dq_insert_rear(&deque, i);
                }
                jobs[i].enqueued = 1;
                int qLen = 0;
                for (int k = 0; k < deque.count; ++k) {
                    int slot = (deque.front + k) % deque.maxSize;
                    queueLabels[qLen++] = jobs[deque.queueArray[slot]].name;
                }
                snprintf(msg, sizeof(msg),
                         toFront ? "t=%d: %.15s (BT=%d) inserted at FRONT (shorter burst)."
                                 : "t=%d: %.15s (BT=%d) inserted at REAR (longer burst).",
                         currentTime, jobs[i].name, jobs[i].burst);
                logScheduleStep(steps, stepCount, __LINE__, "deque_sjf",
                                toFront ? "INSERT_FRONT" : "INSERT_REAR", msg,
                                currentTime, deque.front, deque.rear, queueLabels, qLen, jobs, numJobs, "IDLE");
            }
        }

        if (dq_is_empty(&deque)) {
            recordGanttBlock(gantt, ganttCount, "IDLE", "CPU-1", currentTime, currentTime + 1);
            currentTime = currentTime + 1;
            continue;
        }

        int cpuJob = -1;
        dq_delete_front(&deque, &cpuJob);

        int startTime = currentTime;
        int endTime = startTime + jobs[cpuJob].burst;
        jobs[cpuJob].remaining = 0;
        jobs[cpuJob].completion = endTime;
        jobs[cpuJob].turnaround = endTime - jobs[cpuJob].arrival;
        jobs[cpuJob].waiting = jobs[cpuJob].turnaround - jobs[cpuJob].burst;
        completed = completed + 1;
        currentTime = endTime;
        recordGanttBlock(gantt, ganttCount, jobs[cpuJob].name, "CPU-1 (Front)", startTime, endTime);

        for (int i = 0; i < numJobs; ++i) {
            if (!jobs[i].enqueued && jobs[i].arrival <= currentTime) {
                int toFront = dq_is_empty(&deque) ||
                              (jobs[i].burst <= jobs[deque.queueArray[deque.front]].burst);
                if (toFront) dq_insert_front(&deque, i);
                else dq_insert_rear(&deque, i);
                jobs[i].enqueued = 1;
            }
        }

        int qLen = 0;
        for (int k = 0; k < deque.count; ++k) {
            int slot = (deque.front + k) % deque.maxSize;
            queueLabels[qLen++] = jobs[deque.queueArray[slot]].name;
        }
        snprintf(msg, sizeof(msg), "Executed %.15s (BT=%d) from FRONT [%d..%d].",
                 jobs[cpuJob].name, jobs[cpuJob].burst, startTime, endTime);
        logScheduleStep(steps, stepCount, __LINE__, "deque_sjf", "DELETE_FRONT",
                        msg, currentTime, deque.front, deque.rear, queueLabels, qLen, jobs, numJobs, jobs[cpuJob].name);
    }
}

void co1_run_schedule(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char algo[32] = "rr";
    char jobsStr[1024] = "P1:0:8:2:0,P2:1:2:1:1,P3:2:1:3:0,P4:3:2:2:0";
    extract_kv_str(payload, "algo", algo, sizeof(algo));
    extract_kv_str(payload, "jobs", jobsStr, sizeof(jobsStr));
    int quantum = extract_kv_int(payload, "quantum", 2);
    if (quantum < 1) {
        quantum = 1;
    }

    SchedJob jobs[MAX_JOBS];
    int numJobs = parseJobList(jobsStr, jobs, MAX_JOBS);
    if (numJobs == 0) {
        numJobs = parseJobList("P1:0:5:2,P2:1:2:1,P3:2:2:3", jobs, MAX_JOBS);
    }

    JsonBuf steps;
    JsonBuf gantt;
    jb_init(&steps);
    jb_init(&gantt);
    int stepCount = 0;
    int ganttCount = 0;

    if (strcmp(algo, "fcfs") == 0) {
        runFcfsScheduling(jobs, numJobs, &steps, &stepCount, &gantt, &ganttCount);
    } else if (strcmp(algo, "rr") == 0) {
        runRoundRobinScheduling(jobs, numJobs, quantum, &steps, &stepCount, &gantt, &ganttCount);
    } else if (strcmp(algo, "deque_steal") == 0) {
        runDequeStealScheduling(jobs, numJobs, &steps, &stepCount, &gantt, &ganttCount);
    } else if (strcmp(algo, "deque_sjf") == 0) {
        runDequeSjfScheduling(jobs, numJobs, &steps, &stepCount, &gantt, &ganttCount);
    } else if (strcmp(algo, "sjf") == 0) {
        runPriorityScheduling(jobs, numJobs, 1, &steps, &stepCount, &gantt, &ganttCount);
    } else {
        strcpy(algo, "priority");
        runPriorityScheduling(jobs, numJobs, 0, &steps, &stepCount, &gantt, &ganttCount);
    }

    double totalWait = 0.0;
    double totalTurnaround = 0.0;
    for (int i = 0; i < numJobs; ++i) {
        totalWait += jobs[i].waiting;
        totalTurnaround += jobs[i].turnaround;
    }
    double avgWait = (numJobs > 0) ? (totalWait / numJobs) : 0.0;
    double avgTurnaround = (numJobs > 0) ? (totalTurnaround / numJobs) : 0.0;

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co1_stack_queue\",\"op\":\"schedule\",\"algo\":");
    jb_append_json_str(out, algo);
    jb_appendf(out, ",\"quantum\":%d,\"avg_waiting_time\":%.2f,\"avg_turnaround_time\":%.2f,\"time_us\":%.3f,\"clock_ms\":%.4f",
               quantum, avgWait, avgTurnaround, elapsedUs, clockMs);
    jb_append(out, ",\"gantt\":[");
    jb_append(out, gantt.data);
    jb_append(out, "],\"metrics\":[");
    for (int i = 0; i < numJobs; ++i) {
        if (i > 0) jb_append_char(out, ',');
        jb_append(out, "{\"name\":");
        jb_append_json_str(out, jobs[i].name);
        jb_appendf(out, ",\"arrival\":%d,\"burst\":%d,\"priority\":%d,\"urgent\":%s,\"completion\":%d,\"turnaround\":%d,\"waiting\":%d}",
                   jobs[i].arrival, jobs[i].burst, jobs[i].priority,
                   jobs[i].urgent ? "true" : "false",
                   jobs[i].completion, jobs[i].turnaround, jobs[i].waiting);
    }
    jb_append(out, "],\"steps\":[");
    jb_append(out, steps.data);
    jb_append(out, "]}");

    jb_free(&steps);
    jb_free(&gantt);
}

/* =========================================================================
 * Section F: Stack Applications (Reversal, Delimiters, Infix/Postfix)
 * ========================================================================= */

void co1_run_stack_ops(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char opsBuffer[2048] = "PUSH 15,PUSH 28,PEEK,PUSH 42,POP,PUSH 99";
    extract_kv_str(payload, "ops", opsBuffer, sizeof(opsBuffer));
    int maxSize = extract_kv_int(payload, "capacity", 8);
    if (maxSize < 2) maxSize = 2;
    if (maxSize > 32) maxSize = 32;

    ArrayStack stack;
    stack_init(&stack, maxSize);
    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;

    logStackStep(&steps, &stepCount, __LINE__, "INIT",
                 "Created empty ArrayStack (top = -1).", -1, "", &stack, 0, "");

    char *token = strtok(opsBuffer, ",;");
    while (token != NULL) {
        while (*token == ' ') {
            token++;
        }
        char command[32] = {0};
        int item = 0;
        sscanf(token, "%31s %d", command, &item);

        char msg[128];
        char tokCopy[32];
        snprintf(tokCopy, sizeof(tokCopy), "%s", token);

        if (strcmp(command, "PUSH") == 0) {
            int ok = stack_push(&stack, item);
            snprintf(msg, sizeof(msg), ok ? "Pushed %d onto stack (top = %d)." : "Stack Overflow! Stack is full.", item, stack.top);
            logStackStep(&steps, &stepCount, __LINE__, ok ? "PUSH" : "OVERFLOW", msg, -1, tokCopy, &stack, 0, "");
        } else if (strcmp(command, "POP") == 0) {
            int poppedItem = 0;
            int ok = stack_pop(&stack, &poppedItem);
            snprintf(msg, sizeof(msg), ok ? "Popped %d from top (new top = %d)." : "Stack Underflow! Stack is empty.", poppedItem, stack.top);
            logStackStep(&steps, &stepCount, __LINE__, ok ? "POP" : "UNDERFLOW", msg, -1, tokCopy, &stack, 0, "");
        } else if (strcmp(command, "PEEK") == 0) {
            int topItem = 0;
            int ok = stack_peek(&stack, &topItem);
            snprintf(msg, sizeof(msg), ok ? "Peeked top element = %d." : "Stack is empty!", topItem);
            logStackStep(&steps, &stepCount, __LINE__, ok ? "PEEK" : "EMPTY", msg, -1, tokCopy, &stack, 0, "");
        }
        token = strtok(NULL, ",;");
    }

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co1_stack_queue\",\"op\":\"stack_ops\",\"complexity\":{\"push\":\"O(1)\",\"pop\":\"O(1)\",\"peek\":\"O(1)\",\"space\":\"O(N)\"}");
    jb_appendf(out, ",\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[", elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");
    jb_free(&steps);
}

/*
 * String Reversal using Stack
 * Core Idea: Push all characters onto a stack, then pop them out in reverse order.
 * Time Complexity: Best O(N) | Average O(N) | Worst O(N).
 * Real-World Analogy: Stacking letter tiles one by one and lifting them from the top.
 */
void co1_run_reverse(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char input[256] = "LEARNDSA";
    extract_kv_str(payload, "input", input, sizeof(input));
    int length = (int)strlen(input);
    if (length > MAX_STACK_CAP - 1) {
        length = MAX_STACK_CAP - 1;
    }

    ArrayStack stack;
    stack_init(&stack, length > 0 ? length : 8);
    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;

    char reversed[256] = {0};
    int revLen = 0;
    char msg[128];

    logStackStep(&steps, &stepCount, __LINE__, "INIT",
                 "Ready to push each character onto the stack.", -1, "", &stack, 1, reversed);

    // Phase 1: Push every character left-to-right
    for (int i = 0; i < length; ++i) {
        char ch = input[i];
        char chStr[2] = {ch, '\0'};
        stack_push(&stack, (unsigned char)ch);
        snprintf(msg, sizeof(msg), "Pushed '%c' onto stack (top = %d).", ch, stack.top);
        logStackStep(&steps, &stepCount, __LINE__, "PUSH", msg, i, chStr, &stack, 1, reversed);
    }

    // Phase 2: Pop every character to build reversed string
    while (!stack_is_empty(&stack)) {
        int poppedCode = 0;
        stack_pop(&stack, &poppedCode);
        char ch = (char)poppedCode;
        char chStr[2] = {ch, '\0'};
        reversed[revLen++] = ch;
        reversed[revLen] = '\0';
        snprintf(msg, sizeof(msg), "Popped '%c' and appended to reversed output.", ch);
        logStackStep(&steps, &stepCount, __LINE__, "POP", msg, -1, chStr, &stack, 1, reversed);
    }

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co1_stack_queue\",\"op\":\"reverse\",\"input\":");
    jb_append_json_str(out, input);
    jb_append(out, ",\"result\":");
    jb_append_json_str(out, reversed);
    jb_append(out, ",\"complexity\":{\"time\":\"O(N)\",\"space\":\"O(N)\"}");
    jb_appendf(out, ",\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[", elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");
    jb_free(&steps);
}

static int isMatchingPair(char openCh, char closeCh) {
    if (openCh == '(' && closeCh == ')') return 1;
    if (openCh == '{' && closeCh == '}') return 1;
    if (openCh == '[' && closeCh == ']') return 1;
    return 0;
}

/*
 * Balanced Delimiter / Parenthesis Checking
 * Core Idea: Push opening brackets; when a closing bracket appears, pop and check if it matches.
 * Time Complexity: Best O(N) | Average O(N) | Worst O(N).
 * Real-World Analogy: Nesting Russian dolls — the last doll opened must be closed first.
 */
void co1_run_delimiters(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char input[256] = "{[a + b] * (c - d)}";
    extract_kv_str(payload, "input", input, sizeof(input));
    int length = (int)strlen(input);

    ArrayStack stack;
    stack_init(&stack, MAX_STACK_CAP);
    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;

    int isBalanced = 1;
    int errorIndex = -1;
    char reason[160] = "All brackets and delimiters are balanced.";
    char msg[160];

    logStackStep(&steps, &stepCount, __LINE__, "INIT",
                 "Scanning expression for matching (), {}, [] brackets.", -1, "", &stack, 1, "SCANNING");

    for (int i = 0; i < length; ++i) {
        char ch = input[i];
        char chStr[2] = {ch, '\0'};

        if (ch == '(' || ch == '{' || ch == '[') {
            stack_push(&stack, (unsigned char)ch);
            snprintf(msg, sizeof(msg), "Opening bracket '%c' at index %d -> push onto stack.", ch, i);
            logStackStep(&steps, &stepCount, __LINE__, "PUSH", msg, i, chStr, &stack, 1, "VALID");
        } else if (ch == ')' || ch == '}' || ch == ']') {
            if (stack_is_empty(&stack)) {
                isBalanced = 0;
                errorIndex = i;
                snprintf(reason, sizeof(reason), "Extra closing '%c' at index %d with empty stack.", ch, i);
                logStackStep(&steps, &stepCount, __LINE__, "MISMATCH", reason, i, chStr, &stack, 1, "UNBALANCED");
                break;
            }
            int poppedCode = 0;
            stack_pop(&stack, &poppedCode);
            char topBracket = (char)poppedCode;
            if (!isMatchingPair(topBracket, ch)) {
                isBalanced = 0;
                errorIndex = i;
                snprintf(reason, sizeof(reason), "Mismatch at index %d: '%c' does not close '%c'.", i, ch, topBracket);
                logStackStep(&steps, &stepCount, __LINE__, "MISMATCH", reason, i, chStr, &stack, 1, "UNBALANCED");
                break;
            }
            snprintf(msg, sizeof(msg), "Matched '%c' with '%c' -> popped cleanly.", topBracket, ch);
            logStackStep(&steps, &stepCount, __LINE__, "POP", msg, i, chStr, &stack, 1, "VALID");
        } else {
            snprintf(msg, sizeof(msg), "Skipped character '%c' (not a bracket).", ch);
            logStackStep(&steps, &stepCount, __LINE__, "SKIP", msg, i, chStr, &stack, 1, "VALID");
        }
    }

    if (isBalanced && !stack_is_empty(&stack)) {
        isBalanced = 0;
        errorIndex = length;
        snprintf(reason, sizeof(reason), "Unclosed opening bracket(s) left on the stack.");
        logStackStep(&steps, &stepCount, __LINE__, "MISMATCH", reason, length - 1, "", &stack, 1, "UNBALANCED");
    } else if (isBalanced) {
        logStackStep(&steps, &stepCount, __LINE__, "FOUND", reason, length - 1, "", &stack, 1, "BALANCED");
    }

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co1_stack_queue\",\"op\":\"delimiters\",\"input\":");
    jb_append_json_str(out, input);
    jb_appendf(out, ",\"balanced\":%s,\"errorIndex\":%d,\"reason\":", isBalanced ? "true" : "false", errorIndex);
    jb_append_json_str(out, reason);
    jb_append(out, ",\"complexity\":{\"time\":\"O(N)\",\"space\":\"O(N)\"}");
    jb_appendf(out, ",\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[", elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");
    jb_free(&steps);
}

static int getOperatorPrecedence(char op) {
    if (op == '^') return 3;
    if (op == '*' || op == '/' || op == '%') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;
}

static int isOperator(char ch) {
    return ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '%' || ch == '^';
}

/*
 * Postfix Expression Evaluation using Stack
 * Core Idea: Push numbers; when an operator appears, pop two operands, compute, and push result.
 * Time Complexity: Best O(N) | Average O(N) | Worst O(N).
 * Real-World Analogy: A Reverse Polish calculator solving operations immediately as operators arrive.
 */
static int evaluatePostfix(const char *postfixExpr, JsonBuf *steps, int *stepCount,
                           double *resultOut, int *hasVariablesOut) {
    double evalStack[MAX_STACK_CAP];
    int evalTop = -1;
    *hasVariablesOut = 0;

    char copy[1024];
    int hasSpaces = (strchr(postfixExpr, ' ') != NULL);
    int outIdx = 0;
    if (hasSpaces) {
        snprintf(copy, sizeof(copy), "%s", postfixExpr);
    } else {
        for (int i = 0; postfixExpr[i] != '\0' && outIdx < (int)sizeof(copy) - 3; ++i) {
            if (outIdx > 0) copy[outIdx++] = ' ';
            copy[outIdx++] = postfixExpr[i];
        }
        copy[outIdx] = '\0';
    }

    ArrayStack emptyOpStack;
    stack_init(&emptyOpStack, 8);

    char *token = strtok(copy, " ");
    int tokenIndex = 0;
    while (token != NULL) {
        if (isalpha((unsigned char)token[0])) {
            *hasVariablesOut = 1;
            return 0;
        }
        if (isdigit((unsigned char)token[0]) || (token[0] == '-' && isdigit((unsigned char)token[1]))) {
            double num = atof(token);
            evalTop = evalTop + 1;
            evalStack[evalTop] = num;
            char msg[128];
            snprintf(msg, sizeof(msg), "Read number %s -> push %.4g onto evaluation stack.", token, num);
            logExprStep(steps, stepCount, __LINE__, "EVAL", "PUSH", msg,
                        tokenIndex, token, &emptyOpStack, evalStack, evalTop, postfixExpr);
        } else if (strlen(token) == 1 && isOperator(token[0])) {
            if (evalTop < 1) {
                return 0;
            }
            char op = token[0];
            double rightOperand = evalStack[evalTop--];
            double leftOperand = evalStack[evalTop--];
            double answer = 0.0;

            if (op == '+') answer = leftOperand + rightOperand;
            else if (op == '-') answer = leftOperand - rightOperand;
            else if (op == '*') answer = leftOperand * rightOperand;
            else if (op == '/') answer = (rightOperand != 0.0) ? (leftOperand / rightOperand) : 0.0;
            else if (op == '%') answer = ((long long)rightOperand != 0) ? (double)((long long)leftOperand % (long long)rightOperand) : 0.0;
            else if (op == '^') answer = pow(leftOperand, rightOperand);

            evalTop = evalTop + 1;
            evalStack[evalTop] = answer;
            char msg[160];
            snprintf(msg, sizeof(msg), "Popped %.4g and %.4g -> computed %.4g %c %.4g = %.4g.",
                     leftOperand, rightOperand, leftOperand, op, rightOperand, answer);
            logExprStep(steps, stepCount, __LINE__, "EVAL", "COMPARE", msg,
                        tokenIndex, token, &emptyOpStack, evalStack, evalTop, postfixExpr);
        }
        tokenIndex = tokenIndex + 1;
        token = strtok(NULL, " ");
    }

    if (evalTop == 0) {
        *resultOut = evalStack[0];
        return 1;
    }
    return 0;
}

/*
 * Infix-to-Postfix Conversion using Operator Stack
 * Core Idea: Operands go straight to output; operators wait on a stack according to precedence.
 * Time Complexity: Best O(N) | Average O(N) | Worst O(N).
 * Real-World Analogy: Holding lower-priority tasks in a tray until higher-priority ones finish.
 */
void co1_run_infix_postfix(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char expr[256] = "(3 + 4) * 5 - 6 / 2";
    extract_kv_str(payload, "input", expr, sizeof(expr));
    int length = (int)strlen(expr);

    ArrayStack opStack;
    stack_init(&opStack, MAX_STACK_CAP);
    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;

    char postfixOutput[1024] = {0};
    int postfixLen = 0;

    logExprStep(&steps, &stepCount, __LINE__, "CONVERT", "INIT",
                "Starting Infix to Postfix conversion using Operator Stack.",
                -1, "", &opStack, NULL, -1, postfixOutput);

    int i = 0;
    while (i < length) {
        char ch = expr[i];
        if (isspace((unsigned char)ch)) {
            i = i + 1;
            continue;
        }

        if (isalnum((unsigned char)ch)) {
            char operand[64] = {0};
            int opLen = 0;
            int startIndex = i;
            if (isdigit((unsigned char)ch)) {
                while (i < length && (isdigit((unsigned char)expr[i]) || expr[i] == '.')) {
                    if (opLen < 62) operand[opLen++] = expr[i];
                    i = i + 1;
                }
            } else {
                operand[opLen++] = expr[i++];
            }
            operand[opLen] = '\0';
            if (postfixLen > 0) postfixOutput[postfixLen++] = ' ';
            strcpy(postfixOutput + postfixLen, operand);
            postfixLen += opLen;

            char msg[160];
            snprintf(msg, sizeof(msg), "Operand '%s' goes directly to Postfix output.", operand);
            logExprStep(&steps, &stepCount, __LINE__, "CONVERT", "VISIT", msg,
                        startIndex, operand, &opStack, NULL, -1, postfixOutput);
        } else if (ch == '(') {
            stack_push(&opStack, '(');
            logExprStep(&steps, &stepCount, __LINE__, "CONVERT", "PUSH",
                        "Found '(' -> push onto Operator Stack as a marker.",
                        i, "(", &opStack, NULL, -1, postfixOutput);
            i = i + 1;
        } else if (ch == ')') {
            while (!stack_is_empty(&opStack)) {
                int topChar = 0;
                stack_pop(&opStack, &topChar);
                if ((char)topChar == '(') {
                    break;
                }
                if (postfixLen > 0) postfixOutput[postfixLen++] = ' ';
                postfixOutput[postfixLen++] = (char)topChar;
                postfixOutput[postfixLen] = '\0';
            }
            logExprStep(&steps, &stepCount, __LINE__, "CONVERT", "POP",
                        "Found ')' -> popped operators into Postfix until '('.",
                        i, ")", &opStack, NULL, -1, postfixOutput);
            i = i + 1;
        } else if (isOperator(ch)) {
            char tokStr[2] = {ch, '\0'};
            while (!stack_is_empty(&opStack)) {
                int topCode = 0;
                stack_peek(&opStack, &topCode);
                char topOp = (char)topCode;
                if (topOp == '(') {
                    break;
                }
                int precTop = getOperatorPrecedence(topOp);
                int precCurr = getOperatorPrecedence(ch);
                int shouldPop = (ch != '^' && precTop >= precCurr) || (ch == '^' && precTop > precCurr);
                if (!shouldPop) {
                    break;
                }
                stack_pop(&opStack, &topCode);
                if (postfixLen > 0) postfixOutput[postfixLen++] = ' ';
                postfixOutput[postfixLen++] = topOp;
                postfixOutput[postfixLen] = '\0';
            }
            stack_push(&opStack, (unsigned char)ch);
            char msg[160];
            snprintf(msg, sizeof(msg), "Operator '%c' (precedence %d): popped higher ops, pushed '%c'.",
                     ch, getOperatorPrecedence(ch), ch);
            logExprStep(&steps, &stepCount, __LINE__, "CONVERT", "PUSH", msg,
                        i, tokStr, &opStack, NULL, -1, postfixOutput);
            i = i + 1;
        } else {
            i = i + 1;
        }
    }

    while (!stack_is_empty(&opStack)) {
        int topCode = 0;
        stack_pop(&opStack, &topCode);
        if ((char)topCode != '(') {
            if (postfixLen > 0) postfixOutput[postfixLen++] = ' ';
            postfixOutput[postfixLen++] = (char)topCode;
            postfixOutput[postfixLen] = '\0';
        }
    }
    logExprStep(&steps, &stepCount, __LINE__, "CONVERT", "DONE",
                "Flushed remaining operators -> Postfix conversion complete.",
                length - 1, "", &opStack, NULL, -1, postfixOutput);

    double evalResult = 0.0;
    int hasVariables = 0;
    int evaluated = evaluatePostfix(postfixOutput, &steps, &stepCount, &evalResult, &hasVariables);

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co1_stack_queue\",\"op\":\"infix_postfix\",\"infix\":");
    jb_append_json_str(out, expr);
    jb_append(out, ",\"postfix\":");
    jb_append_json_str(out, postfixOutput);
    jb_appendf(out, ",\"evaluated\":%s,\"evalResult\":%.4f,\"hasVariables\":%s",
               evaluated ? "true" : "false", evalResult, hasVariables ? "true" : "false");
    jb_append(out, ",\"complexity\":{\"time\":\"O(N)\",\"space\":\"O(N)\"}");
    jb_appendf(out, ",\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[", elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");
    jb_free(&steps);
}

void co1_run_postfix_eval(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char expr[256] = "12 3 + 4 * 6 2 / -";
    extract_kv_str(payload, "input", expr, sizeof(expr));

    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;
    double result = 0.0;
    int hasVariables = 0;
    int ok = evaluatePostfix(expr, &steps, &stepCount, &result, &hasVariables);

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co1_stack_queue\",\"op\":\"postfix_eval\",\"postfix\":");
    jb_append_json_str(out, expr);
    jb_appendf(out, ",\"evaluated\":%s,\"evalResult\":%.4f,\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[",
               ok ? "true" : "false", result, elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");
    jb_free(&steps);
}

#ifndef NO_MAIN
int main(int argc, char **argv) {
    const char *op = cli_get_arg(argc, argv, "--op");
    if (op == NULL) {
        op = "schedule";
    }

    char *stdinBuf = NULL;
    const char *payload = cli_get_arg(argc, argv, "--payload");
    if (cli_has_flag(argc, argv, "--stdin")) {
        stdinBuf = read_stdin_all();
        payload = (stdinBuf != NULL) ? stdinBuf : "";
    } else if (payload == NULL) {
        payload = "";
    }

    JsonBuf out;
    jb_init(&out);

    if (strcmp(op, "queue_ops") == 0) {
        co1_run_queue_ops(payload, &out);
    } else if (strcmp(op, "schedule") == 0) {
        co1_run_schedule(payload, &out);
    } else if (strcmp(op, "stack_ops") == 0) {
        co1_run_stack_ops(payload, &out);
    } else if (strcmp(op, "reverse") == 0) {
        co1_run_reverse(payload, &out);
    } else if (strcmp(op, "delimiters") == 0) {
        co1_run_delimiters(payload, &out);
    } else if (strcmp(op, "infix_postfix") == 0) {
        co1_run_infix_postfix(payload, &out);
    } else if (strcmp(op, "postfix_eval") == 0) {
        co1_run_postfix_eval(payload, &out);
    } else {
        jb_append(&out, "{\"error\":\"Unknown op for co1_stack_queue\"}");
    }

    printf("%s\n", out.data);
    jb_free(&out);
    free(stdinBuf);
    return 0;
}
#endif
