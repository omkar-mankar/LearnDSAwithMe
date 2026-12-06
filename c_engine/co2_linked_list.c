#include "co2_linked_list.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================================
 * Section A: JSON Trace Logging Helpers (Separated from Core DSA Logic)
 * ========================================================================= */

static void formatAddress(const void *pointer, char *outBuf, size_t bufSize) {
    if (pointer == NULL) {
        snprintf(outBuf, bufSize, "NULL");
    } else {
        snprintf(outBuf, bufSize, "0x%llx", (unsigned long long)(uintptr_t)pointer);
    }
}

static const char *getSllTag(const char *action) {
    if (strncmp(action, "INSERT", 6) == 0) return "MALLOC";
    if (strncmp(action, "DELETE", 6) == 0) return "FREE";
    if (strcmp(action, "TRAVERSE_STEP") == 0 || strcmp(action, "SEARCH_STEP") == 0) return "COMPARE";
    if (strcmp(action, "SEARCH_FOUND") == 0) return "FOUND";
    if (strcmp(action, "TRAVERSE") == 0) return "VISIT";
    return action;
}

static void logSllStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *action,
                       const char *explanation, const SinglyLinkedList *list,
                       const SllNode *currentNode, const SllNode *prevNode,
                       const SllNode *highlightNode, const char *rewireNote,
                       int mallocCount, int freeCount) {
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    char headAddr[32], currAddr[32], prevAddr[32], hlAddr[32];
    formatAddress(list->head, headAddr, sizeof(headAddr));
    formatAddress(currentNode, currAddr, sizeof(currAddr));
    formatAddress(prevNode, prevAddr, sizeof(prevAddr));
    formatAddress(highlightNode, hlAddr, sizeof(hlAddr));

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"action\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, action);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, getSllTag(action));
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_appendf(steps, ",\"length\":%d,\"mallocCount\":%d,\"freeCount\":%d",
               list->length, mallocCount, freeCount);

    jb_append(steps, ",\"variables\":{\"head\":");
    jb_append_json_str(steps, headAddr);
    jb_append(steps, ",\"currentNode\":");
    jb_append_json_str(steps, currAddr);
    jb_append(steps, ",\"prevNode\":");
    jb_append_json_str(steps, prevAddr);
    jb_appendf(steps, ",\"length\":%d,\"mallocCount\":%d,\"freeCount\":%d}",
               list->length, mallocCount, freeCount);

    jb_append(steps, ",\"pointers\":{\"head\":");
    jb_append_json_str(steps, headAddr);
    jb_append(steps, ",\"curr\":");
    jb_append_json_str(steps, currAddr);
    jb_append(steps, ",\"prev\":");
    jb_append_json_str(steps, prevAddr);
    jb_append(steps, ",\"highlight\":");
    jb_append_json_str(steps, hlAddr);
    jb_appendf(steps, ",\"currId\":%d,\"prevId\":%d,\"highlightId\":%d}",
               currentNode != NULL ? currentNode->id : -1,
               prevNode != NULL ? prevNode->id : -1,
               highlightNode != NULL ? highlightNode->id : -1);
    jb_append(steps, ",\"rewire\":");
    jb_append_json_str(steps, rewireNote != NULL ? rewireNote : "");

    jb_append(steps, ",\"nodes\":[");
    const SllNode *node = list->head;
    int first = 1;
    while (node != NULL) {
        if (!first) {
            jb_append_char(steps, ',');
        }
        first = 0;
        char addr[32], nextAddr[32];
        formatAddress(node, addr, sizeof(addr));
        formatAddress(node->next, nextAddr, sizeof(nextAddr));
        jb_appendf(steps, "{\"id\":%d,\"data\":%d,\"addr\":", node->id, node->data);
        jb_append_json_str(steps, addr);
        jb_appendf(steps, ",\"nextId\":%d,\"nextAddr\":", node->next != NULL ? node->next->id : -1);
        jb_append_json_str(steps, nextAddr);
        jb_append_char(steps, '}');
        node = node->next;
    }
    jb_append(steps, "]}");
}

static void appendPolyNodesJson(JsonBuf *out, const PolyDLL *poly) {
    jb_append_char(out, '[');
    const PolyNode *node = poly->head;
    int first = 1;
    while (node != NULL) {
        if (!first) {
            jb_append_char(out, ',');
        }
        first = 0;
        char addr[32], prevAddr[32], nextAddr[32];
        formatAddress(node, addr, sizeof(addr));
        formatAddress(node->prev, prevAddr, sizeof(prevAddr));
        formatAddress(node->next, nextAddr, sizeof(nextAddr));
        jb_appendf(out, "{\"id\":%d,\"coeff\":%d,\"exp\":%d,\"addr\":", node->id, node->coeff, node->exp);
        jb_append_json_str(out, addr);
        jb_appendf(out, ",\"prevId\":%d,\"prevAddr\":", node->prev != NULL ? node->prev->id : -1);
        jb_append_json_str(out, prevAddr);
        jb_appendf(out, ",\"nextId\":%d,\"nextAddr\":", node->next != NULL ? node->next->id : -1);
        jb_append_json_str(out, nextAddr);
        jb_append_char(out, '}');
        node = node->next;
    }
    jb_append_char(out, ']');
}

static void logPolyStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *action,
                        const char *explanation, const PolyDLL *poly1, const PolyDLL *poly2,
                        const PolyDLL *resultPoly, int poly1NodeId, int poly2NodeId,
                        int resNodeId, double evalSum) {
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"action\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, action);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, action);
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_appendf(steps, ",\"activeIds\":{\"p1\":%d,\"p2\":%d,\"res\":%d},\"evalSum\":%.4f",
               poly1NodeId, poly2NodeId, resNodeId, evalSum);
    jb_appendf(steps, ",\"variables\":{\"p1Node\":%d,\"p2Node\":%d,\"resNode\":%d,\"p1Terms\":%d,\"p2Terms\":%d,\"resTerms\":%d,\"evalSum\":%.4f}",
               poly1NodeId, poly2NodeId, resNodeId, poly1->length, poly2->length, resultPoly->length, evalSum);

    jb_append(steps, ",\"poly1\":");
    appendPolyNodesJson(steps, poly1);
    jb_append(steps, ",\"poly2\":");
    appendPolyNodesJson(steps, poly2);
    jb_append(steps, ",\"result\":");
    appendPolyNodesJson(steps, resultPoly);
    jb_append_char(steps, '}');
}

/* =========================================================================
 * Section B: Singly Linked List Core Functions (malloc / free)
 * ========================================================================= */

void sll_init(SinglyLinkedList *list) {
    list->head = NULL;
    list->length = 0;
    list->next_id = 1;
}

/*
 * Create a New Singly Linked List Node
 * Core Idea: Allocates one node in heap memory with malloc() and initializes data & next.
 * Time Complexity: Best O(1) | Average O(1) | Worst O(1).
 * Real-World Analogy: Creating a brand-new train car before hooking it to the train.
 */
SllNode *sll_create_node(SinglyLinkedList *list, int data) {
    SllNode *newNode = (SllNode *)malloc(sizeof(SllNode));
    if (newNode == NULL) {
        return NULL;
    }
    newNode->id = list->next_id;
    list->next_id = list->next_id + 1;
    newNode->data = data;
    newNode->next = NULL;
    return newNode;
}

void sll_free_all(SinglyLinkedList *list) {
    SllNode *currentNode = list->head;
    while (currentNode != NULL) {
        SllNode *nextNode = currentNode->next;
        free(currentNode);
        currentNode = nextNode;
    }
    list->head = NULL;
    list->length = 0;
}

/*
 * Insert at Beginning of Singly Linked List
 * Core Idea: Points newNode->next to the old head, then makes newNode the new head.
 * Time Complexity: Best O(1) | Average O(1) | Worst O(1).
 * Real-World Analogy: Adding a new engine car at the very front of a train.
 */
static void insertAtBeginning(SinglyLinkedList *list, int value, JsonBuf *steps,
                              int *stepCount, int *mallocCount, int freeCount) {
    SllNode *newNode = sll_create_node(list, value);
    *mallocCount = *mallocCount + 1;

    // Step 1: Point newNode to current head before updating head
    newNode->next = list->head;
    // Step 2: Move head to point to newNode
    list->head = newNode;
    list->length = list->length + 1;

    char msg[160];
    snprintf(msg, sizeof(msg), "Allocated node(%d) with malloc() and inserted at head.", value);
    logSllStep(steps, stepCount, __LINE__, "INSERT_BEGIN", msg, list, newNode, NULL, newNode,
               "newNode->next = head; head = newNode", *mallocCount, freeCount);
}

/*
 * Insert at End of Singly Linked List
 * Core Idea: Walks from head to the last node (where next == NULL) and links newNode there.
 * Time Complexity: Best O(1) | Average O(N) | Worst O(N).
 * Real-World Analogy: Walking to the back of a queue and attaching one more person.
 */
static void insertAtEnd(SinglyLinkedList *list, int value, JsonBuf *steps,
                        int *stepCount, int *mallocCount, int freeCount) {
    SllNode *newNode = sll_create_node(list, value);
    *mallocCount = *mallocCount + 1;

    if (list->head == NULL) {
        list->head = newNode;
        list->length = list->length + 1;
        char msg[160];
        snprintf(msg, sizeof(msg), "List was empty -> node(%d) became head.", value);
        logSllStep(steps, stepCount, __LINE__, "INSERT_END", msg, list, newNode, NULL, newNode,
                   "head = newNode", *mallocCount, freeCount);
        return;
    }

    SllNode *currentNode = list->head;
    while (currentNode->next != NULL) {
        char msg[160];
        snprintf(msg, sizeof(msg), "Insert at End(%d): moving currentNode past %d.", value, currentNode->data);
        logSllStep(steps, stepCount, __LINE__, "TRAVERSE_STEP", msg, list, currentNode, NULL, NULL,
                   "currentNode = currentNode->next", *mallocCount, freeCount);
        currentNode = currentNode->next;
    }

    // Link last node to newNode
    currentNode->next = newNode;
    list->length = list->length + 1;

    char msg[160];
    snprintf(msg, sizeof(msg), "Linked newNode(%d) after tail node(%d).", value, currentNode->data);
    logSllStep(steps, stepCount, __LINE__, "INSERT_END", msg, list, newNode, currentNode, newNode,
               "currentNode->next = newNode", *mallocCount, freeCount);
}

/*
 * Insert at Specific Position (0-based)
 * Core Idea: Walks to node (position - 1), then splices newNode in between.
 * Time Complexity: Best O(1) | Average O(N) | Worst O(N).
 * Real-World Analogy: Unhooking two train cars in the middle and inserting a new car between them.
 */
static void insertAtPosition(SinglyLinkedList *list, int value, int position, JsonBuf *steps,
                             int *stepCount, int *mallocCount, int freeCount) {
    if (position <= 0 || list->head == NULL) {
        insertAtBeginning(list, value, steps, stepCount, mallocCount, freeCount);
        return;
    }

    SllNode *currentNode = list->head;
    int index = 0;
    while (currentNode->next != NULL && index < position - 1) {
        char msg[160];
        snprintf(msg, sizeof(msg), "Moving to index %d (data = %d) before inserting %d.", index, currentNode->data, value);
        logSllStep(steps, stepCount, __LINE__, "TRAVERSE_STEP", msg, list, currentNode, NULL, NULL,
                   "currentNode = currentNode->next", *mallocCount, freeCount);
        currentNode = currentNode->next;
        index = index + 1;
    }

    SllNode *newNode = sll_create_node(list, value);
    *mallocCount = *mallocCount + 1;

    // Step 1: Link newNode to the node after currentNode so we do not lose the tail
    newNode->next = currentNode->next;
    // Step 2: Point currentNode to newNode
    currentNode->next = newNode;
    list->length = list->length + 1;

    char msg[160];
    snprintf(msg, sizeof(msg), "Inserted node(%d) at position %d after node(%d).", value, position, currentNode->data);
    logSllStep(steps, stepCount, __LINE__, "INSERT_POS", msg, list, newNode, currentNode, newNode,
               "newNode->next = currentNode->next; currentNode->next = newNode", *mallocCount, freeCount);
}

/*
 * Delete First Node (Head)
 * Core Idea: Saves head in tempNode, moves head to head->next, then calls free(tempNode).
 * Time Complexity: Best O(1) | Average O(1) | Worst O(1).
 * Real-World Analogy: Removing the first locomotive from a train.
 */
static void deleteAtBeginning(SinglyLinkedList *list, JsonBuf *steps,
                              int *stepCount, int mallocCount, int *freeCount) {
    if (list->head == NULL) {
        logSllStep(steps, stepCount, __LINE__, "EMPTY", "Cannot delete: list is already empty.",
                   list, NULL, NULL, NULL, "", mallocCount, *freeCount);
        return;
    }

    SllNode *tempNode = list->head;
    int removedValue = tempNode->data;
    // Move head forward before freeing the old head
    list->head = tempNode->next;
    list->length = list->length - 1;
    free(tempNode);
    *freeCount = *freeCount + 1;

    char msg[160];
    snprintf(msg, sizeof(msg), "Deleted head node(%d) with free() and updated head.", removedValue);
    logSllStep(steps, stepCount, __LINE__, "DELETE_BEGIN", msg, list, list->head, NULL, list->head,
               "temp = head; head = head->next; free(temp)", mallocCount, *freeCount);
}

/*
 * Delete Last Node (Tail)
 * Core Idea: Walks with prevNode and currentNode until tail, sets prevNode->next = NULL, and frees tail.
 * Time Complexity: Best O(1) | Average O(N) | Worst O(N).
 * Real-World Analogy: Detaching the caboose at the back of a train.
 */
static void deleteAtEnd(SinglyLinkedList *list, JsonBuf *steps,
                        int *stepCount, int mallocCount, int *freeCount) {
    if (list->head == NULL) {
        logSllStep(steps, stepCount, __LINE__, "EMPTY", "Cannot delete end: list is empty.",
                   list, NULL, NULL, NULL, "", mallocCount, *freeCount);
        return;
    }

    if (list->head->next == NULL) {
        deleteAtBeginning(list, steps, stepCount, mallocCount, freeCount);
        return;
    }

    SllNode *prevNode = NULL;
    SllNode *currentNode = list->head;
    while (currentNode->next != NULL) {
        char msg[160];
        snprintf(msg, sizeof(msg), "Walking to tail: currentNode = %d.", currentNode->data);
        logSllStep(steps, stepCount, __LINE__, "TRAVERSE_STEP", msg, list, currentNode, prevNode, NULL,
                   "prevNode = currentNode; currentNode = currentNode->next", mallocCount, *freeCount);
        prevNode = currentNode;
        currentNode = currentNode->next;
    }

    int removedValue = currentNode->data;
    prevNode->next = NULL;
    free(currentNode);
    *freeCount = *freeCount + 1;
    list->length = list->length - 1;

    char msg[160];
    snprintf(msg, sizeof(msg), "Freed tail node(%d) and set prevNode(%d)->next = NULL.", removedValue, prevNode->data);
    logSllStep(steps, stepCount, __LINE__, "DELETE_END", msg, list, NULL, prevNode, prevNode,
               "prevNode->next = NULL; free(currentNode)", mallocCount, *freeCount);
}

/*
 * Delete First Node Matching a Target Value
 * Core Idea: Searches for target while keeping prevNode one step behind, then bypasses currentNode.
 * Time Complexity: Best O(1) | Average O(N) | Worst O(N).
 * Real-World Analogy: Removing a specific middle car and re-coupling its neighbors.
 */
static void deleteByValue(SinglyLinkedList *list, int targetValue, JsonBuf *steps,
                          int *stepCount, int mallocCount, int *freeCount) {
    SllNode *currentNode = list->head;
    SllNode *prevNode = NULL;

    while (currentNode != NULL && currentNode->data != targetValue) {
        char msg[160];
        snprintf(msg, sizeof(msg), "Searching for %d to delete: checked node(%d).", targetValue, currentNode->data);
        logSllStep(steps, stepCount, __LINE__, "TRAVERSE_STEP", msg, list, currentNode, prevNode, NULL,
                   "prevNode = currentNode; currentNode = currentNode->next", mallocCount, *freeCount);
        prevNode = currentNode;
        currentNode = currentNode->next;
    }

    if (currentNode == NULL) {
        char msg[160];
        snprintf(msg, sizeof(msg), "Value %d was not found in the list.", targetValue);
        logSllStep(steps, stepCount, __LINE__, "NOT_FOUND", msg, list, NULL, prevNode, NULL, "", mallocCount, *freeCount);
        return;
    }

    char rewire[96];
    if (prevNode == NULL) {
        list->head = currentNode->next;
        snprintf(rewire, sizeof(rewire), "head = currentNode->next; free(currentNode)");
    } else {
        // Bypass currentNode so prevNode links straight to currentNode->next
        prevNode->next = currentNode->next;
        snprintf(rewire, sizeof(rewire), "prevNode->next = currentNode->next; free(currentNode)");
    }

    free(currentNode);
    *freeCount = *freeCount + 1;
    list->length = list->length - 1;

    char msg[160];
    snprintf(msg, sizeof(msg), "Unlinked and freed node(%d).", targetValue);
    SllNode *focusNode = (prevNode != NULL) ? prevNode->next : list->head;
    logSllStep(steps, stepCount, __LINE__, "DELETE_VALUE", msg, list, focusNode, prevNode, prevNode,
               rewire, mallocCount, *freeCount);
}

static void deleteByPosition(SinglyLinkedList *list, int position, JsonBuf *steps,
                             int *stepCount, int mallocCount, int *freeCount) {
    if (list->head == NULL || position < 0 || position >= list->length) {
        char msg[160];
        snprintf(msg, sizeof(msg), "Invalid position %d (list length = %d).", position, list->length);
        logSllStep(steps, stepCount, __LINE__, "INVALID_POS", msg, list, NULL, NULL, NULL, "", mallocCount, *freeCount);
        return;
    }
    if (position == 0) {
        deleteAtBeginning(list, steps, stepCount, mallocCount, freeCount);
        return;
    }

    SllNode *currentNode = list->head;
    SllNode *prevNode = NULL;
    for (int i = 0; i < position; ++i) {
        prevNode = currentNode;
        currentNode = currentNode->next;
    }

    int removedValue = currentNode->data;
    prevNode->next = currentNode->next;
    free(currentNode);
    *freeCount = *freeCount + 1;
    list->length = list->length - 1;

    char msg[160];
    snprintf(msg, sizeof(msg), "Deleted node(%d) at position %d.", removedValue, position);
    logSllStep(steps, stepCount, __LINE__, "DELETE_POS", msg, list, prevNode->next, prevNode, prevNode,
               "prevNode->next = currentNode->next; free(currentNode)", mallocCount, *freeCount);
}

/*
 * Linear Search in a Singly Linked List
 * Core Idea: Starts at head and follows ->next pointers until searchValue is found or NULL is reached.
 * Time Complexity: Best O(1) | Average O(N) | Worst O(N).
 * Real-World Analogy: Following a treasure hunt clue by clue until you find the prize.
 */
static void searchLinkedList(const SinglyLinkedList *list, int searchValue, JsonBuf *steps,
                             int *stepCount, int mallocCount, int freeCount) {
    SllNode *currentNode = list->head;
    int position = 1;

    while (currentNode != NULL) {
        if (currentNode->data == searchValue) {
            char msg[160];
            snprintf(msg, sizeof(msg), "Found %d at position %d (node #%d)!", searchValue, position, currentNode->id);
            logSllStep(steps, stepCount, __LINE__, "SEARCH_FOUND", msg, list, currentNode, NULL, currentNode,
                       "currentNode->data == searchValue", mallocCount, freeCount);
            return;
        }
        char msg[160];
        snprintf(msg, sizeof(msg), "Position %d has %d != %d -> move to next.", position, currentNode->data, searchValue);
        logSllStep(steps, stepCount, __LINE__, "SEARCH_STEP", msg, list, currentNode, NULL, NULL,
                   "currentNode = currentNode->next", mallocCount, freeCount);
        currentNode = currentNode->next;
        position = position + 1;
    }

    char msg[160];
    snprintf(msg, sizeof(msg), "Reached NULL: %d is not in the list.", searchValue);
    logSllStep(steps, stepCount, __LINE__, "SEARCH_MISS", msg, list, NULL, NULL, NULL, "", mallocCount, freeCount);
}

static void traverseLinkedList(const SinglyLinkedList *list, JsonBuf *steps,
                               int *stepCount, int mallocCount, int freeCount) {
    SllNode *currentNode = list->head;
    int position = 0;
    while (currentNode != NULL) {
        char msg[160];
        snprintf(msg, sizeof(msg), "Visiting position %d: data = %d.", position, currentNode->data);
        logSllStep(steps, stepCount, __LINE__, "TRAVERSE", msg, list, currentNode, NULL, currentNode,
                   "visit(currentNode); currentNode = currentNode->next", mallocCount, freeCount);
        currentNode = currentNode->next;
        position = position + 1;
    }
}

void co2_run_sll(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char initStr[512] = "10,20,30,40";
    char opsStr[1024] = "IB 5,IE 50,IP 25 2,DV 30,SEARCH 25,TRAVERSE";
    extract_kv_str(payload, "init", initStr, sizeof(initStr));
    extract_kv_str(payload, "ops", opsStr, sizeof(opsStr));

    SinglyLinkedList list;
    sll_init(&list);
    int mallocCount = 0;
    int freeCount = 0;

    int initialValues[64];
    int initCount = parse_int_list(initStr, initialValues, 64);
    SllNode *tailNode = NULL;

    for (int i = 0; i < initCount; ++i) {
        SllNode *newNode = sll_create_node(&list, initialValues[i]);
        mallocCount = mallocCount + 1;
        if (list.head == NULL) {
            list.head = newNode;
            tailNode = newNode;
        } else {
            tailNode->next = newNode;
            tailNode = newNode;
        }
        list.length = list.length + 1;
    }

    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;

    logSllStep(&steps, &stepCount, __LINE__, "INIT",
               "Built initial Singly Linked List in heap memory using malloc().",
               &list, list.head, NULL, NULL, "", mallocCount, freeCount);

    char *token = strtok(opsStr, ",;");
    while (token != NULL) {
        while (*token == ' ') {
            token++;
        }
        char command[32] = {0};
        int arg1 = 0;
        int arg2 = 0;
        sscanf(token, "%31s %d %d", command, &arg1, &arg2);

        if (strcmp(command, "IB") == 0) {
            insertAtBeginning(&list, arg1, &steps, &stepCount, &mallocCount, freeCount);
        } else if (strcmp(command, "IE") == 0) {
            insertAtEnd(&list, arg1, &steps, &stepCount, &mallocCount, freeCount);
        } else if (strcmp(command, "IP") == 0) {
            insertAtPosition(&list, arg1, arg2, &steps, &stepCount, &mallocCount, freeCount);
        } else if (strcmp(command, "DB") == 0) {
            deleteAtBeginning(&list, &steps, &stepCount, mallocCount, &freeCount);
        } else if (strcmp(command, "DE") == 0) {
            deleteAtEnd(&list, &steps, &stepCount, mallocCount, &freeCount);
        } else if (strcmp(command, "DV") == 0) {
            deleteByValue(&list, arg1, &steps, &stepCount, mallocCount, &freeCount);
        } else if (strcmp(command, "DP") == 0) {
            deleteByPosition(&list, arg1, &steps, &stepCount, mallocCount, &freeCount);
        } else if (strcmp(command, "SEARCH") == 0) {
            searchLinkedList(&list, arg1, &steps, &stepCount, mallocCount, freeCount);
        } else if (strcmp(command, "TRAVERSE") == 0) {
            traverseLinkedList(&list, &steps, &stepCount, mallocCount, freeCount);
        }
        token = strtok(NULL, ",;");
    }

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co2_linked_list\",\"op\":\"sll\"");
    jb_appendf(out, ",\"finalLength\":%d,\"mallocCount\":%d,\"freeCount\":%d,\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[",
               list.length, mallocCount, freeCount, elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");

    sll_free_all(&list);
    jb_free(&steps);
}

/* =========================================================================
 * Section C: Doubly Linked List for Polynomials
 * ========================================================================= */

void poly_init(PolyDLL *poly) {
    poly->head = NULL;
    poly->tail = NULL;
    poly->length = 0;
    poly->next_id = 1;
}

void poly_free_all(PolyDLL *poly) {
    PolyNode *currentNode = poly->head;
    while (currentNode != NULL) {
        PolyNode *nextNode = currentNode->next;
        free(currentNode);
        currentNode = nextNode;
    }
    poly->head = NULL;
    poly->tail = NULL;
    poly->length = 0;
}

/*
 * Insert Term into Sorted Doubly Linked List Polynomial
 * Core Idea: Keeps terms ordered from highest exponent to lowest, combining like terms.
 * Time Complexity: Best O(1) | Average O(N) | Worst O(N).
 * Real-World Analogy: Filing math terms onto a shelf sorted from highest power to lowest.
 */
void poly_insert_term(PolyDLL *poly, int coeff, int exp) {
    if (coeff == 0) {
        return;
    }

    PolyNode *currentNode = poly->head;
    while (currentNode != NULL && currentNode->exp > exp) {
        currentNode = currentNode->next;
    }

    // If exponent already exists, add the coefficients together
    if (currentNode != NULL && currentNode->exp == exp) {
        currentNode->coeff = currentNode->coeff + coeff;
        if (currentNode->coeff == 0) {
            if (currentNode->prev != NULL) {
                currentNode->prev->next = currentNode->next;
            } else {
                poly->head = currentNode->next;
            }
            if (currentNode->next != NULL) {
                currentNode->next->prev = currentNode->prev;
            } else {
                poly->tail = currentNode->prev;
            }
            free(currentNode);
            poly->length = poly->length - 1;
        }
        return;
    }

    PolyNode *newNode = (PolyNode *)malloc(sizeof(PolyNode));
    if (newNode == NULL) {
        return;
    }
    newNode->id = poly->next_id;
    poly->next_id = poly->next_id + 1;
    newNode->coeff = coeff;
    newNode->exp = exp;
    newNode->prev = NULL;
    newNode->next = NULL;

    if (poly->head == NULL) {
        poly->head = newNode;
        poly->tail = newNode;
    } else if (currentNode == NULL) {
        // Insert at tail (smallest exponent)
        newNode->prev = poly->tail;
        poly->tail->next = newNode;
        poly->tail = newNode;
    } else if (currentNode == poly->head) {
        // Insert before head (largest exponent)
        newNode->next = poly->head;
        poly->head->prev = newNode;
        poly->head = newNode;
    } else {
        // Splice between currentNode->prev and currentNode
        newNode->prev = currentNode->prev;
        newNode->next = currentNode;
        currentNode->prev->next = newNode;
        currentNode->prev = newNode;
    }
    poly->length = poly->length + 1;
}

/*
 * Evaluate Polynomial P(x)
 * Core Idea: Walks every node from head to tail and sums coeff * (x ^ exp).
 * Time Complexity: Best O(N) | Average O(N) | Worst O(N).
 * Real-World Analogy: Plugging a number x into each term of a formula and adding them up.
 */
double poly_evaluate(const PolyDLL *poly, double x) {
    double totalSum = 0.0;
    const PolyNode *currentNode = poly->head;
    while (currentNode != NULL) {
        totalSum += (double)currentNode->coeff * pow(x, (double)currentNode->exp);
        currentNode = currentNode->next;
    }
    return totalSum;
}

static void parsePolynomial(const char *polyText, PolyDLL *poly) {
    if (polyText == NULL || *polyText == '\0') {
        return;
    }
    char copy[512];
    snprintf(copy, sizeof(copy), "%s", polyText);
    char *token = strtok(copy, ",;");
    while (token != NULL) {
        while (*token == ' ') {
            token++;
        }
        int coeff = 0;
        int exp = 0;
        if (sscanf(token, "%d:%d", &coeff, &exp) == 2) {
            poly_insert_term(poly, coeff, exp);
        } else if (sscanf(token, "%dx^%d", &coeff, &exp) == 2) {
            poly_insert_term(poly, coeff, exp);
        } else if (sscanf(token, "%d", &coeff) == 1) {
            poly_insert_term(poly, coeff, 0);
        }
        token = strtok(NULL, ",;");
    }
}

static void formatPolynomialText(const PolyDLL *poly, char *outBuf, size_t bufSize) {
    outBuf[0] = '\0';
    const PolyNode *node = poly->head;
    if (node == NULL) {
        snprintf(outBuf, bufSize, "0");
        return;
    }

    size_t offset = 0;
    int first = 1;
    while (node != NULL && offset + 32 < bufSize) {
        int coeff = node->coeff;
        int exp = node->exp;
        int absCoeff = (coeff < 0) ? -coeff : coeff;
        if (first) {
            if (coeff < 0) {
                offset += (size_t)snprintf(outBuf + offset, bufSize - offset, "-");
            }
        } else {
            offset += (size_t)snprintf(outBuf + offset, bufSize - offset, coeff < 0 ? " - " : " + ");
        }
        first = 0;

        if (exp == 0) {
            offset += (size_t)snprintf(outBuf + offset, bufSize - offset, "%d", absCoeff);
        } else if (exp == 1) {
            if (absCoeff == 1) {
                offset += (size_t)snprintf(outBuf + offset, bufSize - offset, "x");
            } else {
                offset += (size_t)snprintf(outBuf + offset, bufSize - offset, "%dx", absCoeff);
            }
        } else {
            if (absCoeff == 1) {
                offset += (size_t)snprintf(outBuf + offset, bufSize - offset, "x^%d", exp);
            } else {
                offset += (size_t)snprintf(outBuf + offset, bufSize - offset, "%dx^%d", absCoeff, exp);
            }
        }
        node = node->next;
    }
}

/*
 * Add Two Polynomials Represented as Doubly Linked Lists
 * Core Idea: Uses two pointers (node1, node2) to walk sorted terms and merge matching powers.
 * Time Complexity: Best O(N + M) | Average O(N + M) | Worst O(N + M).
 * Real-World Analogy: Merging two sorted stacks of index cards by exponent.
 */
static void addPolynomials(const PolyDLL *poly1, const PolyDLL *poly2, PolyDLL *resultPoly,
                           double xValue, double *evalOut, JsonBuf *steps, int *stepCount) {
    logPolyStep(steps, stepCount, __LINE__, "INIT",
                "Built P1(x) and P2(x) sorted from highest exponent to lowest.",
                poly1, poly2, resultPoly,
                poly1->head != NULL ? poly1->head->id : -1,
                poly2->head != NULL ? poly2->head->id : -1, -1, 0.0);

    PolyNode *node1 = poly1->head;
    PolyNode *node2 = poly2->head;
    char msg[192];

    while (node1 != NULL && node2 != NULL) {
        if (node1->exp > node2->exp) {
            poly_insert_term(resultPoly, node1->coeff, node1->exp);
            snprintf(msg, sizeof(msg), "P1 exp(%d) > P2 exp(%d): copy %dx^%d to Result.",
                     node1->exp, node2->exp, node1->coeff, node1->exp);
            logPolyStep(steps, stepCount, __LINE__, "POINTER_LINK", msg, poly1, poly2, resultPoly,
                        node1->id, node2->id, resultPoly->tail != NULL ? resultPoly->tail->id : -1, 0.0);
            node1 = node1->next;
        } else if (node2->exp > node1->exp) {
            poly_insert_term(resultPoly, node2->coeff, node2->exp);
            snprintf(msg, sizeof(msg), "P2 exp(%d) > P1 exp(%d): copy %dx^%d to Result.",
                     node2->exp, node1->exp, node2->coeff, node2->exp);
            logPolyStep(steps, stepCount, __LINE__, "POINTER_LINK", msg, poly1, poly2, resultPoly,
                        node1->id, node2->id, resultPoly->tail != NULL ? resultPoly->tail->id : -1, 0.0);
            node2 = node2->next;
        } else {
            int coeffSum = node1->coeff + node2->coeff;
            if (coeffSum != 0) {
                poly_insert_term(resultPoly, coeffSum, node1->exp);
            }
            snprintf(msg, sizeof(msg), "Same exponent %d: (%d) + (%d) = %d %s.",
                     node1->exp, node1->coeff, node2->coeff, coeffSum,
                     coeffSum == 0 ? "(terms cancelled)" : "");
            logPolyStep(steps, stepCount, __LINE__, "COMPARE", msg, poly1, poly2, resultPoly,
                        node1->id, node2->id, resultPoly->tail != NULL ? resultPoly->tail->id : -1, 0.0);
            node1 = node1->next;
            node2 = node2->next;
        }
    }

    while (node1 != NULL) {
        poly_insert_term(resultPoly, node1->coeff, node1->exp);
        snprintf(msg, sizeof(msg), "Copied remaining P1 term %dx^%d.", node1->coeff, node1->exp);
        logPolyStep(steps, stepCount, __LINE__, "POINTER_LINK", msg, poly1, poly2, resultPoly,
                    node1->id, -1, resultPoly->tail != NULL ? resultPoly->tail->id : -1, 0.0);
        node1 = node1->next;
    }

    while (node2 != NULL) {
        poly_insert_term(resultPoly, node2->coeff, node2->exp);
        snprintf(msg, sizeof(msg), "Copied remaining P2 term %dx^%d.", node2->coeff, node2->exp);
        logPolyStep(steps, stepCount, __LINE__, "POINTER_LINK", msg, poly1, poly2, resultPoly,
                    -1, node2->id, resultPoly->tail != NULL ? resultPoly->tail->id : -1, 0.0);
        node2 = node2->next;
    }

    *evalOut = poly_evaluate(resultPoly, xValue);
    snprintf(msg, sizeof(msg), "Addition complete! Evaluated R(%.2f) = %.4f.", xValue, *evalOut);
    logPolyStep(steps, stepCount, __LINE__, "FOUND", msg, poly1, poly2, resultPoly, -1, -1, -1, *evalOut);
}

void co2_run_poly(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char mode[32] = "add";
    char poly1Str[512] = "3:2,2:1,5:0";
    char poly2Str[512] = "1:2,-2:1,4:0";
    extract_kv_str(payload, "mode", mode, sizeof(mode));
    extract_kv_str(payload, "poly1", poly1Str, sizeof(poly1Str));
    extract_kv_str(payload, "poly2", poly2Str, sizeof(poly2Str));
    double xValue = extract_kv_double(payload, "x", 2.0);

    PolyDLL poly1, poly2, resultPoly;
    poly_init(&poly1);
    poly_init(&poly2);
    poly_init(&resultPoly);

    parsePolynomial(poly1Str, &poly1);
    parsePolynomial(poly2Str, &poly2);

    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;
    double evalResult = 0.0;
    char msg[192];

    if (strcmp(mode, "add") == 0) {
        addPolynomials(&poly1, &poly2, &resultPoly, xValue, &evalResult, &steps, &stepCount);
    } else if (strcmp(mode, "eval") == 0) {
        for (PolyNode *n = poly1.head; n != NULL; n = n->next) {
            poly_insert_term(&resultPoly, n->coeff, n->exp);
        }
        logPolyStep(&steps, &stepCount, __LINE__, "INIT",
                    "Traversing DLL P1(x) forward via ->next pointers to evaluate at x.",
                    &poly1, &poly2, &resultPoly, poly1.head != NULL ? poly1.head->id : -1, -1, -1, 0.0);

        PolyNode *currentNode = poly1.head;
        double runningSum = 0.0;
        while (currentNode != NULL) {
            double termValue = (double)currentNode->coeff * pow(xValue, (double)currentNode->exp);
            runningSum = runningSum + termValue;
            snprintf(msg, sizeof(msg), "Term %dx^%d at x=%.2f adds %.4f (sum = %.4f).",
                     currentNode->coeff, currentNode->exp, xValue, termValue, runningSum);
            logPolyStep(&steps, &stepCount, __LINE__, "VISIT", msg, &poly1, &poly2, &resultPoly,
                        currentNode->id, -1, currentNode->id, runningSum);
            currentNode = currentNode->next;
        }
        evalResult = runningSum;
    } else {
        for (PolyNode *n = poly1.head; n != NULL; n = n->next) {
            poly_insert_term(&resultPoly, n->coeff, n->exp);
        }
        logPolyStep(&steps, &stepCount, __LINE__, "INIT",
                    "Demonstrating Forward (->next) and Backward (->prev) DLL traversal.",
                    &poly1, &poly2, &resultPoly, poly1.head != NULL ? poly1.head->id : -1, -1, -1, 0.0);

        for (PolyNode *n = poly1.head; n != NULL; n = n->next) {
            snprintf(msg, sizeof(msg), "Forward (->next): node #%d (%dx^%d).", n->id, n->coeff, n->exp);
            logPolyStep(&steps, &stepCount, __LINE__, "VISIT", msg, &poly1, &poly2, &resultPoly, n->id, -1, n->id, 0.0);
        }
        for (PolyNode *n = poly1.tail; n != NULL; n = n->prev) {
            snprintf(msg, sizeof(msg), "Backward (->prev): node #%d (%dx^%d).", n->id, n->coeff, n->exp);
            logPolyStep(&steps, &stepCount, __LINE__, "VISIT", msg, &poly1, &poly2, &resultPoly, n->id, -1, n->id, 0.0);
        }
        evalResult = poly_evaluate(&poly1, xValue);
    }

    char poly1Text[256], poly2Text[256], resultText[256];
    formatPolynomialText(&poly1, poly1Text, sizeof(poly1Text));
    formatPolynomialText(&poly2, poly2Text, sizeof(poly2Text));
    formatPolynomialText(&resultPoly, resultText, sizeof(resultText));

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co2_linked_list\",\"op\":\"poly\",\"mode\":");
    jb_append_json_str(out, mode);
    jb_append(out, ",\"poly1Text\":");
    jb_append_json_str(out, poly1Text);
    jb_append(out, ",\"poly2Text\":");
    jb_append_json_str(out, poly2Text);
    jb_append(out, ",\"resultText\":");
    jb_append_json_str(out, resultText);
    jb_appendf(out, ",\"x\":%.4f,\"evalResult\":%.4f,\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[",
               xValue, evalResult, elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");

    poly_free_all(&poly1);
    poly_free_all(&poly2);
    poly_free_all(&resultPoly);
    jb_free(&steps);
}

#ifndef NO_MAIN
int main(int argc, char **argv) {
    const char *op = cli_get_arg(argc, argv, "--op");
    if (op == NULL) {
        op = "sll";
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

    if (strcmp(op, "sll") == 0) {
        co2_run_sll(payload, &out);
    } else if (strcmp(op, "poly") == 0) {
        co2_run_poly(payload, &out);
    } else {
        jb_append(&out, "{\"error\":\"Unknown op for co2_linked_list\"}");
    }

    printf("%s\n", out.data);
    jb_free(&out);
    free(stdinBuf);
    return 0;
}
#endif
